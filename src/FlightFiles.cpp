// SPDX-License-Identifier: GPL-3.0-or-later
#include "FlightFiles.h"

namespace yeager
{
namespace
{

constexpr int kFmdBytes = 298;
constexpr int kFmeBytes = 504;
constexpr int kFmeStride = 0x24;

int readU16(const std::vector<std::uint8_t>& bytes, int at)
{
    return int(bytes[static_cast<std::size_t>(at)]) | (int(bytes[static_cast<std::size_t>(at + 1)]) << 8);
}

int readI16(const std::vector<std::uint8_t>& bytes, int at)
{
    int value = readU16(bytes, at);
    if (value >= 32768)
    {
        value -= 65536;
    }
    return value;
}

int readI32(const std::vector<std::uint8_t>& bytes, int at)
{
    std::uint32_t value = std::uint32_t(bytes[static_cast<std::size_t>(at)]) |
                          (std::uint32_t(bytes[static_cast<std::size_t>(at + 1)]) << 8) |
                          (std::uint32_t(bytes[static_cast<std::size_t>(at + 2)]) << 16) |
                          (std::uint32_t(bytes[static_cast<std::size_t>(at + 3)]) << 24);
    return static_cast<int>(value);
}

AircraftDef sizeSandbox(const FlightCard& card)
{
    AircraftDef def = builtinArrow();
    def.name = card.displayName.empty() ? card.basename : card.displayName;
    def.tag = card.basename;
    def.description = "Sandbox model sized from the install's flight files. It is not the 1991 integrator.";

    float mass = static_cast<float>(card.grossWeightLb) * 0.45359237f;
    if (mass < 800.f)
    {
        mass = 800.f;
    }
    if (mass > 40000.f)
    {
        mass = 40000.f;
    }
    def.massKg = mass;

    float stall = static_cast<float>(card.stallSpeedFps) * 0.3048f;
    float top = static_cast<float>(card.maxSpeedFps) * 0.3048f;
    if (stall < 40.f)
    {
        stall = 55.f;
    }
    if (stall > 160.f)
    {
        stall = 160.f;
    }
    if (top < stall + 25.f)
    {
        top = stall + 80.f;
    }
    if (top > 420.f)
    {
        top = 420.f;
    }

    const float stallAlpha = def.stallAlphaRad;
    const float clMax = def.clPerRad * stallAlpha;
    const float qStall = 0.5f * 1.225f * stall * stall;
    def.wingAreaM2 = (def.massKg * kGravity) / (qStall * clMax);
    if (def.wingAreaM2 < 8.f)
    {
        def.wingAreaM2 = 8.f;
    }
    if (def.wingAreaM2 > 120.f)
    {
        def.wingAreaM2 = 120.f;
    }

    const float cruise = top * (card.jet ? 0.62f : 0.55f);
    const float qCruise = 0.5f * 1.225f * cruise * cruise;
    const float cl = (def.massKg * kGravity) / (qCruise * def.wingAreaM2);
    const float cd = def.cd0 + def.inducedDragK * cl * cl;
    def.maxThrustN = qCruise * def.wingAreaM2 * cd / (card.jet ? 0.72f : 0.8f);
    if (def.maxThrustN < 4000.f)
    {
        def.maxThrustN = 4000.f;
    }

    float rate = static_cast<float>(card.controlRate) / 18.f;
    rate = clampf(rate, 0.45f, 2.4f);
    def.pitchAuthority = 4.5f * rate;
    def.yawAuthority = 2.0f * rate;
    // A control rate of 18 is about 90 deg/s at rollQ = 1. Jets are quicker.
    // The six sandbox types replace this with published roll rates.
    def.rollDamp = 5.5f;
    float degPerSec = 90.f * rate * (card.jet ? 1.6f : 1.f);
    def.rollAuthority = (degPerSec * kPi / 180.f) * def.rollDamp;
    def.gLimit = static_cast<float>(card.gMax > 0 ? card.gMax : 7);
    def.stallSpeedMps = stall;
    def.fuelBurn = card.jet ? 2.4f : 1.f;
    def.spool = card.jet ? 0.35f : 1.f;
    def.altitudeLapse = card.jet ? 14000.f : 4500.f;
    return def;
}

} // namespace

const char* flyableBasename(int index)
{
    static const char* kNames[] = {"p51", "fw190", "f86", "mig15", "f4", "mig21"};
    if (index < 0 || index > 5)
    {
        return "";
    }
    return kNames[index];
}

const char* flyableDisplayName(int index)
{
    static const char* kNames[] = {
        "P-51D Mustang",
        "Fw 190A-8",
        "F-86E Sabre",
        "MiG-15",
        "F-4E Phantom II",
        "MiG-21MF"};
    if (index < 0 || index > 5)
    {
        return "";
    }
    return kNames[index];
}

AircraftDef sandboxFlyable(int index)
{
    if (index < 0 || index > 5)
    {
        index = 0;
    }
    // Mass, stall, and top speed are rounded public figures for the type.
    // Control rate is this program's choice so a lighter fighter rolls quicker.
    struct Row
    {
        float massKg;
        float stallMps;
        float topMps;
        int gMax;
        int controlRate;
        bool jet;
    };
    static const Row kRows[6] = {
        {4200.f, 48.f, 185.f, 8, 20, false},
        {4400.f, 50.f, 180.f, 8, 26, false},
        {6800.f, 58.f, 265.f, 7, 18, true},
        {5000.f, 55.f, 260.f, 8, 22, true},
        {18000.f, 72.f, 300.f, 7, 14, true},
        {8500.f, 78.f, 330.f, 8, 16, true},
    };
    const Row& row = kRows[index];
    FlightCard card;
    card.index = index;
    card.basename = flyableBasename(index);
    card.displayName = flyableDisplayName(index);
    card.grossWeightLb = static_cast<int>(row.massKg / 0.45359237f);
    card.stallSpeedFps = static_cast<int>(row.stallMps / 0.3048f);
    card.maxSpeedFps = static_cast<int>(row.topMps / 0.3048f);
    card.gMax = row.gMax;
    card.gMin = -3;
    card.controlRate = row.controlRate;
    card.armamentCount = row.jet ? 12 : 8;
    card.initialFuel = 100;
    card.jet = row.jet;
    card.note = "Published public figures, not the install and not the 1991 tables.";
    AircraftDef def = sizeSandbox(card);
    def.description = card.note;
    // Combat roll rates in the range published for these types, degrees per second.
    // P-51D about 90-100, Fw 190A about 140-160, early jets higher, the F-4 and
    // MiG-21 quicker still. Steady rate is authority / rollDamp at rollQ = 1.
    static const float kRollDeg[6] = {95.f, 150.f, 170.f, 160.f, 210.f, 230.f};
    def.rollDamp = 5.5f;
    def.rollAuthority = (kRollDeg[index] * kPi / 180.f) * def.rollDamp;
    return def;
}

Result<FlightCard> readFlightCard(
    const std::vector<std::uint8_t>& fmd,
    const std::vector<std::uint8_t>& fme,
    int index)
{
    if (fmd.size() != static_cast<std::size_t>(kFmdBytes))
    {
        return Result<FlightCard>::failure(
            std::string(flyableBasename(index)) + ".fmd is " + std::to_string(fmd.size()) + " bytes, expected 298");
    }
    if (!fme.empty() && fme.size() != static_cast<std::size_t>(kFmeBytes))
    {
        return Result<FlightCard>::failure(
            std::string(flyableBasename(index)) + ".fme is " + std::to_string(fme.size()) + " bytes, expected 504");
    }

    FlightCard card;
    card.index = index;
    card.basename = flyableBasename(index);
    card.displayName = flyableDisplayName(index);
    card.grossWeightLb = readU16(fmd, 0xBC);
    card.ceilingFt = readI32(fmd, 0x112) >> 8;
    card.maxSpeedFps = readI16(fmd, 0x08);
    card.stallSpeedFps = 0;
    card.gMax = readI16(fmd, 0xDE);
    card.gMin = readI16(fmd, 0xE0);
    card.controlRate = readU16(fmd, 0xEC);
    card.armamentCount = readU16(fmd, 0xCC);
    card.initialFuel = readU16(fmd, 0xC8);
    card.jet = readU16(fmd, 0xFA) != 0;

    if (fme.size() == static_cast<std::size_t>(kFmeBytes))
    {
        for (int record = 0; record < 14; ++record)
        {
            const int at = record * kFmeStride;
            const int load = static_cast<signed char>(fme[static_cast<std::size_t>(at)]);
            const int count = fme[static_cast<std::size_t>(at + 1)];
            if (load != 1 || count <= 0)
            {
                continue;
            }
            int stall = readI16(fme, at + 4);
            int fastest = stall;
            const int used = count > 8 ? 8 : count;
            for (int point = 0; point < used; ++point)
            {
                const int speed = readI16(fme, at + 4 + point * 4);
                if (speed > fastest)
                {
                    fastest = speed;
                }
            }
            card.stallSpeedFps = stall;
            if (fastest > card.maxSpeedFps)
            {
                card.maxSpeedFps = fastest;
            }
        }
    }
    if (card.stallSpeedFps <= 0)
    {
        card.stallSpeedFps = card.maxSpeedFps / 3;
        card.note = "1G envelope had no stall point; stall speed is a third of the recorded top speed.";
    }
    card.sandbox = sizeSandbox(card);
    return Result<FlightCard>::success(card);
}

} // namespace yeager
