// SPDX-License-Identifier: GPL-3.0-or-later
#include "Aircraft.h"
#include "Campaign.h"
#include "Replay.h"
#include "Audio.h"
#include "Playtest.h"
#include "FlightFiles.h"
#include "FlightModel.h"
#include "HudFont.h"
#include "Install.h"
#include "LibArchive.h"
#include "Lzss.h"
#include "MissionScript.h"
#include "Scenario.h"
#include "Sha256.h"
#include "Skirmish.h"
#include "StickConfig.h"
#include "GamepadMap.h"
#include "Types.h"
#include "UserPaths.h"
#include "World.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

namespace
{

int g_failed = 0;

void check(bool condition, const char* text, int line)
{
    if (!condition)
    {
        std::cerr << "FAIL " << line << ": " << text << "\n";
        ++g_failed;
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

std::string hexOf(const std::string& text)
{
    std::array<std::uint8_t, 32> digest = yeager::Sha256::hash(reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    return yeager::Sha256::toHex(digest);
}

void testSha256()
{
    CHECK(hexOf("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(hexOf("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    yeager::Sha256 hasher;
    hasher.update(reinterpret_cast<const std::uint8_t*>("ab"), 2);
    hasher.update(reinterpret_cast<const std::uint8_t*>("c"), 1);
    CHECK(yeager::Sha256::toHex(hasher.finish()) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    std::string block(55, 'a');
    std::array<std::uint8_t, 32> once = yeager::Sha256::hash(reinterpret_cast<const std::uint8_t*>(block.data()), block.size());
    yeager::Sha256 split;
    split.update(reinterpret_cast<const std::uint8_t*>(block.data()), 40);
    split.update(reinterpret_cast<const std::uint8_t*>(block.data() + 40), 15);
    CHECK(split.finish() == once);
}

void testMath()
{
    yeager::Quat turn = yeager::Quat::fromAxisAngle(yeager::Vec3(0.f, 1.f, 0.f), yeager::kPi * 0.5f);
    yeager::Vec3 east = turn.rotate(yeager::Vec3(1.f, 0.f, 0.f));
    CHECK(std::fabs(east.x) < 1.0e-4f);
    CHECK(std::fabs(east.y) < 1.0e-4f);
    CHECK(std::fabs(east.z + 1.f) < 1.0e-4f);

    yeager::Mat4 view = yeager::Mat4::lookAt(yeager::Vec3(0.f, 0.f, 0.f), yeager::Vec3(10.f, 0.f, 0.f), yeager::Vec3(0.f, 1.f, 0.f));
    yeager::Vec3 ahead = view.transformPoint(yeager::Vec3(10.f, 0.f, 0.f));
    CHECK(std::fabs(ahead.x) < 1.0e-3f);
    CHECK(std::fabs(ahead.y) < 1.0e-3f);
    CHECK(std::fabs(ahead.z + 10.f) < 1.0e-3f);
}

void testLib()
{
    std::vector<yeager::LibFile> files(2);
    files[0].name = "A.TXT";
    files[0].bytes = {1, 2, 3, 4, 5};
    files[1].name = "B.BIN";
    files[1].bytes = {9, 8, 7};
    yeager::Result<std::vector<std::uint8_t>> image = yeager::writeLib(files);
    CHECK(image.ok());
    yeager::Result<yeager::LibArchive> archive = yeager::LibArchive::parse(image.value, "synthetic.lib");
    CHECK(archive.ok());
    CHECK(archive.value.entries().size() == 2);
    CHECK(archive.value.entries()[0].name == "A.TXT");
    CHECK(archive.value.entries()[0].size == 5);
    CHECK(archive.value.entries()[1].size == 3);
    CHECK(archive.value.read(archive.value.entries()[0]) == files[0].bytes);
    CHECK(archive.value.read(archive.value.entries()[1]) == files[1].bytes);

    std::vector<std::uint8_t> emptyImage = image.value;
    yeager::Result<std::vector<std::uint8_t>> noFiles = yeager::writeLib({});
    CHECK(noFiles.ok());
    yeager::Result<yeager::LibArchive> emptyArchive = yeager::LibArchive::parse(noFiles.value, "empty.lib");
    CHECK(emptyArchive.ok());
    CHECK(emptyArchive.value.entries().empty());

    std::vector<std::uint8_t> bad = image.value;
    bad[0] = 'X';
    CHECK(!yeager::LibArchive::parse(bad, "bad.lib").ok());

    std::vector<std::uint8_t> truncated{ 'E', 'A', 'L', 'I' };
    CHECK(!yeager::LibArchive::parse(truncated, "short.lib").ok());

    std::vector<std::uint8_t> narrow = image.value;
    narrow[7 + 13] = 2;
    CHECK(!yeager::LibArchive::parse(narrow, "narrow.lib").ok());

    yeager::LibFile sneaky;
    sneaky.name = "../NO.TXT";
    sneaky.bytes = {1};
    CHECK(!yeager::writeLib({sneaky}).ok());
    CHECK(!yeager::isSafeLibName("A/B"));
    CHECK(yeager::isSafeLibName("PLANE.DAT"));
    (void)emptyImage;
}

void testAircraftAndFlight()
{
    yeager::AircraftDef builtin = yeager::builtinArrow();
    std::filesystem::path json = std::filesystem::path(YEAGER_SOURCE_DIR) / "data" / "aircraft" / "arrow.json";
    yeager::Result<yeager::AircraftDef> loaded = yeager::loadAircraft(json);
    CHECK(loaded.ok());
    if (loaded.ok())
    {
        CHECK(loaded.value.name == "Arrow");
        CHECK(std::fabs(loaded.value.massKg - builtin.massKg) < 0.01f);
        CHECK(std::fabs(loaded.value.maxThrustN - 22000.f) < 0.01f);
        CHECK(loaded.value.stallAlphaRad > 0.2f);
    }

    yeager::FlightState state = yeager::makeStartState(builtin);
    yeager::PilotInput handsOff;
    float minAlt = state.position.y;
    float maxAlt = state.position.y;
    for (int i = 0; i < 120 * 20; ++i)
    {
        yeager::stepFlight(state, builtin, handsOff, 1.f / 120.f);
        minAlt = std::min(minAlt, state.position.y);
        maxAlt = std::max(maxAlt, state.position.y);
    }
    CHECK(std::isfinite(state.position.y));
    CHECK(std::isfinite(state.indicatedMps));
    CHECK(state.position.y > 40.f);
    CHECK(state.position.y < 4000.f);
    CHECK(state.indicatedMps > 50.f);
    CHECK(state.indicatedMps < 250.f);
    CHECK(maxAlt - minAlt < 2500.f);

    yeager::FlightState pulling = yeager::makeStartState(builtin);
    yeager::PilotInput back;
    back.pitch = 1.f;
    for (int i = 0; i < 120; ++i)
    {
        yeager::stepFlight(pulling, builtin, back, 1.f / 120.f);
    }
    CHECK(yeager::pitchDegrees(pulling) > 8.f);

    yeager::FlightState rolling = yeager::makeStartState(builtin);
    yeager::PilotInput right;
    right.roll = 1.f;
    for (int i = 0; i < 90; ++i)
    {
        yeager::stepFlight(rolling, builtin, right, 1.f / 120.f);
    }
    yeager::Vec3 up = rolling.orientation.rotate(yeager::Vec3(0.f, 1.f, 0.f));
    CHECK(up.z > 0.15f);

    yeager::FlightState grounded = yeager::makeStartState(builtin);
    grounded.position.y = 0.f;
    grounded.velocity = yeager::Vec3(0.f, -30.f, 0.f);
    yeager::stepFlight(grounded, builtin, handsOff, 1.f / 120.f);
    CHECK(grounded.onGround);
    CHECK(std::fabs(grounded.position.y - builtin.gearHeightM) < 0.02f);
    CHECK(grounded.velocity.y >= -0.01f);
}

void testInstallScanner()
{
    std::filesystem::path root = std::filesystem::temp_directory_path() / "open-yeager-fixture";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "nested");
    yeager::LibFile file;
    file.name = "NOTE.TXT";
    file.bytes = {'h', 'i'};
    yeager::Result<std::vector<std::uint8_t>> image = yeager::writeLib({file});
    CHECK(image.ok());
    {
        std::ofstream out(root / "nested" / "1a.lib", std::ios::binary);
        out.write(reinterpret_cast<const char*>(image.value.data()), static_cast<std::streamsize>(image.value.size()));
    }
    {
        std::ofstream exe(root / "nested" / "yeager.exe", std::ios::binary);
        std::string body = "not the original executable";
        exe.write(body.data(), static_cast<std::streamsize>(body.size()));
    }

    yeager::InstallReport report = yeager::scanInstall(root);
    CHECK(report.exePresent);
    CHECK(!report.exeHashMatches);
    CHECK(report.parsedArchives == 1);
    CHECK(report.totalEntries == 1);
    CHECK(!report.archives.empty());
    if (!report.archives.empty())
    {
        CHECK(report.archives[0].entryNames.size() == 1);
        CHECK(report.archives[0].entryNames[0] == "NOTE.TXT");
    }
    CHECK(report.missing.size() == 5);
    std::filesystem::remove_all(root);
}

int litPixels(const std::string& text)
{
    std::vector<yeager::GlyphQuad> quads;
    yeager::layoutGlyphQuads(text, 2.f, 2.f, 3.f, quads);
    const int width = 220;
    const int height = 40;
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width * height), 0);
    auto fill = [&pixels, width, height](float ax, float ay, float bx, float by, float cx, float cy)
    {
        int minX = static_cast<int>(std::floor(std::min(ax, std::min(bx, cx))));
        int maxX = static_cast<int>(std::ceil(std::max(ax, std::max(bx, cx))));
        int minY = static_cast<int>(std::floor(std::min(ay, std::min(by, cy))));
        int maxY = static_cast<int>(std::ceil(std::max(ay, std::max(by, cy))));
        for (int y = minY; y <= maxY; ++y)
        {
            for (int x = minX; x <= maxX; ++x)
            {
                if (x < 0 || y < 0 || x >= width || y >= height)
                {
                    continue;
                }
                float px = static_cast<float>(x) + 0.5f;
                float py = static_cast<float>(y) + 0.5f;
                float denom = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
                if (std::fabs(denom) < 1.0e-5f)
                {
                    continue;
                }
                float wa = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / denom;
                float wb = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / denom;
                float wc = 1.f - wa - wb;
                if (wa >= -0.01f && wb >= -0.01f && wc >= -0.01f)
                {
                    pixels[static_cast<std::size_t>(y * width + x)] = 1;
                }
            }
        }
    };
    for (const yeager::GlyphQuad& quad : quads)
    {
        fill(quad.x0, quad.y0, quad.x1, quad.y1, quad.x2, quad.y2);
        fill(quad.x0, quad.y0, quad.x2, quad.y2, quad.x3, quad.y3);
    }
    int count = 0;
    for (std::uint8_t pixel : pixels)
    {
        count += pixel;
    }
    return count;
}

std::vector<std::uint8_t> lzssLiterals(const std::vector<std::uint8_t>& raw)
{
    std::vector<std::uint8_t> out;
    out.push_back(static_cast<std::uint8_t>(raw.size() & 0xff));
    out.push_back(static_cast<std::uint8_t>((raw.size() >> 8) & 0xff));
    out.push_back(static_cast<std::uint8_t>((raw.size() >> 16) & 0xff));
    out.push_back(static_cast<std::uint8_t>((raw.size() >> 24) & 0xff));
    std::size_t at = 0;
    while (at < raw.size())
    {
        std::size_t count = std::min<std::size_t>(8, raw.size() - at);
        std::uint8_t flags = 0;
        for (std::size_t bit = 0; bit < count; ++bit)
        {
            flags = static_cast<std::uint8_t>(flags | (1u << bit));
        }
        out.push_back(flags);
        for (std::size_t bit = 0; bit < count; ++bit)
        {
            out.push_back(raw[at + bit]);
        }
        at += count;
    }
    return out;
}

void testFormatsAndFight()
{
    std::vector<std::uint8_t> hi = lzssLiterals({'H', 'i'});
    yeager::Result<std::vector<std::uint8_t>> text = yeager::lzssDecompress(hi);
    CHECK(text.ok());
    if (text.ok())
    {
        CHECK(text.value.size() == 2);
        CHECK(text.value[0] == 'H');
        CHECK(text.value[1] == 'i');
    }

    std::vector<std::uint8_t> spaces = {3, 0, 0, 0, 0x00, 0x00, 0x00};
    yeager::Result<std::vector<std::uint8_t>> gap = yeager::lzssDecompress(spaces);
    CHECK(gap.ok());
    if (gap.ok())
    {
        CHECK(gap.value.size() == 3);
        CHECK(gap.value[0] == 0x20 && gap.value[1] == 0x20 && gap.value[2] == 0x20);
    }

    std::vector<std::uint8_t> fmd(298, 0);
    fmd[0x08] = 144;
    fmd[0x09] = 1;
    fmd[0xBC] = 0x40;
    fmd[0xBD] = 0x1F;
    fmd[0xDE] = 8;
    fmd[0xCC] = 6;
    int ceiling = 30000 << 8;
    fmd[0x112] = static_cast<std::uint8_t>(ceiling & 0xff);
    fmd[0x113] = static_cast<std::uint8_t>((ceiling >> 8) & 0xff);
    fmd[0x114] = static_cast<std::uint8_t>((ceiling >> 16) & 0xff);
    fmd[0x115] = static_cast<std::uint8_t>((ceiling >> 24) & 0xff);
    std::vector<std::uint8_t> packed = lzssLiterals(fmd);
    yeager::LibFile member;
    member.name = "P51.FMD";
    member.bytes = packed;
    member.encoding = 1;
    yeager::Result<std::vector<std::uint8_t>> image = yeager::writeLib({member});
    CHECK(image.ok());
    yeager::Result<yeager::LibArchive> archive = yeager::LibArchive::parse(image.value, "2b.lib");
    CHECK(archive.ok());
    if (archive.ok())
    {
        const yeager::LibEntry* entry = archive.value.find("p51.fmd");
        CHECK(entry != nullptr);
        if (entry != nullptr)
        {
            yeager::Result<std::vector<std::uint8_t>> body = archive.value.readDecoded(*entry);
            CHECK(body.ok());
            if (body.ok())
            {
                yeager::Result<yeager::FlightCard> card = yeager::readFlightCard(body.value, {}, 0);
                CHECK(card.ok());
                if (card.ok())
                {
                    CHECK(card.value.grossWeightLb == 8000);
                    CHECK(card.value.ceilingFt == 30000);
                    CHECK(card.value.displayName == std::string("P-51D Mustang"));
                    CHECK(card.value.sandbox.massKg > 3000.f);
                    CHECK(card.value.sandbox.gLimit == 8.f);
                    CHECK(card.value.sandbox.stallSpeedMps > 40.f);
                }
            }
        }
    }

    yeager::AircraftDef mustang = yeager::sandboxFlyable(0);
    yeager::AircraftDef phantom = yeager::sandboxFlyable(4);
    CHECK(mustang.name == std::string("P-51D Mustang"));
    CHECK(phantom.name == std::string("F-4E Phantom II"));
    CHECK(phantom.massKg > mustang.massKg * 2.f);
    CHECK(yeager::sandboxFlyable(1).rollAuthority > mustang.rollAuthority);
    auto turned = [](const yeager::AircraftDef& craft) {
        yeager::FlightState state = yeager::makeStartState(craft);
        float h0 = yeager::headingDegrees(state);
        yeager::PilotInput roll;
        roll.roll = 1.f;
        roll.pitch = 0.25f;
        roll.throttleAbsolute = true;
        roll.throttle = 0.7f;
        for (int i = 0; i < 480; ++i)
        {
            yeager::stepFlight(state, craft, roll, 1.f / 60.f, 0.f);
        }
        float delta = std::fabs(yeager::headingDegrees(state) - h0);
        if (delta > 180.f)
        {
            delta = 360.f - delta;
        }
        return delta;
    };
    float mustangTurn = turned(mustang);
    float phantomTurn = turned(phantom);
    CHECK(mustangTurn > phantomTurn + 10.f);
    auto fuelLeft = [](const yeager::AircraftDef& craft) {
        yeager::FlightState state = yeager::makeStartState(craft);
        yeager::PilotInput full;
        full.throttleAbsolute = true;
        full.throttle = 1.f;
        for (int i = 0; i < 1800; ++i)
        {
            yeager::stepFlight(state, craft, full, 1.f / 60.f, 0.f);
        }
        return state.fuel;
    };
    CHECK(fuelLeft(phantom) < fuelLeft(mustang) - 0.01f);
    CHECK(phantom.fuelBurn > mustang.fuelBurn);
    auto opened = [](const yeager::AircraftDef& craft) {
        yeager::FlightState state = yeager::makeStartState(craft);
        yeager::PilotInput power;
        power.throttleRate = 0.5f;
        for (int i = 0; i < 120; ++i)
        {
            yeager::stepFlight(state, craft, power, 1.f / 60.f, 0.f);
        }
        return state.throttle;
    };
    CHECK(opened(mustang) > opened(phantom) + 0.2f);
    CHECK(phantom.spool < mustang.spool);
    auto highSpeed = [](const yeager::AircraftDef& craft) {
        yeager::FlightState state = yeager::makeStartState(craft);
        state.position.y = 4000.f;
        state.velocity = yeager::Vec3(140.f, 0.f, 0.f);
        state.throttle = 1.f;
        yeager::PilotInput full;
        full.throttleAbsolute = true;
        full.throttle = 1.f;
        for (int i = 0; i < 300; ++i)
        {
            yeager::stepFlight(state, craft, full, 1.f / 60.f, 0.f);
        }
        return state.indicatedMps;
    };
    CHECK(highSpeed(phantom) > highSpeed(mustang) + 5.f);
    CHECK(phantom.altitudeLapse > mustang.altitudeLapse);

    yeager::Skirmish paired = yeager::makeCustomFight(yeager::builtinArrow(), 0, 2);
    yeager::PilotInput bank;
    bank.roll = 1.f;
    bank.pitch = 0.15f;
    bank.throttleAbsolute = true;
    bank.throttle = 0.7f;
    bool wingman = false;
    for (const yeager::FormationSlot& slot : paired.formation)
    {
        if (slot.friendly)
        {
            wingman = true;
        }
    }
    CHECK(wingman);
    for (int i = 0; i < 25; ++i)
    {
        yeager::stepSkirmish(paired, bank, 1.f / 60.f);
    }
    bank.roll = 0.f;
    for (int i = 0; i < 180; ++i)
    {
        yeager::stepSkirmish(paired, bank, 1.f / 60.f);
    }
    float leadBank = yeager::bankDegrees(paired.player);
    float wingBank = yeager::bankDegrees(paired.formation[0].state);
    CHECK(leadBank > 15.f);
    CHECK(wingBank > 8.f);

    yeager::Skirmish element = yeager::makeCustomFight(yeager::builtinArrow(), 0, 3);
    element.player.position = yeager::Vec3(0.f, 800.f, 2500.f);
    element.player.velocity = yeager::Vec3(0.f, 0.f, 0.f);
    element.bandit.position = yeager::Vec3(0.f, 600.f, 0.f);
    element.bandit.velocity = yeager::Vec3(90.f, 0.f, 0.f);
    element.bandit.orientation = yeager::Quat::identity();
    int foe = -1;
    for (int i = 0; i < static_cast<int>(element.formation.size()); ++i)
    {
        if (!element.formation[static_cast<std::size_t>(i)].friendly)
        {
            foe = i;
        }
    }
    CHECK(foe >= 0);
    if (foe >= 0)
    {
        yeager::FormationSlot& wing = element.formation[static_cast<std::size_t>(foe)];
        wing.state.position = element.bandit.position + yeager::Vec3(-25.f, 0.f, 45.f);
        wing.state.velocity = element.bandit.velocity;
        wing.state.orientation = yeager::Quat::identity();
        wing.alive = true;
        wing.hp = 70.f;
        yeager::PilotInput hold;
        hold.throttleAbsolute = true;
        hold.throttle = 0.5f;
        for (int i = 0; i < 180; ++i)
        {
            yeager::stepSkirmish(element, hold, 1.f / 60.f);
        }
        yeager::Vec3 slot = element.bandit.position + element.bandit.orientation.rotate(yeager::Vec3(-25.f, 0.f, 45.f));
        float onWing = yeager::length(wing.state.position - slot);
        float toPlayer = yeager::length(wing.state.position - element.player.position);
        CHECK(onWing < 160.f);
        CHECK(onWing < toPlayer);
    }

    yeager::AircraftDef arrow = yeager::builtinArrow();
    yeager::Skirmish clean = yeager::makeRangeDrill(arrow);
    yeager::Skirmish holed = clean;
    holed.playerHp = 25.f;
    clean.banditAmmo = 0;
    holed.banditAmmo = 0;
    clean.bandit.position = yeager::Vec3(4000.f, 600.f, 0.f);
    holed.bandit.position = clean.bandit.position;
    yeager::PilotInput wide;
    wide.throttleAbsolute = true;
    wide.throttle = 1.f;
    for (int i = 0; i < 180; ++i)
    {
        yeager::stepSkirmish(clean, wide, 1.f / 60.f);
        yeager::stepSkirmish(holed, wide, 1.f / 60.f);
    }
    CHECK(yeager::length(holed.player.velocity) < yeager::length(clean.player.velocity) - 4.f);
    yeager::FlightState slow = yeager::makeStartState(mustang);
    slow.position.y = 400.f;
    slow.velocity = yeager::Vec3(30.f, 0.f, 0.f);
    slow.onGround = false;
    yeager::PilotInput hold;
    hold.throttleAbsolute = true;
    hold.throttle = 0.2f;
    yeager::stepFlight(slow, mustang, hold, 0.05f, 0.f);
    CHECK(slow.stalled);

    std::vector<std::uint8_t> catalog(164, 0);
    catalog[0] = 0;
    catalog[1] = 0;
    catalog[3] = 0;
    catalog[4] = 4;
    catalog[5] = 1;
    const char* title = "TEST SWEEP";
    for (int i = 0; title[i] != 0; ++i)
    {
        catalog[0x0F + i] = static_cast<std::uint8_t>(title[i]);
    }
    const char* module = "SWEEP.S";
    for (int i = 0; module[i] != 0; ++i)
    {
        catalog[0x2D + i] = static_cast<std::uint8_t>(module[i]);
    }
    yeager::Result<std::vector<yeager::ScenarioRecord>> records = yeager::readScenarioCatalog(catalog);
    CHECK(records.ok());
    if (records.ok())
    {
        CHECK(records.value.size() == 1);
        CHECK(records.value[0].title == "TEST SWEEP");
        CHECK(records.value[0].opponentClass == 4);
        CHECK(records.value[0].moduleName == "SWEEP.S");
    }

    std::vector<std::uint8_t> mission = {
        0x19, 0x63, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x95, 0x00, 0x02, 0x00,
        0x00, 0xE8, 0x03, 0x00, 0xD0, 0x07, 0x00, 0x00, 0x00, 0xFF, 0xFF};
    yeager::Result<yeager::MissionModule> parsed = yeager::readMissionModule(mission, "SWEEP.S");
    CHECK(parsed.ok());
    if (parsed.ok())
    {
        CHECK(parsed.value.playerAircraftSet);
        CHECK(parsed.value.playerAircraft == 0);
        CHECK(parsed.value.objects.size() == 1);
        if (!parsed.value.objects.empty())
        {
            CHECK(parsed.value.objects[0].hasPosition);
            CHECK(parsed.value.objects[0].classId == -1);
            CHECK(std::fabs(parsed.value.objects[0].xMeters - 1000.f * 0.3048f) < 0.2f);
        }
    }

    std::vector<std::uint8_t> withClass = mission;
    withClass.pop_back();
    withClass.pop_back();
    const unsigned char extraObject[] = {0x08, 0x00, 0x00, 0xD0, 0x07, 0x00, 0xD0, 0x07, 0x00, 0x00, 0x00, 0x1A, 0x00,
                                         0x00, 0x20, 0x1C, 0x00, 0x20, 0x1C, 0x00, 0x00, 0x00};
    withClass.insert(withClass.end(), extraObject, extraObject + sizeof(extraObject));
    withClass.push_back(0xFF);
    withClass.push_back(0xFF);
    yeager::Result<yeager::MissionModule> classed = yeager::readMissionModule(withClass, "SWEEP.S");
    CHECK(classed.ok());
    if (classed.ok())
    {
        CHECK(classed.value.objects.size() == 3);
        CHECK(classed.value.objects[1].classId == 8);
        CHECK(classed.value.objects[1].hasPosition);
        CHECK(classed.value.objects[2].classId == -1);
    }

    yeager::MissionObject scenery;
    scenery.classId = 26;
    scenery.hasPosition = true;
    scenery.xMeters = 900.f;
    scenery.yMeters = 400.f;
    scenery.zMeters = 0.f;
    yeager::MissionObject wing;
    wing.classId = 8;
    wing.hasPosition = true;
    wing.xMeters = 700.f;
    wing.yMeters = 400.f;
    wing.zMeters = 80.f;
    yeager::MissionObject onBandit;
    onBandit.classId = 9;
    onBandit.hasPosition = true;
    onBandit.xMeters = 620.f;
    onBandit.yMeters = 400.f;
    onBandit.zMeters = 60.f;
    yeager::MissionObject third;
    third.classId = 10;
    third.hasPosition = true;
    third.xMeters = 1100.f;
    third.yMeters = 400.f;
    third.zMeters = 0.f;
    yeager::MissionObject fourth;
    fourth.classId = 11;
    fourth.hasPosition = true;
    fourth.xMeters = 1400.f;
    fourth.yMeters = 400.f;
    fourth.zMeters = 0.f;
    yeager::Skirmish formed = yeager::makeRangeDrill(yeager::builtinArrow());
    int added = yeager::placeClassAircraft(
        formed,
        {scenery, wing, onBandit, third, fourth},
        yeager::Vec3(-180.f, 480.f, 0.f),
        yeager::Vec3(620.f, 520.f, 60.f));
    CHECK(added == 2);
    CHECK(formed.formation.size() == 2);
    CHECK(!formed.formation[0].friendly);
    CHECK(!formed.formation[1].friendly);

    yeager::MissionObject truck;
    truck.posKind = 1;
    truck.hasPosition = true;
    truck.hitPoints = 12;
    truck.classId = -1;
    truck.xMeters = 400.f;
    truck.yMeters = 0.f;
    truck.zMeters = 30.f;
    yeager::MissionObject flyer;
    flyer.posKind = 1;
    flyer.hasPosition = true;
    flyer.hitPoints = 20;
    flyer.classId = 8;
    flyer.xMeters = 500.f;
    flyer.zMeters = 0.f;
    yeager::MissionObject bare;
    bare.posKind = 1;
    bare.hasPosition = true;
    bare.hitPoints = -1;
    bare.classId = -1;
    bare.xMeters = 550.f;
    bare.zMeters = 0.f;
    yeager::Skirmish pads = yeager::makeRangeDrill(yeager::builtinArrow());
    int grounds = yeager::placeGroundTargets(
        pads, {truck, flyer, bare}, yeager::Vec3(-180.f, 480.f, 0.f), yeager::Vec3(620.f, 520.f, 60.f));
    CHECK(grounds == 1);
    CHECK(pads.formation.size() == 1);
    CHECK(pads.formation[0].planted);
    yeager::Vec3 stayed = pads.formation[0].state.position;
    yeager::PilotInput coast;
    coast.throttleAbsolute = true;
    coast.throttle = 0.4f;
    yeager::stepSkirmish(pads, coast, 0.2f);
    CHECK(std::fabs(pads.formation[0].state.position.x - stayed.x) < 0.01f);
    CHECK(std::fabs(pads.formation[0].state.position.z - stayed.z) < 0.01f);

    yeager::Skirmish gunnery = yeager::makeRangeDrill(yeager::builtinArrow());
    yeager::FormationSlot pad;
    pad.planted = true;
    pad.hp = 40.f;
    pad.alive = true;
    pad.state.position = gunnery.player.position + yeager::Vec3(20.f, 0.f, 0.f);
    pad.start = pad.state;
    gunnery.formation.push_back(pad);
    float padHp = gunnery.formation[0].hp;
    yeager::PilotInput blast;
    blast.fire = true;
    blast.throttleAbsolute = true;
    blast.throttle = 0.4f;
    yeager::stepSkirmish(gunnery, blast, 0.02f);
    CHECK(gunnery.formation[0].hp < padHp);

    yeager::Skirmish fight = yeager::makeRangeDrill(yeager::builtinArrow());
    fight.player.position = yeager::Vec3(0.f, 400.f, 0.f);
    fight.player.orientation = yeager::Quat::identity();
    fight.player.velocity = yeager::Vec3(80.f, 0.f, 0.f);
    fight.bandit.position = yeager::Vec3(24.f, 400.f, 0.f);
    float before = fight.banditHp;
    yeager::PilotInput shooting;
    shooting.fire = true;
    yeager::stepSkirmish(fight, shooting, 0.02f);
    CHECK(fight.banditHp < before);

    yeager::Skirmish turning = yeager::makeRangeDrill(yeager::builtinArrow());
    turning.bandit.position = yeager::Vec3(0.f, 500.f, 0.f);
    turning.bandit.orientation = yeager::Quat::identity();
    turning.player.position = yeager::Vec3(0.f, 500.f, 400.f);
    yeager::PilotInput idle;
    for (int i = 0; i < 8; ++i)
    {
        yeager::stepSkirmish(turning, idle, 0.1f);
    }
    yeager::Vec3 nose = turning.bandit.orientation.rotate(yeager::Vec3(1.f, 0.f, 0.f));
    CHECK(nose.z > 0.1f);

    yeager::StickFile sticks = yeager::builtinStickFile();
    yeager::StickProfile extreme = yeager::profileForDevice(sticks, "Logitech Extreme 3D Pro");
    CHECK(extreme.name == "Logitech Extreme 3D Pro");
    CHECK(extreme.roll.index == 0);
    CHECK(extreme.pitch.index == 1);
    CHECK(extreme.yaw.index == 2);
    CHECK(extreme.throttle.index == 3);
    CHECK(extreme.throttle.invert);
    CHECK(extreme.buttonFire == 0);
    yeager::StickProfile t16000 = yeager::profileForDevice(sticks, "Thrustmaster T.16000M");
    CHECK(t16000.throttle.invert);
    CHECK(t16000.yaw.index == 2);
    yeager::StickProfile unknown = yeager::profileForDevice(sticks, "Some Other Pad");
    CHECK(unknown.name == "Default");
    CHECK(std::fabs(yeager::shapeCenteredAxis(0.02f, extreme.roll)) < 0.001f);
    CHECK(std::fabs(yeager::shapeCenteredAxis(1.f, extreme.roll) - 1.f) < 0.02f);
    CHECK(yeager::shapeThrottleAxis(-1.f, extreme.throttle) > 0.95f);
    CHECK(yeager::shapeThrottleAxis(1.f, extreme.throttle) < 0.02f);

    std::filesystem::path cfg = std::filesystem::temp_directory_path() / "open-yeager-stick.cfg";
    std::string saveError;
    extreme.roll.deadzone = 0.12f;
    yeager::StickFile saved;
    saved.profiles.push_back(extreme);
    CHECK(yeager::saveStickFile(cfg, saved, saveError));
    yeager::Result<yeager::StickFile> loaded = yeager::loadStickFile(cfg);
    CHECK(loaded.ok());
    if (loaded.ok())
    {
        CHECK(std::fabs(loaded.value.profiles[0].roll.deadzone - 0.12f) < 0.001f);
        CHECK(loaded.value.profiles[0].throttle.invert);
    }
    yeager::StickFile broken;
    yeager::StickProfile unbound;
    unbound.name = "Default";
    unbound.matches.push_back("*");
    unbound.roll.index = -1;
    unbound.pitch.index = -1;
    unbound.yaw.index = -1;
    unbound.throttle.index = -1;
    broken.profiles.push_back(unbound);
    CHECK(yeager::repairStickFile(broken));
    CHECK(broken.profiles[0].roll.index == 0);
    CHECK(broken.profiles[0].pitch.index == 1);
    std::filesystem::remove(cfg);

    yeager::FlightState powered = yeager::makeStartState(yeager::builtinArrow());
    powered.throttle = 0.2f;
    yeager::PilotInput lever;
    lever.throttleAbsolute = true;
    lever.throttle = 0.85f;
    yeager::stepFlight(powered, yeager::builtinArrow(), lever, 0.05f);
    CHECK(std::fabs(powered.throttle - 0.85f) < 0.001f);

    yeager::Mesh field = yeager::makeModernWorld();
    int waterVerts = 0;
    for (const yeager::Vertex& vertex : field.vertices)
    {
        if (vertex.b > vertex.r + 0.12f && vertex.b > 0.3f && vertex.py < 200.f)
        {
            ++waterVerts;
        }
    }
    CHECK(waterVerts > 40);
    int paintVerts = 0;
    for (const yeager::Vertex& vertex : field.vertices)
    {
        if (vertex.r > 0.85f && vertex.g > 0.82f && vertex.b > 0.65f && vertex.py > 0.28f && vertex.py < 0.4f &&
            vertex.px > -130.f && vertex.px < 1760.f && std::fabs(vertex.pz) < 26.f)
        {
            ++paintVerts;
        }
    }
    CHECK(paintVerts > 80);
    yeager::Mesh noonLights = yeager::makeRunwayLights(12.f);
    yeager::Mesh nightLights = yeager::makeRunwayLights(22.f);
    CHECK(noonLights.vertices.empty());
    CHECK(nightLights.vertices.size() > 200);
    int leafVerts = 0;
    int crownVerts = 0;
    for (const yeager::Vertex& vertex : field.vertices)
    {
        if (vertex.g > vertex.r + 0.12f && vertex.g > 0.28f && vertex.py > 4.f && vertex.py < 18.f)
        {
            ++leafVerts;
        }
        if (vertex.g > 0.40f && vertex.r < 0.28f && vertex.py > 8.f)
        {
            ++crownVerts;
        }
    }
    CHECK(leafVerts > 400);
    CHECK(crownVerts > 80);
    int ridgeVerts = 0;
    int doorVerts = 0;
    int hangarGlass = 0;
    for (const yeager::Vertex& vertex : field.vertices)
    {
        if (vertex.py > 14.6f && vertex.px > 55.f && vertex.px < 165.f && vertex.pz < -90.f && vertex.pz > -115.f &&
            vertex.r > 0.40f && vertex.g < 0.32f)
        {
            ++ridgeVerts;
        }
        if (vertex.r > 0.30f && vertex.r < 0.38f && vertex.g > 0.27f && vertex.g < 0.35f && vertex.py > 1.f &&
            vertex.py < 7.f && vertex.px > 90.f && vertex.px < 130.f && vertex.pz > -72.f && vertex.pz < -68.f)
        {
            ++doorVerts;
        }
        if (vertex.b > vertex.r + 0.08f && vertex.b > 0.40f && vertex.py > 4.f && vertex.py < 8.f && vertex.px > 60.f &&
            vertex.px < 160.f && vertex.pz < -68.f && vertex.pz > -132.f)
        {
            ++hangarGlass;
        }
    }
    CHECK(ridgeVerts > 4);
    CHECK(doorVerts > 8);
    CHECK(hangarGlass > 16);
    yeager::Mesh classicField = yeager::makeScenery();
    int classicRidge = 0;
    for (const yeager::Vertex& vertex : classicField.vertices)
    {
        if (vertex.py > 12.f && vertex.px > 55.f && vertex.px < 165.f && vertex.pz < -60.f)
        {
            ++classicRidge;
        }
    }
    CHECK(classicRidge == 0);
    CHECK(std::fabs(yeager::terrainHeight(0.f, 0.f)) < 0.01f);
    yeager::Vec3 noon = yeager::sunShadowOffset(yeager::Vec3(0.f, 1.f, 0.f), 200.f);
    yeager::Vec3 lowSun = yeager::sunShadowOffset(yeager::normalize(yeager::Vec3(0.85f, 0.28f, 0.1f)), 120.f);
    yeager::Vec3 night = yeager::sunShadowOffset(yeager::Vec3(0.2f, -0.4f, 0.1f), 120.f);
    CHECK(yeager::length(noon) < 1.f);
    CHECK(yeager::length(lowSun) > 40.f);
    CHECK(yeager::length(night) < 0.01f);
    yeager::Vec3 calm = yeager::cameraBuffet(1.f, false, 0.3f, true, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f));
    float peak = 0.f;
    float stallPeak = 0.f;
    for (int i = 0; i < 40; ++i)
    {
        float t = static_cast<float>(i) * 0.04f;
        peak = std::max(peak, yeager::length(yeager::cameraBuffet(5.f, false, t, false, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f))));
        stallPeak = std::max(stallPeak, yeager::length(yeager::cameraBuffet(1.f, true, t, true, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f))));
    }
    CHECK(yeager::length(calm) < 0.001f);
    CHECK(peak > 0.08f);
    CHECK(stallPeak > 0.02f);
    CHECK(std::fabs(yeager::terrainHeight(3500.f, 2400.f)) > 1.f);
    CHECK(yeager::skyZenithColor(12.f).y > yeager::skyZenithColor(0.f).y);
    CHECK(yeager::sunDirection(12.f).y > 0.5f);
    CHECK(yeager::sunDirection(0.f).y < 0.f);
    yeager::Mesh daySky = yeager::makeSkyDome(12.f, yeager::Vec3(0.f, 200.f, 0.f));
    yeager::Mesh nightSky = yeager::makeSkyDome(0.f, yeager::Vec3(0.f, 200.f, 0.f));
    yeager::Mesh dayClouds = yeager::makeClouds(12.f, 0.f);
    yeager::Mesh nightClouds = yeager::makeClouds(0.f, 0.f);
    CHECK(dayClouds.vertices.size() > 4000);
    CHECK(nightClouds.vertices.size() == dayClouds.vertices.size());
    int roundPuffs = 0;
    float dayCloudLit = 0.f;
    float nightCloudLit = 0.f;
    for (const yeager::Vertex& vertex : dayClouds.vertices)
    {
        if (vertex.a > 0.04f && vertex.a < 0.70f)
        {
            ++roundPuffs;
        }
        dayCloudLit += vertex.r + vertex.g + vertex.b;
    }
    for (const yeager::Vertex& vertex : nightClouds.vertices)
    {
        nightCloudLit += vertex.r + vertex.g + vertex.b;
    }
    CHECK(roundPuffs > 3000);
    CHECK(dayCloudLit > nightCloudLit * 1.4f);
    yeager::Mesh panel = yeager::makeCockpit(yeager::Era::Vietnam);
    CHECK(daySky.vertices.size() > nightSky.vertices.size() + 40);
    int glareVerts = 0;
    int discVerts = 0;
    for (const yeager::Vertex& vertex : daySky.vertices)
    {
        if (vertex.a < 0.5f && vertex.r > 0.7f)
        {
            ++glareVerts;
        }
        if (vertex.a > 0.95f && vertex.r > 0.95f && vertex.g > 0.9f)
        {
            ++discVerts;
        }
    }
    CHECK(glareVerts > 20);
    CHECK(discVerts > 20);
    CHECK(panel.vertices.size() > 30);

    yeager::Skirmish hit = yeager::makeRangeDrill(yeager::builtinArrow());
    int ammoBefore = hit.playerAmmo;
    hit.player.position = yeager::Vec3(0.f, 400.f, 0.f);
    hit.player.orientation = yeager::Quat::identity();
    hit.player.velocity = yeager::Vec3(80.f, 0.f, 0.f);
    hit.bandit.position = yeager::Vec3(24.f, 400.f, 0.f);
    yeager::PilotInput guns;
    guns.fire = true;
    yeager::stepSkirmish(hit, guns, 0.02f);
    CHECK(hit.playerAmmo == ammoBefore - 1);
    CHECK(!hit.effects.empty());
    yeager::Mesh hitFx = yeager::effectMesh(hit, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f));
    float smokeAlpha = 1.f;
    int smokeVerts = 0;
    for (const yeager::Vertex& vertex : hitFx.vertices)
    {
        if (vertex.r > 0.4f && vertex.r < 0.5f && std::fabs(vertex.r - vertex.g) < 0.02f)
        {
            smokeAlpha = std::min(smokeAlpha, vertex.a);
            ++smokeVerts;
        }
    }
    CHECK(smokeVerts >= 6);
    CHECK(smokeAlpha < 0.36f);
    yeager::Mesh glowSmoke = yeager::effectMesh(hit, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), true);
    CHECK(glowSmoke.vertices.size() > hitFx.vertices.size() + 40);
    int smokeDisc = 0;
    float glowSmokeAlpha = 1.f;
    for (const yeager::Vertex& vertex : glowSmoke.vertices)
    {
        if (vertex.r > 0.35f && vertex.r < 0.65f && std::fabs(vertex.r - vertex.g) < 0.03f && vertex.a < 0.32f)
        {
            glowSmokeAlpha = std::min(glowSmokeAlpha, vertex.a);
            ++smokeDisc;
        }
    }
    CHECK(smokeDisc > 40);
    CHECK(glowSmokeAlpha < 0.32f);
    int sparks = 0;
    for (const yeager::Fx& fx : hit.effects)
    {
        if (fx.kind == 0)
        {
            ++sparks;
        }
    }
    CHECK(sparks >= 8);
    CHECK(glowSmoke.vertices.size() > hitFx.vertices.size() + 400);
    int sparkCore = 0;
    for (const yeager::Vertex& vertex : glowSmoke.vertices)
    {
        if (vertex.a > 0.70f && vertex.r > 0.95f && vertex.g > 0.90f && vertex.b > 0.55f && vertex.b < 0.80f)
        {
            ++sparkCore;
        }
    }
    CHECK(sparkCore > 20);

    yeager::Skirmish glowFight = yeager::makeRangeDrill(yeager::builtinArrow());
    glowFight.player.position = yeager::Vec3(0.f, 400.f, 0.f);
    glowFight.player.orientation = yeager::Quat::identity();
    glowFight.player.velocity = yeager::Vec3(80.f, 0.f, 0.f);
    glowFight.bandit.position = yeager::Vec3(420.f, 400.f, 90.f);
    yeager::PilotInput glowGuns;
    glowGuns.fire = true;
    yeager::stepSkirmish(glowFight, glowGuns, 0.02f);
    CHECK(!glowFight.bolts.empty());
    int muzzle = 0;
    for (const yeager::Fx& fx : glowFight.effects)
    {
        if (fx.kind == 7)
        {
            ++muzzle;
        }
    }
    CHECK(muzzle == 2);
    yeager::Mesh plainFlash = yeager::effectMesh(glowFight, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), false);
    yeager::Mesh glowFlash = yeager::effectMesh(glowFight, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), true);
    CHECK(glowFlash.vertices.size() > plainFlash.vertices.size() + 40);
    int flashCore = 0;
    for (const yeager::Vertex& vertex : glowFlash.vertices)
    {
        if (vertex.a > 0.60f && vertex.r > 0.95f && vertex.g > 0.90f)
        {
            ++flashCore;
        }
    }
    CHECK(flashCore > 20);
    yeager::Mesh plainBolts = yeager::boltMesh(glowFight, false);
    yeager::Mesh glowBolts = yeager::boltMesh(glowFight, true);
    CHECK(plainBolts.vertices.size() >= 6);
    CHECK(glowBolts.vertices.size() > plainBolts.vertices.size() * 2);
    float glowMinAlpha = 1.f;
    for (const yeager::Vertex& vertex : glowBolts.vertices)
    {
        glowMinAlpha = std::min(glowMinAlpha, vertex.a);
    }
    CHECK(glowMinAlpha < 0.55f);
    CHECK(glowMinAlpha > 0.2f);

    yeager::Skirmish burning = yeager::makeRangeDrill(yeager::builtinArrow());
    burning.player.position = yeager::Vec3(0.f, 400.f, 0.f);
    burning.player.orientation = yeager::Quat::identity();
    burning.bandit.position = yeager::Vec3(80.f, 400.f, 0.f);
    burning.banditHp = 50.f;
    yeager::PilotInput burnCoast;
    yeager::stepSkirmish(burning, burnCoast, 0.02f);
    int flames = 0;
    for (const yeager::Fx& fx : burning.effects)
    {
        if (fx.kind == 2)
        {
            ++flames;
        }
    }
    CHECK(flames >= 1);
    yeager::Mesh plainFlame = yeager::effectMesh(burning, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), false);
    yeager::Mesh glowFlame = yeager::effectMesh(burning, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), true);
    CHECK(glowFlame.vertices.size() > plainFlame.vertices.size() + 40);
    int flameCore = 0;
    for (const yeager::Vertex& vertex : glowFlame.vertices)
    {
        if (vertex.a > 0.55f && vertex.r > 0.95f && vertex.g > 0.85f)
        {
            ++flameCore;
        }
    }
    CHECK(flameCore > 20);

    yeager::Skirmish boom = yeager::makeRangeDrill(yeager::builtinArrow());
    boom.player.position = yeager::Vec3(0.f, 400.f, 0.f);
    boom.player.orientation = yeager::Quat::identity();
    boom.player.velocity = yeager::Vec3(80.f, 0.f, 0.f);
    boom.bandit.position = yeager::Vec3(24.f, 400.f, 0.f);
    boom.banditHp = 1.f;
    yeager::PilotInput killShot;
    killShot.fire = true;
    yeager::stepSkirmish(boom, killShot, 0.02f);
    CHECK(boom.banditHp <= 0.f);
    bool sawBlast = false;
    for (const yeager::Fx& fx : boom.effects)
    {
        if (fx.kind == 4)
        {
            sawBlast = true;
        }
    }
    CHECK(sawBlast);
    yeager::Mesh plainFx = yeager::effectMesh(boom, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), false);
    yeager::Mesh glowFx = yeager::effectMesh(boom, yeager::Vec3(0.f, 0.f, 1.f), yeager::Vec3(0.f, 1.f, 0.f), true);
    CHECK(glowFx.vertices.size() > plainFx.vertices.size() + 80);
    int hotCore = 0;
    int halo = 0;
    for (const yeager::Vertex& vertex : glowFx.vertices)
    {
        if (vertex.a > 0.7f && vertex.r > 0.95f && vertex.g > 0.85f)
        {
            ++hotCore;
        }
        if (vertex.a < 0.4f && vertex.r > 0.9f && vertex.g < 0.5f)
        {
            ++halo;
        }
    }
    CHECK(hotCore > 20);
    CHECK(halo > 20);
}

