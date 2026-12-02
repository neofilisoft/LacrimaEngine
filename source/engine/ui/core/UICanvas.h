// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"

#include <SDL3/SDL_events.h>

#include <memory>
#include <vector>

namespace lacrima::ui
{
    class UIRenderer;

    class UICanvas
    {
    public:
        UICanvas();
        ~UICanvas() = default;

        UINode* GetRoot() { return m_root.get(); }
        const UINode* GetRoot() const { return m_root.get(); }

        void SetViewportSize(u32 pixelWidth, u32 pixelHeight, f32 dpiScale = 1.0f);
        u32 GetPixelWidth() const { return m_pixelWidth; }
        u32 GetPixelHeight() const { return m_pixelHeight; }
        f32 GetDpiScale() const { return m_dpiScale; }

        void UpdateLayout();
        void Draw(UIRenderer& renderer);

        // Processes an SDL event and routes pointer/keyboard/text/scroll to the tree.
        // Returns true if the UI consumed the event.
        bool ProcessSDLEvent(const SDL_Event& ev);

        // Focus management
        void SetFocus(UINode* node);
        UINode* GetFocusedNode() const { return m_focusedNode; }
        void FocusNext();
        void FocusPrevious();

    private:
        void CollectFocusableNodes(UINode* node, std::vector<UINode*>& out) const;

        std::unique_ptr<UINode> m_root;
        u32 m_pixelWidth  = 1280;
        u32 m_pixelHeight = 720;
        f32 m_dpiScale    = 1.0f;

        UINode* m_hoveredNode = nullptr;
        UINode* m_focusedNode = nullptr;
        UINode* m_pressedNode = nullptr;
    };
}
