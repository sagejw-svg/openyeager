// SPDX-License-Identifier: GPL-3.0-or-later
#include "Install.h"

#include "Sha256.h"

#include <fstream>
#include <sstream>

namespace yeager
{
namespace
{

std::string lowerCopy(std::string text)
{
    for (char& ch : text)
    {
        if (ch >= 'A' && ch <= 'Z')
        {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return text;
}

bool hashFile(const std::filesystem::path& path, std::string& hex, std::uint64_t& size, std::string& error)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        error = "could not read " + pathToUtf8(path);
        return false;
    }
    Sha256 hasher;
    std::uint8_t buffer[8192];
    size = 0;
    while (in)
    {
        in.read(reinterpret_cast<char*>(buffer), sizeof(buffer));
        std::streamsize got = in.gcount();
        if (got > 0)
        {
            hasher.update(buffer, static_cast<std::size_t>(got));
            size += static_cast<std::uint64_t>(got);
        }
    }
    hex = Sha256::toHex(hasher.finish());
    return true;
}

std::filesystem::path findChild(const std::filesystem::path& directory, const char* canonicalName)
{
    const std::string want = lowerCopy(canonicalName);
    std::error_code error;
    std::filesystem::directory_iterator it(directory, std::filesystem::directory_options::skip_permission_denied, error);
    if (error)
    {
        return {};
    }
    for (const std::filesystem::directory_entry& entry : it)
    {
        if (!entry.is_regular_file())
        {
            continue;
        }
        if (lowerCopy(entry.path().filename().string()) == want)
        {
            return entry.path();
        }
    }
    return {};
}

bool directoryHasPayload(const std::filesystem::path& directory)
{
    if (!findChild(directory, "YEAGER.EXE").empty())
    {
        return true;
    }
    int libs = 0;
    for (const ExpectedFile& expected : expectedDosV10Files())
    {
        if (expected.isLibrary && !findChild(directory, expected.canonicalName).empty())
        {
            ++libs;
        }
    }
    return libs >= 2;
}

std::filesystem::path resolveDirectory(const std::filesystem::path& requested)
{
    if (requested.empty() || !std::filesystem::is_directory(requested))
    {
        return requested;
    }
    if (directoryHasPayload(requested))
    {
        return requested;
    }
    std::error_code error;
    int looked = 0;
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(
             requested,
             std::filesystem::directory_options::skip_permission_denied,
             error))
    {
        if (error || looked > 40)
        {
            break;
        }
        ++looked;
        if (!entry.is_directory())
        {
            continue;
        }
        const std::string name = lowerCopy(entry.path().filename().string());
        if (name == ".git" || name == "build" || name == "src" || name == "data")
        {
            continue;
        }
        if (directoryHasPayload(entry.path()))
        {
            return entry.path();
        }
    }
    return requested;
}

} // namespace

const std::array<ExpectedFile, 7>& expectedDosV10Files()
{
    static const std::array<ExpectedFile, 7> kFiles = {{
        {"YEAGER.EXE", 184310, "a97e65866f30abfc90513e1724fd8185341dd1a9430f6a62862fa9e9f294f83a", false},
        {"1A.LIB", 34426, "a64da3a42616be15937f25f145735e43afd79a32a75f950ea4f067abd5068853", true},
        {"1B.LIB", 101681, "dff404f043357d3a663a896e70a0a8b4089387b2e5aad61b7ec3211f67d2fb03", true},
        {"2A.LIB", 276276, "c4cbe41a63319c9c5d8f8e8ce1aa5ea90aa0e31b6a0343641406a7bd84c20461", true},
        {"2B.LIB", 85683, "48ad7846deaa8e25da55838511f3b8df8c427cd0431c8f19836a8f9d15ec49b9", true},
        {"3A.LIB", 339508, "189f8953173b31f5294f6c1daf05bb0094659af4c3a73217f6a433b43d287a0a", true},
        {"4A.LIB", 292628, "bcf23ec6babfdc922be196156032da6f48f88b390ebda70ea1e65cf3a1e068f9", true},
    }};
    return kFiles;
}