void testGamepadDefaults()
{
    yeager::GamepadFlightSample back;
    back.leftY = 1.f;
    yeager::GamepadFlight noseUp = yeager::flightFromGamepad(back);
    CHECK(noseUp.pitch > 0.f);
    CHECK(noseUp.roll == 0.f);

    yeager::GamepadFlightSample forward;
    forward.leftY = -1.f;
    forward.leftX = 0.4f;
    yeager::GamepadFlight noseDown = yeager::flightFromGamepad(forward);
    CHECK(noseDown.pitch < 0.f);
    CHECK(std::fabs(noseDown.roll - 0.4f) < 0.001f);

    yeager::GamepadFlightSample power;
    power.rightTrigger = 1.f;
    power.leftTrigger = 0.25f;
    power.rightBumper = true;
    yeager::GamepadFlight throttled = yeager::flightFromGamepad(power);
    CHECK(std::fabs(throttled.throttleRate - 0.75f) < 0.001f);
    CHECK(std::fabs(throttled.yaw - 1.f) < 0.001f);

    yeager::GamepadFlightSample leftRudder;
    leftRudder.leftBumper = true;
    leftRudder.rightX = -0.2f;
    yeager::GamepadFlight yawed = yeager::flightFromGamepad(leftRudder);
    CHECK(std::fabs(yawed.yaw + 1.f) < 0.001f);
}

