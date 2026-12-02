// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "simulation/save/SaveGameManager.h"
#include "simulation/save/SaveGameTypes.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace lacrima::save
{
    enum class SaveSlotKind : u8
    {
        Manual = 0,
        Auto   = 1,
        Quick  = 2
    };

    struct SaveSlotMetadata
    {
        std::string slotName;
        SaveSlotKind kind = SaveSlotKind::Manual;
        SaveGameHeader header{};
    };

    using AutoSavePayloadProvider = std::function<GameSavePayload()>;

    // Manages manual slots, QuickSave/QuickLoad, and rotating Auto-Save slots
    // driven by EngineSettings::GetAutosaveIntervalSeconds().
    class AutoSaveManager
    {
    public:
        AutoSaveManager() = default;

        void SetMaxAutoSaveSlots(u32 maxSlots);
        u32 GetMaxAutoSaveSlots() const { return m_maxAutoSaveSlots; }

        void SetIntervalSeconds(f64 intervalSeconds);
        f64 GetIntervalSeconds() const { return m_intervalSeconds; }

        void SetAutoSaveEnabled(bool enabled) { m_enabled = enabled; }
        bool IsAutoSaveEnabled() const { return m_enabled; }

        void SetPayloadProvider(AutoSavePayloadProvider provider) { m_payloadProvider = std::move(provider); }

        // Advances internal timer; triggers rotating auto-save when interval elapses.
        // Returns true if an auto-save was executed on this tick.
        bool Update(f64 deltaSeconds, const sim::SimulationWorld& world, u64 playTimeSeconds = 0);

        bool TriggerAutoSave(const sim::SimulationWorld& world,
                             const GameSavePayload& payload = {},
                             u64 playTimeSeconds = 0);

        bool QuickSave(const sim::SimulationWorld& world,
                       const GameSavePayload& payload = {},
                       u64 playTimeSeconds = 0);

        bool QuickLoad(sim::SimulationWorld& world, GameSavePayload& outPayload);

        // Lists all save slots sorted by newest timestamp first, optionally filtered by kind.
        static std::vector<SaveSlotMetadata> ListSlotsSorted(std::optional<SaveSlotKind> filterKind = std::nullopt);
        static SaveSlotKind ClassifySlotName(const std::string& slotName);
        static std::optional<SaveSlotMetadata> GetLatestSave(std::optional<SaveSlotKind> filterKind = std::nullopt);

        u32 GetNextAutoSaveIndex() const { return m_nextAutoSaveIndex; }
        f64 GetTimeSinceLastAutoSave() const { return m_elapsedSeconds; }
        void ResetTimer() { m_elapsedSeconds = 0.0; }

    private:
        u32 m_maxAutoSaveSlots  = 3;
        u32 m_nextAutoSaveIndex = 0;
        f64 m_intervalSeconds   = 300.0;
        f64 m_elapsedSeconds    = 0.0;
        bool m_enabled          = true;
        AutoSavePayloadProvider m_payloadProvider;
    };
}
