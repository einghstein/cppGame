#pragma once
#include "game/Chunk.h"

// Ways to grow something at `root`, the free spot just above the ground. Biomes pick one of these.
// `seed` makes each plant a little different. Keep plants within 4 blocks of their root.
namespace Plants
{
void oak(Chunk& chunk, Cell root, unsigned seed);
void autumnTree(Chunk& chunk, Cell root, unsigned seed);
void pine(Chunk& chunk, Cell root, unsigned seed);
void cactus(Chunk& chunk, Cell root, unsigned seed);
}
