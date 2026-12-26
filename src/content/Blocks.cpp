#include "Blocks.h"
#include "BlockActions.h"
#include "Table.h"
#include <array>

namespace
{
using namespace BlockActions;

constexpr BlockType types[] = {
    {.id = Block::Air, .name = "Air", .look = {.color = {0, 0, 0}, .grain = 0}, .solid = false, .breakable = false},
    {.id = Block::Bedrock, .name = "Bedrock", .look = {.color = {0.06f, 0.06f, 0.07f}, .grain = 0.6f}, .breakable = false},
    {.id = Block::Stone, .name = "Stone", .look = {.color = {0.30f, 0.30f, 0.32f}, .grain = 0.35f}, .letter = 'S'},
    {.id = Block::Dirt, .name = "Dirt", .look = {.color = {0.26f, 0.15f, 0.08f}, .grain = 0.4f}, .sound = Sound::Soft, .asTimePasses = spreadGrass},
    {.id = Block::Grass, .name = "Grass",
     .look = {.color = {0.26f, 0.15f, 0.08f}, .topColor = {0.17f, 0.34f, 0.07f}, .grain = 0.4f}, .drops = Block::Dirt, .sound = Sound::Soft},
    {.id = Block::Sand, .name = "Sand", .look = {.color = {0.72f, 0.60f, 0.38f}, .grain = 0.15f}, .sound = Sound::Soft},
    {.id = Block::Snow, .name = "Snow", .look = {.color = {0.85f, 0.88f, 0.93f}, .grain = 0.06f}, .sound = Sound::Soft},
    {.id = Block::Wood, .name = "Wood", .look = {.color = {0.20f, 0.12f, 0.06f}, .grain = 0.45f}, .sound = Sound::Wood, .letter = 'W'},
    {.id = Block::Leaves, .name = "Leaves", .look = {.color = {0.11f, 0.27f, 0.06f}, .grain = 0.55f}, .sometimes = Thing::Seeds, .sound = Sound::Soft},
    {.id = Block::Planks, .name = "Planks", .look = {.color = {0.50f, 0.31f, 0.15f}, .grain = 0.15f, .pattern = Pattern::Planks}, .sound = Sound::Wood, .letter = 'P'},
    {.id = Block::Bricks, .name = "Bricks", .look = {.color = {0.48f, 0.17f, 0.11f}, .grain = 0.2f, .pattern = Pattern::Bricks}, .letter = 'B'},
    {.id = Block::Glass, .name = "Glass", .look = {.color = {0.75f, 0.92f, 0.95f}, .mirror = 0.05f, .clear = 1}, .sound = Sound::Glass, .letter = 'G'},
    {.id = Block::Water, .name = "Water", .look = {.color = {0.03f, 0.16f, 0.22f}, .mirror = 0.03f, .clear = 1, .murk = 0.16f},
     .solid = false, .liquid = true, .breakable = false},
    {.id = Block::Lamp, .name = "Lamp", .look = {.color = {1.0f, 0.72f, 0.38f}, .glow = 1.4f, .grain = 0.1f}, .sound = Sound::Glass, .letter = 'L', .onUse = turnInto<Block::LampOff>},
    {.id = Block::LampOff, .name = "Lamp (off)", .look = {.color = {0.35f, 0.28f, 0.2f}, .grain = 0.1f}, .drops = Block::Lamp, .sound = Sound::Glass, .onUse = turnInto<Block::Lamp>},
    {.id = Block::AutumnLeaves, .name = "Autumn leaves", .look = {.color = {0.55f, 0.20f, 0.04f}, .grain = 0.55f}, .sometimes = Thing::Seeds, .sound = Sound::Soft},
    {.id = Block::PineLeaves, .name = "Pine needles",
     .look = {.color = {0.05f, 0.17f, 0.10f}, .topColor = {0.35f, 0.45f, 0.45f}, .grain = 0.45f}, .sometimes = Thing::Seeds, .sound = Sound::Soft},
    {.id = Block::Cactus, .name = "Cactus", .look = {.color = {0.10f, 0.32f, 0.10f}, .grain = 0.35f}, .sometimes = Thing::Seeds, .sound = Sound::Soft},
    {.id = Block::Crystal, .name = "Crystal", .look = {.color = {0.35f, 0.75f, 1.0f}, .glow = 0.9f, .grain = 0.3f}, .sound = Sound::Glass, .letter = 'C'},
    {.id = Block::Mirror, .name = "Mirror", .look = {.color = {0.92f, 0.94f, 0.96f}, .mirror = 0.92f, .grain = 0}, .sound = Sound::Glass, .letter = 'M'},
    {.id = Block::StoneBricks, .name = "Stone bricks", .look = {.color = {0.34f, 0.34f, 0.36f}, .grain = 0.2f, .pattern = Pattern::Bricks}, .letter = 'K'},
    {.id = Block::Jelly, .name = "Jelly", .look = {.color = {0.25f, 0.9f, 0.35f}, .mirror = 0.06f, .clear = 0.35f}, .sound = Sound::Squish, .bounce = 0.9f},
    {.id = Block::Bed, .name = "Bed", .look = {.color = {0.50f, 0.31f, 0.15f}, .topColor = {0.60f, 0.07f, 0.08f}, .grain = 0.1f}, .sound = Sound::Wood, .onUse = sleep},
    {.id = Block::Door, .name = "Door", .look = {.color = {0.36f, 0.20f, 0.09f}, .grain = 0.12f, .pattern = Pattern::Planks}, .sound = Sound::Wood, .onUse = swing<Block::OpenDoor>},
    {.id = Block::OpenDoor, .name = "Door (open)", .look = {.color = {0.36f, 0.20f, 0.09f}, .clear = 0.8f, .grain = 0}, .solid = false, .drops = Block::Door, .sound = Sound::Wood, .onUse = swing<Block::Door>},
    {.id = Block::Wool, .name = "Wool", .look = {.color = {0.80f, 0.77f, 0.70f}, .grain = 0.3f}, .sound = Sound::Soft},
    {.id = Block::CoalOre, .name = "Coal ore", .look = {.color = {0.30f, 0.30f, 0.32f}, .topColor = {0.03f, 0.03f, 0.035f}, .grain = 0.35f, .pattern = Pattern::Spots}, .drops = Thing::Coal, .experience = 3},
    {.id = Block::GoldOre, .name = "Gold ore", .look = {.color = {0.30f, 0.30f, 0.32f}, .topColor = {0.95f, 0.62f, 0.12f}, .grain = 0.35f, .pattern = Pattern::Spots}, .drops = Thing::GoldLump, .experience = 10},
    {.id = Block::Gold, .name = "Gold", .look = {.color = {1.0f, 0.60f, 0.17f}, .mirror = 0.6f, .grain = 0.05f, .pattern = Pattern::Bricks}},
    {.id = Block::Ladder, .name = "Ladder", .look = {.color = {0.42f, 0.25f, 0.11f}, .clear = 1, .grain = 0.2f, .pattern = Pattern::Ladder}, .solid = false, .climbable = true, .sound = Sound::Wood, .letter = 'H'},
    {.id = Block::Chest, .name = "Chest", .look = {.color = {0.36f, 0.20f, 0.09f}, .topColor = {0.45f, 0.45f, 0.48f}, .grain = 0.2f, .pattern = Pattern::Chest}, .sound = Sound::Wood, .onUse = openChest},
    {.id = Block::TreasureChest, .name = "Treasure chest", .look = {.color = {0.30f, 0.10f, 0.07f}, .topColor = {0.95f, 0.60f, 0.12f}, .grain = 0.2f, .pattern = Pattern::Chest}, .breakable = false, .drops = Block::Chest, .sound = Sound::Wood, .letter = 'T', .onUse = openTreasure},
    {.id = Block::TallGrass, .name = "Tall grass", .look = {.color = {0.19f, 0.38f, 0.08f}, .grain = 0.35f, .pattern = Pattern::Blades}, .solid = false, .plant = true, .howMany = 0, .sometimes = Thing::Wheat, .sound = Sound::Soft},
    {.id = Block::Poppy, .name = "Poppy", .look = {.color = {0.12f, 0.30f, 0.06f}, .topColor = {0.75f, 0.05f, 0.03f}, .grain = 0.3f, .pattern = Pattern::Flower}, .solid = false, .plant = true, .sound = Sound::Soft},
    {.id = Block::Dandelion, .name = "Dandelion", .look = {.color = {0.14f, 0.34f, 0.07f}, .topColor = {0.95f, 0.70f, 0.05f}, .grain = 0.3f, .pattern = Pattern::Flower}, .solid = false, .plant = true, .sound = Sound::Soft},
    {.id = Block::YoungWheat, .name = "Young wheat", .look = {.color = {0.22f, 0.45f, 0.08f}, .grain = 0.3f, .pattern = Pattern::Sprouts}, .solid = false, .plant = true, .drops = Thing::Wheat, .sound = Sound::Soft, .asTimePasses = ripen<Block::RipeWheat>},
    {.id = Block::RipeWheat, .name = "Ripe wheat", .look = {.color = {0.50f, 0.42f, 0.12f}, .topColor = {0.85f, 0.60f, 0.16f}, .grain = 0.3f, .pattern = Pattern::Ears}, .solid = false, .plant = true, .drops = Thing::Wheat, .howMany = 3, .experience = 2, .sound = Sound::Soft},
    {.id = Block::SeededSoil, .name = "Seeded soil",
     .look = {.color = {0.26f, 0.15f, 0.08f}, .topColor = {0.42f, 0.55f, 0.10f}, .grain = 0.6f}, .drops = Thing::Seeds, .sound = Sound::Soft, .asTimePasses = growPlant},
};
static_assert(describesEvery<Block>(types), "every Block needs exactly one entry in this table");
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