void testAppConfig()
{
    yeager::UserPaths paths = yeager::userPaths();
    CHECK(paths.configFile.filename() == "open-yeager.cfg");
    CHECK(paths.logFile.filename() == "open-yeager.log");
    CHECK(paths.stickFile.filename() == "stick.cfg");
    CHECK(paths.campaignFile.filename() == "campaign.txt");
    CHECK(paths.directory.filename() == "OpenYeager" || paths.directory.filename() == "openyeager");

    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "open-yeager-cfg-test";
    std::filesystem::remove_all(dir);
    const std::filesystem::path cfg = dir / "open-yeager.cfg";
    yeager::AppConfig written;
    written.sawDataKey = true;
    written.dataDir = "C:\\Games\\Yeager\\DOS v1.0";
    written.invertPitchGamepad = true;
    std::string error;
    CHECK(yeager::saveAppConfig(cfg, written, error));
    yeager::AppConfig loaded;
    CHECK(yeager::loadAppConfig(cfg, loaded, error));
    CHECK(loaded.sawDataKey);
    CHECK(loaded.dataDir == written.dataDir);
    CHECK(!loaded.invertPitchKeyboard);
    CHECK(loaded.invertPitchGamepad);
    CHECK(!loaded.invertPitchStick);

    const std::filesystem::path scores = dir / "campaign.txt";
    yeager::CampaignTally empty;
    CHECK(yeager::loadCampaign(scores, empty, error));
    CHECK(empty.wins == 0 && empty.points == 0);
    CHECK(yeager::fightScore(true, 80.4f) == 180);
    CHECK(yeager::fightScore(false, 10.f) == 0);
    yeager::CampaignTally tally;
    CHECK(yeager::noteOutcome(tally, true, 80.f) == 180);
    CHECK(yeager::noteOutcome(tally, false, 0.f) == 0);
    CHECK(tally.wins == 1 && tally.losses == 1 && tally.points == 180);
    CHECK(yeager::saveCampaign(scores, tally, error));
    yeager::CampaignTally again;
    CHECK(yeager::loadCampaign(scores, again, error));
    CHECK(again.wins == 1 && again.losses == 1 && again.points == 180);

    yeager::ReplayTape tape;
    yeager::ReplayFrame first;
    first.player.position = yeager::Vec3(0.f, 20.f, 0.f);
    first.player.shown = true;
    first.bandit.position = yeager::Vec3(80.f, 20.f, 0.f);
    first.bandit.shown = true;
    tape.capture(0.f, first);
    tape.capture(0.05f, first);
    CHECK(tape.size() == 1);
    yeager::ReplayFrame second = first;
    second.player.position = yeager::Vec3(40.f, 20.f, 0.f);
    tape.capture(0.1f, second);
    CHECK(tape.size() == 2);
    yeager::ReplayFrame shown;
    CHECK(tape.at(0.1f, shown));
    CHECK(std::fabs(shown.player.position.x - 40.f) < 0.01f);
    CHECK(!tape.at(1.f, shown));
    for (int i = 0; i < yeager::ReplayTape::kMaxFrames + 5; ++i)
    {
        yeager::ReplayFrame extra = first;
        extra.player.position = yeager::Vec3(static_cast<float>(i), 20.f, 0.f);
        tape.capture(1.f + static_cast<float>(i) * 0.11f, extra);
    }
    CHECK(tape.size() == yeager::ReplayTape::kMaxFrames);
    CHECK(tape.beginTime() > 0.f);

    std::ofstream global(cfg, std::ios::binary | std::ios::trunc);
    global << "invert_pitch=1\n";
    global.close();
    CHECK(yeager::loadAppConfig(cfg, loaded, error));
    CHECK(loaded.invertPitchKeyboard && loaded.invertPitchGamepad && loaded.invertPitchStick);

    std::ofstream extra(cfg, std::ios::binary | std::ios::trunc);
    extra << "# comment\n\ndata=\n";
    extra.close();
    CHECK(yeager::loadAppConfig(cfg, loaded, error));
    CHECK(loaded.sawDataKey);
    CHECK(loaded.dataDir.empty());

    CHECK(!yeager::loadAppConfig(dir / "missing.cfg", loaded, error));
    std::filesystem::remove_all(dir);
}

