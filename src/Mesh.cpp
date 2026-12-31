// SPDX-License-Identifier: GPL-3.0-or-later
#include "Mesh.h"

#include <cmath>

namespace yeager
{
namespace
{

Vertex makeVertex(Vec3 position, Vec3 normal, Vec3 color, float alpha)
{
    Vertex vertex;
    vertex.px = position.x;
    vertex.py = position.y;
    vertex.pz = position.z;
    vertex.nx = normal.x;
    vertex.ny = normal.y;
    vertex.nz = normal.z;
    vertex.r = color.x;
    vertex.g = color.y;
    vertex.b = color.z;
    vertex.a = alpha;
    return vertex;
}

void addWing(Mesh& mesh, float side, Vec3 upper, Vec3 lower)
{
    Vec3 rootFront(1.20f, 0.06f, 0.42f * side);
    Vec3 rootBack(-1.45f, -0.02f, 0.48f * side);
    Vec3 tipFront(0.05f, 0.32f, 5.15f * side);
    Vec3 tipBack(-1.15f, 0.22f, 4.85f * side);
    Vec3 thickness(0.f, -0.08f, 0.f);
    Vec3 up(0.f, static_cast<float>(side > 0.f ? 1.f : 1.f), 0.f);
    mesh.quad(rootFront, tipFront, tipBack, rootBack, upper, Vec3(0.f, 1.f, 0.f));
    mesh.quad(
        rootFront + thickness,
        rootBack + thickness,
        tipBack + thickness,
        tipFront + thickness,
        lower,
        Vec3(0.f, -1.f, 0.f));
    mesh.quad(rootFront, rootFront + thickness, tipFront + thickness, tipFront, upper, tipFront - rootBack);
    mesh.quad(tipFront, tipFront + thickness, tipBack + thickness, tipBack, upper, Vec3(0.f, 0.f, side));
    mesh.quad(tipBack, tipBack + thickness, rootBack + thickness, rootBack, lower, rootBack - rootFront);
    (void)up;
}

void addBlotch(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color)
{
    mesh.quad(a, b, c, d, color, Vec3(0.f, 1.f, 0.f));
}

} // namespace

void Mesh::clear()
{
    vertices.clear();
}

void Mesh::triangle(Vec3 a, Vec3 b, Vec3 c, Vec3 color, float alpha)
{
    triangleColors(a, b, c, color, color, color);
    if (alpha != 1.f)
    {
        vertices[vertices.size() - 1].a = alpha;
        vertices[vertices.size() - 2].a = alpha;
        vertices[vertices.size() - 3].a = alpha;
    }
}

void Mesh::triangleColors(Vec3 a, Vec3 b, Vec3 c, Vec3 colorA, Vec3 colorB, Vec3 colorC)
{
    Vec3 normal = normalize(cross(b - a, c - a));
    if (length(normal) < 1.0e-6f)
    {
        normal = Vec3(0.f, 1.f, 0.f);
    }
    vertices.push_back(makeVertex(a, normal, colorA, 1.f));
    vertices.push_back(makeVertex(b, normal, colorB, 1.f));
    vertices.push_back(makeVertex(c, normal, colorC, 1.f));
}

void Mesh::quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color, Vec3 outward, float alpha)
{
    Vec3 normal = cross(b - a, c - a);
    if (dot(normal, outward) < 0.f)
    {
        triangle(a, c, b, color, alpha);
        triangle(a, d, c, color, alpha);
    }
    else
    {
        triangle(a, b, c, color, alpha);
        triangle(a, c, d, color, alpha);
    }
}

void Mesh::addBox(Vec3 lo, Vec3 hi, Vec3 color)
{
    addBoxPainted(lo, hi, color, color, color);
}

void Mesh::addBoxPainted(Vec3 lo, Vec3 hi, Vec3 top, Vec3 bottom, Vec3 sides)
{
    Vec3 p000(lo.x, lo.y, lo.z);
    Vec3 p001(lo.x, lo.y, hi.z);
    Vec3 p010(lo.x, hi.y, lo.z);
    Vec3 p011(lo.x, hi.y, hi.z);
    Vec3 p100(hi.x, lo.y, lo.z);
    Vec3 p101(hi.x, lo.y, hi.z);
    Vec3 p110(hi.x, hi.y, lo.z);
    Vec3 p111(hi.x, hi.y, hi.z);
    quad(p010, p110, p111, p011, top, Vec3(0.f, 1.f, 0.f));
    quad(p000, p001, p101, p100, bottom, Vec3(0.f, -1.f, 0.f));
    quad(p100, p101, p111, p110, sides, Vec3(1.f, 0.f, 0.f));
    quad(p001, p000, p010, p011, sides, Vec3(-1.f, 0.f, 0.f));
    quad(p001, p011, p111, p101, sides, Vec3(0.f, 0.f, 1.f));
    quad(p000, p100, p110, p010, sides, Vec3(0.f, 0.f, -1.f));
}

