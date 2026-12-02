// Copyright Neofilisoft. All Rights Reserved.
#include "audio/MiniaudioBackend.h"

#include "core/config/Config.h"
#include "core/logging/Logger.h"

#include <algorithm>

namespace lacrima::audio
{
    bool MiniaudioBackend::Initialize()
    {
        if (m_initialized) return true;
        m_initialized = m_engine.Initialize();
        if (m_initialized)
        {
            m_engine.SetMasterVolume(m_busVolumes[static_cast<usize>(AudioBus::Master)]);
        }
        return m_initialized;
    }

    void MiniaudioBackend::Shutdown()
    {
        if (!m_initialized) return;
        m_engine.Shutdown();
        m_eventToAssetMap.clear();
        m_globalParams.clear();
        m_initialized = false;
    }

    void MiniaudioBackend::Update(f32 /*deltaSeconds*/)
    {
        if (!m_initialized) return;
        m_engine.Update();
    }

    bool MiniaudioBackend::LoadBank(const std::string& bankPath)
    {
        ConfigLayer bank;
        if (!bank.LoadFromFile(bankPath))
        {
            LACRIMA_LOG_ERROR(LogCategory::Audio, "MiniaudioBackend: failed to load soundbank {}", bankPath);
            return false;
        }

        for (const std::string& eventKey : bank.GetKeysInSection("Events"))
        {
            if (const ConfigValue* val = bank.Find("Events", eventKey))
            {
                if (const auto* pathStr = std::get_if<std::string>(val))
                {
                    m_eventToAssetMap[eventKey] = *pathStr;
                }
            }
        }
        LACRIMA_LOG_INFO(LogCategory::Audio, "MiniaudioBackend: loaded soundbank {}", bankPath);
        return true;
    }

    void MiniaudioBackend::UnloadBank(const std::string& bankPath)
    {
        ConfigLayer bank;
        if (!bank.LoadFromFile(bankPath)) return;
        for (const std::string& eventKey : bank.GetKeysInSection("Events"))
        {
            m_eventToAssetMap.erase(eventKey);
        }
    }

    AudioEventHandle MiniaudioBackend::PlayEvent(const std::string& eventPath, f32 volume)
    {
        if (!m_initialized) return kInvalidAudioHandle;

        auto it = m_eventToAssetMap.find(eventPath);
        const std::string& assetPath = (it != m_eventToAssetMap.end()) ? it->second : eventPath;

        m_engine.PlaySound2D(assetPath, EffectiveVolume(AudioBus::SFX, volume));
        return m_nextHandle++;
    }

    void MiniaudioBackend::StopEvent(AudioEventHandle /*handle*/, bool /*immediate*/)
    {
        // One-shot miniaudio sounds clean up automatically on completion.
    }

    void MiniaudioBackend::SetEventParameter(AudioEventHandle /*handle*/, const std::string& paramName, f32 value)
    {
        m_globalParams[paramName] = value;
    }

    void MiniaudioBackend::SetGlobalParameter(const std::string& paramName, f32 value)
    {
        m_globalParams[paramName] = value;
    }

    void MiniaudioBackend::PlaySound2D(const std::string& path, AudioBus bus, f32 volume)
    {
        if (!m_initialized) return;
        m_engine.PlaySound2D(path, EffectiveVolume(bus, volume));
    }

    void MiniaudioBackend::PlayBGM(const std::string& path, f32 volume)
    {
        if (!m_initialized) return;
        m_engine.PlayBGM(path, EffectiveVolume(AudioBus::Music, volume));
    }

    void MiniaudioBackend::StopBGM()
    {
        if (!m_initialized) return;
        m_engine.StopBGM();
    }

    void MiniaudioBackend::SetBusVolume(AudioBus bus, f32 volume)
    {
        const usize idx = static_cast<usize>(bus);
        if (idx >= static_cast<usize>(AudioBus::Count)) return;
        m_busVolumes[idx] = std::clamp(volume, 0.0f, 1.0f);
        if (bus == AudioBus::Master && m_initialized)
        {
            m_engine.SetMasterVolume(m_busVolumes[idx]);
        }
    }

    f32 MiniaudioBackend::GetBusVolume(AudioBus bus) const
    {
        const usize idx = static_cast<usize>(bus);
        return idx < static_cast<usize>(AudioBus::Count) ? m_busVolumes[idx] : 1.0f;
    }

    f32 MiniaudioBackend::EffectiveVolume(AudioBus bus, f32 localVolume) const
    {
        const f32 master = m_busVolumes[static_cast<usize>(AudioBus::Master)];
        const f32 busVol = (bus == AudioBus::Master) ? 1.0f : GetBusVolume(bus);
        return std::clamp(master * busVol * localVolume, 0.0f, 1.0f);
    }
}
