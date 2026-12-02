// Copyright Neofilisoft. All Rights Reserved.
#include "audio/MiddlewareBackends.h"

#include "core/logging/Logger.h"

#include <algorithm>

#ifdef LACRIMA_HAS_FMOD
#include <fmod_studio.hpp>
#endif

#ifdef LACRIMA_HAS_CRIWARE
#include <cri_le_atom_ex.h>
#endif

namespace lacrima::audio
{
    // =========================================================================
    // FMOD Studio Backend
    // =========================================================================

    bool FMODBackend::IsAvailable() const
    {
#ifdef LACRIMA_HAS_FMOD
        return true;
#else
        return false;
#endif
    }

    bool FMODBackend::Initialize()
    {
#ifdef LACRIMA_HAS_FMOD
        if (m_initialized) return true;
        FMOD::Studio::System* sys = nullptr;
        if (FMOD::Studio::System::create(&sys) != FMOD_OK || !sys)
        {
            LACRIMA_LOG_ERROR(LogCategory::Audio, "FMODBackend: failed to create Studio::System");
            return false;
        }
        if (sys->initialize(512, FMOD_STUDIO_INIT_NORMAL, FMOD_INIT_NORMAL, nullptr) != FMOD_OK)
        {
            sys->release();
            LACRIMA_LOG_ERROR(LogCategory::Audio, "FMODBackend: failed to initialize Studio::System");
            return false;
        }
        m_studioSystem = sys;
        m_initialized  = true;
        LACRIMA_LOG_INFO(LogCategory::Audio, "FMODBackend: initialized");
        return true;
#else
        LACRIMA_LOG_WARN(LogCategory::Audio, "FMODBackend: FMOD Studio SDK not linked (define LACRIMA_HAS_FMOD=1)");
        return false;
#endif
    }

    void FMODBackend::Shutdown()
    {
#ifdef LACRIMA_HAS_FMOD
        if (!m_initialized || !m_studioSystem) return;
        auto* sys = static_cast<FMOD::Studio::System*>(m_studioSystem);
        sys->release();
        m_studioSystem = nullptr;
        m_loadedBanks.clear();
        m_activeEvents.clear();
        m_initialized = false;
#endif
    }

    void FMODBackend::Update(f32 /*deltaSeconds*/)
    {
#ifdef LACRIMA_HAS_FMOD
        if (m_initialized && m_studioSystem)
        {
            static_cast<FMOD::Studio::System*>(m_studioSystem)->update();
        }
#endif
    }

    bool FMODBackend::LoadBank(const std::string& bankPath)
    {
#ifdef LACRIMA_HAS_FMOD
        if (!m_initialized || !m_studioSystem) return false;
        FMOD::Studio::Bank* bank = nullptr;
        if (static_cast<FMOD::Studio::System*>(m_studioSystem)->loadBankFile(
                bankPath.c_str(), FMOD_STUDIO_LOAD_BANK_NORMAL, &bank) != FMOD_OK)
        {
            return false;
        }
        m_loadedBanks[bankPath] = bank;
        return true;
#else
        (void)bankPath;
        return false;
#endif
    }

    void FMODBackend::UnloadBank(const std::string& bankPath)
    {
#ifdef LACRIMA_HAS_FMOD
        auto it = m_loadedBanks.find(bankPath);
        if (it != m_loadedBanks.end() && it->second)
        {
            static_cast<FMOD::Studio::Bank*>(it->second)->unload();
            m_loadedBanks.erase(it);
        }
#else
        (void)bankPath;
#endif
    }

    AudioEventHandle FMODBackend::PlayEvent(const std::string& eventPath, f32 volume)
    {
#ifdef LACRIMA_HAS_FMOD
        if (!m_initialized || !m_studioSystem) return kInvalidAudioHandle;
        auto* sys = static_cast<FMOD::Studio::System*>(m_studioSystem);
        FMOD::Studio::EventDescription* desc = nullptr;
        if (sys->getEvent(eventPath.c_str(), &desc) != FMOD_OK || !desc) return kInvalidAudioHandle;

        FMOD::Studio::EventInstance* inst = nullptr;
        if (desc->createInstance(&inst) != FMOD_OK || !inst) return kInvalidAudioHandle;

        inst->setVolume(volume);
        inst->start();
        const AudioEventHandle h = m_nextHandle++;
        m_activeEvents[h] = inst;
        return h;
#else
        (void)eventPath; (void)volume;
        return kInvalidAudioHandle;
#endif
    }

