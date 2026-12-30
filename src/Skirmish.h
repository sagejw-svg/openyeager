// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FlightModel.h"
#include "LibArchive.h"
#include "Mesh.h"
#include "MissionScript.h"
#include "Scenario.h"

#include <string>
#include <vector>

namespace yeager
{

struct Bolt
{
    Vec3 position;
    Vec3 velocity;
    float life;
    int owner;
    int kind;

    Bolt()
        : life(0.f)
        , owner(0)
        , kind(0)
    {
    }
};

struct Fx
{
    Vec3 position;
    Vec3 velocity;
    Vec3 color;
    std::string text;
    float life;
    float maxLife;
    float size;
    int kind;
    int follow;

    Fx()
        : life(0.f)
        , maxLife(1.f)
        , size(1.f)
        , kind(0)
        , follow(0)
    {
    }
};

struct FormationSlot
{
    bool friendly;
    bool alive;
    // Sits on the ground. It does not fly or shoot.
    bool planted;
    FlightState state;
    FlightState start;
    float hp;
    float gun;
    int ammo;

    FormationSlot()
        : friendly(false)
        , alive(true)
        , planted(false)
        , hp(80.f)
        , gun(0.f)
        , ammo(160)
    {
    }
};

struct Skirmish
{
    bool active;
    bool fromInstall;
    int era;
    std::string title;
    std::string date;
    std::string blurb;
    std::string note;
    std::string playerName;
    std::string banditName;
    AircraftDef playerCraft;
    AircraftDef banditCraft;
    FlightState player;
    FlightState bandit;
    FlightState playerStart;
    FlightState banditStart;
    float playerHp;
    float banditHp;
    float playerGun;
    float banditGun;
    float playerDamage;
    float banditDamage;
    int playerAmmo;
    int banditAmmo;
    int ammoMax;
    bool won;
    bool lost;
    std::vector<Bolt> bolts;
    std::vector<Fx> effects;
    Mesh playerWire;
    Mesh banditWire;
    std::vector<Mesh> props;
    std::vector<Vec3> propAt;
    std::vector<FormationSlot> formation;
    int missilesLeft;
    float missileTimer;
    bool primaryDown;

    Skirmish()
        : active(false)
        , fromInstall(false)
        , era(0)
        , playerHp(100.f)
        , banditHp(100.f)
        , playerGun(0.f)
        , banditGun(0.f)
        , playerDamage(10.f)
        , banditDamage(8.f)
        , playerAmmo(200)
        , banditAmmo(200)
        , ammoMax(200)
        , won(false)
        , lost(false)
        , missilesLeft(0)
        , missileTimer(0.f)
        , primaryDown(false)
    {
    }
};

Skirmish makeRangeDrill(const AircraftDef& player);
// pilotSlot 0 flies the first aircraft of the era. 1 flies the other one.
Skirmish makeCustomFight(const AircraftDef& player, int era, int enemies, int pilotSlot = 0);
Result<std::vector<ScenarioRecord>> loadScenarioRecords(const std::vector<LibArchive>& libraries);
Result<Skirmish> loadHistoricMission(const std::vector<LibArchive>& libraries, int catalogIndex);
Result<Skirmish> loadHistoricSkirmish(const std::vector<LibArchive>& libraries);
void resetSkirmish(Skirmish& skirmish);

// Objects whose opener is a class id 6–24, with a position that is not the
// player or the featured bandit, become extra hostiles. At most two are
// placed. They use the bandit's flight model. Returns how many were added.
int placeClassAircraft(Skirmish& skirmish, const std::vector<MissionObject>& objects, Vec3 playerAt, Vec3 banditAt);

// A ground position (tag 1) that carries a hit-point byte, and is not an
// aircraft class id, becomes a stationary target. At most three. They are
// not identified as trucks, guns, or bombers.
int placeGroundTargets(Skirmish& skirmish, const std::vector<MissionObject>& objects, Vec3 playerAt, Vec3 banditAt);
using GroundHeight = float (*)(float x, float z);

void stepSkirmish(Skirmish& skirmish, const PilotInput& pilot, float dt, GroundHeight ground = nullptr);
// Gun and missile streaks. glow adds a wider halo for the modern view.
Mesh boltMesh(const Skirmish& skirmish, bool glow = false);
// Combat particles. glow adds a round fireball, a star muzzle flash, a round fire trail, a round smoke puff, and round hit sparks.
Mesh effectMesh(const Skirmish& skirmish, Vec3 cameraRight, Vec3 cameraUp, bool glow = false);

} // namespace yeager
