// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "audio/AudioEngine.h"
#include "audio/IAudioBackend.h"

#include <array>
#include <unordered_map>

namespace lacrima::audio
{
    // Native Lacrima audio backend powered by miniaudio.
    class MiniaudioBackend final : public IAudioBackend
    {
    public:
        AudioBackendKind GetKind() const override { return AudioBackendKind::Miniaudio; }
        const char* GetName() const override { return "Lacrima Native Audio (miniaudio)"; }
        bool IsAvailable() const override { return true; }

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
        f32 EffectiveVolume(AudioBus bus, f32 localVolume) const;

        AudioEngine m_engine;
        std::array<f32, static_cast<usize>(AudioBus::Count)> m_busVolumes{ 1.0f, 0.8f, 1.0f, 1.0f, 0.8f };
        std::unordered_map<std::string, std::string> m_eventToAssetMap;
        std::unordered_map<std::string, f32> m_globalParams;
        AudioEventHandle m_nextHandle = 1;
        bool m_initialized = false;
    };
}