void testSynth()
{
    yeager::Synth synth;
    yeager::AudioFrame quiet;
    quiet.throttle = 0.05f;
    quiet.airspeedMps = 20.f;
    yeager::AudioFrame loud = quiet;
    loud.throttle = 1.f;
    loud.airspeedMps = 160.f;
    float quietBuf[256];
    float loudBuf[256];
    synth.mix(quietBuf, 256, quiet);
    yeager::Synth other;
    other.mix(loudBuf, 256, loud);
    float quietEnergy = 0.f;
    float loudEnergy = 0.f;
    for (int i = 0; i < 256; ++i)
    {
        quietEnergy += std::fabs(quietBuf[i]);
        loudEnergy += std::fabs(loudBuf[i]);
    }
    CHECK(loudEnergy > quietEnergy);
    yeager::AudioFrame muted = loud;
    muted.muted = true;
    float muteBuf[64];
    synth.mix(muteBuf, 64, muted);
    float muteEnergy = 0.f;
    for (float sample : muteBuf)
    {
        muteEnergy += std::fabs(sample);
    }
    CHECK(muteEnergy < 0.001f);

    yeager::Synth cruiseSynth;
    yeager::Synth burnSynth;
    yeager::AudioFrame cruise;
    cruise.era = 2;
    cruise.throttle = 0.70f;
    cruise.airspeedMps = 180.f;
    yeager::AudioFrame burn = cruise;
    burn.throttle = 0.96f;
    float cruiseBuf[2048];
    float burnBuf[2048];
    for (int block = 0; block < 8; ++block)
    {
        cruiseSynth.mix(cruiseBuf, 2048, cruise);
        burnSynth.mix(burnBuf, 2048, burn);
    }
    float cruiseEnergy = 0.f;
    float burnEnergy = 0.f;
    for (int i = 0; i < 2048; ++i)
    {
        cruiseEnergy += std::fabs(cruiseBuf[i]);
        burnEnergy += std::fabs(burnBuf[i]);
    }
    CHECK(burnEnergy > cruiseEnergy * 1.15f);
    CHECK(burnSynth.engineEnergy(burn) > cruiseSynth.engineEnergy(cruise));

    yeager::Synth mgIdleSynth;
    yeager::Synth mgFireSynth;
    yeager::Synth cannonIdleSynth;
    yeager::Synth cannonFireSynth;
    yeager::AudioFrame mgIdle;
    mgIdle.era = 0;
    mgIdle.throttle = 0.4f;
    yeager::AudioFrame mgFire = mgIdle;
    mgFire.trigger = true;
    yeager::AudioFrame cannonIdle = mgIdle;
    cannonIdle.era = 2;
    yeager::AudioFrame cannonFire = cannonIdle;
    cannonFire.trigger = true;
    float mgIdleBuf[4096];
    float mgFireBuf[4096];
    float cannonIdleBuf[4096];
    float cannonFireBuf[4096];
    mgIdleSynth.mix(mgIdleBuf, 4096, mgIdle);
    mgFireSynth.mix(mgFireBuf, 4096, mgFire);
    cannonIdleSynth.mix(cannonIdleBuf, 4096, cannonIdle);
    cannonFireSynth.mix(cannonFireBuf, 4096, cannonFire);
    float mgIdlePeak = 0.f;
    float mgFirePeak = 0.f;
    float cannonIdleEnergy = 0.f;
    float cannonFireEnergy = 0.f;
    float differ = 0.f;
    for (int i = 0; i < 4096; ++i)
    {
        mgIdlePeak = std::max(mgIdlePeak, std::fabs(mgIdleBuf[i]));
        mgFirePeak = std::max(mgFirePeak, std::fabs(mgFireBuf[i]));
        cannonIdleEnergy += std::fabs(cannonIdleBuf[i]);
        cannonFireEnergy += std::fabs(cannonFireBuf[i]);
        differ += std::fabs(mgFireBuf[i] - cannonFireBuf[i]);
    }
    CHECK(mgFirePeak > mgIdlePeak * 1.4f);
    CHECK(cannonFireEnergy > cannonIdleEnergy + 4.f);
    CHECK(differ > 20.f);
}

