// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <string>
#include <vector>

namespace yeager
{

struct AxisTune
{
    int index;
    bool invert;
    float deadzone;
    float curve;

    AxisTune()
        : index(-1)
        , invert(false)
        , deadzone(0.08f)
        , curve(1.f)
    {
    }
};

struct StickProfile
{
    std::string name;
    std::vector<std::string> matches;
    AxisTune roll;
    AxisTune pitch;
    AxisTune yaw;
    AxisTune throttle;
    int buttonFire;
    int buttonView;
    int buttonPause;
    int buttonReset;
    int buttonMission;

    StickProfile()
        : buttonFire(0)
        , buttonView(1)
        , buttonPause(2)
        , buttonReset(3)
        , buttonMission(4)
    {
    }
};

struct StickFile
{
    std::vector<StickProfile> profiles;
};

StickFile builtinStickFile();
Result<StickFile> loadStickFile(const std::filesystem::path& path);
// Restores axes when a profile was saved with every axis unbound. That is what
// the stick menu used to write when no device was connected. Returns true if
// it changed the file.
bool repairStickFile(StickFile& file);
bool saveStickFile(const std::filesystem::path& path, const StickFile& file, std::string& error);
StickProfile profileForDevice(const StickFile& file, const std::string& deviceName);

// raw is -1..1 from the device. Centered axes come back -1..1. Throttle comes back 0..1.
float shapeCenteredAxis(float raw, const AxisTune& tune);
float shapeThrottleAxis(float raw, const AxisTune& tune);

} // namespace yeager
