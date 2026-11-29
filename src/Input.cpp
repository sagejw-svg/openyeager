#include "Input.h"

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
    , m_quit(false)
    , m_pauseEdge(false)
    , m_resetEdge(false)
    , m_cameraEdge(false)
    , m_helpEdge(false)
    , m_missionEdge(false)
    , m_prevPause(false)
    , m_prevReset(false)
    , m_prevCamera(false)
    , m_prevHelp(false)
    , m_prevMission(false)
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
}

void Input::handle(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_QUIT)
    {
        m_quit = true;
    }
    else if (event.type == SDL_EVENT_GAMEPAD_ADDED)
    {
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

    m_flight.pitch = clampf(pitch, -1.f, 1.f);
    m_flight.roll = clampf(roll, -1.f, 1.f);
    m_flight.yaw = clampf(yaw, -1.f, 1.f);
    m_flight.throttleRate = throttle;
    m_flight.fire = key(SDL_SCANCODE_SPACE) || button(SDL_GAMEPAD_BUTTON_SOUTH);

    bool pause = key(SDL_SCANCODE_P) || button(SDL_GAMEPAD_BUTTON_START);
    bool reset = key(SDL_SCANCODE_R) || button(SDL_GAMEPAD_BUTTON_EAST);
    bool camera = key(SDL_SCANCODE_C) || button(SDL_GAMEPAD_BUTTON_NORTH);
    bool help = key(SDL_SCANCODE_H) || key(SDL_SCANCODE_F1) || button(SDL_GAMEPAD_BUTTON_WEST);
    bool mission = key(SDL_SCANCODE_M);
    bool quitKey = key(SDL_SCANCODE_ESCAPE) || button(SDL_GAMEPAD_BUTTON_BACK);
    m_pauseEdge = pause && !m_prevPause;
    m_resetEdge = reset && !m_prevReset;
    m_cameraEdge = camera && !m_prevCamera;
    m_helpEdge = help && !m_prevHelp;
    m_missionEdge = mission && !m_prevMission;
    if (quitKey && !m_prevQuitKey)
    {
        m_quit = true;
    }
    m_prevPause = pause;
    m_prevReset = reset;
    m_prevCamera = camera;
    m_prevHelp = help;
    m_prevMission = mission;
    m_prevQuitKey = quitKey;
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

} // namespace yeager
