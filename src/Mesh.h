// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <vector>

namespace yeager
{

struct Vertex
{
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b, a;
};

struct Mesh
{
    std::vector<Vertex> vertices;

    void clear();
    void triangle(Vec3 a, Vec3 b, Vec3 c, Vec3 color, float alpha = 1.f);
    void triangleColors(Vec3 a, Vec3 b, Vec3 c, Vec3 colorA, Vec3 colorB, Vec3 colorC);
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color, Vec3 outward, float alpha = 1.f);
    void addBox(Vec3 lo, Vec3 hi, Vec3 color);
    void addBoxPainted(Vec3 lo, Vec3 hi, Vec3 top, Vec3 bottom, Vec3 sides);
    void append(const Mesh& other);
};

Mesh makeArrow();
Mesh makeScenery();
Mesh makeDisc(int segments);

// Translucent prop disc or jet exhaust, in world space. A jet below about
// half throttle returns an empty mesh. Above about 82 percent the plume
// lengthens and adds shock diamonds. Original geometry, not a converted model.
Mesh makeEngineVisual(Vec3 position, Quat orientation, float throttle, bool jet, float timeSeconds);

} // namespace yeager
