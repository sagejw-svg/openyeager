// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace yeager
{

// Axes are already dead-zoned. SDL left-stick Y is positive when the stick is
// pulled back, and positive pitch raises the nose, so that axis is not flipped.
struct GamepadFlightSample
{
    float leftX;
    float leftY;
    float rightX;
    float rightTrigger;
    float leftTrigger;
    bool leftBumper;
    bool rightBumper;

    GamepadFlightSample()
        : leftX(0.f)
        , leftY(0.f)
        , rightX(0.f)
        , rightTrigger(0.f)
        , leftTrigger(0.f)
        , leftBumper(false)
        , rightBumper(false)
    {
    }
};

struct GamepadFlight
{
    float pitch;
    float roll;
    float yaw;
    float throttleRate;
};

inline GamepadFlight flightFromGamepad(const GamepadFlightSample& pad)
{
    GamepadFlight out;
    out.pitch = pad.leftY;
    out.roll = pad.leftX;
    out.yaw = pad.rightX;
    if (pad.rightBumper)
    {
        out.yaw += 1.f;
    }
    if (pad.leftBumper)
    {
        out.yaw -= 1.f;
    }
    if (out.yaw > 1.f)
    {
        out.yaw = 1.f;
    }
    if (out.yaw < -1.f)
    {
        out.yaw = -1.f;
    }
    out.throttleRate = pad.rightTrigger - pad.leftTrigger;
    return out;
}

} // namespace yeager
