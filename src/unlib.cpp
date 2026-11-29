// SPDX-License-Identifier: GPL-3.0-or-later
#include "Install.h"
#include "LibArchive.h"

#include <fstream>
#include <iostream>

namespace
{

void printUsage()
{
    std::cout
        << "open-yeager-unlib list <archive.lib>\n"
        << "open-yeager-unlib extract <archive.lib> <out-dir>\n"
        << "open-yeager-unlib scan <game-dir>\n\n"
        << "Reads an Electronic Arts EALIB archive. Do not commit extracted game data.\n";
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printUsage();
        return 1;
    }
    std::string command = argv[1];
    if (command == "list" && argc == 3)
    {
        yeager::Result<yeager::LibArchive> archive = yeager::LibArchive::open(yeager::pathFromUtf8(argv[2]));
        if (!archive.ok())
        {
            std::cerr << archive.error << "\n";
            return 1;
        }
        for (const yeager::LibEntry& entry : archive.value.entries())
        {
            std::cout << entry.name << "\t" << entry.size << "\t" << entry.offset << "\n";
        }
        std::cout << archive.value.entries().size() << " file(s)\n";
        return 0;
    }
    if (command == "extract" && argc == 4)
    {
        yeager::Result<yeager::LibArchive> archive = yeager::LibArchive::open(yeager::pathFromUtf8(argv[2]));
        if (!archive.ok())
        {
            std::cerr << archive.error << "\n";
            return 1;
        }
        std::filesystem::path outDir = yeager::pathFromUtf8(argv[3]);
        std::error_code error;
        std::filesystem::create_directories(outDir, error);
        if (error)
        {
            std::cerr << "could not create " << yeager::pathToUtf8(outDir) << "\n";
            return 1;
        }
        for (const yeager::LibEntry& entry : archive.value.entries())
        {
            if (!yeager::isSafeLibName(entry.name))
            {
                std::cerr << "skipped unsafe name\n";
                return 1;
            }
            std::filesystem::path destination = outDir / yeager::pathFromUtf8(entry.name);
            std::ofstream out(destination, std::ios::binary);
            std::vector<std::uint8_t> bytes = archive.value.read(entry);
            out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            if (!out)
            {
                std::cerr << "could not write " << entry.name << "\n";
                return 1;
            }
            std::cout << entry.name << "\n";
        }
        std::cout << "Extracted " << archive.value.entries().size()
                  << " file(s). This is game data. Do not commit it.\n";
        return 0;
    }
    if (command == "scan" && argc == 3)
    {
        yeager::InstallReport report = yeager::scanInstall(yeager::pathFromUtf8(argv[2]));
        std::cout << yeager::formatInstallReport(report);
        return report.parsedArchives > 0 || report.exePresent ? 0 : 1;
    }
    printUsage();
    return 1;
}
