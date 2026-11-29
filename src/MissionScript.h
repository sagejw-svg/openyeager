// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <string>
#include <vector>

namespace yeager
{

struct MissionObject
{
    int opener;
    std::string label;
    std::string name;
    int posKind;
    float xMeters;
    float yMeters;
    float zMeters;
    bool hasPosition;
    int hitPoints;
};

struct MissionModule
{
    std::string name;
    int playerAircraft;
    bool playerAircraftSet;
    std::string briefing;
    std::vector<MissionObject> objects;
    std::string note;
};

Result<MissionModule> readMissionModule(const std::vector<std::uint8_t>& body, const std::string& name);

} // namespace yeager
