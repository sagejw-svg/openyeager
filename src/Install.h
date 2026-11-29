// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "LibArchive.h"

#include <array>
#include <string>
#include <vector>

namespace yeager
{

struct ExpectedFile
{
    const char* canonicalName;
    std::uint64_t sizeBytes;
    const char* sha256;
    bool isLibrary;
};

// Published sizes and SHA-256 values for the DOS v1.0 files. They identify a
// folder. They are not the files.
const std::array<ExpectedFile, 7>& expectedDosV10Files();

struct ArchiveSummary
{
    std::string fileName;
    std::string path;
    std::uint64_t sizeBytes;
    bool sizeMatches;
    bool hashMatches;
    bool parsed;
    std::string error;
    std::vector<std::string> entryNames;
};

struct InstallReport
{
    std::string directory;
    bool directoryExists;
    bool exePresent;
    std::uint64_t exeBytes;
    bool exeSizeMatches;
    bool exeHashMatches;
    std::string exeHash;
    std::vector<ArchiveSummary> archives;
    std::vector<std::string> missing;
    std::vector<std::string> notes;
    int parsedArchives;
    int totalEntries;
};

InstallReport scanInstall(const std::filesystem::path& directory);

std::string formatInstallReport(const InstallReport& report);

} // namespace yeager
