// SPDX-License-Identifier: GPL-3.0-or-later
#include "MissionScript.h"

namespace yeager
{
namespace
{

class Cursor
{
public:
    explicit Cursor(const std::vector<std::uint8_t>& bytes)
        : m_bytes(bytes)
        , m_at(0)
    {
    }

    bool ok() const
    {
        return m_error.empty();
    }

    const std::string& error() const
    {
        return m_error;
    }

    std::size_t at() const
    {
        return m_at;
    }

    std::uint8_t u8()
    {
        if (m_at >= m_bytes.size())
        {
            fail("stream ended early");
            return 0;
        }
        return m_bytes[m_at++];
    }

    int u16()
    {
        int low = u8();
        int high = u8();
        return low | (high << 8);
    }

    int i24()
    {
        unsigned b0 = u8();
        unsigned b1 = u8();
        unsigned b2 = u8();
        unsigned packed = (b0 << 8) | (b1 << 16) | (b2 << 24);
        return static_cast<int>(packed);
    }

    std::string cstr()
    {
        std::string text;
        while (ok())
        {
            unsigned char ch = u8();
            if (!ok() || ch == 0)
            {
                break;
            }
            if (ch >= 32 && ch < 127)
            {
                text.push_back(static_cast<char>(ch));
            }
        }
        return text;
    }

    void skip(int count)
    {
        for (int i = 0; i < count && ok(); ++i)
        {
            u8();
        }
    }

    std::vector<std::uint8_t> raw(int count)
    {
        std::vector<std::uint8_t> out;
        out.reserve(static_cast<std::size_t>(count));
        for (int i = 0; i < count && ok(); ++i)
        {
            out.push_back(u8());
        }
        return out;
    }

private:
    void fail(const std::string& message)
    {
        if (m_error.empty())
        {
            m_error = message + " at offset " + std::to_string(m_at);
        }
    }

