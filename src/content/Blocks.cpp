#include "Blocks.h"
#include "game/Game.h"
#include <array>

namespace
{
template <Block Becomes>
void turnInto(Game& game, Cell cell)
{
    game.world.set(cell, Becomes);
}

constexpr BlockType types[] = {
    {.id = Block::Air, .name = "Air", .look = {.color = {0, 0, 0}, .grain = 0}, .solid = false, .breakable = false},
    {.id = Block::Bedrock, .name = "Bedrock", .look = {.color = {0.06f, 0.06f, 0.07f}, .grain = 0.6f}, .breakable = false},
    {.id = Block::Stone, .name = "Stone", .look = {.color = {0.30f, 0.30f, 0.32f}, .grain = 0.35f}, .letter = 'S'},
    {.id = Block::Dirt, .name = "Dirt", .look = {.color = {0.26f, 0.15f, 0.08f}, .grain = 0.4f}},
    {.id = Block::Grass, .name = "Grass",
     .look = {.color = {0.26f, 0.15f, 0.08f}, .topColor = {0.17f, 0.34f, 0.07f}, .grain = 0.4f}, .drops = Block::Dirt},
    {.id = Block::Sand, .name = "Sand", .look = {.color = {0.72f, 0.60f, 0.38f}, .grain = 0.15f}},
    {.id = Block::Snow, .name = "Snow", .look = {.color = {0.85f, 0.88f, 0.93f}, .grain = 0.06f}},
    {.id = Block::Wood, .name = "Wood", .look = {.color = {0.20f, 0.12f, 0.06f}, .grain = 0.45f}, .letter = 'W'},
    {.id = Block::Leaves, .name = "Leaves", .look = {.color = {0.11f, 0.27f, 0.06f}, .grain = 0.55f}},
    {.id = Block::Planks, .name = "Planks", .look = {.color = {0.50f, 0.31f, 0.15f}, .grain = 0.15f, .pattern = Pattern::Planks}, .letter = 'P'},
    {.id = Block::Bricks, .name = "Bricks", .look = {.color = {0.48f, 0.17f, 0.11f}, .grain = 0.2f, .pattern = Pattern::Bricks}, .letter = 'B'},
    {.id = Block::Glass, .name = "Glass", .look = {.color = {0.75f, 0.92f, 0.95f}, .mirror = 0.05f, .clear = 1}, .letter = 'G'},
    {.id = Block::Water, .name = "Water", .look = {.color = {0.03f, 0.16f, 0.22f}, .mirror = 0.03f, .clear = 1, .murk = 0.16f},
     .solid = false, .liquid = true, .breakable = false},
    {.id = Block::Lamp, .name = "Lamp", .look = {.color = {1.0f, 0.72f, 0.38f}, .glow = 1.4f, .grain = 0.1f}, .letter = 'L', .onUse = turnInto<Block::LampOff>},
    {.id = Block::LampOff, .name = "Lamp (off)", .look = {.color = {0.35f, 0.28f, 0.2f}, .grain = 0.1f}, .drops = Block::Lamp, .onUse = turnInto<Block::Lamp>},
    {.id = Block::AutumnLeaves, .name = "Autumn leaves", .look = {.color = {0.55f, 0.20f, 0.04f}, .grain = 0.55f}},
    {.id = Block::PineLeaves, .name = "Pine needles",
     .look = {.color = {0.05f, 0.17f, 0.10f}, .topColor = {0.35f, 0.45f, 0.45f}, .grain = 0.45f}},
    {.id = Block::Cactus, .name = "Cactus", .look = {.color = {0.10f, 0.32f, 0.10f}, .grain = 0.35f}},
    {.id = Block::Crystal, .name = "Crystal", .look = {.color = {0.35f, 0.75f, 1.0f}, .glow = 0.9f, .grain = 0.3f}, .letter = 'C'},
    {.id = Block::Mirror, .name = "Mirror", .look = {.color = {0.92f, 0.94f, 0.96f}, .mirror = 0.92f, .grain = 0}, .letter = 'M'},
};
static_assert([] {
    for (int id = 0; id < int(Block::Count); ++id)
        if (std::count_if(std::begin(types), std::end(types), [&](const BlockType& type) { return type.id == Block(id); }) != 1)
            return false;
    return true;
}(), "every Block needs exactly one entry in this table");
}

const BlockType& typeOf(Block block)
{
    // Sorted by id once, so the order of the table above doesn't matter.
    static const auto byId = []
    {
        std::array<const BlockType*, std::size_t(Block::Count)> sorted{};
        for (const BlockType& type : types)
            sorted[std::size_t(type.id)] = &type;
        return sorted;
    }();
    return *byId[std::size_t(block)];
}
