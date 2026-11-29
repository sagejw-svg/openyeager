// SPDX-License-Identifier: GPL-3.0-or-later
#include "World.h"

#include <cmath>

namespace yeager
{
namespace
{

float hash2(int x, int z)
{
    unsigned int n = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(z) * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>(n & 0xFFFFu) / 65535.f;
}

float smooth(float edge0, float edge1, float value)
{
    float t = clampf((value - edge0) / (edge1 - edge0), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

Vec3 lerpColor(Vec3 a, Vec3 b, float t)
{
    return a * (1.f - t) + b * t;
}

void addAttitude(Mesh& mesh, Vec3 center, float pitchRad, float rollRad)
{
    const float radius = 0.105f;
    const int segments = 18;
    float shift = clampf(-pitchRad / 0.55f, -0.8f, 0.8f) * radius;
    float cr = std::cos(rollRad);
    float sr = std::sin(rollRad);
    auto place = [&](float up, float right) -> Vec3
    {
        float turnedUp = up * cr - right * sr;
        float turnedRight = up * sr + right * cr;
        return center + Vec3(-0.03f, turnedUp, turnedRight);
    };
    Vec3 sky(0.28f, 0.52f, 0.82f);
    Vec3 ground(0.58f, 0.36f, 0.18f);
    Vec3 origin = place(0.f, 0.f);
    for (int i = 0; i < segments; ++i)
    {
        float a0 = (static_cast<float>(i) / segments) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / segments) * 2.f * kPi;
        float u0 = std::cos(a0) * radius;
        float r0 = std::sin(a0) * radius;
        float u1 = std::cos(a1) * radius;
        float r1 = std::sin(a1) * radius;
        auto paint = [&](float u0s, float r0s, float u1s, float r1s)
        {
            float mid = (u0s + u1s) * 0.5f;
            Vec3 color = mid > shift ? sky : ground;
            mesh.triangle(origin, place(u1s, r1s), place(u0s, r0s), color);
        };
        bool above0 = u0 > shift;
        bool above1 = u1 > shift;
        if (above0 == above1)
        {
            paint(u0, r0, u1, r1);
            continue;
        }
        float span = u1 - u0;
        float t = std::fabs(span) < 1e-5f ? 0.5f : (shift - u0) / span;
        float uh = shift;
        float rh = r0 + (r1 - r0) * t;
        paint(u0, r0, uh, rh);
        paint(uh, rh, u1, r1);
    }
    Vec3 mark(0.95f, 0.95f, 0.88f);
    mesh.quad(place(shift, -radius * 0.85f), place(shift, radius * 0.85f), place(shift + 0.008f, radius * 0.85f), place(shift + 0.008f, -radius * 0.85f), mark, Vec3(-1.f, 0.f, 0.f));
    mesh.quad(place(0.012f, -0.03f), place(0.012f, 0.03f), place(-0.012f, 0.03f), place(-0.012f, -0.03f), Vec3(0.9f, 0.25f, 0.15f), Vec3(-1.f, 0.f, 0.f));
}

void addNeedle(Mesh& mesh, Vec3 center, float angle, float length, Vec3 color)
{
    float alongY = std::cos(angle);
    float alongZ = std::sin(angle);
    Vec3 tip = center + Vec3(0.f, alongY, alongZ) * length;
    Vec3 side(0.f, -alongZ, alongY);
    side = side * 0.012f;
    mesh.quad(center - side, tip - side, tip + side, center + side, color, Vec3(-1.f, 0.f, 0.f));
}

void addDial(Mesh& mesh, Vec3 center, float radius, Vec3 face, Vec3 bezel)
{
    const int segments = 14;
    for (int i = 0; i < segments; ++i)
    {
        float a0 = (static_cast<float>(i) / segments) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / segments) * 2.f * kPi;
        Vec3 p0 = center + Vec3(0.f, std::cos(a0), std::sin(a0)) * radius;
        Vec3 p1 = center + Vec3(0.f, std::cos(a1), std::sin(a1)) * radius;
        Vec3 b0 = center + Vec3(0.f, std::cos(a0), std::sin(a0)) * (radius + 0.02f);
        Vec3 b1 = center + Vec3(0.f, std::cos(a1), std::sin(a1)) * (radius + 0.02f);
        mesh.triangle(center, p0, p1, face);
        mesh.quad(p0, p1, b1, b0, bezel, Vec3(-1.f, 0.f, 0.f));
    }
}

void addTree(Mesh& mesh, Vec3 base)
{
    Vec3 trunk(0.32f, 0.24f, 0.14f);
    Vec3 leaf(0.16f, 0.36f, 0.14f);
    mesh.addBox(base + Vec3(-0.15f, 0.f, -0.15f), base + Vec3(0.15f, 1.4f, 0.15f), trunk);
    Vec3 tip = base + Vec3(0.f, 4.6f, 0.f);
    Vec3 a = base + Vec3(-1.5f, 1.3f, -1.5f);
    Vec3 b = base + Vec3(1.5f, 1.3f, -1.5f);
    Vec3 c = base + Vec3(1.5f, 1.3f, 1.5f);
    Vec3 d = base + Vec3(-1.5f, 1.3f, 1.5f);
    mesh.triangle(tip, a, b, leaf);
    mesh.triangle(tip, b, c, leaf);
    mesh.triangle(tip, c, d, leaf);
    mesh.triangle(tip, d, a, leaf);
}

} // namespace

bool onAirfield(float x, float z)
{
    return x > -420.f && x < 1900.f && z > -260.f && z < 260.f;
}

float terrainHeight(float x, float z)
{
    float hills = 42.f * std::sin(x * 0.00105f) * std::cos(z * 0.00125f);
    hills += 24.f * std::sin(x * 0.0026f + 1.4f) * std::sin(z * 0.0022f);
    hills += 8.f * std::sin((x + z) * 0.0042f);
    if (hills < 0.f)
    {
        hills *= 0.35f;
    }
    float dx = 0.f;
    if (x < -420.f)
    {
        dx = -420.f - x;
    }
    else if (x > 1900.f)
    {
        dx = x - 1900.f;
    }
    float dz = 0.f;
    if (z < -260.f)
    {
        dz = -260.f - z;
    }
    else if (z > 260.f)
    {
        dz = z - 260.f;
    }
    float outside = std::sqrt(dx * dx + dz * dz);
    float keep = smooth(40.f, 320.f, outside);
    if (onAirfield(x, z))
    {
        keep = 0.f;
    }
    return hills * keep;
}

float dxField(float x, float z)
{
    float dx = 0.f;
    if (x < -420.f)
    {
        dx = -420.f - x;
    }
    else if (x > 1900.f)
    {
        dx = x - 1900.f;
    }
    float dz = 0.f;
    if (std::fabs(z) > 260.f)
    {
        dz = std::fabs(z) - 260.f;
    }
    return dx * dx + dz * dz;
}

Mesh makeModernWorld()
{
    Mesh mesh;
    const float extent = 4200.f;
    const float cell = 70.f;
    const Vec3 grassA(0.34f, 0.46f, 0.22f);
    const Vec3 grassB(0.40f, 0.50f, 0.26f);
    const Vec3 dry(0.48f, 0.44f, 0.28f);
    const Vec3 rock(0.42f, 0.40f, 0.36f);
    const Vec3 sand(0.58f, 0.52f, 0.36f);
    for (float x = -extent; x < extent; x += cell)
    {
        for (float z = -extent; z < extent; z += cell)
        {
            Vec3 p00(x, terrainHeight(x, z), z);
            Vec3 p10(x + cell, terrainHeight(x + cell, z), z);
            Vec3 p11(x + cell, terrainHeight(x + cell, z + cell), z + cell);
            Vec3 p01(x, terrainHeight(x, z + cell), z + cell);
            float h = (p00.y + p10.y + p11.y + p01.y) * 0.25f;
            Vec3 edgeA = p10 - p00;
            Vec3 edgeB = p01 - p00;
            float slope = 1.f - clampf(std::fabs(normalize(cross(edgeA, edgeB)).y), 0.f, 1.f);
            int ix = static_cast<int>(std::floor((x + extent) / cell));
            int iz = static_cast<int>(std::floor((z + extent) / cell));
            Vec3 grass = lerpColor(grassA, grassB, hash2(ix, iz));
            Vec3 color = lerpColor(grass, dry, smooth(8.f, 36.f, h));
            color = lerpColor(color, rock, smooth(0.08f, 0.28f, slope));
            float field = 0.f;
            if (x > -700.f && x < 2200.f && z > -500.f && z < 500.f)
            {
                field = 1.f - smooth(0.f, 240.f, std::sqrt(dxField(x, z)));
            }
            color = lerpColor(color, sand, field * 0.85f);
            mesh.quad(p00, p10, p11, p01, color, Vec3(0.f, 1.f, 0.f));
        }
    }

    mesh.addBox(Vec3(-120.f, 0.15f, -24.f), Vec3(1750.f, 0.28f, 24.f), Vec3(0.38f, 0.38f, 0.36f));
    for (int step = 0; step < 40; ++step)
    {
        float x = -80.f + static_cast<float>(step) * 46.f;
        mesh.addBox(Vec3(x, 0.29f, -0.6f), Vec3(x + 20.f, 0.36f, 0.6f), Vec3(0.9f, 0.88f, 0.7f));
    }
    mesh.addBoxPainted(Vec3(-30.f, 0.3f, 70.f), Vec3(6.f, 18.f, 92.f), Vec3(0.55f, 0.56f, 0.58f), Vec3(0.4f, 0.4f, 0.42f), Vec3(0.5f, 0.52f, 0.54f));
    mesh.addBox(Vec3(-26.f, 18.f, 74.f), Vec3(2.f, 24.f, 88.f), Vec3(0.25f, 0.34f, 0.4f));
    mesh.addBoxPainted(Vec3(60.f, 0.3f, -130.f), Vec3(160.f, 11.f, -70.f), Vec3(0.45f, 0.26f, 0.18f), Vec3(0.4f, 0.4f, 0.38f), Vec3(0.5f, 0.48f, 0.42f));
    mesh.addBoxPainted(Vec3(200.f, 0.3f, 90.f), Vec3(270.f, 8.f, 140.f), Vec3(0.32f, 0.34f, 0.36f), Vec3(0.4f, 0.4f, 0.38f), Vec3(0.46f, 0.47f, 0.45f));

    for (int i = 0; i < 42; ++i)
    {
        float x = -3500.f + hash2(i, 3) * 7000.f;
        float z = -3500.f + hash2(i, 9) * 7000.f;
        if (onAirfield(x, z))
        {
            continue;
        }
        float y = terrainHeight(x, z);
        addTree(mesh, Vec3(x, y, z));
    }
    for (int i = 0; i < 8; ++i)
    {
        float x = -280.f + static_cast<float>(i) * 220.f;
        float z = (i % 2 == 0) ? -340.f : 360.f;
        addTree(mesh, Vec3(x, terrainHeight(x, z), z));
    }
    return mesh;
}

Vec3 sunDirection(float hours)
{
    float wrapped = hours - std::floor(hours / 24.f) * 24.f;
    float angle = (wrapped - 6.f) / 12.f * kPi;
    return normalize(Vec3(std::cos(angle), std::sin(angle), 0.35f));
}

Vec3 skyZenithColor(float hours)
{
    float up = clampf(sunDirection(hours).y, -0.2f, 1.f);
    Vec3 night(0.02f, 0.03f, 0.08f);
    Vec3 day(0.16f, 0.32f, 0.62f);
    float t = smooth(-0.05f, 0.35f, up);
    return lerpColor(night, day, t);
}

Vec3 skyHorizonColor(float hours)
{
    float up = sunDirection(hours).y;
    Vec3 night(0.05f, 0.06f, 0.1f);
    Vec3 dawn(0.85f, 0.48f, 0.28f);
    Vec3 day(0.62f, 0.74f, 0.82f);
    if (up < 0.15f)
    {
        return lerpColor(night, dawn, smooth(-0.2f, 0.15f, up));
    }
    return lerpColor(dawn, day, smooth(0.15f, 0.45f, up));
}

Vec3 hazeColor(float hours, float altitudeMeters)
{
    Vec3 horizon = skyHorizonColor(hours);
    float high = smooth(400.f, 2500.f, altitudeMeters);
    return lerpColor(horizon, skyZenithColor(hours), high * 0.35f);
}

float hazeStart(float altitudeMeters)
{
    return 900.f + clampf(altitudeMeters, 0.f, 3000.f) * 0.8f;
}

float hazeEnd(float altitudeMeters)
{
    return hazeStart(altitudeMeters) + 4200.f;
}

Mesh makeSkyDome(float hours, const Vec3& camera)
{
    Mesh mesh;
    Vec3 zenith = skyZenithColor(hours);
    Vec3 horizon = skyHorizonColor(hours);
    Vec3 sun = sunDirection(hours);
    const int slices = 18;
    const int rings = 7;
    const float radius = 8000.f;
    Vec3 origin(camera.x, 0.f, camera.z);
    for (int ring = 0; ring < rings; ++ring)
    {
        float v0 = static_cast<float>(ring) / rings;
        float v1 = static_cast<float>(ring + 1) / rings;
        float y0 = std::sin(v0 * kPi * 0.5f);
        float y1 = std::sin(v1 * kPi * 0.5f);
        float r0 = std::cos(v0 * kPi * 0.5f);
        float r1 = std::cos(v1 * kPi * 0.5f);
        Vec3 c0 = lerpColor(horizon, zenith, v0);
        Vec3 c1 = lerpColor(horizon, zenith, v1);
        for (int slice = 0; slice < slices; ++slice)
        {
            float a0 = (static_cast<float>(slice) / slices) * 2.f * kPi;
            float a1 = (static_cast<float>(slice + 1) / slices) * 2.f * kPi;
            Vec3 p00 = origin + Vec3(std::cos(a0) * r0, y0, std::sin(a0) * r0) * radius;
            Vec3 p10 = origin + Vec3(std::cos(a1) * r0, y0, std::sin(a1) * r0) * radius;
            Vec3 p11 = origin + Vec3(std::cos(a1) * r1, y1, std::sin(a1) * r1) * radius;
            Vec3 p01 = origin + Vec3(std::cos(a0) * r1, y1, std::sin(a0) * r1) * radius;
            mesh.triangleColors(p00, p10, p11, c0, c0, c1);
            mesh.triangleColors(p00, p11, p01, c0, c1, c1);
        }
    }
    if (sun.y > -0.05f)
    {
        Vec3 center = origin + sun * (radius * 0.92f);
        Vec3 side = normalize(cross(sun, Vec3(0.f, 1.f, 0.f))) * 280.f;
        Vec3 lift = normalize(cross(side, sun)) * 280.f;
        Vec3 glow = sun.y > 0.2f ? Vec3(1.f, 0.96f, 0.82f) : Vec3(1.f, 0.55f, 0.28f);
        mesh.quad(center - side - lift, center + side - lift, center + side + lift, center - side + lift, glow, -sun);
    }
    return mesh;
}

Mesh makeClouds(float hours, float timeSeconds)
{
    Mesh mesh;
    float cover = 0.55f + 0.25f * clampf(sunDirection(hours).y, 0.f, 1.f);
    Vec3 color = lerpColor(Vec3(0.25f, 0.27f, 0.32f), Vec3(0.93f, 0.94f, 0.95f), smooth(-0.1f, 0.4f, sunDirection(hours).y));
    for (int i = 0; i < 14; ++i)
    {
        float x = -3000.f + hash2(i, 4) * 6000.f + std::fmod(timeSeconds * (8.f + hash2(i, 1) * 10.f), 800.f);
        float z = -3000.f + hash2(i, 6) * 6000.f;
        float y = 700.f + hash2(i, 2) * 500.f;
        float w = 180.f + hash2(i, 8) * 260.f;
        Vec3 center(x, y, z);
        Vec3 a = center + Vec3(-w, 12.f, -w * 0.55f);
        Vec3 b = center + Vec3(w, 8.f, -w * 0.4f);
        Vec3 c = center + Vec3(w * 0.8f, 18.f, w * 0.6f);
        Vec3 d = center + Vec3(-w * 0.7f, 14.f, w * 0.5f);
        mesh.quad(a, b, c, d, color, Vec3(0.f, 1.f, 0.f), 0.35f * cover);
    }
    return mesh;
}

const char* eraLabel(Era era)
{
    if (era == Era::Korea)
    {
        return "KOREA";
    }
    if (era == Era::Vietnam)
    {
        return "VIETNAM";
    }
    return "WWII";
}

Mesh makeCockpit(Era era)
{
    Vec3 panel(0.30f, 0.32f, 0.24f);
    Vec3 bezel(0.55f, 0.42f, 0.22f);
    Vec3 pad(0.18f, 0.16f, 0.12f);
    if (era == Era::Korea)
    {
        panel = Vec3(0.42f, 0.44f, 0.46f);
        bezel = Vec3(0.72f, 0.74f, 0.76f);
        pad = Vec3(0.22f, 0.24f, 0.26f);
    }
    else if (era == Era::Vietnam)
    {
        panel = Vec3(0.16f, 0.17f, 0.18f);
        bezel = Vec3(0.46f, 0.50f, 0.42f);
        pad = Vec3(0.08f, 0.10f, 0.09f);
    }
    Mesh mesh;
    mesh.addBox(Vec3(1.42f, 0.18f, -0.62f), Vec3(1.70f, 0.78f, 0.62f), panel);
    mesh.addBox(Vec3(1.20f, 0.55f, -0.70f), Vec3(1.70f, 0.95f, -0.52f), Vec3(0.1f, 0.12f, 0.13f));
    mesh.addBox(Vec3(1.20f, 0.55f, 0.52f), Vec3(1.70f, 0.95f, 0.70f), Vec3(0.1f, 0.12f, 0.13f));
    Vec3 centers[] = {
        Vec3(1.38f, 0.36f, -0.40f),
        Vec3(1.38f, 0.36f, -0.14f),
        Vec3(1.38f, 0.36f, 0.14f),
        Vec3(1.38f, 0.36f, 0.40f),
    };
    addDial(mesh, Vec3(1.38f, 0.60f, 0.f), 0.13f, Vec3(0.05f, 0.07f, 0.09f), bezel);
    Vec3 face = era == Era::Vietnam ? Vec3(0.08f, 0.2f, 0.12f) : Vec3(0.82f, 0.78f, 0.64f);
    for (Vec3 center : centers)
    {
        addDial(mesh, center, 0.09f, face, bezel);
    }
    mesh.addBox(Vec3(1.32f, 0.20f, 0.46f), Vec3(1.55f, 0.32f, 0.58f), pad);
    return mesh;
}

Mesh makeCockpitNeedles(Era era, const FlightState& state, int ammo, int ammoMax)
{
    Mesh mesh;
    Vec3 needle = era == Era::Vietnam ? Vec3(0.4f, 1.f, 0.45f) : Vec3(0.15f, 0.15f, 0.12f);
    Vec3 mark(0.75f, 0.15f, 0.1f);
    float ias = state.indicatedMps * 1.943844f;
    float alt = state.position.y * 3.28084f;
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Vec3 up = state.orientation.rotate(Vec3(0.f, 1.f, 0.f));
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    float pitch = std::asin(clampf(forward.y, -1.f, 1.f));
    float roll = std::atan2(right.y, up.y);
    addAttitude(mesh, Vec3(1.34f, 0.60f, 0.f), pitch, roll);
    addNeedle(mesh, Vec3(1.34f, 0.36f, -0.40f), -2.2f + clampf(ias / 600.f, 0.f, 1.f) * 4.2f, 0.07f, needle);
    addNeedle(mesh, Vec3(1.34f, 0.36f, -0.14f), std::fmod(alt, 1000.f) / 1000.f * 2.f * kPi, 0.07f, needle);
    addNeedle(mesh, Vec3(1.34f, 0.36f, 0.14f), headingDegrees(state) * kPi / 180.f, 0.07f, needle);
    float gAngle = -1.2f + clampf((state.gLoad + 2.f) / 11.f, 0.f, 1.f) * 2.6f;
    addNeedle(mesh, Vec3(1.34f, 0.36f, 0.40f), gAngle, 0.07f, needle);
    float throttle = clampf(state.throttle, 0.f, 1.f);
    mesh.addBox(
        Vec3(1.32f, 0.21f, 0.48f),
        Vec3(1.52f, 0.24f + throttle * 0.07f, 0.54f),
        mark);
    int ticks = ammoMax > 0 ? ammoMax / 20 : 0;
    int left = ammoMax > 0 ? ammo / 20 : 0;
    for (int i = 0; i < ticks && i < 10; ++i)
    {
        Vec3 color = i < left ? Vec3(0.3f, 0.85f, 0.35f) : Vec3(0.25f, 0.12f, 0.1f);
        float z = -0.22f + static_cast<float>(i) * 0.04f;
        mesh.addBox(Vec3(1.32f, 0.22f, z), Vec3(1.46f, 0.26f, z + 0.025f), color);
    }
    (void)era;
    return mesh;
}

Mesh makeGaugeOverlay(Era era, const FlightState& state, int ammo, int ammoMax)
{
    Vec3 panel(0.28f, 0.30f, 0.22f);
    Vec3 bezel(0.55f, 0.42f, 0.22f);
    Vec3 face(0.86f, 0.82f, 0.68f);
    Vec3 needle(0.12f, 0.1f, 0.08f);
    if (era == Era::Korea)
    {
        panel = Vec3(0.45f, 0.47f, 0.49f);
        bezel = Vec3(0.75f, 0.77f, 0.79f);
        face = Vec3(0.9f, 0.9f, 0.86f);
    }
    else if (era == Era::Vietnam)
    {
        panel = Vec3(0.14f, 0.16f, 0.15f);
        bezel = Vec3(0.42f, 0.48f, 0.38f);
        face = Vec3(0.06f, 0.22f, 0.12f);
        needle = Vec3(0.45f, 1.f, 0.5f);
    }
    Mesh mesh;
    auto rect = [&](float x0, float y0, float x1, float y1, Vec3 color)
    {
        mesh.triangle(Vec3(x0, y0, 0.f), Vec3(x1, y0, 0.f), Vec3(x1, y1, 0.f), color);
        mesh.triangle(Vec3(x0, y0, 0.f), Vec3(x1, y1, 0.f), Vec3(x0, y1, 0.f), color);
    };
    auto disc = [&](float cx, float cy, float radius, Vec3 color)
    {
        const int segments = 18;
        Vec3 center(cx, cy, 0.f);
        for (int i = 0; i < segments; ++i)
        {
            float a0 = (static_cast<float>(i) / segments) * 2.f * kPi;
            float a1 = (static_cast<float>(i + 1) / segments) * 2.f * kPi;
            mesh.triangle(center, center + Vec3(std::cos(a0), std::sin(a0), 0.f) * radius, center + Vec3(std::cos(a1), std::sin(a1), 0.f) * radius, color);
        }
    };
    auto hand = [&](float cx, float cy, float angle, float length, Vec3 color)
    {
        Vec3 dir(std::cos(angle), std::sin(angle), 0.f);
        Vec3 side(-dir.y, dir.x, 0.f);
        side = side * 0.012f;
        Vec3 base(cx, cy, 0.f);
        Vec3 tip = base + dir * length;
        mesh.triangle(base - side, tip, base + side, color);
    };
    rect(-1.f, -1.f, 1.f, -0.22f, panel);
    rect(-1.f, -0.22f, -0.86f, 0.55f, Vec3(0.08f, 0.09f, 0.1f));
    rect(0.86f, -0.22f, 1.f, 0.55f, Vec3(0.08f, 0.09f, 0.1f));
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Vec3 up = state.orientation.rotate(Vec3(0.f, 1.f, 0.f));
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    float pitch = std::asin(clampf(forward.y, -1.f, 1.f));
    float roll = std::atan2(right.y, up.y);
    float shift = clampf(-pitch / 0.6f, -0.75f, 0.75f) * 0.12f;
    const int segments = 20;
    float cr = std::cos(roll);
    float sr = std::sin(roll);
    Vec3 origin(0.f, -0.58f, 0.f);
    for (int i = 0; i < segments; ++i)
    {
        float a0 = (static_cast<float>(i) / segments) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / segments) * 2.f * kPi;
        float u0 = std::cos(a0) * 0.16f;
        float r0 = std::sin(a0) * 0.16f;
        float u1 = std::cos(a1) * 0.16f;
        float r1 = std::sin(a1) * 0.16f;
        auto place = [&](float upLocal, float rightLocal) -> Vec3
        {
            float turnedUp = upLocal * cr - rightLocal * sr;
            float turnedRight = upLocal * sr + rightLocal * cr;
            return origin + Vec3(turnedRight, turnedUp, 0.f);
        };
        float mid = (u0 + u1) * 0.5f;
        mesh.triangle(origin, place(u1, r1), place(u0, r0), mid > shift ? Vec3(0.25f, 0.5f, 0.82f) : Vec3(0.55f, 0.34f, 0.16f));
    }
    float ias = state.indicatedMps * 1.943844f;
    float alt = state.position.y * 3.28084f;
    float dialsX[] = {-0.62f, -0.28f, 0.28f, 0.62f};
    float angles[] = {
        -2.2f + clampf(ias / 600.f, 0.f, 1.f) * 4.2f,
        std::fmod(std::fabs(alt), 1000.f) / 1000.f * 2.f * kPi,
        headingDegrees(state) * kPi / 180.f,
        -1.2f + clampf((state.gLoad + 2.f) / 11.f, 0.f, 1.f) * 2.6f,
    };
    for (int i = 0; i < 4; ++i)
    {
        disc(dialsX[i], -0.78f, 0.13f, bezel);
        disc(dialsX[i], -0.78f, 0.11f, face);
        hand(dialsX[i], -0.78f, angles[i], 0.09f, needle);
    }
    float throttle = clampf(state.throttle, 0.f, 1.f);
    rect(0.82f, -0.96f, 0.9f, -0.96f + throttle * 0.28f, Vec3(0.85f, 0.55f, 0.15f));
    int ticks = ammoMax > 0 ? ammoMax / 20 : 0;
    if (ticks > 10)
    {
        ticks = 10;
    }
    int left = ammoMax > 0 ? ammo / 20 : 0;
    for (int i = 0; i < ticks; ++i)
    {
        float x = -0.2f + static_cast<float>(i) * 0.04f;
        rect(x, -0.96f, x + 0.028f, -0.90f, i < left ? Vec3(0.3f, 0.85f, 0.35f) : Vec3(0.25f, 0.12f, 0.1f));
    }
    return mesh;
}

} // namespace yeager
