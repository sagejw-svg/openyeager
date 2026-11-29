// SPDX-License-Identifier: GPL-3.0-or-later
#include "Scenario.h"

#include "FlightFiles.h"

namespace yeager
{
namespace
{

std::string fieldText(const std::vector<std::uint8_t>& body, int at, int length)
{
    std::string text;
    for (int i = 0; i < length; ++i)
    {
        unsigned char ch = body[static_cast<std::size_t>(at + i)];
        if (ch == 0)
        {
            break;
        }
        if (ch >= 32 && ch < 127)
        {
            text.push_back(static_cast<char>(ch));
        }
    }
    return text;
}

} // namespace

const char* eraName(int era)
{
    if (era == 0)
    {
        return "World War II";
    }
    if (era == 1)
    {
        return "Korea";
    }
    if (era == 2)
    {
        return "Vietnam";
    }
    return "Unknown era";
}

Result<std::vector<ScenarioRecord>> readScenarioCatalog(const std::vector<std::uint8_t>& body)
{
    if (body.size() < 164 || (body.size() % 164) != 0)
    {
        return Result<std::vector<ScenarioRecord>>::failure(
            "scenario.bin is " + std::to_string(body.size()) + " bytes; records are 164 bytes with no header");
    }
    std::vector<ScenarioRecord> records;
    const int count = static_cast<int>(body.size() / 164);
    records.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
    {
        const int at = i * 164;
        ScenarioRecord record;
        record.index = body[static_cast<std::size_t>(at)];
        record.era = body[static_cast<std::size_t>(at + 1)];
        record.insignia = body[static_cast<std::size_t>(at + 2)];
        record.aircraft = body[static_cast<std::size_t>(at + 3)];
        record.opponentClass = body[static_cast<std::size_t>(at + 4)];
        record.difficulty = body[static_cast<std::size_t>(at + 5)];
        record.date = fieldText(body, at + 0x06, 9);
        record.title = fieldText(body, at + 0x0F, 30);
        record.moduleName = fieldText(body, at + 0x2D, 14);
        record.description = fieldText(body, at + 0x3B, 105);
        records.push_back(record);
    }
    return Result<std::vector<ScenarioRecord>>::success(std::move(records));
}

std::vector<MissionListing> listMissionChoices(const std::vector<ScenarioRecord>& records)
{
    std::vector<MissionListing> rows;
    rows.reserve(records.size());
    for (int i = 0; i < static_cast<int>(records.size()); ++i)
    {
        const ScenarioRecord& record = records[static_cast<std::size_t>(i)];
        MissionListing row;
        row.catalogIndex = i;
        row.era = record.era;
        row.aircraft = record.aircraft;
        row.difficulty = record.difficulty;
        row.opponentClass = record.opponentClass;
        row.title = record.title.empty() ? record.moduleName : record.title;
        row.plane = (record.aircraft >= 0 && record.aircraft <= 5) ? flyableDisplayName(record.aircraft) : "Unknown";
        row.eraLabel = eraName(record.era);
        row.playable = record.opponentClass != 0 && record.aircraft >= 0 && record.aircraft <= 5;
        rows.push_back(row);
    }
    return rows;
}

} // namespace yeager
