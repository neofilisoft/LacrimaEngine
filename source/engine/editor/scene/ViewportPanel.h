// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorPanel.h"
#include "world/spatial/TransformComponent.h"
#include <ImGuizmo.h>

namespace lacrima::editor
{
    class ViewportPanel final : public EditorPanel
    {
    public:
        ViewportPanel() : EditorPanel("Viewport") {}

        void Init(EditorContext& ctx) override;
        void Construct(EditorContext& ctx) override;

    private:
        enum class CameraPreset { Perspective, Top, Front };

        void DrawCameraBar(EditorContext& ctx);
        void DrawGizmo(EditorContext& ctx, const float* viewMatrix, const float* projMatrix);
        void HandleViewportPicking(EditorContext& ctx, float vpX, float vpY, float vpW, float vpH);

        CameraPreset            m_cameraPreset = CameraPreset::Perspective;
        sim::TransformComponent m_gizmoStartTransform{};
        bool                    m_wasUsingGizmo = false;
    };
}
