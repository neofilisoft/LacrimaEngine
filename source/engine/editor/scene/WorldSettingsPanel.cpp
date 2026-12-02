// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/WorldSettingsPanel.h"
#include "editor/core/EditorContext.h"
#include "world/world/SimulationWorld.h"
#include <imgui.h>

namespace lacrima::editor
{
    void WorldSettingsPanel::Construct(EditorContext& ctx)
    {
        ImGui::Begin("World", &m_isOpen);

        if (ImGui::CollapsingHeader("Viewport", ImGuiTreeNodeFlags_DefaultOpen))
        {
            bool showGrid = ctx.ShowGrid();
            if (ImGui::Checkbox("Show grid", &showGrid))
                ctx.SetShowGrid(showGrid);

            float sunAngle = ctx.SunAngle();
            if (ImGui::SliderFloat("Sun angle", &sunAngle, 0.0f, 360.0f, "%.0f deg"))
                ctx.SetSunAngle(sunAngle);

            const char* themes[] = { "Dark", "Light" };
            int curTheme = (ctx.Theme() == EditorTheme::Light) ? 1 : 0;
            if (ImGui::Combo("Theme", &curTheme, themes, 2))
                ctx.SetTheme(curTheme == 1 ? EditorTheme::Light : EditorTheme::Dark);
        }

        if (ImGui::CollapsingHeader("Snap Settings", ImGuiTreeNodeFlags_DefaultOpen))
        {
            bool snap = ctx.IsSnapEnabled();
            if (ImGui::Checkbox("Enable grid snap", &snap))
                ctx.SetSnapEnabled(snap);
            ImGui::TextDisabled("Translate: 0.5m | Rotate: 15 deg | Scale: 0.25");
        }

        if (ImGui::CollapsingHeader("World Info", ImGuiTreeNodeFlags_DefaultOpen))
        {
            const char* worldType = ctx.IsInPIE()
                ? (ctx.IsPaused() ? "PIE World (paused)" : "PIE World (live)")
                : "Editor World";
            ImGui::Text("Active: %s", worldType);
            if (auto* w = ctx.World())
                ImGui::Text("Live Entities: %zu", w->LiveEntityCount());
        }

        ImGui::End();
    }
}
