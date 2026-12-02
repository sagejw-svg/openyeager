// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <vector>

namespace yeager
{

// One aircraft in a recorded fight. shown is false when that slot is empty
// or already destroyed.
struct ReplayBody
{
    Vec3 position;
    Quat orientation;
    bool shown;

    ReplayBody()
        : orientation(Quat::identity())
        , shown(false)
    {
    }
};

struct ReplayFrame
{
    float time;
    ReplayBody player;
    ReplayBody bandit;
    ReplayBody wing;
    ReplayBody extra;

    ReplayFrame()
        : time(0.f)
    {
    }
};

// Positions from the fight that is flying now. Samples are about a tenth of
// a second apart, and only the last minute and a half is kept. This is not
// a 1991 replay file.
class ReplayTape
{
public:
    static constexpr float kInterval = 0.1f;
    static constexpr int kMaxFrames = 900;

    void clear();
    int size() const;
    float beginTime() const;
    float endTime() const;

    // Stores a sample when time has moved at least kInterval past the last one.
    // A time that jumps backward replaces the tape with this sample.
    void capture(float time, const ReplayFrame& frame);

    // The latest sample at or before time. False when the tape is empty or
    // time is past the last sample.
    bool at(float time, ReplayFrame& out) const;

private:
    std::vector<ReplayFrame> m_frames;
};

} // namespace yeager
