// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Types.h"

#include <cstdint>
#include <vector>

namespace yeager
{

// EALIB flag 1. Window 4096, longest copy 18, shortest copy 3, window filled
// with spaces, first write at 0x0FEE. The payload is a little-endian size
// followed by the bit stream. See docs/LIB_FORMAT.md.
Result<std::vector<std::uint8_t>> lzssDecompress(const std::vector<std::uint8_t>& payload);

} // namespace yeager
