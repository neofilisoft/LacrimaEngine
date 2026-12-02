// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorPanel.h"
#include "simulation/spatial/TransformComponent.h"
#include <ImGuizmo.h>

namespace lacrima::editor
{
    enum class GizmoMode
    {
        Select,
        Translate,
        Rotate,
        Scale,
    };

    class ViewportPanel final : public EditorPanel
    {
    public:
        ViewportPanel() : EditorPanel("Viewport") {}

        void Init(EditorContext& ctx) override;
        void Construct(EditorContext& ctx) override;

    private:
        void DrawToolbar(EditorContext& ctx);
        void DrawGizmo(EditorContext& ctx, const float* viewMatrix, const float* projMatrix);
        void HandleViewportPicking(EditorContext& ctx, float vpX, float vpY, float vpW, float vpH);

        GizmoMode m_gizmoMode  = GizmoMode::Translate;
        bool      m_localSpace = true;
        bool      m_showGrid   = true;
        bool      m_showStats  = true;

        sim::TransformComponent m_gizmoStartTransform{};
        bool                    m_wasUsingGizmo = false;
    };
}
