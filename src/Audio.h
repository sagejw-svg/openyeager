// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>

namespace yeager
{

// One block of original synthesis. No samples from the 1991 game.
struct AudioFrame
{
    int era;
    float throttle;
    float airspeedMps;
    float gLoad;
    float alphaRad;
    float master;
    float effects;
    bool muted;
    bool cockpit;
    bool trigger;
    bool gun;
    bool hit;
    bool hitConfirm;
    bool explosion;
    bool missile;
    bool enemyGun;
    bool stall;
    bool warnG;
    bool warnFuel;
    bool warnAmmo;
    bool click;
    // Bandit, meters. Negative means nobody else is flying.
    float otherDistance;
    float otherPan;
    float otherRadial;
    float boomDistance;

    AudioFrame()
        : era(0)
        , throttle(0.3f)
        , airspeedMps(80.f)
        , gLoad(1.f)
        , alphaRad(0.f)
        , master(0.8f)
        , effects(0.8f)
        , muted(false)
        , cockpit(false)
        , trigger(false)
        , gun(false)
        , hit(false)
        , hitConfirm(false)
        , explosion(false)
        , missile(false)
        , enemyGun(false)
        , stall(false)
        , warnG(false)
        , warnFuel(false)
        , warnAmmo(false)
        , click(false)
        , otherDistance(-1.f)
        , otherPan(0.f)
        , otherRadial(0.f)
        , boomDistance(40.f)
    {
    }
};

class Synth
{
public:
    static constexpr int kRate = 48000;

    Synth();

    // Writes mono floats in -1..1. One-shot flags are consumed.
    void mix(float* destination, int frames, AudioFrame& frame);
    // Interleaved stereo. One-shot flags are consumed.
    void mixStereo(float* interleaved, int frames, AudioFrame& frame);

    float engineEnergy(const AudioFrame& frame) const;

private:
    float m_rpm;
    float m_crank;
    float m_fire;
    float m_blade;
    float m_whine;
    float m_turbine;
    float m_otherCrank;
    float m_noise;
    float m_windHp;
    float m_windLp;
    float m_roar;
    float m_burnPhase;
    float m_burnNoise;
    float m_cabin;
    float m_dcL;
    float m_dcR;
    float m_prevL;
    float m_prevR;
    float m_round;
    float m_gunPhase;
    float m_enemyRound;
    float m_gunClock;
    float m_enemyClock;
    float m_hit;
    float m_confirm;
    float m_boom;
    float m_crack;
    float m_whoosh;
    float m_pop;
    float m_click;
    float m_warnClock;
    float m_warnPhase;
    float m_boomDelay;
    unsigned m_rng;
};

// Short procedural clips: prop, jet, guns, flyby, explosion. 48 kHz stereo WAV.
bool writeAudioDemos(const std::filesystem::path& directory, std::string& error);

} // namespace yeager
