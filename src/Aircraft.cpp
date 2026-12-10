// SPDX-License-Identifier: GPL-3.0-or-later
#include "Aircraft.h"

#include <cctype>
#include <fstream>
#include <map>
#include <stdexcept>

namespace yeager
{
namespace
{

constexpr float kDegToRad = kPi / 180.f;

struct JsonObject
{
    std::map<std::string, double> numbers;
    std::map<std::string, std::string> strings;
};

class JsonParser
{
public:
    explicit JsonParser(std::string text)
        : m_text(std::move(text))
        , m_at(0)
    {
    }

    Result<JsonObject> parse()
    {
        skip();
        if (!consume('{'))
        {
            return Result<JsonObject>::failure("aircraft file must be a JSON object");
        }
        JsonObject object;
        skip();
        if (consume('}'))
        {
            return Result<JsonObject>::success(std::move(object));
        }
        while (m_at < m_text.size())
        {
            skip();
            std::string key;
            std::string keyError;
            if (!parseString(key, keyError))
            {
                return Result<JsonObject>::failure(keyError.empty() ? "expected a key" : keyError);
            }
            skip();
            if (!consume(':'))
            {
                return Result<JsonObject>::failure("expected ':' after " + key);
            }
            skip();
            if (peek() == '"')
            {
                std::string value;
                std::string valueError;
                if (!parseString(value, valueError))
                {
                    return Result<JsonObject>::failure(valueError.empty() ? "bad string" : valueError);
                }
                object.strings[key] = value;
            }
            else
            {
                double number = 0.0;
                std::string numberError;
                if (!parseNumber(number, numberError))
                {
                    return Result<JsonObject>::failure(numberError.empty() ? "expected a number for " + key : numberError);
                }
                object.numbers[key] = number;
            }
            skip();
            if (consume('}'))
            {
                return Result<JsonObject>::success(std::move(object));
            }
            if (!consume(','))
            {
                return Result<JsonObject>::failure("expected ',' or '}' in aircraft file");
            }
        }
        return Result<JsonObject>::failure("aircraft file ended inside the object");
    }

private:
    void skip()
    {
        while (m_at < m_text.size() && std::isspace(static_cast<unsigned char>(m_text[m_at])))
        {
            ++m_at;
        }
    }

    char peek() const
    {
        if (m_at >= m_text.size())
        {
            return '\0';
        }
        return m_text[m_at];
    }

    bool consume(char expected)
    {
        if (peek() != expected)
        {
            return false;
        }
        ++m_at;
        return true;
    }

    bool parseString(std::string& out, std::string& error)
    {
        if (!consume('"'))
        {
            error = "expected a string";
            return false;
        }
        out.clear();
        while (m_at < m_text.size())
        {
            char ch = m_text[m_at++];
            if (ch == '"')
            {
                return true;
            }
            if (ch == '\\')
            {
                if (m_at >= m_text.size())
                {
                    error = "string ended in an escape";
                    return false;
                }
                char esc = m_text[m_at++];
                if (esc == '"' || esc == '\\' || esc == '/')
                {
                    out.push_back(esc);
                }
                else if (esc == 'n')
                {
                    out.push_back('\n');
                }
                else
                {
                    error = "unsupported string escape";
                    return false;
                }
            }
            else
            {
                out.push_back(ch);
            }
        }
        error = "unterminated string";
        return false;
    }

    bool parseNumber(double& out, std::string& error)
    {
        std::size_t start = m_at;
        if (peek() == '-')
        {
            ++m_at;
        }
        if (!std::isdigit(static_cast<unsigned char>(peek())))
        {
            error = "expected a number";
            return false;
        }
        while (std::isdigit(static_cast<unsigned char>(peek())))
        {
            ++m_at;
        }
        if (peek() == '.')
        {
            ++m_at;
            while (std::isdigit(static_cast<unsigned char>(peek())))
            {
                ++m_at;
            }
        }
        try
        {
            out = std::stod(m_text.substr(start, m_at - start));
        }
        catch (const std::exception&)
        {
            error = "could not read a number";
            return false;
        }
        return true;
    }

