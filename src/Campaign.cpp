// SPDX-License-Identifier: GPL-3.0-or-later
#include "Campaign.h"

#include <cmath>
#include <fstream>

namespace yeager
{
namespace
{

int clampedCount(int value)
{
    if (value < 0)
    {
        return 0;
    }
    if (value > 1000000)
    {
        return 1000000;
    }
    return value;
}

} // namespace

int fightScore(bool won, float playerHp)
{
    if (!won)
    {
        return 0;
    }
    int hp = static_cast<int>(std::lround(playerHp));
    if (hp < 0)
    {
        hp = 0;
    }
    if (hp > 100)
    {
        hp = 100;
    }
    return 100 + hp;
}

int noteOutcome(CampaignTally& tally, bool won, float playerHp)
{
    int added = fightScore(won, playerHp);
    if (won)
    {
        tally.wins = clampedCount(tally.wins + 1);
    }
    else
    {
        tally.losses = clampedCount(tally.losses + 1);
    }
    tally.points = clampedCount(tally.points + added);
    return added;
}

bool loadCampaign(const std::filesystem::path& path, CampaignTally& tally, std::string& error)
{
    tally = CampaignTally();
    std::ifstream in(path);
    if (!in)
    {
        if (!std::filesystem::exists(path))
        {
            return true;
        }
        error = "could not read campaign file";
        return false;
    }
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos)
        {
            continue;
        }
        const std::string key = line.substr(0, eq);
        int value = 0;
        try
        {
            value = std::stoi(line.substr(eq + 1));
        }
        catch (...)
        {
            continue;
        }
        value = clampedCount(value);
        if (key == "wins")
        {
            tally.wins = value;
        }
        else if (key == "losses")
        {
            tally.losses = value;
        }
        else if (key == "points")
        {
            tally.points = value;
        }
    }
    return true;
}

bool saveCampaign(const std::filesystem::path& path, const CampaignTally& tally, std::string& error)
{
    std::ofstream out(path, std::ios::trunc);
    if (!out)
    {
        error = "could not write campaign file";
        return false;
    }
    out << "wins=" << clampedCount(tally.wins) << "\n";
    out << "losses=" << clampedCount(tally.losses) << "\n";
    out << "points=" << clampedCount(tally.points) << "\n";
    if (!out)
    {
        error = "could not write campaign file";
        return false;
    }
    return true;
}

} // namespace yeager