void testLiveGauges()
{
    yeager::FlightState slow = yeager::makeStartState(yeager::builtinArrow());
    slow.indicatedMps = 40.f;
    slow.position.y = 200.f;
    slow.fuel = 0.9f;
    yeager::FlightState fast = slow;
    fast.indicatedMps = 180.f;
    fast.position.y = 4000.f;
    fast.velocity.y = 25.f;
    fast.throttle = 0.9f;
    fast.fuel = 0.1f;
    fast.gLoad = 6.f;
    yeager::Mesh ww2 = yeager::makeGaugeOverlay(yeager::Era::WorldWarII, slow, 200, 200);
    yeager::Mesh moved = yeager::makeGaugeOverlay(yeager::Era::WorldWarII, fast, 20, 200);
    yeager::Mesh jet = yeager::makeGaugeOverlay(yeager::Era::Vietnam, fast, 20, 200);
    CHECK(ww2.vertices.size() > 200);
    CHECK(moved.vertices.size() == ww2.vertices.size());
    float motion = 0.f;
    for (std::size_t i = 0; i < ww2.vertices.size(); ++i)
    {
        motion += std::fabs(ww2.vertices[i].px - moved.vertices[i].px);
        motion += std::fabs(ww2.vertices[i].py - moved.vertices[i].py);
    }
    CHECK(motion > 1.f);
    bool cream = false;
    bool green = false;
    for (const yeager::Vertex& vertex : ww2.vertices)
    {
        if (vertex.r > 0.75f && vertex.g > 0.7f && vertex.b > 0.45f && vertex.b < 0.8f)
        {
            cream = true;
        }
    }
    for (const yeager::Vertex& vertex : jet.vertices)
    {
        if (vertex.g > 0.8f && vertex.r < 0.6f)
        {
            green = true;
        }
    }
    CHECK(cream);
    CHECK(green);
    yeager::Mesh needles = yeager::makeCockpitNeedles(yeager::Era::Korea, fast, 20, 200);
    CHECK(needles.vertices.size() > 40);
}

