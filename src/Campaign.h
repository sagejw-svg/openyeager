// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>

namespace yeager
{

// A running total this program keeps. It is not the 1991 campaign point table.
struct CampaignTally
{
    int wins;
    int losses;
    int points;

    CampaignTally()
        : wins(0)
        , losses(0)
        , points(0)
    {
    }
};

// A win is 100 plus the hit points you have left, clamped to 0–100.
// A loss is zero points.
int fightScore(bool won, float playerHp);

// Adds one finished fight. Returns the points added for this fight.
int noteOutcome(CampaignTally& tally, bool won, float playerHp);

// A missing file is an empty tally and success. A file that cannot be read fails.
bool loadCampaign(const std::filesystem::path& path, CampaignTally& tally, std::string& error);
bool saveCampaign(const std::filesystem::path& path, const CampaignTally& tally, std::string& error);

} // namespace yeager
