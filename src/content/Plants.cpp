#include "Plants.h"
#include "game/Noise.h"

namespace
{
int randomInt(Cell root, unsigned seed, int low, int high)
{
    return low + int(Noise::random(root, seed) * float(high - low + 1));
}

void leaf(Chunk& chunk, Cell cell, Block block)
{
    if (chunk.get(cell) == Block::Air)
        chunk.set(cell, block);
}

void trunk(Chunk& chunk, Cell root, int height)
{
    for (int y = 0; y < height; ++y)
        chunk.set(root + Cell{0, y, 0}, Block::Wood);
}

void roundTree(Chunk& chunk, Cell root, unsigned seed, Block leaves)
{
    const int height = randomInt(root, seed, 4, 7);
    const float crown = 2.2f + Noise::random(root, seed + 1) * 1.1f;
    for (int z = -3; z <= 3; ++z)
        for (int y = -2; y <= 3; ++y)
            for (int x = -3; x <= 3; ++x)
            {
                const Cell cell = root + Cell{x, height + y, z};
                const float ragged = Noise::random(cell, seed + 2) * 0.8f;
                if (length({float(x), float(y) * 1.2f, float(z)}) + ragged < crown)
                    leaf(chunk, cell, leaves);
            }
    trunk(chunk, root, height);
}
}

void Plants::oak(Chunk& chunk, Cell root, unsigned seed) { roundTree(chunk, root, seed, Block::Leaves); }
void Plants::autumnTree(Chunk& chunk, Cell root, unsigned seed) { roundTree(chunk, root, seed, Block::AutumnLeaves); }

void Plants::pine(Chunk& chunk, Cell root, unsigned seed)
{
    const int height = randomInt(root, seed, 7, 12);
    for (int y = 2; y <= height; ++y) // rings that get smaller toward the top, every other one tucked in
    {
        const float radius = float(height - y) * 0.32f + (y % 2 ? 0.9f : 0.2f);
        for (int z = -3; z <= 3; ++z)
            for (int x = -3; x <= 3; ++x)
                if (std::hypot(float(x), float(z)) <= radius)
                    leaf(chunk, root + Cell{x, y, z}, Block::PineLeaves);
    }
    trunk(chunk, root, height);
    leaf(chunk, root + Cell{0, height, 0}, Block::PineLeaves);
}

void Plants::cactus(Chunk& chunk, Cell root, unsigned seed)
{
    const int height = randomInt(root, seed, 2, 4);
    for (int y = 0; y < height; ++y)
        chunk.set(root + Cell{0, y, 0}, Block::Cactus);
}