    std::string m_text;
    std::size_t m_at;
};

bool requireNumber(const JsonObject& object, const char* key, float& out, std::string& error)
{
    std::map<std::string, double>::const_iterator it = object.numbers.find(key);
    if (it == object.numbers.end())
    {
        error = std::string("aircraft file is missing ") + key;
        return false;
    }
    out = static_cast<float>(it->second);
    return true;
}

std::string optionalString(const JsonObject& object, const char* key, const std::string& fallback)
{
    std::map<std::string, std::string>::const_iterator it = object.strings.find(key);
    if (it == object.strings.end())
    {
        return fallback;
    }
    return it->second;
}

} // namespace

AircraftDef builtinArrow()
{
    AircraftDef def;
    def.name = "Arrow";
    def.tag = "testbed";
    def.description = "Built-in light fighter for the sandbox.";
    def.massKg = 4000.f;
    def.wingAreaM2 = 22.f;
    def.maxThrustN = 22000.f;
    def.cd0 = 0.021f;
    def.inducedDragK = 0.14f;
    def.clPerRad = 4.8f;
    def.stallAlphaRad = 16.f * kDegToRad;
    def.alphaTrimRad = 2.f * kDegToRad;
    def.cyPerRad = -0.9f;
    def.pitchAuthority = 4.5f;
    def.rollAuthority = 7.5f;
    def.yawAuthority = 2.0f;
    def.pitchDamp = 4.0f;
    def.rollDamp = 3.2f;
    def.yawDamp = 2.6f;
    def.pitchStability = 9.0f;
    def.yawStability = 5.0f;
    def.dihedral = 2.0f;
    def.wingsLevel = 1.4f;
    def.gearHeightM = 1.35f;
    def.gLimit = 0.f;
    def.stallSpeedMps = 0.f;
    def.fuelBurn = 1.f;
    def.spool = 1.f;
    def.altitudeLapse = 0.f;
    return def;
}

Result<AircraftDef> loadAircraft(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in)
    {
        return Result<AircraftDef>::failure("could not open " + pathToUtf8(path));
    }
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    JsonParser parser(std::move(text));
    Result<JsonObject> parsed = parser.parse();
    if (!parsed.ok())
    {
        return Result<AircraftDef>::failure(pathToUtf8(path) + ": " + parsed.error);
    }

    AircraftDef def = builtinArrow();
    def.name = optionalString(parsed.value, "name", def.name);
    def.tag = optionalString(parsed.value, "tag", def.tag);
    def.description = optionalString(parsed.value, "description", def.description);

    std::string error;
    float stallDeg = 16.f;
    float trimDeg = 2.f;
    if (!requireNumber(parsed.value, "mass_kg", def.massKg, error) ||
        !requireNumber(parsed.value, "wing_area_m2", def.wingAreaM2, error) ||
        !requireNumber(parsed.value, "max_thrust_n", def.maxThrustN, error) ||
        !requireNumber(parsed.value, "cd0", def.cd0, error) ||
        !requireNumber(parsed.value, "induced_drag_k", def.inducedDragK, error) ||
        !requireNumber(parsed.value, "cl_per_rad", def.clPerRad, error) ||
        !requireNumber(parsed.value, "stall_alpha_deg", stallDeg, error) ||
        !requireNumber(parsed.value, "alpha_trim_deg", trimDeg, error) ||
        !requireNumber(parsed.value, "cy_per_rad", def.cyPerRad, error) ||
        !requireNumber(parsed.value, "pitch_authority", def.pitchAuthority, error) ||
        !requireNumber(parsed.value, "roll_authority", def.rollAuthority, error) ||
        !requireNumber(parsed.value, "yaw_authority", def.yawAuthority, error) ||
        !requireNumber(parsed.value, "pitch_damp", def.pitchDamp, error) ||
        !requireNumber(parsed.value, "roll_damp", def.rollDamp, error) ||
        !requireNumber(parsed.value, "yaw_damp", def.yawDamp, error) ||
        !requireNumber(parsed.value, "pitch_stability", def.pitchStability, error) ||
        !requireNumber(parsed.value, "yaw_stability", def.yawStability, error) ||
        !requireNumber(parsed.value, "dihedral", def.dihedral, error) ||
        !requireNumber(parsed.value, "wings_level", def.wingsLevel, error) ||
        !requireNumber(parsed.value, "gear_height_m", def.gearHeightM, error))
    {
        return Result<AircraftDef>::failure(pathToUtf8(path) + ": " + error);
    }
    if (def.massKg <= 0.f || def.wingAreaM2 <= 0.f || def.maxThrustN < 0.f || def.gearHeightM < 0.f)
    {
        return Result<AircraftDef>::failure(pathToUtf8(path) + ": mass, wing area, thrust, and gear height must be usable");
    }
    def.stallAlphaRad = stallDeg * kDegToRad;
    def.alphaTrimRad = trimDeg * kDegToRad;
    return Result<AircraftDef>::success(def);
}

std::filesystem::path findAircraftFile(const std::filesystem::path& exeDirectory, const std::string& overridePath)
{
    if (!overridePath.empty())
    {
        return pathFromUtf8(overridePath);
    }
    const std::filesystem::path relative("data/aircraft/arrow.json");
    const std::filesystem::path fromCwd = std::filesystem::current_path() / relative;
    if (std::filesystem::exists(fromCwd))
    {
        return fromCwd;
    }
    const std::filesystem::path fromExe = exeDirectory / relative;
    if (std::filesystem::exists(fromExe))
    {
        return fromExe;
    }
    return {};
}

} // namespace yeager
