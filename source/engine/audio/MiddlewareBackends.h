// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "audio/IAudioBackend.h"

#include <array>
#include <unordered_map>

namespace lacrima::audio
{
    // FMOD Studio integration adapter. Requires LACRIMA_HAS_FMOD=1 and FMOD Studio SDK.
    class FMODBackend final : public IAudioBackend
    {
    public:
        AudioBackendKind GetKind() const override { return AudioBackendKind::FMOD; }
        const char* GetName() const override { return "FMOD Studio Integration"; }
        bool IsAvailable() const override;

        bool Initialize() override;
        void Shutdown() override;
        void Update(f32 deltaSeconds) override;

        bool LoadBank(const std::string& bankPath) override;
        void UnloadBank(const std::string& bankPath) override;
        AudioEventHandle PlayEvent(const std::string& eventPath, f32 volume = 1.0f) override;
        void StopEvent(AudioEventHandle handle, bool immediate = false) override;
        void SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value) override;
        void SetGlobalParameter(const std::string& paramName, f32 value) override;

        void PlaySound2D(const std::string& path, AudioBus bus = AudioBus::SFX, f32 volume = 1.0f) override;
        void PlayBGM(const std::string& path, f32 volume = 1.0f) override;
        void StopBGM() override;

        void SetBusVolume(AudioBus bus, f32 volume) override;
        f32 GetBusVolume(AudioBus bus) const override;

    private:
        std::array<f32, static_cast<usize>(AudioBus::Count)> m_busVolumes{ 1.0f, 0.8f, 1.0f, 1.0f, 0.8f };
        void* m_studioSystem = nullptr;
        std::unordered_map<std::string, void*> m_loadedBanks;
        std::unordered_map<AudioEventHandle, void*> m_activeEvents;
        AudioEventHandle m_bgmHandle  = kInvalidAudioHandle;
        AudioEventHandle m_nextHandle = 1;
        bool m_initialized = false;
    };

    // CRIWARE AtomEx integration adapter. Requires LACRIMA_HAS_CRIWARE=1 and CRI ADX2 SDK.
    class CRIWAREBackend final : public IAudioBackend
    {
    public:
        AudioBackendKind GetKind() const override { return AudioBackendKind::CRIWARE; }
        const char* GetName() const override { return "CRIWARE AtomEx Integration"; }
        bool IsAvailable() const override;

        bool Initialize() override;
        void Shutdown() override;
        void Update(f32 deltaSeconds) override;

        bool LoadBank(const std::string& bankPath) override;
        void UnloadBank(const std::string& bankPath) override;
        AudioEventHandle PlayEvent(const std::string& eventPath, f32 volume = 1.0f) override;
        void StopEvent(AudioEventHandle handle, bool immediate = false) override;
        void SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value) override;
        void SetGlobalParameter(const std::string& paramName, f32 value) override;

        void PlaySound2D(const std::string& path, AudioBus bus = AudioBus::SFX, f32 volume = 1.0f) override;
        void PlayBGM(const std::string& path, f32 volume = 1.0f) override;
        void StopBGM() override;

        void SetBusVolume(AudioBus bus, f32 volume) override;
        f32 GetBusVolume(AudioBus bus) const override;

    private:
        std::array<f32, static_cast<usize>(AudioBus::Count)> m_busVolumes{ 1.0f, 0.8f, 1.0f, 1.0f, 0.8f };
        void* m_atomPlayer = nullptr;
        std::unordered_map<std::string, void*> m_acbHandles;
        AudioEventHandle m_bgmHandle  = kInvalidAudioHandle;
        AudioEventHandle m_nextHandle = 1;
        bool m_initialized = false;
    };
}
