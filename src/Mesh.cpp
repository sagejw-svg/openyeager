// SPDX-License-Identifier: GPL-3.0-or-later
#include "Mesh.h"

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

    mesh.addBoxPainted(Vec3(-4.15f, 0.35f, -0.06f), Vec3(-3.15f, 1.85f, 0.06f), upper, upper, upper);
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