    void FMODBackend::StopEvent(AudioEventHandle handle, bool immediate)
    {
#ifdef LACRIMA_HAS_FMOD
        auto it = m_activeEvents.find(handle);
        if (it != m_activeEvents.end() && it->second)
        {
            auto* inst = static_cast<FMOD::Studio::EventInstance*>(it->second);
            inst->stop(immediate ? FMOD_STUDIO_STOP_IMMEDIATE : FMOD_STUDIO_STOP_ALLOWFADEOUT);
            inst->release();
            m_activeEvents.erase(it);
        }
#else
        (void)handle; (void)immediate;
#endif
    }

    void FMODBackend::SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value)
    {
#ifdef LACRIMA_HAS_FMOD
        auto it = m_activeEvents.find(handle);
        if (it != m_activeEvents.end() && it->second)
        {
            static_cast<FMOD::Studio::EventInstance*>(it->second)->setParameterByName(paramName.c_str(), value);
        }
#else
        (void)handle; (void)paramName; (void)value;
#endif
    }

    void FMODBackend::SetGlobalParameter(const std::string& paramName, f32 value)
    {
#ifdef LACRIMA_HAS_FMOD
        if (m_initialized && m_studioSystem)
        {
            static_cast<FMOD::Studio::System*>(m_studioSystem)->setParameterByName(paramName.c_str(), value);
        }
#else
        (void)paramName; (void)value;
#endif
    }

    void FMODBackend::PlaySound2D(const std::string& path, AudioBus /*bus*/, f32 volume)
    {
        PlayEvent(path, volume);
    }

    void FMODBackend::PlayBGM(const std::string& path, f32 volume)
    {
        StopBGM();
        m_bgmHandle = PlayEvent(path, volume);
    }

    void FMODBackend::StopBGM()
    {
        if (m_bgmHandle != kInvalidAudioHandle)
        {
            StopEvent(m_bgmHandle, false);
            m_bgmHandle = kInvalidAudioHandle;
        }
    }

    void FMODBackend::SetBusVolume(AudioBus bus, f32 volume)
    {
        const usize idx = static_cast<usize>(bus);
        if (idx >= static_cast<usize>(AudioBus::Count)) return;
        m_busVolumes[idx] = std::clamp(volume, 0.0f, 1.0f);
    }

    f32 FMODBackend::GetBusVolume(AudioBus bus) const
    {
        const usize idx = static_cast<usize>(bus);
        return idx < static_cast<usize>(AudioBus::Count) ? m_busVolumes[idx] : 1.0f;
    }

    // =========================================================================
    // CRIWARE AtomEx Backend
    // =========================================================================

    bool CRIWAREBackend::IsAvailable() const
    {
#ifdef LACRIMA_HAS_CRIWARE
        return true;
#else
        return false;
#endif
    }

    bool CRIWAREBackend::Initialize()
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (m_initialized) return true;
        criAtomEx_Initialize(nullptr, nullptr, 0);
        m_atomPlayer = criAtomExPlayer_Create(nullptr, nullptr, 0);
        if (!m_atomPlayer)
        {
            criAtomEx_Finalize();
            return false;
        }
        m_initialized = true;
        LACRIMA_LOG_INFO(LogCategory::Audio, "CRIWAREBackend: initialized");
        return true;
#else
        LACRIMA_LOG_WARN(LogCategory::Audio, "CRIWAREBackend: CRIWARE AtomEx SDK not linked (define LACRIMA_HAS_CRIWARE=1)");
        return false;
