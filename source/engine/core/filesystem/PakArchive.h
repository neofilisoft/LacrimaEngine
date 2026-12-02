// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima
{
    static constexpr u32 kPakMagic   = 0x4B41504C; // 'LPAK'
    static constexpr u32 kPakVersion = 1;

    struct PakEntryInfo
    {
        std::string virtualPath;
        u64 offset           = 0;
        u64 compressedSize   = 0;
        u64 uncompressedSize = 0;
        bool compressed      = false;
    };

    class PakWriter
    {
    public:
        bool AddMemory(const std::string& virtualPath, const std::vector<u8>& data, bool compress = true);
        bool AddFileFromDisk(const std::string& virtualPath, const std::string& diskPath, bool compress = true);
        bool AddDirectory(const std::string& virtualRoot, const std::string& diskDirectory, bool compress = true);
        bool WriteToFile(const std::string& pakPath) const;

        usize EntryCount() const { return m_entries.size(); }

    private:
        struct PendingEntry
        {
            std::string virtualPath;
            std::vector<u8> payload;
            u64 uncompressedSize = 0;
            bool compressed      = false;
        };

        std::vector<PendingEntry> m_entries;
    };

    class PakArchive
    {
    public:
        bool Open(const std::string& pakPath);
        void Close();

        bool IsOpen() const { return m_isOpen; }
        bool Contains(const std::string& virtualPath) const;
        std::optional<std::vector<u8>> ReadEntry(const std::string& virtualPath) const;
        std::vector<std::string> ListEntries() const;
        usize EntryCount() const { return m_index.size(); }

    private:
        std::string m_pakPath;
        std::unordered_map<std::string, PakEntryInfo> m_index;
        bool m_isOpen = false;
    };
}
