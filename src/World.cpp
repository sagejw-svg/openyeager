// SPDX-License-Identifier: GPL-3.0-or-later
#include "World.h"

#include <algorithm>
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

void addCone(Mesh& mesh, Vec3 base, float radius, float height, Vec3 leaf)
{
    Vec3 tip = base + Vec3(0.f, height, 0.f);
    const int sides = 6;
    for (int i = 0; i < sides; ++i)
    {
        float a0 = (static_cast<float>(i) / sides) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / sides) * 2.f * kPi;
        Vec3 p0 = base + Vec3(std::cos(a0) * radius, 0.f, std::sin(a0) * radius);
        Vec3 p1 = base + Vec3(std::cos(a1) * radius, 0.f, std::sin(a1) * radius);
        mesh.triangle(tip, p0, p1, leaf);
        mesh.triangle(base, p1, p0, leaf * 0.72f);
    }
}

void addTree(Mesh& mesh, Vec3 base)
{
    Vec3 trunk(0.32f, 0.24f, 0.14f);
    Vec3 leaf(0.16f, 0.36f, 0.14f);
    Vec3 crown(0.22f, 0.44f, 0.16f);
    mesh.addBox(base + Vec3(-0.38f, 0.f, -0.38f), base + Vec3(0.38f, 4.2f, 0.38f), trunk);
    addCone(mesh, base + Vec3(0.f, 2.6f, 0.f), 4.4f, 6.4f, leaf);
    addCone(mesh, base + Vec3(0.28f, 6.3f, -0.18f), 2.7f, 6.1f, crown);
}

void addGableRoof(Mesh& mesh, float x0, float x1, float z0, float z1, float eaveY, float ridgeY, Vec3 roof, Vec3 gable)
{
    float midZ = 0.5f * (z0 + z1);
    float overhang = 1.1f;
    float left = x0 - overhang;
    float right = x1 + overhang;
    float south = z0 - overhang;
    float north = z1 + overhang;
    mesh.quad(Vec3(left, eaveY, south), Vec3(right, eaveY, south), Vec3(right, ridgeY, midZ), Vec3(left, ridgeY, midZ),
        roof, Vec3(0.f, 1.f, -1.f));
    mesh.quad(Vec3(right, eaveY, north), Vec3(left, eaveY, north), Vec3(left, ridgeY, midZ), Vec3(right, ridgeY, midZ),
        roof * 0.86f, Vec3(0.f, 1.f, 1.f));
    auto gableFace = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 outward)
    {
        Vec3 normal = cross(b - a, c - a);
        if (dot(normal, outward) < 0.f)
        {
            mesh.triangle(a, c, b, gable);
        }
        else
        {
            mesh.triangle(a, b, c, gable);
        }
    };
    gableFace(Vec3(x0, eaveY, z0), Vec3(x0, ridgeY, midZ), Vec3(x0, eaveY, z1), Vec3(-1.f, 0.f, 0.f));
    gableFace(Vec3(x1, eaveY, z1), Vec3(x1, ridgeY, midZ), Vec3(x1, eaveY, z0), Vec3(1.f, 0.f, 0.f));
}

