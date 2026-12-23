#pragma once
#include "game/Chunk.h"
#include <span>

enum class Downpour { Rain, Snow, Nothing }; // what falls when the weather is bad

// A kind of landscape. To add one, add an entry to the table in Biomes.cpp: where its climate
// comes closest it appears by itself, and the ground blends smoothly into its neighbours.
struct Biome
{
    const char* name;
    float temperature, wetness; // the climate it likes best, each 0..1
    Block surface, below;       // top block, and the few blocks under it
    float height;               // of flat land above the sea, in metres
    float hills;                // extra height of hills
    float mountains;            // extra height where mountains rise
    float plantDensity;         // 0 = none, 1 = a plant on almost every free spot
    void (*plant)(Chunk&, Cell root, unsigned seed);
    Sound byDay = Sound::Bird, atNight = Sound::Cricket; // heard now and then
    Downpour downpour = Downpour::Rain;
};

std::span<const Biome> biomes();