    const std::vector<std::uint8_t>& m_bytes;
    std::size_t m_at;
    std::string m_error;
};

bool isDirective(unsigned tag)
{
    return tag == 0x81 || tag == 0x82 || tag == 0x83 || tag == 0x84 || tag == 0x88 || tag == 0x89 || tag == 0x8A ||
           tag == 0x95 || tag == 0x9A || tag == 0x9D || tag == 0x9E;
}

float fixedFeetToMeters(int packed)
{
    return static_cast<float>(packed >> 16) * 0.3048f;
}

std::string briefingFromModule(const std::vector<std::uint8_t>& block)
{
    if (block.size() < 10)
    {
        return {};
    }
    int slot0 = int(block[0]) | (int(block[1]) << 8);
    int limit = static_cast<int>(block.size());
    if (slot0 < 0 || slot0 >= limit)
    {
        return {};
    }
    int end = std::min(limit - 1, slot0 + 80);
    int source = -1;
    int length = -1;
    for (int i = slot0; i < end; ++i)
    {
        if (block[static_cast<std::size_t>(i)] == 0xF3 && block[static_cast<std::size_t>(i + 1)] == 0xA4)
        {
            break;
        }
        if (block[static_cast<std::size_t>(i)] == 0xBE && i + 2 < limit)
        {
            source = int(block[static_cast<std::size_t>(i + 1)]) | (int(block[static_cast<std::size_t>(i + 2)]) << 8);
            i += 2;
        }
        else if (block[static_cast<std::size_t>(i)] == 0xB9 && i + 2 < limit)
        {
            length = int(block[static_cast<std::size_t>(i + 1)]) | (int(block[static_cast<std::size_t>(i + 2)]) << 8);
            i += 2;
        }
        else if (block[static_cast<std::size_t>(i)] == 0xCB)
        {
            return {};
        }
    }
    if (source < 0 || length <= 0 || source + length > limit)
    {
        return {};
    }
    std::string text;
    for (int i = 0; i < length; ++i)
    {
        unsigned char ch = block[static_cast<std::size_t>(source + i)];
        if (ch == 0)
        {
            break;
        }
        if (ch == '\r')
        {
            continue;
        }
        if (ch == '\n' || (ch >= 32 && ch < 127))
        {
            text.push_back(static_cast<char>(ch));
        }
    }
    return text;
}

} // namespace

Result<MissionModule> readMissionModule(const std::vector<std::uint8_t>& body, const std::string& name)
{
    if (body.size() < 8 || body[0] != 0x19 || body[1] != 0x63 || body[2] != 0x20 || body[3] != 0x06)
    {
        return Result<MissionModule>::failure(name + " does not start with the mission magic");
    }
    Cursor cursor(body);
    cursor.skip(4);
    cursor.u16();
    int sectionCount = cursor.u16();
    (void)sectionCount;

    while (cursor.ok())
    {
        unsigned type = cursor.u8();
        if (type == 0xFF)
        {
            break;
        }
        if (type == 0 || type == 8)
        {
            cursor.i24();
            cursor.i24();
        }
        else if (type >= 1 && type <= 7)
        {
            cursor.i24();
            cursor.i24();
            cursor.u8();
        }
        else
        {
            return Result<MissionModule>::failure(name + " has an unknown section-1 type");
        }
    }

    int nameCount = cursor.u16();
    int namesLength = cursor.u16();
    (void)namesLength;
    for (int i = 0; i < nameCount && cursor.ok(); ++i)
    {
        cursor.cstr();
    }
    if (cursor.u8() != 0xFF)
    {
        return Result<MissionModule>::failure(name + " name table is not terminated");
    }

    MissionModule module;
    module.name = name;
    module.playerAircraft = -1;
    module.playerAircraftSet = false;
    int subtypeMax = 0;

    while (cursor.ok())
    {
        unsigned tag = cursor.u8();
        if (tag == 0xFF)
        {
            break;
        }
        if (isDirective(tag))
        {
            if (tag == 0x88)
            {
                cursor.i24();
                cursor.i24();
                cursor.i24();
                cursor.i24();
            }
            else if (tag == 0x9A)
            {
                cursor.u16();
            }
            else if (tag == 0x89 || tag == 0x8A || tag == 0x9D)
            {
            }
            else
            {
                int value = cursor.u8();
                if (tag == 0x83)
                {
                    subtypeMax = value;
                }
                if (tag == 0x95)
                {
                    module.playerAircraft = value;
                    module.playerAircraftSet = true;
                }
            }
            continue;
        }

        MissionObject object;
        object.opener = static_cast<int>(tag);
        object.posKind = -1;
        object.xMeters = 0.f;
        object.yMeters = 0.f;
        object.zMeters = 0.f;
        object.hasPosition = false;
        object.hitPoints = -1;
        object.classId = (tag >= 6 && tag <= 24) ? static_cast<int>(tag) : -1;
        if (tag == 0x03)
        {
            object.label = cursor.cstr();
        }
        else if (tag == 0x04)
        {
            cursor.u8();
            object.label = cursor.cstr();
        }

        bool closed = false;
        while (cursor.ok() && !closed)
        {
            unsigned attr = cursor.u8();
            if (attr == 0x80 || attr == 0x98 || attr == 0x9C)
            {
                cursor.u16();
            }
            else if (attr == 0x99)
            {
                cursor.u16();
                cursor.u16();
                cursor.u16();
            }
            else if (attr == 0x84 || attr == 0x86 || attr == 0x88)
            {
                cursor.u8();
            }
            else if (attr == 0x96)
            {
                object.hitPoints = cursor.u8();
            }
            else if (attr == 0x97)
            {
                object.name = cursor.cstr();
            }
            else if (attr == 0x89)
            {
                int bytes = cursor.u16();
                cursor.skip(bytes);
            }
            else if (attr >= 0x87 && attr <= 0x95)
            {
            }
            else if (attr == 0x9B || attr == 0x9F || attr == 0x8A || attr == 0x8B || attr == 0x8C || attr == 0x8D ||
                     attr == 0x8E)
            {
            }
            else if (attr <= 7)
            {
                object.posKind = static_cast<int>(attr);
                if (attr == 0 || attr == 4 || attr == 5)
                {
                    int x = cursor.i24();
                    int y = cursor.i24();
                    int z = cursor.i24();
                    object.xMeters = fixedFeetToMeters(x);
                    object.yMeters = fixedFeetToMeters(y);
                    object.zMeters = fixedFeetToMeters(z);
                    object.hasPosition = true;
                }
                else if (attr == 1)
                {
                    int x = cursor.i24();
                    int z = cursor.i24();
                    object.xMeters = fixedFeetToMeters(x);
                    object.zMeters = fixedFeetToMeters(z);
                    object.hasPosition = true;
                }
                else if (attr == 2)
                {
                    cursor.u8();
                }
                else if (attr == 3)
                {
                    int triples = subtypeMax * 3;
                    if (triples < 0)
                    {
                        triples = 0;
                    }
                    cursor.skip(triples * 3);
                }
                else if (attr == 6)
                {
                    cursor.u8();
                    cursor.i24();
                    cursor.i24();
                    cursor.i24();
                }
                else if (attr == 7)
                {
                    cursor.u8();
                    cursor.u8();
                    cursor.u8();
                }
                closed = true;
            }
            else
            {
                return Result<MissionModule>::failure(name + " has an unknown mission tag");
            }
        }
        if (closed)
        {
            module.objects.push_back(object);
        }
    }

    if (!cursor.ok())
    {
        return Result<MissionModule>::failure(name + ": " + cursor.error());
    }

    if (cursor.at() < body.size() && body[cursor.at()] == 0x00)
    {
        Cursor tail(body);
        tail.skip(static_cast<int>(cursor.at()));
        tail.u8();
        int block = tail.u16();
        std::vector<std::uint8_t> bytes = tail.raw(block);
        module.briefing = briefingFromModule(bytes);
    }
    module.note = "Win bytecode in the mission module is not executed. This build wins by shooting down the one bandit.";
    return Result<MissionModule>::success(std::move(module));
}

} // namespace yeager
