// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace yeager
{

class Sha256
{
public:
    Sha256();

    void update(const std::uint8_t* data, std::size_t size);
    std::array<std::uint8_t, 32> finish();

    static std::array<std::uint8_t, 32> hash(const std::uint8_t* data, std::size_t size);
    static std::string toHex(const std::array<std::uint8_t, 32>& digest);

private:
    void transform(const std::uint8_t block[64]);

    std::uint32_t m_state[8];
    std::uint64_t m_bits;
    std::uint8_t m_buffer[64];
    std::size_t m_bufferSize;
};

} // namespace yeager
