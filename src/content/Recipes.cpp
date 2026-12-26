#include "Recipes.h"

namespace
{
const Recipe table[] = {
    {.makes = {Block::Planks, 4}, .needs = {{Block::Wood, 1}}},
    {.makes = {Block::Bricks, 4}, .needs = {{Block::Dirt, 3}, {Block::Stone, 1}}},
    {.makes = {Block::StoneBricks, 4}, .needs = {{Block::Stone, 4}}},
    {.makes = {Block::Glass, 2}, .needs = {{Block::Sand, 2}}},
    {.makes = {Block::Lamp, 2}, .needs = {{Block::Glass, 1}, {Thing::SlimeBall, 1}}},
    {.makes = {Block::Lamp, 6}, .needs = {{Block::Glass, 3}, {Block::Crystal, 1}}},
    {.makes = {Block::Mirror, 2}, .needs = {{Block::Glass, 2}, {Block::Snow, 1}}},
    {.makes = {Block::Door, 2}, .needs = {{Block::Planks, 4}}},
    {.makes = {Block::Chest, 1}, .needs = {{Block::Planks, 6}}},
    {.makes = {Block::Ladder, 4}, .needs = {{Block::Planks, 2}}},
    {.makes = {Block::Bed, 1}, .needs = {{Block::Planks, 4}, {Block::Wool, 2}}},
    {.makes = {Block::Bed, 1}, .needs = {{Block::Planks, 4}, {Block::Leaves, 6}}},
    {.makes = {Block::Gold, 1}, .needs = {{Thing::GoldLump, 4}}},
    {.makes = {Thing::Boat, 1}, .needs = {{Block::Planks, 5}}},
    {.makes = {Thing::Glider, 1}, .needs = {{Block::Wool, 4}, {Block::Planks, 2}}},
    {.makes = {Thing::Bomb, 2}, .needs = {{Thing::Coal, 2}, {Block::Sand, 2}}},
    {.makes = {Thing::Firework, 3}, .needs = {{Thing::Coal, 1}, {Thing::GoldLump, 1}}},
    {.makes = {Thing::Bread, 1}, .needs = {{Thing::Wheat, 3}}},
    {.makes = {Thing::FriedFish, 2}, .needs = {{Thing::Fish, 2}, {Thing::Coal, 1}}},
    {.makes = {Block::Jelly, 1}, .needs = {{Thing::SlimeBall, 2}}},
};
}

std::span<const Recipe> recipes() { return table; }
