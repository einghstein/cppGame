#include "DayNight.h"

namespace
{
constexpr float SecondsPerDay = 12 * 60;
}

void DayNight::pass(float seconds)
{
    time += seconds / SecondsPerDay;
    time -= std::floor(time);
}

float DayNight::secondsUntil(float hour) const
{
    const float days = hour / 24 - time;
    return (days - std::floor(days)) * SecondsPerDay;
}

void DayNight::draw(Scene& scene) const
{
    const float angle = (time - 0.25f) * 2 * Pi; // 0 at sunrise
    const float height = std::sin(angle);        // of the sun: 1 = highest, below 0 = night
    const bool sunUp = height > 0;
    const Vec3 sun{std::cos(angle), height, 0.45f};

    const float day = smoothstep(-0.12f, 0.25f, height);
    const float dusk = std::exp(-height * height * 30);

    Sky& sky = scene.sky;
    sky.sunDirection = normalize(sunUp ? sun : Vec3{-sun.x, -sun.y, sun.z});
    sky.sunColor = sunUp ? mix({3.4f, 1.3f, 0.45f}, {3.6f, 3.2f, 2.6f}, smoothstep(0, 0.4f, height)) * smoothstep(0, 0.1f, height)
                         : Vec3{0.10f, 0.14f, 0.24f} * smoothstep(0, 0.15f, -height);
    sky.zenith = mix({0.009f, 0.014f, 0.032f}, {0.17f, 0.36f, 0.80f}, day);
    sky.horizon = mix({0.018f, 0.027f, 0.050f}, {0.60f, 0.76f, 0.95f}, day) + Vec3{0.55f, 0.18f, 0.02f} * dusk;
    sky.stars = (1 - day) * 0.5f;
    sky.exposure = mix(1.9f, 0.5f, day);
}
