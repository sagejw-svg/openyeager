// SPDX-License-Identifier: GPL-3.0-or-later
#include "Input.h"

#include <algorithm>
#include <iostream>

namespace yeager
{
namespace
{

float deadzone(float value, float zone)
{
    float magnitude = value < 0.f ? -value : value;
    if (magnitude < zone)
    {
        return 0.f;
    }
    float sign = value < 0.f ? -1.f : 1.f;
    return sign * (magnitude - zone) / (1.f - zone);
}

} // namespace

Input::Input()
    : m_pad(nullptr)
    , m_padId(0)
    , m_stick(nullptr)
    , m_stickId(0)
    , m_sticks(builtinStickFile())
    , m_profile(profileForDevice(m_sticks, ""))
    , m_quit(false)
    , m_pauseEdge(false)
    , m_resetEdge(false)
    , m_cameraEdge(false)
    , m_helpEdge(false)
    , m_missionEdge(false)
    , m_stickSetupEdge(false)
    , m_prevPause(false)
    , m_prevReset(false)
    , m_prevCamera(false)
    , m_prevHelp(false)
    , m_prevMission(false)
    , m_prevStickSetup(false)
    , m_prevQuitKey(false)
{
}

Input::~Input()
{
    if (m_pad)
    {
        SDL_CloseGamepad(m_pad);
        m_pad = nullptr;
    }
    closeJoystick();
}

void Input::loadStickConfig(const std::filesystem::path& path)
{
    m_stickPath = path;
    if (!std::filesystem::exists(path))
    {
        std::cout << "Stick config: built-in defaults (no " << pathToUtf8(path) << " yet)\n";
        return;
    }
    Result<StickFile> loaded = loadStickFile(path);
    if (!loaded.ok())
    {
        std::cout << "Stick config ignored: " << loaded.error << "\n";
        return;
    }
    m_sticks = std::move(loaded.value);
    m_profile = profileForDevice(m_sticks, m_stickName);
    std::cout << "Stick config: " << pathToUtf8(path) << "\n";
}

bool Input::preferAsStick(const char* name) const
{
    if (name == nullptr)
    {
        return false;
    }
    std::string text = name;
    for (char& ch : text)
    {
        if (ch >= 'A' && ch <= 'Z')
        {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return text.find("extreme 3d") != std::string::npos || text.find("t.16000") != std::string::npos ||
           text.find("t16000") != std::string::npos || text.find("hotas") != std::string::npos ||
           text.find("joystick") != std::string::npos || text.find("flight stick") != std::string::npos;
}

void Input::closeJoystick()
{
    if (m_stick)
    {
        SDL_CloseJoystick(m_stick);
        m_stick = nullptr;
    }
    m_stickName.clear();
    m_prevStickButtons.clear();
}

void Input::considerJoystick(SDL_JoystickID id)
{
    if (m_stick)
    {
        return;
    }
    const char* name = SDL_GetJoystickNameForID(id);
    if (SDL_IsGamepad(id) && !preferAsStick(name))
    {
        return;
    }
    if (m_pad && m_padId == id)
    {
        SDL_CloseGamepad(m_pad);
        m_pad = nullptr;
        m_padName.clear();
    }
    m_stick = SDL_OpenJoystick(id);
    if (!m_stick)
    {
        return;
    }
    m_stickId = id;
    const char* opened = SDL_GetJoystickName(m_stick);
    m_stickName = opened ? opened : (name ? name : "joystick");
    m_profile = profileForDevice(m_sticks, m_stickName);
    m_prevStickButtons.assign(static_cast<std::size_t>(std::max(0, SDL_GetNumJoystickButtons(m_stick))), false);
    std::cout << "Flight stick: " << m_stickName << "  profile " << m_profile.name << "  axes "
              << SDL_GetNumJoystickAxes(m_stick) << "\n";
}

void Input::openAttached()
{
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (!ids)
    {
        return;
    }
    if (count > 0 && !m_pad)
    {
        m_pad = SDL_OpenGamepad(ids[0]);
        m_padId = ids[0];
        const char* name = m_pad ? SDL_GetGamepadName(m_pad) : nullptr;
        m_padName = name ? name : "gamepad";
    }
    SDL_free(ids);

    int sticks = 0;
    SDL_JoystickID* joyIds = SDL_GetJoysticks(&sticks);
    if (joyIds)
    {
        for (int i = 0; i < sticks && !m_stick; ++i)
        {
            considerJoystick(joyIds[i]);
        }
        SDL_free(joyIds);
    }
}

void Input::handle(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_QUIT)
    {
        m_quit = true;
    }
    else if (event.type == SDL_EVENT_JOYSTICK_ADDED)
    {
        considerJoystick(event.jdevice.which);
    }
    else if (event.type == SDL_EVENT_JOYSTICK_REMOVED)
    {
        if (m_stick && event.jdevice.which == m_stickId)
        {
            closeJoystick();
            std::cout << "Flight stick removed\n";
        }
    }
    else if (event.type == SDL_EVENT_GAMEPAD_ADDED)
    {
        if (m_stick && event.gdevice.which == m_stickId)
        {
            return;
        }
        if (!m_pad)
        {
            m_pad = SDL_OpenGamepad(event.gdevice.which);
            m_padId = event.gdevice.which;
            const char* name = m_pad ? SDL_GetGamepadName(m_pad) : nullptr;
            m_padName = name ? name : "gamepad";
        }
    }
    else if (event.type == SDL_EVENT_GAMEPAD_REMOVED)
    {
        if (m_pad && event.gdevice.which == m_padId)
        {
            SDL_CloseGamepad(m_pad);
            m_pad = nullptr;
            m_padName.clear();
        }
    }
}

bool Input::key(SDL_Scancode scancode) const
{
    int count = 0;
    const bool* state = SDL_GetKeyboardState(&count);
    if (!state || scancode < 0 || static_cast<int>(scancode) >= count)
    {
        return false;
    }
    return state[scancode];
}

float Input::axis(SDL_GamepadAxis which) const
{
    if (!m_pad)
    {
        return 0.f;
    }
    float raw = static_cast<float>(SDL_GetGamepadAxis(m_pad, which)) / 32767.f;
    if (raw > 1.f)
    {
        raw = 1.f;
    }
    if (raw < -1.f)
    {
        raw = -1.f;
    }
    if (which == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || which == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
    {
        if (raw < 0.f)
        {
            raw = 0.f;
        }
        return deadzone(raw, 0.08f);
    }
    return deadzone(raw, 0.16f);
}

bool Input::button(SDL_GamepadButton which) const
{
    if (!m_pad)
    {
        return false;
    }
    return SDL_GetGamepadButton(m_pad, which);
}

void Input::sample()
{
    float pitch = 0.f;
    float roll = 0.f;
    float yaw = 0.f;
    float throttle = 0.f;

    if (key(SDL_SCANCODE_S) || key(SDL_SCANCODE_DOWN))
    {
        pitch += 1.f;
    }
    if (key(SDL_SCANCODE_W) || key(SDL_SCANCODE_UP))
    {
        pitch -= 1.f;
    }
    if (key(SDL_SCANCODE_A) || key(SDL_SCANCODE_LEFT))
    {
        roll -= 1.f;
    }
    if (key(SDL_SCANCODE_D) || key(SDL_SCANCODE_RIGHT))
    {
        roll += 1.f;
    }
    if (key(SDL_SCANCODE_Q))
    {
        yaw -= 1.f;
    }
    if (key(SDL_SCANCODE_E))
    {
        yaw += 1.f;
    }
    if (key(SDL_SCANCODE_X) || key(SDL_SCANCODE_EQUALS) || key(SDL_SCANCODE_PAGEUP) || key(SDL_SCANCODE_LSHIFT) ||
        key(SDL_SCANCODE_RSHIFT))
    {
        throttle += 0.45f;
    }
    if (key(SDL_SCANCODE_Z) || key(SDL_SCANCODE_MINUS) || key(SDL_SCANCODE_PAGEDOWN) || key(SDL_SCANCODE_LCTRL) ||
        key(SDL_SCANCODE_RCTRL))
    {
        throttle -= 0.45f;
    }

    float padPitch = axis(SDL_GAMEPAD_AXIS_LEFTY);
    float padRoll = axis(SDL_GAMEPAD_AXIS_LEFTX);
    float padYaw = axis(SDL_GAMEPAD_AXIS_RIGHTX);
    if (padPitch != 0.f)
    {
        pitch = padPitch;
    }
    if (padRoll != 0.f)
    {
        roll = padRoll;
    }
    if (padYaw != 0.f)
    {
        yaw = padYaw;
    }
    if (button(SDL_GAMEPAD_BUTTON_DPAD_DOWN))
    {
        pitch = 1.f;
    }
    if (button(SDL_GAMEPAD_BUTTON_DPAD_UP))
    {
        pitch = -1.f;
    }
    if (button(SDL_GAMEPAD_BUTTON_DPAD_LEFT))
    {
        roll = -1.f;
    }
    if (button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT))
    {
        roll = 1.f;
    }
    throttle += axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) * 0.55f;
    throttle -= axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) * 0.55f;
    if (button(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))
    {
        throttle += 0.45f;
    }
    if (button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
    {
        throttle -= 0.45f;
    }

    bool stickFire = false;
    bool stickPause = false;
    bool stickReset = false;
    bool stickCamera = false;
    bool stickMission = false;
    if (m_stick)
    {
        const int axes = SDL_GetNumJoystickAxes(m_stick);
        auto shaped = [&](const AxisTune& tune, bool throttleAxis) -> float
        {
            if (tune.index < 0 || tune.index >= axes)
            {
                return 0.f;
            }
            float raw = clampf(static_cast<float>(SDL_GetJoystickAxis(m_stick, tune.index)) / 32767.f, -1.f, 1.f);
            return throttleAxis ? shapeThrottleAxis(raw, tune) : shapeCenteredAxis(raw, tune);
        };
        float stickPitch = shaped(m_profile.pitch, false);
        float stickRoll = shaped(m_profile.roll, false);
        float stickYaw = shaped(m_profile.yaw, false);
        if (m_profile.pitch.index >= 0)
        {
            pitch = stickPitch;
        }
        if (m_profile.roll.index >= 0)
        {
            roll = stickRoll;
        }
        if (m_profile.yaw.index >= 0)
        {
            yaw = stickYaw;
        }
        if (m_profile.throttle.index >= 0 && m_profile.throttle.index < axes)
        {
            m_flight.throttleAbsolute = true;
            m_flight.throttle = shaped(m_profile.throttle, true);
            throttle = 0.f;
        }
        else
        {
            m_flight.throttleAbsolute = false;
        }
        const int buttons = SDL_GetNumJoystickButtons(m_stick);
        if (static_cast<int>(m_prevStickButtons.size()) != buttons)
        {
            m_prevStickButtons.assign(static_cast<std::size_t>(std::max(0, buttons)), false);
        }
        auto down = [&](int index) -> bool
        {
            return index >= 0 && index < buttons && SDL_GetJoystickButton(m_stick, index);
        };
        stickFire = down(m_profile.buttonFire);
        stickPause = down(m_profile.buttonPause);
        stickReset = down(m_profile.buttonReset);
        stickCamera = down(m_profile.buttonView);
        stickMission = down(m_profile.buttonMission);
    }
    else
    {
        m_flight.throttleAbsolute = false;
    }

    m_flight.pitch = clampf(pitch, -1.f, 1.f);
    m_flight.roll = clampf(roll, -1.f, 1.f);
    m_flight.yaw = clampf(yaw, -1.f, 1.f);
    m_flight.throttleRate = throttle;
    m_flight.fire = key(SDL_SCANCODE_SPACE) || button(SDL_GAMEPAD_BUTTON_SOUTH) || stickFire;

    bool pause = key(SDL_SCANCODE_P) || button(SDL_GAMEPAD_BUTTON_START) || stickPause;
    bool reset = key(SDL_SCANCODE_R) || button(SDL_GAMEPAD_BUTTON_EAST) || stickReset;
    bool camera = key(SDL_SCANCODE_C) || button(SDL_GAMEPAD_BUTTON_NORTH) || stickCamera;
    bool help = key(SDL_SCANCODE_H) || key(SDL_SCANCODE_F1) || button(SDL_GAMEPAD_BUTTON_WEST);
    bool mission = key(SDL_SCANCODE_M) || stickMission;
    bool setup = key(SDL_SCANCODE_F2);
    bool quitKey = key(SDL_SCANCODE_ESCAPE) || button(SDL_GAMEPAD_BUTTON_BACK);
    m_pauseEdge = pause && !m_prevPause;
    m_resetEdge = reset && !m_prevReset;
    m_cameraEdge = camera && !m_prevCamera;
    m_helpEdge = help && !m_prevHelp;
    m_missionEdge = mission && !m_prevMission;
    m_stickSetupEdge = setup && !m_prevStickSetup;
    if (quitKey && !m_prevQuitKey)
    {
        m_quit = true;
    }
    m_prevPause = pause;
    m_prevReset = reset;
    m_prevCamera = camera;
    m_prevHelp = help;
    m_prevMission = mission;
    m_prevStickSetup = setup;
    m_prevQuitKey = quitKey;
}

float Input::readStickAxis(int index) const
{
    if (!m_stick || index < 0 || index >= SDL_GetNumJoystickAxes(m_stick))
    {
        return 0.f;
    }
    return clampf(static_cast<float>(SDL_GetJoystickAxis(m_stick, index)) / 32767.f, -1.f, 1.f);
}

PilotInput Input::flight() const
{
    return m_flight;
}

bool Input::quit() const
{
    return m_quit;
}

bool Input::pauseEdge() const
{
    return m_pauseEdge;
}

bool Input::resetEdge() const
{
    return m_resetEdge;
}

bool Input::cameraEdge() const
{
    return m_cameraEdge;
}

bool Input::helpEdge() const
{
    return m_helpEdge;
}

bool Input::missionEdge() const
{
    return m_missionEdge;
}

const std::string& Input::padName() const
{
    return m_padName;
}

bool Input::stickSetupEdge() const
{
    return m_stickSetupEdge;
}

bool Input::stickConnected() const
{
    return m_stick != nullptr;
}

const std::string& Input::stickName() const
{
    return m_stickName;
}

int Input::stickAxisCount() const
{
    return m_stick ? SDL_GetNumJoystickAxes(m_stick) : 0;
}

float Input::stickRawAxis(int index) const
{
    return readStickAxis(index);
}

const StickProfile& Input::stickProfile() const
{
    return m_profile;
}

void Input::setStickProfile(const StickProfile& profile)
{
    m_profile = profile;
    bool replaced = false;
    for (StickProfile& existing : m_sticks.profiles)
    {
        if (existing.name == profile.name)
        {
            existing = profile;
            replaced = true;
            break;
        }
    }
    if (!replaced)
    {
        m_sticks.profiles.push_back(profile);
    }
}

bool Input::saveStickConfig(std::string& error)
{
    if (m_stickPath.empty())
    {
        m_stickPath = std::filesystem::current_path() / "stick.cfg";
    }
    return saveStickFile(m_stickPath, m_sticks, error);
}

const std::filesystem::path& Input::stickConfigPath() const
{
    return m_stickPath;
}

} // namespace yeager
