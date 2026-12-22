#pragma once
#include <random>

// A new random number every time, for things that happen during play.
inline float randomBetween(float low, float high)
{
    static std::mt19937 generator(12345);
    return std::uniform_real_distribution<float>(low, high)(generator);
}
