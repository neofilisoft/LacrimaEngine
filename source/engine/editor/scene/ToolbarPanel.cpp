// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/ToolbarPanel.h"
#include "editor/core/EditorContext.h"
#include <imgui.h>

namespace lacrima::editor
{
    void ToolbarPanel::Init(EditorContext& ctx)
    {
        (void)ctx;
    }

    void ToolbarPanel::Construct(EditorContext& ctx)
    {
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration
                               | ImGuiWindowFlags_NoScrollWithMouse
                               | ImGuiWindowFlags_NoTitleBar;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

        if (ImGui::Begin(Title().c_str(), &m_isOpen, flags))
        {
            const EditorMode mode      = ctx.Mode();
            const bool       isEditing = (mode == EditorMode::Edit);
            const bool       isPlaying = (mode == EditorMode::Play);
            const bool       isPaused  = (mode == EditorMode::Paused || mode == EditorMode::Stepping);
            const bool       inPIE     = !isEditing;

            // ---- File / History buttons (disabled during PIE) ----
            if (inPIE) ImGui::BeginDisabled();
            if (ImGui::Button("Save"))
                ctx.RequestSaveScene();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Save Scene (Ctrl+S)");

            ImGui::SameLine(0, 4);
            if (!ctx.CanUndo()) ImGui::BeginDisabled();
            if (ImGui::Button("Undo")) ctx.Undo();
            if (!ctx.CanUndo()) ImGui::EndDisabled();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Undo (Ctrl+Z)");

            ImGui::SameLine(0, 4);
            if (!ctx.CanRedo()) ImGui::BeginDisabled();
            if (ImGui::Button("Redo")) ctx.Redo();
            if (!ctx.CanRedo()) ImGui::EndDisabled();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Redo (Ctrl+Y)");
            if (inPIE) ImGui::EndDisabled();

            ImGui::SameLine(0, 12);
            ImGui::TextDisabled("|");
            ImGui::SameLine(0, 12);

            // ---- Transform Tool buttons (Select / Move / Rotate / Scale / Snap) ----
            if (inPIE) ImGui::BeginDisabled();
            auto toolBtn = [&](const char* label, GizmoMode gm, const char* tip)
            {
                const bool active = (ctx.GetGizmoMode() == gm);
                if (active)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.27f, 0.34f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.35f, 0.44f, 1.0f));
                }
                if (ImGui::Button(label))
                    ctx.SetGizmoMode(gm);
                if (active) ImGui::PopStyleColor(2);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
                ImGui::SameLine(0, 3);
            };

            toolBtn("Select", GizmoMode::Select,    "Select (Q)");
            toolBtn("Move",   GizmoMode::Translate, "Move (W)");
            toolBtn("Rotate", GizmoMode::Rotate,    "Rotate (E)");
            toolBtn("Scale",  GizmoMode::Scale,     "Scale (R)");

            const bool snapOn = ctx.IsSnapEnabled();
            if (snapOn)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.27f, 0.34f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.35f, 0.44f, 1.0f));
            }
            if (ImGui::Button("Snap"))
                ctx.ToggleSnap();
            if (snapOn) ImGui::PopStyleColor(2);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Toggle Grid Snap (or hold Ctrl)");
            if (inPIE) ImGui::EndDisabled();

            ImGui::SameLine(0, 12);
            ImGui::TextDisabled("|");
            ImGui::SameLine(0, 12);

            // ---- PIE Controls (Play / Pause / Step / Stop) ----
            if (isPlaying)
            {
                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(1.00f, 0.60f, 0.24f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.68f, 0.35f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.09f, 0.07f, 0.04f, 1.0f));
            }
            if (isPlaying) ImGui::BeginDisabled();
            if (ImGui::Button("> Play"))
                ctx.PIEPlay();
            if (isPlaying) ImGui::EndDisabled();
            if (isPlaying) ImGui::PopStyleColor(3);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(isEditing ? "Play in Editor" : "Resume PIE");

            ImGui::SameLine(0, 4);
            if (!inPIE) ImGui::BeginDisabled();
            if (isPaused)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.65f, 0.15f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text,   ImVec4(0.10f, 0.08f, 0.03f, 1.0f));
            }
            if (ImGui::Button("|| Pause"))
                ctx.PIEPause();
            if (isPaused) ImGui::PopStyleColor(2);
            if (!inPIE) ImGui::EndDisabled();

            ImGui::SameLine(0, 4);
            const bool canStep = isPaused || isEditing;
            if (!canStep) ImGui::BeginDisabled();
            if (ImGui::Button("|> Step"))
                ctx.PIEStep();
            if (!canStep) ImGui::EndDisabled();

            ImGui::SameLine(0, 4);
            if (isEditing) ImGui::BeginDisabled();
            if (ImGui::Button("[] Stop"))
                ctx.PIEStop();
            if (isEditing) ImGui::EndDisabled();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Stop PIE (Esc)");

            // ---- Right-aligned FPS + Mode Badge ----
            const float fps = ImGui::GetIO().Framerate;
            const char* badgeText = isEditing ? "EDIT" : (isPaused ? "PAUSED" : "PLAY");
            char fpsBuf[32];
            std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f fps", fps);

            const float badgeW = ImGui::CalcTextSize(badgeText).x + 20.0f;
            const float fpsW   = ImGui::CalcTextSize(fpsBuf).x + 12.0f;
            const float rightX = ImGui::GetWindowWidth() - badgeW - fpsW - 12.0f;
            if (rightX > ImGui::GetCursorPosX())
                ImGui::SameLine(rightX);
            else
                ImGui::SameLine();

            ImGui::TextDisabled("%s", fpsBuf);
            ImGui::SameLine(0, 8);

            if (inPIE)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.00f, 0.60f, 0.24f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text,   ImVec4(0.09f, 0.07f, 0.04f, 1.0f));
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.17f, 0.22f, 1.0f));
            }
            ImGui::SmallButton(badgeText);
            ImGui::PopStyleColor(inPIE ? 2 : 1);
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
    }
}
