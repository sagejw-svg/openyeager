#pragma once

#include "FlightModel.h"

#include <SDL3/SDL.h>

#include <string>

namespace yeager
{

class Input
{
public:
    Input();
    ~Input();

    void openAttached();
    void handle(const SDL_Event& event);
    void sample();

    PilotInput flight() const;
    bool quit() const;
    bool pauseEdge() const;
    bool resetEdge() const;
    bool cameraEdge() const;
    bool helpEdge() const;
    bool missionEdge() const;
    const std::string& padName() const;

private:
    float axis(SDL_GamepadAxis which) const;
    bool button(SDL_GamepadButton which) const;
    bool key(SDL_Scancode scancode) const;

    SDL_Gamepad* m_pad;
    SDL_JoystickID m_padId;
    std::string m_padName;
    PilotInput m_flight;
    bool m_quit;
    bool m_pauseEdge;
    bool m_resetEdge;
    bool m_cameraEdge;
    bool m_helpEdge;
    bool m_missionEdge;
    bool m_prevPause;
    bool m_prevReset;
    bool m_prevCamera;
    bool m_prevHelp;
    bool m_prevMission;
    bool m_prevQuitKey;
};

} // namespace yeager
