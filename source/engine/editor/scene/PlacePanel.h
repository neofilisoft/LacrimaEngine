// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorPanel.h"

namespace lacrima::editor
{
    class PlacePanel final : public EditorPanel
    {
    public:
        PlacePanel() : EditorPanel("Place") {}
        void Construct(EditorContext& ctx) override;
    };
}
