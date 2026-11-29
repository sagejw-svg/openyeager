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
    std::string exeDirectory;

    GameConfig()
        : width(1280)
        , height(720)
        , screenshotFrame(120)
        , vsync(true)
        , drill(false)
    {
    }
};

int runGame(const GameConfig& config);

} // namespace yeager
