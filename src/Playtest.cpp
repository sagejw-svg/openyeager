// SPDX-License-Identifier: GPL-3.0-or-later
#include "Playtest.h"

#include "Aircraft.h"
#include "FlightModel.h"
#include "Skirmish.h"

#include <cmath>
#include <sstream>

namespace yeager
{
namespace
{

void row(std::ostringstream& out, const char* name, const FlightState& state)
{
    out << name << " ias=" << state.indicatedMps << " alt=" << state.position.y << " hdg=" << headingDegrees(state)
        << " thr=" << state.throttle << " g=" << state.gLoad << " stall=" << (state.stalled ? 1 : 0)
        << " fuel=" << state.fuel << "\n";
}

} // namespace

PlaytestReport runPlaytest()
{
    PlaytestReport report;
    report.ok = true;
    std::ostringstream out;
    AircraftDef arrow = builtinArrow();
    const float dt = 1.f / 60.f;

    FlightState level = makeStartState(arrow);
    PilotInput hold;
    hold.throttleAbsolute = true;
    hold.throttle = 0.42f;
    for (int i = 0; i < 180; ++i)
    {
        stepFlight(level, arrow, hold, dt, 0.f);
    }
    row(out, "level", level);
    if (level.position.y < 80.f || level.indicatedMps < 50.f)
    {
        out << "FAIL level flight left the cruise band\n";
        report.ok = false;
    }

    FlightState climb = level;
    float climbStart = climb.position.y;
    PilotInput up;
    up.pitch = 0.45f;
    up.throttleAbsolute = true;
    up.throttle = 0.9f;
    for (int i = 0; i < 180; ++i)
    {
        stepFlight(climb, arrow, up, dt, 0.f);
    }
    row(out, "climb", climb);
    if (climb.position.y <= climbStart + 15.f)
    {
        out << "FAIL climb did not gain altitude\n";
        report.ok = false;
    }

    FlightState turn = level;
    float h0 = headingDegrees(turn);
    PilotInput bank;
    bank.yaw = 1.f;
    bank.roll = 0.35f;
    bank.pitch = 0.1f;
    bank.throttleAbsolute = true;
    bank.throttle = 0.55f;
    for (int i = 0; i < 360; ++i)
    {
        stepFlight(turn, arrow, bank, dt, 0.f);
    }
    row(out, "turn", turn);
    float h1 = headingDegrees(turn);
    float delta = std::fabs(h1 - h0);
    if (delta > 180.f)
    {
        delta = 360.f - delta;
    }
    if (delta < 6.f)
    {
        out << "FAIL turn did not change heading\n";
        report.ok = false;
    }

    FlightState banked = level;
    float bankStart = headingDegrees(banked);
    PilotInput rollOnly;
    rollOnly.roll = 1.f;
    rollOnly.pitch = 0.25f;
    rollOnly.throttleAbsolute = true;
    rollOnly.throttle = 0.55f;
    for (int i = 0; i < 480; ++i)
    {
        stepFlight(banked, arrow, rollOnly, dt, 0.f);
    }
    row(out, "bank", banked);
    float bankEnd = headingDegrees(banked);
    float bankDelta = std::fabs(bankEnd - bankStart);
    if (bankDelta > 180.f)
    {
        bankDelta = 360.f - bankDelta;
    }
    if (bankDelta < 20.f)
    {
        out << "FAIL banked turn did not change heading\n";
        report.ok = false;
    }

    FlightState stall = level;
    stall.velocity = Vec3(55.f, 8.f, 0.f);
    stall.throttle = 0.05f;
    PilotInput yank;
    yank.pitch = 1.f;
    yank.throttleAbsolute = true;
    yank.throttle = 0.f;
    bool sawStall = false;
    for (int i = 0; i < 240; ++i)
    {
        stepFlight(stall, arrow, yank, dt, 0.f);
        if (stall.stalled || stall.indicatedMps < 70.f)
        {
            sawStall = true;
        }
    }
    row(out, "stall", stall);
    if (!sawStall)
    {
        out << "FAIL stall pull did not stall or bleed speed\n";
        report.ok = false;
    }

    Skirmish fight = makeRangeDrill(arrow);
    fight.era = 2;
    fight.missilesLeft = 2;
    PilotInput guns;
    guns.fire = true;
    guns.missile = true;
    guns.throttleAbsolute = true;
    guns.throttle = 0.7f;
    float hp0 = fight.banditHp;
    for (int i = 0; i < 360; ++i)
    {
        stepSkirmish(fight, guns, dt, nullptr);
    }
    out << "guns banditHp=" << fight.banditHp << " ammo=" << fight.playerAmmo << " missiles=" << fight.missilesLeft
        << " won=" << (fight.won ? 1 : 0) << "\n";
    if (fight.playerAmmo >= fight.ammoMax)
    {
        out << "FAIL guns did not spend ammo\n";
        report.ok = false;
    }
    if (fight.banditHp >= hp0 && !fight.won)
    {
        out << "FAIL gun pass did not damage the bandit\n";
        report.ok = false;
    }
    if (fight.missilesLeft >= 2)
    {
        out << "FAIL jet missile was not launched\n";
        report.ok = false;
    }

    Skirmish built = makeCustomFight(arrow, 0, 3);
    int friends = 0;
    int foes = 0;
    for (const FormationSlot& slot : built.formation)
    {
        if (slot.friendly)
        {
            ++friends;
        }
        else
        {
            ++foes;
        }
    }
    out << "builder era=" << built.era << " wingmen=" << friends << " extraFoes=" << foes
        << " missiles=" << built.missilesLeft << " player=" << built.playerName << " bandit=" << built.banditName
        << "\n";
    if (built.era != 0 || friends < 1 || foes < 1 || built.missilesLeft != 0)
    {
        out << "FAIL custom fight shape\n";
        report.ok = false;
    }
    if (built.playerName != "P-51D Mustang" || built.banditName != "Fw 190A-8" || built.playerCraft.stallSpeedMps < 40.f)
    {
        out << "FAIL custom fight did not use the World War II pair\n";
        report.ok = false;
    }
    Skirmish jetPair = makeCustomFight(arrow, 2, 1);
    if (jetPair.playerName != "F-4E Phantom II" || jetPair.banditName != "MiG-21MF" ||
        jetPair.playerCraft.massKg < built.playerCraft.massKg * 2.f)
    {
        out << "FAIL Vietnam pair is not heavier than the Mustang\n";
        report.ok = false;
    }
    Skirmish swapped = makeCustomFight(arrow, 0, 1, 1);
    if (swapped.playerName != "Fw 190A-8" || swapped.banditName != "P-51D Mustang")
    {
        out << "FAIL plane swap did not put you in the Fw 190\n";
        report.ok = false;
    }

    out << (report.ok ? "PLAYTEST OK\n" : "PLAYTEST FAILED\n");
    report.text = out.str();
    return report;
}

} // namespace yeager
