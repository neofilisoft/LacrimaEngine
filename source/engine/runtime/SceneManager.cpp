// Copyright Neofilisoft. All Rights Reserved.
#include "runtime/SceneManager.h"

#include "core/config/Config.h"
#include "core/logging/Logger.h"
#include "runtime/EventBus.h"

#include <algorithm>

namespace lacrima
{
    SceneManager::SceneManager(EventBus* eventBus)
        : m_eventBus(eventBus)
    {
    }

    void SceneManager::SetHandlers(SceneLoadHandler onLoad, SceneUnloadHandler onUnload)
    {
        m_onLoad   = std::move(onLoad);
        m_onUnload = std::move(onUnload);
    }

    bool SceneManager::RegisterScene(SceneDescriptor desc)
    {
        if (desc.name.empty() && !static_cast<bool>(desc.id)) return false;
        if (!static_cast<bool>(desc.id)) desc.id = StringID(desc.name);
        m_registry[desc.id] = std::move(desc);
        return true;
    }

    bool SceneManager::RegisterScenesFromManifest(const std::string& manifestIniPath)
    {
        ConfigLayer layer;
        if (!layer.LoadFromFile(manifestIniPath))
        {
            LACRIMA_LOG_ERROR(LogCategory::Core, "SceneManager: failed to load manifest {}", manifestIniPath);
            return false;
        }

        for (const std::string& section : layer.GetSectionNames())
        {
            if (section.rfind("scene.", 0) != 0) continue;

            SceneDescriptor desc{};
            desc.name = section.substr(6);
            desc.id   = StringID(desc.name);

            if (const ConfigValue* p = layer.Find(section, "path"))
            {
                if (const auto* s = std::get_if<std::string>(p)) desc.assetPath = *s;
            }
            if (const ConfigValue* l = layer.Find(section, "loading_overlay"))
            {
                if (const auto* s = std::get_if<std::string>(l)) desc.loadingOverlayName = *s;
            }

            RegisterScene(std::move(desc));
        }
        return true;
    }

    const SceneDescriptor* SceneManager::FindDescriptor(StringID sceneId) const
    {
        auto it = m_registry.find(sceneId);
        return it != m_registry.end() ? &it->second : nullptr;
    }

    bool SceneManager::RequestLoadScene(StringID sceneId, SceneLoadMode mode)
    {
        if (!FindDescriptor(sceneId))
        {
            LACRIMA_LOG_ERROR(LogCategory::Core, "SceneManager: unknown scene ID {}", sceneId.Value());
            return false;
        }
        m_queue.push_back({ false, sceneId, mode });
        return true;
    }

    bool SceneManager::RequestUnloadScene(StringID sceneId)
    {
        if (!IsSceneLoaded(sceneId)) return false;
        m_queue.push_back({ true, sceneId, SceneLoadMode::Additive });
        return true;
    }

    void SceneManager::Update(f64 /*deltaSeconds*/)
    {
        if (m_queue.empty())
        {
            m_phase    = SceneTransitionPhase::Idle;
            m_progress = 1.0f;
            return;
        }

        const PendingRequest req = m_queue.front();
        m_queue.erase(m_queue.begin());

        if (req.isUnload)
        {
            m_phase    = SceneTransitionPhase::Unloading;
            m_progress = 0.25f;

            if (const SceneDescriptor* desc = FindDescriptor(req.sceneId))
            {
                if (m_onUnload) m_onUnload(*desc);
                m_loadedScenes.erase(std::remove(m_loadedScenes.begin(), m_loadedScenes.end(), req.sceneId),
                                     m_loadedScenes.end());
                if (m_activeSceneId == req.sceneId)
                {
                    m_activeSceneId = m_loadedScenes.empty() ? StringID{} : m_loadedScenes.back();
                }
                if (m_eventBus)
                {
                    m_eventBus->Publish(SceneUnloadedEvent{ desc->id, desc->name });
                }
            }
            m_phase    = SceneTransitionPhase::Idle;
            m_progress = 1.0f;
            return;
        }

        if (req.mode == SceneLoadMode::Single)
        {
            m_phase    = SceneTransitionPhase::Unloading;
            m_progress = 0.2f;
            const auto existing = m_loadedScenes;
            for (const StringID& oldId : existing)
            {
                if (const SceneDescriptor* oldDesc = FindDescriptor(oldId))
                {
                    if (m_onUnload) m_onUnload(*oldDesc);
                    if (m_eventBus) m_eventBus->Publish(SceneUnloadedEvent{ oldDesc->id, oldDesc->name });
                }
            }
            m_loadedScenes.clear();
            m_activeSceneId = StringID{};
        }

        const SceneDescriptor* targetDesc = FindDescriptor(req.sceneId);
        if (!targetDesc)
        {
            m_phase    = SceneTransitionPhase::Idle;
            m_progress = 1.0f;
            return;
        }

        m_phase    = SceneTransitionPhase::Loading;
        m_progress = 0.6f;

        const bool ok = m_onLoad ? m_onLoad(*targetDesc) : true;
        if (ok)
        {
            m_phase    = SceneTransitionPhase::Activating;
            m_progress = 0.9f;
            if (!IsSceneLoaded(req.sceneId))
            {
                m_loadedScenes.push_back(req.sceneId);
            }
            m_activeSceneId = req.sceneId;
            if (m_eventBus)
            {
                m_eventBus->Publish(SceneLoadedEvent{ targetDesc->id, targetDesc->name, req.mode });
            }
            LACRIMA_LOG_INFO(LogCategory::Core, "SceneManager: loaded scene '{}'", targetDesc->name);
        }

        m_phase    = SceneTransitionPhase::Idle;
        m_progress = 1.0f;
    }

    bool SceneManager::IsSceneLoaded(StringID sceneId) const
    {
        return std::find(m_loadedScenes.begin(), m_loadedScenes.end(), sceneId) != m_loadedScenes.end();
    }
}
