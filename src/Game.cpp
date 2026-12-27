// SPDX-License-Identifier: GPL-3.0-or-later
#include "Game.h"

#include "AppIcon.h"
#include "AudioOut.h"
#include "Campaign.h"
#include "FlightFiles.h"
#include "Playtest.h"
#include "Replay.h"
#include "Input.h"
#include "Install.h"
#include "Renderer.h"
#include "Skirmish.h"
#include "UserPaths.h"
#include "World.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

namespace yeager
{
namespace
{

const char* kCameraName[] = {"CHASE", "CLOSE", "NOSE"};

std::string whole(float value)
{
    int rounded = static_cast<int>(std::lround(value));
    return std::to_string(rounded);
}

std::string signedWhole(float value)
{
    int rounded = static_cast<int>(std::lround(value));
    if (rounded > 0)
    {
        return "+" + std::to_string(rounded);
    }
    return std::to_string(rounded);
}

std::string oneDecimal(float value)
{
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(1);
    out << value;
    return out.str();
}

std::string threeDigits(int value)
{
    if (value < 0)
    {
        value = 0;
    }
    value %= 360;
    std::string text = std::to_string(value);
    while (text.size() < 3)
    {
        text.insert(text.begin(), '0');
    }
    return text;
}

void cameraPose(const FlightState& state, int mode, Vec3& eye, Vec3& target, Vec3& up)
{
    Vec3 back(1.f, 0.f, 0.f);
    Vec3 look(1.f, 0.f, 0.f);
    Vec3 lift(0.f, 1.f, 0.f);
    if (mode == 1)
    {
        back = Vec3(-8.f, 2.2f, 0.f);
        look = Vec3(10.f, 0.6f, 0.f);
    }
    else if (mode == 2)
    {
        back = Vec3(1.02f, 0.50f, 0.f);
        look = Vec3(8.f, 0.16f, 0.f);
    }
    else
    {
        back = Vec3(-13.f, 4.2f, 6.2f);
        look = Vec3(7.f, 0.6f, 0.f);
    }
    eye = state.position + state.orientation.rotate(back);
    target = state.position + state.orientation.rotate(look);
    up = state.orientation.rotate(lift);
}

std::string dataLine(const InstallReport& report)
{
    if (report.parsedArchives <= 0)
    {
        return "NO ORIGINAL DATA";
    }
    std::string line = "LIBS " + std::to_string(report.parsedArchives) + "  FILES " + std::to_string(report.totalEntries);
    if (report.exeHashMatches)
    {
        line += "  DOS V1.0";
    }
    return line;
}

Mesh tintCopy(const Mesh& source, float red, float green, float blue)
{
    Mesh copy = source;
    for (Vertex& vertex : copy.vertices)
    {
        vertex.r *= red;
        vertex.g *= green;
        vertex.b *= blue;
    }
    return copy;
}

std::vector<LibArchive> openLibraries(const InstallReport& report)
{
    std::vector<LibArchive> libraries;
    for (const ArchiveSummary& archive : report.archives)
    {
        if (!archive.parsed)
        {
            continue;
        }
        Result<LibArchive> opened = LibArchive::open(pathFromUtf8(archive.path));
        if (opened.ok())
        {
            libraries.push_back(std::move(opened.value));
        }
    }
    return libraries;
}

} // namespace

int runGame(const GameConfig& config)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
    {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }
    if (std::getenv("OPENYEAGER_NO_AUDIO") == nullptr)
    {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            std::cerr << "Audio init failed; continuing without sound\n";
        }
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window* window = SDL_CreateWindow(
        "Open Yeager",
        config.width,
        config.height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window)
    {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }
    SDL_Surface* icon = loadAppIcon();
    if (icon)
    {
        SDL_SetWindowIcon(window, icon);
        SDL_DestroySurface(icon);
    }
    SDL_StartTextInput(window);
    AudioOut audio;
    std::string audioError;
    if (std::getenv("OPENYEAGER_NO_AUDIO") == nullptr)
    {
        int playbackCount = 0;
        SDL_AudioDeviceID* playback = SDL_GetAudioPlaybackDevices(&playbackCount);
        SDL_free(playback);
        if (playbackCount > 0 && !audio.start(audioError))
        {
            std::cout << "Audio unavailable: " << audioError << "\n";
        }
        else if (playbackCount <= 0)
        {
            std::cout << "No audio device; synthesized sound is silent\n";
        }
    }

