// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/save/AutoSaveManager.h"

#include "core/logging/Logger.h"

#include <algorithm>

namespace lacrima::save
{
    void AutoSaveManager::SetMaxAutoSaveSlots(u32 maxSlots)
    {
        m_maxAutoSaveSlots = std::max<u32>(1, maxSlots);
        m_nextAutoSaveIndex %= m_maxAutoSaveSlots;
    }

    void AutoSaveManager::SetIntervalSeconds(f64 intervalSeconds)
    {
        m_intervalSeconds = std::max(0.0, intervalSeconds);
    }

    bool AutoSaveManager::Update(f64 deltaSeconds, const sim::SimulationWorld& world, u64 playTimeSeconds)
    {
        if (!m_enabled || m_intervalSeconds <= 0.0 || deltaSeconds <= 0.0)
        {
            return false;
        }

        m_elapsedSeconds += deltaSeconds;
        if (m_elapsedSeconds < m_intervalSeconds)
        {
            return false;
        }

        m_elapsedSeconds = 0.0;
        const GameSavePayload payload = m_payloadProvider ? m_payloadProvider() : GameSavePayload{};
        return TriggerAutoSave(world, payload, playTimeSeconds);
    }

    bool AutoSaveManager::TriggerAutoSave(const sim::SimulationWorld& world,
                                          const GameSavePayload& payload,
                                          u64 playTimeSeconds)
    {
        const std::string slotName = "autosave_" + std::to_string(m_nextAutoSaveIndex);
        const bool ok = SaveGameManager::SaveGameToSlot(slotName, world, payload, playTimeSeconds);
        if (ok)
        {
            m_nextAutoSaveIndex = (m_nextAutoSaveIndex + 1) % m_maxAutoSaveSlots;
            LACRIMA_LOG_INFO(LogCategory::Simulation, "AutoSaveManager: saved rotating slot '{}'", slotName);
        }
        return ok;
    }

    bool AutoSaveManager::QuickSave(const sim::SimulationWorld& world,
                                    const GameSavePayload& payload,
                                    u64 playTimeSeconds)
    {
        return SaveGameManager::SaveGameToSlot("quicksave", world, payload, playTimeSeconds);
    }

    bool AutoSaveManager::QuickLoad(sim::SimulationWorld& world, GameSavePayload& outPayload)
    {
        return SaveGameManager::LoadGameFromSlot("quicksave", world, outPayload);
    }

    SaveSlotKind AutoSaveManager::ClassifySlotName(const std::string& slotName)
    {
        if (slotName.rfind("autosave_", 0) == 0) return SaveSlotKind::Auto;
        if (slotName == "quicksave") return SaveSlotKind::Quick;
        return SaveSlotKind::Manual;
    }

    std::vector<SaveSlotMetadata> AutoSaveManager::ListSlotsSorted(std::optional<SaveSlotKind> filterKind)
    {
        const std::vector<SaveGameHeader> rawHeaders = SaveGameManager::ListAllSaveSlots();
        std::vector<SaveSlotMetadata> result;
        result.reserve(rawHeaders.size());

        for (const auto& hdr : rawHeaders)
        {
            std::string name(hdr.saveName, strnlen(hdr.saveName, sizeof(hdr.saveName)));
            const SaveSlotKind kind = ClassifySlotName(name);
            if (filterKind.has_value() && kind != *filterKind)
            {
                continue;
            }
            result.push_back({ std::move(name), kind, hdr });
        }

        std::sort(result.begin(), result.end(), [](const SaveSlotMetadata& a, const SaveSlotMetadata& b) {
            return a.header.timestamp > b.header.timestamp;
        });

        return result;
    }

    std::optional<SaveSlotMetadata> AutoSaveManager::GetLatestSave(std::optional<SaveSlotKind> filterKind)
    {
        auto sorted = ListSlotsSorted(filterKind);
        if (sorted.empty()) return std::nullopt;
        return sorted.front();
    }
}
