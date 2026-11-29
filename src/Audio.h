// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace yeager
{

// One block of original synthesis. No samples from the 1991 game.
struct AudioFrame
{
    int era;
    float throttle;
    float airspeedMps;
    float master;
    float effects;
    bool muted;
    bool gun;
    bool hit;
    bool explosion;
    bool stall;
    bool warnG;
    bool warnFuel;
    bool warnAmmo;
    bool click;

    AudioFrame()
        : era(0)
        , throttle(0.3f)
        , airspeedMps(80.f)
        , master(0.8f)
        , effects(0.8f)
        , muted(false)
        , gun(false)
        , hit(false)
        , explosion(false)
        , stall(false)
        , warnG(false)
        , warnFuel(false)
        , warnAmmo(false)
        , click(false)
    {
    }
};

class Synth
{
public:
    static constexpr int kRate = 22050;

    Synth();

    // Writes mono floats in -1..1. One-shot flags are consumed.
    void mix(float* destination, int frames, AudioFrame& frame);

    float engineEnergy(const AudioFrame& frame) const;

private:
    float m_enginePhase;
    float m_noise;
    float m_gun;
    float m_hit;
    float m_blast;
    float m_stall;
    float m_warn;
    float m_click;
    unsigned m_rng;
};

} // namespace yeager
