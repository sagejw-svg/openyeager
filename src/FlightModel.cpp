// SPDX-License-Identifier: GPL-3.0-or-later
#include "FlightModel.h"

namespace yeager
{
namespace
{

constexpr float kSeaLevelRho = 1.225f;
constexpr float kMaxSpeed = 420.f;
constexpr float kMaxRate = 6.f;

float airDensity(float altitudeM)
{
    if (altitudeM < 0.f)
    {
        altitudeM = 0.f;
    }
    return kSeaLevelRho * std::exp(-altitudeM / 8500.f);
}

bool finite3(Vec3 v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

} // namespace

FlightState makeStartState(const AircraftDef& aircraft)
{
    FlightState state;
    state.position = Vec3(-350.f, 220.f, 40.f);
    state.velocity = Vec3(150.f, 0.f, 0.f);
    state.orientation = Quat::identity();
    state.omega = Vec3(0.f, 0.f, 0.f);
    state.throttle = 0.34f;
    state.gLoad = 1.f;
    state.onGround = state.position.y <= aircraft.gearHeightM + 0.05f;
    return state;
}

void stepFlight(FlightState& state, const AircraftDef& aircraft, const PilotInput& input, float dt, float groundY)
{
    if (!(dt > 0.f) || !std::isfinite(dt))
    {
        return;
    }
    if (dt > 0.05f)
    {
        dt = 0.05f;
    }

    float spool = aircraft.spool;
    if (!(spool > 0.f))
    {
        spool = 1.f;
    }
    if (state.fuel <= 0.f)
    {
        state.fuel = 0.f;
        state.throttle = 0.f;
    }
    else if (input.throttleAbsolute)
    {
        float target = clampf(input.throttle, 0.f, 1.f);
        if (spool >= 1.f)
        {
            state.throttle = target;
        }
        else
        {
            float step = spool * dt;
            float delta = target - state.throttle;
            if (delta > step)
            {
                delta = step;
            }
            if (delta < -step)
            {
                delta = -step;
            }
            state.throttle = clampf(state.throttle + delta, 0.f, 1.f);
        }
    }
    else
    {
        state.throttle = clampf(state.throttle + input.throttleRate * spool * dt, 0.f, 1.f);
    }
    float burn = aircraft.fuelBurn;
    if (!(burn > 0.f))
    {
        burn = 1.f;
    }
    state.fuel = clampf(state.fuel - (0.004f + 0.03f * state.throttle) * burn * dt / 60.f, 0.f, 1.f);

    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Vec3 up = state.orientation.rotate(Vec3(0.f, 1.f, 0.f));
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    Quat worldToBody = state.orientation.conjugate();
    Vec3 bodyVelocity = worldToBody.rotate(state.velocity);

    float speed = length(state.velocity);
    state.alphaRad = std::atan2(-bodyVelocity.y, bodyVelocity.x);
    float longitudinal = std::sqrt(bodyVelocity.x * bodyVelocity.x + bodyVelocity.y * bodyVelocity.y);
    state.betaRad = std::atan2(bodyVelocity.z, std::max(longitudinal, 0.5f));

    float rho = airDensity(state.position.y);
    float dynamic = 0.5f * rho * speed * speed;
    state.indicatedMps = speed * std::sqrt(rho / kSeaLevelRho);

    float cl = aircraft.clPerRad * state.alphaRad;
    float stall = std::max(aircraft.stallAlphaRad, 0.05f);
    bool slow = !state.onGround && aircraft.stallSpeedMps > 1.f && state.indicatedMps > 8.f &&
                state.indicatedMps < aircraft.stallSpeedMps;
    state.stalled = std::fabs(state.alphaRad) > stall || slow;
    if (state.stalled)
    {
        float sign = state.alphaRad >= 0.f ? 1.f : -1.f;
        float clStall = aircraft.clPerRad * stall * sign;
        float blend = clampf((std::fabs(state.alphaRad) - stall) / 0.35f, 0.f, 1.f);
        cl = clStall * (1.f - blend) + 0.30f * clStall * blend;
    }
    float cd = aircraft.cd0 + aircraft.inducedDragK * cl * cl;
    float loaded = std::fabs(state.gLoad);
    if (loaded > 1.3f)
    {
        cd *= 1.f + 0.12f * (loaded - 1.f);
    }
    if (cd < 0.001f)
    {
        cd = 0.001f;
    }
    float sideCoeff = aircraft.cyPerRad * state.betaRad;

    float lift = dynamic * aircraft.wingAreaM2 * cl;
    float drag = dynamic * aircraft.wingAreaM2 * cd;
    float side = dynamic * aircraft.wingAreaM2 * sideCoeff;

    Vec3 liftDir = up;
    if (speed > 1.f)
    {
        Vec3 vHat = state.velocity / speed;
        Vec3 sideways = cross(vHat, up);
        if (length(sideways) > 1.0e-4f)
        {
            liftDir = normalize(cross(sideways, vHat));
        }
    }

    Vec3 dragDir = speed > 0.5f ? state.velocity / speed : Vec3(0.f, 0.f, 0.f);
    Vec3 force = liftDir * lift - dragDir * drag + right * side;
    float thrustScale = 1.f;
    if (aircraft.altitudeLapse > 1.f)
    {
        float alt = state.position.y;
        if (alt < 0.f)
        {
            alt = 0.f;
        }
        thrustScale = std::exp(-alt / aircraft.altitudeLapse);
        if (thrustScale < 0.2f)
        {
            thrustScale = 0.2f;
        }
    }
    force = force + forward * (state.throttle * aircraft.maxThrustN * thrustScale);
    Vec3 gravity(0.f, -aircraft.massKg * kGravity, 0.f);
    force = force + gravity;

    Vec3 acceleration = force / aircraft.massKg;
    state.velocity = state.velocity + acceleration * dt;
    speed = length(state.velocity);
    if (speed > kMaxSpeed)
    {
        state.velocity = state.velocity * (kMaxSpeed / speed);
    }
    state.position = state.position + state.velocity * dt;

    Vec3 specific = acceleration - Vec3(0.f, -kGravity, 0.f);
    state.gLoad = dot(specific, up) / kGravity;

    // Right-handed body rates. +X rolls right wing down, +Y yaws nose left, +Z pitches nose up.
    // Rudder input is negated so +yaw still means nose right. See docs/FLIGHT_MODEL.md.
    // Roll is a rate command. Full stick keeps rolling. It does not hold a bank
    // or roll the wings back to level when the stick is centered.
    float qFactor = clampf(dynamic / 6000.f, 0.2f, 1.6f);
    float rollQ = clampf(dynamic / 8000.f, 0.35f, 1.2f);
    float rollStick = clampf(input.roll, -1.f, 1.f);
    float rollAccel = rollStick * aircraft.rollAuthority * rollQ - aircraft.rollDamp * state.omega.x -
                      aircraft.dihedral * state.betaRad;
    float yawAccel = -input.yaw * aircraft.yawAuthority * qFactor - aircraft.yawDamp * state.omega.y -
                     aircraft.yawStability * state.betaRad;
    // Adverse yaw: rolling right pulls the nose left.
    yawAccel += rollStick * aircraft.yawAuthority * 0.45f * rollQ;
    float pitchAccel = input.pitch * aircraft.pitchAuthority * qFactor - aircraft.pitchDamp * state.omega.z -
                       aircraft.pitchStability * (state.alphaRad - aircraft.alphaTrimRad);
    if (state.stalled && !state.onGround)
    {
        rollAccel *= 0.35f;
        rollAccel += state.betaRad * 3.5f;
        yawAccel += state.betaRad * 2.8f;
    }

    state.omega.x = clampf(state.omega.x + rollAccel * dt, -kMaxRate, kMaxRate);
    state.omega.y = clampf(state.omega.y + yawAccel * dt, -kMaxRate, kMaxRate);
    state.omega.z = clampf(state.omega.z + pitchAccel * dt, -kMaxRate, kMaxRate);

    Quat spin{0.f, state.omega.x, state.omega.y, state.omega.z};
    Quat delta = state.orientation * spin * 0.5f * dt;
    state.orientation = (state.orientation + delta).normalized();

    state.onGround = false;
    state.impactMps = 0.f;
    float floorY = groundY + aircraft.gearHeightM;
    if (state.position.y < floorY)
    {
        state.position.y = floorY;
        if (state.velocity.y < -8.f)
        {
            state.impactMps = -state.velocity.y;
        }
        if (state.velocity.y < 0.f)
        {
            state.velocity.y = 0.f;
        }
        Vec3 horizontal(state.velocity.x, 0.f, state.velocity.z);
        float horizontalSpeed = length(horizontal);
        if (horizontalSpeed > 0.05f)
        {
            float resistance = (1800.f + (1.f - state.throttle) * 6000.f) / aircraft.massKg;
            float drop = std::min(horizontalSpeed, resistance * dt);
            state.velocity.x -= horizontal.x / horizontalSpeed * drop;
            state.velocity.z -= horizontal.z / horizontalSpeed * drop;
        }
        state.omega.x *= (1.f - std::min(1.f, 3.f * dt));
        state.omega.z *= (1.f - std::min(1.f, 3.f * dt));
        state.onGround = true;
    }

    if (!finite3(state.position) || !finite3(state.velocity) || !std::isfinite(state.orientation.w))
    {
        state = makeStartState(aircraft);
    }
}

float headingDegrees(const FlightState& state)
{
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    float degrees = std::atan2(forward.z, forward.x) * (180.f / kPi);
    if (degrees < 0.f)
    {
        degrees += 360.f;
    }
    return degrees;
}

float pitchDegrees(const FlightState& state)
{
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    return std::asin(clampf(forward.y, -1.f, 1.f)) * (180.f / kPi);
}

float bankDegrees(const FlightState& state)
{
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    Vec3 up = state.orientation.rotate(Vec3(0.f, 1.f, 0.f));
    return std::atan2(-right.y, up.y) * (180.f / kPi);
}

} // namespace yeager
