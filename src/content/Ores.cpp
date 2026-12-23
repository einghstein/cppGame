#include "Ores.h"

namespace
{
const Ore table[] = {
    {.block = Block::CoalOre, .veins = 9, .size = 9, .lowest = 8, .highest = 90},
    {.block = Block::GoldOre, .veins = 3, .size = 5, .lowest = 5, .highest = 30},
};
}

std::span<const Ore> ores() { return table; }