void addHangar(Mesh& mesh, float x0, float x1, float z0, float z1, float wallTop, float ridgeY, bool doorOnNorth, Vec3 roof,
    Vec3 wall)
{
    const Vec3 door(0.34f, 0.31f, 0.26f);
    const Vec3 seam(0.22f, 0.20f, 0.17f);
    const Vec3 glass(0.28f, 0.40f, 0.48f);
    const Vec3 trim(0.70f, 0.66f, 0.56f);
    mesh.addBoxPainted(Vec3(x0, 0.3f, z0), Vec3(x1, wallTop, z1), wall, Vec3(0.40f, 0.40f, 0.38f), wall);
    addGableRoof(mesh, x0, x1, z0, z1, wallTop, ridgeY, roof, wall * 0.92f);

    float doorZ = doorOnNorth ? z1 : z0;
    float outward = doorOnNorth ? 1.f : -1.f;
    float midX = 0.5f * (x0 + x1);
    float doorHalf = 0.16f * (x1 - x0);
    float doorTop = wallTop - 2.4f;
    mesh.addBox(Vec3(midX - doorHalf, 0.35f, doorZ - 0.08f), Vec3(midX + doorHalf, doorTop, doorZ + 0.08f), door);
    for (int seamIndex = -1; seamIndex <= 1; ++seamIndex)
    {
        float seamX = midX + static_cast<float>(seamIndex) * doorHalf * 0.48f;
        mesh.addBox(Vec3(seamX - 0.12f, 0.4f, doorZ - 0.12f), Vec3(seamX + 0.12f, doorTop - 0.15f, doorZ + 0.12f), seam);
    }
    mesh.addBox(Vec3(midX - doorHalf - 0.35f, 0.35f, doorZ + outward * 0.02f),
        Vec3(midX - doorHalf, doorTop + 0.25f, doorZ + outward * 0.18f), trim);
    mesh.addBox(Vec3(midX + doorHalf, 0.35f, doorZ + outward * 0.02f),
        Vec3(midX + doorHalf + 0.35f, doorTop + 0.25f, doorZ + outward * 0.18f), trim);

    for (int i = 0; i < 4; ++i)
    {
        float x = x0 + 6.f + static_cast<float>(i) * ((x1 - x0 - 12.f) / 3.f);
        mesh.addBox(Vec3(x, wallTop - 3.6f, z0 - 0.08f), Vec3(x + 3.2f, wallTop - 1.3f, z0 + 0.08f), glass);
        mesh.addBox(Vec3(x, wallTop - 3.6f, z1 - 0.08f), Vec3(x + 3.2f, wallTop - 1.3f, z1 + 0.08f), glass);
    }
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
            float riverZ = 620.f + 180.f * std::sin(x * 0.00115f);
            float riverDist = std::fabs(z - riverZ);
            if (!onAirfield(x, z) && riverDist < 140.f)
            {
                float bank = 1.f - smooth(40.f, 140.f, riverDist);
                color = lerpColor(color, Vec3(0.28f, 0.36f, 0.22f), bank * 0.65f);
            }
            mesh.quad(p00, p10, p11, p01, color, Vec3(0.f, 1.f, 0.f));
        }
    }

    const Vec3 water(0.16f, 0.34f, 0.48f);
    const Vec3 waterDeep(0.10f, 0.24f, 0.38f);
    for (float x = -extent; x < extent; x += 48.f)
    {
        float z0 = 620.f + 180.f * std::sin(x * 0.00115f);
        float z1 = 620.f + 180.f * std::sin((x + 48.f) * 0.00115f);
        float y0 = terrainHeight(x, z0) + 0.35f;
        float y1 = terrainHeight(x + 48.f, z1) + 0.35f;
        const float half = 34.f;
        mesh.quad(Vec3(x, y0, z0 - half), Vec3(x + 48.f, y1, z1 - half), Vec3(x + 48.f, y1, z1 + half),
            Vec3(x, y0, z0 + half), water, Vec3(0.f, 1.f, 0.f));
        mesh.quad(Vec3(x, y0 + 0.04f, z0 - half * 0.35f), Vec3(x + 48.f, y1 + 0.04f, z1 - half * 0.35f),
            Vec3(x + 48.f, y1 + 0.04f, z1 + half * 0.35f), Vec3(x, y0 + 0.04f, z0 + half * 0.35f), waterDeep,
            Vec3(0.f, 1.f, 0.f));
    }
    const Vec3 asphalt(0.28f, 0.27f, 0.25f);
    const Vec3 dash(0.78f, 0.74f, 0.55f);
    for (float x = -40.f; x < 1680.f; x += 24.f)
    {
        mesh.quad(Vec3(x, 0.34f, -98.f), Vec3(x + 24.f, 0.34f, -98.f), Vec3(x + 24.f, 0.34f, -82.f), Vec3(x, 0.34f, -82.f),
            asphalt, Vec3(0.f, 1.f, 0.f));
        if (static_cast<int>(x) % 48 < 24)
        {
            mesh.quad(Vec3(x + 4.f, 0.36f, -91.f), Vec3(x + 16.f, 0.36f, -91.f), Vec3(x + 16.f, 0.36f, -89.f),
                Vec3(x + 4.f, 0.36f, -89.f), dash, Vec3(0.f, 1.f, 0.f));
        }
    }
    for (float z = -82.f; z > -30.f; z -= 16.f)
    {
        mesh.quad(Vec3(96.f, 0.34f, z - 16.f), Vec3(112.f, 0.34f, z - 16.f), Vec3(112.f, 0.34f, z), Vec3(96.f, 0.34f, z),
            asphalt, Vec3(0.f, 1.f, 0.f));
    }

    mesh.addBox(Vec3(-120.f, 0.15f, -24.f), Vec3(1750.f, 0.28f, 24.f), Vec3(0.38f, 0.38f, 0.36f));
    const Vec3 paint(0.90f, 0.88f, 0.74f);
    mesh.addBox(Vec3(-118.f, 0.285f, -23.4f), Vec3(1748.f, 0.33f, -22.3f), paint);
    mesh.addBox(Vec3(-118.f, 0.285f, 22.3f), Vec3(1748.f, 0.33f, 23.4f), paint);
    for (int stripe = 0; stripe < 8; ++stripe)
    {
        float z0 = -20.f + static_cast<float>(stripe) * 5.1f;
        mesh.addBox(Vec3(-118.f, 0.29f, z0), Vec3(-96.f, 0.35f, z0 + 2.1f), paint);
        mesh.addBox(Vec3(1726.f, 0.29f, z0), Vec3(1748.f, 0.35f, z0 + 2.1f), paint);
    }
    mesh.addBox(Vec3(180.f, 0.29f, -16.f), Vec3(230.f, 0.35f, -10.f), paint);
    mesh.addBox(Vec3(180.f, 0.29f, 10.f), Vec3(230.f, 0.35f, 16.f), paint);
    mesh.addBox(Vec3(1400.f, 0.29f, -16.f), Vec3(1450.f, 0.35f, -10.f), paint);
    mesh.addBox(Vec3(1400.f, 0.29f, 10.f), Vec3(1450.f, 0.35f, 16.f), paint);
    for (int step = 0; step < 40; ++step)
    {
        float x = -80.f + static_cast<float>(step) * 46.f;
        mesh.addBox(Vec3(x, 0.29f, -0.6f), Vec3(x + 20.f, 0.36f, 0.6f), Vec3(0.9f, 0.88f, 0.7f));
    }
    const Vec3 towerWall(0.52f, 0.53f, 0.55f);
    const Vec3 towerGlass(0.25f, 0.34f, 0.40f);
    mesh.addBoxPainted(Vec3(-30.f, 0.3f, 70.f), Vec3(6.f, 18.f, 92.f), towerWall, Vec3(0.4f, 0.4f, 0.42f), towerWall);
    mesh.addBox(Vec3(-28.f, 16.6f, 72.f), Vec3(4.f, 17.4f, 90.f), Vec3(0.38f, 0.39f, 0.41f));
    mesh.addBox(Vec3(-26.f, 18.f, 74.f), Vec3(2.f, 23.2f, 88.f), towerGlass);
    mesh.addBoxPainted(Vec3(-28.5f, 23.2f, 71.5f), Vec3(4.5f, 24.4f, 90.5f), Vec3(0.34f, 0.22f, 0.16f), Vec3(0.28f, 0.28f, 0.30f),
        Vec3(0.36f, 0.24f, 0.18f));
    mesh.addBox(Vec3(-13.2f, 24.4f, 80.4f), Vec3(-12.4f, 29.5f, 81.2f), Vec3(0.72f, 0.72f, 0.70f));
    mesh.addBox(Vec3(-14.6f, 28.6f, 79.6f), Vec3(-11.0f, 29.1f, 82.0f), Vec3(0.78f, 0.22f, 0.16f));
    addHangar(mesh, 60.f, 160.f, -130.f, -70.f, 8.2f, 15.4f, true, Vec3(0.50f, 0.27f, 0.18f), Vec3(0.54f, 0.51f, 0.44f));
    addHangar(mesh, 200.f, 270.f, 90.f, 140.f, 6.2f, 11.8f, false, Vec3(0.32f, 0.35f, 0.38f), Vec3(0.50f, 0.50f, 0.48f));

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
    for (int i = 0; i < 14; ++i)
    {
        float x = -180.f + static_cast<float>(i) * 130.f;
        float z = (i % 2 == 0) ? -272.f : 274.f;
        if (onAirfield(x, z))
        {
            continue;
        }
        addTree(mesh, Vec3(x, terrainHeight(x, z), z));
    }
    return mesh;
}

