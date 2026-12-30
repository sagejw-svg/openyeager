// SPDX-License-Identifier: GPL-3.0-or-later
#include "Skirmish.h"

#include "FlightFiles.h"

#include <algorithm>
#include "MissionScript.h"
#include "Points.h"
#include "Scenario.h"

namespace yeager
{
namespace
{

constexpr float kHitRadius = 16.f;
constexpr float kBoltLife = 1.35f;
constexpr float kBoltSpeed = 760.f;

Result<std::vector<std::uint8_t>> findDecoded(const std::vector<LibArchive>& libraries, const std::string& name)
{
    for (const LibArchive& library : libraries)
    {
        const LibEntry* entry = library.find(name);
        if (entry == nullptr)
        {
            continue;
        }
        return library.readDecoded(*entry);
    }
    return Result<std::vector<std::uint8_t>>::failure(name + " was not found in the libraries");
}

int otherFlyable(int player)
{
    if (player == 0)
    {
        return 1;
    }
    if (player == 1)
    {
        return 0;
    }
    if (player == 2)
    {
        return 3;
    }
    if (player == 3)
    {
        return 2;
    }
    if (player == 4)
    {
        return 5;
    }
    if (player == 5)
    {
        return 4;
    }
    return 0;
}

FlightState airborne(const AircraftDef& craft, Vec3 position, float headingDegrees, float speed)
{
    FlightState state;
    float turn = -headingDegrees * kPi / 180.f;
    state.orientation = Quat::fromAxisAngle(Vec3(0.f, 1.f, 0.f), turn);
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    state.velocity = forward * speed;
    state.position = position;
    if (state.position.y < 280.f)
    {
        state.position.y = 420.f;
    }
    state.throttle = 0.55f;
    state.gLoad = 1.f;
    (void)craft;
    return state;
}

void fire(Skirmish& skirmish, const FlightState& state, int owner)
{
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Bolt bolt;
    bolt.position = state.position + forward * 6.f;
    bolt.velocity = forward * (length(state.velocity) + kBoltSpeed);
    bolt.life = kBoltLife;
    bolt.owner = owner;
    bolt.kind = 0;
    skirmish.bolts.push_back(bolt);
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    for (float side : {-1.6f, 1.6f})
    {
        Fx flash;
        flash.kind = 7;
        flash.position = state.position + forward * 3.2f + right * side;
        flash.color = Vec3(1.f, 0.92f, 0.45f);
        flash.life = 0.08f;
        flash.maxLife = 0.08f;
        flash.size = 0.28f;
        skirmish.effects.push_back(flash);
    }
}

void launchMissile(Skirmish& skirmish, const FlightState& state, int owner)
{
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Bolt bolt;
    bolt.position = state.position + forward * 8.f;
    bolt.velocity = forward * (length(state.velocity) + 220.f);
    bolt.life = 4.5f;
    bolt.owner = owner;
    bolt.kind = 1;
    skirmish.bolts.push_back(bolt);
}

bool struck(const Bolt& bolt, const FlightState& state)
{
    return length(bolt.position - state.position) < kHitRadius;
}

float gunRangeMeters(int era)
{
    if (era <= 0)
    {
        return 420.f;
    }
    if (era == 1)
    {
        return 750.f;
    }
    return 1200.f;
}

AircraftDef craftWithDamage(const AircraftDef& craft, float hp)
{
    float health = clampf(hp / 100.f, 0.f, 1.f);
    float keep = 0.4f + 0.6f * health;
    AircraftDef hurt = craft;
    hurt.maxThrustN *= keep;
    hurt.pitchAuthority *= keep;
    hurt.rollAuthority *= keep;
    hurt.yawAuthority *= keep;
    // A damaged airframe is draggier, so it will not hold the same speed.
    hurt.cd0 *= 1.f + 2.2f * (1.f - health);
    return hurt;
}

PilotInput pursue(const FlightState& self, const FlightState& target, float dt, int era)
{
    PilotInput input;
    Vec3 offset = target.position - self.position;
    float distance = length(offset);
    if (distance < 1.f)
    {
        return input;
    }
    Vec3 toward = offset / distance;
    Vec3 body = self.orientation.conjugate().rotate(toward);
    input.pitch = clampf(body.y * 2.2f, -1.f, 1.f);
    input.yaw = clampf(body.z * 2.2f, -1.f, 1.f);
    input.roll = clampf(input.yaw * 0.85f, -1.f, 1.f);
    float speed = length(self.velocity);
    float range = gunRangeMeters(era);
    if (speed < 95.f || distance > range)
    {
        input.throttleRate = 0.55f;
    }
    else if (distance < range * 0.35f && speed > 130.f)
    {
        input.throttleRate = -0.5f;
        input.pitch = -0.65f;
        input.roll = body.z > 0.f ? -1.f : 1.f;
    }
    else if (distance < 180.f)
    {
        input.throttleRate = -0.15f;
    }
    (void)dt;
    return input;
}

float bankMatchStick(const FlightState& self, const FlightState& lead)
{
    float error = bankDegrees(lead) - bankDegrees(self);
    if (error > 180.f)
    {
        error -= 360.f;
    }
    if (error < -180.f)
    {
        error += 360.f;
    }
    return clampf(error / 35.f, -1.f, 1.f);
}

Mesh wireFor(const std::vector<LibArchive>& libraries, const std::string& basename, float size)
{
    Result<std::vector<std::uint8_t>> body = findDecoded(libraries, basename + ".pnt");
    if (!body.ok())
    {
        return Mesh();
    }
    Result<PointFile> points = readPointFile(body.value, basename + ".pnt");
    if (!points.ok())
    {
        return Mesh();
    }
    return meshFromPoints(points.value, size);
}

} // namespace

Skirmish makeRangeDrill(const AircraftDef& player)
{
    Skirmish skirmish;
    skirmish.active = true;
    skirmish.fromInstall = false;
    skirmish.title = "Range drill";
    skirmish.date = "";
    skirmish.blurb = "A built-in fight so the guns and the bandit can be tried with no game data.";
    skirmish.note = "Not a historic mission. Press M to leave it.";
    skirmish.playerName = player.name;
    skirmish.banditName = "Bandit";
    skirmish.playerCraft = player;
    skirmish.banditCraft = player;
    skirmish.banditCraft.name = "Bandit";
    skirmish.banditCraft.maxThrustN *= 0.82f;
    skirmish.banditCraft.rollAuthority *= 0.85f;
    skirmish.playerStart = airborne(player, Vec3(-200.f, 500.f, 0.f), 0.f, 150.f);
    skirmish.banditStart = airborne(skirmish.banditCraft, Vec3(40.f, 515.f, 12.f), 180.f, 130.f);
    resetSkirmish(skirmish);
    return skirmish;
}

Skirmish makeCustomFight(const AircraftDef& player, int era, int enemies, int pilotSlot)
{
    Skirmish skirmish = makeRangeDrill(player);
    if (era < 0)
    {
        era = 0;
    }
    if (era > 2)
    {
        era = 2;
    }
    if (enemies < 1)
    {
        enemies = 1;
    }
    if (enemies > 3)
    {
        enemies = 3;
    }
    skirmish.era = era;
    skirmish.missilesLeft = era == 0 ? 0 : 2;
    skirmish.title = "Custom fight";
    skirmish.note = "Sandbox builder. Not a historic mission.";
    const int slot = pilotSlot == 0 ? 0 : 1;
    const int playerIndex = era * 2 + slot;
    const int banditIndex = era * 2 + (1 - slot);
    if (player.name == "Arrow")
    {
        skirmish.playerCraft = sandboxFlyable(playerIndex);
    }
    skirmish.banditCraft = sandboxFlyable(banditIndex);
    skirmish.playerName = skirmish.playerCraft.name;
    skirmish.banditName = skirmish.banditCraft.name;
    skirmish.playerStart = airborne(skirmish.playerCraft, Vec3(-200.f, 500.f, 0.f), 0.f, 150.f);
    skirmish.banditStart = airborne(skirmish.banditCraft, Vec3(40.f, 515.f, 12.f), 180.f, 130.f);
    if (enemies >= 2)
    {
        FormationSlot wing;
        wing.friendly = true;
        wing.hp = 70.f;
        Vec3 spot = skirmish.playerStart.position + Vec3(-30.f, 0.f, -40.f);
        wing.start = airborne(skirmish.playerCraft, spot, 0.f, 140.f);
        wing.state = wing.start;
        skirmish.formation.push_back(wing);
    }
    if (enemies >= 3)
    {
        FormationSlot extra;
        extra.friendly = false;
        extra.hp = 70.f;
        Vec3 spot = skirmish.banditStart.position + Vec3(40.f, 10.f, 80.f);
        extra.start = airborne(skirmish.banditCraft, spot, 180.f, 120.f);
        extra.state = extra.start;
        skirmish.formation.push_back(extra);
    }
    resetSkirmish(skirmish);
    return skirmish;
}

Result<std::vector<ScenarioRecord>> loadScenarioRecords(const std::vector<LibArchive>& libraries)
{
    Result<std::vector<std::uint8_t>> catalogBytes = findDecoded(libraries, "scenario.bin");
    if (!catalogBytes.ok())
    {
        return Result<std::vector<ScenarioRecord>>::failure(catalogBytes.error);
    }
    return readScenarioCatalog(catalogBytes.value);
}

Result<Skirmish> loadHistoricSkirmish(const std::vector<LibArchive>& libraries)
{
    return loadHistoricMission(libraries, -1);
}

Result<Skirmish> loadHistoricMission(const std::vector<LibArchive>& libraries, int catalogIndex)
{
    std::vector<FlightCard> cards(6);
    std::vector<bool> have(6, false);
    std::string errors;
    for (int i = 0; i < 6; ++i)
    {
        const char* base = flyableBasename(i);
        Result<std::vector<std::uint8_t>> fmd = findDecoded(libraries, std::string(base) + ".fmd");
        Result<std::vector<std::uint8_t>> fme = findDecoded(libraries, std::string(base) + ".fme");
        if (!fmd.ok())
        {
            errors += fmd.error + "\n";
            continue;
        }
        std::vector<std::uint8_t> envelope = fme.ok() ? fme.value : std::vector<std::uint8_t>();
        Result<FlightCard> card = readFlightCard(fmd.value, envelope, i);
        if (!card.ok())
        {
            errors += card.error + "\n";
            continue;
        }
        cards[static_cast<std::size_t>(i)] = card.value;
        have[static_cast<std::size_t>(i)] = true;
    }

    Result<std::vector<std::uint8_t>> catalogBytes = findDecoded(libraries, "scenario.bin");
    if (!catalogBytes.ok())
    {
        return Result<Skirmish>::failure(catalogBytes.error + (errors.empty() ? "" : "\n" + errors));
    }
    Result<std::vector<ScenarioRecord>> catalog = readScenarioCatalog(catalogBytes.value);
    if (!catalog.ok())
    {
        return Result<Skirmish>::failure(catalog.error);
    }

    int picked = catalogIndex;
    if (catalogIndex < 0)
    {
        picked = -1;
        for (int i = 0; i < static_cast<int>(catalog.value.size()); ++i)
        {
            const ScenarioRecord& record = catalog.value[static_cast<std::size_t>(i)];
            if (record.opponentClass == 0 || record.aircraft < 0 || record.aircraft > 5)
            {
                continue;
            }
            if (!have[static_cast<std::size_t>(record.aircraft)])
            {
                continue;
            }
            if (picked < 0 || (record.difficulty == 1 && catalog.value[static_cast<std::size_t>(picked)].difficulty != 1))
            {
                picked = i;
            }
        }
    }
    if (picked < 0 || picked >= static_cast<int>(catalog.value.size()))
    {
        return Result<Skirmish>::failure("scenario.bin has no fight this build can start\n" + errors);
    }
    {
        const ScenarioRecord& chosen = catalog.value[static_cast<std::size_t>(picked)];
        if (chosen.opponentClass == 0 || chosen.aircraft < 0 || chosen.aircraft > 5 ||
            !have[static_cast<std::size_t>(chosen.aircraft)])
        {
            return Result<Skirmish>::failure("That mission has no flyable airplane or no opponent in scenario.bin");
        }
    }

    const ScenarioRecord& mission = catalog.value[static_cast<std::size_t>(picked)];
    int playerIndex = mission.aircraft;
    int banditIndex = otherFlyable(playerIndex);
    if (!have[static_cast<std::size_t>(banditIndex)])
    {
        banditIndex = playerIndex;
    }

    Skirmish skirmish;
    skirmish.active = true;
    skirmish.fromInstall = true;
    skirmish.era = mission.era;
    skirmish.title = mission.title.empty() ? mission.moduleName : mission.title;
    skirmish.date = mission.date;
    skirmish.blurb = mission.description;
    skirmish.playerName = cards[static_cast<std::size_t>(playerIndex)].displayName;
    skirmish.banditName = cards[static_cast<std::size_t>(banditIndex)].displayName;
    skirmish.playerCraft = cards[static_cast<std::size_t>(playerIndex)].sandbox;
    skirmish.banditCraft = cards[static_cast<std::size_t>(banditIndex)].sandbox;
    skirmish.playerDamage = clampf(6.f + static_cast<float>(cards[static_cast<std::size_t>(playerIndex)].armamentCount) * 0.2f, 6.f, 16.f);
    skirmish.banditDamage = 8.f;
    skirmish.note = std::string(eraName(mission.era)) + "  difficulty " + std::to_string(mission.difficulty) +
                    "  opponent class " + std::to_string(mission.opponentClass) +
                    ". Class names live in YEAGER.EXE, so the bandit uses " + skirmish.banditName +
                    " numbers from the same era. " +
                    cards[static_cast<std::size_t>(playerIndex)].displayName + " weight " +
                    std::to_string(cards[static_cast<std::size_t>(playerIndex)].grossWeightLb) + " lb, ceiling " +
                    std::to_string(cards[static_cast<std::size_t>(playerIndex)].ceilingFt) + " ft, guns " +
                    std::to_string(cards[static_cast<std::size_t>(playerIndex)].armamentCount) + ".";
    if (!errors.empty())
    {
        skirmish.note += " Some flight files did not load.";
    }

    Vec3 playerAt(-180.f, 480.f, 0.f);
    Vec3 banditAt(620.f, 520.f, 60.f);
    bool placed = false;
    std::vector<MissionObject> missionObjects;
    Result<std::vector<std::uint8_t>> moduleBytes = findDecoded(libraries, mission.moduleName);
    if (moduleBytes.ok())
    {
        Result<MissionModule> module = readMissionModule(moduleBytes.value, mission.moduleName);
        if (module.ok())
        {
            if (!module.value.briefing.empty())
            {
                skirmish.blurb = module.value.briefing;
            }
            skirmish.note += " " + module.value.note;
            missionObjects = module.value.objects;
            std::vector<Vec3> spots;
            for (const MissionObject& object : module.value.objects)
            {
                if (!object.hasPosition)
                {
                    continue;
                }
                spots.push_back(Vec3(object.xMeters, object.yMeters, object.zMeters));
                if (!object.label.empty() && skirmish.props.size() < 6)
                {
                    Mesh prop = wireFor(libraries, object.label, 18.f);
                    if (!prop.vertices.empty())
                    {
                        skirmish.props.push_back(prop);
                        skirmish.propAt.push_back(Vec3(object.xMeters, std::max(0.f, object.yMeters), object.zMeters));
                    }
                }
            }
            if (spots.size() >= 2)
            {
                float sep = length(Vec3(spots[0].x - spots[1].x, 0.f, spots[0].z - spots[1].z));
                if (sep >= 80.f && sep <= 12000.f)
                {
                    playerAt = spots[0];
                    banditAt = spots[1];
                    placed = true;
                }
                else
                {
                    skirmish.note += " Spawn separation was " + std::to_string(static_cast<int>(sep)) +
                                     " m, so the fight starts 800 m apart.";
                }
            }
            else
            {
                skirmish.note += " The mission module had no usable pair of positions.";
            }
        }
        else
        {
            skirmish.note += " " + module.error;
        }
    }
    else
    {
        skirmish.note += " " + moduleBytes.error;
    }
    (void)placed;

    float speed = 150.f;
    skirmish.playerStart = airborne(skirmish.playerCraft, playerAt, 0.f, speed);
    Vec3 delta = banditAt - playerAt;
    float heading = std::atan2(delta.z, delta.x) * 180.f / kPi;
    if (heading < 0.f)
    {
        heading += 360.f;
    }
    skirmish.banditStart = airborne(skirmish.banditCraft, banditAt, heading + 180.f, speed * 0.92f);
    int placedAircraft = placeClassAircraft(skirmish, missionObjects, playerAt, banditAt);
    if (placedAircraft > 0)
    {
        skirmish.note += " " + std::to_string(placedAircraft) + " more aircraft from class-id openers, using " +
                         skirmish.banditName + " numbers.";
    }
    int placedGround = placeGroundTargets(skirmish, missionObjects, playerAt, banditAt);
    if (placedGround > 0)
    {
        skirmish.note += " " + std::to_string(placedGround) +
                         " ground targets. They stay put. Their real types are not identified.";
    }
    skirmish.playerWire = wireFor(libraries, cards[static_cast<std::size_t>(playerIndex)].basename, 12.f);
    skirmish.banditWire = wireFor(libraries, cards[static_cast<std::size_t>(banditIndex)].basename, 12.f);
    resetSkirmish(skirmish);
    return Result<Skirmish>::success(std::move(skirmish));
}

void spawnBurst(Skirmish& skirmish, Vec3 at, float damage, int follow)
{
    for (int i = 0; i < 8; ++i)
    {
        Fx spark;
        spark.kind = 0;
        spark.position = at;
        spark.velocity = Vec3((i - 4) * 4.f, 6.f + i, (i % 3 - 1) * 5.f);
        spark.color = Vec3(1.f, 0.75f, 0.25f);
        spark.life = 0.35f;
        spark.maxLife = 0.35f;
        spark.size = 1.3f;
        skirmish.effects.push_back(spark);
    }
    Fx smoke;
    smoke.kind = 1;
    smoke.position = at;
    smoke.velocity = Vec3(0.f, 6.f, 0.f);
    smoke.color = Vec3(0.45f, 0.45f, 0.45f);
    smoke.life = 2.4f;
    smoke.maxLife = 2.4f;
    smoke.size = 1.5f;
    skirmish.effects.push_back(smoke);
    Fx mark;
    mark.kind = 5;
    mark.follow = follow;
    mark.velocity = Vec3((follow == 1 ? 0.4f : -0.2f), 0.3f, (damage > 9.f ? 0.4f : -0.3f));
    mark.position = at;
    mark.color = Vec3(0.08f, 0.07f, 0.06f);
    mark.life = 20.f;
    mark.maxLife = 20.f;
    mark.size = 0.35f;
    skirmish.effects.push_back(mark);
    Fx text;
    text.kind = 6;
    text.position = at + Vec3(0.f, 2.f, 0.f);
    text.velocity = Vec3(0.f, 8.f, 0.f);
    text.text = "-" + std::to_string(static_cast<int>(damage));
    text.color = Vec3(1.f, 0.85f, 0.35f);
    text.life = 1.1f;
    text.maxLife = 1.1f;
    skirmish.effects.push_back(text);
}

void spawnExplosion(Skirmish& skirmish, Vec3 at)
{
    Fx blast;
    blast.kind = 4;
    blast.position = at;
    blast.color = Vec3(1.f, 0.45f, 0.12f);
    blast.life = 1.4f;
    blast.maxLife = 1.4f;
    blast.size = 9.f;
    skirmish.effects.push_back(blast);
    for (int i = 0; i < 10; ++i)
    {
        Fx bit;
        bit.kind = 3;
        bit.position = at;
        bit.velocity = Vec3((i - 5) * 6.f, 10.f + (i % 4) * 3.f, (i % 5 - 2) * 6.f);
        bit.color = Vec3(0.35f, 0.28f, 0.2f);
        bit.life = 2.2f;
        bit.maxLife = 2.2f;
        bit.size = 1.3f;
        skirmish.effects.push_back(bit);
        Fx fire;
        fire.kind = 2;
        fire.position = at;
        fire.velocity = Vec3((i - 5) * 1.5f, 4.f, (i % 3 - 1) * 1.5f);
        fire.color = Vec3(1.f, 0.35f, 0.08f);
        fire.life = 1.6f;
        fire.maxLife = 1.6f;
        fire.size = 1.4f;
        skirmish.effects.push_back(fire);
    }
}

int placeClassAircraft(Skirmish& skirmish, const std::vector<MissionObject>& objects, Vec3 playerAt, Vec3 banditAt)
{
    int added = 0;
    for (const MissionObject& object : objects)
    {
        if (object.classId < 6 || object.classId > 24 || !object.hasPosition)
        {
            continue;
        }
        Vec3 at(object.xMeters, object.yMeters > 20.f ? object.yMeters : 480.f, object.zMeters);
        Vec3 fromPlayer(at.x - playerAt.x, 0.f, at.z - playerAt.z);
        Vec3 fromBandit(at.x - banditAt.x, 0.f, at.z - banditAt.z);
        if (length(fromPlayer) < 50.f || length(fromBandit) < 50.f)
        {
            continue;
        }
        if (added >= 2)
        {
            break;
        }
        FormationSlot extra;
        extra.friendly = false;
        extra.hp = 70.f;
        float facing = std::atan2(playerAt.z - at.z, playerAt.x - at.x) * 180.f / kPi;
        if (facing < 0.f)
        {
            facing += 360.f;
        }
        extra.start = airborne(skirmish.banditCraft, at, facing, 130.f);
        extra.state = extra.start;
        skirmish.formation.push_back(extra);
        ++added;
    }
    return added;
}

int placeGroundTargets(Skirmish& skirmish, const std::vector<MissionObject>& objects, Vec3 playerAt, Vec3 banditAt)
{
    int added = 0;
    for (const MissionObject& object : objects)
    {
        if (object.posKind != 1 || !object.hasPosition || object.hitPoints < 0)
        {
            continue;
        }
        if (object.classId >= 6 && object.classId <= 24)
        {
            continue;
        }
        Vec3 at(object.xMeters, 2.f, object.zMeters);
        Vec3 fromPlayer(at.x - playerAt.x, 0.f, at.z - playerAt.z);
        Vec3 fromBandit(at.x - banditAt.x, 0.f, at.z - banditAt.z);
        if (length(fromPlayer) < 50.f || length(fromBandit) < 50.f)
        {
            continue;
        }
        if (added >= 3)
        {
            break;
        }
        FormationSlot pad;
        pad.friendly = false;
        pad.planted = true;
        pad.hp = 40.f;
        pad.ammo = 0;
        pad.start.position = at;
        pad.start.orientation = Quat::identity();
        pad.state = pad.start;
        skirmish.formation.push_back(pad);
        ++added;
    }
    return added;
}

void resetSkirmish(Skirmish& skirmish)
{
    skirmish.player = skirmish.playerStart;
    skirmish.bandit = skirmish.banditStart;
    skirmish.playerHp = 100.f;
    skirmish.banditHp = 100.f;
    skirmish.playerGun = 0.f;
    skirmish.banditGun = 0.f;
    skirmish.playerAmmo = skirmish.ammoMax;
    skirmish.banditAmmo = skirmish.ammoMax;
    skirmish.won = false;
    skirmish.lost = false;
    skirmish.primaryDown = false;
    skirmish.missileTimer = 0.f;
    skirmish.bolts.clear();
    skirmish.effects.clear();
    for (FormationSlot& slot : skirmish.formation)
    {
        slot.state = slot.start;
        slot.hp = slot.planted ? 40.f : 70.f;
        slot.alive = true;
        slot.gun = 0.f;
        slot.ammo = 160;
    }
}

void stepSkirmish(Skirmish& skirmish, const PilotInput& pilotIn, float dt, GroundHeight ground)
{
    if (!skirmish.active || dt <= 0.f)
    {
        return;
    }
    PilotInput pilot = pilotIn;
    if (!skirmish.won && !skirmish.lost && skirmish.playerCraft.gLimit > 0.f &&
        skirmish.player.gLoad > skirmish.playerCraft.gLimit && pilot.pitch > 0.f)
    {
        pilot.pitch *= 0.25f;
    }
    if (skirmish.lost)
    {
        pilot.pitch = -0.4f;
        pilot.throttleRate = -0.5f;
        pilot.fire = false;
    }
    skirmish.missileTimer -= dt;
    if (pilot.missile && skirmish.era >= 1 && skirmish.missilesLeft > 0 && skirmish.missileTimer <= 0.f && !skirmish.lost)
    {
        launchMissile(skirmish, skirmish.player, 0);
        skirmish.missilesLeft -= 1;
        skirmish.missileTimer = 1.5f;
    }
    float playerGround = ground ? ground(skirmish.player.position.x, skirmish.player.position.z) : 0.f;
    stepFlight(skirmish.player, craftWithDamage(skirmish.playerCraft, skirmish.playerHp), pilot, dt, playerGround);
    if (skirmish.player.impactMps > 25.f)
    {
        skirmish.playerHp -= (skirmish.player.impactMps - 12.f) * 2.f;
        if (skirmish.player.impactMps > 55.f)
        {
            skirmish.playerHp = 0.f;
        }
    }

    PilotInput banditInput;
    if (skirmish.won)
    {
        banditInput.pitch = -0.6f;
        banditInput.throttleRate = -0.8f;
    }
    else if (!skirmish.lost && skirmish.banditHp > 0.f)
    {
        banditInput = pursue(skirmish.bandit, skirmish.player, dt, skirmish.era);
        Vec3 offset = skirmish.player.position - skirmish.bandit.position;
        float distance = length(offset);
        Vec3 forward = skirmish.bandit.orientation.rotate(Vec3(1.f, 0.f, 0.f));
        float align = distance > 1.f ? dot(forward, offset / distance) : 0.f;
        float guns = gunRangeMeters(skirmish.era);
        float alignNeed = skirmish.era <= 0 ? 0.99f : 0.96f;
        banditInput.fire = align > alignNeed && distance < guns && distance > 40.f;
    }
    else if (skirmish.banditHp <= 0.f)
    {
        banditInput.pitch = -0.15f;
        banditInput.throttleRate = -1.f;
        banditInput.fire = false;
    }
    if (skirmish.banditCraft.gLimit > 0.f && skirmish.bandit.gLoad > skirmish.banditCraft.gLimit && banditInput.pitch > 0.f)
    {
        banditInput.pitch *= 0.25f;
    }
    float banditGround = ground ? ground(skirmish.bandit.position.x, skirmish.bandit.position.z) : 0.f;
    stepFlight(skirmish.bandit, craftWithDamage(skirmish.banditCraft, skirmish.banditHp), banditInput, dt, banditGround);
    if (skirmish.banditHp > 0.f && skirmish.bandit.impactMps > 55.f)
    {
        skirmish.banditHp = 0.f;
    }

    skirmish.playerGun -= dt;
    skirmish.banditGun -= dt;
    if (pilot.fire && skirmish.playerGun <= 0.f && skirmish.playerAmmo > 0 && !skirmish.lost && !skirmish.won)
    {
        fire(skirmish, skirmish.player, 0);
        skirmish.playerGun = 0.11f;
        skirmish.playerAmmo -= 1;
    }
    if (banditInput.fire && skirmish.banditGun <= 0.f && skirmish.banditAmmo > 0 && !skirmish.won && !skirmish.lost)
    {
        fire(skirmish, skirmish.bandit, 1);
        skirmish.banditGun = 0.16f;
        skirmish.banditAmmo -= 1;
    }

    for (Bolt& bolt : skirmish.bolts)
    {
        if (bolt.life <= 0.f)
        {
            continue;
        }
        if (bolt.kind == 1)
        {
            Vec3 aim = skirmish.player.position;
            if (bolt.owner == 0)
            {
                aim = skirmish.bandit.position;
            }
            Vec3 seek = aim - bolt.position;
            float dist = length(seek);
            if (dist > 1.f)
            {
                Vec3 want = seek / dist * (length(bolt.velocity) + 40.f * dt);
                bolt.velocity = bolt.velocity * 0.92f + want * 0.08f;
            }
        }
        bolt.position = bolt.position + bolt.velocity * dt;
        bolt.life -= dt;
        float hitDamage = bolt.kind == 1 ? 34.f : skirmish.playerDamage;
        if (bolt.owner == 0 && skirmish.banditHp > 0.f && struck(bolt, skirmish.bandit))
        {
            skirmish.banditHp -= hitDamage;
            spawnBurst(skirmish, bolt.position, hitDamage, 2);
            if (bolt.kind == 1)
            {
                spawnExplosion(skirmish, bolt.position);
            }
            bolt.life = 0.f;
            continue;
        }
        if (bolt.owner != 0 && !skirmish.lost && struck(bolt, skirmish.player))
        {
            skirmish.playerHp -= skirmish.banditDamage;
            spawnBurst(skirmish, bolt.position, skirmish.banditDamage, 1);
            bolt.life = 0.f;
            continue;
        }
        if (bolt.owner == 0)
        {
            for (FormationSlot& slot : skirmish.formation)
            {
                if (slot.friendly || !slot.alive || slot.hp <= 0.f)
                {
                    continue;
                }
                if (struck(bolt, slot.state))
                {
                    slot.hp -= hitDamage;
                    spawnBurst(skirmish, bolt.position, hitDamage, 0);
                    bolt.life = 0.f;
                    break;
                }
            }
        }
    }

    if (skirmish.banditHp > 0.f && skirmish.banditHp < 70.f)
    {
        Fx fireTrail;
        fireTrail.kind = 2;
        fireTrail.position = skirmish.bandit.position - skirmish.bandit.orientation.rotate(Vec3(3.f, 0.f, 0.f));
        fireTrail.velocity = Vec3(0.f, 3.f, 0.f);
        fireTrail.color = Vec3(1.f, 0.3f, 0.05f);
        fireTrail.life = 0.6f;
        fireTrail.maxLife = 0.6f;
        fireTrail.size = 2.6f;
        skirmish.effects.push_back(fireTrail);
    }

    if (skirmish.banditHp <= 0.f)
    {
        if (!skirmish.primaryDown)
        {
            spawnExplosion(skirmish, skirmish.bandit.position);
            skirmish.primaryDown = true;
        }
        skirmish.banditHp = 0.f;
    }
    for (FormationSlot& slot : skirmish.formation)
    {
        if (!slot.alive)
        {
            continue;
        }
        slot.gun -= dt;
        if (slot.friendly)
        {
            Vec3 aim = skirmish.player.position + skirmish.player.orientation.rotate(Vec3(25.f, 0.f, -35.f));
            FlightState ghost = skirmish.player;
            ghost.position = aim;
            PilotInput steer = pursue(slot.state, ghost, dt, skirmish.era);
            steer.fire = false;
            float fromSlot = length(aim - slot.state.position);
            float together = 1.f - fromSlot / 200.f;
            if (together < 0.f)
            {
                together = 0.f;
            }
            if (together > 1.f)
            {
                together = 1.f;
            }
            float matchRoll = bankMatchStick(slot.state, skirmish.player);
            steer.roll = steer.roll * (1.f - together) + matchRoll * together;
            if (together > 0.5f)
            {
                steer.throttleAbsolute = true;
                steer.throttle = skirmish.player.throttle;
            }
            if (skirmish.banditHp > 0.f)
            {
                Vec3 toBandit = skirmish.bandit.position - slot.state.position;
                float away = length(toBandit);
                Vec3 nose = slot.state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
                if (away > 40.f && away < gunRangeMeters(skirmish.era) && dot(nose, toBandit / away) > 0.97f &&
                    slot.ammo > 0 && slot.gun <= 0.f)
                {
                    fire(skirmish, slot.state, 0);
                    slot.gun = 0.18f;
                    slot.ammo -= 1;
                }
            }
            float groundY = ground ? ground(slot.state.position.x, slot.state.position.z) : 0.f;
            stepFlight(slot.state, craftWithDamage(skirmish.playerCraft, slot.hp), steer, dt, groundY);
        }
        else if (!slot.planted)
        {
            FlightState quarry = skirmish.player;
            bool withLead = skirmish.banditHp > 0.f;
            if (withLead)
            {
                quarry = skirmish.bandit;
                quarry.position = skirmish.bandit.position +
                                  skirmish.bandit.orientation.rotate(Vec3(-25.f, 0.f, 45.f));
            }
            PilotInput steer = pursue(slot.state, quarry, dt, skirmish.era);
            if (withLead)
            {
                float fromSlot = length(quarry.position - slot.state.position);
                float together = 1.f - fromSlot / 220.f;
                if (together < 0.f)
                {
                    together = 0.f;
                }
                if (together > 1.f)
                {
                    together = 1.f;
                }
                float matchRoll = bankMatchStick(slot.state, skirmish.bandit);
                steer.roll = steer.roll * (1.f - together) + matchRoll * together;
                if (together > 0.45f)
                {
                    steer.throttleAbsolute = true;
                    steer.throttle = skirmish.bandit.throttle;
                }
            }
            Vec3 toPlayer = skirmish.player.position - slot.state.position;
            float away = length(toPlayer);
            Vec3 nose = slot.state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
            if (!skirmish.lost && away > 40.f && away < gunRangeMeters(skirmish.era) && slot.ammo > 0 && slot.gun <= 0.f &&
                dot(nose, toPlayer / away) > 0.97f)
            {
                fire(skirmish, slot.state, 1);
                slot.gun = 0.2f;
                slot.ammo -= 1;
            }
            float groundY = ground ? ground(slot.state.position.x, slot.state.position.z) : 0.f;
            stepFlight(slot.state, craftWithDamage(skirmish.banditCraft, slot.hp), steer, dt, groundY);
        }
        if (slot.hp <= 0.f)
        {
            slot.alive = false;
            spawnExplosion(skirmish, slot.state.position);
            slot.hp = 0.f;
        }
    }
    bool hostiles = skirmish.banditHp > 0.f;
    for (const FormationSlot& slot : skirmish.formation)
    {
        if (!slot.friendly && slot.alive && slot.hp > 0.f)
        {
            hostiles = true;
        }
    }
    if (!hostiles)
    {
        skirmish.won = true;
    }
    if (skirmish.playerHp <= 0.f)
    {
        if (!skirmish.lost)
        {
            spawnExplosion(skirmish, skirmish.player.position);
        }
        skirmish.playerHp = 0.f;
        skirmish.lost = true;
    }

    for (Fx& fx : skirmish.effects)
    {
        if (fx.life <= 0.f)
        {
            continue;
        }
        if (fx.follow == 1 || fx.follow == 2)
        {
            const FlightState& host = fx.follow == 1 ? skirmish.player : skirmish.bandit;
            fx.position = host.position + host.orientation.rotate(fx.velocity);
        }
        else
        {
            fx.position = fx.position + fx.velocity * dt;
            if (fx.kind == 3)
            {
                fx.velocity.y -= 9.8f * dt;
            }
        }
        fx.life -= dt;
    }
    skirmish.effects.erase(
        std::remove_if(
            skirmish.effects.begin(),
            skirmish.effects.end(),
            [](const Fx& fx) { return fx.life <= 0.f; }),
        skirmish.effects.end());
}

Mesh boltMesh(const Skirmish& skirmish, bool glow)
{
    Mesh mesh;
    for (const Bolt& bolt : skirmish.bolts)
    {
        if (bolt.life <= 0.f)
        {
            continue;
        }
        Vec3 dir = normalize(bolt.velocity);
        if (length(dir) < 0.5f)
        {
            continue;
        }
        Vec3 end = bolt.position - dir * 18.f;
        Vec3 side = normalize(cross(dir, Vec3(0.f, 1.f, 0.f)));
        if (length(side) < 0.2f)
        {
            side = Vec3(1.f, 0.f, 0.f);
        }
        Vec3 lift = normalize(cross(side, dir));
        if (length(lift) < 0.2f)
        {
            lift = Vec3(0.f, 1.f, 0.f);
        }
        float half = 0.35f;
        Vec3 color = bolt.kind == 1 ? Vec3(1.f, 0.35f, 0.12f) : (bolt.owner == 0 ? Vec3(1.f, 0.82f, 0.35f) : Vec3(1.f, 0.45f, 0.28f));
        if (bolt.kind == 1)
        {
            end = bolt.position - dir * 8.f;
            half *= 1.8f;
        }
        Vec3 across = side * half;
        if (!glow)
        {
            mesh.quad(bolt.position - across, end - across, end + across, bolt.position + across, color, Vec3(0.f, 1.f, 0.f), 0.95f);
            continue;
        }
        Vec3 halo = bolt.kind == 1 ? Vec3(1.f, 0.38f, 0.08f) : (bolt.owner == 0 ? Vec3(1.f, 0.52f, 0.10f) : Vec3(1.f, 0.32f, 0.12f));
        Vec3 core = bolt.kind == 1 ? Vec3(1.f, 0.78f, 0.42f) : (bolt.owner == 0 ? Vec3(1.f, 0.94f, 0.55f) : Vec3(1.f, 0.72f, 0.42f));
        float haloHalf = half * (bolt.kind == 1 ? 2.6f : 3.1f);
        Vec3 haloSide = side * haloHalf;
        Vec3 haloLift = lift * haloHalf;
        Vec3 coreSide = side * (half * 0.85f);
        Vec3 coreLift = lift * (half * 0.85f);
        mesh.quad(bolt.position - haloSide, end - haloSide, end + haloSide, bolt.position + haloSide, halo, lift, 0.50f);
        mesh.quad(bolt.position - haloLift, end - haloLift, end + haloLift, bolt.position + haloLift, halo, side, 0.40f);
        mesh.quad(bolt.position - coreSide, end - coreSide, end + coreSide, bolt.position + coreSide, core, lift, 0.98f);
        mesh.quad(bolt.position - coreLift, end - coreLift, end + coreLift, bolt.position + coreLift, core, side, 0.94f);
    }
    return mesh;
}

Mesh effectMesh(const Skirmish& skirmish, Vec3 cameraRight, Vec3 cameraUp, bool glow)
{
    Mesh mesh;
    Vec3 right = normalize(cameraRight);
    Vec3 up = normalize(cameraUp);
    if (length(right) < 0.5f)
    {
        right = Vec3(1.f, 0.f, 0.f);
    }
    if (length(up) < 0.5f)
    {
        up = Vec3(0.f, 1.f, 0.f);
    }
    auto disc = [&](Vec3 center, float radius, Vec3 color, float alpha)
    {
        const int slices = 24;
        for (int i = 0; i < slices; ++i)
        {
            float a0 = (static_cast<float>(i) / slices) * 2.f * kPi;
            float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi;
            Vec3 p0 = center + right * (std::cos(a0) * radius) + up * (std::sin(a0) * radius);
            Vec3 p1 = center + right * (std::cos(a1) * radius) + up * (std::sin(a1) * radius);
            mesh.triangle(center, p1, p0, color, alpha);
        }
    };
    auto emit = [&](const Fx& fx)
    {
        if (fx.life <= 0.f || fx.kind == 6)
        {
            return;
        }
        float age = 1.f - fx.life / fx.maxLife;
        float size = fx.size;
        if (fx.kind == 4)
        {
            size *= 1.f + age * 3.f;
        }
        else if (fx.kind == 1)
        {
            size *= 1.f + age * 0.45f;
        }
        float alpha = fx.kind == 5 ? 0.85f : (1.f - age);
        if (fx.kind == 1)
        {
            alpha = 0.32f * (1.f - age);
        }
        if (glow && fx.kind == 4)
        {
            float fade = 1.f - age;
            disc(fx.position, size * 1.70f, Vec3(1.f, 0.38f, 0.08f), 0.34f * fade);
            disc(fx.position, size * 1.05f, Vec3(1.f, 0.52f, 0.12f), 0.62f * fade);
            disc(fx.position, size * 0.48f, Vec3(1.f, 0.92f, 0.55f), 0.90f * fade);
            return;
        }
        if (glow && fx.kind == 1)
        {
            float fade = 1.f - age;
            disc(fx.position, size * 0.92f, Vec3(0.62f, 0.62f, 0.60f), 0.12f * fade);
            disc(fx.position, size * 0.62f, Vec3(0.48f, 0.48f, 0.47f), 0.22f * fade);
            disc(fx.position, size * 0.32f, Vec3(0.38f, 0.38f, 0.37f), 0.28f * fade);
            return;
        }
        if (glow && fx.kind == 0)
        {
            float fade = 1.f - age;
            disc(fx.position, size * 1.05f, Vec3(1.f, 0.38f, 0.06f), 0.48f * fade);
            disc(fx.position, size * 0.58f, Vec3(1.f, 0.70f, 0.16f), 0.80f * fade);
            disc(fx.position, size * 0.24f, Vec3(1.f, 0.95f, 0.68f), 0.96f * fade);
            return;
        }
        if (glow && fx.kind == 2)
        {
            float fade = 1.f - age;
            float grow = size * (0.90f + age * 0.70f);
            disc(fx.position, grow * 1.45f, Vec3(0.55f, 0.22f, 0.08f), 0.22f * fade);
            disc(fx.position, grow * 1.05f, Vec3(1.f, 0.38f, 0.08f), 0.48f * fade);
            disc(fx.position, grow * 0.62f, Vec3(1.f, 0.62f, 0.16f), 0.74f * fade);
            disc(fx.position, grow * 0.28f, Vec3(1.f, 0.92f, 0.55f), 0.90f * fade);
            return;
        }
        if (glow && fx.kind == 7)
        {
            float fade = 1.f - age;
            float reach = 1.15f + fade * 0.55f;
            const int points = 8;
            for (int i = 0; i < points; ++i)
            {
                float a0 = (static_cast<float>(i) / points) * 2.f * kPi;
                float a1 = (static_cast<float>(i + 1) / points) * 2.f * kPi;
                float mid = 0.5f * (a0 + a1);
                float tip = (i % 2 == 0) ? reach : reach * 0.42f;
                Vec3 rim = fx.position + right * (std::cos(a0) * reach * 0.22f) + up * (std::sin(a0) * reach * 0.22f);
                Vec3 spike = fx.position + right * (std::cos(mid) * tip) + up * (std::sin(mid) * tip);
                Vec3 next = fx.position + right * (std::cos(a1) * reach * 0.22f) + up * (std::sin(a1) * reach * 0.22f);
                mesh.triangle(rim, spike, next, Vec3(1.f, 0.62f, 0.16f), 0.72f * fade);
            }
            disc(fx.position, reach * 0.38f, Vec3(1.f, 0.78f, 0.28f), 0.80f * fade);
            disc(fx.position, reach * 0.16f, Vec3(1.f, 0.96f, 0.72f), 0.95f * fade);
            return;
        }
        Vec3 a = fx.position - right * size - up * size;
        Vec3 b = fx.position + right * size - up * size;
        Vec3 c = fx.position + right * size + up * size;
        Vec3 d = fx.position - right * size + up * size;
        mesh.quad(a, b, c, d, fx.color, up, alpha);
    };
    for (const Fx& fx : skirmish.effects)
    {
        if (!(glow && fx.kind == 4))
        {
            emit(fx);
        }
    }
    if (glow)
    {
        for (const Fx& fx : skirmish.effects)
        {
            if (fx.kind == 4)
            {
                emit(fx);
            }
        }
    }
    return mesh;
}

} // namespace yeager
