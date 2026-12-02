// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/ViewportPanel.h"
#include "editor/core/EditorContext.h"
#include "editor/core/EditorEntityUtils.h"
#include "world/world/SimulationWorld.h"
#include "world/spatial/NameComponent.h"
#include "world/spatial/SpringArmComponent.h"
#include "world/spatial/TransformComponent.h"
#include "core/logging/Logger.h"

#include <imgui.h>
#include <ImGuizmo.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <limits>

namespace lacrima::editor
{
    static constexpr float kVpRadToDeg = 57.2957795f;
    static constexpr float kVpDegToRad = 0.0174532925f;

    static void MatIdentity(float* m)
    {
        std::memset(m, 0, sizeof(float) * 16);
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }

    static void MatFromTransform(const lacrima::sim::TransformComponent& tr, float* m)
    {
        float t[3] = { tr.x, tr.y, tr.z };
        float r[3] = { tr.pitch * kVpRadToDeg, tr.yaw * kVpRadToDeg, tr.roll * kVpRadToDeg };
        float s[3] = { tr.scaleX, tr.scaleY, tr.scaleZ };
        ImGuizmo::RecomposeMatrixFromComponents(t, r, s, m);
    }

    static void ApplyMatToTransform(const float* m, lacrima::sim::TransformComponent& tr)
    {
        float t[3]{}, r[3]{}, s[3]{};
        ImGuizmo::DecomposeMatrixToComponents(m, t, r, s);
        tr.x      = t[0];
        tr.y      = t[1];
        tr.z      = t[2];
        tr.pitch  = r[0] * kVpDegToRad;
        tr.yaw    = r[1] * kVpDegToRad;
        tr.roll   = r[2] * kVpDegToRad;
        tr.scaleX = std::max(0.01f, s[0]);
        tr.scaleY = std::max(0.01f, s[1]);
        tr.scaleZ = std::max(0.01f, s[2]);
    }

    void ViewportPanel::Init(EditorContext& ctx)
    {
        (void)ctx;
    }

    void ViewportPanel::HandleViewportPicking(EditorContext& ctx, float vpX, float vpY, float vpW, float vpH)
    {
        sim::SimulationWorld* world = ctx.World();
        if (!world || vpW <= 0.0f || vpH <= 0.0f) return;

        ImVec2 mousePos = ImGui::GetMousePos();
        float ndcX = ((mousePos.x - vpX) / vpW) * 2.0f - 1.0f;
        float ndcY = 1.0f - ((mousePos.y - vpY) / vpH) * 2.0f;

        const Mat4& proj = ctx.Camera().GetProjectionMatrix();
        float tanHalfFovY = (std::abs(proj.m[5]) > 1e-6f) ? (1.0f / std::abs(proj.m[5])) : 0.4142f;
        float aspect = (std::abs(proj.m[0]) > 1e-6f) ? (std::abs(proj.m[5]) / std::abs(proj.m[0])) : (vpW / vpH);

        Vec3 rayOrigin = ctx.Camera().GetPosition();
        Vec3 forward   = ctx.Camera().GetForward();
        Vec3 right     = ctx.Camera().GetRight();
        Vec3 up        = ctx.Camera().GetUp();
        Vec3 rayDir    = (forward + right * (ndcX * aspect * tanHalfFovY) + up * (ndcY * tanHalfFovY)).Normalized();

        Entity bestEntity{};
        float bestT = std::numeric_limits<float>::max();

        world->Transforms().ForEach([&](Entity ent, const sim::TransformComponent& tr)
        {
            if (!tr.visible) return;
            Vec3 center(tr.x, tr.y, tr.z);
            float radius = 0.75f * std::max({ tr.scaleX, tr.scaleY, tr.scaleZ, 0.5f });

            Vec3 oc = rayOrigin - center;
            float b = oc.Dot(rayDir);
            float c = oc.Dot(oc) - radius * radius;
            float disc = b * b - c;
            if (disc < 0.0f) return;

            float t = -b - std::sqrt(disc);
            if (t < 0.0f) t = -b + std::sqrt(disc);
            if (t > 0.0f && t < bestT)
            {
                bestT = t;
                bestEntity = ent;
            }
        });

        if (!bestEntity.IsNull())
            ctx.Select(bestEntity);
        else
            ctx.ClearSelection();
    }

