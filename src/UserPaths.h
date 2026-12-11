// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>

namespace yeager
{

inline constexpr const char* kAppVersion = "0.5.13";

// Writable per-user files. On Windows this is %LOCALAPPDATA%\OpenYeager,
// because an install under Program Files cannot be written by the player.
struct UserPaths
{
    std::filesystem::path directory;
    std::filesystem::path configFile;
    std::filesystem::path logFile;
    std::filesystem::path stickFile;
    std::filesystem::path campaignFile;
};

struct AppConfig
{
    std::string dataDir;
    bool sawDataKey;
    bool invertPitchKeyboard;
    bool invertPitchGamepad;
    bool invertPitchStick;

    AppConfig()
        : sawDataKey(false)
        , invertPitchKeyboard(false)
        , invertPitchGamepad(false)
        , invertPitchStick(false)
    {
    }
};

UserPaths userPaths();

bool ensureDirectory(const std::filesystem::path& directory, std::string& error);

// False when the file cannot be read. A missing data= line leaves dataDir empty
// and sawDataKey false. An empty data= value is a deliberate "no DOS folder".
bool loadAppConfig(const std::filesystem::path& path, AppConfig& config, std::string& error);
bool saveAppConfig(const std::filesystem::path& path, const AppConfig& config, std::string& error);

} // namespace yeager
