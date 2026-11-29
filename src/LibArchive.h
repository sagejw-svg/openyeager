// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace yeager
{

enum class LibEncoding : std::uint8_t
{
    Raw = 0,
    Lzss = 1,
    Pic = 3,
};

struct LibEntry
{
    std::string name;
    std::uint32_t offset;
    std::uint32_t size;
    LibEncoding encoding;
};

// In-memory view of one Electronic Arts EALIB archive.
// The bytes are kept so an entry can be sliced out without re-reading the file.
class LibArchive
{
public:
    static Result<LibArchive> open(const std::filesystem::path& path);
    static Result<LibArchive> parse(const std::vector<std::uint8_t>& bytes, const std::string& label);

    const std::vector<LibEntry>& entries() const;
    const std::vector<std::uint8_t>& bytes() const;
    const LibEntry* find(const std::string& name) const;
    std::vector<std::uint8_t> read(const LibEntry& entry) const;
    Result<std::vector<std::uint8_t>> readDecoded(const LibEntry& entry) const;

private:
    std::vector<LibEntry> m_entries;
    std::vector<std::uint8_t> m_bytes;
};

struct LibFile
{
    std::string name;
    std::vector<std::uint8_t> bytes;
    std::uint8_t encoding;

    LibFile()
        : encoding(0)
    {
    }
};

// Builds a canonical EALIB image. Used by tests and by anyone making a synthetic fixture.
// Real game archives are never written by the game itself.
Result<std::vector<std::uint8_t>> writeLib(const std::vector<LibFile>& files);

// True when a stored name is safe to use as a single path component.
bool isSafeLibName(const std::string& name);

} // namespace yeager
