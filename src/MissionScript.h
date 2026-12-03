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
    // Class-id openers 6–24 are aircraft prototypes in the public notes.
    // -1 means this opener is not one of those ids. The name is still unread.
    int classId;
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
