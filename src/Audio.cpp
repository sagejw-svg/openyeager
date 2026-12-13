// SPDX-License-Identifier: GPL-3.0-or-later
#include "Audio.h"

#include <cmath>

namespace yeager
{
namespace
{

float clampSample(float value)
{
    if (value > 1.f)
    {
        return 1.f;
    }
    if (value < -1.f)
    {
        return -1.f;
    }
    return value;
}

} // namespace

Synth::Synth()
    : m_enginePhase(0.f)
    , m_noise(0.2f)
    , m_gun(0.f)
    , m_hit(0.f)
    , m_blast(0.f)
    , m_stall(0.f)
    , m_warn(0.f)
    , m_click(0.f)
    , m_rng(0x12345678u)
{
}

float Synth::engineEnergy(const AudioFrame& frame) const
{
    float speed = frame.airspeedMps < 0.f ? 0.f : frame.airspeedMps;
    if (frame.era <= 0)
    {
        return 0.15f + frame.throttle * 0.7f + speed * 0.0015f;
    }
    return 0.2f + frame.throttle * 0.65f + speed * 0.002f;
}

void Synth::mix(float* destination, int frames, AudioFrame& frame)
{
    if (frame.gun)
    {
        m_gun = frame.era <= 0 ? 0.09f : 0.05f;
    }
    if (frame.hit)
    {
        m_hit = 0.12f;
    }
    if (frame.explosion)
    {
        m_blast = 0.55f;
    }
    if (frame.stall)
    {
        m_stall = m_stall < 0.05f ? 0.22f : m_stall;
    }
    if (frame.warnG || frame.warnFuel || frame.warnAmmo)
    {
        m_warn = m_warn < 0.02f ? 0.18f : m_warn;
    }
    if (frame.click)
    {
        m_click = 0.03f;
    }
    frame.gun = false;
    frame.hit = false;
    frame.explosion = false;
    frame.click = false;

    const float master = frame.muted ? 0.f : frame.master;
    const float fx = frame.effects * master;
    const float rate = static_cast<float>(kRate);
    float hz = frame.era <= 0 ? (48.f + frame.throttle * 70.f + frame.airspeedMps * 0.12f)
                              : (160.f + frame.throttle * 520.f + frame.airspeedMps * 0.35f);
    if (hz < 20.f)
    {
        hz = 20.f;
    }
    const float engineGain = engineEnergy(frame) * master;

    for (int i = 0; i < frames; ++i)
    {
        m_rng = m_rng * 1664525u + 1013904223u;
        float white = static_cast<float>(static_cast<int>(m_rng >> 16) - 32768) / 32768.f;
        m_noise = m_noise * 0.96f + white * 0.04f;
        m_enginePhase += hz / rate;
        if (m_enginePhase >= 1.f)
        {
            m_enginePhase -= std::floor(m_enginePhase);
        }
        float engine = 0.f;
        float twoPi = 6.2831853f;
        if (frame.era <= 0)
        {
            float fundamental = std::sin(m_enginePhase * twoPi);
            float second = std::sin(m_enginePhase * twoPi * 2.f);
            float sub = std::sin(m_enginePhase * twoPi * 0.5f);
            float blade = std::fmod(m_enginePhase * 3.f, 1.f);
            float chop = blade < (0.05f + frame.throttle * 0.04f) ? 0.65f : 0.f;
            float buzz = std::sin(m_enginePhase * twoPi * 7.f) * frame.throttle * 0.08f;
            engine = sub * 0.22f + fundamental * 0.24f + second * 0.14f + chop * frame.throttle + buzz + m_noise * 0.1f;
        }
        else
        {
            float whine = std::sin(m_enginePhase * twoPi);
            float overtone = std::sin(m_enginePhase * twoPi * 2.4f);
            float scream = std::sin(m_enginePhase * twoPi * 5.f) * frame.throttle;
            engine = whine * 0.16f + overtone * 0.1f + scream * 0.06f + m_noise * (0.18f + frame.throttle * 0.7f);
        }
        float wind = std::fabs(m_noise) * frame.airspeedMps / 120.f;
        if (wind > 1.1f)
        {
            wind = 1.1f;
        }
        if (wind < 0.f)
        {
            wind = 0.f;
        }
        if (frame.stall)
        {
            wind += std::fabs(white) * 0.28f;
        }
        float shot = 0.f;
        if (m_gun > 0.f)
        {
            if (frame.era <= 0)
            {
                shot += white * 1.05f + (m_gun > 0.05f ? 0.25f : 0.f);
            }
            else
            {
                shot += white * 0.45f + std::sin(m_gun * 140.f) * 0.55f;
            }
            m_gun -= 1.f / rate;
        }
        if (m_hit > 0.f)
        {
            shot += std::sin(m_hit * 90.f) * 0.45f + white * 0.15f;
            m_hit -= 1.f / rate;
        }
        if (m_blast > 0.f)
        {
            shot += m_noise * (m_blast / 0.55f) * 1.3f + std::sin(m_blast * 30.f) * 0.2f;
            m_blast -= 0.55f / rate;
        }
        if (m_stall > 0.f)
        {
            float horn = std::sin(m_enginePhase * 18.f) > 0.f ? 0.35f : 0.f;
            shot += horn;
            m_stall -= 1.f / rate;
        }
        if (m_warn > 0.f)
        {
            shot += std::sin(m_enginePhase * 40.f) * 0.2f;
            m_warn -= 1.f / rate;
        }
        if (m_click > 0.f)
        {
            shot += white * 0.4f;
            m_click -= 1.f / rate;
        }
        destination[i] = clampSample(engine * engineGain + wind * master + shot * fx);
    }
}

} // namespace yeager