    void ViewportPanel::Construct(EditorContext& ctx)
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar
                                     | ImGuiWindowFlags_NoScrollWithMouse;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        bool windowOpen = ImGui::Begin(Title().c_str(), &m_isOpen, windowFlags);
        ImGui::PopStyleVar();

        if (!windowOpen)
        {
            ImGui::End();
            return;
        }

        ImVec2 viewportPos  = ImGui::GetCursorScreenPos();
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();

        if (viewportSize.x < 16.0f) viewportSize.x = 16.0f;
        if (viewportSize.y < 16.0f) viewportSize.y = 16.0f;

        ctx.Camera().SetViewportSize(viewportSize.x, viewportSize.y);
        ctx.RequestViewportResize(static_cast<u32>(viewportSize.x), static_cast<u32>(viewportSize.y));

        bool isHovered = ImGui::IsWindowHovered();
        ImGuiIO& io    = ImGui::GetIO();

        if (ctx.IsInPIE() && ImGui::IsKeyPressed(ImGuiKey_Escape))
        {
            ctx.PIEStop();
        }

        bool hasActiveSpringArm = false;
        if (ctx.IsInPIE() && ctx.World())
        {
            lacrima::sim::SimulationWorld* world = ctx.World();
            world->SpringArms().ForEach([&](lacrima::Entity ent, lacrima::sim::SpringArmComponent& sa)
            {
                hasActiveSpringArm = true;
                if (isHovered)
                {
                    if (ImGui::IsMouseDown(ImGuiMouseButton_Right))
                    {
                        sa.targetYaw   += io.MouseDelta.x * 0.005f;
                        sa.targetPitch += io.MouseDelta.y * 0.005f;
                        sa.targetPitch = std::clamp(sa.targetPitch, -1.4f, 1.4f);
                    }
                    if (std::abs(io.MouseWheel) > 0.001f)
                    {
                        sa.targetArmLength = std::clamp(sa.targetArmLength - io.MouseWheel * 0.5f, sa.minArmLength, sa.maxArmLength);
                    }
                    if (!io.WantCaptureKeyboard && world->Transforms().Has(ent))
                    {
                        float moveSpeed = 5.0f * (1.0f / 60.0f);
                        float forwardX = std::sin(sa.currentYaw);
                        float forwardZ = std::cos(sa.currentYaw);
                        float rightX   = forwardZ;
                        float rightZ   = -forwardX;

                        auto* tr = world->Transforms().Get(ent);
                        if (tr)
                        {
                            if (ImGui::IsKeyDown(ImGuiKey_W)) { tr->x += forwardX * moveSpeed; tr->z += forwardZ * moveSpeed; }
                            if (ImGui::IsKeyDown(ImGuiKey_S)) { tr->x -= forwardX * moveSpeed; tr->z -= forwardZ * moveSpeed; }
                            if (ImGui::IsKeyDown(ImGuiKey_D)) { tr->x += rightX   * moveSpeed; tr->z += rightZ   * moveSpeed; }
                            if (ImGui::IsKeyDown(ImGuiKey_A)) { tr->x -= rightX   * moveSpeed; tr->z -= rightZ   * moveSpeed; }
                        }
                    }
                }
                ctx.Camera().SetFocalPoint(sa.computedLookAtTarget);
                ctx.Camera().SetDistance(sa.currentArmLength);
                ctx.Camera().SetRotation(sa.currentPitch, sa.currentYaw);
            });
        }

