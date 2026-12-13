// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Aircraft.h"

namespace yeager
{

// Pilot axes, not geometric ones. +pitch is stick back (nose up), +roll is
// stick right, +yaw is rudder right. throttleRate is fraction of full throttle
// per second and may be negative.
struct PilotInput
{
    float pitch;
    float roll;
    float yaw;
    float throttleRate;
    bool throttleAbsolute;
    float throttle;
    bool fire;
    bool missile;

    PilotInput()
        : pitch(0.f)
        , roll(0.f)
        , yaw(0.f)
        , throttleRate(0.f)
        , throttleAbsolute(false)
        , throttle(0.f)
        , fire(false)
        , missile(false)
    {
    }
};

struct FlightState
{
    Vec3 position;
    Vec3 velocity;
    Quat orientation;
    Vec3 omega;
    float throttle;
    float alphaRad;
    float betaRad;
    float gLoad;
    float indicatedMps;
    float fuel;
    bool stalled;
    bool onGround;
    // Downward speed, m/s, cancelled by the ground this step. Zero in the air.
    float impactMps;

    FlightState()
        : throttle(0.f)
        , alphaRad(0.f)
        , betaRad(0.f)
        , gLoad(1.f)
        , indicatedMps(0.f)
        , fuel(1.f)
        , stalled(false)
        , onGround(false)
        , impactMps(0.f)
    {
    }
};

FlightState makeStartState(const AircraftDef& aircraft);

// Fixed-step rigid-body-ish sandbox model. See docs/FLIGHT_MODEL.md.
void stepFlight(FlightState& state, const AircraftDef& aircraft, const PilotInput& input, float dt, float groundY = 0.f);

float headingDegrees(const FlightState& state);
float pitchDegrees(const FlightState& state);
// Positive is right wing down, degrees, from the body axes. Wraps at ±180.
float bankDegrees(const FlightState& state);

} // namespace yeager
