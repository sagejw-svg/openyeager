// SPDX-License-Identifier: GPL-3.0-or-later
#include "StickConfig.h"

#include <cmath>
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

std::string trim(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r'))
    {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r'))
    {
        --end;
    }
    return text.substr(start, end - start);
}

AxisTune centered(int index, float deadzone, float curve)
{
    AxisTune tune;
    tune.index = index;
    tune.invert = false;
    tune.deadzone = deadzone;
    tune.curve = curve;
    return tune;
}

AxisTune lever(int index, bool invert)
{
    AxisTune tune;
    tune.index = index;
    tune.invert = invert;
    tune.deadzone = 0.02f;
    tune.curve = 1.f;
    return tune;
}

bool readAxis(std::istream& in, AxisTune& tune)
{
    int invert = 0;
    if (!(in >> tune.index >> invert >> tune.deadzone >> tune.curve))
    {
        return false;
    }
    tune.invert = invert != 0;
    tune.deadzone = clampf(tune.deadzone, 0.f, 0.45f);
    tune.curve = clampf(tune.curve, 0.4f, 3.f);
    return true;
}

void writeAxis(std::ostream& out, const char* key, const AxisTune& tune)
{
    out << key << " " << tune.index << " " << (tune.invert ? 1 : 0) << " " << tune.deadzone << " " << tune.curve << "\n";
}

} // namespace

StickFile builtinStickFile()
{
    StickProfile generic;
    generic.name = "Default";
    generic.matches.push_back("*");
    generic.roll = centered(0, 0.06f, 1.5f);
    generic.pitch = centered(1, 0.06f, 1.5f);
    generic.yaw = centered(2, 0.10f, 1.3f);
    generic.throttle = lever(3, true);

    StickProfile logitech = generic;
    logitech.name = "Logitech Extreme 3D Pro";
    logitech.matches.clear();
    logitech.matches.push_back("extreme 3d");

    StickProfile thrustmaster = generic;
    thrustmaster.name = "Thrustmaster T.16000M";
    thrustmaster.matches.clear();
    thrustmaster.matches.push_back("t.16000");
    thrustmaster.matches.push_back("t16000");

    StickFile file;
    file.profiles.push_back(generic);
    file.profiles.push_back(logitech);
    file.profiles.push_back(thrustmaster);
    return file;
}

Result<StickFile> loadStickFile(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in)
    {
        return Result<StickFile>::failure("could not open " + pathToUtf8(path));
    }
    StickFile file;
    StickProfile current;
    bool have = false;
    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line))
    {
        ++lineNumber;
        std::string text = trim(line);
        if (text.empty() || text[0] == '#')
        {
            continue;
        }
        std::istringstream row(text);
        std::string key;
        row >> key;
        if (key == "profile")
        {
            if (have)
            {
                file.profiles.push_back(current);
            }
            current = StickProfile();
            std::string name;
            std::getline(row, name);
            current.name = trim(name);
            have = true;
        }
        else if (!have)
        {
            return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " is outside a profile");
        }
        else if (key == "match")
        {
            std::string match;
            std::getline(row, match);
            current.matches.push_back(trim(match));
        }
        else if (key == "roll")
        {
            if (!readAxis(row, current.roll))
            {
                return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " bad roll");
            }
        }
        else if (key == "pitch")
        {
            if (!readAxis(row, current.pitch))
            {
                return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " bad pitch");
            }
        }
        else if (key == "yaw")
        {
            if (!readAxis(row, current.yaw))
            {
                return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " bad yaw");
            }
        }
        else if (key == "throttle")
        {
            if (!readAxis(row, current.throttle))
            {
                return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " bad throttle");
            }
        }
        else if (key == "fire")
        {
            row >> current.buttonFire;
        }
        else if (key == "view")
        {
            row >> current.buttonView;
        }
        else if (key == "pause")
        {
            row >> current.buttonPause;
        }
        else if (key == "reset")
        {
            row >> current.buttonReset;
        }
        else if (key == "mission")
        {
            row >> current.buttonMission;
        }
        else
        {
            return Result<StickFile>::failure(pathToUtf8(path) + ":" + std::to_string(lineNumber) + " unknown key " + key);
        }
    }
    if (have)
    {
        file.profiles.push_back(current);
    }
    if (file.profiles.empty())
    {
        return Result<StickFile>::failure(pathToUtf8(path) + " has no stick profile");
    }
    return Result<StickFile>::success(std::move(file));
}

