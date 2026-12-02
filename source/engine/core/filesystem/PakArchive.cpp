// Copyright Neofilisoft. All Rights Reserved.
#include "core/filesystem/PakArchive.h"

#include "core/filesystem/FileSystem.h"
#include "core/io/Compression.h"
#include "core/logging/Logger.h"

#include <cstring>
#include <filesystem>
#include <fstream>

namespace lacrima
{
    namespace fs = std::filesystem;

    namespace
    {
        std::string NormalizePakKey(std::string path)
        {
            path = FileSystem::NormalizeSeparators(path);
            while (!path.empty() && path.front() == '/')
            {
                path.erase(path.begin());
            }
            return path;
        }
    }

    bool PakWriter::AddMemory(const std::string& virtualPath, const std::vector<u8>& data, bool compress)
    {
        if (virtualPath.empty()) return false;

        PendingEntry entry{};
        entry.virtualPath      = NormalizePakKey(virtualPath);
        entry.uncompressedSize = data.size();

        if (compress && !data.empty())
        {
            std::vector<u8> compressed = io::Compression::Compress(data.data(), data.size());
            if (!compressed.empty() && compressed.size() < data.size())
            {
                entry.payload    = std::move(compressed);
                entry.compressed = true;
            }
            else
            {
                entry.payload    = data;
                entry.compressed = false;
            }
        }
        else
        {
            entry.payload    = data;
            entry.compressed = false;
        }

        m_entries.push_back(std::move(entry));
        return true;
    }

    bool PakWriter::AddFileFromDisk(const std::string& virtualPath, const std::string& diskPath, bool compress)
    {
        auto bytes = FileSystem::Get().ReadEntireFile(diskPath);
        if (!bytes.has_value())
        {
            LACRIMA_LOG_ERROR(LogCategory::FileSystem, "PakWriter: failed to read {}", diskPath);
            return false;
        }
        return AddMemory(virtualPath, *bytes, compress);
    }

    bool PakWriter::AddDirectory(const std::string& virtualRoot, const std::string& diskDirectory, bool compress)
    {
        std::error_code ec;
        if (!fs::exists(diskDirectory, ec) || !fs::is_directory(diskDirectory, ec))
        {
            return false;
        }

        const fs::path base(diskDirectory);
        for (const auto& it : fs::recursive_directory_iterator(base, ec))
        {
            if (ec) return false;
            if (!it.is_regular_file(ec)) continue;

            const fs::path rel = fs::relative(it.path(), base, ec);
            if (ec) continue;

            const std::string vpath = virtualRoot.empty()
                ? rel.generic_string()
                : (NormalizePakKey(virtualRoot) + "/" + rel.generic_string());
            AddFileFromDisk(vpath, it.path().string(), compress);
        }
        return true;
    }

