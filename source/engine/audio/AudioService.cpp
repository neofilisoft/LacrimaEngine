// Copyright Neofilisoft. All Rights Reserved.
#include "audio/AudioService.h"

#include "audio/MiddlewareBackends.h"
#include "audio/MiniaudioBackend.h"
#include "core/logging/Logger.h"

namespace lacrima::audio
{
    bool AudioMiddlewareRouter::RegisterBackend(std::unique_ptr<IAudioBackend> backend)
    {
        if (!backend) return false;
        const AudioBackendKind kind = backend->GetKind();
        m_backends[kind] = std::move(backend);
        return true;
    }

    void AudioMiddlewareRouter::SetDefaultBackend(AudioBackendKind kind)
    {
        m_defaultBackend = kind;
    }

    IAudioBackend* AudioMiddlewareRouter::GetBackend(AudioBackendKind kind) const
    {
        auto it = m_backends.find(kind);
        return it != m_backends.end() ? it->second.get() : nullptr;
    }

    IAudioBackend* AudioMiddlewareRouter::ResolveForTarget(const std::string& target, std::string& outStrippedTarget) const
    {
        auto tryPick = [&](AudioBackendKind kind, usize prefixLen) -> IAudioBackend* {
            outStrippedTarget = target.substr(prefixLen);
            IAudioBackend* b = GetBackend(kind);
            if (b && b->IsAvailable()) return b;
            return GetBackend(m_defaultBackend);
        };

        if (target.rfind("fmod://", 0) == 0)   return tryPick(AudioBackendKind::FMOD, 7);
        if (target.rfind("cri://", 0) == 0)    return tryPick(AudioBackendKind::CRIWARE, 6);
        if (target.rfind("native://", 0) == 0) return tryPick(AudioBackendKind::Miniaudio, 9);

        outStrippedTarget = target;
        if (IAudioBackend* def = GetBackend(m_defaultBackend); def && def->IsAvailable())
        {
            return def;
        }
        return GetBackend(AudioBackendKind::Miniaudio);
    }

    bool AudioMiddlewareRouter::InitializeAllAvailable()
    {
        bool anyInitialized = false;
        for (auto& [kind, backend] : m_backends)
        {
            if (backend && backend->IsAvailable())
            {
                if (backend->Initialize())
                {
                    anyInitialized = true;
                }
            }
        }
        return anyInitialized;
    }

    void AudioMiddlewareRouter::ShutdownAll()
    {
        for (auto& [kind, backend] : m_backends)
        {
            if (backend) backend->Shutdown();
        }
    }

    void AudioMiddlewareRouter::UpdateAll(f32 deltaSeconds)
    {
        for (auto& [kind, backend] : m_backends)
        {
            if (backend && backend->IsAvailable())
            {
                backend->Update(deltaSeconds);
            }
        }
    }

    AudioService::AudioService() = default;
    AudioService::~AudioService() { Shutdown(); }

    bool AudioService::Initialize(AudioBackendKind preferredBackend)
    {
        if (m_initialized) return true;

        m_router.RegisterBackend(std::make_unique<MiniaudioBackend>());
        m_router.RegisterBackend(std::make_unique<FMODBackend>());
        m_router.RegisterBackend(std::make_unique<CRIWAREBackend>());

        if (IAudioBackend* pref = m_router.GetBackend(preferredBackend); pref && pref->IsAvailable())
        {
            m_router.SetDefaultBackend(preferredBackend);
        }
        else
        {
            m_router.SetDefaultBackend(AudioBackendKind::Miniaudio);
        }

        m_initialized = m_router.InitializeAllAvailable();
        if (m_initialized)
        {
            LACRIMA_LOG_INFO(LogCategory::Audio, "AudioService: initialized (default backend: {})",
                             m_router.GetBackend(m_router.GetDefaultBackend())->GetName());
        }
        return m_initialized;
    }

    void AudioService::Shutdown()
    {
        if (!m_initialized) return;
        m_router.ShutdownAll();
        m_handleOwners.clear();
        m_initialized = false;
    }

    void AudioService::Update(f32 deltaSeconds)
    {
        if (!m_initialized) return;
        m_router.UpdateAll(deltaSeconds);
    }

    bool AudioService::LoadBank(const std::string& bankPath)
    {
        std::string stripped;
        IAudioBackend* backend = m_router.ResolveForTarget(bankPath, stripped);
        return backend ? backend->LoadBank(stripped) : false;
    }

    void AudioService::UnloadBank(const std::string& bankPath)
    {
        std::string stripped;
        if (IAudioBackend* backend = m_router.ResolveForTarget(bankPath, stripped))
        {
            backend->UnloadBank(stripped);
        }
    }

    AudioEventHandle AudioService::PlayEvent(const std::string& eventPath, f32 volume)
    {
        std::string stripped;
        IAudioBackend* backend = m_router.ResolveForTarget(eventPath, stripped);
        if (!backend) return kInvalidAudioHandle;

        const AudioEventHandle backendHandle = backend->PlayEvent(stripped, volume);
        if (backendHandle == kInvalidAudioHandle) return kInvalidAudioHandle;

        m_handleOwners[backendHandle] = backend->GetKind();
        return backendHandle;
    }

    void AudioService::StopEvent(AudioEventHandle handle, bool immediate)
    {
        auto it = m_handleOwners.find(handle);
        if (it == m_handleOwners.end()) return;
        if (IAudioBackend* backend = m_router.GetBackend(it->second))
        {
            backend->StopEvent(handle, immediate);
        }
        m_handleOwners.erase(it);
    }

    void AudioService::SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value)
    {
        auto it = m_handleOwners.find(handle);
        if (it == m_handleOwners.end()) return;
        if (IAudioBackend* backend = m_router.GetBackend(it->second))
        {
            backend->SetEventParameter(handle, paramName, value);
        }
    }

    void AudioService::SetGlobalParameter(const std::string& paramName, f32 value)
    {
        if (IAudioBackend* backend = m_router.GetBackend(m_router.GetDefaultBackend()))
        {
            backend->SetGlobalParameter(paramName, value);
        }
    }

    void AudioService::PlaySound2D(const std::string& path, AudioBus bus, f32 volume)
    {
        std::string stripped;
        if (IAudioBackend* backend = m_router.ResolveForTarget(path, stripped))
        {
            backend->PlaySound2D(stripped, bus, volume);
        }
    }

    void AudioService::PlayBGM(const std::string& path, f32 volume)
    {
        std::string stripped;
        if (IAudioBackend* backend = m_router.ResolveForTarget(path, stripped))
        {
            backend->PlayBGM(stripped, volume);
        }
    }

    void AudioService::StopBGM()
    {
        if (IAudioBackend* backend = m_router.GetBackend(m_router.GetDefaultBackend()))
        {
            backend->StopBGM();
        }
    }

    void AudioService::SetBusVolume(AudioBus bus, f32 volume)
    {
        if (IAudioBackend* backend = m_router.GetBackend(m_router.GetDefaultBackend()))
        {
            backend->SetBusVolume(bus, volume);
        }
    }

    f32 AudioService::GetBusVolume(AudioBus bus) const
    {
        if (IAudioBackend* backend = m_router.GetBackend(m_router.GetDefaultBackend()))
        {
            return backend->GetBusVolume(bus);
        }
        return 1.0f;
    }
}
