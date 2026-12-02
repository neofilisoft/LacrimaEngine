// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UITypes.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace lacrima::ui
{
    enum class UIEventType : u8
    {
        PointerEnter = 0,
        PointerExit,
        PointerDown,
        PointerUp,
        PointerMove,
        Click,
        DoubleClick,
        FocusGained,
        FocusLost,
        KeyDown,
        KeyUp,
        TextInput,
        Scroll,
        DragBegin,
        DragMove,
        DragEnd,
        ValueChanged,
        Custom
    };

    struct UIEventData
    {
        UIEventType type = UIEventType::Custom;
        bool handled     = false;
        bool propagate   = true;

        virtual ~UIEventData() = default;
    };

    struct UIPointerEvent : UIEventData
    {
        UIVector2 position{};
        UIVector2 localPosition{};
        u8 button    = 0;
        bool isTouch = false;
    };

    struct UIKeyEvent : UIEventData
    {
        i32 keyCode   = 0;
        u16 modifiers = 0;
        bool isRepeat = false;
    };

    struct UITextInputEvent : UIEventData
    {
        std::string text;
    };

    struct UIScrollEvent : UIEventData
    {
        f32 deltaX = 0.0f;
        f32 deltaY = 0.0f;
    };

    struct UIDragEvent : UIEventData
    {
        UIVector2 position{};
        UIVector2 delta{};
    };

    using UIVariantValue = std::variant<bool, i64, f64, std::string>;

    struct UIValueChangedEvent : UIEventData
    {
        UIVariantValue newValue;
    };

    using UIEventCallback = std::function<void(UIEventData&)>;

    class UIEventDispatcher
    {
    public:
        u64 AddListener(UIEventType type, UIEventCallback callback)
        {
            const u64 id = ++m_nextId;
            m_listeners[type].push_back({ id, std::move(callback) });
            return id;
        }

        void RemoveListener(UIEventType type, u64 listenerId)
        {
            auto it = m_listeners.find(type);
            if (it == m_listeners.end()) return;

            auto& vec = it->second;
            for (usize i = 0; i < vec.size(); ++i)
            {
                if (vec[i].id == listenerId)
                {
                    vec.erase(vec.begin() + static_cast<isize>(i));
                    return;
                }
            }
        }

        void RemoveAllListeners(UIEventType type)
        {
            m_listeners.erase(type);
        }

        void Clear()
        {
            m_listeners.clear();
        }

        void Dispatch(UIEventData& event) const
        {
            auto it = m_listeners.find(event.type);
            if (it == m_listeners.end()) return;

            // Snapshot list in case callbacks mutate listeners during dispatch.
            const auto listenersCopy = it->second;
            for (const auto& entry : listenersCopy)
            {
                if (entry.callback)
                {
                    entry.callback(event);
                }
                if (event.handled && !event.propagate)
                {
                    break;
                }
            }
        }

    private:
        struct ListenerEntry
        {
            u64 id = 0;
            UIEventCallback callback;
        };

        std::unordered_map<UIEventType, std::vector<ListenerEntry>> m_listeners;
        u64 m_nextId = 0;
    };
}
