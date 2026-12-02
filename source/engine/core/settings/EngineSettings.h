// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <functional>
#include <string>
#include <vector>

namespace lacrima
{
    using SettingsChangedCallback = std::function<void(const std::string& category, const std::string& key)>;

    enum class AntiAliasingMode : u32
    {
        Off  = 0,
        FXAA = 1,
        TAA  = 2,
        FSR  = 3
    };

    class EngineSettings
    {
    public:
        static EngineSettings& Get();

        // Loads all settings from Config (user -> game -> engine defaults).
        // If userSettingsPath is empty, resolves "<contentRoot>/user_settings.cfg".
        void Initialize(const std::string& userSettingsPath = "");

        // Writes current values to Config user overrides and persists to disk.
        bool Apply();

        // Clears user overrides and reloads from engine/game defaults.
        void ResetToDefaults();

        bool IsDirty() const { return m_dirty; }
        const std::string& GetSettingsFilePath() const { return m_settingsFilePath; }
        void SetSettingsFilePath(std::string path) { m_settingsFilePath = std::move(path); }

        // --- Graphics ---
        u32 GetResolutionWidth() const { return m_resolutionWidth; }
        u32 GetResolutionHeight() const { return m_resolutionHeight; }
        void SetResolution(u32 width, u32 height);

        bool IsFullscreen() const { return m_fullscreen; }
        void SetFullscreen(bool fullscreen);

        bool IsBorderless() const { return m_borderless; }
        void SetBorderless(bool borderless);

        bool IsVSync() const { return m_vsync; }
        void SetVSync(bool vsync);

        u32 GetFpsLimit() const { return m_fpsLimit; }
        void SetFpsLimit(u32 fpsLimit);

        u32 GetShadowQuality() const { return m_shadowQuality; }
        void SetShadowQuality(u32 quality);

        u32 GetPostProcessQuality() const { return m_postProcessQuality; }
        void SetPostProcessQuality(u32 quality);

        u32 GetTextureQuality() const { return m_textureQuality; }
        void SetTextureQuality(u32 quality);

        AntiAliasingMode GetAntiAliasingMode() const { return m_antiAliasingMode; }
        void SetAntiAliasingMode(AntiAliasingMode mode);

        f32 GetRenderScale() const { return m_renderScale; }
        void SetRenderScale(f32 scale);

        // --- Audio ---
        f32 GetMasterVolume() const { return m_masterVolume; }
        void SetMasterVolume(f32 volume);

        f32 GetMusicVolume() const { return m_musicVolume; }
        void SetMusicVolume(f32 volume);

        f32 GetSfxVolume() const { return m_sfxVolume; }
        void SetSfxVolume(f32 volume);

        f32 GetVoiceVolume() const { return m_voiceVolume; }
        void SetVoiceVolume(f32 volume);

        f32 GetAmbientVolume() const { return m_ambientVolume; }
        void SetAmbientVolume(f32 volume);

        bool IsMuteOnFocusLoss() const { return m_muteOnFocusLoss; }
        void SetMuteOnFocusLoss(bool mute);

        // --- Input ---
        f32 GetMouseSensitivity() const { return m_mouseSensitivity; }
        void SetMouseSensitivity(f32 sensitivity);

        f32 GetGamepadSensitivity() const { return m_gamepadSensitivity; }
        void SetGamepadSensitivity(f32 sensitivity);

        bool IsInvertMouseY() const { return m_invertMouseY; }
        void SetInvertMouseY(bool invert);

        bool IsInvertGamepadY() const { return m_invertGamepadY; }
        void SetInvertGamepadY(bool invert);

        f32 GetGamepadDeadzone() const { return m_gamepadDeadzone; }
        void SetGamepadDeadzone(f32 deadzone);

        // --- General ---
        const std::string& GetLanguage() const { return m_language; }
        void SetLanguage(std::string language);

        bool GetShowFps() const { return m_showFps; }
        void SetShowFps(bool show);

        u32 GetAutosaveIntervalSeconds() const { return m_autosaveIntervalSeconds; }
        void SetAutosaveIntervalSeconds(u32 seconds);

        // --- Change Observers ---
        u32 AddChangeListener(SettingsChangedCallback callback);
        void RemoveChangeListener(u32 listenerId);

    private:
        EngineSettings() = default;

        void ReadFromConfig();
        void MarkChanged(const std::string& category, const std::string& key);

        std::string m_settingsFilePath;
        bool m_dirty = false;

        // Graphics
        u32 m_resolutionWidth    = 1280;
        u32 m_resolutionHeight   = 720;
        bool m_fullscreen        = false;
        bool m_borderless        = false;
        bool m_vsync             = true;
        u32 m_fpsLimit           = 0;
        u32 m_shadowQuality      = 2;
        u32 m_postProcessQuality = 2;
        u32 m_textureQuality     = 2;
        AntiAliasingMode m_antiAliasingMode = AntiAliasingMode::TAA;
        f32 m_renderScale        = 1.0f;

        // Audio
        f32 m_masterVolume  = 1.0f;
        f32 m_musicVolume   = 0.8f;
        f32 m_sfxVolume     = 1.0f;
        f32 m_voiceVolume   = 1.0f;
        f32 m_ambientVolume = 0.8f;
        bool m_muteOnFocusLoss = false;

        // Input
        f32 m_mouseSensitivity   = 1.0f;
        f32 m_gamepadSensitivity = 1.0f;
        bool m_invertMouseY      = false;
        bool m_invertGamepadY    = false;
        f32 m_gamepadDeadzone    = 0.15f;

        // General
        std::string m_language        = "en";
        bool m_showFps                = false;
        u32 m_autosaveIntervalSeconds = 300;

        struct ListenerEntry
        {
            u32 id = 0;
            SettingsChangedCallback callback;
        };

        std::vector<ListenerEntry> m_listeners;
        std::vector<std::pair<std::string, std::string>> m_pendingChanges;
        u32 m_nextListenerId = 1;
    };
}
