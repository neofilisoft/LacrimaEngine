// Copyright Neofilisoft. All Rights Reserved.
#include "editor/profiling/StatsPanel.h"
#include "editor/core/EditorContext.h"
#include "world/world/SimulationWorld.h"
#include <imgui.h>

namespace lacrima::editor
{
    void StatsPanel::Construct(EditorContext& ctx)
    {
        ImGui::Begin("Stats", &m_isOpen);

        ImGuiIO& io = ImGui::GetIO();
        const float fps = io.Framerate;
        const float ms  = (fps > 0.0f) ? (1000.0f / fps) : 0.0f;

        auto* world = ctx.World();
        const usize entCount = world ? world->LiveEntityCount() : 0;

        usize visualCount = 0;
        usize spriteCount = 0;
        if (world)
        {
            world->Visuals().ForEach([&](Entity, auto&) { ++visualCount; });
            world->Sprites().ForEach([&](Entity, auto&) { ++spriteCount; });
        }

        const char* worldLabel = !ctx.IsInPIE() ? "Editor"
                               : ctx.IsPaused()  ? "PIE (paused)"
                                                 : "PIE (live)";
        const Vec3 camPos = ctx.Camera().GetPosition();

        if (ImGui::BeginTable("##statbox", 2, ImGuiTableFlags_SizingStretchProp))
        {
            auto row = [](const char* k, const char* fmt, ...)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextDisabled("%s", k);
                ImGui::TableSetColumnIndex(1);
                va_list args;
                va_start(args, fmt);
                ImGui::TextV(fmt, args);
                va_end(args);
            };

            row("FPS", "%.0f", fps);
            row("Frame time", "%.2f ms", ms);
            row("Entities", "%zu", entCount);
            row("Meshes / Sprites", "%zu / %zu", visualCount, spriteCount);
            row("World", "%s", worldLabel);
            row("Camera distance", "%.1f", ctx.Camera().GetDistance());
            row("Camera position", "(%.1f, %.1f, %.1f)", camPos.x, camPos.y, camPos.z);

            ImGui::EndTable();
        }

        ImGui::End();
    }
}
