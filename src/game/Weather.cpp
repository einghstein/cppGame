#include "Weather.h"
#include "Game.h"

namespace
{
constexpr float ShortestRain = 90, LongestRain = 240, ShortestDry = 300, LongestDry = 900; // seconds
constexpr float SecondsToStart = 10;
constexpr float SoundEvery = 0.6f; // seconds, so that they overlap
}

void Weather::pass(float seconds)
{
    timeLeft -= seconds;
    while (timeLeft <= 0)
    {
        raining = !raining;
        timeLeft += raining ? randomBetween(ShortestRain, LongestRain) : randomBetween(ShortestDry, LongestDry);
    }
}

void Weather::update(Game& game, float dt)
{
    const Vec3 ears = game.player.eyePosition();
    const Cell here = cellAt(ears);
    const Downpour falls = game.world.generator.groundAt(here.x, here.z).biome->downpour;
    rain = approach(rain, raining && falls == Downpour::Rain ? 1 : 0, dt / SecondsToStart);
    snow = approach(snow, raining && falls == Downpour::Snow ? 1 : 0, dt / SecondsToStart);

    untilSound -= dt;
    if (rain <= 0 || untilSound > 0)
        return;
    untilSound = SoundEvery;
    const bool underRoof = game.world.groundHeight(here.x, here.z) > here.y;
    game.sound(Sound::Rain, ears + directionFrom(randomBetween(0, 2 * Pi), 0.5f) * 3, rain * (underRoof ? 0.35f : 1));
}

void Weather::draw(Scene& scene) const
{
    Sky& sky = scene.sky;
    const float grey = std::min(rain + snow, 1.f);
    const float brightness = (sky.horizon.x + sky.horizon.y + sky.horizon.z) / 3;
    sky.rain = rain;
    sky.snow = snow;
    sky.clouds = grey;
    sky.sunColor *= 1 - 0.85f * grey;
    sky.zenith = mix(sky.zenith, Vec3{0.56f, 0.61f, 0.69f} * brightness, 0.85f * grey);
    sky.horizon = mix(sky.horizon, Vec3{0.66f, 0.70f, 0.76f} * brightness, 0.85f * grey);
    sky.exposure *= 1 + 0.45f * grey; // eyes get used to it
    sky.stars *= 1 - grey;
}
