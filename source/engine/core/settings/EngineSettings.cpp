// Copyright Neofilisoft. All Rights Reserved.
#include "core/settings/EngineSettings.h"

#include "core/config/Config.h"
#include "core/filesystem/FileSystem.h"
#include "core/logging/Logger.h"

#include <algorithm>

namespace lacrima
{
    EngineSettings& EngineSettings::Get()
    {
        static EngineSettings instance;
        return instance;
    }

    void EngineSettings::Initialize(const std::string& userSettingsPath)
    {
        if (!userSettingsPath.empty())
        {
            m_settingsFilePath = userSettingsPath;
        }
        else if (m_settingsFilePath.empty())
        {
            const std::string baseDir = FileSystem::Get().GetContentRoot().empty()
                ? FileSystem::GetExecutableDir()
                : FileSystem::Get().GetContentRoot();
            m_settingsFilePath = FileSystem::NormalizeSeparators(baseDir + "/user_settings.cfg");
        }

        if (FileSystem::Get().Exists(m_settingsFilePath))
        {
            Config::Get().LoadUserOverrides(m_settingsFilePath);
        }

        ReadFromConfig();
        m_dirty = false;
        m_pendingChanges.clear();
    }

    void EngineSettings::ReadFromConfig()
    {
        auto& cfg = Config::Get();

        m_resolutionWidth    = static_cast<u32>(std::max<i64>(320, cfg.GetInt("Graphics", "resolution_width", 1280)));
        m_resolutionHeight   = static_cast<u32>(std::max<i64>(240, cfg.GetInt("Graphics", "resolution_height", 720)));
        m_fullscreen         = cfg.GetBool("Graphics", "fullscreen", false);
        m_borderless         = cfg.GetBool("Graphics", "borderless", false);
        m_vsync              = cfg.GetBool("Graphics", "vsync", true);
        m_fpsLimit           = static_cast<u32>(std::max<i64>(0, cfg.GetInt("Graphics", "fps_limit", 0)));
        m_shadowQuality      = static_cast<u32>(std::clamp<i64>(cfg.GetInt("Graphics", "shadow_quality", 2), 0, 4));
        m_postProcessQuality = static_cast<u32>(std::clamp<i64>(cfg.GetInt("Graphics", "post_process_quality", 2), 0, 3));
        m_textureQuality     = static_cast<u32>(std::clamp<i64>(cfg.GetInt("Graphics", "texture_quality", 2), 0, 2));
        m_antiAliasingMode   = static_cast<AntiAliasingMode>(std::clamp<i64>(cfg.GetInt("Graphics", "anti_aliasing", 2), 0, 3));
        m_renderScale        = std::clamp(static_cast<f32>(cfg.GetFloat("Graphics", "render_scale", 1.0)), 0.5f, 2.0f);

        m_masterVolume    = std::clamp(static_cast<f32>(cfg.GetFloat("Audio", "master_volume", 1.0)), 0.0f, 1.0f);
        m_musicVolume     = std::clamp(static_cast<f32>(cfg.GetFloat("Audio", "music_volume", 0.8)), 0.0f, 1.0f);
        m_sfxVolume       = std::clamp(static_cast<f32>(cfg.GetFloat("Audio", "sfx_volume", 1.0)), 0.0f, 1.0f);
        m_voiceVolume     = std::clamp(static_cast<f32>(cfg.GetFloat("Audio", "voice_volume", 1.0)), 0.0f, 1.0f);
        m_ambientVolume   = std::clamp(static_cast<f32>(cfg.GetFloat("Audio", "ambient_volume", 0.8)), 0.0f, 1.0f);
        m_muteOnFocusLoss = cfg.GetBool("Audio", "mute_on_focus_loss", false);

        m_mouseSensitivity   = std::clamp(static_cast<f32>(cfg.GetFloat("Input", "mouse_sensitivity", 1.0)), 0.05f, 10.0f);
        m_gamepadSensitivity = std::clamp(static_cast<f32>(cfg.GetFloat("Input", "gamepad_sensitivity", 1.0)), 0.05f, 10.0f);
        m_invertMouseY       = cfg.GetBool("Input", "invert_mouse_y", false);
        m_invertGamepadY     = cfg.GetBool("Input", "invert_gamepad_y", false);
        m_gamepadDeadzone    = std::clamp(static_cast<f32>(cfg.GetFloat("Input", "gamepad_deadzone", 0.15)), 0.0f, 0.5f);

        m_language                = cfg.GetString("General", "language", "en");
        m_showFps                 = cfg.GetBool("General", "show_fps", false);
        m_autosaveIntervalSeconds = static_cast<u32>(std::max<i64>(0, cfg.GetInt("General", "autosave_interval", 300)));
    }