        if (!hasActiveSpringArm && isHovered)
        {
            bool rmb   = ImGui::IsMouseDown(ImGuiMouseButton_Right);
            bool mmb   = ImGui::IsMouseDown(ImGuiMouseButton_Middle);
            bool shift = io.KeyShift;

            if (rmb || mmb)
            {
                ctx.Camera().OnMouseMove(io.MouseDelta.x, io.MouseDelta.y,
                                         rmb && !shift, mmb || (rmb && shift));
            }

            if (std::abs(io.MouseWheel) > 0.001f)
                ctx.Camera().OnMouseScroll(io.MouseWheel);

            if (!io.WantCaptureKeyboard && !ctx.IsInPIE())
            {
                if (ImGui::IsKeyPressed(ImGuiKey_Q)) ctx.SetGizmoMode(GizmoMode::Select);
                if (ImGui::IsKeyPressed(ImGuiKey_W)) ctx.SetGizmoMode(GizmoMode::Translate);
                if (ImGui::IsKeyPressed(ImGuiKey_E)) ctx.SetGizmoMode(GizmoMode::Rotate);
                if (ImGui::IsKeyPressed(ImGuiKey_R)) ctx.SetGizmoMode(GizmoMode::Scale);

                if (ImGui::IsKeyPressed(ImGuiKey_F) && ctx.HasSelection() && ctx.World())
                {
                    if (const auto* tr = ctx.World()->GetTransform(ctx.SelectedEntity()))
                        ctx.Camera().SetFocalPoint(Vec3(tr->x, tr->y, tr->z));
                }
                if (ImGui::IsKeyPressed(ImGuiKey_Delete) && ctx.HasSelection())
                {
                    DeleteEntityWithUndo(ctx, ctx.SelectedEntity());
                }
                if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D) && ctx.HasSelection())
                {
                    DuplicateEntityWithUndo(ctx, ctx.SelectedEntity());
                }
            }
        }
        ctx.Camera().Update();

        // ---- Render scene texture ----
        void* sceneTex = ctx.GetSceneTexture();
        if (sceneTex != nullptr)
        {
            ImGui::Image(reinterpret_cast<ImTextureID>(sceneTex), viewportSize);
        }
        else
        {
            ImGui::GetWindowDrawList()->AddRectFilled(
                viewportPos,
                ImVec2(viewportPos.x + viewportSize.x, viewportPos.y + viewportSize.y),
                IM_COL32(39, 45, 58, 255));

            ImGui::GetWindowDrawList()->AddText(
                ImVec2(viewportPos.x + 12.0f, viewportPos.y + 48.0f),
                IM_COL32(160, 160, 180, 255),
                "Initializing 3D Viewport...");
        }

        // ---- Drag-and-drop asset spawn ----
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DND_ASSET_GLB"))
            {
                const char* droppedPath = static_cast<const char*>(payload->Data);
                if (lacrima::sim::SimulationWorld* world = ctx.World())
                {
                    lacrima::Entity newEntity = world->CreateEntity();
                    lacrima::sim::NameComponent nc{};
                    nc.SetName(std::filesystem::path(droppedPath).stem().string());
                    world->Names().Add(newEntity, nc);

                    lacrima::sim::TransformComponent tr{};
                    Vec3 focal = ctx.Camera().GetFocalPoint();
                    tr.x = focal.x; tr.y = focal.y; tr.z = focal.z;
                    world->Transforms().Add(newEntity, tr);

                    lacrima::sim::VisualComponent vis{};
                    vis.visualId   = lacrima::StringID("mesh");
                    vis.assetPath  = lacrima::StringID(droppedPath);
                    world->Visuals().Add(newEntity, vis);

                    ctx.Select(newEntity);
                    ctx.SetSceneDirty(true);
                    LACRIMA_LOG_INFO(lacrima::LogCategory::Core,
                                     "Viewport: Spawned Entity with asset %s", droppedPath);
                }
            }
            ImGui::EndDragDropTarget();
        }

        // ---- ImGuizmo setup ----
        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
        ImGuizmo::SetRect(viewportPos.x, viewportPos.y, viewportSize.x, viewportSize.y);

        const float* viewMtx = ctx.Camera().GetViewMatrix().m;
        const float* projMtx = ctx.Camera().GetProjectionMatrix().m;

        if (ctx.ShowGrid())
        {
            float gridIdentity[16];
            MatIdentity(gridIdentity);
            ImGuizmo::DrawGrid(viewMtx, projMtx, gridIdentity, 20.0f);
        }

        if (!ctx.IsInPIE())
            DrawGizmo(ctx, viewMtx, projMtx);

        // ---- Top-left floating camera preset bar (matching HTML .vpbar) ----
        ImGui::SetCursorScreenPos(ImVec2(viewportPos.x + 8.0f, viewportPos.y + 8.0f));
        DrawCameraBar(ctx);
        const bool camBarHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

        if (isHovered && !camBarHovered && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                HandleViewportPicking(ctx, viewportPos.x, viewportPos.y, viewportSize.x, viewportSize.y);
            }
        }

        // ---- Bottom-left hint bar (matching HTML #hint) ----
        const char* hintText = ctx.IsInPIE()
            ? "PIE running: WASD to move, RMB drag to orbit, Esc to stop"
            : "Click to select, RMB drag to orbit, MMB drag to pan, wheel to zoom, Q W E R tools, F focus, Del delete";
        ImVec2 hintSize = ImGui::CalcTextSize(hintText);
        ImVec2 hMin(viewportPos.x + 10.0f, viewportPos.y + viewportSize.y - hintSize.y - 14.0f);
        ImVec2 hMax(hMin.x + hintSize.x + 16.0f, hMin.y + hintSize.y + 8.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(hMin, hMax, IM_COL32(27, 31, 41, 225), 4.0f);
        ImGui::GetWindowDrawList()->AddText(ImVec2(hMin.x + 8.0f, hMin.y + 4.0f),
                                            IM_COL32(133, 144, 165, 255), hintText);

        ImGui::End();
    }

    void ViewportPanel::DrawCameraBar(EditorContext& ctx)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 3.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.11f, 0.12f, 0.16f, 0.92f));

        if (ImGui::BeginChild("##VpCamBar", ImVec2(0.0f, 28.0f), false,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            auto presetBtn = [&](const char* label, CameraPreset preset, float pitch, float yaw)
            {
                const bool active = (m_cameraPreset == preset);
                if (active)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.27f, 0.34f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.35f, 0.44f, 1.0f));
                }
                if (ImGui::SmallButton(label))
                {
                    m_cameraPreset = preset;
                    ctx.Camera().SetRotation(pitch, yaw);
                }
                if (active) ImGui::PopStyleColor(2);
                ImGui::SameLine(0, 2);
            };

            presetBtn("Perspective", CameraPreset::Perspective, 0.5f, 0.8f);
            presetBtn("Top",         CameraPreset::Top,         1.5f, 0.0f);
            presetBtn("Front",       CameraPreset::Front,       0.0f, 0.0f);

            ImGui::SameLine(0, 6);
            if (ImGui::SmallButton(ctx.IsLocalSpace() ? "Local" : "World"))
                ctx.ToggleLocalSpace();
        }
        ImGui::EndChild();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

    void ViewportPanel::DrawGizmo(EditorContext& ctx, const float* viewMatrix, const float* projMatrix)
    {
        const GizmoMode gm = ctx.GetGizmoMode();
        if (gm == GizmoMode::Select) return;
        if (!ctx.HasSelection())     return;

        lacrima::sim::SimulationWorld* world = ctx.World();
        if (!world) return;

        lacrima::sim::TransformComponent* tr = world->GetTransform(ctx.SelectedEntity());
        if (!tr) return;

        float objectMatrix[16];
        MatFromTransform(*tr, objectMatrix);

        ImGuizmo::OPERATION op = (gm == GizmoMode::Translate) ? ImGuizmo::TRANSLATE
                               : (gm == GizmoMode::Rotate)    ? ImGuizmo::ROTATE
                                                              : ImGuizmo::SCALE;
        ImGuizmo::MODE spaceMode = ctx.IsLocalSpace() ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

        ImGuiIO& io = ImGui::GetIO();
        float snapT[3] = { 0.5f, 0.5f, 0.5f };
        float snapR[3] = { 15.0f, 15.0f, 15.0f };
        float snapS[3] = { 0.25f, 0.25f, 0.25f };
        float* snap = nullptr;
        if (ctx.IsSnapEnabled() || io.KeyCtrl)
        {
            snap = (op == ImGuizmo::TRANSLATE) ? snapT
                 : (op == ImGuizmo::ROTATE)    ? snapR
                                               : snapS;
        }

        float delta[16];
        bool manipulated = ImGuizmo::Manipulate(viewMatrix, projMatrix,
                                                op, spaceMode,
                                                objectMatrix, delta,
                                                snap);
        bool isUsing = ImGuizmo::IsUsing();
        if (isUsing && !m_wasUsingGizmo)
        {
            m_gizmoStartTransform = *tr;
            m_wasUsingGizmo = true;
        }

        if (manipulated)
        {
            ApplyMatToTransform(objectMatrix, *tr);
            ctx.SetSceneDirty(true);
        }

        if (!isUsing && m_wasUsingGizmo)
        {
            m_wasUsingGizmo = false;
            if (ctx.Mode() == EditorMode::Edit)
            {
                sim::TransformComponent oldTr = m_gizmoStartTransform;
                sim::TransformComponent newTr = *tr;
                Entity entity = ctx.SelectedEntity();
                ctx.ExecuteCommand({
                    "Transform Entity",
                    [world, entity, newTr]() { if (auto* t = world->GetTransform(entity)) *t = newTr; },
                    [world, entity, oldTr]() { if (auto* t = world->GetTransform(entity)) *t = oldTr; }
                });
            }
        }
    }
}
