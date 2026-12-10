// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

namespace yeager
{

// Sandbox aircraft. Angles stored here are radians. The JSON file uses degrees
// for the two angle fields a person is likely to edit.
struct AircraftDef
{
    std::string name;
    std::string tag;
    std::string description;
    float massKg;
    float wingAreaM2;
    float maxThrustN;
    float cd0;
    float inducedDragK;
    float clPerRad;
    float stallAlphaRad;
    float alphaTrimRad;
    float cyPerRad;
    float pitchAuthority;
    float rollAuthority;
    float yawAuthority;
    float pitchDamp;
    float rollDamp;
    float yawDamp;
    float pitchStability;
    float yawStability;
    float dihedral;
    float wingsLevel;
    float gearHeightM;
    float gLimit;
    // Indicated airspeed, meters per second, below which an airborne aircraft
    // is stalled. Zero means the alpha stall is the only test.
    float stallSpeedMps;
    // Multiplier on the sandbox fuel flow. 1 is the Arrow. A jet is higher.
    // Zero is treated as 1.
    float fuelBurn;
    // How fast the throttle follows a key or trigger, and a throttle lever
    // when this is below 1. 1 is immediate for a lever and the normal key
    // rate. A jet is lower. Zero is treated as 1.
    float spool;
    // Altitude, meters, at which thrust has fallen to about 37 percent.
    // Zero means no extra lapse. A prop is a few thousand meters. A jet is
    // much higher. This is not a 1991 engine chart.
    float altitudeLapse;
};

AircraftDef builtinArrow();

Result<AircraftDef> loadAircraft(const std::filesystem::path& path);

// Searches the working directory and the executable directory.
// Returns an empty path when nothing is found. A path that exists but does
// not parse is returned anyway so the caller can report the failure.
std::filesystem::path findAircraftFile(const std::filesystem::path& exeDirectory, const std::string& overridePath);

} // namespace yeager
