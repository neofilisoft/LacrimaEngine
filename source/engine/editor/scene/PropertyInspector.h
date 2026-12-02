// Copyright Neofilisoft. All Rights Reserved.
#pragma once
// ---------------------------------------------------------------------------
// editor/scene/PropertyInspector.h
//
// Inspector panel - displays and edits components of the selected entity
// with Undo/Redo support, component removal, and + Add Component menu.
// ---------------------------------------------------------------------------

#include "editor/core/EditorPanel.h"
#include "simulation/spatial/TransformComponent.h"

namespace lacrima::editor
{
    class PropertyInspector final : public EditorPanel
    {
    public:
        PropertyInspector() : EditorPanel("Inspector") {}

        void Construct(EditorContext& ctx) override;

    private:
        void DrawEntityHeader(EditorContext& ctx);
        void DrawTransformSection(EditorContext& ctx);
        void DrawVisualSection(EditorContext& ctx);
        void DrawSprite2DSection(EditorContext& ctx);
        void DrawSpringArmSection(EditorContext& ctx);
        void DrawNavAgentSection(EditorContext& ctx);
        void DrawLODSection(EditorContext& ctx);
        void DrawAddComponentButton(EditorContext& ctx);

        sim::TransformComponent m_cachedTransformBeforeEdit{};
        bool                    m_editingTransform = false;
    };
}
