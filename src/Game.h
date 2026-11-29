// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace yeager
{

struct GameConfig
{
    int width;
    int height;
    std::string dataDir;
    std::string aircraftPath;
    std::string screenshotPath;
    int screenshotFrame;
    bool vsync;
    bool drill;
    bool classic;
    bool holdFire;
    int camera;
    float hour;
    std::string exeDirectory;
    std::string logPath;
    std::string stickPath;
    bool invertPitchKeyboard;
    bool invertPitchGamepad;
    bool invertPitchStick;

    GameConfig()
        : width(1280)
        , height(720)
        , screenshotFrame(120)
        , vsync(true)
        , drill(false)
        , classic(false)
        , holdFire(false)
        , camera(0)
        , hour(11.f)
        , invertPitchKeyboard(false)
        , invertPitchGamepad(false)
        , invertPitchStick(false)
    {
    }
};

int runGame(const GameConfig& config);

} // namespace yeager
