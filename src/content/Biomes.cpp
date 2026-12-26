#include "Biomes.h"
#include "Plants.h"

namespace
{
const Biome table[] = {
    {.name = "Meadow", .temperature = 0.55f, .wetness = 0.35f, .surface = Block::Grass, .below = Block::Dirt,
     .height = 3, .hills = 9, .mountains = 30, .plantDensity = 0.05f, .plant = Plants::oak,
     .cover = {{{Block::TallGrass, 0.22f}, {Block::Poppy, 0.015f}, {Block::Dandelion, 0.02f}}}},
    {.name = "Forest", .temperature = 0.6f, .wetness = 0.8f, .surface = Block::Grass, .below = Block::Dirt,
     .height = 4, .hills = 14, .mountains = 38, .plantDensity = 0.8f, .plant = Plants::oak,
     .cover = {{{Block::TallGrass, 0.08f}, {Block::Dandelion, 0.006f}}}},
    {.name = "Autumn woods", .temperature = 0.3f, .wetness = 0.55f, .surface = Block::Grass, .below = Block::Dirt,
     .height = 5, .hills = 18, .mountains = 45, .plantDensity = 0.55f, .plant = Plants::autumnTree,
     .cover = {{{Block::TallGrass, 0.07f}, {Block::Poppy, 0.004f}}}},
    {.name = "Desert", .temperature = 0.9f, .wetness = 0.2f, .surface = Block::Sand, .below = Block::Sand,
     .height = 4, .hills = 12, .mountains = 22, .plantDensity = 0.07f, .plant = Plants::cactus, .byDay = Sound::Wind, .atNight = Sound::Wind, .downpour = Downpour::Nothing},
    {.name = "Snowfield", .temperature = 0.1f, .wetness = 0.35f, .surface = Block::Snow, .below = Block::Snow,
     .height = 6, .hills = 14, .mountains = 55, .plantDensity = 0.25f, .plant = Plants::pine, .byDay = Sound::Wind, .atNight = Sound::Wind, .downpour = Downpour::Snow},
};
}

std::span<const Biome> biomes()
{
    return table;
}