InstallReport scanInstall(const std::filesystem::path& directory)
{
    InstallReport report;
    report.directoryExists = !directory.empty() && std::filesystem::is_directory(directory);
    report.exePresent = false;
    report.exeBytes = 0;
    report.exeSizeMatches = false;
    report.exeHashMatches = false;
    report.parsedArchives = 0;
    report.totalEntries = 0;

    if (!report.directoryExists)
    {
        report.directory = directory.empty() ? std::string() : pathToUtf8(directory);
        report.notes.push_back("No original install selected. Flying the built-in Arrow testbed.");
        report.notes.push_back(
            "Pass --data <folder> containing your DOS v1.0 files: YEAGER.EXE, 1A.LIB, 1B.LIB, 2A.LIB, 2B.LIB, 3A.LIB, 4A.LIB.");
        for (const ExpectedFile& expected : expectedDosV10Files())
        {
            report.missing.push_back(expected.canonicalName);
        }
        return report;
    }

    const std::filesystem::path resolved = resolveDirectory(directory);
    report.directory = pathToUtf8(resolved);

    for (const ExpectedFile& expected : expectedDosV10Files())
    {
        std::filesystem::path found = findChild(resolved, expected.canonicalName);
        if (found.empty())
        {
            report.missing.push_back(expected.canonicalName);
            continue;
        }
        std::string hex;
        std::uint64_t size = 0;
        std::string error;
        if (!hashFile(found, hex, size, error))
        {
            report.notes.push_back(error);
            report.missing.push_back(expected.canonicalName);
            continue;
        }
        if (!expected.isLibrary)
        {
            report.exePresent = true;
            report.exeBytes = size;
            report.exeHash = hex;
            report.exeSizeMatches = size == expected.sizeBytes;
            report.exeHashMatches = hex == expected.sha256;
            continue;
        }

        ArchiveSummary summary;
        summary.fileName = pathToUtf8(found.filename());
        summary.path = pathToUtf8(found);
        summary.sizeBytes = size;
        summary.sizeMatches = size == expected.sizeBytes;
        summary.hashMatches = hex == expected.sha256;
        Result<LibArchive> archive = LibArchive::open(found);
        if (!archive.ok())
        {
            summary.parsed = false;
            summary.error = archive.error;
        }
        else
        {
            summary.parsed = true;
            for (const LibEntry& entry : archive.value.entries())
            {
                summary.entryNames.push_back(entry.name);
            }
            report.parsedArchives += 1;
            report.totalEntries += static_cast<int>(summary.entryNames.size());
        }
        report.archives.push_back(std::move(summary));
    }

    if (report.exeHashMatches && report.parsedArchives == 6 && report.missing.empty())
    {
        bool allHashed = true;
        for (const ArchiveSummary& archive : report.archives)
        {
            if (!archive.hashMatches || !archive.parsed)
            {
                allHashed = false;
            }
        }
        if (allHashed)
        {
            report.notes.push_back("Folder matches the published DOS v1.0 identification hashes.");
        }
    }
    if (!report.exePresent)
    {
        report.notes.push_back("YEAGER.EXE was not found. It is checked, never executed.");
    }
    else if (!report.exeHashMatches)
    {
        report.notes.push_back("YEAGER.EXE is present but is not the published DOS v1.0 hash. Libraries are still read if they are EALIB.");
    }
    if (report.parsedArchives == 0)
    {
        report.notes.push_back("No library was parsed. Flying the built-in Arrow testbed.");
    }
    else
    {
        report.notes.push_back("Libraries were opened and listed. Their inner formats are not interpreted yet.");
    }
    return report;
}

std::string formatInstallReport(const InstallReport& report)
{
    std::ostringstream out;
    out << "Data folder: " << (report.directory.empty() ? "(none)" : report.directory) << "\n";
    if (report.exePresent)
    {
        out << "YEAGER.EXE: " << report.exeBytes << " bytes";
        if (report.exeHashMatches)
        {
            out << ", SHA-256 matches published DOS v1.0";
        }
        else
        {
            out << ", SHA-256 does not match published DOS v1.0 (" << report.exeHash << ")";
        }
        out << "\n";
    }
    for (const ArchiveSummary& archive : report.archives)
    {
        out << archive.fileName << ": " << archive.sizeBytes << " bytes";
        if (archive.hashMatches)
        {
            out << ", SHA-256 matches";
        }
        else
        {
            out << ", SHA-256 differs from published DOS v1.0";
        }
        if (archive.parsed)
        {
            out << ", " << archive.entryNames.size() << " files\n";
            for (const std::string& name : archive.entryNames)
            {
                out << "    " << name << "\n";
            }
        }
        else
        {
            out << ", not parsed: " << archive.error << "\n";
        }
    }
    if (!report.missing.empty())
    {
        out << "Missing:";
        for (const std::string& name : report.missing)
        {
            out << " " << name;
        }
        out << "\n";
    }
    for (const std::string& note : report.notes)
    {
        out << note << "\n";
    }
    return out.str();
}

} // namespace yeager
