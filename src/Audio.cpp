// SPDX-License-Identifier: GPL-3.0-or-later
#include "Audio.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>

namespace yeager
{
namespace
{

constexpr float kTwoPi = 6.2831853f;

float softLimit(float value)
{
    return std::tanh(value * 1.15f);
}

float dcBlock(float input, float& previousIn, float& previousOut)
{
    float output = input - previousIn + 0.995f * previousOut;
    previousIn = input;
    previousOut = output;
    return output;
}

void wrap(float& phase)
{
    if (phase >= 1.f)
    {
        phase -= std::floor(phase);
    }
}

} // namespace

Synth::Synth()
    : m_rpm(18.f)
    , m_crank(0.f)
    , m_fire(0.f)
    , m_blade(0.f)
    , m_whine(0.f)
    , m_turbine(0.f)
    , m_otherCrank(0.2f)
    , m_noise(0.2f)
    , m_windHp(0.f)
    , m_windLp(0.f)
    , m_roar(0.f)
    , m_burnPhase(0.f)
    , m_burnNoise(0.f)
    , m_cabin(0.f)
    , m_dcL(0.f)
    , m_dcR(0.f)
    , m_prevL(0.f)
    , m_prevR(0.f)
    , m_round(0.f)
    , m_gunPhase(0.f)
    , m_enemyRound(0.f)
    , m_gunClock(0.f)
    , m_enemyClock(0.f)
    , m_hit(0.f)
    , m_confirm(0.f)
    , m_boom(0.f)
    , m_crack(0.f)
    , m_whoosh(0.f)
    , m_pop(0.f)
    , m_click(0.f)
    , m_warnClock(0.f)
    , m_warnPhase(0.f)
    , m_boomDelay(0.f)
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
    float energy = 0.2f + frame.throttle * 0.65f + speed * 0.002f;
    if (frame.throttle > 0.82f)
    {
        energy += (frame.throttle - 0.82f) * 1.4f;
    }
    return energy;
}

void Synth::mix(float* destination, int frames, AudioFrame& frame)
{
    std::vector<float> stereo(static_cast<std::size_t>(frames) * 2u);
    mixStereo(stereo.data(), frames, frame);
    for (int i = 0; i < frames; ++i)
    {
        destination[i] = 0.5f * (stereo[static_cast<std::size_t>(i) * 2u] + stereo[static_cast<std::size_t>(i) * 2u + 1u]);
    }
}

