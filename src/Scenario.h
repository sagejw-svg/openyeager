// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <string>
#include <vector>

namespace yeager
{

struct ScenarioRecord
{
    int index;
    int era;
    int insignia;
    int aircraft;
    int opponentClass;
    int difficulty;
    std::string date;
    std::string title;
    std::string moduleName;
    std::string description;
};

Result<std::vector<ScenarioRecord>> readScenarioCatalog(const std::vector<std::uint8_t>& body);

const char* eraName(int era);

struct MissionListing
{
    int catalogIndex;
    int era;
    int aircraft;
    int difficulty;
    int opponentClass;
    std::string title;
    std::string plane;
    std::string eraLabel;
    bool playable;
};

// One row per catalog record. playable means a flyable player and a non-zero
// opponent class. The class name itself is not in this file.
std::vector<MissionListing> listMissionChoices(const std::vector<ScenarioRecord>& records);

} // namespace yeager
