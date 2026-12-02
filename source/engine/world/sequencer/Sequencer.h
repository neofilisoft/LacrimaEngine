// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/math/Math.h"
#include "core/platform/Types.h"
#include "core/string/StringID.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace lacrima::sim
{
    enum class KeyframeInterp : u8
    {
        Linear = 0,
        Step,
        SmoothStep
    };

    struct CameraKeyframe
    {
        f32 time       = 0.0f;
        Vec3 position{ 0.0f, 0.0f, 0.0f };
        Vec3 target{ 0.0f, 0.0f, 0.0f };
        f32 fovDegrees = 60.0f;
        KeyframeInterp interp = KeyframeInterp::SmoothStep;
    };

    struct TransformKeyframe
    {
        f32 time = 0.0f;
        Vec3 position{ 0.0f, 0.0f, 0.0f };
        f32 rotationY = 0.0f;
        Vec3 scale{ 1.0f, 1.0f, 1.0f };
        KeyframeInterp interp = KeyframeInterp::Linear;
    };

    struct EntityTransformTrack
    {
        StringID targetId;
        std::string targetName;
        std::vector<TransformKeyframe> keyframes;
    };

    struct SubtitleCue
    {
        f32 startTime = 0.0f;
        f32 endTime   = 0.0f;
        std::string speaker;
        std::string text;
        std::string voiceAsset;
    };

    struct AudioCue
    {
        f32 time = 0.0f;
        std::string soundId;
        f32 volume = 1.0f;
        bool isBgm = false;
    };

    struct EventCue
    {
        f32 time = 0.0f;
        std::string eventName;
        std::string argument;
    };

    struct CutsceneSequence
    {
        std::string name;
        f32 duration = 0.0f;
        bool lockGameplayInput = true;
        bool skippable = true;

        std::vector<CameraKeyframe> cameraTrack;
        std::vector<EntityTransformTrack> transformTracks;
        std::vector<SubtitleCue> subtitleTrack;
        std::vector<AudioCue> audioTrack;
        std::vector<EventCue> eventTrack;

        void SortTracks();
        bool LoadFromFile(const std::string& path);
    };

    struct EvaluatedCameraState
    {
        Vec3 position{ 0.0f, 0.0f, 0.0f };
        Vec3 target{ 0.0f, 0.0f, 0.0f };
        f32 fovDegrees = 60.0f;
        bool valid = false;
    };

    struct EvaluatedTransformState
    {
        StringID targetId;
        Vec3 position{ 0.0f, 0.0f, 0.0f };
        f32 rotationY = 0.0f;
        Vec3 scale{ 1.0f, 1.0f, 1.0f };
    };

    class CutscenePlayer
    {
    public:
        using EventTriggerCallback = std::function<void(const EventCue&)>;
        using AudioTriggerCallback = std::function<void(const AudioCue&)>;
        using FinishedCallback     = std::function<void(bool skipped)>;

        void LoadSequence(CutsceneSequence sequence);
        void Play();
        void Pause();
        void Stop();
        void Skip();
        void Seek(f32 timeSeconds);

        void SetTimeScale(f32 scale) { m_timeScale = scale > 0.0f ? scale : 0.0f; }
        f32 GetTimeScale() const { return m_timeScale; }

        void Update(f32 deltaSeconds);

        bool IsPlaying() const { return m_playing; }
        bool IsPaused() const { return m_paused; }
        bool IsFinished() const { return m_finished; }
        bool LocksGameplayInput() const { return m_playing && !m_finished && m_sequence.lockGameplayInput; }

        f32 GetCurrentTime() const { return m_currentTime; }
        f32 GetDuration() const { return m_sequence.duration; }

        EvaluatedCameraState EvaluateCamera() const;
        std::vector<EvaluatedTransformState> EvaluateTransforms() const;
        std::optional<SubtitleCue> GetActiveSubtitle() const;

        void SetOnEventTrigger(EventTriggerCallback cb) { m_onEvent = std::move(cb); }
        void SetOnAudioTrigger(AudioTriggerCallback cb) { m_onAudio = std::move(cb); }
        void SetOnFinished(FinishedCallback cb) { m_onFinished = std::move(cb); }

    private:
        void FireCuesInRange(f32 prevTime, f32 newTime);

        CutsceneSequence m_sequence;
        f32 m_currentTime = 0.0f;
        f32 m_timeScale   = 1.0f;
        bool m_playing    = false;
        bool m_paused     = false;
        bool m_finished   = false;

        std::vector<bool> m_firedAudio;
        std::vector<bool> m_firedEvents;

        EventTriggerCallback m_onEvent;
        AudioTriggerCallback m_onAudio;
        FinishedCallback     m_onFinished;
    };
}
