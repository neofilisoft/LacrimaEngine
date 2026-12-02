// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "audio/IAudioBackend.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace lacrima::audio
{
    // Routes audio requests across registered backends (miniaudio, FMOD, CRIWARE)
    // based on explicit URI scheme (`fmod://`, `cri://`, `native://`) or default policy.
    class AudioMiddlewareRouter
    {
    public:
        bool RegisterBackend(std::unique_ptr<IAudioBackend> backend);
        void SetDefaultBackend(AudioBackendKind kind);
        AudioBackendKind GetDefaultBackend() const { return m_defaultBackend; }

        IAudioBackend* GetBackend(AudioBackendKind kind) const;
        IAudioBackend* ResolveForTarget(const std::string& target, std::string& outStrippedTarget) const;

        bool InitializeAllAvailable();
        void ShutdownAll();
        void UpdateAll(f32 deltaSeconds);

    private:
        std::unordered_map<AudioBackendKind, std::unique_ptr<IAudioBackend>> m_backends;
        AudioBackendKind m_defaultBackend = AudioBackendKind::Miniaudio;
    };

    // High-level Audio Facade / Service exposed to Lacrima Game API.
    class AudioService
    {
    public:
        AudioService();
        ~AudioService();

        bool Initialize(AudioBackendKind preferredBackend = AudioBackendKind::Miniaudio);
        void Shutdown();
        void Update(f32 deltaSeconds);

        AudioMiddlewareRouter& Router() { return m_router; }
        const AudioMiddlewareRouter& Router() const { return m_router; }

        bool LoadBank(const std::string& bankPath);
        void UnloadBank(const std::string& bankPath);

        AudioEventHandle PlayEvent(const std::string& eventPath, f32 volume = 1.0f);
        void StopEvent(AudioEventHandle handle, bool immediate = false);
        void SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value);
        void SetGlobalParameter(const std::string& paramName, f32 value);

        void PlaySound2D(const std::string& path, AudioBus bus = AudioBus::SFX, f32 volume = 1.0f);
        void PlayBGM(const std::string& path, f32 volume = 1.0f);
        void StopBGM();

        void SetBusVolume(AudioBus bus, f32 volume);
        f32 GetBusVolume(AudioBus bus) const;

    private:
        AudioMiddlewareRouter m_router;
        std::unordered_map<AudioEventHandle, AudioBackendKind> m_handleOwners;
        AudioEventHandle m_nextFacadeHandle = 1;
        bool m_initialized = false;
    };
}
