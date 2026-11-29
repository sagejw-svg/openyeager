// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Mesh.h"

#include <string>
#include <vector>

namespace yeager
{

struct PointFile
{
    std::string name;
    std::vector<Vec3> vertices;
    std::vector<int> parent;
};

Result<PointFile> readPointFile(const std::vector<std::uint8_t>& body, const std::string& name);

Mesh meshFromPoints(const PointFile& points, float longestMeters);

} // namespace yeager