void Mesh::append(const Mesh& other)
{
    vertices.insert(vertices.end(), other.vertices.begin(), other.vertices.end());
}

Mesh makeArrow()
{
    const Vec3 upper(0.42f, 0.46f, 0.34f);
    const Vec3 lower(0.78f, 0.75f, 0.66f);
    const Vec3 canopy(0.12f, 0.16f, 0.20f);
    const Vec3 metal(0.16f, 0.16f, 0.15f);
    const Vec3 stripe(0.72f, 0.40f, 0.16f);
    const Vec3 rubber(0.08f, 0.08f, 0.08f);

    Mesh mesh;
    mesh.addBoxPainted(Vec3(-4.35f, -0.42f, -0.48f), Vec3(4.45f, 0.50f, 0.48f), upper, lower, upper);

    Vec3 tip(6.15f, 0.02f, 0.f);
    Vec3 noseRoot(4.45f, 0.04f, 0.f);
    Vec3 n0(4.45f, 0.50f, -0.48f);
    Vec3 n1(4.45f, 0.50f, 0.48f);
    Vec3 n2(4.45f, -0.42f, 0.48f);
    Vec3 n3(4.45f, -0.42f, -0.48f);
    auto noseFace = [&mesh, &noseRoot](Vec3 a, Vec3 b, Vec3 c, Vec3 color)
    {
        Vec3 normal = cross(b - a, c - a);
        Vec3 outward = ((a + b + c) / 3.f) - noseRoot;
        if (dot(normal, outward) < 0.f)
        {
            mesh.triangle(a, c, b, color);
        }
        else
        {
            mesh.triangle(a, b, c, color);
        }
    };
    noseFace(tip, n0, n1, upper);
    noseFace(tip, n1, n2, upper);
    noseFace(tip, n2, n3, lower);
    noseFace(tip, n3, n0, upper);

    mesh.addBox(Vec3(0.70f, 0.38f, -0.30f), Vec3(3.15f, 0.98f, 0.30f), canopy);
    mesh.addBox(Vec3(-4.70f, -0.16f, -0.18f), Vec3(-4.30f, 0.16f, 0.18f), metal);
    mesh.addBox(Vec3(0.40f, -0.02f, 0.48f), Vec3(2.40f, 0.10f, 0.58f), stripe);
    mesh.addBox(Vec3(0.40f, -0.02f, -0.58f), Vec3(2.40f, 0.10f, -0.48f), stripe);

    addWing(mesh, 1.f, upper, lower);
    addWing(mesh, -1.f, upper, lower);

    const Vec3 dark(0.18f, 0.22f, 0.12f);
    const Vec3 tan(0.64f, 0.54f, 0.30f);
    addBlotch(mesh, Vec3(-3.1f, 0.53f, -0.42f), Vec3(-0.4f, 0.53f, -0.36f), Vec3(-0.8f, 0.53f, 0.28f), Vec3(-3.3f, 0.53f, 0.34f), dark);
    addBlotch(mesh, Vec3(1.2f, 0.53f, -0.38f), Vec3(3.6f, 0.53f, -0.28f), Vec3(3.4f, 0.53f, 0.34f), Vec3(1.0f, 0.53f, 0.26f), tan);
    addBlotch(mesh, Vec3(-0.8f, 0.53f, -0.28f), Vec3(1.3f, 0.53f, -0.22f), Vec3(1.0f, 0.53f, 0.40f), Vec3(-1.0f, 0.53f, 0.36f), dark);
    for (float side : {1.f, -1.f})
    {
        addBlotch(mesh, Vec3(0.85f, 0.18f, 0.85f * side), Vec3(0.25f, 0.28f, 2.85f * side), Vec3(-0.75f, 0.26f, 2.55f * side),
            Vec3(-0.25f, 0.16f, 0.75f * side), dark);
        addBlotch(mesh, Vec3(-0.15f, 0.20f, 2.95f * side), Vec3(-0.75f, 0.30f, 4.65f * side), Vec3(-1.35f, 0.28f, 4.35f * side),
            Vec3(-0.75f, 0.18f, 2.75f * side), tan);
    }

    auto disc = [&](Vec3 center, float radius, Vec3 color)
    {
        const int slices = 10;
        for (int i = 0; i < slices; ++i)
        {
            float a0 = (static_cast<float>(i) / slices) * 2.f * kPi;
            float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi;
            Vec3 p0 = center + Vec3(std::cos(a0) * radius, 0.f, std::sin(a0) * radius);
            Vec3 p1 = center + Vec3(std::cos(a1) * radius, 0.f, std::sin(a1) * radius);
            mesh.triangle(center, p1, p0, color);
        }
    };
    const Vec3 white(0.93f, 0.94f, 0.90f);
    const Vec3 roundel(0.18f, 0.32f, 0.62f);
    const Vec3 dot(0.75f, 0.16f, 0.12f);
    for (float side : {1.f, -1.f})
    {
        Vec3 mark(0.55f, 0.34f, 2.35f * side);
        disc(mark, 0.62f, white);
        disc(mark + Vec3(0.f, 0.02f, 0.f), 0.40f, roundel);
        disc(mark + Vec3(0.f, 0.04f, 0.f), 0.16f, dot);
    }

    mesh.addBoxPainted(Vec3(-4.15f, 0.35f, -0.06f), Vec3(-3.15f, 1.85f, 0.06f), upper, upper, upper);
    mesh.addBox(Vec3(-3.85f, 1.05f, -0.08f), Vec3(-3.35f, 1.55f, 0.08f), white);
    mesh.addBoxPainted(Vec3(-4.25f, 0.02f, -1.70f), Vec3(-3.15f, 0.10f, 1.70f), upper, lower, upper);

    mesh.addBox(Vec3(-0.35f, -1.35f, 0.72f), Vec3(0.05f, -0.85f, 0.92f), rubber);
    mesh.addBox(Vec3(-0.35f, -1.35f, -0.92f), Vec3(0.05f, -0.85f, -0.72f), rubber);
    mesh.addBox(Vec3(3.05f, -1.35f, -0.08f), Vec3(3.40f, -0.55f, 0.08f), rubber);
    return mesh;
}

