// SPDX-License-Identifier: GPL-3.0-or-later
#include "Points.h"

namespace yeager
{
namespace
{

int readU16(const std::vector<std::uint8_t>& body, int at)
{
    return int(body[static_cast<std::size_t>(at)]) | (int(body[static_cast<std::size_t>(at + 1)]) << 8);
}

int readI16(const std::vector<std::uint8_t>& body, int at)
{
    int value = readU16(body, at);
    if (value >= 32768)
    {
        value -= 65536;
    }
    return value;
}

void addEdge(Mesh& mesh, Vec3 a, Vec3 b, Vec3 color)
{
    Vec3 delta = b - a;
    float len = length(delta);
    if (len < 1.0e-4f)
    {
        return;
    }
    Vec3 dir = delta / len;
    Vec3 side = cross(dir, Vec3(0.f, 1.f, 0.f));
    if (length(side) < 0.2f)
    {
        side = Vec3(0.f, 0.f, 1.f);
    }
    side = normalize(side) * 0.08f;
    mesh.quad(a - side, b - side, b + side, a + side, color, Vec3(0.f, 1.f, 0.f));
}

} // namespace

Result<PointFile> readPointFile(const std::vector<std::uint8_t>& body, const std::string& name)
{
    if (body.size() < 28)
    {
        return Result<PointFile>::failure(name + " is shorter than a point-file header");
    }
    int vertexAt[3];
    int polyAt[3];
    for (int i = 0; i < 3; ++i)
    {
        vertexAt[i] = readU16(body, 4 + i * 2);
        polyAt[i] = readU16(body, 0x0A + i * 2);
    }
    int lod = -1;
    for (int i = 2; i >= 0; --i)
    {
        if (vertexAt[i] != 0)
        {
            lod = i;
            break;
        }
    }
    if (lod < 0)
    {
        return Result<PointFile>::failure(name + " has no vertex section");
    }

    std::vector<int> bounds;
    bounds.push_back(static_cast<int>(body.size()));
    for (int i = 0; i < 3; ++i)
    {
        if (vertexAt[i] != 0)
        {
            bounds.push_back(vertexAt[i]);
        }
        if (polyAt[i] != 0)
        {
            bounds.push_back(polyAt[i]);
        }
        int sub = readU16(body, 0x10 + i * 2);
        if (sub != 0)
        {
            bounds.push_back(sub);
        }
    }
    int next = static_cast<int>(body.size());
    for (int bound : bounds)
    {
        if (bound > vertexAt[lod] && bound < next)
        {
            next = bound;
        }
    }
    if (vertexAt[lod] < 0 || next > static_cast<int>(body.size()) || next < vertexAt[lod])
    {
        return Result<PointFile>::failure(name + " vertex section is out of range");
    }
    int count = (next - vertexAt[lod]) / 6;
    PointFile file;
    file.name = name;
    file.vertices.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
    {
        int at = vertexAt[lod] + i * 6;
        file.vertices.push_back(Vec3(
            static_cast<float>(readI16(body, at)),
            static_cast<float>(readI16(body, at + 2)),
            static_cast<float>(readI16(body, at + 4))));
    }
    if (polyAt[lod] > 0 && polyAt[lod] < static_cast<int>(body.size()))
    {
        int polyEnd = static_cast<int>(body.size());
        for (int bound : bounds)
        {
            if (bound > polyAt[lod] && bound < polyEnd)
            {
                polyEnd = bound;
            }
        }
        int parents = polyEnd - polyAt[lod];
        if (parents > count)
        {
            parents = count;
        }
        for (int i = 0; i < parents; ++i)
        {
            file.parent.push_back(body[static_cast<std::size_t>(polyAt[lod] + i)]);
        }
    }
    return Result<PointFile>::success(std::move(file));
}

Mesh meshFromPoints(const PointFile& points, float longestMeters)
{
    Mesh mesh;
    if (points.vertices.empty())
    {
        return mesh;
    }
    Vec3 lo = points.vertices[0];
    Vec3 hi = points.vertices[0];
    for (Vec3 vertex : points.vertices)
    {
        lo.x = std::min(lo.x, vertex.x);
        lo.y = std::min(lo.y, vertex.y);
        lo.z = std::min(lo.z, vertex.z);
        hi.x = std::max(hi.x, vertex.x);
        hi.y = std::max(hi.y, vertex.y);
        hi.z = std::max(hi.z, vertex.z);
    }
    float span = std::max(hi.x - lo.x, std::max(hi.y - lo.y, hi.z - lo.z));
    if (span < 1.f)
    {
        span = 1.f;
    }
    float scale = longestMeters / span;
    Vec3 mid = (lo + hi) * 0.5f;
    std::vector<Vec3> placed;
    placed.reserve(points.vertices.size());
    for (Vec3 vertex : points.vertices)
    {
        placed.push_back((vertex - mid) * scale);
    }
    Vec3 color(0.62f, 0.66f, 0.58f);
    bool linked = false;
    for (std::size_t i = 0; i < points.parent.size() && i < placed.size(); ++i)
    {
        int parent = points.parent[i];
        if (parent == 0xFF || parent < 0 || static_cast<std::size_t>(parent) >= placed.size() ||
            static_cast<std::size_t>(parent) == i)
        {
            continue;
        }
        addEdge(mesh, placed[i], placed[static_cast<std::size_t>(parent)], color);
        linked = true;
    }
    if (!linked)
    {
        for (std::size_t i = 1; i < placed.size(); ++i)
        {
            addEdge(mesh, placed[i - 1], placed[i], color);
        }
    }
    return mesh;
}

} // namespace yeager
