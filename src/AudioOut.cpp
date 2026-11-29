// SPDX-License-Identifier: GPL-3.0-or-later
#include "AudioOut.h"

#include <SDL3/SDL.h>

namespace yeager
{

struct AudioOut::Device
{
    SDL_AudioStream* stream;
    Synth synth;

    Device()
        : stream(nullptr)
    {
    }
};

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
    spec.channels = 1;
    spec.freq = Synth::kRate;
    m_device->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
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
    if (!m_device || !m_device->stream)
    {
        return;
    }
    const int queued = SDL_GetAudioStreamQueued(m_device->stream);
    const int low = Synth::kRate / 8 * static_cast<int>(sizeof(float));
    if (queued > low)
    {
        return;
    }
    float block[1024];
    AudioFrame copy = frame;
    m_device->synth.mix(block, 1024, copy);
    SDL_PutAudioStreamData(m_device->stream, block, static_cast<int>(sizeof(block)));
}

AudioFrame& AudioOut::settings()
{
    return m_frame;
}

} // namespace yeager
