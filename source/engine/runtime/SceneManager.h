// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/string/StringID.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima
{
    class EventBus;

    enum class SceneLoadMode : u8
    {
        Single = 0,   // Unloads all currently loaded scenes before loading target
        Additive = 1  // Loads alongside existing scenes
    };

    enum class SceneTransitionPhase : u8
    {
        Idle = 0,
        Unloading,
        Loading,
        Activating
    };

    struct SceneDescriptor
    {
        StringID id;
        std::string name;
        std::string assetPath;
        std::string loadingOverlayName;
    };

    struct SceneLoadedEvent
    {
        StringID sceneId;
        std::string sceneName;
        SceneLoadMode mode = SceneLoadMode::Single;
    };

    struct SceneUnloadedEvent
    {
        StringID sceneId;
        std::string sceneName;
    };

    using SceneLoadHandler   = std::function<bool(const SceneDescriptor&)>;
    using SceneUnloadHandler = std::function<void(const SceneDescriptor&)>;

    class SceneManager
    {
    public:
        explicit SceneManager(EventBus* eventBus = nullptr);

        void SetEventBus(EventBus* eventBus) { m_eventBus = eventBus; }
        void SetHandlers(SceneLoadHandler onLoad, SceneUnloadHandler onUnload);

        bool RegisterScene(SceneDescriptor desc);
        bool RegisterScenesFromManifest(const std::string& manifestIniPath);
        const SceneDescriptor* FindDescriptor(StringID sceneId) const;

        bool RequestLoadScene(StringID sceneId, SceneLoadMode mode = SceneLoadMode::Single);
        bool RequestUnloadScene(StringID sceneId);

        // Advances staged transitions (Unloading -> Loading -> Activating -> Idle).
        void Update(f64 deltaSeconds);

        bool IsSceneLoaded(StringID sceneId) const;
        StringID GetActiveSceneId() const { return m_activeSceneId; }
        const std::vector<StringID>& GetLoadedScenes() const { return m_loadedScenes; }
        SceneTransitionPhase GetTransitionPhase() const { return m_phase; }
        f32 GetTransitionProgress() const { return m_progress; }

    private:
        struct PendingRequest
        {
            bool isUnload = false;
            StringID sceneId;
            SceneLoadMode mode = SceneLoadMode::Single;
        };

        EventBus* m_eventBus = nullptr;
        SceneLoadHandler m_onLoad;
        SceneUnloadHandler m_onUnload;

        std::unordered_map<StringID, SceneDescriptor> m_registry;
        std::vector<StringID> m_loadedScenes;
        StringID m_activeSceneId;

        std::vector<PendingRequest> m_queue;
        SceneTransitionPhase m_phase = SceneTransitionPhase::Idle;
        f32 m_progress = 1.0f;
    };
}
