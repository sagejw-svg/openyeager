// SPDX-License-Identifier: GPL-3.0-or-later
#include "HudFont.h"

#include <cmath>

namespace yeager
{
namespace
{

struct Glyph
{
    char ch;
    const char* segments;
};

// Each segment is "x0,y0,x1,y1" on a 0..4 by 0..6 grid, y down.
const Glyph kGlyphs[] = {
    {' ', ""},
    {'0', "0,0,4,0;4,0,4,6;4,6,0,6;0,6,0,0"},
    {'1', "2,0,2,6;1,1,2,0;1,6,3,6"},
    {'2', "0,0,4,0;4,0,4,3;4,3,0,3;0,3,0,6;0,6,4,6"},
    {'3', "0,0,4,0;4,0,4,6;0,6,4,6;0,3,4,3"},
    {'4', "0,0,0,3;0,3,4,3;4,0,4,6"},
    {'5', "4,0,0,0;0,0,0,3;0,3,4,3;4,3,4,6;4,6,0,6"},
    {'6', "4,0,0,0;0,0,0,6;0,6,4,6;4,6,4,3;4,3,0,3"},
    {'7', "0,0,4,0;4,0,2,6"},
    {'8', "0,0,4,0;4,0,4,6;4,6,0,6;0,6,0,0;0,3,4,3"},
    {'9', "4,6,4,0;4,0,0,0;0,0,0,3;0,3,4,3"},
    {'A', "0,6,0,2;0,2,2,0;2,0,4,2;4,2,4,6;0,3,4,3"},
    {'B', "0,0,0,6;0,0,3,0;3,0,4,1;4,1,4,2;4,2,3,3;3,3,0,3;3,3,4,4;4,4,4,5;4,5,3,6;3,6,0,6"},
    {'C', "4,1,3,0;3,0,1,0;1,0,0,1;0,1,0,5;0,5,1,6;1,6,3,6;3,6,4,5"},
    {'D', "0,0,0,6;0,0,2,0;2,0,4,2;4,2,4,4;4,4,2,6;2,6,0,6"},
    {'E', "4,0,0,0;0,0,0,6;0,6,4,6;0,3,3,3"},
    {'F', "4,0,0,0;0,0,0,6;0,3,3,3"},
    {'G', "4,1,3,0;3,0,1,0;1,0,0,1;0,1,0,5;0,5,1,6;1,6,3,6;3,6,4,5;4,5,4,3;4,3,2,3"},
    {'H', "0,0,0,6;4,0,4,6;0,3,4,3"},
    {'I', "1,0,3,0;2,0,2,6;1,6,3,6"},
    {'J', "1,0,4,0;3,0,3,5;3,5,2,6;2,6,1,6;1,6,0,5"},
    {'K', "0,0,0,6;3,0,0,3;0,3,4,6"},
    {'L', "0,0,0,6;0,6,4,6"},
    {'M', "0,6,0,0;0,0,2,3;2,3,4,0;4,0,4,6"},
    {'N', "0,6,0,0;0,0,4,6;4,6,4,0"},
    {'O', "1,0,3,0;3,0,4,1;4,1,4,5;4,5,3,6;3,6,1,6;1,6,0,5;0,5,0,1;0,1,1,0"},
    {'P', "0,6,0,0;0,0,3,0;3,0,4,1;4,1,4,2;4,2,3,3;3,3,0,3"},
    {'Q', "1,0,3,0;3,0,4,1;4,1,4,5;4,5,3,6;3,6,1,6;1,6,0,5;0,5,0,1;0,1,1,0;2,4,4,6"},
    {'R', "0,6,0,0;0,0,3,0;3,0,4,1;4,1,4,2;4,2,3,3;3,3,0,3;2,3,4,6"},
    {'S', "4,1,3,0;3,0,1,0;1,0,0,1;0,1,0,2;0,2,1,3;1,3,3,3;3,3,4,4;4,4,4,5;4,5,3,6;3,6,1,6;1,6,0,5"},
    {'T', "0,0,4,0;2,0,2,6"},
    {'U', "0,0,0,5;0,5,1,6;1,6,3,6;3,6,4,5;4,5,4,0"},
    {'V', "0,0,2,6;2,6,4,0"},
    {'W', "0,0,0,6;0,6,2,3;2,3,4,6;4,6,4,0"},
    {'X', "0,0,4,6;4,0,0,6"},
    {'Y', "0,0,2,3;4,0,2,3;2,3,2,6"},
    {'Z', "0,0,4,0;4,0,0,6;0,6,4,6"},
    {'-', "0,3,4,3"},
    {'+', "0,3,4,3;2,1,2,5"},
    {'.', "2,5,2,6"},
    {',', "2,5,1,6"},
    {':', "2,1,2,2;2,4,2,5"},
    {'/', "0,6,4,0"},
    {'%', "0,0,1,1;3,5,4,6;4,0,0,6"},
    {'(', "3,0,1,1;1,1,1,5;1,5,3,6"},
    {')', "1,0,3,1;3,1,3,5;3,5,1,6"},
    {'\'', "2,0,2,2"},
    {'?', "0,1,1,0;1,0,3,0;3,0,4,1;4,1,2,3;2,3,2,4;2,5,2,6"},
    {'!', "2,0,2,4;2,5,2,6"},
    {'>', "0,0,4,3;4,3,0,6"},
    {'<', "4,0,0,3;0,3,4,6"},
    {'[', "3,0,1,0;1,0,1,6;1,6,3,6"},
    {']', "1,0,3,0;3,0,3,6;3,6,1,6"},
    {'_', "0,6,4,6"},
    {'=', "0,2,4,2;0,4,4,4"},
    {'\\', "0,0,4,6"},
};

const Glyph* findGlyph(char ch)
{
    if (ch >= 'a' && ch <= 'z')
    {
        ch = static_cast<char>(ch - 'a' + 'A');
    }
    for (const Glyph& glyph : kGlyphs)
    {
        if (glyph.ch == ch)
        {
            return &glyph;
        }
    }
    return nullptr;
}

void addSegment(std::vector<GlyphQuad>& out, float x0, float y0, float x1, float y1, float thickness)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f)
    {
        return;
    }
    float nx = -dy / len * thickness * 0.5f;
    float ny = dx / len * thickness * 0.5f;
    GlyphQuad quad;
    quad.x0 = x0 + nx;
    quad.y0 = y0 + ny;
    quad.x1 = x1 + nx;
    quad.y1 = y1 + ny;
    quad.x2 = x1 - nx;
    quad.y2 = y1 - ny;
    quad.x3 = x0 - nx;
    quad.y3 = y0 - ny;
    out.push_back(quad);
}

