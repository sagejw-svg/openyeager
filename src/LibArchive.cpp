// SPDX-License-Identifier: GPL-3.0-or-later
#include "LibArchive.h"

#include "Lzss.h"

#include <cstring>
#include <fstream>

namespace yeager
{
namespace
{

constexpr char kMagic[5] = {'E', 'A', 'L', 'I', 'B'};
constexpr std::size_t kEntryBytes = 18;
constexpr std::size_t kHeaderBytes = 7;

void appendU16(std::vector<std::uint8_t>& out, std::uint16_t value)
{
    out.push_back(std::uint8_t(value & 0xffu));
    out.push_back(std::uint8_t((value >> 8) & 0xffu));
}

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    out.push_back(std::uint8_t(value & 0xffu));
    out.push_back(std::uint8_t((value >> 8) & 0xffu));
    out.push_back(std::uint8_t((value >> 16) & 0xffu));
    out.push_back(std::uint8_t((value >> 24) & 0xffu));
}

std::uint16_t readU16(const std::vector<std::uint8_t>& bytes, std::size_t at)
{
    return std::uint16_t(bytes[at]) | (std::uint16_t(bytes[at + 1]) << 8);
}

std::uint32_t readU32(const std::vector<std::uint8_t>& bytes, std::size_t at)
{
    return std::uint32_t(bytes[at]) | (std::uint32_t(bytes[at + 1]) << 8) | (std::uint32_t(bytes[at + 2]) << 16) |
           (std::uint32_t(bytes[at + 3]) << 24);
}

std::string nameFromField(const std::uint8_t* field)
{
    std::size_t length = 0;
    while (length < 13 && field[length] != 0)
    {
        ++length;
    }
    return std::string(reinterpret_cast<const char*>(field), length);
}

} // namespace

bool isSafeLibName(const std::string& name)
{
    if (name.empty() || name.size() > 12)
    {
        return false;
    }
    if (name == "." || name == "..")
    {
        return false;
    }
    for (unsigned char ch : name)
    {
        if (ch < 32 || ch > 126)
        {
            return false;
        }
        if (ch == '/' || ch == '\\' || ch == ':')
        {
            return false;
        }
    }
    return true;
}

Result<std::vector<std::uint8_t>> writeLib(const std::vector<LibFile>& files)
{
    if (files.size() > 65535)
    {
        return Result<std::vector<std::uint8_t>>::failure("EALIB holds at most 65535 files");
    }
    for (const LibFile& file : files)
    {
        if (!isSafeLibName(file.name))
        {
            return Result<std::vector<std::uint8_t>>::failure("illegal archive name \"" + file.name + "\"");
        }
    }

    const std::size_t entryCount = files.size() + 1;
    const std::uint32_t dataStart = std::uint32_t(kHeaderBytes + entryCount * kEntryBytes);
    std::uint32_t cursor = dataStart;
    std::vector<std::uint32_t> offsets;
    offsets.reserve(entryCount);
    for (const LibFile& file : files)
    {
        offsets.push_back(cursor);
        cursor += std::uint32_t(file.bytes.size());
    }
    offsets.push_back(cursor);

    std::vector<std::uint8_t> out;
    out.reserve(cursor);
    out.insert(out.end(), kMagic, kMagic + 5);
    appendU16(out, std::uint16_t(files.size()));
    for (std::size_t i = 0; i < files.size(); ++i)
    {
        std::uint8_t name[13] = {};
        std::memcpy(name, files[i].name.data(), files[i].name.size());
        out.insert(out.end(), name, name + 13);
        out.push_back(files[i].encoding);
        appendU32(out, offsets[i]);
    }
    std::uint8_t terminator[13] = {};
    out.insert(out.end(), terminator, terminator + 13);
    out.push_back(0);
    appendU32(out, offsets.back());
    for (const LibFile& file : files)
    {
        out.insert(out.end(), file.bytes.begin(), file.bytes.end());
    }
    return Result<std::vector<std::uint8_t>>::success(std::move(out));
}

Result<LibArchive> LibArchive::open(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        return Result<LibArchive>::failure("could not open " + pathToUtf8(path));
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return parse(bytes, pathToUtf8(path.filename()));
}

