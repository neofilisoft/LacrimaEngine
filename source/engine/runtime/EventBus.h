// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <any>
#include <functional>
#include <mutex>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace lacrima
{
    // Type-safe, thread-safe Event Bus owned by a runtime/world context.
    // Supports immediate Publish<T>() and deferred Queue<T>() + FlushQueue().
    class EventBus
    {
    public:
        EventBus() = default;
        ~EventBus() = default;

        EventBus(const EventBus&) = delete;
        EventBus& operator=(const EventBus&) = delete;

        template <typename EventT>
        u64 Subscribe(std::function<void(const EventT&)> handler)
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            const u64 id = m_nextListenerId++;
            const std::type_index typeIdx(typeid(EventT));

            auto wrapper = [fn = std::move(handler)](const std::any& payload) {
                if (fn)
                {
                    fn(std::any_cast<const EventT&>(payload));
                }
            };

            m_subscribers[typeIdx].push_back({ id, std::move(wrapper) });
            return id;
        }

        template <typename EventT>
        void Unsubscribe(u64 listenerId)
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto it = m_subscribers.find(std::type_index(typeid(EventT)));
            if (it == m_subscribers.end()) return;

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

        template <typename EventT>
        void Publish(const EventT& event) const
        {
            std::vector<SubscriberEntry> snapshot;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                auto it = m_subscribers.find(std::type_index(typeid(EventT)));
                if (it == m_subscribers.end()) return;
                snapshot = it->second;
            }

            const std::any wrapped(event);
            for (const auto& entry : snapshot)
            {
                if (entry.callback)
                {
                    entry.callback(wrapped);
                }
            }
        }

        template <typename EventT>
        void Queue(EventT event)
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            const std::type_index typeIdx(typeid(EventT));
            m_queuedEvents.push_back({ typeIdx, std::any(std::move(event)) });
        }

        void FlushQueue()
        {
            std::vector<QueuedEvent> toDispatch;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                toDispatch.swap(m_queuedEvents);
            }

            for (const auto& queued : toDispatch)
            {
                std::vector<SubscriberEntry> snapshot;
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    auto it = m_subscribers.find(queued.type);
                    if (it == m_subscribers.end()) continue;
                    snapshot = it->second;
                }

                for (const auto& entry : snapshot)
                {
                    if (entry.callback)
                    {
                        entry.callback(queued.payload);
                    }
                }
            }
        }

        void Clear()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscribers.clear();
            m_queuedEvents.clear();
        }

    private:
        struct SubscriberEntry
        {
            u64 id = 0;
            std::function<void(const std::any&)> callback;
        };

        struct QueuedEvent
        {
            std::type_index type;
            std::any payload;
        };

        mutable std::mutex m_mutex;
        std::unordered_map<std::type_index, std::vector<SubscriberEntry>> m_subscribers;
        std::vector<QueuedEvent> m_queuedEvents;
        u64 m_nextListenerId = 1;
    };
}
