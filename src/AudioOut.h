// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Audio.h"

#include <SDL3/SDL.h>

#include <string>

namespace yeager
{
void SDLCALL audioStreamFeed(void* userdata, SDL_AudioStream* stream, int additional, int total);
}

namespace yeager
{

class AudioOut
{
    friend void SDLCALL audioStreamFeed(void* userdata, SDL_AudioStream* stream, int additional, int total);

public:
    AudioOut();
    ~AudioOut();

    bool start(std::string& error);
    void stop();
    void submit(const AudioFrame& frame);
    AudioFrame& settings();

private:
    struct Device;
    Device* m_device;
    AudioFrame m_frame;
};

} // namespace yeager