    std::filesystem::path aircraftPath = findAircraftFile(pathFromUtf8(config.exeDirectory), config.aircraftPath);
    AircraftDef aircraft = builtinArrow();
    if (!aircraftPath.empty())
    {
        Result<AircraftDef> loaded = loadAircraft(aircraftPath);
        if (!loaded.ok())
        {
            std::cerr << loaded.error << "\n";
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        aircraft = loaded.value;
        std::cout << "Aircraft file: " << pathToUtf8(aircraftPath) << "\n";
    }
    else
    {
        std::cout << "Aircraft file: built-in Arrow (data/aircraft/arrow.json was not found)\n";
    }

    std::filesystem::path dataDir;
    if (!config.dataDir.empty())
    {
        dataDir = pathFromUtf8(config.dataDir);
    }
    InstallReport report = scanInstall(dataDir);
    std::string reportText = formatInstallReport(report);
    std::cout << reportText;
    const std::filesystem::path logPath = config.logPath.empty() ? userPaths().logFile : pathFromUtf8(config.logPath);
    std::string logDirError;
    ensureDirectory(logPath.parent_path(), logDirError);
    std::ofstream log(logPath);
    std::cout << "Log: " << pathToUtf8(logPath) << "\n";
    if (log)
    {
        log << "Open Yeager " << kAppVersion << "\n" << reportText;
    }
    else
    {
        std::cerr << "Could not write " << pathToUtf8(logPath) << "\n";
    }

    std::vector<LibArchive> libraries = openLibraries(report);
    std::vector<MissionListing> missionList;
    bool missionMenu = false;
    int missionRow = 0;
    int buildEra = 0;
    int buildFoes = 1;
    int buildPilot = 0;
    bool missilePulse = false;
    float prevPlayerHp = 100.f;
    float prevBanditHp = 100.f;
    int prevAmmo = 200;
    int prevBanditAmmo = 200;
    int prevMissiles = 99;
    bool prevWon = false;
    CampaignTally campaign;
    std::string campaignError;
    loadCampaign(userPaths().campaignFile, campaign, campaignError);
    int lastScore = 0;
    bool outcomeNoted = false;
    ReplayTape replayTape;
    bool replaying = false;
    float replayClock = 0.f;
    float replayTime = 0.f;
    FlightState replayPlayer;
    FlightState replayBandit;
    std::vector<FormationSlot> replayFormation;
    auto forgetReplay = [&]()
    {
        replayTape.clear();
        replaying = false;
        replayClock = 0.f;
        replayTime = 0.f;
    };
    Skirmish fight;
    if (config.drill)
    {
        fight = makeRangeDrill(aircraft);
        std::cout << "Range drill. " << fight.note << "\n";
    }
    else if (!libraries.empty())
    {
        Result<std::vector<ScenarioRecord>> catalog = loadScenarioRecords(libraries);
        if (catalog.ok())
        {
            missionList = listMissionChoices(catalog.value);
        }
        else
        {
            std::cout << "No mission list:\n" << catalog.error << "\n";
            if (log)
            {
                log << "No mission list:\n" << catalog.error << "\n";
            }
        }
        if (!missionList.empty())
        {
            missionMenu = true;
            for (int i = 0; i < static_cast<int>(missionList.size()); ++i)
            {
                if (missionList[static_cast<std::size_t>(i)].playable)
                {
                    missionRow = i;
                    break;
                }
            }
            std::cout << "Mission list: " << missionList.size() << " records. Enter flies the highlighted one.\n";
            if (log)
            {
                log << "Mission list: " << missionList.size() << " records\n";
            }
        }
    }

    AircraftDef freeCraft = aircraft;
    FlightState state = fight.active ? fight.player : makeStartState(aircraft);
    Mesh classicScenery = makeScenery();
    Mesh modernScenery = makeModernWorld();
    Mesh aircraftMesh = makeArrow();
    Mesh banditMesh = tintCopy(aircraftMesh, 0.85f, 0.45f, 0.38f);
    Mesh shadow = makeDisc(20);

    Renderer renderer;
    std::string error;
    if (!renderer.init(window, error))
    {
        std::cerr << "Renderer init failed: " << error << "\n";
        audio.stop();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (config.vsync && config.screenshotPath.empty())
    {
        SDL_GL_SetSwapInterval(1);
    }
    else
    {
        SDL_GL_SetSwapInterval(0);
    }

    std::string controllerToast;
    float controllerToastLeft = 0.f;
    Input input;
    input.setPitchInvert(config.invertPitchKeyboard, config.invertPitchGamepad, config.invertPitchStick);
    auto persistPitch = [&]()
    {
        UserPaths paths = userPaths();
        AppConfig cfg;
        std::string err;
        loadAppConfig(paths.configFile, cfg, err);
        cfg.invertPitchKeyboard = input.invertPitchKeyboard();
        cfg.invertPitchGamepad = input.invertPitchGamepad();
        cfg.invertPitchStick = input.invertPitchStick();
        if (!saveAppConfig(paths.configFile, cfg, err))
        {
            std::cout << err << "\n";
        }
    };
    auto pitchToast = [&](const std::string& text)
    {
        controllerToast = text;
        controllerToastLeft = 2.5f;
    };
    const std::filesystem::path stickPath =
        config.stickPath.empty() ? userPaths().stickFile : pathFromUtf8(config.stickPath);
    std::string stickDirError;
    ensureDirectory(stickPath.parent_path(), stickDirError);
    input.loadStickConfig(stickPath);
    input.openAttached();
    if (!input.padName().empty())
    {
        std::cout << "Gamepad: " << input.padName() << "\n";
    }

    Vec3 eye;
    Vec3 target;
    Vec3 up;
    FlightState prevState = state;
    cameraPose(state, 0, eye, target, up);
    int cameraMode = config.camera % 3;
    bool paused = false;
    bool help = false;
    bool classic = config.classic;
    bool cleanHud = false;
    float hour = config.hour;
    float clock = 0.f;
    int era = fight.era;
    bool stickMenu = false;
    int stickRow = 0;
    std::vector<bool> menuWas(512, false);
    float tracer = 0.f;
    bool failed = false;
    int frameIndex = 0;
    Uint64 last = SDL_GetTicksNS();
    double accumulator = 0.0;

    while (!input.quit())
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            input.handle(event);
        }
        input.sample();
        {
            int keyCount = 0;
            const bool* keyboard = SDL_GetKeyboardState(&keyCount);
            auto tapped = [&](SDL_Scancode scancode) -> bool
            {
                int index = static_cast<int>(scancode);
                bool down = keyboard && index >= 0 && index < keyCount && keyboard[index];
                bool was = index >= 0 && index < static_cast<int>(menuWas.size()) && menuWas[static_cast<std::size_t>(index)];
                if (index >= 0 && index < static_cast<int>(menuWas.size()))
                {
                    menuWas[static_cast<std::size_t>(index)] = down;
                }
                return down && !was;
            };
            if (!stickMenu && !missionMenu && (tapped(SDL_SCANCODE_L) || input.classicEdge()))
            {
                classic = !classic;
            }
            if (!stickMenu && !missionMenu && (tapped(SDL_SCANCODE_T) || input.timeForwardEdge()))
            {
                hour += 3.f;
                if (hour >= 24.f)
                {
                    hour -= 24.f;
                }
            }
            if (!stickMenu && !missionMenu && input.timeBackEdge())
            {
                hour -= 3.f;
                if (hour < 0.f)
                {
                    hour += 24.f;
                }
            }
            if (!stickMenu && !missionMenu && (tapped(SDL_SCANCODE_K) || input.cleanHudEdge()))
            {
                cleanHud = !cleanHud;
            }
            if (!stickMenu && !missionMenu && (tapped(SDL_SCANCODE_V) || input.eraEdge()))
            {
                era = (era + 1) % 3;
            }
            if (missionMenu && !missionList.empty())
            {
                const int count = static_cast<int>(missionList.size());
                if (tapped(SDL_SCANCODE_UP))
                {
                    missionRow = (missionRow + count - 1) % count;
                }
                if (tapped(SDL_SCANCODE_DOWN))
                {
                    missionRow = (missionRow + 1) % count;
                }
                if (tapped(SDL_SCANCODE_RETURN) || tapped(SDL_SCANCODE_KP_ENTER))
                {
                    const MissionListing& chosen = missionList[static_cast<std::size_t>(missionRow)];
                    if (chosen.playable)
                    {
                        Result<Skirmish> historic = loadHistoricMission(libraries, chosen.catalogIndex);
                        if (historic.ok())
                        {
                            fight = std::move(historic.value);
                            aircraft = fight.playerCraft;
                            state = fight.player;
                            era = fight.era;
                            missionMenu = false;
                            forgetReplay();
                            std::cout << "Historic mission: " << fight.title << "\n" << fight.note << "\n";
                            if (log)
                            {
                                log << "Historic mission: " << fight.title << "\n" << fight.date << "\n" << fight.blurb
                                    << "\n" << fight.note << "\n";
                            }
                        }
                        else
                        {
                            std::cout << historic.error << "\n";
                        }
                    }
                }
                if (tapped(SDL_SCANCODE_M))
                {
                    fight = makeRangeDrill(freeCraft);
                    aircraft = freeCraft;
                    state = fight.player;
                    missionMenu = false;
                    forgetReplay();
                }
                if (tapped(SDL_SCANCODE_LEFTBRACKET))
                {
                    buildFoes = buildFoes <= 1 ? 3 : buildFoes - 1;
                }
                if (tapped(SDL_SCANCODE_RIGHTBRACKET))
                {
                    buildFoes = buildFoes >= 3 ? 1 : buildFoes + 1;
                }
                if (tapped(SDL_SCANCODE_COMMA))
                {
                    buildEra = (buildEra + 2) % 3;
                }
                if (tapped(SDL_SCANCODE_PERIOD))
                {
                    buildEra = (buildEra + 1) % 3;
                }
                if (tapped(SDL_SCANCODE_N))
                {
                    buildPilot = 1 - buildPilot;
                }
                if (tapped(SDL_SCANCODE_B))
                {
                    fight = makeCustomFight(freeCraft, buildEra, buildFoes, buildPilot);
                    aircraft = freeCraft;
                    state = fight.player;
                    era = fight.era;
                    missionMenu = false;
                    forgetReplay();
                    std::cout << fight.note << " foes=" << buildFoes << " era=" << buildEra
                              << " you=" << fight.playerName << "\n";
                }
            }
            else if (missionList.empty() && !stickMenu)
            {
                const bool nextPlane = tapped(SDL_SCANCODE_N);
                const bool eraBack = tapped(SDL_SCANCODE_COMMA);
                const bool eraForward = tapped(SDL_SCANCODE_PERIOD);
                const bool fewer = tapped(SDL_SCANCODE_LEFTBRACKET);
                const bool more = tapped(SDL_SCANCODE_RIGHTBRACKET);
                if (nextPlane || eraBack || eraForward || fewer || more)
                {
                    if (nextPlane)
                    {
                        buildPilot = 1 - buildPilot;
                    }
                    if (eraBack)
                    {
                        buildEra = (buildEra + 2) % 3;
                    }
                    if (eraForward)
                    {
                        buildEra = (buildEra + 1) % 3;
                    }
                    if (fewer)
                    {
                        buildFoes = buildFoes <= 1 ? 3 : buildFoes - 1;
                    }
                    if (more)
                    {
                        buildFoes = buildFoes >= 3 ? 1 : buildFoes + 1;
                    }
                    controllerToast = std::string(flyableDisplayName(buildEra * 2 + buildPilot)) + " vs " +
                                      flyableDisplayName(buildEra * 2 + (1 - buildPilot));
                    controllerToastLeft = 2.5f;
                }
                if (tapped(SDL_SCANCODE_B))
                {
                    fight = makeCustomFight(freeCraft, buildEra, buildFoes, buildPilot);
                    aircraft = fight.playerCraft;
                    state = fight.player;
                    era = fight.era;
                    forgetReplay();
                    std::cout << fight.note << " foes=" << buildFoes << " era=" << buildEra
                              << " you=" << fight.playerName << "\n";
                }
            }
            else if (!missionList.empty() && !stickMenu && tapped(SDL_SCANCODE_F3))
            {
                missionMenu = true;
                paused = true;
            }
            if (!missionMenu && !stickMenu && tapped(SDL_SCANCODE_G))
            {
                missilePulse = true;
            }
            if (!missionMenu && !stickMenu && tapped(SDL_SCANCODE_F5))
            {
                if (replaying)
                {
                    replaying = false;
                    fight.player = replayPlayer;
                    fight.bandit = replayBandit;
                    fight.formation = replayFormation;
                    state = fight.player;
                    controllerToast = "Live flight";
                    controllerToastLeft = 2.f;
                }
                else if (fight.active && replayTape.size() >= 2)
                {
                    replayPlayer = fight.player;
                    replayBandit = fight.bandit;
                    replayFormation = fight.formation;
                    replaying = true;
                    replayTime = replayTape.beginTime();
                    paused = false;
                    controllerToast = "Replay";
                    controllerToastLeft = 2.f;
                }
                else
                {
                    controllerToast = "Fly a few seconds, then F5";
                    controllerToastLeft = 2.f;
                }
            }
            if (!missionMenu && !stickMenu && tapped(SDL_SCANCODE_I))
            {
                const bool invert = !(input.invertPitchKeyboard() && input.invertPitchGamepad() && input.invertPitchStick());
                input.setPitchInvert(invert, invert, invert);
                persistPitch();
                pitchToast(invert ? "Pitch: inverted" : "Pitch: normal");
            }
            if (tapped(SDL_SCANCODE_F8))
            {
                audio.settings().muted = !audio.settings().muted;
            }
            if (tapped(SDL_SCANCODE_F6))
            {
                audio.settings().master = clampf(audio.settings().master - 0.1f, 0.f, 1.f);
            }
            if (tapped(SDL_SCANCODE_F7))
            {
                audio.settings().master = clampf(audio.settings().master + 0.1f, 0.f, 1.f);
            }
        }

        std::string notice = input.takeControllerNotice();
        if (!notice.empty())
        {
            controllerToast = notice;
            controllerToastLeft = 3.5f;
        }
        if (input.stickSetupEdge())
        {
            stickMenu = !stickMenu;
            if (stickMenu)
            {
                paused = true;
            }
            else
            {
                paused = false;
                std::string saveError;
                if (!input.saveStickConfig(saveError))
                {
                    std::cout << saveError << "\n";
                }
                else
                {
                    std::cout << "Saved stick profile to " << pathToUtf8(input.stickConfigPath()) << "\n";
                }
            }
        }
        if (stickMenu)
        {
            StickProfile edited = input.stickProfile();
            int keys = 0;
            const bool* keyboard = SDL_GetKeyboardState(&keys);
            auto pressed = [&](SDL_Scancode scancode) -> bool
            {
                int index = static_cast<int>(scancode);
                bool down = keyboard && index >= 0 && index < keys && keyboard[index];
                bool was = index >= 0 && index < static_cast<int>(menuWas.size()) && menuWas[static_cast<std::size_t>(index)];
                if (index >= 0 && index < static_cast<int>(menuWas.size()))
                {
                    menuWas[static_cast<std::size_t>(index)] = down;
                }
                return down && !was;
            };
            AxisTune* tunes[] = {&edited.roll, &edited.pitch, &edited.yaw, &edited.throttle};
            if (pressed(SDL_SCANCODE_UP))
            {
                stickRow = (stickRow + 11) % 12;
            }
            if (pressed(SDL_SCANCODE_DOWN))
            {
                stickRow = (stickRow + 1) % 12;
            }
            int* buttons[] = {
                &edited.buttonFire, &edited.buttonView, &edited.buttonPause, &edited.buttonReset, &edited.buttonMission};
            if (stickRow < 4)
            {
                AxisTune& tune = *tunes[stickRow];
                if (pressed(SDL_SCANCODE_LEFT))
                {
                    tune.index -= 1;
                }
                if (pressed(SDL_SCANCODE_RIGHT))
                {
                    tune.index += 1;
                }
                if (tune.index < -1)
                {
                    tune.index = -1;
                }
                const int axes = input.stickAxisCount();
                if (axes > 0 && tune.index >= axes)
                {
                    tune.index = axes - 1;
                }
                if (pressed(SDL_SCANCODE_I))
                {
                    tune.invert = !tune.invert;
                }
                if (pressed(SDL_SCANCODE_LEFTBRACKET))
                {
                    tune.deadzone = clampf(tune.deadzone - 0.01f, 0.f, 0.4f);
                }
                if (pressed(SDL_SCANCODE_RIGHTBRACKET))
                {
                    tune.deadzone = clampf(tune.deadzone + 0.01f, 0.f, 0.4f);
                }
                if (pressed(SDL_SCANCODE_COMMA))
                {
                    tune.curve = clampf(tune.curve - 0.1f, 0.4f, 3.f);
                }
                if (pressed(SDL_SCANCODE_PERIOD))
                {
                    tune.curve = clampf(tune.curve + 0.1f, 0.4f, 3.f);
                }
            }
            else if (stickRow < 9)
            {
                int& button = *buttons[stickRow - 4];
                if (pressed(SDL_SCANCODE_LEFT))
                {
                    button -= 1;
                }
                if (pressed(SDL_SCANCODE_RIGHT))
                {
                    button += 1;
                }
                if (button < -1)
                {
                    button = -1;
                }
            }
            else if (pressed(SDL_SCANCODE_LEFT) || pressed(SDL_SCANCODE_RIGHT))
            {
                const int which = stickRow - 9;
                const bool next = which == 0 ? !input.invertPitchKeyboard()
                    : which == 1 ? !input.invertPitchGamepad()
                                 : !input.invertPitchStick();
                if (which == 0)
                {
                    input.setPitchInvert(next, input.invertPitchGamepad(), input.invertPitchStick());
                }
                else if (which == 1)
                {
                    input.setPitchInvert(input.invertPitchKeyboard(), next, input.invertPitchStick());
                }
                else
                {
                    input.setPitchInvert(input.invertPitchKeyboard(), input.invertPitchGamepad(), next);
                }
                persistPitch();
                pitchToast(std::string(which == 0 ? "Keyboard" : which == 1 ? "Gamepad" : "Stick") +
                           (next ? " pitch: inverted" : " pitch: normal"));
            }
            if (!input.stickName().empty())
            {
                edited.name = input.stickName();
                edited.matches.clear();
                std::string match = input.stickName();
                for (char& ch : match)
                {
                    if (ch >= 'A' && ch <= 'Z')
                    {
                        ch = static_cast<char>(ch - 'A' + 'a');
                    }
                }
                edited.matches.push_back(match);
            }
            input.setStickProfile(edited);
        }
        if (input.pauseEdge() && !stickMenu)
        {
            paused = !paused;
        }
        if (input.helpEdge())
        {
            help = !help;
        }
        if (input.cameraEdge())
        {
            cameraMode = (cameraMode + 1) % 3;
        }
        if (input.missionEdge() && !fight.fromInstall)
        {
            if (fight.active)
            {
                fight.active = false;
                aircraft = freeCraft;
                state = makeStartState(aircraft);
            }
            else
            {
                fight = makeRangeDrill(aircraft);
                state = fight.player;
            }
            forgetReplay();
            tracer = 0.f;
            cameraPose(state, cameraMode, eye, target, up);
        }
        if (input.resetEdge())
        {
            if (fight.active)
            {
                resetSkirmish(fight);
                state = fight.player;
            }
            else
            {
                state = makeStartState(aircraft);
            }
            forgetReplay();
            tracer = 0.f;
            cameraPose(state, cameraMode, eye, target, up);
        }

        PilotInput pilot = input.flight();
        pilot.missile = missilePulse;
        missilePulse = false;
        if (config.holdFire)
        {
            pilot.fire = true;
        }
        if (stickMenu)
        {
            pilot = PilotInput();
        }
        const bool simulateFlight = !missionMenu;
        const double step = config.screenshotPath.empty() ? (1.0 / 120.0) : (1.0 / 60.0);
        double shownDt = step;
        auto simulate = [&](float dt)
        {
            if (replaying && fight.active)
            {
                replayTime += dt;
                ReplayFrame shown;
                if (!replayTape.at(replayTime, shown))
                {
                    replaying = false;
                    fight.player = replayPlayer;
                    fight.bandit = replayBandit;
                    fight.formation = replayFormation;
                    state = fight.player;
                    controllerToast = "Replay ended";
                    controllerToastLeft = 2.f;
                }
                else
                {
                    fight.player.position = shown.player.position;
                    fight.player.orientation = shown.player.orientation;
                    fight.bandit.position = shown.bandit.position;
                    fight.bandit.orientation = shown.bandit.orientation;
                    if (!fight.formation.empty())
                    {
                        fight.formation[0].state.position = shown.wing.position;
                        fight.formation[0].state.orientation = shown.wing.orientation;
                        fight.formation[0].alive = shown.wing.shown;
                    }
                    if (fight.formation.size() > 1)
                    {
                        fight.formation[1].state.position = shown.extra.position;
                        fight.formation[1].state.orientation = shown.extra.orientation;
                        fight.formation[1].alive = shown.extra.shown;
                    }
                    state = fight.player;
                }
                return;
            }
            if (fight.active)
            {
                stepSkirmish(fight, pilot, dt, classic ? nullptr : terrainHeight);
                state = fight.player;
                aircraft = fight.playerCraft;
                replayClock += dt;
                ReplayFrame shot;
                shot.player.position = fight.player.position;
                shot.player.orientation = fight.player.orientation;
                shot.player.shown = true;
                shot.bandit.position = fight.bandit.position;
                shot.bandit.orientation = fight.bandit.orientation;
                shot.bandit.shown = fight.banditHp > 0.f;
                if (!fight.formation.empty())
                {
                    shot.wing.position = fight.formation[0].state.position;
                    shot.wing.orientation = fight.formation[0].state.orientation;
                    shot.wing.shown = fight.formation[0].alive && fight.formation[0].hp > 0.f;
                }
                if (fight.formation.size() > 1)
                {
                    shot.extra.position = fight.formation[1].state.position;
                    shot.extra.orientation = fight.formation[1].state.orientation;
                    shot.extra.shown = fight.formation[1].alive && fight.formation[1].hp > 0.f;
                }
                replayTape.capture(replayClock, shot);
            }
            else
            {
                float ground = classic ? 0.f : terrainHeight(state.position.x, state.position.z);
                stepFlight(state, aircraft, pilot, dt, ground);
            }
            if (pilot.fire)
            {
                tracer = 0.08f;
            }
            else if (tracer > 0.f)
            {
                tracer -= dt;
            }
            if (config.screenshotPath.empty())
            {
                hour += dt / 90.f;
                if (hour >= 24.f)
                {
                    hour -= 24.f;
                }
                clock += dt;
            }
        };
        if (!simulateFlight)
        {
        }
        else if (!config.screenshotPath.empty())
        {
            if (!paused)
            {
                simulate(static_cast<float>(step));
            }
        }
        else
        {
            Uint64 now = SDL_GetTicksNS();
            double frameDt = static_cast<double>(now - last) / 1.0e9;
            last = now;
            if (frameDt > 0.25)
            {
                frameDt = 0.25;
            }
            shownDt = frameDt;
            accumulator += frameDt;
            int steps = 0;
            while (accumulator >= step && steps < 8)
            {
                if (!paused)
                {
                    prevState = state;
                    simulate(static_cast<float>(step));
                }
                accumulator -= step;
                ++steps;
            }
        }

        float alpha = 1.f;
        if (config.screenshotPath.empty() && step > 0.0)
        {
            alpha = clampf(static_cast<float>(accumulator / step), 0.f, 1.f);
        }
        FlightState shown = state;
        shown.position = prevState.position * (1.f - alpha) + state.position * alpha;
        float qDot = prevState.orientation.w * state.orientation.w + prevState.orientation.x * state.orientation.x +
                     prevState.orientation.y * state.orientation.y + prevState.orientation.z * state.orientation.z;
        Quat newer = state.orientation;
        if (qDot < 0.f)
        {
            newer = newer * -1.f;
            qDot = -qDot;
        }
        if (qDot > 0.9995f)
        {
            shown.orientation = (prevState.orientation * (1.f - alpha) + newer * alpha).normalized();
        }
        else
        {
            float theta = std::acos(clampf(qDot, -1.f, 1.f));
            float s = std::sin(theta);
            float w0 = std::sin((1.f - alpha) * theta) / s;
            float w1 = std::sin(alpha * theta) / s;
            shown.orientation = (prevState.orientation * w0 + newer * w1).normalized();
        }
        Vec3 desiredEye;
        Vec3 desiredTarget;
        Vec3 desiredUp;
        cameraPose(shown, cameraMode, desiredEye, desiredTarget, desiredUp);
        const bool rigidNose = cameraMode == 2;
        if (frameIndex == 0 || rigidNose)
        {
            eye = desiredEye;
            target = desiredTarget;
            up = desiredUp;
        }
        else
        {
            Quat body = shown.orientation.conjugate();
            Vec3 holdEye = body.rotate(eye - shown.position);
            Vec3 holdTarget = body.rotate(target - shown.position);
            Vec3 wantEye = body.rotate(desiredEye - shown.position);
            Vec3 wantTarget = body.rotate(desiredTarget - shown.position);
            float blend = 1.f - std::exp(-6.f * static_cast<float>(shownDt));
            holdEye = holdEye + (wantEye - holdEye) * blend;
            holdTarget = holdTarget + (wantTarget - holdTarget) * blend;
            eye = shown.position + shown.orientation.rotate(holdEye);
            target = shown.position + shown.orientation.rotate(holdTarget);
            up = normalize(up + (desiredUp - up) * blend);
        }
        if (!classic)
        {
            Vec3 right = shown.orientation.rotate(Vec3(0.f, 0.f, 1.f));
            Vec3 lift = shown.orientation.rotate(Vec3(0.f, 1.f, 0.f));
            Vec3 shake = cameraBuffet(shown.gLoad, shown.stalled, clock, cameraMode == 2, right, lift);
            eye = eye + shake;
            target = target + shake;
        }

        int pixelsW = config.width;
        int pixelsH = config.height;
        SDL_GetWindowSizeInPixels(window, &pixelsW, &pixelsH);

        DrawFrame frame;
        frame.width = pixelsW;
        frame.height = pixelsH;
        frame.eye = eye;
        frame.target = target;
        frame.up = up;
        frame.cameraPosition = eye;
        frame.aircraftModel = Mat4::rigid(state.position, state.orientation);
        float shadowSpan = 8.f / (1.f + std::max(0.f, state.position.y) / 700.f);
        Vec3 shadowAt(state.position.x, 0.2f, state.position.z);
        Vec3 along(0.f, 0.f, 1.f);
        float stretch = 0.55f;
        if (!classic)
        {
            float ground = terrainHeight(state.position.x, state.position.z);
            Vec3 sun = sunDirection(hour);
            Vec3 off = sunShadowOffset(sun, state.position.y - ground);
            if (length(off) > 1.f)
            {
                shadowAt = Vec3(state.position.x + off.x, 0.f, state.position.z + off.z);
                shadowAt.y = terrainHeight(shadowAt.x, shadowAt.z) + 0.35f;
                along = normalize(Vec3(off.x, 0.f, off.z));
                stretch = 0.55f + length(off) / 80.f;
                if (stretch > 2.2f)
                {
                    stretch = 2.2f;
                }
            }
        }
        Vec3 side(-along.z, 0.f, along.x);
        Mat4 shadowPose = Mat4::identity();
        shadowPose.m[0] = side.x * shadowSpan;
        shadowPose.m[1] = 0.f;
        shadowPose.m[2] = side.z * shadowSpan;
        shadowPose.m[5] = 1.f;
        shadowPose.m[8] = along.x * shadowSpan * stretch;
        shadowPose.m[9] = 0.f;
        shadowPose.m[10] = along.z * shadowSpan * stretch;
        shadowPose.m[12] = shadowAt.x;
        shadowPose.m[13] = shadowAt.y;
        shadowPose.m[14] = shadowAt.z;
        frame.shadowModel = shadowPose;
        frame.shadowAlpha = 0.35f;
        frame.showTracer = pilot.fire || tracer > 0.f;
        frame.tracerA = state.position + state.orientation.rotate(Vec3(6.2f, 0.f, 0.f));
        frame.tracerB = frame.tracerA + state.orientation.rotate(Vec3(140.f, 0.f, 0.f));
        frame.stalled = state.stalled;
        frame.scenery = classic ? &classicScenery : &modernScenery;
        frame.shadow = &shadow;
        frame.classicLook = classic;
        frame.sky = nullptr;
        frame.clouds = nullptr;
        frame.cockpit = nullptr;
        frame.needles = nullptr;
        frame.gauges = nullptr;
        Mesh skyMesh;
        Mesh cloudMesh;
        Mesh gaugeMesh;
        if (!classic)
        {
            skyMesh = makeSkyDome(hour, eye);
            Vec3 cloudLook = normalize(target - eye);
            Vec3 cloudRight = normalize(cross(cloudLook, up));
            Vec3 cloudUp = normalize(cross(cloudRight, cloudLook));
            cloudMesh = makeClouds(hour, clock, cloudRight, cloudUp);
            frame.sky = &skyMesh;
            frame.clouds = &cloudMesh;
            frame.fogColor = hazeColor(hour, state.position.y);
            frame.fogStart = hazeStart(state.position.y);
            frame.fogEnd = hazeEnd(state.position.y);
            frame.sunDir = sunDirection(hour);
        }
        else
        {
            frame.fogColor = Vec3(0.70f, 0.76f, 0.80f);
            frame.fogStart = 1600.f;
            frame.fogEnd = 8100.f;
            frame.sunDir = Vec3(-0.35f, 0.85f, 0.25f);
        }
        frame.bandit = nullptr;
        frame.banditModel = Mat4::identity();
        frame.formation.clear();
        frame.effects = nullptr;
        frame.props = nullptr;
        frame.propAt = nullptr;
        Mesh bolts;
        // Point files stay props. The airplanes themselves are the solid shaded
        // model, so a loaded .PNT wire does not replace the chase-view body.
        const Mesh* playerDraw = &aircraftMesh;
        if (fight.active)
        {
            if (fight.banditHp > 0.f || classic)
            {
                frame.bandit = &banditMesh;
                frame.banditModel = Mat4::rigid(fight.bandit.position, fight.bandit.orientation);
            }
            bolts = boltMesh(fight, !classic);
            Vec3 look = normalize(target - eye);
            Vec3 right = normalize(cross(look, up));
            bolts.append(effectMesh(fight, right, up, !classic));
            frame.effects = &bolts;
            if (!fight.props.empty())
            {
                frame.props = &fight.props;
                frame.propAt = &fight.propAt;
            }
            frame.formation.clear();
            for (const FormationSlot& slot : fight.formation)
            {
                if (!slot.alive)
                {
                    continue;
                }
                DrawFrame::ExtraDraw extra;
                extra.mesh = slot.friendly ? &aircraftMesh : &banditMesh;
                extra.model = Mat4::rigid(slot.state.position, slot.state.orientation);
                frame.formation.push_back(extra);
            }
        }
        if (!classic)
        {
            bolts.append(makeRunwayLights(hour));
            const bool jet = era > 0;
            if (cameraMode != 2)
            {
                bolts.append(makeEngineVisual(state.position, state.orientation, state.throttle, jet, clock));
            }
            if (fight.active && fight.banditHp > 0.f)
            {
                bolts.append(makeEngineVisual(fight.bandit.position, fight.bandit.orientation, fight.bandit.throttle, jet, clock + 0.17f));
            }
            for (const FormationSlot& slot : fight.formation)
            {
                if (!slot.alive || slot.hp <= 0.f)
                {
                    continue;
                }
                bolts.append(makeEngineVisual(slot.state.position, slot.state.orientation, slot.state.throttle, jet, clock + 0.31f));
            }
        }
        if (!bolts.vertices.empty())
        {
            frame.effects = &bolts;
        }
        AudioFrame sound = audio.settings();
        sound.era = era;
        sound.throttle = state.throttle;
        sound.airspeedMps = state.indicatedMps;
        sound.gLoad = state.gLoad;
        sound.alphaRad = state.alphaRad;
        sound.cockpit = !classic && cameraMode == 2;
        sound.trigger = pilot.fire;
        sound.stall = state.stalled;
        sound.gun = fight.active && fight.playerAmmo < prevAmmo;
        sound.hit = fight.active && fight.playerHp < prevPlayerHp - 0.5f;
        sound.hitConfirm = fight.active && fight.banditHp < prevBanditHp - 0.5f;
        sound.explosion = fight.won && !prevWon;
        sound.missile = fight.active && fight.missilesLeft < prevMissiles;
        sound.warnG = state.gLoad > 7.5f;
        sound.warnFuel = state.fuel < 0.15f;
        sound.warnAmmo = fight.active && fight.ammoMax > 0 && fight.playerAmmo * 5 < fight.ammoMax;
        sound.click = input.stickSetupEdge();
        if (fight.active && fight.banditHp > 0.f)
        {
            Vec3 toBandit = fight.bandit.position - state.position;
            float dist = length(toBandit);
            sound.otherDistance = dist;
            if (dist > 1.f)
            {
                Vec3 hat = toBandit / dist;
                Vec3 body = state.orientation.conjugate().rotate(hat);
                sound.otherPan = clampf(body.z, -1.f, 1.f);
                sound.otherRadial = dot(state.velocity - fight.bandit.velocity, hat);
            }
            sound.enemyGun = fight.banditAmmo < prevBanditAmmo;
        }
        if (fight.active)
        {
            if (sound.explosion)
            {
                sound.boomDistance = sound.otherDistance > 0.f ? sound.otherDistance : 80.f;
            }
        }
        if (!fight.active && state.impactMps > 40.f)
        {
            controllerToast = "Terrain strike";
            controllerToastLeft = 2.f;
            if (state.impactMps > 80.f)
            {
                state = makeStartState(aircraft);
                prevState = state;
            }
        }
        audio.submit(sound);
        prevPlayerHp = fight.playerHp;
        prevBanditHp = fight.banditHp;
        prevAmmo = fight.playerAmmo;
        prevBanditAmmo = fight.banditAmmo;
        prevMissiles = fight.missilesLeft;
        prevWon = fight.won;
        const bool finished = fight.active && (fight.won || (fight.lost && !fight.won));
        if (finished && !outcomeNoted)
        {
            lastScore = noteOutcome(campaign, fight.won, fight.playerHp);
            std::string saveError;
            ensureDirectory(userPaths().directory, saveError);
            saveCampaign(userPaths().campaignFile, campaign, saveError);
            outcomeNoted = true;
            if (log)
            {
                log << "Campaign points " << campaign.points << " wins " << campaign.wins << " losses "
                    << campaign.losses << "\n";
            }
        }
        if (!finished)
        {
            outcomeNoted = false;
        }
        Mesh hiddenAircraft;
        frame.aircraft = playerDraw;
        if (!classic && cameraMode == 2)
        {
            frame.aircraft = &hiddenAircraft;
            frame.props = nullptr;
            // The 3D cockpit mesh sat on the horizon in front of the nose camera.
            // Instruments are the screen-space panel only.
            frame.cockpit = nullptr;
            frame.needles = nullptr;
            int ammo = fight.active ? fight.playerAmmo : 200;
            int ammoMax = fight.active ? fight.ammoMax : 200;
            float aspect = pixelsH > 0 ? static_cast<float>(pixelsW) / static_cast<float>(pixelsH) : (16.f / 9.f);
            gaugeMesh = makeGaugeOverlay(static_cast<Era>(era), state, ammo, ammoMax, aspect);
            frame.gauges = &gaugeMesh;
        }

        const float scale = 2.4f;
        float y = 22.f;
        auto line = [&frame, &y](const std::string& text, float r, float g, float b)
        {
            HudLine hud;
            hud.x = 24.f;
            hud.y = y;
            hud.text = text;
            hud.r = r;
            hud.g = g;
            hud.b = b;
            frame.hud.push_back(hud);
            y += 20.f;
        };
        if (!classic && cameraMode == 2)
        {
            auto caption = [&](const char* text, float ndcX, float ndcY, float r, float g, float b)
            {
                HudLine mark;
                mark.text = text;
                mark.x = (ndcX * 0.5f + 0.5f) * static_cast<float>(pixelsW) - measureText(text, scale) * 0.5f;
                mark.y = (1.f - (ndcY * 0.5f + 0.5f)) * static_cast<float>(pixelsH);
                mark.r = r;
                mark.g = g;
                mark.b = b;
                frame.hud.push_back(mark);
            };
            caption("IAS", -0.72f, -0.56f, 0.95f, 0.9f, 0.7f);
            caption("ALT", -0.42f, -0.56f, 0.95f, 0.9f, 0.7f);
            caption("HDG", 0.42f, -0.56f, 0.95f, 0.9f, 0.7f);
            caption("TURN", 0.72f, -0.56f, 0.95f, 0.9f, 0.7f);
            caption("VSI", -0.72f, -0.76f, 0.9f, 0.86f, 0.65f);
            caption("RPM", -0.42f, -0.76f, 0.9f, 0.86f, 0.65f);
            caption("G", 0.f, -0.76f, 0.9f, 0.86f, 0.65f);
            caption("FUEL", 0.42f, -0.76f, 0.9f, 0.86f, 0.65f);
            caption("AMMO", 0.72f, -0.76f, 0.9f, 0.86f, 0.65f);
            bool lowFuel = state.fuel < 0.15f;
            bool lowAmmo = fight.active && fight.ammoMax > 0 && fight.playerAmmo * 5 < fight.ammoMax;
            bool damaged = fight.active && fight.playerHp < 80.f;
            caption("STALL", -0.30f, -0.50f, state.stalled ? 1.f : 0.45f, state.stalled ? 0.25f : 0.4f, 0.3f);
            caption("G", -0.16f, -0.50f, state.gLoad > 7.5f ? 1.f : 0.55f, state.gLoad > 7.5f ? 0.75f : 0.5f, 0.2f);
            caption("FUEL", -0.02f, -0.50f, lowFuel ? 1.f : 0.45f, lowFuel ? 0.75f : 0.4f, 0.2f);
            caption("AMMO", 0.14f, -0.50f, lowAmmo ? 1.f : 0.45f, lowAmmo ? 0.3f : 0.4f, 0.25f);
            caption("DMG", 0.28f, -0.50f, damaged ? 1.f : 0.35f, damaged ? 0.35f : 0.32f, 0.28f);
        }
        auto labeled = [](const char* name, const std::string& value)
        {
            std::string label = name;
            while (label.size() < 3)
            {
                label.push_back(' ');
            }
            return label + "  " + value;
        };

        if (stickMenu)
        {
            line("STICK SETUP  F2 SAVES", 0.95f, 0.9f, 0.55f);
            line(input.stickConnected() ? input.stickName() : "NO STICK CONNECTED", 0.86f, 0.95f, 0.78f);
            const char* rows[] = {
                "ROLL", "PITCH", "YAW", "THROTTLE", "FIRE", "VIEW", "PAUSE", "RESET", "MISSION",
                "KB PITCH", "PAD PITCH", "STICK PITCH"};
            AxisTune tunes[] = {
                input.stickProfile().roll,
                input.stickProfile().pitch,
                input.stickProfile().yaw,
                input.stickProfile().throttle};
            int buttons[] = {
                input.stickProfile().buttonFire,
                input.stickProfile().buttonView,
                input.stickProfile().buttonPause,
                input.stickProfile().buttonReset,
                input.stickProfile().buttonMission};
            const bool prefer[] = {
                input.invertPitchKeyboard(), input.invertPitchGamepad(), input.invertPitchStick()};
            for (int row = 0; row < 12; ++row)
            {
                std::string text = (row == stickRow ? "> " : "  ");
                text += rows[row];
                if (row >= 9)
                {
                    text += prefer[row - 9] ? " INVERTED" : " NORMAL";
                }
                else if (row < 4)
                {
                    text += " AXIS " + std::to_string(tunes[row].index);
                    text += tunes[row].invert ? " INV" : "    ";
                    text += " DZ " + oneDecimal(tunes[row].deadzone * 100.f);
                    text += " CURVE " + oneDecimal(tunes[row].curve);
                    if (tunes[row].index >= 0)
                    {
                        text += " RAW " + oneDecimal(input.stickRawAxis(tunes[row].index));
                    }
                }
                else
                {
                    text += " BUTTON " + std::to_string(buttons[row - 4]);
                }
                line(text, row == stickRow ? 0.95f : 0.75f, 0.9f, 0.55f);
            }
            line("ARROWS BIND   I AXIS INVERT   LEFT RIGHT PREFERENCE", 0.7f, 0.75f, 0.68f);
            line(pathToUtf8(input.stickConfigPath()), 0.55f, 0.6f, 0.55f);
        }
        else if (!cleanHud)
        {
            line(aircraft.name + "  " + std::string(kCameraName[cameraMode]), 0.93f, 0.94f, 0.90f);
        line(labeled("IAS", whole(state.indicatedMps * 1.943844f) + " KT"), 0.86f, 0.95f, 0.78f);
        line(labeled("ALT", whole(state.position.y * 3.28084f) + " FT"), 0.86f, 0.95f, 0.78f);
        line(labeled("HDG", threeDigits(static_cast<int>(std::lround(headingDegrees(state))))), 0.86f, 0.95f, 0.78f);
        line(labeled("V/S", signedWhole(state.velocity.y * 196.8504f) + " FPM"), 0.86f, 0.95f, 0.78f);
        float aoaDeg = state.alphaRad * 180.f / kPi;
        line(labeled("AOA", oneDecimal(aoaDeg) + " DEG"), state.stalled ? 0.95f : 0.86f, state.stalled ? 0.35f : 0.95f, state.stalled ? 0.25f : 0.78f);
        line(labeled("G", oneDecimal(state.gLoad)), 0.86f, 0.95f, 0.78f);
        line(labeled("THR", whole(state.throttle * 100.f) + " %"), 0.86f, 0.95f, 0.78f);
        if (state.stalled)
        {
            line("STALL", 0.95f, 0.30f, 0.20f);
        }
        if (state.onGround)
        {
            line("ON GROUND", 0.95f, 0.86f, 0.45f);
        }
        if (paused)
        {
            line("PAUSED", 0.95f, 0.86f, 0.45f);
        }
        if (fight.active)
        {
            line(fight.title, 0.95f, 0.9f, 0.7f);
            if (replaying)
            {
                line("REPLAY  F5 LIVE", 0.95f, 0.86f, 0.45f);
            }
            line(
                "YOU " + whole(fight.playerHp) + "   " + fight.banditName + " " + whole(fight.banditHp),
                0.95f,
                0.55f,
                0.4f);
            if (fight.won)
            {
                line("BANDIT DOWN", 0.95f, 0.9f, 0.4f);
                line("DEBRIEF  HP " + whole(fight.playerHp) + "  AMMO " + whole((float)fight.playerAmmo) + "  SCORE " +
                         std::to_string(lastScore),
                    0.9f, 0.88f, 0.6f);
                line("CAMPAIGN " + std::to_string(campaign.points) + "  W" + std::to_string(campaign.wins) + " L" +
                         std::to_string(campaign.losses),
                    0.9f, 0.88f, 0.6f);
            }
            if (fight.lost)
            {
                line("YOU ARE DOWN", 0.95f, 0.3f, 0.22f);
                if (!fight.won)
                {
                    line("CAMPAIGN " + std::to_string(campaign.points) + "  W" + std::to_string(campaign.wins) + " L" +
                             std::to_string(campaign.losses),
                        0.95f, 0.55f, 0.4f);
                }
            }
        }
        else
        {
            line("GUNS LIVE   M DRILL", 0.7f, 0.72f, 0.68f);
        }
        }
        if (cleanHud && fight.active && fight.won)
        {
            line("BANDIT DOWN", 0.95f, 0.9f, 0.4f);
        }
        if (cleanHud && fight.active && fight.lost)
        {
            line("YOU ARE DOWN", 0.95f, 0.3f, 0.22f);
        }
        if (fight.active)
        {
            Mat4 projection = Mat4::perspective(60.f * kPi / 180.f, pixelsH > 0 ? static_cast<float>(pixelsW) / pixelsH : 1.f, 0.2f, 40000.f);
            Mat4 view = Mat4::lookAt(eye, target, up);
            Mat4 viewProjection = Mat4::multiply(projection, view);
            Vec3 forward = normalize(target - eye);
            for (const Fx& fx : fight.effects)
            {
                if (fx.kind != 6 || fx.life <= 0.f || fx.text.empty())
                {
                    continue;
                }
                if (dot(fx.position - eye, forward) < 2.f)
                {
                    continue;
                }
                Vec3 clip = viewProjection.transformPoint(fx.position);
                if (clip.x < -1.2f || clip.x > 1.2f || clip.y < -1.2f || clip.y > 1.2f)
                {
                    continue;
                }
                HudLine floater;
                floater.text = fx.text;
                floater.x = (clip.x * 0.5f + 0.5f) * static_cast<float>(pixelsW);
                floater.y = (1.f - (clip.y * 0.5f + 0.5f)) * static_cast<float>(pixelsH);
                floater.r = fx.color.x;
                floater.g = fx.color.y;
                floater.b = fx.color.z;
                frame.hud.push_back(floater);
            }
        }

        if (missionMenu)
        {
            line("MISSIONS", 0.95f, 0.92f, 0.62f);
            line("UP DOWN ENTER  M DRILL  [ ] FOES  , . ERA  N PLANE  B BUILD", 0.82f, 0.84f, 0.78f);
            line(std::string("BUILD ") + flyableDisplayName(buildEra * 2 + buildPilot) + " vs " +
                     flyableDisplayName(buildEra * 2 + (1 - buildPilot)) + "  FOES " + std::to_string(buildFoes),
                0.9f, 0.8f, 0.45f);
            line("CAMPAIGN " + std::to_string(campaign.points) + "  W" + std::to_string(campaign.wins) + " L" +
                     std::to_string(campaign.losses),
                0.82f, 0.84f, 0.78f);
            const int count = static_cast<int>(missionList.size());
            int start = missionRow - 5;
            if (start < 0)
            {
                start = 0;
            }
            const int end = std::min(count, start + 12);
            for (int i = start; i < end; ++i)
            {
                const MissionListing& row = missionList[static_cast<std::size_t>(i)];
                std::string text = (i == missionRow) ? "> " : "  ";
                text += row.eraLabel;
                text += "  ";
                text += row.plane;
                text += "  ";
                text += row.title;
                if (!row.playable)
                {
                    text += "  NO FIGHT";
                }
                float bright = (i == missionRow) ? 0.96f : 0.72f;
                line(text, bright, bright, row.playable ? bright * 0.9f : 0.45f);
            }
        }
        else if (!cleanHud)
        {
        std::string status = dataLine(report);
        HudLine right;
        right.text = status;
        right.x = static_cast<float>(pixelsW) - measureText(status, scale) - 24.f;
        right.y = 22.f;
        right.r = 0.78f;
        right.g = 0.82f;
        right.b = 0.75f;
        frame.hud.push_back(right);

        std::string hint = classic ? "CLASSIC  L LOOK" : "MODERN  L LOOK";
        hint += fight.fromInstall ? "   C COCKPIT   T TIME   K CLEAN" : "   M DRILL   C COCKPIT   T TIME   K CLEAN";
        if (help)
        {
            hint = "? OR H HELP  F2 STICK  F5 REPLAY  ESC QUIT";
        }
        HudLine bottom;
        bottom.text = hint;
        const bool nosePanel = !classic && cameraMode == 2;
        bottom.x = nosePanel ? static_cast<float>(pixelsW) - measureText(hint, scale) - 24.f : 24.f;
        bottom.y = nosePanel ? 46.f : static_cast<float>(pixelsH) - 36.f;
        bottom.r = 0.82f;
        bottom.g = 0.84f;
        bottom.b = 0.78f;
        frame.hud.push_back(bottom);
        if (!input.padName().empty())
        {
            HudLine pad;
            pad.text = "PAD " + input.padName();
            pad.x = nosePanel ? bottom.x : 24.f;
            pad.y = nosePanel ? 68.f : static_cast<float>(pixelsH) - 58.f;
            pad.r = 0.62f;
            pad.g = 0.70f;
            pad.b = 0.62f;
            frame.hud.push_back(pad);
        }
        }

        if (help)
        {
            const char* helpLines[] = {
                "LEFT STICK PITCH ROLL   STICK BACK NOSE UP   I INVERTS",
                "RT THROTTLE UP   LT THROTTLE DOWN",
                "LB RB RUDDER   RIGHT STICK ALSO YAWS",
                "A FIRE   Y CAMERA   X ERA   B RESET",
                "? OR H OR VIEW  HELP   START PAUSE",
                "DPAD LEFT RIGHT TIME   UP HUD   DOWN CLASSIC",
                "F2 REMAPS A FLIGHT STICK   STICK.CFG OVERRIDES",
            };
            float helpY = static_cast<float>(pixelsH) - 168.f;
            for (const char* helpLine : helpLines)
            {
                HudLine row;
                row.text = helpLine;
                row.x = 24.f;
                row.y = helpY;
                row.r = 0.93f;
                row.g = 0.9f;
                row.b = 0.62f;
                frame.hud.push_back(row);
                helpY += 18.f;
            }
        }

        if (controllerToastLeft > 0.f)
        {
            controllerToastLeft -= static_cast<float>(shownDt);
            HudLine toast;
            toast.text = controllerToast;
            toast.x = (static_cast<float>(pixelsW) - measureText(controllerToast, scale)) * 0.5f;
            toast.y = 8.f;
            toast.r = 0.95f;
            toast.g = 0.92f;
            toast.b = 0.55f;
            frame.hud.push_back(toast);
        }

        renderer.draw(frame);
        ++frameIndex;
        if (!config.screenshotPath.empty() && frameIndex >= config.screenshotFrame)
        {
            std::vector<std::uint8_t> rgb;
            int shotW = 0;
            int shotH = 0;
            if (!renderer.readPixels(rgb, shotW, shotH, error) || !writePpm(config.screenshotPath, rgb, shotW, shotH, error))
            {
                std::cerr << error << "\n";
                failed = true;
            }
            else
            {
                std::cout << "Wrote " << config.screenshotPath << " (" << shotW << "x" << shotH << ")\n";
            }
            break;
        }
    }

    renderer.shutdown();
    audio.stop();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return failed ? 1 : 0;
}

} // namespace yeager