Mesh makeRunwayLights(float hours)
{
    Mesh mesh;
    float up = sunDirection(hours).y;
    float glow = 1.f - smooth(0.02f, 0.32f, up);
    if (glow < 0.15f)
    {
        return mesh;
    }
    Vec3 edge(1.f, 0.90f, 0.42f);
    Vec3 approach(0.28f, 1.f, 0.42f);
    Vec3 depart(1.f, 0.22f, 0.16f);
    auto lamp = [&](Vec3 at, Vec3 color)
    {
        float size = 0.55f + glow * 0.45f;
        mesh.addBox(at + Vec3(-size, 0.f, -size), at + Vec3(size, 0.85f, size), color);
        float halo = 2.4f * glow;
        mesh.quad(at + Vec3(-halo, 0.06f, -halo), at + Vec3(halo, 0.06f, -halo), at + Vec3(halo, 0.06f, halo),
            at + Vec3(-halo, 0.06f, halo), color, Vec3(0.f, 1.f, 0.f), 0.42f * glow);
    };
    for (float x = -100.f; x <= 1730.f; x += 42.f)
    {
        lamp(Vec3(x, 0.32f, -25.4f), edge);
        lamp(Vec3(x, 0.32f, 25.4f), edge);
    }
    for (int i = 0; i < 6; ++i)
    {
        float z = -15.f + static_cast<float>(i) * 6.f;
        lamp(Vec3(-122.f, 0.32f, z), approach);
        lamp(Vec3(1752.f, 0.32f, z), depart);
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
    Vec3 day(0.05f, 0.22f, 0.62f);
    float t = smooth(-0.05f, 0.35f, up);
    return lerpColor(night, day, t);
}

Vec3 skyHorizonColor(float hours)
{
    float up = sunDirection(hours).y;
    Vec3 night(0.05f, 0.06f, 0.1f);
    Vec3 dawn(0.85f, 0.48f, 0.28f);
    Vec3 day(0.78f, 0.86f, 0.92f);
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

Vec3 sunShadowOffset(Vec3 sunDir, float heightAboveGround)
{
    if (sunDir.y < 0.08f || heightAboveGround < 1.f)
    {
        return Vec3(0.f, 0.f, 0.f);
    }
    float height = heightAboveGround;
    if (height > 350.f)
    {
        height = 350.f;
    }
    Vec3 flat(-sunDir.x, 0.f, -sunDir.z);
    float horiz = length(flat);
    if (horiz < 0.02f)
    {
        return Vec3(0.f, 0.f, 0.f);
    }
    float dist = height * horiz / sunDir.y;
    if (dist > 90.f)
    {
        dist = 90.f;
    }
    return flat * (dist / horiz);
}

Vec3 cameraBuffet(float gLoad, bool stalled, float timeSeconds, bool nose, Vec3 right, Vec3 up)
{
    float extra = std::fabs(gLoad) - 1.15f;
    if (extra < 0.f)
    {
        extra = 0.f;
    }
    if (extra > 6.f)
    {
        extra = 6.f;
    }
    float amp = extra * (nose ? 0.015f : 0.045f);
    if (stalled)
    {
        amp += nose ? 0.035f : 0.09f;
    }
    if (amp < 0.001f)
    {
        return Vec3(0.f, 0.f, 0.f);
    }
    float side = std::sin(timeSeconds * 31.f) * 0.65f + std::sin(timeSeconds * 53.f) * 0.35f;
    float lift = std::sin(timeSeconds * 44.f);
    return (right * side + up * lift) * amp;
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
        Vec3 side = normalize(cross(sun, Vec3(0.f, 1.f, 0.f)));
        Vec3 lift = normalize(cross(side, sun));
        Vec3 glow = sun.y > 0.2f ? Vec3(1.f, 0.97f, 0.78f) : Vec3(1.f, 0.55f, 0.28f);
        Vec3 halo = glow * 0.72f;
        Vec3 glare = lerpColor(horizon, glow, 0.55f);
        const int slices = 18;
        auto ring = [&](float inner, float outer, Vec3 color, float alpha)
        {
            for (int i = 0; i < slices; ++i)
            {
                float a0 = (static_cast<float>(i) / slices) * 2.f * kPi;
                float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi;
                Vec3 d0 = side * std::cos(a0) + lift * std::sin(a0);
                Vec3 d1 = side * std::cos(a1) + lift * std::sin(a1);
                if (inner < 1.f)
                {
                    mesh.triangle(center, center + d1 * outer, center + d0 * outer, color);
                    if (alpha != 1.f)
                    {
                        mesh.vertices[mesh.vertices.size() - 1].a = alpha;
                        mesh.vertices[mesh.vertices.size() - 2].a = alpha;
                        mesh.vertices[mesh.vertices.size() - 3].a = alpha;
                    }
                }
                else
                {
                    mesh.quad(center + d0 * inner, center + d1 * inner, center + d1 * outer, center + d0 * outer, color, -sun, alpha);
                }
            }
        };
        ring(0.f, 980.f, glare, 0.22f);
        ring(420.f, 700.f, halo, 0.40f);
        ring(0.f, 280.f, glow, 1.f);
    }
    return mesh;
}

Mesh makeClouds(float hours, float timeSeconds, Vec3 cameraRight, Vec3 cameraUp)
{
    Mesh mesh;
    Vec3 right = normalize(cameraRight);
    Vec3 up = normalize(cameraUp);
    if (length(right) < 0.5f)
    {
        right = Vec3(1.f, 0.f, 0.f);
    }
    if (length(up) < 0.5f)
    {
        up = Vec3(0.f, 1.f, 0.f);
    }
    float cover = 0.55f + 0.25f * clampf(sunDirection(hours).y, 0.f, 1.f);
    Vec3 lit = lerpColor(Vec3(0.28f, 0.30f, 0.36f), Vec3(0.96f, 0.97f, 0.98f), smooth(-0.1f, 0.4f, sunDirection(hours).y));
    Vec3 shade = lit * 0.72f;
    auto puff = [&](Vec3 center, float radius, Vec3 color, float alpha)
    {
        const int slices = 14;
        for (int i = 0; i < slices; ++i)
        {
            float a0 = (static_cast<float>(i) / slices) * 2.f * kPi;
            float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi;
            Vec3 p0 = center + right * (std::cos(a0) * radius) + up * (std::sin(a0) * radius * 0.72f);
            Vec3 p1 = center + right * (std::cos(a1) * radius) + up * (std::sin(a1) * radius * 0.72f);
            mesh.triangle(center, p1, p0, color, alpha);
        }
    };
    auto cloud = [&](Vec3 center, float radius, Vec3 color, float alpha)
    {
        puff(center, radius * 1.38f, color, alpha * 0.32f);
        puff(center, radius, color, alpha);
    };
    for (int i = 0; i < 22; ++i)
    {
        float x = -3000.f + hash2(i, 4) * 6000.f + std::fmod(timeSeconds * (8.f + hash2(i, 1) * 10.f), 800.f);
        float z = -3000.f + hash2(i, 6) * 6000.f;
        float y = 680.f + hash2(i, 2) * 420.f;
        float w = 160.f + hash2(i, 8) * 220.f;
        Vec3 base(x, y, z);
        cloud(base + Vec3(0.f, -18.f, 0.f), w * 0.42f, shade, 0.28f * cover);
        for (int p = 0; p < 7; ++p)
        {
            float ox = (hash2(i, 20 + p) - 0.5f) * w * 0.85f;
            float oz = (hash2(i, 40 + p) - 0.5f) * w * 0.42f;
            float oy = (hash2(i, 60 + p) - 0.25f) * 55.f;
            float radius = w * (0.18f + hash2(i, 80 + p) * 0.16f);
            Vec3 color = oy > 8.f ? lit : lerpColor(shade, lit, 0.45f + oy / 80.f);
            float alpha = (oy > 8.f ? 0.46f : 0.34f) * cover;
            cloud(base + Vec3(ox, oy, oz), radius, color, alpha);
        }
    }
    for (int i = 0; i < 10; ++i)
    {
        float x = -2800.f + hash2(i, 11) * 5600.f + std::fmod(timeSeconds * (4.f + hash2(i, 3) * 6.f), 600.f);
        float z = -2800.f + hash2(i, 13) * 5600.f;
        float y = 1180.f + hash2(i, 15) * 280.f;
        float w = 220.f + hash2(i, 17) * 180.f;
        Vec3 base(x, y, z);
        cloud(base, w * 0.38f, lit, 0.22f * cover);
        cloud(base + Vec3(w * 0.28f, 12.f, w * 0.08f), w * 0.26f, lit, 0.18f * cover);
        cloud(base + Vec3(-w * 0.24f, -8.f, -w * 0.06f), w * 0.22f, shade, 0.16f * cover);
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

struct GaugeFace
{
    Vec3 panel;
    Vec3 bezel;
    Vec3 face;
    Vec3 mark;
    Vec3 needle;
    float asiMaxKt;
};

GaugeFace gaugeFace(Era era)
{
    GaugeFace style;
    style.panel = Vec3(0.30f, 0.28f, 0.20f);
    style.bezel = Vec3(0.62f, 0.46f, 0.18f);
    style.face = Vec3(0.90f, 0.84f, 0.62f);
    style.mark = Vec3(0.08f, 0.07f, 0.05f);
    style.needle = Vec3(0.10f, 0.08f, 0.06f);
    style.asiMaxKt = 450.f;
    if (era == Era::Korea)
    {
        style.panel = Vec3(0.55f, 0.57f, 0.60f);
        style.bezel = Vec3(0.78f, 0.80f, 0.82f);
        style.face = Vec3(0.93f, 0.93f, 0.90f);
        style.mark = Vec3(0.06f, 0.07f, 0.08f);
        style.needle = Vec3(0.12f, 0.12f, 0.12f);
        style.asiMaxKt = 650.f;
    }
    else if (era == Era::Vietnam)
    {
        style.panel = Vec3(0.10f, 0.13f, 0.11f);
        style.bezel = Vec3(0.35f, 0.42f, 0.32f);
        style.face = Vec3(0.04f, 0.10f, 0.07f);
        style.mark = Vec3(0.55f, 0.95f, 0.55f);
        style.needle = Vec3(0.45f, 1.f, 0.45f);
        style.asiMaxKt = 800.f;
    }
    return style;
}

struct GaugeReadings
{
    float iasKt;
    float altFt;
    float headingRad;
    float pitchRad;
    float rollRad;
    float turnRad;
    float slip;
    float vsFrac;
    float rpmFrac;
    float gFrac;
    float fuel;
    float ammoFrac;
    bool stall;
    bool overG;
    bool lowFuel;
    bool lowAmmo;
};

GaugeReadings readGauges(const FlightState& state, int ammo, int ammoMax)
{
    GaugeReadings reading;
    reading.iasKt = std::max(0.f, state.indicatedMps * 1.943844f);
    reading.altFt = state.position.y * 3.28084f;
    reading.headingRad = headingDegrees(state) * kPi / 180.f;
    Vec3 forward = state.orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Vec3 up = state.orientation.rotate(Vec3(0.f, 1.f, 0.f));
    Vec3 right = state.orientation.rotate(Vec3(0.f, 0.f, 1.f));
    reading.pitchRad = std::asin(clampf(forward.y, -1.f, 1.f));
    reading.rollRad = std::atan2(right.y, up.y);
    reading.turnRad = clampf(state.omega.y, -1.2f, 1.2f);
    reading.slip = clampf(state.betaRad, -0.45f, 0.45f);
    reading.vsFrac = clampf((state.velocity.y * 196.8504f) / 3000.f, -1.f, 1.f);
    reading.rpmFrac = clampf(state.throttle, 0.f, 1.f);
    reading.gFrac = clampf((state.gLoad + 2.f) / 11.f, 0.f, 1.f);
    reading.fuel = clampf(state.fuel, 0.f, 1.f);
    reading.ammoFrac = ammoMax > 0 ? clampf(static_cast<float>(ammo) / static_cast<float>(ammoMax), 0.f, 1.f) : 0.f;
    reading.stall = state.stalled;
    reading.overG = state.gLoad > 7.5f;
    reading.lowFuel = reading.fuel < 0.15f;
    reading.lowAmmo = reading.ammoFrac < 0.2f;
    return reading;
}

Mesh makeCockpit(Era era)
{
    GaugeFace style = gaugeFace(era);
    Mesh mesh;
    mesh.addBox(Vec3(1.48f, 0.08f, -0.78f), Vec3(1.78f, 0.82f, 0.78f), style.panel);
    mesh.addBox(Vec3(1.20f, 0.55f, -0.78f), Vec3(1.78f, 1.05f, -0.62f), Vec3(0.08f, 0.09f, 0.10f));
    mesh.addBox(Vec3(1.20f, 0.55f, 0.62f), Vec3(1.78f, 1.05f, 0.78f), Vec3(0.08f, 0.09f, 0.10f));
    Vec3 face = style.face;
    addDial(mesh, Vec3(1.40f, 0.62f, 0.f), 0.14f, Vec3(0.15f, 0.28f, 0.48f), style.bezel);
    Vec3 rowA[] = {
        Vec3(1.40f, 0.40f, -0.52f),
        Vec3(1.40f, 0.40f, -0.18f),
        Vec3(1.40f, 0.40f, 0.18f),
        Vec3(1.40f, 0.40f, 0.52f),
    };
    Vec3 rowB[] = {
        Vec3(1.40f, 0.18f, -0.52f),
        Vec3(1.40f, 0.18f, -0.18f),
        Vec3(1.40f, 0.18f, 0.18f),
        Vec3(1.40f, 0.18f, 0.52f),
    };
    for (Vec3 center : rowA)
    {
        addDial(mesh, center, 0.11f, face, style.bezel);
    }
    for (Vec3 center : rowB)
    {
        addDial(mesh, center, 0.09f, face, style.bezel);
    }
    return mesh;
}

Mesh makeCockpitNeedles(Era era, const FlightState& state, int ammo, int ammoMax)
{
    GaugeFace style = gaugeFace(era);
    GaugeReadings reading = readGauges(state, ammo, ammoMax);
    Mesh mesh;
    addAttitude(mesh, Vec3(1.33f, 0.62f, 0.f), reading.pitchRad, reading.rollRad);
    float asi = -2.3f + clampf(reading.iasKt / style.asiMaxKt, 0.f, 1.f) * 4.6f;
    addNeedle(mesh, Vec3(1.33f, 0.40f, -0.52f), asi, 0.08f, style.needle);
    float hundreds = std::fmod(std::fabs(reading.altFt), 1000.f) / 1000.f * 2.f * kPi;
    float thousands = std::fmod(std::fabs(reading.altFt), 10000.f) / 10000.f * 2.f * kPi;
    addNeedle(mesh, Vec3(1.33f, 0.40f, -0.18f), hundreds, 0.08f, style.needle);
    addNeedle(mesh, Vec3(1.33f, 0.40f, -0.18f), thousands, 0.05f, style.mark);
    for (int tick = 0; tick < 8; ++tick)
    {
        float card = (static_cast<float>(tick) / 8.f) * 2.f * kPi - reading.headingRad;
        addNeedle(mesh, Vec3(1.33f, 0.40f, 0.18f), card, tick % 2 == 0 ? 0.07f : 0.04f, style.mark);
    }
    addNeedle(mesh, Vec3(1.33f, 0.40f, 0.52f), reading.turnRad, 0.07f, style.needle);
    addNeedle(mesh, Vec3(1.33f, 0.18f, -0.52f), reading.vsFrac * 1.4f, 0.06f, style.needle);
    addNeedle(mesh, Vec3(1.33f, 0.18f, -0.18f), -2.2f + reading.rpmFrac * 4.4f, 0.06f, style.needle);
    addNeedle(mesh, Vec3(1.33f, 0.18f, 0.18f), -1.2f + reading.gFrac * 2.6f, 0.06f, style.needle);
    addNeedle(mesh, Vec3(1.33f, 0.18f, 0.52f), -2.2f + reading.fuel * 4.4f, 0.06f, style.needle);
    Vec3 lamp = reading.stall ? Vec3(0.9f, 0.15f, 0.1f) : Vec3(0.15f, 0.05f, 0.04f);
    mesh.addBox(Vec3(1.30f, 0.72f, -0.20f), Vec3(1.36f, 0.78f, -0.12f), lamp);
    lamp = reading.lowFuel ? Vec3(0.95f, 0.65f, 0.1f) : Vec3(0.15f, 0.12f, 0.04f);
    mesh.addBox(Vec3(1.30f, 0.72f, -0.06f), Vec3(1.36f, 0.78f, 0.02f), lamp);
    lamp = reading.lowAmmo ? Vec3(0.9f, 0.15f, 0.1f) : Vec3(0.15f, 0.05f, 0.04f);
    mesh.addBox(Vec3(1.30f, 0.72f, 0.08f), Vec3(1.36f, 0.78f, 0.16f), lamp);
    lamp = reading.overG ? Vec3(0.95f, 0.65f, 0.1f) : Vec3(0.15f, 0.12f, 0.04f);
    mesh.addBox(Vec3(1.30f, 0.72f, 0.20f), Vec3(1.36f, 0.78f, 0.28f), lamp);
    return mesh;
}

Mesh makeGaugeOverlay(Era era, const FlightState& state, int ammo, int ammoMax, float aspect)
{
    GaugeFace style = gaugeFace(era);
    GaugeReadings reading = readGauges(state, ammo, ammoMax);
    if (aspect < 0.8f)
    {
        aspect = 0.8f;
    }
    const float sx = 1.f / aspect;
    Mesh mesh;
    auto rect = [&](float x0, float y0, float x1, float y1, Vec3 color)
    {
        mesh.triangle(Vec3(x0, y0, 0.f), Vec3(x1, y0, 0.f), Vec3(x1, y1, 0.f), color);
        mesh.triangle(Vec3(x0, y0, 0.f), Vec3(x1, y1, 0.f), Vec3(x0, y1, 0.f), color);
    };
    auto disc = [&](float cx, float cy, float radius, Vec3 color)
    {
        const int segments = 28;
        Vec3 center(cx, cy, 0.f);
        for (int i = 0; i < segments; ++i)
        {
            float a0 = (static_cast<float>(i) / segments) * 2.f * kPi;
            float a1 = (static_cast<float>(i + 1) / segments) * 2.f * kPi;
            mesh.triangle(
                center,
                center + Vec3(std::cos(a0) * radius * sx, std::sin(a0) * radius, 0.f),
                center + Vec3(std::cos(a1) * radius * sx, std::sin(a1) * radius, 0.f),
                color);
        }
    };
    auto hand = [&](float cx, float cy, float angle, float length, Vec3 color)
    {
        Vec3 dir(std::cos(angle) * sx, std::sin(angle), 0.f);
        Vec3 side(-std::sin(angle) * sx, std::cos(angle), 0.f);
        side = side * (length * 0.07f);
        Vec3 base(cx, cy, 0.f);
        Vec3 tip = base + dir * length;
        mesh.triangle(base - side, tip, base + side, color);
    };
    auto ticks = [&](float cx, float cy, float radius, int count, Vec3 color)
    {
        for (int i = 0; i < count; ++i)
        {
            float major = (i % (count / 4 == 0 ? 1 : 4)) == 0;
            float len = major ? radius * 0.28f : radius * 0.14f;
            hand(cx, cy, (static_cast<float>(i) / count) * 2.f * kPi, len, color);
        }
    };
    auto roundGauge = [&](float cx, float cy, float radius)
    {
        disc(cx, cy, radius, style.bezel * 0.45f);
        disc(cx, cy, radius * 0.90f, style.bezel);
        disc(cx, cy, radius * 0.78f, style.face);
        disc(cx, cy, radius * 0.74f, style.face * 0.92f + Vec3(0.04f, 0.04f, 0.05f));
        ticks(cx, cy, radius * 0.62f, 12, style.mark);
    };
    Vec3 metal = style.panel * 0.55f + Vec3(0.08f, 0.08f, 0.09f);
    Vec3 shade = metal * 0.62f;
    Vec3 glare = metal * 1.35f;
    for (int i = 0; i < 24; ++i)
    {
        float x0 = -1.f + (2.f * i) / 24.f;
        float x1 = -1.f + (2.f * (i + 1)) / 24.f;
        float mid = (x0 + x1) * 0.5f;
        float lip = -0.58f + 0.07f * std::cos(mid * kPi);
        rect(x0, -1.f, x1, lip, metal);
        rect(x0, lip, x1, lip + 0.035f, glare);
        rect(x0, -1.f, x1, -0.97f, shade);
    }
    auto strut = [&](float x0, float y0, float x1, float y1, float width)
    {
        Vec3 dir(x1 - x0, y1 - y0, 0.f);
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len < 0.001f)
        {
            return;
        }
        Vec3 n(-dir.y / len, dir.x / len, 0.f);
        n = n * width;
        Vec3 a(x0, y0, 0.f);
        Vec3 b(x1, y1, 0.f);
        mesh.triangle(a - n, b - n, b + n, Vec3(0.05f, 0.05f, 0.06f));
        mesh.triangle(a - n, b + n, a + n, Vec3(0.05f, 0.05f, 0.06f));
    };
    strut(-0.96f, -0.52f, -0.86f, 1.05f, 0.010f);
    strut(0.96f, -0.52f, 0.86f, 1.05f, 0.010f);
    const int bow = 8;
    for (int i = 0; i < bow; ++i)
    {
        float t0 = static_cast<float>(i) / bow;
        float t1 = static_cast<float>(i + 1) / bow;
        float x0 = -0.62f + t0 * 1.24f;
        float x1 = -0.62f + t1 * 1.24f;
        float y0 = -0.50f + std::sin(t0 * kPi) * 1.28f;
        float y1 = -0.50f + std::sin(t1 * kPi) * 1.28f;
        strut(x0, y0, x1, y1, 0.006f);
    }
    Vec3 sight = era == Era::Vietnam ? Vec3(0.35f, 1.f, 0.55f) : Vec3(1.f, 0.78f, 0.22f);
    mesh.triangle(Vec3(-0.07f, 0.0f, 0.f), Vec3(0.07f, 0.0f, 0.f), Vec3(0.f, 0.14f, 0.f), sight, 0.14f);
    auto rim = [&](float angle, float inner, float outer)
    {
        Vec3 dir(std::cos(angle) * sx, std::sin(angle), 0.f);
        Vec3 side(-std::sin(angle) * sx, std::cos(angle), 0.f);
        side = side * 0.0035f;
        Vec3 origin(0.f, 0.06f, 0.f);
        Vec3 a = origin + dir * inner - side;
        Vec3 b = origin + dir * outer - side;
        Vec3 c = origin + dir * outer + side;
        mesh.triangle(a, b, c, sight);
        mesh.triangle(a, c, origin + dir * inner + side, sight);
    };
    for (int i = 0; i < 16; ++i)
    {
        rim((static_cast<float>(i) / 16.f) * 2.f * kPi, 0.045f, 0.062f);
    }
    disc(0.f, 0.06f, 0.007f, sight);

    float rowY = -0.68f;
    float attitudeX = 0.f;
    float attitudeR = 0.105f;
    disc(attitudeX, rowY, attitudeR, style.bezel * 0.4f);
    disc(attitudeX, rowY, attitudeR * 0.9f, style.bezel);
    float shift = clampf(-reading.pitchRad / 0.7f, -0.85f, 0.85f) * attitudeR * 0.55f;
    float cr = std::cos(reading.rollRad);
    float sr = std::sin(reading.rollRad);
    Vec3 horizonOrigin(attitudeX, rowY, 0.f);
    for (int i = 0; i < 28; ++i)
    {
        float a0 = (static_cast<float>(i) / 28.f) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / 28.f) * 2.f * kPi;
        float u0 = std::cos(a0) * attitudeR * 0.72f;
        float r0 = std::sin(a0) * attitudeR * 0.72f;
        float u1 = std::cos(a1) * attitudeR * 0.72f;
        float r1 = std::sin(a1) * attitudeR * 0.72f;
        auto place = [&](float upLocal, float rightLocal) -> Vec3
        {
            float turnedUp = upLocal * cr - rightLocal * sr;
            float turnedRight = upLocal * sr + rightLocal * cr;
            return horizonOrigin + Vec3(turnedRight * sx, turnedUp, 0.f);
        };
        float mid = (u0 + u1) * 0.5f;
        mesh.triangle(horizonOrigin, place(u1, r1), place(u0, r0), mid > shift ? Vec3(0.28f, 0.52f, 0.82f) : Vec3(0.45f, 0.32f, 0.16f));
    }
    for (int ladder = -2; ladder <= 2; ++ladder)
    {
        if (ladder == 0)
        {
            continue;
        }
        float y = static_cast<float>(ladder) * attitudeR * 0.22f - shift;
        hand(attitudeX, rowY + y * cr, reading.rollRad, attitudeR * 0.28f, Vec3(0.95f, 0.95f, 0.9f));
    }
    hand(attitudeX, rowY, 0.f, attitudeR * 0.22f, Vec3(1.f, 0.85f, 0.2f));

    float xs[] = {-0.72f, -0.42f, 0.42f, 0.72f};
    float asiAngle = -2.3f + clampf(reading.iasKt / style.asiMaxKt, 0.f, 1.f) * 4.6f;
    float hundredAngle = std::fmod(std::fabs(reading.altFt), 1000.f) / 1000.f * 2.f * kPi;
    float thousandAngle = std::fmod(std::fabs(reading.altFt), 10000.f) / 10000.f * 2.f * kPi;
    roundGauge(xs[0], rowY, 0.078f);
    hand(xs[0], rowY, asiAngle, 0.14f, style.needle);
    roundGauge(xs[1], rowY, 0.078f);
    hand(xs[1], rowY, hundredAngle, 0.07f, style.needle);
    hand(xs[1], rowY, thousandAngle, 0.045f, style.mark);
    roundGauge(xs[2], rowY, 0.078f);
    for (int tick = 0; tick < 12; ++tick)
    {
        float card = (static_cast<float>(tick) / 12.f) * 2.f * kPi - reading.headingRad;
        hand(xs[2], rowY, card, tick % 3 == 0 ? 0.07f : 0.04f, style.mark);
    }
    hand(xs[2], rowY, 1.5708f, 0.035f, Vec3(0.9f, 0.15f, 0.1f));
    roundGauge(xs[3], rowY, 0.078f);
    hand(xs[3], rowY, reading.turnRad, 0.055f, style.needle);
    disc(xs[3] + reading.slip * 0.03f * sx, rowY - 0.04f, 0.010f, Vec3(0.95f, 0.95f, 0.9f));

    float lowX[] = {-0.72f, -0.42f, 0.f, 0.42f, 0.72f};
    float lowY = -0.84f;
    float lowAngles[] = {
        reading.vsFrac * 1.4f,
        -2.2f + reading.rpmFrac * 4.4f,
        -1.2f + reading.gFrac * 2.6f,
        -2.2f + reading.fuel * 4.4f,
        -2.2f + reading.ammoFrac * 4.4f,
    };
    for (int i = 0; i < 5; ++i)
    {
        roundGauge(lowX[i], lowY, 0.042f);
        hand(lowX[i], lowY, lowAngles[i], 0.07f, style.needle);
    }
    auto lamp = [&](float x, bool on, Vec3 hot)
    {
        rect(x, -0.58f, x + 0.055f, -0.52f, on ? hot : hot * 0.22f);
    };
    lamp(-0.28f, reading.stall, Vec3(1.f, 0.15f, 0.08f));
    lamp(-0.16f, reading.overG, Vec3(1.f, 0.78f, 0.12f));
    lamp(-0.04f, reading.lowFuel, Vec3(1.f, 0.78f, 0.12f));
    lamp(0.08f, reading.lowAmmo, Vec3(1.f, 0.15f, 0.08f));
    return mesh;
}

} // namespace yeager
