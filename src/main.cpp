// SPDX-License-Identifier: GPL-3.0-or-later
#include "Aircraft.h"
#include "Audio.h"
#include "Playtest.h"
#include "DataFolderDialog.h"
#include "FlightModel.h"
#include "Game.h"
#include "UserPaths.h"

#include <SDL3/SDL_main.h>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

namespace
{

std::string exeDirectoryOf(const char* argv0)
{
    if (!argv0)
    {
        return {};
    }
    std::error_code error;
    std::filesystem::path absolute = std::filesystem::absolute(yeager::pathFromUtf8(argv0), error);
    if (error)
    {
        return {};
    }
    return yeager::pathToUtf8(absolute.parent_path());
}

void printHelp()
{
    const yeager::UserPaths paths = yeager::userPaths();
    std::cout
        << "Open Yeager " << yeager::kAppVersion << "\n"
        << "Unofficial clean-room sandbox inspired by Chuck Yeager's Air Combat.\n\n"
        << "  open-yeager [--data DIR] [--aircraft FILE] [--drill]\n"
        << "               [--classic] [--hour H] [--camera 0|1|2] [--fire]\n"
        << "               [--width N] [--height N]\n"
        << "               [--screenshot FILE] [--frames N]\n"
        << "               [--headless --seconds N]\n\n"
        << "With no --data folder the built-in Arrow still flies. A saved folder in\n"
        << yeager::pathToUtf8(paths.configFile) << "\n"
        << "is used when --data is omitted. --data overrides that file for one run.\n"
        << "--drill or M starts a one-bandit fight. With a DOS v1.0 folder, the first\n"
        << "easy historic mission that names an opponent is loaded from the libraries.\n"
        << "--classic starts on the flat field. --hour is 0..24. --camera 2 is the nose.\n"
        << "--fire holds the trigger for a screenshot.\n"
        << "The log and stick.cfg are written under " << yeager::pathToUtf8(paths.directory) << ".\n\n"
        << "Keyboard: S/Down stick back, W/Up stick forward, A/D bank, Q/E rudder,\n"
        << "Z/X throttle, Space guns, C camera, L classic look, T time of day,\n"
        << "K clean HUD, V cockpit era, P pause, R reset, M drill, F2 stick, H or ? help.\n"
        << "Sound: F6/F7 master volume, F8 mute. G launches a missile in Korea or Vietnam.\n"
        << "I toggles pitch invert for keyboard, gamepad, and stick together. Default is\n"
        << "stick back = nose up. F2 sets each device on its own. Saved in open-yeager.cfg.\n"
        << "Mission list: [ ] enemy count, comma/period era, N swaps which plane you fly, B starts.\n"
        << "Era pairs: P-51D/Fw 190, F-86/MiG-15, F-4E/MiG-21. Published figures, not the 1991 tables.\n"
        << "A finished fight adds a sandbox score: a win is 100 plus HP left. Saved in campaign.txt.\n"
        << "F5 replays the last minute and a half of the current fight. F5 again returns to live.\n"
        << "Xbox pad, no setup: left stick pitch/roll with stick back = nose up,\n"
        << "right trigger throttle up, left trigger throttle down, bumpers rudder,\n"
        << "A fire, Y camera, X cockpit era, View/Back help, Start pause, B reset.\n"
        << "D-pad left/right changes the time, up toggles the HUD, down the classic field.\n"
        << "A flight stick and F2 / stick.cfg override the pad while that stick is in.\n";
}

bool takeValue(int argc, char** argv, int& index, const char* name, std::string& out)
{
    if (index + 1 >= argc)
    {
        std::cerr << name << " needs a value\n";
        return false;
    }
    ++index;
    out = argv[index];
    return true;
}

int runHeadless(const yeager::GameConfig& config, float seconds)
{
    std::filesystem::path aircraftPath = yeager::findAircraftFile(yeager::pathFromUtf8(config.exeDirectory), config.aircraftPath);
    yeager::AircraftDef aircraft = yeager::builtinArrow();
    if (!aircraftPath.empty())
    {
        yeager::Result<yeager::AircraftDef> loaded = yeager::loadAircraft(aircraftPath);
        if (!loaded.ok())
        {
            std::cerr << loaded.error << "\n";
            return 1;
        }
        aircraft = loaded.value;
    }

    yeager::FlightState state = yeager::makeStartState(aircraft);
    yeager::PilotInput handsOff;
    const float dt = 1.f / 120.f;
    const int steps = static_cast<int>(seconds / dt);
    for (int i = 0; i < steps; ++i)
    {
        yeager::stepFlight(state, aircraft, handsOff, dt);
    }
    std::cout << "headless " << aircraft.name << " t=" << seconds << "s"
              << " ias=" << state.indicatedMps << " alt=" << state.position.y << " hdg=" << yeager::headingDegrees(state)
              << " g=" << state.gLoad << "\n";
    if (!std::isfinite(state.position.y) || !std::isfinite(state.indicatedMps) || state.position.y < 20.f ||
        state.indicatedMps < 40.f || state.position.y > 8000.f)
    {
        std::cerr << "headless flight left the expected envelope\n";
        return 1;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    yeager::GameConfig config;
    config.exeDirectory = exeDirectoryOf(argc > 0 ? argv[0] : nullptr);
    bool headless = false;
    float seconds = 5.f;
    bool help = false;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h")
        {
            help = true;
        }
        else if (arg == "--headless")
        {
            headless = true;
        }
        else if (arg == "--playtest")
        {
            yeager::PlaytestReport report = yeager::runPlaytest();
            std::cout << report.text;
            return report.ok ? 0 : 1;
        }
        else if (arg == "--drill")
        {
            config.drill = true;
        }
        else if (arg == "--classic")
        {
            config.classic = true;
        }
        else if (arg == "--fire")
        {
            config.holdFire = true;
        }
        else if (arg == "--hour")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--hour", value))
            {
                return 1;
            }
            config.hour = std::stof(value);
        }
        else if (arg == "--camera")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--camera", value))
            {
                return 1;
            }
            config.camera = std::stoi(value);
        }
        else if (arg == "--data")
        {
            if (!takeValue(argc, argv, i, "--data", config.dataDir))
            {
                return 1;
            }
        }
        else if (arg == "--aircraft")
        {
            if (!takeValue(argc, argv, i, "--aircraft", config.aircraftPath))
            {
                return 1;
            }
        }
        else if (arg == "--screenshot")
        {
            if (!takeValue(argc, argv, i, "--screenshot", config.screenshotPath))
            {
                return 1;
            }
        }
        else if (arg == "--width")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--width", value))
            {
                return 1;
            }
            config.width = std::stoi(value);
        }
        else if (arg == "--height")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--height", value))
            {
                return 1;
            }
            config.height = std::stoi(value);
        }
        else if (arg == "--frames")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--frames", value))
            {
                return 1;
            }
            config.screenshotFrame = std::stoi(value);
        }
        else if (arg == "--audio-demo")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--audio-demo", value))
            {
                return 1;
            }
            std::string demoError;
            if (!yeager::writeAudioDemos(yeager::pathFromUtf8(value), demoError))
            {
                std::cerr << demoError << "\n";
                return 1;
            }
            std::cout << "Wrote audio demos to " << value << "\n";
            return 0;
        }
        else if (arg == "--seconds")
        {
            std::string value;
            if (!takeValue(argc, argv, i, "--seconds", value))
            {
                return 1;
            }
            seconds = std::stof(value);
        }
        else
        {
            std::cerr << "Unknown argument: " << arg << "\n";
            printHelp();
            return 1;
        }
    }

    if (help)
    {
        printHelp();
        return 0;
    }
    if (config.width < 320 || config.height < 240)
    {
        std::cerr << "Window size is too small\n";
        return 1;
    }
    if (headless)
    {
        return runHeadless(config, seconds);
    }

    const yeager::UserPaths paths = yeager::userPaths();
    std::string pathError;
    if (!yeager::ensureDirectory(paths.directory, pathError))
    {
        std::cerr << pathError << "\n";
    }
    config.logPath = yeager::pathToUtf8(paths.logFile);
    config.stickPath = yeager::pathToUtf8(paths.stickFile);

    if (config.dataDir.empty())
    {
        yeager::AppConfig saved;
        std::string configError;
        if (yeager::loadAppConfig(paths.configFile, saved, configError))
        {
            config.dataDir = saved.dataDir;
            if (!config.dataDir.empty())
            {
                std::cout << "Data folder: " << config.dataDir << "\n";
            }
            config.invertPitchKeyboard = saved.invertPitchKeyboard;
            config.invertPitchGamepad = saved.invertPitchGamepad;
            config.invertPitchStick = saved.invertPitchStick;
        }
        else if (!std::filesystem::exists(paths.configFile))
        {
            const yeager::DataFolderPrompt prompt = yeager::promptForDataFolder();
            if (prompt.choice == yeager::DataFolderChoice::Selected ||
                prompt.choice == yeager::DataFolderChoice::Cancelled)
            {
                yeager::AppConfig written;
                written.dataDir = prompt.path;
                std::string saveError;
                if (!yeager::saveAppConfig(paths.configFile, written, saveError))
                {
                    std::cerr << saveError << "\n";
                }
                config.dataDir = written.dataDir;
                if (prompt.choice == yeager::DataFolderChoice::Cancelled)
                {
                    std::cout << "No DOS data folder selected. The built-in Arrow will fly.\n"
                              << "Set the folder in " << yeager::pathToUtf8(paths.configFile) << "\n";
                }
                else
                {
                    std::cout << "Data folder: " << config.dataDir << "\n";
                }
            }
        }
        else
        {
            std::cerr << configError << "\n";
        }
    }

    return yeager::runGame(config);
}
