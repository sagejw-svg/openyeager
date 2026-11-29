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
    std::string exeDirectory;

    GameConfig()
        : width(1280)
        , height(720)
        , screenshotFrame(120)
        , vsync(true)
    {
    }
};

int runGame(const GameConfig& config);

} // namespace yeager
