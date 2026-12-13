// SPDX-License-Identifier: GPL-3.0-or-later
#include "AudioOut.h"

#include <SDL3/SDL.h>

#include <mutex>
#include <vector>

namespace yeager
{

struct AudioOut::Device
{
    SDL_AudioStream* stream;
    Synth synth;
    AudioFrame live;
    std::mutex mutex;

    Device()
        : stream(nullptr)
    {
    }
};

void SDLCALL audioStreamFeed(void* userdata, SDL_AudioStream* stream, int additional, int total)
{
    (void)total;
    auto* device = static_cast<AudioOut::Device*>(userdata);
    if (!device || additional <= 0)
    {
        return;
    }
    const int frameBytes = static_cast<int>(sizeof(float) * 2);
    int frames = additional / frameBytes;
    if (frames <= 0)
    {
        return;
    }
    std::vector<float> block(static_cast<std::size_t>(frames) * 2u);
    AudioFrame copy;
    {
        std::lock_guard<std::mutex> lock(device->mutex);
        copy = device->live;
        device->live.gun = false;
        device->live.hit = false;
        device->live.hitConfirm = false;
        device->live.explosion = false;
        device->live.missile = false;
        device->live.enemyGun = false;
        device->live.click = false;
    }
    device->synth.mixStereo(block.data(), frames, copy);
    SDL_PutAudioStreamData(stream, block.data(), frames * frameBytes);
}

AudioOut::AudioOut()
    : m_device(nullptr)
{
}

AudioOut::~AudioOut()
{
    stop();
}

bool AudioOut::start(std::string& error)
{
    stop();
    m_device = new Device();
    SDL_AudioSpec spec;
    SDL_zero(spec);
    spec.format = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq = Synth::kRate;
    m_device->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audioStreamFeed, m_device);
    if (!m_device->stream)
    {
        error = SDL_GetError();
        delete m_device;
        m_device = nullptr;
        return false;
    }
    if (!SDL_ResumeAudioStreamDevice(m_device->stream))
    {
        error = SDL_GetError();
        stop();
        return false;
    }
    return true;
}

void AudioOut::stop()
{
    if (!m_device)
    {
        return;
    }
    if (m_device->stream)
    {
        SDL_PauseAudioStreamDevice(m_device->stream);
        SDL_DestroyAudioStream(m_device->stream);
        m_device->stream = nullptr;
    }
    delete m_device;
    m_device = nullptr;
}

void AudioOut::submit(const AudioFrame& frame)
{
    if (!m_device)
    {
        return;
    }
    std::lock_guard<std::mutex> lock(m_device->mutex);
    bool gun = m_device->live.gun || frame.gun;
    bool hit = m_device->live.hit || frame.hit;
    bool confirm = m_device->live.hitConfirm || frame.hitConfirm;
    bool explosion = m_device->live.explosion || frame.explosion;
    bool missile = m_device->live.missile || frame.missile;
    bool enemy = m_device->live.enemyGun || frame.enemyGun;
    bool click = m_device->live.click || frame.click;
    m_device->live = frame;
    m_device->live.gun = gun;
    m_device->live.hit = hit;
    m_device->live.hitConfirm = confirm;
    m_device->live.explosion = explosion;
    m_device->live.missile = missile;
    m_device->live.enemyGun = enemy;
    m_device->live.click = click;
}

AudioFrame& AudioOut::settings()
{
    return m_frame;
}

} // namespace yeager
