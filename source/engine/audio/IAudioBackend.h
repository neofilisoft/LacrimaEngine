// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <string>

namespace lacrima::audio
{
    enum class AudioBackendKind : u8
    {
        Miniaudio = 0,
        FMOD      = 1,
        CRIWARE   = 2
    };

    enum class AudioBus : u8
    {
        Master = 0,
        Music,
        SFX,
        Voice,
        Ambient,
        Count
    };

    using AudioEventHandle = u64;
    static constexpr AudioEventHandle kInvalidAudioHandle = 0;

    class IAudioBackend
    {
    public:
        virtual ~IAudioBackend() = default;

        virtual AudioBackendKind GetKind() const = 0;
        virtual const char* GetName() const = 0;
        virtual bool IsAvailable() const = 0;

        virtual bool Initialize() = 0;
        virtual void Shutdown() = 0;
        virtual void Update(f32 deltaSeconds) = 0;

        // Middleware bank & event API
        virtual bool LoadBank(const std::string& bankPath) = 0;
        virtual void UnloadBank(const std::string& bankPath) = 0;
        virtual AudioEventHandle PlayEvent(const std::string& eventPath, f32 volume = 1.0f) = 0;
        virtual void StopEvent(AudioEventHandle handle, bool immediate = false) = 0;
        virtual void SetEventParameter(AudioEventHandle handle, const std::string& paramName, f32 value) = 0;
        virtual void SetGlobalParameter(const std::string& paramName, f32 value) = 0;

        // Direct 2D / BGM playback
        virtual void PlaySound2D(const std::string& path, AudioBus bus = AudioBus::SFX, f32 volume = 1.0f) = 0;
        virtual void PlayBGM(const std::string& path, f32 volume = 1.0f) = 0;
        virtual void StopBGM() = 0;

        // Bus mixing
        virtual void SetBusVolume(AudioBus bus, f32 volume) = 0;
        virtual f32 GetBusVolume(AudioBus bus) const = 0;
    };
}