Result<LibArchive> LibArchive::parse(const std::vector<std::uint8_t>& bytes, const std::string& label)
{
    if (bytes.size() < kHeaderBytes)
    {
        return Result<LibArchive>::failure(label + " is too small to be an EALIB archive");
    }
    if (std::memcmp(bytes.data(), kMagic, 5) != 0)
    {
        return Result<LibArchive>::failure(label + " does not start with the EALIB signature");
    }

    const std::uint16_t fileCount = readU16(bytes, 5);
    const std::size_t directoryCount = std::size_t(fileCount) + 1;
    const std::size_t tableBytes = kHeaderBytes + directoryCount * kEntryBytes;
    if (tableBytes > bytes.size())
    {
        return Result<LibArchive>::failure(label + " directory does not fit in the file");
    }

    struct RawEntry
    {
        std::string name;
        std::uint32_t offset;
        std::uint8_t encoding;
    };
    std::vector<RawEntry> raw;
    raw.reserve(directoryCount);
    for (std::size_t i = 0; i < directoryCount; ++i)
    {
        const std::size_t at = kHeaderBytes + i * kEntryBytes;
        const std::uint8_t flag = bytes[at + 13];
        const bool isTerminator = (i + 1 == directoryCount);
        if (!isTerminator && flag != 0 && flag != 1 && flag != 3)
        {
            return Result<LibArchive>::failure(
                label + " entry " + std::to_string(i) + " has encoding flag " + std::to_string(flag) +
                " (0 raw, 1 LZSS, 3 picture)");
        }
        RawEntry entry;
        entry.name = nameFromField(bytes.data() + at);
        entry.offset = readU32(bytes, at + 14);
        entry.encoding = flag;
        raw.push_back(entry);
    }

    const RawEntry& terminator = raw.back();
    if (!terminator.name.empty())
    {
        return Result<LibArchive>::failure(
            label + " directory does not end with the empty terminator used to size the last file");
    }
    if (terminator.offset != bytes.size())
    {
        return Result<LibArchive>::failure(
            label + " terminator offset is " + std::to_string(terminator.offset) + " but the file is " +
            std::to_string(bytes.size()) + " bytes");
    }

    LibArchive archive;
    archive.m_bytes = bytes;
    std::uint32_t previous = 0;
    bool havePrevious = false;
    for (std::size_t i = 0; i < fileCount; ++i)
    {
        const RawEntry& entry = raw[i];
        const std::uint32_t next = raw[i + 1].offset;
        if (entry.offset < tableBytes || entry.offset > bytes.size() || next < entry.offset || next > bytes.size())
        {
            return Result<LibArchive>::failure(
                label + " entry \"" + entry.name + "\" has a data range outside the file");
        }
        if (havePrevious && entry.offset < previous)
        {
            return Result<LibArchive>::failure(label + " directory offsets go backwards at \"" + entry.name + "\"");
        }
        if (!isSafeLibName(entry.name))
        {
            return Result<LibArchive>::failure(label + " contains an unsafe file name");
        }
        LibEntry stored;
        stored.name = entry.name;
        stored.offset = entry.offset;
        stored.size = next - entry.offset;
        stored.encoding = static_cast<LibEncoding>(entry.encoding);
        archive.m_entries.push_back(stored);
        previous = entry.offset;
        havePrevious = true;
    }
    return Result<LibArchive>::success(std::move(archive));
}

const std::vector<LibEntry>& LibArchive::entries() const
{
    return m_entries;
}

const std::vector<std::uint8_t>& LibArchive::bytes() const
{
    return m_bytes;
}

const LibEntry* LibArchive::find(const std::string& name) const
{
    std::string want = name;
    for (char& ch : want)
    {
        if (ch >= 'A' && ch <= 'Z')
        {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    for (const LibEntry& entry : m_entries)
    {
        std::string have = entry.name;
        for (char& ch : have)
        {
            if (ch >= 'A' && ch <= 'Z')
            {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
        }
        if (have == want)
        {
            return &entry;
        }
    }
    return nullptr;
}

std::vector<std::uint8_t> LibArchive::read(const LibEntry& entry) const
{
    if (std::size_t(entry.offset) + entry.size > m_bytes.size())
    {
        return {};
    }
    return std::vector<std::uint8_t>(
        m_bytes.begin() + static_cast<std::ptrdiff_t>(entry.offset),
        m_bytes.begin() + static_cast<std::ptrdiff_t>(entry.offset + entry.size));
}

Result<std::vector<std::uint8_t>> LibArchive::readDecoded(const LibEntry& entry) const
{
    std::vector<std::uint8_t> raw = read(entry);
    if (entry.encoding == LibEncoding::Raw)
    {
        return Result<std::vector<std::uint8_t>>::success(std::move(raw));
    }
    if (entry.encoding == LibEncoding::Lzss)
    {
        return lzssDecompress(raw);
    }
    return Result<std::vector<std::uint8_t>>::failure(entry.name + " is a picture container and is not decoded");
}

} // namespace yeager
