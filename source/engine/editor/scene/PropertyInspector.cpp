// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/PropertyInspector.h"
#include "editor/core/EditorContext.h"
#include "editor/core/EditorEntityUtils.h"
#include "world/world/SimulationWorld.h"
#include "world/spatial/NameComponent.h"
#include "world/spatial/TransformComponent.h"
#include "world/animation/VisualComponent.h"
#include "world/sprite/Sprite2DComponent.h"
#include "world/spatial/SpringArmComponent.h"
#include "world/navigation/NavAgentComponent.h"
#include "world/spatial/LODComponent.h"

#include <imgui.h>
#include <algorithm>
#include <cstring>

namespace lacrima::editor
{
    static constexpr float kRadToDeg = 57.2957795f;
    static constexpr float kDegToRad = 0.0174532925f;

    void PropertyInspector::Construct(EditorContext& ctx)
    {
        ImGui::Begin("Inspector", &m_isOpen);

        if (!ctx.HasSelection())
        {
            ImGui::TextDisabled("No entity selected.");
            ImGui::End();
            return;
        }

        lacrima::sim::SimulationWorld* world = ctx.World();
        if (!world)
        {
            ImGui::TextDisabled("No world loaded.");
            ImGui::End();
            return;
        }

        if (ctx.IsInPIE())
        {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.24f, 0.17f, 0.10f, 0.85f));
            ImGui::BeginChild("##PieWarn", ImVec2(0.0f, 36.0f), true);
            ImGui::TextColored(ImVec4(1.0f, 0.60f, 0.24f, 1.0f),
                               "PIE instance. Changes are discarded on Stop.");
            ImGui::EndChild();
            ImGui::PopStyleColor();
        }

        DrawEntityHeader(ctx);
        ImGui::Separator();

        DrawTransformSection(ctx);
        DrawVisualSection(ctx);
        DrawSprite2DSection(ctx);
        DrawSpringArmSection(ctx);
        DrawNavAgentSection(ctx);
        DrawLODSection(ctx);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        DrawAddComponentButton(ctx);

        ImGui::End();
    }

    void PropertyInspector::DrawEntityHeader(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();

        char nameBuf[64]{};
        std::string currentName = GetEntityDisplayName(*world, sel);
        std::strncpy(nameBuf, currentName.c_str(), sizeof(nameBuf) - 1);

        ImGui::SetNextItemWidth(-145.0f);
        if (ImGui::InputText("##EntityName", nameBuf, sizeof(nameBuf)))
        {
            sim::NameComponent* nc = world->Names().Get(sel);
            if (!nc)
                nc = &world->Names().Add(sel);
            nc->SetName(nameBuf);
            ctx.SetSceneDirty(true);
        }
        if (auto* tr = world->GetTransform(sel))
        {
            ImGui::SameLine();
            if (ImGui::Checkbox("Active", &tr->visible))
                ctx.SetSceneDirty(true);
        }
        ImGui::SameLine();
        ImGui::TextDisabled("#%u", sel.index);
    }

    void PropertyInspector::DrawTransformSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::TransformComponent* tr = world->GetTransform(sel);
        if (!tr) return;

        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto trackUndo = [&]()
            {
                if (ImGui::IsItemActivated())
                {
                    m_cachedTransformBeforeEdit = *tr;
                    m_editingTransform = true;
                }
                if (ImGui::IsItemDeactivatedAfterEdit() && m_editingTransform)
                {
                    m_editingTransform = false;
                    sim::TransformComponent oldTr = m_cachedTransformBeforeEdit;
                    sim::TransformComponent newTr = *tr;
                    ctx.SetSceneDirty(true);
                    if (ctx.Mode() == EditorMode::Edit)
                    {
                        ctx.ExecuteCommand({
                            "Edit Transform",
                            [world, sel, newTr]() { if (auto* t = world->GetTransform(sel)) *t = newTr; },
                            [world, sel, oldTr]() { if (auto* t = world->GetTransform(sel)) *t = oldTr; }
                        });
                    }
                }
            };

            float pos[3] = { tr->x, tr->y, tr->z };
            if (ImGui::DragFloat3("Position", pos, 0.1f))
            {
                tr->x = pos[0]; tr->y = pos[1]; tr->z = pos[2];
                ctx.SetSceneDirty(true);
            }
            trackUndo();

            float rotDeg[3] = { tr->pitch * kRadToDeg, tr->yaw * kRadToDeg, tr->roll * kRadToDeg };
            if (ImGui::DragFloat3("Rotation", rotDeg, 0.5f))
            {
                tr->pitch = rotDeg[0] * kDegToRad;
                tr->yaw   = rotDeg[1] * kDegToRad;
                tr->roll  = rotDeg[2] * kDegToRad;
                ctx.SetSceneDirty(true);
            }
            trackUndo();

            float scale[3] = { tr->scaleX, tr->scaleY, tr->scaleZ };
            if (ImGui::DragFloat3("Scale", scale, 0.05f, 0.01f, 100.0f))
            {
                tr->scaleX = std::max(0.01f, scale[0]);
                tr->scaleY = std::max(0.01f, scale[1]);
                tr->scaleZ = std::max(0.01f, scale[2]);
                ctx.SetSceneDirty(true);
            }
            trackUndo();
        }
    }

    void PropertyInspector::DrawVisualSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::VisualComponent* vis = world->Visuals().Get(sel);
        if (!vis) return;

        bool keepOpen = true;
        if (ImGui::CollapsingHeader("Visual Mesh", &keepOpen, ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (ImGui::ColorEdit4("Tint Color", vis->color))
                ctx.SetSceneDirty(true);

            const char* states[] = { "Idle", "Walk", "Interact" };
            int curState = static_cast<int>(vis->currentState);
            if (ImGui::Combo("Anim State", &curState, states, 3))
            {
                vis->currentState = static_cast<sim::AnimationState>(curState);
                ctx.SetSceneDirty(true);
            }

            if (ImGui::DragFloat("Playback Speed", &vis->playbackSpeed, 0.1f, 0.0f, 30.0f))
                ctx.SetSceneDirty(true);
            if (ImGui::Checkbox("Looping", &vis->isLooping))
                ctx.SetSceneDirty(true);

            ImGui::Text("Asset ID: %llu", static_cast<unsigned long long>(vis->assetPath.Value()));
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DND_ASSET_GLB"))
                {
                    const char* droppedPath = static_cast<const char*>(payload->Data);
                    vis->assetPath = StringID(droppedPath);
                    ctx.SetSceneDirty(true);
                }
                ImGui::EndDragDropTarget();
            }
        }
        if (!keepOpen)
        {
            world->Visuals().Remove(sel);
            ctx.SetSceneDirty(true);
        }
    }

    void PropertyInspector::DrawSprite2DSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::Sprite2DComponent* sp = world->Sprites().Get(sel);
        if (!sp) return;

        bool keepOpen = true;
        if (ImGui::CollapsingHeader("Sprite 2D", &keepOpen, ImGuiTreeNodeFlags_DefaultOpen))
        {
            float size[2] = { sp->width, sp->height };
            if (ImGui::DragFloat2("Size", size, 0.05f, 0.01f, 100.0f))
            {
                sp->width = size[0]; sp->height = size[1];
                ctx.SetSceneDirty(true);
            }
            float pivot[2] = { sp->pivotX, sp->pivotY };
            if (ImGui::DragFloat2("Pivot", pivot, 0.01f, 0.0f, 1.0f))
            {
                sp->pivotX = pivot[0]; sp->pivotY = pivot[1];
                ctx.SetSceneDirty(true);
            }
            float tint[4] = { sp->tintR, sp->tintG, sp->tintB, sp->tintA };
            if (ImGui::ColorEdit4("Sprite Tint", tint))
            {
                sp->tintR = tint[0]; sp->tintG = tint[1]; sp->tintB = tint[2]; sp->tintA = tint[3];
                ctx.SetSceneDirty(true);
            }
            if (ImGui::DragInt("Render Layer", &sp->renderLayer))
                ctx.SetSceneDirty(true);
            if (ImGui::Checkbox("Billboard", &sp->billboard))
                ctx.SetSceneDirty(true);
            ImGui::SameLine();
            if (ImGui::Checkbox("Pixel Perfect", &sp->pixelPerfect))
                ctx.SetSceneDirty(true);
            if (ImGui::Checkbox("Flip X", &sp->flipX))
                ctx.SetSceneDirty(true);
            ImGui::SameLine();
            if (ImGui::Checkbox("Flip Y", &sp->flipY))
                ctx.SetSceneDirty(true);
        }
        if (!keepOpen)
        {
            world->Sprites().Remove(sel);
            ctx.SetSceneDirty(true);
        }
    }

    void PropertyInspector::DrawSpringArmSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::SpringArmComponent* sa = world->SpringArms().Get(sel);
        if (!sa) return;

        bool keepOpen = true;
        if (ImGui::CollapsingHeader("Spring Arm", &keepOpen, ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (ImGui::DragFloat("Target Arm Length", &sa->targetArmLength, 0.1f, 0.1f, 50.0f))
                ctx.SetSceneDirty(true);
            if (ImGui::DragFloat("Min Length", &sa->minArmLength, 0.1f, 0.1f, sa->maxArmLength))
                ctx.SetSceneDirty(true);
            if (ImGui::DragFloat("Max Length", &sa->maxArmLength, 0.1f, sa->minArmLength, 100.0f))
                ctx.SetSceneDirty(true);
            if (ImGui::DragFloat("Camera Lag Speed", &sa->cameraLagSpeed, 0.25f, 0.0f, 50.0f))
                ctx.SetSceneDirty(true);
            if (ImGui::Checkbox("Enable Lag", &sa->enableCameraLag))
                ctx.SetSceneDirty(true);
            ImGui::SameLine();
            if (ImGui::Checkbox("Collision Test", &sa->doCollisionTest))
                ctx.SetSceneDirty(true);
        }
        if (!keepOpen)
        {
            world->SpringArms().Remove(sel);
            ctx.SetSceneDirty(true);
        }
    }

    void PropertyInspector::DrawNavAgentSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::NavAgentComponent* nav = world->NavAgents().Get(sel);
        if (!nav) return;

        bool keepOpen = true;
        if (ImGui::CollapsingHeader("Nav Agent", &keepOpen, ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (ImGui::DragFloat("Move Speed", &nav->moveSpeed, 0.1f, 0.0f, 50.0f))
                ctx.SetSceneDirty(true);
            if (ImGui::DragFloat("Path Radius", &nav->pathRadius, 0.05f, 0.05f, 10.0f))
                ctx.SetSceneDirty(true);
            ImGui::Text("State: %s", nav->hasPath ? "Moving" : "Idle");
            if (nav->hasPath && !nav->currentPath.empty())
            {
                const Vec3& goal = nav->currentPath.back();
                ImGui::Text("Goal: (%.2f, %.2f, %.2f)", goal.x, goal.y, goal.z);
                if (ImGui::SmallButton("Clear Path"))
                    nav->ClearPath();
            }
        }
        if (!keepOpen)
        {
            world->NavAgents().Remove(sel);
            ctx.SetSceneDirty(true);
        }
    }

    void PropertyInspector::DrawLODSection(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();
        sim::LODComponent* lod = world->LODs().Get(sel);
        if (!lod) return;

        bool keepOpen = true;
        if (ImGui::CollapsingHeader("LOD", &keepOpen))
        {
            ImGui::Text("Current LOD: %u", static_cast<unsigned>(lod->currentLOD));
            if (ImGui::Checkbox("Force LOD", &lod->forceLOD))
                ctx.SetSceneDirty(true);
            if (lod->forceLOD)
            {
                int lvl = static_cast<int>(lod->forcedLODLevel);
                if (ImGui::SliderInt("Forced Level", &lvl, 0, static_cast<int>(sim::LODComponent::kMaxLODs - 1)))
                {
                    lod->forcedLODLevel = static_cast<u8>(lvl);
                    ctx.SetSceneDirty(true);
                }
            }
            if (ImGui::DragFloat3("LOD Distances", lod->distances.data(), 0.5f, 1.0f, 500.0f))
                ctx.SetSceneDirty(true);
        }
        if (!keepOpen)
        {
            world->LODs().Remove(sel);
            ctx.SetSceneDirty(true);
        }
    }

    void PropertyInspector::DrawAddComponentButton(EditorContext& ctx)
    {
        sim::SimulationWorld* world = ctx.World();
        Entity sel = ctx.SelectedEntity();

        float availW = ImGui::GetContentRegionAvail().x;
        if (ImGui::Button("+ Add Component", ImVec2(availW, 28.0f)))
            ImGui::OpenPopup("AddComponentPopup");

        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            if (!world->Visuals().Has(sel) && ImGui::MenuItem("Visual Mesh"))
            {
                auto& vis = world->Visuals().Add(sel);
                vis.visualId = StringID("mesh");
                ctx.SetSceneDirty(true);
            }
            if (!world->Sprites().Has(sel) && ImGui::MenuItem("Sprite 2D"))
            {
                world->Sprites().Add(sel);
                ctx.SetSceneDirty(true);
            }
            if (!world->SpringArms().Has(sel) && ImGui::MenuItem("Spring Arm"))
            {
                world->SpringArms().Add(sel);
                ctx.SetSceneDirty(true);
            }
            if (!world->NavAgents().Has(sel) && ImGui::MenuItem("Nav Agent"))
            {
                world->NavAgents().Add(sel);
                ctx.SetSceneDirty(true);
            }
            if (!world->LODs().Has(sel) && ImGui::MenuItem("LOD"))
            {
                world->LODs().Add(sel);
                ctx.SetSceneDirty(true);
            }
            ImGui::EndPopup();
        }
    }
}
