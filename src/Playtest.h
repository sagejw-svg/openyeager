// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace yeager
{

struct PlaytestReport
{
    bool ok;
    std::string text;
};

// Scripted flight-model passes. No window and no original game data.
PlaytestReport runPlaytest();

} // namespace yeager