void testBanditEnergy()
{
    yeager::Skirmish fight;
    fight.active = true;
    fight.era = 0;
    fight.playerCraft = yeager::builtinArrow();
    fight.banditCraft = yeager::builtinArrow();
    fight.player = yeager::makeStartState(fight.playerCraft);
    fight.bandit = fight.player;
    fight.bandit.position = fight.player.position + yeager::Vec3(900.f, 0.f, 0.f);
    fight.bandit.velocity = yeager::Vec3(40.f, 0.f, 0.f);
    fight.bandit.throttle = 0.2f;
    float before = fight.bandit.throttle;
    yeager::stepSkirmish(fight, yeager::PilotInput(), 0.05f, nullptr);
    CHECK(fight.bandit.throttle > before);
}

void testMissionList()
{
    yeager::ScenarioRecord storm;
    storm.era = 0;
    storm.aircraft = 0;
    storm.opponentClass = 4;
    storm.difficulty = 1;
    storm.title = "STORM BIRDS";
    yeager::ScenarioRecord empty;
    empty.era = 2;
    empty.aircraft = 9;
    empty.opponentClass = 0;
    empty.title = "EMPTY";
    std::vector<yeager::ScenarioRecord> records;
    records.push_back(storm);
    records.push_back(empty);
    std::vector<yeager::MissionListing> rows = yeager::listMissionChoices(records);
    CHECK(rows.size() == 2);
    CHECK(rows[0].playable);
    CHECK(rows[0].catalogIndex == 0);
    CHECK(rows[0].plane == std::string("P-51D Mustang"));
    CHECK(rows[0].title == std::string("STORM BIRDS"));
    CHECK(!rows[1].playable);
}

