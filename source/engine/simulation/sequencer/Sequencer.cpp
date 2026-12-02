// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/sequencer/Sequencer.h"

#include "core/config/Config.h"
#include "core/logging/Logger.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace lacrima::sim
{
    namespace
    {
        f32 ComputeInterpAlpha(f32 t, KeyframeInterp interp)
        {
            const f32 c = std::clamp(t, 0.0f, 1.0f);
            switch (interp)
            {
                case KeyframeInterp::Step:
                    return c >= 1.0f ? 1.0f : 0.0f;
                case KeyframeInterp::SmoothStep:
                    return c * c * (3.0f - 2.0f * c);
                case KeyframeInterp::Linear:
                default:
                    return c;
            }
        }

        Vec3 LerpVec3(const Vec3& a, const Vec3& b, f32 t)
        {
            return {
                a.x + (b.x - a.x) * t,
                a.y + (b.y - a.y) * t,
                a.z + (b.z - a.z) * t
            };
        }

        Vec3 ParseVec3(const std::string& s, const Vec3& fallback = {})
        {
            std::stringstream ss(s);
            Vec3 out = fallback;
            char comma = 0;
            if (ss >> out.x)
            {
                if (ss.peek() == ',') ss >> comma;
                if (ss >> out.y)
                {
                    if (ss.peek() == ',') ss >> comma;
                    ss >> out.z;
                }
            }
            return out;
        }
    }

    void CutsceneSequence::SortTracks()
    {
        std::sort(cameraTrack.begin(), cameraTrack.end(),
                  [](const CameraKeyframe& a, const CameraKeyframe& b) { return a.time < b.time; });

        for (auto& track : transformTracks)
        {
            std::sort(track.keyframes.begin(), track.keyframes.end(),
                      [](const TransformKeyframe& a, const TransformKeyframe& b) { return a.time < b.time; });
        }

        std::sort(subtitleTrack.begin(), subtitleTrack.end(),
                  [](const SubtitleCue& a, const SubtitleCue& b) { return a.startTime < b.startTime; });

        std::sort(audioTrack.begin(), audioTrack.end(),
                  [](const AudioCue& a, const AudioCue& b) { return a.time < b.time; });

        std::sort(eventTrack.begin(), eventTrack.end(),
                  [](const EventCue& a, const EventCue& b) { return a.time < b.time; });
    }

    bool CutsceneSequence::LoadFromFile(const std::string& path)
    {
        ConfigLayer layer;
        if (!layer.LoadFromFile(path))
        {
            LACRIMA_LOG_ERROR(LogCategory::Simulation, "CutsceneSequence: failed to load {}", path);
            return false;
        }

        *this = CutsceneSequence{};

        if (const ConfigValue* v = layer.Find("Sequence", "name"))
        {
            if (const auto* s = std::get_if<std::string>(v)) name = *s;
        }
        if (const ConfigValue* v = layer.Find("Sequence", "duration"))
        {
            if (const auto* d = std::get_if<f64>(v)) duration = static_cast<f32>(*d);
            else if (const auto* i = std::get_if<i64>(v)) duration = static_cast<f32>(*i);
        }
        if (const ConfigValue* v = layer.Find("Sequence", "lock_input"))
        {
            if (const auto* b = std::get_if<bool>(v)) lockGameplayInput = *b;
        }
        if (const ConfigValue* v = layer.Find("Sequence", "skippable"))
        {
            if (const auto* b = std::get_if<bool>(v)) skippable = *b;
        }

        auto getFloat = [&](const std::string& sec, const std::string& key, f32 def) -> f32 {
            if (const ConfigValue* v = layer.Find(sec, key))
            {
                if (const auto* d = std::get_if<f64>(v)) return static_cast<f32>(*d);
                if (const auto* i = std::get_if<i64>(v)) return static_cast<f32>(*i);
            }
            return def;
        };

        auto getString = [&](const std::string& sec, const std::string& key, const std::string& def = "") -> std::string {
            if (const ConfigValue* v = layer.Find(sec, key))
            {
                if (const auto* s = std::get_if<std::string>(v)) return *s;
            }
            return def;
        };

        for (const std::string& sec : layer.GetSectionNames())
        {
            if (sec.rfind("camera.", 0) == 0)
            {
                CameraKeyframe kf{};
                kf.time       = getFloat(sec, "time", 0.0f);
                kf.position   = ParseVec3(getString(sec, "position", "0,0,0"));
                kf.target     = ParseVec3(getString(sec, "target", "0,0,0"));
                kf.fovDegrees = getFloat(sec, "fov", 60.0f);
                cameraTrack.push_back(kf);
            }
            else if (sec.rfind("subtitle.", 0) == 0)
            {
                SubtitleCue cue{};
                cue.startTime  = getFloat(sec, "start", 0.0f);
                cue.endTime    = getFloat(sec, "end", cue.startTime + 2.0f);
                cue.speaker    = getString(sec, "speaker");
                cue.text       = getString(sec, "text");
                cue.voiceAsset = getString(sec, "voice");
                subtitleTrack.push_back(std::move(cue));
            }
            else if (sec.rfind("audio.", 0) == 0)
            {
                AudioCue cue{};
                cue.time    = getFloat(sec, "time", 0.0f);
                cue.soundId = getString(sec, "sound");
                cue.volume  = getFloat(sec, "volume", 1.0f);
                if (const ConfigValue* v = layer.Find(sec, "bgm"))
                {
                    if (const auto* b = std::get_if<bool>(v)) cue.isBgm = *b;
                }
                audioTrack.push_back(std::move(cue));
            }
            else if (sec.rfind("event.", 0) == 0)
            {
                EventCue cue{};
                cue.time      = getFloat(sec, "time", 0.0f);
                cue.eventName = getString(sec, "name");
                cue.argument  = getString(sec, "arg");
                eventTrack.push_back(std::move(cue));
            }
        }

        SortTracks();
        return true;
    }

    void CutscenePlayer::LoadSequence(CutsceneSequence sequence)
    {
        m_sequence = std::move(sequence);
        m_sequence.SortTracks();
        m_currentTime = 0.0f;
        m_playing     = false;
        m_paused      = false;
        m_finished    = false;
        m_firedAudio.assign(m_sequence.audioTrack.size(), false);
        m_firedEvents.assign(m_sequence.eventTrack.size(), false);
    }

    void CutscenePlayer::Play()
    {
        if (m_finished)
        {
            m_currentTime = 0.0f;
            std::fill(m_firedAudio.begin(), m_firedAudio.end(), false);
            std::fill(m_firedEvents.begin(), m_firedEvents.end(), false);
            m_finished = false;
        }
        m_playing = true;
        m_paused  = false;
    }

    void CutscenePlayer::Pause()
    {
        if (m_playing) m_paused = true;
    }

    void CutscenePlayer::Stop()
    {
        m_playing     = false;
        m_paused      = false;
        m_finished    = false;
        m_currentTime = 0.0f;
        std::fill(m_firedAudio.begin(), m_firedAudio.end(), false);
        std::fill(m_firedEvents.begin(), m_firedEvents.end(), false);
    }

    void CutscenePlayer::Skip()
    {
        if (!m_sequence.skippable || m_finished) return;
        const f32 prev = m_currentTime;
        m_currentTime = m_sequence.duration;
        FireCuesInRange(prev, m_currentTime);
        m_playing  = false;
        m_paused   = false;
        m_finished = true;
        if (m_onFinished) m_onFinished(true);
    }

    void CutscenePlayer::Seek(f32 timeSeconds)
    {
        m_currentTime = std::clamp(timeSeconds, 0.0f, std::max(0.0f, m_sequence.duration));
        for (usize i = 0; i < m_sequence.audioTrack.size(); ++i)
        {
            m_firedAudio[i] = m_sequence.audioTrack[i].time < m_currentTime;
        }
        for (usize i = 0; i < m_sequence.eventTrack.size(); ++i)
        {
            m_firedEvents[i] = m_sequence.eventTrack[i].time < m_currentTime;
        }
        m_finished = (m_currentTime >= m_sequence.duration && m_sequence.duration > 0.0f);
    }

    void CutscenePlayer::FireCuesInRange(f32 prevTime, f32 newTime)
    {
        for (usize i = 0; i < m_sequence.audioTrack.size(); ++i)
        {
            if (!m_firedAudio[i] && m_sequence.audioTrack[i].time >= prevTime && m_sequence.audioTrack[i].time <= newTime)
            {
                m_firedAudio[i] = true;
                if (m_onAudio) m_onAudio(m_sequence.audioTrack[i]);
            }
        }
        for (usize i = 0; i < m_sequence.eventTrack.size(); ++i)
        {
            if (!m_firedEvents[i] && m_sequence.eventTrack[i].time >= prevTime && m_sequence.eventTrack[i].time <= newTime)
            {
                m_firedEvents[i] = true;
                if (m_onEvent) m_onEvent(m_sequence.eventTrack[i]);
            }
        }
    }

    void CutscenePlayer::Update(f32 deltaSeconds)
    {
        if (!m_playing || m_paused || m_finished || deltaSeconds <= 0.0f) return;

        const f32 prevTime = m_currentTime;
        m_currentTime += deltaSeconds * m_timeScale;

        if (m_currentTime >= m_sequence.duration)
        {
            m_currentTime = m_sequence.duration;
            FireCuesInRange(prevTime, m_currentTime);
            m_playing  = false;
            m_finished = true;
            if (m_onFinished) m_onFinished(false);
            return;
        }

        FireCuesInRange(prevTime, m_currentTime);
    }

    EvaluatedCameraState CutscenePlayer::EvaluateCamera() const
    {
        EvaluatedCameraState out{};
        const auto& keys = m_sequence.cameraTrack;
        if (keys.empty()) return out;

        out.valid = true;
        if (keys.size() == 1 || m_currentTime <= keys.front().time)
        {
            out.position   = keys.front().position;
            out.target     = keys.front().target;
            out.fovDegrees = keys.front().fovDegrees;
            return out;
        }
        if (m_currentTime >= keys.back().time)
        {
            out.position   = keys.back().position;
            out.target     = keys.back().target;
            out.fovDegrees = keys.back().fovDegrees;
            return out;
        }

        for (usize i = 0; i + 1 < keys.size(); ++i)
        {
            const auto& k0 = keys[i];
            const auto& k1 = keys[i + 1];
            if (m_currentTime >= k0.time && m_currentTime <= k1.time)
            {
                const f32 span = std::max(0.0001f, k1.time - k0.time);
                const f32 alpha = ComputeInterpAlpha((m_currentTime - k0.time) / span, k0.interp);
                out.position   = LerpVec3(k0.position, k1.position, alpha);
                out.target     = LerpVec3(k0.target, k1.target, alpha);
                out.fovDegrees = k0.fovDegrees + (k1.fovDegrees - k0.fovDegrees) * alpha;
                return out;
            }
        }
        return out;
    }

    std::vector<EvaluatedTransformState> CutscenePlayer::EvaluateTransforms() const
    {
        std::vector<EvaluatedTransformState> result;
        result.reserve(m_sequence.transformTracks.size());

        for (const auto& track : m_sequence.transformTracks)
        {
            if (track.keyframes.empty()) continue;

            EvaluatedTransformState st{};
            st.targetId = track.targetId;
            const auto& keys = track.keyframes;

            if (keys.size() == 1 || m_currentTime <= keys.front().time)
            {
                st.position  = keys.front().position;
                st.rotationY = keys.front().rotationY;
                st.scale     = keys.front().scale;
            }
            else if (m_currentTime >= keys.back().time)
            {
                st.position  = keys.back().position;
                st.rotationY = keys.back().rotationY;
                st.scale     = keys.back().scale;
            }
            else
            {
                for (usize i = 0; i + 1 < keys.size(); ++i)
                {
                    const auto& k0 = keys[i];
                    const auto& k1 = keys[i + 1];
                    if (m_currentTime >= k0.time && m_currentTime <= k1.time)
                    {
                        const f32 span = std::max(0.0001f, k1.time - k0.time);
                        const f32 alpha = ComputeInterpAlpha((m_currentTime - k0.time) / span, k0.interp);
                        st.position  = LerpVec3(k0.position, k1.position, alpha);
                        st.rotationY = k0.rotationY + (k1.rotationY - k0.rotationY) * alpha;
                        st.scale     = LerpVec3(k0.scale, k1.scale, alpha);
                        break;
                    }
                }
            }
            result.push_back(st);
        }

        return result;
    }

    std::optional<SubtitleCue> CutscenePlayer::GetActiveSubtitle() const
    {
        for (const auto& cue : m_sequence.subtitleTrack)
        {
            if (m_currentTime >= cue.startTime && m_currentTime <= cue.endTime)
            {
                return cue;
            }
        }
        return std::nullopt;
    }
}
