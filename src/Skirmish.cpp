#include "Skirmish.h"

#include "FlightFiles.h"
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
    skirmish.bolts.push_back(bolt);
}

bool struck(const Bolt& bolt, const FlightState& state)
{
    return length(bolt.position - state.position) < kHitRadius;
}

PilotInput pursue(const FlightState& self, const FlightState& target, float dt)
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
    if (distance > 500.f)
    {
        input.throttleRate = 0.35f;
    }
    else if (distance < 180.f)
    {
        input.throttleRate = -0.2f;
    }
    Vec3 forward = self.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    (void)dt;
    (void)forward;
    return input;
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
    skirmish.banditStart = airborne(skirmish.banditCraft, Vec3(550.f, 540.f, 80.f), 180.f, 140.f);
    resetSkirmish(skirmish);
    return skirmish;
}

Result<Skirmish> loadHistoricSkirmish(const std::vector<LibArchive>& libraries)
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

    int picked = -1;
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
    if (picked < 0)
    {
        return Result<Skirmish>::failure("scenario.bin has no fight this build can start\n" + errors);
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
    skirmish.playerWire = wireFor(libraries, cards[static_cast<std::size_t>(playerIndex)].basename, 12.f);
    skirmish.banditWire = wireFor(libraries, cards[static_cast<std::size_t>(banditIndex)].basename, 12.f);
    resetSkirmish(skirmish);
    return Result<Skirmish>::success(std::move(skirmish));
}

void resetSkirmish(Skirmish& skirmish)
{
    skirmish.player = skirmish.playerStart;
    skirmish.bandit = skirmish.banditStart;
    skirmish.playerHp = 100.f;
    skirmish.banditHp = 100.f;
    skirmish.playerGun = 0.f;
    skirmish.banditGun = 0.f;
    skirmish.won = false;
    skirmish.lost = false;
    skirmish.bolts.clear();
}

void stepSkirmish(Skirmish& skirmish, const PilotInput& pilotIn, float dt)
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
    stepFlight(skirmish.player, skirmish.playerCraft, pilot, dt);

    PilotInput banditInput;
    if (skirmish.won)
    {
        banditInput.pitch = -0.6f;
        banditInput.throttleRate = -0.8f;
    }
    else if (!skirmish.lost)
    {
        banditInput = pursue(skirmish.bandit, skirmish.player, dt);
        Vec3 offset = skirmish.player.position - skirmish.bandit.position;
        float distance = length(offset);
        Vec3 forward = skirmish.bandit.orientation.rotate(Vec3(1.f, 0.f, 0.f));
        float align = distance > 1.f ? dot(forward, offset / distance) : 0.f;
        banditInput.fire = align > 0.975f && distance < 850.f && distance > 40.f;
    }
    if (skirmish.banditCraft.gLimit > 0.f && skirmish.bandit.gLoad > skirmish.banditCraft.gLimit && banditInput.pitch > 0.f)
    {
        banditInput.pitch *= 0.25f;
    }
    stepFlight(skirmish.bandit, skirmish.banditCraft, banditInput, dt);

    skirmish.playerGun -= dt;
    skirmish.banditGun -= dt;
    if (pilot.fire && skirmish.playerGun <= 0.f && !skirmish.lost && !skirmish.won)
    {
        fire(skirmish, skirmish.player, 0);
        skirmish.playerGun = 0.11f;
    }
    if (banditInput.fire && skirmish.banditGun <= 0.f && !skirmish.won && !skirmish.lost)
    {
        fire(skirmish, skirmish.bandit, 1);
        skirmish.banditGun = 0.16f;
    }

    for (Bolt& bolt : skirmish.bolts)
    {
        if (bolt.life <= 0.f)
        {
            continue;
        }
        bolt.position = bolt.position + bolt.velocity * dt;
        bolt.life -= dt;
        if (bolt.owner == 0 && !skirmish.won && struck(bolt, skirmish.bandit))
        {
            skirmish.banditHp -= skirmish.playerDamage;
            bolt.life = 0.f;
        }
        else if (bolt.owner == 1 && !skirmish.lost && struck(bolt, skirmish.player))
        {
            skirmish.playerHp -= skirmish.banditDamage;
            bolt.life = 0.f;
        }
    }

    if (skirmish.banditHp <= 0.f)
    {
        skirmish.banditHp = 0.f;
        skirmish.won = true;
    }
    if (skirmish.playerHp <= 0.f)
    {
        skirmish.playerHp = 0.f;
        skirmish.lost = true;
    }
}

Mesh boltMesh(const Skirmish& skirmish)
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
        side = side * 0.35f;
        Vec3 color = bolt.owner == 0 ? Vec3(1.f, 0.82f, 0.35f) : Vec3(1.f, 0.45f, 0.28f);
        mesh.quad(bolt.position - side, end - side, end + side, bolt.position + side, color, Vec3(0.f, 1.f, 0.f), 0.95f);
    }
    return mesh;
}

} // namespace yeager
