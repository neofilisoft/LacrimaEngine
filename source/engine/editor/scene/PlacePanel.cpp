// Copyright Neofilisoft. All Rights Reserved.
#include "editor/scene/PlacePanel.h"
#include "editor/core/EditorContext.h"
#include "editor/core/EditorEntityUtils.h"
#include <imgui.h>

namespace lacrima::editor
{
    void PlacePanel::Construct(EditorContext& ctx)
    {
        ImGui::Begin("Place", &m_isOpen);

        const float availW = ImGui::GetContentRegionAvail().x;
        const float colW = (availW - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        const ImVec2 btnSize(colW > 60.0f ? colW : 60.0f, 30.0f);

        struct PresetBtn { const char* label; EntityPreset preset; };
        const PresetBtn buttons[] = {
            { "+ Mesh",       EntityPreset::Mesh },
            { "+ Sprite 2D",  EntityPreset::Sprite2D },
            { "+ Camera Rig", EntityPreset::CameraArm },
            { "+ Nav Agent",  EntityPreset::NavAgent },
            { "+ Empty",      EntityPreset::Empty },
        };

        for (int i = 0; i < 5; ++i)
        {
            if (i % 2 == 1) ImGui::SameLine();
            if (ImGui::Button(buttons[i].label, btnSize))
            {
                CreateEntityWithUndo(ctx, buttons[i].preset);
            }
        }

        ImGui::End();
    }
}