    bool PakWriter::WriteToFile(const std::string& pakPath) const
    {
        const std::string parent = FileSystem::GetParentDirectory(pakPath);
        if (!parent.empty())
        {
            FileSystem::Get().CreateDirectoryRecursive(parent);
        }

        std::ofstream out(pakPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
        {
            LACRIMA_LOG_ERROR(LogCategory::FileSystem, "PakWriter: failed to open output {}", pakPath);
            return false;
        }

        const u32 entryCount = static_cast<u32>(m_entries.size());
        out.write(reinterpret_cast<const char*>(&kPakMagic), sizeof(kPakMagic));
        out.write(reinterpret_cast<const char*>(&kPakVersion), sizeof(kPakVersion));
        out.write(reinterpret_cast<const char*>(&entryCount), sizeof(entryCount));

        // Compute table size to determine payload offsets.
        u64 tableBytes = 0;
        for (const auto& e : m_entries)
        {
            tableBytes += sizeof(u32) + e.virtualPath.size() + sizeof(u64) * 3 + sizeof(u8);
        }

        u64 cursorOffset = sizeof(kPakMagic) + sizeof(kPakVersion) + sizeof(entryCount) + tableBytes;
        for (const auto& e : m_entries)
        {
            const u32 pathLen = static_cast<u32>(e.virtualPath.size());
            const u64 compSize = e.payload.size();
            const u8 compFlag  = e.compressed ? 1 : 0;

            out.write(reinterpret_cast<const char*>(&pathLen), sizeof(pathLen));
            out.write(e.virtualPath.data(), pathLen);
            out.write(reinterpret_cast<const char*>(&cursorOffset), sizeof(cursorOffset));
            out.write(reinterpret_cast<const char*>(&compSize), sizeof(compSize));
            out.write(reinterpret_cast<const char*>(&e.uncompressedSize), sizeof(e.uncompressedSize));
            out.write(reinterpret_cast<const char*>(&compFlag), sizeof(compFlag));

            cursorOffset += compSize;
        }

        for (const auto& e : m_entries)
        {
            if (!e.payload.empty())
            {
                out.write(reinterpret_cast<const char*>(e.payload.data()), static_cast<std::streamsize>(e.payload.size()));
            }
        }

        return out.good();
    }

    bool PakArchive::Open(const std::string& pakPath)
    {
        Close();

        std::ifstream in(pakPath, std::ios::binary);
        if (!in.is_open())
        {
            LACRIMA_LOG_ERROR(LogCategory::FileSystem, "PakArchive: cannot open {}", pakPath);
            return false;
        }

        u32 magic = 0, version = 0, entryCount = 0;
        in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        in.read(reinterpret_cast<char*>(&version), sizeof(version));
        in.read(reinterpret_cast<char*>(&entryCount), sizeof(entryCount));

        if (!in.good() || magic != kPakMagic || version != kPakVersion)
        {
            LACRIMA_LOG_ERROR(LogCategory::FileSystem, "PakArchive: invalid header in {}", pakPath);
            return false;
        }

        for (u32 i = 0; i < entryCount; ++i)
        {
            u32 pathLen = 0;
            in.read(reinterpret_cast<char*>(&pathLen), sizeof(pathLen));
            if (!in.good() || pathLen > 4096) return false;

            PakEntryInfo info{};
            info.virtualPath.resize(pathLen);
            in.read(info.virtualPath.data(), pathLen);

            u8 compFlag = 0;
            in.read(reinterpret_cast<char*>(&info.offset), sizeof(info.offset));
            in.read(reinterpret_cast<char*>(&info.compressedSize), sizeof(info.compressedSize));
            in.read(reinterpret_cast<char*>(&info.uncompressedSize), sizeof(info.uncompressedSize));
            in.read(reinterpret_cast<char*>(&compFlag), sizeof(compFlag));
            info.compressed = compFlag != 0;

            if (!in.good()) return false;
            m_index[info.virtualPath] = info;
        }

        m_pakPath = pakPath;
        m_isOpen  = true;
        return true;
    }

    void PakArchive::Close()
    {
        m_index.clear();
        m_pakPath.clear();
        m_isOpen = false;
    }

    bool PakArchive::Contains(const std::string& virtualPath) const
    {
        return m_index.find(NormalizePakKey(virtualPath)) != m_index.end();
    }

    std::optional<std::vector<u8>> PakArchive::ReadEntry(const std::string& virtualPath) const
    {
        if (!m_isOpen) return std::nullopt;
        auto it = m_index.find(NormalizePakKey(virtualPath));
        if (it == m_index.end()) return std::nullopt;

        const PakEntryInfo& info = it->second;
        std::ifstream in(m_pakPath, std::ios::binary);
        if (!in.is_open()) return std::nullopt;

        in.seekg(static_cast<std::streamoff>(info.offset), std::ios::beg);
        std::vector<u8> raw(info.compressedSize);
        if (info.compressedSize > 0)
        {
            in.read(reinterpret_cast<char*>(raw.data()), static_cast<std::streamsize>(info.compressedSize));
            if (!in.good()) return std::nullopt;
        }

        if (!info.compressed)
        {
            return raw;
        }

        std::vector<u8> decompressed = io::Compression::Decompress(raw.data(), raw.size(), info.uncompressedSize);
        if (decompressed.size() != info.uncompressedSize) return std::nullopt;
        return decompressed;
    }

    std::vector<std::string> PakArchive::ListEntries() const
    {
        std::vector<std::string> keys;
        keys.reserve(m_index.size());
        for (const auto& [k, v] : m_index) keys.push_back(k);
        return keys;
    }
}
