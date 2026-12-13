// SPDX-License-Identifier: GPL-3.0-or-later
#include "Playtest.h"

#include "Aircraft.h"
#include "FlightFiles.h"
#include "FlightModel.h"
#include "Skirmish.h"
#include "StickConfig.h"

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
    rollOnly.throttleAbsolute = true;
    rollOnly.throttle = 0.55f;
    for (int i = 0; i < 40 && std::fabs(bankDegrees(banked)) < 45.f; ++i)
    {
        stepFlight(banked, arrow, rollOnly, dt, 0.f);
    }
    rollOnly.roll = 0.f;
    rollOnly.pitch = 0.35f;
    for (int i = 0; i < 240; ++i)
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

    AxisTune fullStick;
    fullStick.index = 0;
    fullStick.deadzone = 0.06f;
    fullStick.curve = 1.5f;
    const float stickRoll = shapeCenteredAxis(1.f, fullStick);
    auto rollFor = [&](const char* name, const AircraftDef& craft)
    {
        PilotInput hold;
        hold.throttleAbsolute = true;
        hold.throttle = 0.6f;
        FlightState keyed = makeStartState(craft);
        for (int i = 0; i < 60; ++i)
        {
            stepFlight(keyed, craft, hold, dt, 0.f);
        }
        PilotInput keys = hold;
        keys.roll = 1.f;
        float keyedRoll = 0.f;
        for (int i = 0; i < 60; ++i)
        {
            stepFlight(keyed, craft, keys, dt, 0.f);
            keyedRoll += keyed.omega.x * dt;
        }
        FlightState stuck = makeStartState(craft);
        for (int i = 0; i < 60; ++i)
        {
            stepFlight(stuck, craft, hold, dt, 0.f);
        }
        PilotInput joy = hold;
        joy.roll = stickRoll;
        float stickSum = 0.f;
        for (int i = 0; i < 60; ++i)
        {
            stepFlight(stuck, craft, joy, dt, 0.f);
            stickSum += stuck.omega.x * dt;
        }
        out << name << " rollKey=" << keyedRoll << " rollStick=" << stickSum << "\n";
        if (keyedRoll < 0.9f || keyedRoll > 5.5f)
        {
            out << "FAIL " << name << " did not roll about a right angle in one second\n";
            report.ok = false;
        }
        if (std::fabs(stickSum - keyedRoll) > 0.45f)
        {
            out << "FAIL " << name << " stick roll did not match the keyboard\n";
            report.ok = false;
        }
    };
    rollFor("Arrow", arrow);
    for (int i = 0; i < 6; ++i)
    {
        rollFor(flyableDisplayName(i), sandboxFlyable(i));
    }

    Skirmish dive = makeRangeDrill(arrow);
    dive.player.position = Vec3(0.f, 4.f, 0.f);
    dive.player.velocity = Vec3(40.f, -196.f, 0.f);
    PilotInput falling;
    falling.throttleAbsolute = true;
    falling.throttle = 0.2f;
    stepSkirmish(dive, falling, dt, nullptr);
    out << "crash hp=" << dive.playerHp << " impact=" << dive.player.impactMps << "\n";
    if (dive.playerHp > 1.f)
    {
        out << "FAIL a 196 m/s sink did not crash\n";
        report.ok = false;
    }

    Skirmish dead = makeRangeDrill(arrow);
    dead.banditHp = 0.f;
    dead.bandit.position = Vec3(0.f, 400.f, 0.f);
    dead.bandit.orientation = Quat::identity();
    dead.player.position = Vec3(120.f, 400.f, 0.f);
    const int deadAmmo = dead.banditAmmo;
    PilotInput idleLead;
    idleLead.throttleAbsolute = true;
    idleLead.throttle = 0.4f;
    for (int i = 0; i < 30; ++i)
    {
        stepSkirmish(dead, idleLead, dt, nullptr);
    }
    if (dead.banditAmmo != deadAmmo)
    {
        out << "FAIL a dead lead kept shooting\n";
        report.ok = false;
    }

    Skirmish wing = makeCustomFight(arrow, 0, 3);
    FormationSlot& foe = wing.formation.back();
    foe.state.position = Vec3(0.f, 500.f, 0.f);
    foe.state.orientation = Quat::identity();
    foe.state.velocity = Vec3(120.f, 0.f, 0.f);
    wing.player.position = Vec3(160.f, 500.f, 0.f);
    wing.player.velocity = Vec3(120.f, 0.f, 0.f);
    const int foeAmmo = foe.ammo;
    stepSkirmish(wing, idleLead, dt, nullptr);
    if (wing.formation.back().ammo >= foeAmmo)
    {
        out << "FAIL the extra hostile did not shoot\n";
        report.ok = false;
    }

    out << (report.ok ? "PLAYTEST OK\n" : "PLAYTEST FAILED\n");
    report.text = out.str();
    return report;
}

} // namespace yeager
