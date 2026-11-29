// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

namespace yeager
{

struct GlyphQuad
{
    float x0, y0;
    float x1, y1;
    float x2, y2;
    float x3, y3;
};

// Stroke font in pixel space. y grows downward. Unknown characters become a box.
void layoutGlyphQuads(const std::string& text, float originX, float originY, float scale, std::vector<GlyphQuad>& out);

float measureText(const std::string& text, float scale);

} // namespace yeager
