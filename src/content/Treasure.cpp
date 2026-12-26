#include "Treasure.h"
#include "Blocks.h"
#include "game/Random.h"

namespace
{
const Find table[] = {
    {Thing::GoldLump, 3, 9, 1},
    {Thing::Coal, 4, 12, 0.7f},
    {Thing::Bomb, 1, 4, 0.5f},
    {Thing::Firework, 2, 6, 0.5f},
    {Thing::Glider, 1, 1, 0.35f},
    {Thing::Bread, 1, 3, 0.4f},
    {Block::Crystal, 1, 3, 0.6f},
    {Block::Mirror, 2, 8, 0.3f},
    {Block::Jelly, 1, 4, 0.3f},
    {Block::Wool, 2, 6, 0.3f},
};
}

std::span<const Find> finds() { return table; }

std::vector<Stack> randomTreasure()
{
    std::vector<Stack> treasure;
    for (const Find& find : table)
        if (randomBetween(0, 1) < find.chance)
            treasure.push_back({find.item, int(randomBetween(float(find.least), float(find.most) + 0.99f))});
    return treasure;
}