void layoutGlyph(const Glyph& glyph, float originX, float originY, float scale, std::vector<GlyphQuad>& out)
{
    const char* text = glyph.segments;
    while (*text)
    {
        int coords[4];
        for (int i = 0; i < 4; ++i)
        {
            if (*text < '0' || *text > '9')
            {
                return;
            }
            coords[i] = *text - '0';
            ++text;
            if (i < 3)
            {
                if (*text != ',')
                {
                    return;
                }
                ++text;
            }
        }
        addSegment(
            out,
            originX + static_cast<float>(coords[0]) * scale,
            originY + static_cast<float>(coords[1]) * scale,
            originX + static_cast<float>(coords[2]) * scale,
            originY + static_cast<float>(coords[3]) * scale,
            scale * 0.55f);
        if (*text == ';')
        {
            ++text;
        }
    }
}

} // namespace

void layoutGlyphQuads(const std::string& text, float originX, float originY, float scale, std::vector<GlyphQuad>& out)
{
    float pen = originX;
    const float advance = 6.f * scale;
    for (char ch : text)
    {
        const Glyph* glyph = findGlyph(ch);
        if (!glyph)
        {
            Glyph box{'?', "0,0,4,0;4,0,4,6;4,6,0,6;0,6,0,0"};
            layoutGlyph(box, pen, originY, scale, out);
        }
        else if (glyph->segments[0] != '\0')
        {
            layoutGlyph(*glyph, pen, originY, scale, out);
        }
        pen += advance;
    }
}

float measureText(const std::string& text, float scale)
{
    return static_cast<float>(text.size()) * 6.f * scale;
}

} // namespace yeager
