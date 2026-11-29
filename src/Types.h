// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>

namespace yeager
{

constexpr float kPi = 3.14159265358979323846f;
constexpr float kGravity = 9.80665f;

struct Vec3
{
    float x;
    float y;
    float z;

    Vec3()
        : x(0.f)
        , y(0.f)
        , z(0.f)
    {
    }

    Vec3(float ax, float ay, float az)
        : x(ax)
        , y(ay)
        , z(az)
    {
    }

    Vec3 operator+(Vec3 rhs) const
    {
        return Vec3(x + rhs.x, y + rhs.y, z + rhs.z);
    }

    Vec3 operator-(Vec3 rhs) const
    {
        return Vec3(x - rhs.x, y - rhs.y, z - rhs.z);
    }

    Vec3 operator-() const
    {
        return Vec3(-x, -y, -z);
    }

    Vec3 operator*(float s) const
    {
        return Vec3(x * s, y * s, z * s);
    }

    Vec3 operator/(float s) const
    {
        return Vec3(x / s, y / s, z / s);
    }
};

inline Vec3 operator*(float s, Vec3 v)
{
    return v * s;
}

inline float dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b)
{
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

inline float length(Vec3 v)
{
    return std::sqrt(dot(v, v));
}

inline Vec3 normalize(Vec3 v)
{
    float len = length(v);
    if (len < 1.0e-8f)
    {
        return Vec3(0.f, 0.f, 0.f);
    }
    return v / len;
}

inline float clampf(float v, float lo, float hi)
{
    if (v < lo)
    {
        return lo;
    }
    if (v > hi)
    {
        return hi;
    }
    return v;
}

struct Quat
{
    float w;
    float x;
    float y;
    float z;

    static Quat identity()
    {
        return Quat{1.f, 0.f, 0.f, 0.f};
    }

    Quat conjugate() const
    {
        return Quat{w, -x, -y, -z};
    }

    Quat operator*(Quat rhs) const
    {
        return Quat{
            w * rhs.w - x * rhs.x - y * rhs.y - z * rhs.z,
            w * rhs.x + x * rhs.w + y * rhs.z - z * rhs.y,
            w * rhs.y - x * rhs.z + y * rhs.w + z * rhs.x,
            w * rhs.z + x * rhs.y - y * rhs.x + z * rhs.w};
    }

    Quat operator+(Quat rhs) const
    {
        return Quat{w + rhs.w, x + rhs.x, y + rhs.y, z + rhs.z};
    }

    Quat operator*(float s) const
    {
        return Quat{w * s, x * s, y * s, z * s};
    }

    Vec3 rotate(Vec3 v) const
    {
        Quat p{0.f, v.x, v.y, v.z};
        Quat r = (*this) * p * conjugate();
        return Vec3(r.x, r.y, r.z);
    }

    static Quat fromAxisAngle(Vec3 axis, float radians)
    {
        Vec3 a = normalize(axis);
        float half = radians * 0.5f;
        float s = std::sin(half);
        Quat q{std::cos(half), a.x * s, a.y * s, a.z * s};
        return q.normalized();
    }

    Quat normalized() const
    {
        float len = std::sqrt(w * w + x * x + y * y + z * z);
        if (len < 1.0e-8f)
        {
            return identity();
        }
        return Quat{w / len, x / len, y / len, z / len};
    }
};

// Column-major 4x4 matrix. Multiplies a column vector on the right.
struct Mat4
{
    float m[16];

    static Mat4 identity()
    {
        Mat4 out{};
        out.m[0] = 1.f;
        out.m[5] = 1.f;
        out.m[10] = 1.f;
        out.m[15] = 1.f;
        return out;
    }

    static Mat4 multiply(Mat4 a, Mat4 b)
    {
        Mat4 c{};
        for (int col = 0; col < 4; ++col)
        {
            for (int row = 0; row < 4; ++row)
            {
                float sum = 0.f;
                for (int k = 0; k < 4; ++k)
                {
                    sum += a.m[k * 4 + row] * b.m[col * 4 + k];
                }
                c.m[col * 4 + row] = sum;
            }
        }
        return c;
    }

    static Mat4 translation(Vec3 t)
    {
        Mat4 out = identity();
        out.m[12] = t.x;
        out.m[13] = t.y;
        out.m[14] = t.z;
        return out;
    }

    static Mat4 scale(Vec3 s)
    {
        Mat4 out{};
        out.m[0] = s.x;
        out.m[5] = s.y;
        out.m[10] = s.z;
        out.m[15] = 1.f;
        return out;
    }

    static Mat4 fromQuat(Quat q)
    {
        q = q.normalized();
        float xx = q.x * q.x;
        float yy = q.y * q.y;
        float zz = q.z * q.z;
        float xy = q.x * q.y;
        float xz = q.x * q.z;
        float yz = q.y * q.z;
        float wx = q.w * q.x;
        float wy = q.w * q.y;
        float wz = q.w * q.z;

        Mat4 out = identity();
        out.m[0] = 1.f - 2.f * (yy + zz);
        out.m[1] = 2.f * (xy + wz);
        out.m[2] = 2.f * (xz - wy);
        out.m[4] = 2.f * (xy - wz);
        out.m[5] = 1.f - 2.f * (xx + zz);
        out.m[6] = 2.f * (yz + wx);
        out.m[8] = 2.f * (xz + wy);
        out.m[9] = 2.f * (yz - wx);
        out.m[10] = 1.f - 2.f * (xx + yy);
        return out;
    }

    static Mat4 rigid(Vec3 position, Quat rotation)
    {
        Mat4 rot = fromQuat(rotation);
        rot.m[12] = position.x;
        rot.m[13] = position.y;
        rot.m[14] = position.z;
        return rot;
    }

    // Matches the usual OpenGL look-at matrix: the camera looks down its -Z.
    static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up)
    {
        Vec3 f = normalize(target - eye);
        Vec3 s = cross(f, up);
        if (length(s) < 1.0e-4f)
        {
            Vec3 fallback = std::fabs(f.y) < 0.9f ? Vec3(0.f, 1.f, 0.f) : Vec3(1.f, 0.f, 0.f);
            s = cross(f, fallback);
        }
        s = normalize(s);
        Vec3 u = cross(s, f);

        Mat4 out = identity();
        out.m[0] = s.x;
        out.m[4] = s.y;
        out.m[8] = s.z;
        out.m[12] = -dot(s, eye);
        out.m[1] = u.x;
        out.m[5] = u.y;
        out.m[9] = u.z;
        out.m[13] = -dot(u, eye);
        out.m[2] = -f.x;
        out.m[6] = -f.y;
        out.m[10] = -f.z;
        out.m[14] = dot(f, eye);
        return out;
    }

    static Mat4 perspective(float fovYRadians, float aspect, float zNear, float zFar)
    {
        float f = 1.f / std::tan(fovYRadians * 0.5f);
        Mat4 out{};
        out.m[0] = f / aspect;
        out.m[5] = f;
        out.m[10] = (zFar + zNear) / (zNear - zFar);
        out.m[11] = -1.f;
        out.m[14] = (2.f * zFar * zNear) / (zNear - zFar);
        return out;
    }

    Vec3 transformPoint(Vec3 p) const
    {
        float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12];
        float y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13];
        float z = m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14];
        float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
        if (std::fabs(w) > 1.0e-8f && std::fabs(w - 1.f) > 1.0e-4f)
        {
            return Vec3(x / w, y / w, z / w);
        }
        return Vec3(x, y, z);
    }
};

template <typename T>
struct Result
{
    T value;
    std::string error;

    bool ok() const
    {
        return error.empty();
    }

    static Result success(T v)
    {
        Result out;
        out.value = std::move(v);
        return out;
    }

    static Result failure(std::string message)
    {
        Result out;
        out.error = std::move(message);
        return out;
    }
};

inline std::filesystem::path pathFromUtf8(const std::string& text)
{
    std::u8string bytes(text.begin(), text.end());
    return std::filesystem::path(bytes);
}

inline std::string pathToUtf8(const std::filesystem::path& path)
{
    std::u8string bytes = path.u8string();
    return std::string(bytes.begin(), bytes.end());
}

} // namespace yeager