Mesh makeScenery()
{
    Mesh mesh;
    const Vec3 grassA(0.47f, 0.50f, 0.32f);
    const Vec3 grassB(0.36f, 0.42f, 0.26f);
    const Vec3 concrete(0.42f, 0.42f, 0.40f);
    const Vec3 paint(0.86f, 0.84f, 0.72f);
    const Vec3 tower(0.55f, 0.56f, 0.58f);
    const Vec3 roof(0.48f, 0.28f, 0.20f);
    const Vec3 glass(0.25f, 0.32f, 0.36f);

    const float extent = 8000.f;
    const float cell = 100.f;
    for (float x = -extent; x < extent; x += cell)
    {
        for (float z = -extent; z < extent; z += cell)
        {
            int ix = static_cast<int>(std::floor((x + extent) / cell));
            int iz = static_cast<int>(std::floor((z + extent) / cell));
            Vec3 color = ((ix + iz) & 1) ? grassA : grassB;
            mesh.quad(
                Vec3(x, 0.f, z),
                Vec3(x + cell, 0.f, z),
                Vec3(x + cell, 0.f, z + cell),
                Vec3(x, 0.f, z + cell),
                color,
                Vec3(0.f, 1.f, 0.f));
        }
    }

    mesh.addBox(Vec3(-100.f, 0.04f, -22.f), Vec3(1700.f, 0.10f, 22.f), concrete);
    for (float x = -70.f; x < 1650.f; x += 48.f)
    {
        mesh.addBox(Vec3(x, 0.11f, -0.7f), Vec3(x + 22.f, 0.16f, 0.7f), paint);
    }
    for (int stripe = -3; stripe <= 3; ++stripe)
    {
        float z0 = stripe * 5.5f;
        mesh.addBox(Vec3(-100.f, 0.11f, z0), Vec3(-78.f, 0.16f, z0 + 2.2f), paint);
    }

    mesh.addBoxPainted(Vec3(-20.f, 0.1f, 48.f), Vec3(8.f, 16.f, 68.f), tower, tower, tower);
    mesh.addBox(Vec3(-18.f, 16.f, 50.f), Vec3(6.f, 22.f, 66.f), glass);
    mesh.addBoxPainted(Vec3(40.f, 0.1f, -110.f), Vec3(130.f, 9.f, -55.f), roof, concrete, concrete);
    return mesh;
}