void Synth::mixStereo(float* interleaved, int frames, AudioFrame& frame)
{
    if (frame.gun || frame.trigger)
    {
        if (m_round < 0.2f)
        {
            m_round = 1.f;
            m_gunPhase = 0.f;
        }
    }
    if (frame.enemyGun)
    {
        m_enemyRound = 1.f;
    }
    if (frame.hit)
    {
        m_hit = 1.f;
    }
    if (frame.hitConfirm)
    {
        m_confirm = 1.f;
    }
    if (frame.explosion)
    {
        m_boom = 1.f;
        m_crack = 1.f;
        float delay = frame.boomDistance / 340.f;
        if (delay < 0.f)
        {
            delay = 0.f;
        }
        if (delay > 0.35f)
        {
            delay = 0.35f;
        }
        m_boomDelay = delay;
    }
    if (frame.missile)
    {
        m_whoosh = 1.f;
    }
    if (frame.click)
    {
        m_click = 1.f;
    }
    if (frame.throttle + 0.2f < m_rpm / 45.f && frame.era <= 0)
    {
        m_pop = 1.f;
    }
    frame.gun = false;
    frame.hit = false;
    frame.hitConfirm = false;
    frame.explosion = false;
    frame.missile = false;
    frame.enemyGun = false;
    frame.click = false;

    if (frame.muted)
    {
        m_prevL = 0.f;
        m_prevR = 0.f;
        m_dcL = 0.f;
        m_dcR = 0.f;
        for (int i = 0; i < frames * 2; ++i)
        {
            interleaved[i] = 0.f;
        }
        frame.gun = false;
        frame.hit = false;
        frame.hitConfirm = false;
        frame.explosion = false;
        frame.missile = false;
        frame.enemyGun = false;
        frame.click = false;
        return;
    }
    const float master = frame.master;
    const float fx = frame.effects * master;
    const float rate = static_cast<float>(kRate);
    const float dt = 1.f / rate;
    const bool prop = frame.era <= 0;
    float targetRpm = prop ? (12.f + frame.throttle * 33.f) : (40.f + frame.throttle * 80.f);
    float spool = prop ? 8.f : 1.6f;

    float otherGain = 0.f;
    float otherPan = 0.f;
    float doppler = 1.f;
    if (frame.otherDistance >= 0.f)
    {
        otherGain = 1.f / (1.f + frame.otherDistance / 70.f);
        otherPan = frame.otherPan < -1.f ? -1.f : (frame.otherPan > 1.f ? 1.f : frame.otherPan);
        float closing = frame.otherRadial;
        if (closing > 90.f)
        {
            closing = 90.f;
        }
        if (closing < -90.f)
        {
            closing = -90.f;
        }
        doppler = 340.f / (340.f - closing);
    }
    float boomGain = 1.f / (1.f + frame.boomDistance / 90.f);

    for (int i = 0; i < frames; ++i)
    {
        m_rng = m_rng * 1664525u + 1013904223u;
        float white = static_cast<float>(static_cast<int>(m_rng >> 16) - 32768) / 32768.f;
        m_rpm += (targetRpm - m_rpm) * (spool * dt);
        if (m_rpm < 8.f)
        {
            m_rpm = 8.f;
        }

        float engine = 0.f;
        if (prop)
        {
            // Four-stroke V-12: six firing impulses per revolution. Four-blade prop.
            float fireHz = m_rpm * 6.f;
            float bladeHz = m_rpm * 4.f;
            m_crank += m_rpm / rate;
            m_fire += fireHz / rate;
            m_blade += bladeHz / rate;
            wrap(m_crank);
            wrap(m_fire);
            wrap(m_blade);
            float exhaust = m_fire < 0.08f ? (1.f - m_fire / 0.08f) : 0.f;
            float fundamental = std::sin(m_crank * kTwoPi);
            float second = std::sin(m_fire * kTwoPi);
            float buzz = std::sin(m_blade * kTwoPi);
            float load = 0.65f + frame.throttle * 0.7f + (frame.gLoad > 1.f ? (frame.gLoad - 1.f) * 0.08f : 0.f);
            engine = fundamental * 0.22f * load + second * 0.16f + buzz * 0.07f * frame.throttle +
                     exhaust * (0.35f + white * 0.45f) * load + m_pop * white * 0.5f;
        }
        else
        {
            float whineHz = 420.f + m_rpm * 28.f;
            m_whine += whineHz / rate;
            m_turbine += whineHz * 0.37f / rate;
            wrap(m_whine);
            wrap(m_turbine);
            float whine = std::sin(m_whine * kTwoPi);
            float turbine = std::sin(m_turbine * kTwoPi);
            m_roar += (white - m_roar) * (0.04f + frame.throttle * 0.22f);
            float afterburn = 0.f;
            if (frame.throttle > 0.82f)
            {
                float burn = (frame.throttle - 0.82f) / 0.18f;
                if (burn > 1.f)
                {
                    burn = 1.f;
                }
                m_burnPhase += (52.f + burn * 22.f) / rate;
                wrap(m_burnPhase);
                m_burnNoise += (white - m_burnNoise) * 0.16f;
                float rumble = std::sin(m_burnPhase * kTwoPi);
                float crackle = m_burnNoise * (0.55f + 0.45f * std::fabs(white));
                afterburn = rumble * 0.28f * burn + crackle * 0.62f * burn + m_roar * burn * 1.15f;
            }
            engine = whine * 0.14f + turbine * 0.08f + m_roar * (0.35f + frame.throttle * 0.9f) + afterburn;
        }
        m_pop *= 0.992f;

        float speed = frame.airspeedMps < 0.f ? 0.f : frame.airspeedMps;
        float windDrive = (speed / 80.f) * (speed / 80.f);
        if (frame.gLoad > 1.f)
        {
            windDrive *= 1.f + 0.12f * (frame.gLoad - 1.f);
        }
        if (windDrive > 1.4f)
        {
            windDrive = 1.4f;
        }
        m_windHp += (white - m_windHp) * 0.08f;
        float high = white - m_windHp;
        m_windLp += (high - m_windLp) * (frame.cockpit ? 0.06f : 0.22f);
        float wind = m_windLp * windDrive * 0.55f;
        float aoa = std::fabs(frame.alphaRad);
        if (aoa > 0.12f || frame.stall)
        {
            wind += std::fabs(m_windLp) * (frame.stall ? 0.85f : (aoa - 0.12f) * 2.2f);
        }

        if (frame.trigger)
        {
            m_gunClock += dt;
            float interval = prop ? (1.f / 13.f) : (1.f / 8.f);
            if (m_gunClock >= interval)
            {
                m_gunClock -= interval;
                m_round = 1.f;
                m_gunPhase = 0.f;
            }
        }
        else
        {
            m_gunClock = 0.f;
        }
        float shot = 0.f;
        if (m_round > 0.001f)
        {
            m_gunPhase += (prop ? 2100.f : 62.f) / rate;
            wrap(m_gunPhase);
            if (prop)
            {
                float crack = white * 1.20f + std::sin(m_gunPhase * kTwoPi) * 0.42f;
                shot += crack * m_round * 1.20f;
                m_round *= 0.84f;
            }
            else
            {
                float thump = std::sin(m_gunPhase * kTwoPi);
                float body = thump * 1.35f + white * 0.22f;
                shot += body * m_round * 1.85f;
                m_round *= 0.994f;
            }
        }
        if (frame.enemyGun || m_enemyRound > 0.01f)
        {
            m_enemyClock += dt;
        }
        if (m_enemyRound > 0.001f)
        {
            shot += white * 0.35f * m_enemyRound * otherGain;
            m_enemyRound *= 0.9f;
        }
        if (m_hit > 0.001f)
        {
            shot += (std::sin(m_hit * 40.f) * 0.45f + white * 0.2f) * m_hit;
            m_hit *= 0.96f;
        }
        if (m_confirm > 0.001f)
        {
            shot += std::sin(m_confirm * 180.f) * 0.35f * m_confirm;
            m_confirm *= 0.94f;
        }
        if (m_boomDelay > 0.f)
        {
            m_boomDelay -= dt;
        }
        else if (m_boom > 0.001f || m_crack > 0.001f)
        {
            shot += white * m_crack * 0.7f * boomGain;
            shot += std::sin(m_boom * 28.f) * 0.55f * m_boom * boomGain;
            m_crack *= 0.93f;
            m_boom *= 0.985f;
        }
        if (m_whoosh > 0.001f)
        {
            m_roar += (white - m_roar) * 0.2f;
            shot += m_roar * m_whoosh * 0.8f;
            m_whoosh *= 0.995f;
        }
        bool warning = frame.warnG || frame.warnFuel || frame.warnAmmo;
        if (warning)
        {
            m_warnClock += dt;
            m_warnPhase += 880.f / rate;
            wrap(m_warnPhase);
            float cycle = std::fmod(m_warnClock, 0.45f);
            if (cycle < 0.12f)
            {
                shot += std::sin(m_warnPhase * kTwoPi) * 0.22f;
            }
        }
        else
        {
            m_warnClock = 0.f;
        }
        if (m_click > 0.001f)
        {
            m_warnPhase += 1800.f / rate;
            shot += std::sin(m_warnPhase * kTwoPi) * m_click * 0.3f;
            m_click *= 0.85f;
        }

        float other = 0.f;
        if (otherGain > 0.01f)
        {
            m_otherCrank += (m_rpm * doppler) / rate;
            wrap(m_otherCrank);
            other = std::sin(m_otherCrank * kTwoPi) * 0.3f * otherGain;
            if (!prop)
            {
                other += m_roar * 0.4f * otherGain;
            }
        }

        float dry = engine * engineEnergy(frame) + wind + other;
        if (frame.cockpit)
        {
            m_cabin += (dry - m_cabin) * 0.18f;
            dry = m_cabin;
        }
        float mixed = dry * master + shot * fx;
        float leftIn = mixed * (0.72f - otherPan * 0.28f);
        float rightIn = mixed * (0.72f + otherPan * 0.28f);
        float left = softLimit(dcBlock(leftIn, m_prevL, m_dcL));
        float right = softLimit(dcBlock(rightIn, m_prevR, m_dcR));
        interleaved[static_cast<std::size_t>(i) * 2u] = left;
        interleaved[static_cast<std::size_t>(i) * 2u + 1u] = right;
    }
}

