// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/ViewportPanel.h"
#include "editor/core/EditorContext.h"
#include "editor/core/EditorEntityUtils.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/spatial/NameComponent.h"
#include "simulation/spatial/SpringArmComponent.h"
#include "simulation/spatial/TransformComponent.h"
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

            if (!io.WantCaptureKeyboard)
            {
                if (ImGui::IsKeyPressed(ImGuiKey_Q)) m_gizmoMode = GizmoMode::Select;
                if (ImGui::IsKeyPressed(ImGuiKey_W)) m_gizmoMode = GizmoMode::Translate;
                if (ImGui::IsKeyPressed(ImGuiKey_E)) m_gizmoMode = GizmoMode::Rotate;
                if (ImGui::IsKeyPressed(ImGuiKey_R)) m_gizmoMode = GizmoMode::Scale;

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
                IM_COL32(24, 24, 28, 255));

            ImGui::GetWindowDrawList()->AddText(
                ImVec2(viewportPos.x + 12.0f, viewportPos.y + 12.0f),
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

        if (m_showGrid)
        {
            float gridIdentity[16];
            MatIdentity(gridIdentity);
            ImGuizmo::DrawGrid(viewMtx, projMtx, gridIdentity, 20.0f);
        }

        DrawGizmo(ctx, viewMtx, projMtx);

        // ---- Viewport ray-cast picking ----
        bool toolbarHovered = false;
        ImGui::SetCursorScreenPos(ImVec2(viewportPos.x + 10.0f, viewportPos.y + 10.0f));
        DrawToolbar(ctx);
        toolbarHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

        if (isHovered && !toolbarHovered && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                HandleViewportPicking(ctx, viewportPos.x, viewportPos.y, viewportSize.x, viewportSize.y);
            }
        }

        // ---- Stats overlay (top-right of viewport) ----
        if (m_showStats)
        {
            const Vec3 camPos = ctx.Camera().GetPosition();
            const usize entCount = ctx.World() ? ctx.World()->LiveEntityCount() : 0;
            char statsBuf[160];
            std::snprintf(statsBuf, sizeof(statsBuf),
                          "FPS: %.0f (%.2f ms)\nEntities: %zu\nCam: (%.1f, %.1f, %.1f)",
                          io.Framerate,
                          io.Framerate > 0.0f ? (1000.0f / io.Framerate) : 0.0f,
                          entCount,
                          camPos.x, camPos.y, camPos.z);

            ImVec2 textSize = ImGui::CalcTextSize(statsBuf);
            ImVec2 boxMin(viewportPos.x + viewportSize.x - textSize.x - 24.0f, viewportPos.y + 10.0f);
            ImVec2 boxMax(viewportPos.x + viewportSize.x - 10.0f, viewportPos.y + 10.0f + textSize.y + 12.0f);
            ImGui::GetWindowDrawList()->AddRectFilled(boxMin, boxMax, IM_COL32(18, 20, 26, 200), 4.0f);
            ImGui::GetWindowDrawList()->AddText(ImVec2(boxMin.x + 7.0f, boxMin.y + 6.0f),
                                                IM_COL32(210, 220, 235, 255), statsBuf);
        }

        ImGui::End();
    }

    void ViewportPanel::DrawToolbar(EditorContext& ctx)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.11f, 0.15f, 0.88f));

        if (ImGui::BeginChild("##VpToolbar", ImVec2(0.0f, 34.0f), false,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            ImGui::BeginGroup();

            const char* modeLabel = nullptr;
            ImU32 modeBadgeColor = IM_COL32(160, 160, 180, 255);
            switch (ctx.Mode())
            {
                case EditorMode::Edit:     modeLabel = "Edit";     modeBadgeColor = IM_COL32(140,140,160,255); break;
                case EditorMode::Play:     modeLabel = "Playing";  modeBadgeColor = IM_COL32( 60,210, 80,255); break;
                case EditorMode::Paused:   modeLabel = "Paused";   modeBadgeColor = IM_COL32(240,190, 30,255); break;
                case EditorMode::Stepping: modeLabel = "Stepping"; modeBadgeColor = IM_COL32(120,180,255,255); break;
            }
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(modeBadgeColor), "[%s]", modeLabel);
            ImGui::SameLine(0, 12);

            auto GizmoBtn = [&](const char* label, GizmoMode gm, const char* tooltip)
            {
                bool active = (m_gizmoMode == gm);
                if (active)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.26f, 0.59f, 0.98f, 1.00f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.36f, 0.69f, 1.00f, 1.00f));
                }
                if (ImGui::SmallButton(label)) m_gizmoMode = gm;
                if (active) ImGui::PopStyleColor(2);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip);
                ImGui::SameLine(0, 2);
            };

            GizmoBtn("Q Select",    GizmoMode::Select,    "Select mode (Q)");
            GizmoBtn("W Translate", GizmoMode::Translate, "Translate (W)");
            GizmoBtn("E Rotate",    GizmoMode::Rotate,    "Rotate (E)");
            GizmoBtn("R Scale",     GizmoMode::Scale,     "Scale (R)");

            ImGui::SameLine(0, 10);
            if (ImGui::SmallButton(m_localSpace ? "Local" : "World"))
                m_localSpace = !m_localSpace;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Toggle coordinate space (Local / World)");

            ImGui::SameLine(0, 6);
            if (ImGui::SmallButton(m_showGrid ? "Grid: On" : "Grid: Off"))
                m_showGrid = !m_showGrid;

            ImGui::SameLine(0, 6);
            if (ImGui::SmallButton(m_showStats ? "Stats: On" : "Stats: Off"))
                m_showStats = !m_showStats;

            ImGuiIO& io = ImGui::GetIO();
            if (io.KeyCtrl)
            {
                ImGui::SameLine(0, 8);
                ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "[Snap]");
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Grid snap active  T:0.5m  R:15deg  S:0.25");
            }

            ImGui::EndGroup();
        }
        ImGui::EndChild();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

    void ViewportPanel::DrawGizmo(EditorContext& ctx, const float* viewMatrix, const float* projMatrix)
    {
        if (m_gizmoMode == GizmoMode::Select) return;
        if (!ctx.HasSelection())              return;

        lacrima::sim::SimulationWorld* world = ctx.World();
        if (!world) return;

        lacrima::sim::TransformComponent* tr = world->GetTransform(ctx.SelectedEntity());
        if (!tr) return;

        float objectMatrix[16];
        MatFromTransform(*tr, objectMatrix);

        ImGuizmo::OPERATION op = (m_gizmoMode == GizmoMode::Translate) ? ImGuizmo::TRANSLATE
                               : (m_gizmoMode == GizmoMode::Rotate)    ? ImGuizmo::ROTATE
                                                                        : ImGuizmo::SCALE;
        ImGuizmo::MODE spaceMode = m_localSpace ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

        ImGuiIO& io = ImGui::GetIO();
        float snapT[3] = { 0.5f, 0.5f, 0.5f };
        float snapR[3] = { 15.0f, 15.0f, 15.0f };
        float snapS[3] = { 0.25f, 0.25f, 0.25f };
        float* snap = nullptr;
        if (io.KeyCtrl)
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
