// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FlightModel.h"
#include "LibArchive.h"
#include "Mesh.h"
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
    {
    }
};

Skirmish makeRangeDrill(const AircraftDef& player);
Result<std::vector<ScenarioRecord>> loadScenarioRecords(const std::vector<LibArchive>& libraries);
Result<Skirmish> loadHistoricMission(const std::vector<LibArchive>& libraries, int catalogIndex);
Result<Skirmish> loadHistoricSkirmish(const std::vector<LibArchive>& libraries);
void resetSkirmish(Skirmish& skirmish);
using GroundHeight = float (*)(float x, float z);

void stepSkirmish(Skirmish& skirmish, const PilotInput& pilot, float dt, GroundHeight ground = nullptr);
Mesh boltMesh(const Skirmish& skirmish);
Mesh effectMesh(const Skirmish& skirmish, Vec3 cameraRight, Vec3 cameraUp);

} // namespace yeager