    bool EngineSettings::Apply()
    {
        auto& cfg = Config::Get();

        cfg.SetUserOverride("Graphics", "resolution_width", static_cast<i64>(m_resolutionWidth));
        cfg.SetUserOverride("Graphics", "resolution_height", static_cast<i64>(m_resolutionHeight));
        cfg.SetUserOverride("Graphics", "fullscreen", m_fullscreen);
        cfg.SetUserOverride("Graphics", "borderless", m_borderless);
        cfg.SetUserOverride("Graphics", "vsync", m_vsync);
        cfg.SetUserOverride("Graphics", "fps_limit", static_cast<i64>(m_fpsLimit));
        cfg.SetUserOverride("Graphics", "shadow_quality", static_cast<i64>(m_shadowQuality));
        cfg.SetUserOverride("Graphics", "post_process_quality", static_cast<i64>(m_postProcessQuality));
        cfg.SetUserOverride("Graphics", "texture_quality", static_cast<i64>(m_textureQuality));
        cfg.SetUserOverride("Graphics", "anti_aliasing", static_cast<i64>(m_antiAliasingMode));
        cfg.SetUserOverride("Graphics", "render_scale", static_cast<f64>(m_renderScale));

        cfg.SetUserOverride("Audio", "master_volume", static_cast<f64>(m_masterVolume));
        cfg.SetUserOverride("Audio", "music_volume", static_cast<f64>(m_musicVolume));
        cfg.SetUserOverride("Audio", "sfx_volume", static_cast<f64>(m_sfxVolume));
        cfg.SetUserOverride("Audio", "voice_volume", static_cast<f64>(m_voiceVolume));
        cfg.SetUserOverride("Audio", "ambient_volume", static_cast<f64>(m_ambientVolume));
        cfg.SetUserOverride("Audio", "mute_on_focus_loss", m_muteOnFocusLoss);

        cfg.SetUserOverride("Input", "mouse_sensitivity", static_cast<f64>(m_mouseSensitivity));
        cfg.SetUserOverride("Input", "gamepad_sensitivity", static_cast<f64>(m_gamepadSensitivity));
        cfg.SetUserOverride("Input", "invert_mouse_y", m_invertMouseY);
        cfg.SetUserOverride("Input", "invert_gamepad_y", m_invertGamepadY);
        cfg.SetUserOverride("Input", "gamepad_deadzone", static_cast<f64>(m_gamepadDeadzone));

        cfg.SetUserOverride("General", "language", m_language);
        cfg.SetUserOverride("General", "show_fps", m_showFps);
        cfg.SetUserOverride("General", "autosave_interval", static_cast<i64>(m_autosaveIntervalSeconds));

        bool saved = true;
        if (!m_settingsFilePath.empty())
        {
            const std::string parentDir = FileSystem::GetParentDirectory(m_settingsFilePath);
            if (!parentDir.empty())
            {
                FileSystem::Get().CreateDirectoryRecursive(parentDir);
            }
            saved = cfg.SaveUserOverrides(m_settingsFilePath);
            if (!saved)
            {
                LACRIMA_LOG_ERROR(LogCategory::Config, "EngineSettings: failed to save user settings to {}", m_settingsFilePath);
            }
        }

        const auto changes = m_pendingChanges;
        m_pendingChanges.clear();
        m_dirty = false;

        const auto listeners = m_listeners;
        for (const auto& [cat, key] : changes)
        {
            for (const auto& entry : listeners)
            {
                if (entry.callback) entry.callback(cat, key);
            }
        }

        return saved;
    }

    void EngineSettings::ResetToDefaults()
    {
        if (!m_settingsFilePath.empty() && FileSystem::Get().Exists(m_settingsFilePath))
        {
            FileSystem::Get().RemoveFile(m_settingsFilePath);
        }

        // Reload empty user layer by writing an empty file or resetting fields from engine/game defaults.
        // Config::LoadUserOverrides replaces m_userOverrides when given a valid file; remove and re-read defaults.
        m_resolutionWidth    = 1280;
        m_resolutionHeight   = 720;
        m_fullscreen         = false;
        m_borderless         = false;
        m_vsync              = true;
        m_fpsLimit           = 0;
        m_shadowQuality      = 2;
        m_postProcessQuality = 2;
        m_textureQuality     = 2;
        m_antiAliasingMode   = AntiAliasingMode::TAA;
        m_renderScale        = 1.0f;

        m_masterVolume    = 1.0f;
        m_musicVolume     = 0.8f;
        m_sfxVolume       = 1.0f;
        m_voiceVolume     = 1.0f;
        m_ambientVolume   = 0.8f;
        m_muteOnFocusLoss = false;

        m_mouseSensitivity   = 1.0f;
        m_gamepadSensitivity = 1.0f;
        m_invertMouseY       = false;
        m_invertGamepadY     = false;
        m_gamepadDeadzone    = 0.15f;

        m_language                = "en";
        m_showFps                 = false;
        m_autosaveIntervalSeconds = 300;

        m_dirty = true;
        MarkChanged("All", "reset");
        Apply();
    }

    void EngineSettings::MarkChanged(const std::string& category, const std::string& key)
    {
        m_dirty = true;
        m_pendingChanges.emplace_back(category, key);
    }