Mesh makeEngineVisual(Vec3 position, Quat orientation, float throttle, bool jet, float timeSeconds)
{
    Mesh mesh;
    Vec3 forward = orientation.rotate(Vec3(1.f, 0.f, 0.f));
    Vec3 up = orientation.rotate(Vec3(0.f, 1.f, 0.f));
    Vec3 right = orientation.rotate(Vec3(0.f, 0.f, 1.f));
    if (length(forward) < 0.5f)
    {
        return mesh;
    }
    if (jet)
    {
        if (throttle < 0.45f)
        {
            return mesh;
        }
        float flicker = 0.85f + 0.15f * std::sin(timeSeconds * 47.f + position.x);
        const bool burner = throttle > 0.82f;
        float lengthM = (1.4f + throttle * 6.5f) * flicker;
        float radius = 0.28f + throttle * 0.55f;
        if (burner)
        {
            lengthM *= 1.28f;
            radius *= 1.12f;
        }
        Vec3 root = position - forward * 4.7f;
        Vec3 tip = root - forward * lengthM;
        Vec3 hot(1.f, 0.92f, 0.45f);
        Vec3 flame(1.f, 0.42f, 0.08f);
        Vec3 glow(1.f, 0.28f, 0.05f);
        const int slices = 12;
        for (int i = 0; i < slices; ++i)
        {
            float a0 = (static_cast<float>(i) / slices) * 2.f * kPi + timeSeconds * 6.f;
            float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi + timeSeconds * 6.f;
            Vec3 s0 = right * std::cos(a0) + up * std::sin(a0);
            Vec3 s1 = right * std::cos(a1) + up * std::sin(a1);
            mesh.quad(root + s0 * 0.34f, root + s1 * 0.34f, tip + s1 * radius * 1.18f, tip + s0 * radius * 1.18f, glow, up, 0.28f);
            mesh.quad(root + s0 * 0.22f, root + s1 * 0.22f, tip + s1 * radius, tip + s0 * radius, flame, up, 0.58f);
            mesh.quad(root, root, tip + s1 * radius * 0.35f, tip + s0 * radius * 0.35f, hot, up, 0.84f);
        }
        if (burner)
        {
            Vec3 diamond(1.f, 0.96f, 0.78f);
            Vec3 shock(0.72f, 0.86f, 1.f);
            for (int node = 1; node <= 3; ++node)
            {
                float t = static_cast<float>(node) / 4.f;
                Vec3 at = root - forward * (lengthM * t);
                float rad = radius * (0.78f - t * 0.10f);
                for (int i = 0; i < slices; ++i)
                {
                    float a0 = (static_cast<float>(i) / slices) * 2.f * kPi;
                    float a1 = (static_cast<float>(i + 1) / slices) * 2.f * kPi;
                    Vec3 p0 = at + right * (std::cos(a0) * rad) + up * (std::sin(a0) * rad);
                    Vec3 p1 = at + right * (std::cos(a1) * rad) + up * (std::sin(a1) * rad);
                    Vec3 c0 = at + right * (std::cos(a0) * rad * 0.42f) + up * (std::sin(a0) * rad * 0.42f);
                    Vec3 c1 = at + right * (std::cos(a1) * rad * 0.42f) + up * (std::sin(a1) * rad * 0.42f);
                    mesh.triangle(at, p1, p0, shock, 0.55f);
                    mesh.triangle(at, c1, c0, diamond, 0.95f);
                }
            }
        }
        return mesh;
    }

    Vec3 hub = position + forward * 6.25f;
    float spin = timeSeconds * (16.f + throttle * 62.f);
    Vec3 haze(0.62f, 0.60f, 0.52f);
    const int wedges = 14;
    for (int i = 0; i < wedges; ++i)
    {
        float a0 = spin + (static_cast<float>(i) / wedges) * 2.f * kPi;
        float a1 = spin + (static_cast<float>(i + 1) / wedges) * 2.f * kPi;
        Vec3 d0 = right * std::cos(a0) + up * std::sin(a0);
        Vec3 d1 = right * std::cos(a1) + up * std::sin(a1);
        mesh.quad(hub, hub + d0 * 1.65f, hub + d1 * 1.65f, hub, haze, forward, 0.38f);
    }
    Vec3 streak(0.22f, 0.20f, 0.16f);
    for (int blade = 0; blade < 2; ++blade)
    {
        float a = spin * 1.07f + blade * kPi;
        Vec3 dir = right * std::cos(a) + up * std::sin(a);
        Vec3 side = right * -std::sin(a) + up * std::cos(a);
        mesh.quad(hub - dir * 1.55f - side * 0.07f, hub + dir * 1.55f - side * 0.07f, hub + dir * 1.55f + side * 0.07f,
            hub - dir * 1.55f + side * 0.07f, streak, forward, 0.48f);
    }
    return mesh;
}

Mesh makeDisc(int segments)
{
    Mesh mesh;
    if (segments < 3)
    {
        segments = 3;
    }
    Vec3 color(0.f, 0.f, 0.f);
    for (int i = 0; i < segments; ++i)
    {
        float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * 2.f * kPi;
        float a1 = (static_cast<float>(i + 1) / static_cast<float>(segments)) * 2.f * kPi;
        Vec3 p0(std::cos(a0), 0.f, std::sin(a0));
        Vec3 p1(std::cos(a1), 0.f, std::sin(a1));
        mesh.triangle(Vec3(0.f, 0.f, 0.f), p1, p0, color, 0.35f);
    }
    return mesh;
}

} // namespace yeager