void testSolidAircraft()
{
    yeager::Mesh body = yeager::makeArrow();
    CHECK(body.vertices.size() > 80);
    yeager::Mesh prop = yeager::makeEngineVisual(yeager::Vec3(0.f, 0.f, 0.f), yeager::Quat::identity(), 0.6f, false, 0.4f);
    CHECK(prop.vertices.size() > 20);
    int soft = 0;
    for (const yeager::Vertex& vertex : prop.vertices)
    {
        if (vertex.a < 0.5f)
        {
            ++soft;
        }
    }
    CHECK(soft > 10);
    yeager::Mesh idleJet = yeager::makeEngineVisual(yeager::Vec3(0.f, 0.f, 0.f), yeager::Quat::identity(), 0.2f, true, 0.4f);
    CHECK(idleJet.vertices.empty());
    yeager::Mesh cruiseJet = yeager::makeEngineVisual(yeager::Vec3(0.f, 0.f, 0.f), yeager::Quat::identity(), 0.6f, true, 0.4f);
    CHECK(cruiseJet.vertices.size() > 12);
    yeager::Mesh burner = yeager::makeEngineVisual(yeager::Vec3(0.f, 0.f, 0.f), yeager::Quat::identity(), 0.9f, true, 0.4f);
    CHECK(burner.vertices.size() > cruiseJet.vertices.size() + 40);
    int diamonds = 0;
    for (const yeager::Vertex& vertex : burner.vertices)
    {
        if (vertex.a > 0.70f && vertex.r > 0.95f && vertex.g > 0.90f && vertex.b > 0.70f)
        {
            ++diamonds;
        }
    }
    CHECK(diamonds > 20);
    int lit = 0;
    for (const yeager::Vertex& vertex : body.vertices)
    {
        float n = vertex.nx * vertex.nx + vertex.ny * vertex.ny + vertex.nz * vertex.nz;
        if (n > 0.5f)
        {
            ++lit;
        }
    }
    CHECK(lit > 40);
    int bright = 0;
    for (const yeager::Vertex& vertex : body.vertices)
    {
        if (vertex.r > 0.85f && vertex.g > 0.85f && vertex.b > 0.8f)
        {
            ++bright;
        }
    }
    CHECK(bright > 20);
    int camo = 0;
    int tanPatch = 0;
    for (const yeager::Vertex& vertex : body.vertices)
    {
        if (vertex.r > 0.14f && vertex.r < 0.24f && vertex.g > 0.18f && vertex.g < 0.28f && vertex.b < 0.16f && vertex.py > 0.1f)
        {
            ++camo;
        }
        if (vertex.r > 0.60f && vertex.r < 0.68f && vertex.g > 0.50f && vertex.g < 0.58f && vertex.b > 0.26f && vertex.b < 0.34f)
        {
            ++tanPatch;
        }
    }
    CHECK(camo > 20);
    CHECK(tanPatch > 12);
}

void testFont()
{
    int blank = litPixels("");
    int letters = litPixels("IAS 250");
    CHECK(blank == 0);
    CHECK(letters > 40);
    CHECK(letters < 800);
}

} // namespace

int main()
{
    testSha256();
    testMath();
    testLib();
    testAircraftAndFlight();
    testInstallScanner();
    testFormatsAndFight();
    testAppConfig();
    testGamepadDefaults();
    testMissionList();
    testSynth();
    testLiveGauges();
    yeager::PlaytestReport play = yeager::runPlaytest();
    std::cout << play.text;
    CHECK(play.ok);
    testBanditEnergy();
    testSolidAircraft();
    testFont();
    if (g_failed != 0)
    {
        std::cerr << g_failed << " check(s) failed\n";
        return 1;
    }
    std::cout << "all checks passed\n";
    return 0;
}
