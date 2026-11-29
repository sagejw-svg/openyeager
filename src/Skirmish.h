#pragma once

#include "FlightModel.h"
#include "LibArchive.h"
#include "Mesh.h"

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

struct Skirmish
{
    bool active;
    bool fromInstall;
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
    bool won;
    bool lost;
    std::vector<Bolt> bolts;
    Mesh playerWire;
    Mesh banditWire;
    std::vector<Mesh> props;
    std::vector<Vec3> propAt;

    Skirmish()
        : active(false)
        , fromInstall(false)
        , playerHp(100.f)
        , banditHp(100.f)
        , playerGun(0.f)
        , banditGun(0.f)
        , playerDamage(10.f)
        , banditDamage(8.f)
        , won(false)
        , lost(false)
    {
    }
};

Skirmish makeRangeDrill(const AircraftDef& player);
Result<Skirmish> loadHistoricSkirmish(const std::vector<LibArchive>& libraries);
void resetSkirmish(Skirmish& skirmish);
void stepSkirmish(Skirmish& skirmish, const PilotInput& pilot, float dt);
Mesh boltMesh(const Skirmish& skirmish);

} // namespace yeager
