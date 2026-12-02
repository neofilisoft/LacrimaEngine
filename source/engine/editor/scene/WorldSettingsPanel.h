// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorPanel.h"

namespace lacrima::editor
{
    class WorldSettingsPanel final : public EditorPanel
    {
    public:
        WorldSettingsPanel() : EditorPanel("World") {}
        void Construct(EditorContext& ctx) override;
    };
}
