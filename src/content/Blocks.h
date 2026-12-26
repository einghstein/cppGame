#pragma once
#include "Items.h"
#include "Sounds.h"
#include "engine/Scene.h"

// To add a block: add its name here and describe it in the table in Blocks.cpp. That's all.
enum class Block : std::uint8_t
{
    Air, Bedrock, Stone, Dirt, Grass, Sand, Snow, Wood, Leaves, Planks, Bricks, Glass, Water,
    Lamp, LampOff, Mirror, AutumnLeaves, PineLeaves, Cactus, Crystal,
    StoneBricks, Jelly, Bed, SeededSoil,
    Door, OpenDoor, Wool,
    CoalOre, GoldOre, Gold, Ladder,
    Chest, TreasureChest,
    TallGrass, Poppy, Dandelion, YoungWheat, RipeWheat,
    Count
};

struct BlockType
{
    Block id;
    const char* name;
    Material look;
    bool solid = true;
    bool liquid = false;
    bool breakable = true;
    bool climbable = false;
    bool plant = false;                          // stands on the ground: goes when that goes, and makes room for blocks
    Item drops = {};                             // what you get for breaking it; nothing given = the block itself
    int howMany = 1;                             // of that
    Item sometimes = {};                         // what you also get now and then
    int experience = 0;                          // for breaking it. Not for blocks you can place again
    Sound sound = Sound::Stone;                  // of walking on it, placing it and breaking it
    float bounce = 0;                            // 0..1 how much of a fall it throws back
    char letter = 0;                             // stands for this block in Blueprints.cpp
    void (*onUse)(Game&, Cell) = nullptr;        // what happens when the player presses Use on it
    void (*asTimePasses)(Game&, Cell) = nullptr; // called about once a minute, in land the player has changed
};

const BlockType& typeOf(Block block);
