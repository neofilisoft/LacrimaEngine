// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/SceneOutliner.h"
#include "editor/core/EditorContext.h"
#include "editor/core/EditorEntityUtils.h"
#include "world/world/SimulationWorld.h"

#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

namespace lacrima::editor
{
    static void DrawCreateEntityMenuItems(EditorContext& ctx)
    {
        if (ImGui::MenuItem("Empty Entity"))  CreateEntityWithUndo(ctx, EntityPreset::Empty);
        if (ImGui::MenuItem("Mesh Entity"))   CreateEntityWithUndo(ctx, EntityPreset::Mesh);
        if (ImGui::MenuItem("Sprite 2D"))     CreateEntityWithUndo(ctx, EntityPreset::Sprite2D);
        if (ImGui::MenuItem("Camera Rig"))    CreateEntityWithUndo(ctx, EntityPreset::CameraArm);
        if (ImGui::MenuItem("Nav Agent"))     CreateEntityWithUndo(ctx, EntityPreset::NavAgent);
    }

    void SceneOutliner::Init(EditorContext& ctx)
    {
        (void)ctx;
        std::memset(m_searchBuf, 0, sizeof(m_searchBuf));
    }

    void SceneOutliner::Construct(EditorContext& ctx)
    {
        ImGui::Begin("Outliner", &m_isOpen);

        // Top toolbar: + Create button + Search filter
        if (ImGui::Button("+ Create"))
            ImGui::OpenPopup("CreateEntityPopup");

        if (ImGui::BeginPopup("CreateEntityPopup"))
        {
            DrawCreateEntityMenuItems(ctx);
            ImGui::EndPopup();
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(-95.0f);
        ImGui::InputTextWithHint("##search", "Search entities...", m_searchBuf, sizeof(m_searchBuf));
        ImGui::SameLine();
        ImGui::TextDisabled(ctx.IsInPIE() ? "PIE (live)" : "Editor");
        ImGui::Separator();

        lacrima::sim::SimulationWorld* world = ctx.World();
        if (!world)
        {
            ImGui::TextDisabled("No world loaded.");
            ImGui::End();
            return;
        }

        // Entity count badge
        usize liveCount = world->LiveEntityCount();
        ImGui::TextDisabled("Entities: %zu", liveCount);
        ImGui::Separator();

        std::string searchLower = m_searchBuf;
        std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        // Copy entity list before drawing rows so context-menu Delete/Duplicate
        // doesn't mutate the ComponentArray while iterating it.
        struct RowItem { Entity entity; std::string label; };
        std::vector<RowItem> rows;
        rows.reserve(liveCount);

        world->Transforms().ForEach([&](lacrima::Entity entity, auto& /*transform*/)
        {
            std::string label = GetEntityDisplayName(*world, entity);
            if (!searchLower.empty())
            {
                std::string labelLower = label;
                std::transform(labelLower.begin(), labelLower.end(), labelLower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (labelLower.find(searchLower) == std::string::npos)
                    return;
            }
            rows.push_back({ entity, std::move(label) });
        });

        ImGui::BeginChild("##outliner_list", ImVec2(0, 0), false);
        for (const auto& row : rows)
        {
            DrawEntityRow(ctx, row.entity, row.label);
        }

        // Right-click on empty area creates new entities
        if (ImGui::BeginPopupContextWindow("##OutlinerEmptyCtx",
                ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
        {
            DrawCreateEntityMenuItems(ctx);
            ImGui::EndPopup();
        }
        ImGui::EndChild();

        ImGui::End();
    }

    void SceneOutliner::DrawEntityRow(EditorContext& ctx, lacrima::Entity entity, const std::string& label)
    {
        bool isSelected = (ctx.SelectedEntity() == entity);

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Leaf
                                 | ImGuiTreeNodeFlags_SpanAvailWidth
                                 | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        if (isSelected)
            flags |= ImGuiTreeNodeFlags_Selected;

        ImGui::PushID(static_cast<int>(entity.index));
        sim::SimulationWorld* world = ctx.World();
        sim::TransformComponent* tr = world ? world->GetTransform(entity) : nullptr;
        const bool isVisible = tr ? tr->visible : true;

        std::string displayLabel = label + "##row";
        if (!isVisible) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.55f, 0.7f));
        ImGui::TreeNodeEx(displayLabel.c_str(), flags);
        if (!isVisible) ImGui::PopStyleColor();

        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            ctx.Select(entity);
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            if (tr)
                ctx.Camera().SetFocalPoint(Vec3(tr->x, tr->y, tr->z));
        }

        // Right-aligned visibility toggle button
        if (tr)
        {
            const float avail = ImGui::GetContentRegionMax().x;
            ImGui::SameLine(avail - 26.0f);
            if (ImGui::SmallButton(isVisible ? "o##vis" : "-##vis"))
            {
                tr->visible = !tr->visible;
                ctx.SetSceneDirty(true);
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(isVisible ? "Hide entity" : "Show entity");
        }

        if (ImGui::BeginPopupContextItem())
        {
            ctx.Select(entity);
            if (ImGui::MenuItem("Focus Camera", "F"))
            {
                if (auto* world = ctx.World())
                {
                    if (const auto* tr = world->GetTransform(entity))
                        ctx.Camera().SetFocalPoint(Vec3(tr->x, tr->y, tr->z));
                }
            }
            if (ImGui::MenuItem("Duplicate", "Ctrl+D"))
            {
                DuplicateEntityWithUndo(ctx, entity);
            }
            if (ImGui::MenuItem("Delete", "Del"))
            {
                DeleteEntityWithUndo(ctx, entity);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Deselect"))
                ctx.ClearSelection();
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
}
