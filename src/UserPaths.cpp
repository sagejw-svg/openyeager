// SPDX-License-Identifier: GPL-3.0-or-later
#include "UserPaths.h"

#include "Types.h"

#include <cstdlib>
#include <fstream>

namespace yeager
{
namespace
{

std::string trimCopy(std::string text)
{
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r'))
    {
        text.pop_back();
    }
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t'))
    {
        ++start;
    }
    return text.substr(start);
}

bool envPath(const char* name, std::filesystem::path& out)
{
    const char* value = std::getenv(name);
    if (!value || value[0] == '\0')
    {
        return false;
    }
    out = pathFromUtf8(value);
    return true;
}

std::filesystem::path userDataDirectory()
{
#if defined(_WIN32)
    std::filesystem::path local;
    if (envPath("LOCALAPPDATA", local))
    {
        return local / "OpenYeager";
    }
    std::filesystem::path profile;
    if (envPath("USERPROFILE", profile))
    {
        return profile / "AppData" / "Local" / "OpenYeager";
    }
    return std::filesystem::current_path() / "OpenYeager";
#else
    std::filesystem::path state;
    if (envPath("XDG_STATE_HOME", state))
    {
        return state / "openyeager";
    }
    std::filesystem::path home;
    if (envPath("HOME", home))
    {
        return home / ".local" / "state" / "openyeager";
    }
    return std::filesystem::current_path() / "openyeager";
#endif
}

} // namespace

UserPaths userPaths()
{
    UserPaths paths;
    paths.directory = userDataDirectory();
    paths.configFile = paths.directory / "open-yeager.cfg";
    paths.logFile = paths.directory / "open-yeager.log";
    paths.stickFile = paths.directory / "stick.cfg";
    paths.campaignFile = paths.directory / "campaign.txt";
    return paths;
}

bool ensureDirectory(const std::filesystem::path& directory, std::string& error)
{
    std::error_code failure;
    std::filesystem::create_directories(directory, failure);
    if (failure)
    {
        error = "Could not create " + pathToUtf8(directory) + ": " + failure.message();
        return false;
    }
    return true;
}

bool loadAppConfig(const std::filesystem::path& path, AppConfig& config, std::string& error)
{
    std::ifstream input(path);
    if (!input)
    {
        error = "Could not read " + pathToUtf8(path);
        return false;
    }
    config = AppConfig();
    bool sawKeyboard = false;
    bool sawGamepad = false;
    bool sawStick = false;
    bool global = false;
    bool sawGlobal = false;
    std::string line;
    bool first = true;
    while (std::getline(input, line))
    {
        if (first)
        {
            first = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
            {
                line.erase(0, 3);
            }
        }
        std::string trimmed = trimCopy(line);
        if (trimmed.empty() || trimmed[0] == '#')
        {
            continue;
        }
        const std::size_t split = trimmed.find('=');
        if (split == std::string::npos)
        {
            continue;
        }
        const std::string key = trimCopy(trimmed.substr(0, split));
        std::string value = trimCopy(trimmed.substr(split + 1));
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
        {
            value = value.substr(1, value.size() - 2);
        }
        const bool on = value == "1" || value == "true" || value == "yes";
        if (key == "data")
        {
            config.dataDir = value;
            config.sawDataKey = true;
        }
        else if (key == "invert_pitch_keyboard")
        {
            config.invertPitchKeyboard = on;
            sawKeyboard = true;
        }
        else if (key == "invert_pitch_gamepad")
        {
            config.invertPitchGamepad = on;
            sawGamepad = true;
        }
        else if (key == "invert_pitch_stick")
        {
            config.invertPitchStick = on;
            sawStick = true;
        }
        else if (key == "invert_pitch")
        {
            global = on;
            sawGlobal = true;
        }
    }
    if (sawGlobal)
    {
        if (!sawKeyboard)
        {
            config.invertPitchKeyboard = global;
        }
        if (!sawGamepad)
        {
            config.invertPitchGamepad = global;
        }
        if (!sawStick)
        {
            config.invertPitchStick = global;
        }
    }
    return true;
}

bool saveAppConfig(const std::filesystem::path& path, const AppConfig& config, std::string& error)
{
    if (!ensureDirectory(path.parent_path(), error))
    {
        return false;
    }
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
    {
        error = "Could not write " + pathToUtf8(path);
        return false;
    }
    output << "# Open Yeager settings. data is your DOS v1.0 folder. invert_pitch 1 flips stick-back.\n";
    if (config.sawDataKey)
    {
        output << "data=" << config.dataDir << "\n";
    }
    const bool all = config.invertPitchKeyboard && config.invertPitchGamepad && config.invertPitchStick;
    output << "invert_pitch=" << (all ? 1 : 0) << "\n";
    output << "invert_pitch_keyboard=" << (config.invertPitchKeyboard ? 1 : 0) << "\n";
    output << "invert_pitch_gamepad=" << (config.invertPitchGamepad ? 1 : 0) << "\n";
    output << "invert_pitch_stick=" << (config.invertPitchStick ? 1 : 0) << "\n";
    if (!output)
    {
        error = "Could not write " + pathToUtf8(path);
        return false;
    }
    return true;
}

} // namespace yeager