    void EngineSettings::SetResolution(u32 width, u32 height)
    {
        m_resolutionWidth  = std::max<u32>(320, width);
        m_resolutionHeight = std::max<u32>(240, height);
        MarkChanged("Graphics", "resolution");
    }

    void EngineSettings::SetFullscreen(bool fullscreen)         { m_fullscreen = fullscreen; MarkChanged("Graphics", "fullscreen"); }
    void EngineSettings::SetBorderless(bool borderless)         { m_borderless = borderless; MarkChanged("Graphics", "borderless"); }
    void EngineSettings::SetVSync(bool vsync)                   { m_vsync = vsync; MarkChanged("Graphics", "vsync"); }
    void EngineSettings::SetFpsLimit(u32 fpsLimit)              { m_fpsLimit = fpsLimit; MarkChanged("Graphics", "fps_limit"); }
    void EngineSettings::SetShadowQuality(u32 quality)          { m_shadowQuality = std::min<u32>(quality, 4); MarkChanged("Graphics", "shadow_quality"); }
    void EngineSettings::SetPostProcessQuality(u32 quality)     { m_postProcessQuality = std::min<u32>(quality, 3); MarkChanged("Graphics", "post_process_quality"); }
    void EngineSettings::SetTextureQuality(u32 quality)         { m_textureQuality = std::min<u32>(quality, 2); MarkChanged("Graphics", "texture_quality"); }
    void EngineSettings::SetAntiAliasingMode(AntiAliasingMode m){ m_antiAliasingMode = m; MarkChanged("Graphics", "anti_aliasing"); }
    void EngineSettings::SetRenderScale(f32 scale)              { m_renderScale = std::clamp(scale, 0.5f, 2.0f); MarkChanged("Graphics", "render_scale"); }

    void EngineSettings::SetMasterVolume(f32 volume)            { m_masterVolume = std::clamp(volume, 0.0f, 1.0f); MarkChanged("Audio", "master_volume"); }
    void EngineSettings::SetMusicVolume(f32 volume)             { m_musicVolume = std::clamp(volume, 0.0f, 1.0f); MarkChanged("Audio", "music_volume"); }
    void EngineSettings::SetSfxVolume(f32 volume)               { m_sfxVolume = std::clamp(volume, 0.0f, 1.0f); MarkChanged("Audio", "sfx_volume"); }
    void EngineSettings::SetVoiceVolume(f32 volume)             { m_voiceVolume = std::clamp(volume, 0.0f, 1.0f); MarkChanged("Audio", "voice_volume"); }
    void EngineSettings::SetAmbientVolume(f32 volume)           { m_ambientVolume = std::clamp(volume, 0.0f, 1.0f); MarkChanged("Audio", "ambient_volume"); }
    void EngineSettings::SetMuteOnFocusLoss(bool mute)          { m_muteOnFocusLoss = mute; MarkChanged("Audio", "mute_on_focus_loss"); }

    void EngineSettings::SetMouseSensitivity(f32 sensitivity)   { m_mouseSensitivity = std::clamp(sensitivity, 0.05f, 10.0f); MarkChanged("Input", "mouse_sensitivity"); }
    void EngineSettings::SetGamepadSensitivity(f32 sensitivity) { m_gamepadSensitivity = std::clamp(sensitivity, 0.05f, 10.0f); MarkChanged("Input", "gamepad_sensitivity"); }
    void EngineSettings::SetInvertMouseY(bool invert)           { m_invertMouseY = invert; MarkChanged("Input", "invert_mouse_y"); }
    void EngineSettings::SetInvertGamepadY(bool invert)         { m_invertGamepadY = invert; MarkChanged("Input", "invert_gamepad_y"); }
    void EngineSettings::SetGamepadDeadzone(f32 deadzone)       { m_gamepadDeadzone = std::clamp(deadzone, 0.0f, 0.5f); MarkChanged("Input", "gamepad_deadzone"); }

    void EngineSettings::SetLanguage(std::string language)      { m_language = std::move(language); MarkChanged("General", "language"); }
    void EngineSettings::SetShowFps(bool show)                  { m_showFps = show; MarkChanged("General", "show_fps"); }
    void EngineSettings::SetAutosaveIntervalSeconds(u32 s)      { m_autosaveIntervalSeconds = s; MarkChanged("General", "autosave_interval"); }

    u32 EngineSettings::AddChangeListener(SettingsChangedCallback callback)
    {
        const u32 id = m_nextListenerId++;
        m_listeners.push_back({ id, std::move(callback) });
        return id;
    }

    void EngineSettings::RemoveChangeListener(u32 listenerId)
    {
        for (usize i = 0; i < m_listeners.size(); ++i)
        {
            if (m_listeners[i].id == listenerId)
            {
                m_listeners.erase(m_listeners.begin() + static_cast<isize>(i));
                return;
            }
        }
    }
}
