#pragma once
#include <algorithm>
#include <cmath>
#include <compare>

// Units: 1.0 = one metre = one block. Y points up.

constexpr float Pi = 3.14159265f;

struct Vec3
{
    float x = 0, y = 0, z = 0;

    float& operator[](int axis) { return axis == 0 ? x : axis == 1 ? y : z; }
    float operator[](int axis) const { return axis == 0 ? x : axis == 1 ? y : z; }

    Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(Vec3 o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(Vec3 o) { return *this = *this + o; }
    Vec3& operator-=(Vec3 o) { return *this = *this - o; }
    Vec3& operator*=(float s) { return *this = *this * s; }
};

inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 v) { return std::sqrt(dot(v, v)); }
inline Vec3 normalize(Vec3 v) { const float l = length(v); return l > 0 ? v * (1 / l) : v; }

inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline Vec3 mix(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline float smoothstep(float lo, float hi, float v)
{
    const float t = std::clamp((v - lo) / (hi - lo), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

// Moves `value` toward `target` by at most `step`.
inline float approach(float value, float target, float step)
{
    return value < target ? std::min(value + step, target) : std::max(value - step, target);
}

// Yaw 0 looks along -Z, positive yaw turns right, positive pitch looks up.
inline Vec3 directionFrom(float yaw, float pitch)
{
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
}

// The integer position of one block.
struct Cell
{
    int x = 0, y = 0, z = 0;

    auto operator<=>(const Cell&) const = default;
    Cell operator+(Cell o) const { return {x + o.x, y + o.y, z + o.z}; }
    Cell operator-(Cell o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 corner() const { return {float(x), float(y), float(z)}; }
    Vec3 center() const { return {x + 0.5f, y + 0.5f, z + 0.5f}; }
};

inline Cell cellAt(Vec3 p)
{
    return {int(std::floor(p.x)), int(std::floor(p.y)), int(std::floor(p.z))};
}
