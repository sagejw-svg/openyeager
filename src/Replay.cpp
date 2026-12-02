// SPDX-License-Identifier: GPL-3.0-or-later
#include "Replay.h"

namespace yeager
{

void ReplayTape::clear()
{
    m_frames.clear();
}

int ReplayTape::size() const
{
    return static_cast<int>(m_frames.size());
}

float ReplayTape::beginTime() const
{
    if (m_frames.empty())
    {
        return 0.f;
    }
    return m_frames.front().time;
}

float ReplayTape::endTime() const
{
    if (m_frames.empty())
    {
        return 0.f;
    }
    return m_frames.back().time;
}

void ReplayTape::capture(float time, const ReplayFrame& frame)
{
    if (!m_frames.empty() && time + 0.001f < m_frames.back().time)
    {
        m_frames.clear();
    }
    if (!m_frames.empty() && time < m_frames.back().time + kInterval)
    {
        return;
    }
    ReplayFrame stored = frame;
    stored.time = time;
    m_frames.push_back(stored);
    if (static_cast<int>(m_frames.size()) > kMaxFrames)
    {
        m_frames.erase(m_frames.begin());
    }
}

bool ReplayTape::at(float time, ReplayFrame& out) const
{
    if (m_frames.empty() || time > m_frames.back().time + 0.02f)
    {
        return false;
    }
    out = m_frames.front();
    for (const ReplayFrame& frame : m_frames)
    {
        if (frame.time <= time + 0.0001f)
        {
            out = frame;
        }
        else
        {
            break;
        }
    }
    return true;
}

} // namespace yeager