bool repairStickFile(StickFile& file)
{
    const StickFile builtin = builtinStickFile();
    bool changed = false;
    for (StickProfile& profile : file.profiles)
    {
        const bool indexBroken = profile.roll.index < -1 || profile.pitch.index < -1 || profile.yaw.index < -1 ||
                                 profile.throttle.index < -1;
        const bool allUnbound = profile.roll.index < 0 && profile.pitch.index < 0 && profile.yaw.index < 0 &&
                                profile.throttle.index < 0;
        const bool defaultUnbound =
            profile.roll.index < 0 && (profile.name == "Default" || (profile.matches.size() == 1 && profile.matches[0] == "*"));
        if (!indexBroken && !allUnbound && !defaultUnbound)
        {
            continue;
        }
        StickProfile fresh = profileForDevice(builtin, profile.name.empty() ? "Default" : profile.name);
        if (fresh.roll.index < 0)
        {
            fresh = builtin.profiles.front();
        }
        profile.roll = fresh.roll;
        profile.pitch = fresh.pitch;
        profile.yaw = fresh.yaw;
        profile.throttle = fresh.throttle;
        changed = true;
    }
    return changed;
}

bool saveStickFile(const std::filesystem::path& path, const StickFile& file, std::string& error)
{
    std::ofstream out(path);
    if (!out)
    {
        error = "could not write " + pathToUtf8(path);
        return false;
    }
    out << "# Open Yeager flight stick. Axis lines are: index invert deadzone curve\n";
    out << "# Centered axes use a hole at rest, then a power curve. 1 is linear.\n";
    out << "# Throttle deadzone is an idle cutoff. invert 1 makes axis -1 full power.\n";
    out << "# Buttons are zero-based. -1 unbinds an axis or a button.\n";
    for (const StickProfile& profile : file.profiles)
    {
        out << "\nprofile " << profile.name << "\n";
        if (profile.matches.empty())
        {
            out << "match *\n";
        }
        for (const std::string& match : profile.matches)
        {
            out << "match " << match << "\n";
        }
        writeAxis(out, "roll", profile.roll);
        writeAxis(out, "pitch", profile.pitch);
        writeAxis(out, "yaw", profile.yaw);
        writeAxis(out, "throttle", profile.throttle);
        out << "fire " << profile.buttonFire << "\n";
        out << "view " << profile.buttonView << "\n";
        out << "pause " << profile.buttonPause << "\n";
        out << "reset " << profile.buttonReset << "\n";
        out << "mission " << profile.buttonMission << "\n";
    }
    return true;
}

StickProfile profileForDevice(const StickFile& file, const std::string& deviceName)
{
    const std::string name = lowerCopy(deviceName);
    const StickProfile* fallback = nullptr;
    const StickProfile* best = nullptr;
    std::size_t bestLength = 0;
    for (const StickProfile& profile : file.profiles)
    {
        for (const std::string& match : profile.matches)
        {
            if (match == "*")
            {
                fallback = &profile;
                continue;
            }
            const std::string needle = lowerCopy(match);
            if (!needle.empty() && name.find(needle) != std::string::npos && needle.size() >= bestLength)
            {
                best = &profile;
                bestLength = needle.size();
            }
        }
    }
    if (best != nullptr)
    {
        return *best;
    }
    if (fallback != nullptr)
    {
        return *fallback;
    }
    return file.profiles.empty() ? StickProfile() : file.profiles.front();
}

float shapeCenteredAxis(float raw, const AxisTune& tune)
{
    float value = tune.invert ? -raw : raw;
    float magnitude = std::fabs(value);
    if (magnitude <= tune.deadzone || tune.deadzone >= 0.99f)
    {
        return 0.f;
    }
    float shaped = (magnitude - tune.deadzone) / (1.f - tune.deadzone);
    shaped = std::pow(clampf(shaped, 0.f, 1.f), tune.curve);
    return value < 0.f ? -shaped : shaped;
}

float shapeThrottleAxis(float raw, const AxisTune& tune)
{
    float value = tune.invert ? -raw : raw;
    float power = clampf((value + 1.f) * 0.5f, 0.f, 1.f);
    if (power <= tune.deadzone || tune.deadzone >= 0.99f)
    {
        return 0.f;
    }
    float shaped = (power - tune.deadzone) / (1.f - tune.deadzone);
    return std::pow(clampf(shaped, 0.f, 1.f), tune.curve);
}

} // namespace yeager