#endif
    }

    void CRIWAREBackend::Shutdown()
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (!m_initialized) return;
        for (auto& [k, handle] : m_acbHandles)
        {
            if (handle) criAtomExAcb_Release(static_cast<CriAtomExAcbHn>(handle));
        }
        m_acbHandles.clear();
        if (m_atomPlayer)
        {
            criAtomExPlayer_Destroy(static_cast<CriAtomExPlayerHn>(m_atomPlayer));
            m_atomPlayer = nullptr;
        }
        criAtomEx_Finalize();
        m_initialized = false;
#endif
    }

    void CRIWAREBackend::Update(f32 /*deltaSeconds*/)
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (m_initialized) criAtomEx_ExecuteMain();
#endif
    }

    bool CRIWAREBackend::LoadBank(const std::string& bankPath)
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (!m_initialized) return false;
        CriAtomExAcbHn acb = criAtomExAcb_LoadAcbFile(nullptr, bankPath.c_str(), nullptr, nullptr, nullptr, 0);
        if (!acb) return false;
        m_acbHandles[bankPath] = acb;
        return true;
#else
        (void)bankPath;
        return false;
#endif
    }

    void CRIWAREBackend::UnloadBank(const std::string& bankPath)
    {
#ifdef LACRIMA_HAS_CRIWARE
        auto it = m_acbHandles.find(bankPath);
        if (it != m_acbHandles.end() && it->second)
        {
            criAtomExAcb_Release(static_cast<CriAtomExAcbHn>(it->second));
            m_acbHandles.erase(it);
        }
#else
        (void)bankPath;
#endif
    }

    AudioEventHandle CRIWAREBackend::PlayEvent(const std::string& eventPath, f32 volume)
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (!m_initialized || !m_atomPlayer || m_acbHandles.empty()) return kInvalidAudioHandle;
        auto* player = static_cast<CriAtomExPlayerHn>(m_atomPlayer);
        criAtomExPlayer_SetCueName(player, static_cast<CriAtomExAcbHn>(m_acbHandles.begin()->second), eventPath.c_str());
        criAtomExPlayer_SetVolume(player, volume);
        const CriAtomExPlaybackId pid = criAtomExPlayer_Start(player);
        return static_cast<AudioEventHandle>(pid);
#else
        (void)eventPath; (void)volume;
        return kInvalidAudioHandle;
#endif
    }

    void CRIWAREBackend::StopEvent(AudioEventHandle handle, bool immediate)
    {
#ifdef LACRIMA_HAS_CRIWARE
        if (immediate) criAtomExPlayback_StopWithoutReleaseTime(static_cast<CriAtomExPlaybackId>(handle));
        else criAtomExPlayback_Stop(static_cast<CriAtomExPlaybackId>(handle));
#else
        (void)handle; (void)immediate;
#endif
    }

    void CRIWAREBackend::SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value)
    {
        (void)handle; (void)paramName; (void)value;
    }

    void CRIWAREBackend::SetGlobalParameter(const std::string& paramName, f32 value)
    {
        (void)paramName; (void)value;
    }

    void CRIWAREBackend::PlaySound2D(const std::string& path, AudioBus /*bus*/, f32 volume)
    {
        PlayEvent(path, volume);
    }

    void CRIWAREBackend::PlayBGM(const std::string& path, f32 volume)
    {
        StopBGM();
        m_bgmHandle = PlayEvent(path, volume);
    }

    void CRIWAREBackend::StopBGM()
    {
        if (m_bgmHandle != kInvalidAudioHandle)
        {
            StopEvent(m_bgmHandle, false);
            m_bgmHandle = kInvalidAudioHandle;
        }
    }

    void CRIWAREBackend::SetBusVolume(AudioBus bus, f32 volume)
    {
        const usize idx = static_cast<usize>(bus);
        if (idx >= static_cast<usize>(AudioBus::Count)) return;
        m_busVolumes[idx] = std::clamp(volume, 0.0f, 1.0f);
    }

    f32 CRIWAREBackend::GetBusVolume(AudioBus bus) const
    {
        const usize idx = static_cast<usize>(bus);
        return idx < static_cast<usize>(AudioBus::Count) ? m_busVolumes[idx] : 1.0f;
    }
}
