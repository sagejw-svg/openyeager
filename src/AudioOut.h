// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Audio.h"

#include <string>

namespace yeager
{

class AudioOut
{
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
