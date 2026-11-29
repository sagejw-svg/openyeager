// SPDX-License-Identifier: GPL-3.0-or-later
#include "Lzss.h"

namespace yeager
{

Result<std::vector<std::uint8_t>> lzssDecompress(const std::vector<std::uint8_t>& payload)
{
    if (payload.size() < 4)
    {
        return Result<std::vector<std::uint8_t>>::failure("compressed entry is shorter than its size word");
    }
    const std::uint32_t declared = std::uint32_t(payload[0]) | (std::uint32_t(payload[1]) << 8) |
                                   (std::uint32_t(payload[2]) << 16) | (std::uint32_t(payload[3]) << 24);
    if (declared > 8u * 1024u * 1024u)
    {
        return Result<std::vector<std::uint8_t>>::failure("compressed entry claims more than 8 MB");
    }

    std::vector<std::uint8_t> out(declared);
    std::uint8_t window[4096];
    for (int i = 0; i < 4096; ++i)
    {
        window[i] = 0x20;
    }

    std::size_t src = 4;
    std::size_t written = 0;
    int cursor = 0x0FEE;
    unsigned pump = 0;

    while (written < declared)
    {
        if ((pump & 0x100u) == 0)
        {
            if (src >= payload.size())
            {
                break;
            }
            pump = 0xFF00u | payload[src];
            ++src;
        }
        const unsigned bit = pump & 1u;
        pump >>= 1;
        if (bit != 0)
        {
            if (src >= payload.size())
            {
                break;
            }
            const std::uint8_t value = payload[src];
            ++src;
            out[written] = value;
            ++written;
            window[cursor] = value;
            cursor = (cursor + 1) & 4095;
        }
        else
        {
            if (src + 1 >= payload.size())
            {
                break;
            }
            const unsigned low = payload[src];
            const unsigned high = payload[src + 1];
            src += 2;
            const int origin = static_cast<int>(low | ((high & 0xF0u) << 4));
            const int length = static_cast<int>(high & 0x0Fu) + 3;
            for (int i = 0; i < length && written < declared; ++i)
            {
                const std::uint8_t value = window[(origin + i) & 4095];
                out[written] = value;
                ++written;
                window[cursor] = value;
                cursor = (cursor + 1) & 4095;
            }
        }
    }

    if (written != declared)
    {
        return Result<std::vector<std::uint8_t>>::failure(
            "compressed entry produced " + std::to_string(written) + " of " + std::to_string(declared) + " bytes");
    }
    return Result<std::vector<std::uint8_t>>::success(std::move(out));
}

} // namespace yeager
