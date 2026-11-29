// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FlightModel.h"
#include "GamepadMap.h"
#include "StickConfig.h"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace yeager
{

class Input
{
public:
    Input();
    ~Input();

    void loadStickConfig(const std::filesystem::path& path);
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
    bool stickSetupEdge() const;
    bool eraEdge() const;
    bool timeForwardEdge() const;
    bool timeBackEdge() const;
    bool cleanHudEdge() const;
    bool classicEdge() const;
    // One-shot text for a controller that just appeared. Empty if nothing new.
    std::string takeControllerNotice();
    const std::string& padName() const;
    bool stickConnected() const;
    const std::string& stickName() const;
    int stickAxisCount() const;
    float stickRawAxis(int index) const;
    const StickProfile& stickProfile() const;
    void setStickProfile(const StickProfile& profile);
    void setPitchInvert(bool keyboard, bool gamepad, bool stick);
    bool invertPitchKeyboard() const;
    bool invertPitchGamepad() const;
    bool invertPitchStick() const;
    bool saveStickConfig(std::string& error);
    const std::filesystem::path& stickConfigPath() const;

private:
    float axis(SDL_GamepadAxis which) const;
    bool button(SDL_GamepadButton which) const;
    bool key(SDL_Scancode scancode) const;

    void considerJoystick(SDL_JoystickID id);
    void closeJoystick();
    bool preferAsStick(const char* name) const;
    float readStickAxis(int index) const;

    SDL_Gamepad* m_pad;
    SDL_JoystickID m_padId;
    std::string m_padName;
    SDL_Joystick* m_stick;
    SDL_JoystickID m_stickId;
    std::string m_stickName;
    StickFile m_sticks;
    StickProfile m_profile;
    std::filesystem::path m_stickPath;
    std::vector<bool> m_prevStickButtons;
    PilotInput m_flight;
    bool m_quit;
    bool m_pauseEdge;
    bool m_resetEdge;
    bool m_cameraEdge;
    bool m_helpEdge;
    bool m_missionEdge;
    bool m_stickSetupEdge;
    bool m_prevPause;
    bool m_prevReset;
    bool m_prevCamera;
    bool m_prevHelp;
    bool m_prevMission;
    bool m_eraEdge;
    bool m_timeForwardEdge;
    bool m_timeBackEdge;
    bool m_cleanHudEdge;
    bool m_classicEdge;
    bool m_prevEra;
    bool m_prevTimeForward;
    bool m_prevTimeBack;
    bool m_prevCleanHud;
    bool m_prevClassic;
    bool m_prevStickSetup;
    bool m_prevQuitKey;
    bool m_questionHelp;
    bool m_invertKeyboard;
    bool m_invertGamepad;
    bool m_invertStick;
    std::string m_controllerNotice;

    void openGamepad(SDL_JoystickID id);
};

} // namespace yeager
