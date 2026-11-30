// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Aircraft.h"

#include <cstdint>
#include <string>
#include <vector>

namespace yeager
{

struct EnvelopeCurve
{
    int loadFactorG;
    int pointCount;
    int stallSpeedFps;
    int maxSpeedFps;
    int peakAltitudeFt;
};

struct FlightCard
{
    std::string basename;
    std::string displayName;
    int index;
    int grossWeightLb;
    int ceilingFt;
    int maxSpeedFps;
    int stallSpeedFps;
    int gMax;
    int gMin;
    int controlRate;
    int armamentCount;
    int initialFuel;
    bool jet;
    std::string note;
    AircraftDef sandbox;
};

Result<FlightCard> readFlightCard(const std::vector<std::uint8_t>& fmd, const std::vector<std::uint8_t>& fme, int index);

const char* flyableBasename(int index);
const char* flyableDisplayName(int index);

// Six flyables with no install. Numbers are rounded published public figures
// for those types, sized by the same sandbox derivation as a flight card.
// They are not the 1991 integrator and not a reading of YEAGER.EXE.
AircraftDef sandboxFlyable(int index);

} // namespace yeager