bool writeAudioDemos(const std::filesystem::path& directory, std::string& error)
{
    std::error_code code;
    std::filesystem::create_directories(directory, code);
    auto writeOne = [&](const std::string& name, const std::vector<float>& stereo) -> bool
    {
        std::filesystem::path path = directory / name;
        std::ofstream out(path, std::ios::binary);
        if (!out)
        {
            error = "could not write " + path.string();
            return false;
        }
        const int frames = static_cast<int>(stereo.size() / 2u);
        const int rate = Synth::kRate;
        const short channels = 2;
        const short bits = 16;
        const int dataBytes = frames * channels * (bits / 8);
        const int chunk = 36 + dataBytes;
        out.write("RIFF", 4);
        auto u32 = [&](int value)
        {
            unsigned v = static_cast<unsigned>(value);
            char bytes[4] = {static_cast<char>(v), static_cast<char>(v >> 8), static_cast<char>(v >> 16),
                             static_cast<char>(v >> 24)};
            out.write(bytes, 4);
        };
        u32(chunk);
        out.write("WAVEfmt ", 8);
        u32(16);
        char pcm[2] = {1, 0};
        out.write(pcm, 2);
        char ch[2] = {2, 0};
        out.write(ch, 2);
        u32(rate);
        u32(rate * channels * bits / 8);
        char block[2] = {4, 0};
        out.write(block, 2);
        char depth[2] = {16, 0};
        out.write(depth, 2);
        out.write("data", 4);
        u32(dataBytes);
        for (float sample : stereo)
        {
            float limited = sample;
            if (limited > 0.98f)
            {
                limited = 0.98f;
            }
            if (limited < -0.98f)
            {
                limited = -0.98f;
            }
            int pcmSample = static_cast<int>(limited * 32767.f);
            char pair[2] = {static_cast<char>(pcmSample), static_cast<char>(pcmSample >> 8)};
            out.write(pair, 2);
        }
        return true;
    };

    auto render = [](AudioFrame frame, float seconds, bool sweepThrottle, bool flyby) {
        Synth synth;
        int frames = static_cast<int>(seconds * Synth::kRate);
        std::vector<float> stereo(static_cast<std::size_t>(frames) * 2u);
        const int block = 1024;
        for (int at = 0; at < frames; at += block)
        {
            int n = block;
            if (at + n > frames)
            {
                n = frames - at;
            }
            float t = static_cast<float>(at) / static_cast<float>(Synth::kRate);
            if (sweepThrottle)
            {
                frame.throttle = t < 0.4f ? 0.15f : (t - 0.4f) / 1.6f;
                if (frame.throttle > 1.f)
                {
                    frame.throttle = 1.f;
                }
            }
            if (flyby)
            {
                float along = t / seconds;
                frame.otherDistance = std::fabs(along - 0.5f) * 800.f + 25.f;
                frame.otherPan = (along - 0.5f) * 2.f;
                frame.otherRadial = along < 0.5f ? 70.f : -70.f;
                frame.airspeedMps = 140.f;
            }
            synth.mixStereo(stereo.data() + static_cast<std::size_t>(at) * 2u, n, frame);
        }
        return stereo;
    };

    AudioFrame prop;
    prop.era = 0;
    prop.airspeedMps = 70.f;
    prop.master = 0.8f;
    prop.effects = 0.8f;
    if (!writeOne("v062_prop.wav", render(prop, 2.2f, true, false)))
    {
        return false;
    }
    AudioFrame jet;
    jet.era = 2;
    jet.airspeedMps = 120.f;
    jet.master = 0.8f;
    jet.effects = 0.8f;
    if (!writeOne("v062_jet.wav", render(jet, 2.2f, true, false)))
    {
        return false;
    }
    AudioFrame guns = prop;
    guns.trigger = true;
    guns.airspeedMps = 110.f;
    guns.throttle = 0.7f;
    if (!writeOne("v062_guns.wav", render(guns, 1.2f, false, false)))
    {
        return false;
    }
    AudioFrame pass = prop;
    pass.throttle = 0.8f;
    if (!writeOne("v062_flyby.wav", render(pass, 2.0f, false, true)))
    {
        return false;
    }
    AudioFrame boom = prop;
    boom.throttle = 0.4f;
    boom.explosion = true;
    boom.boomDistance = 50.f;
    if (!writeOne("v062_explosion.wav", render(boom, 1.4f, false, false)))
    {
        return false;
    }
    return true;
}

} // namespace yeager
