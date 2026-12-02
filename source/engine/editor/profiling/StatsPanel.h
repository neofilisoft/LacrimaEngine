// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorPanel.h"

namespace lacrima::editor
{
    class StatsPanel final : public EditorPanel
    {
    public:
        StatsPanel() : EditorPanel("Stats") {}
        void Construct(EditorContext& ctx) override;
    };
}
