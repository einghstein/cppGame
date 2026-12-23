#pragma once
#include "Items.h"
#include "engine/Scene.h"

// To add a block: add its name here and describe it in the table in Blocks.cpp. That's all.
enum class Block : std::uint8_t
{
    Air, Bedrock, Stone, Dirt, Grass, Sand, Snow, Wood, Leaves, Planks, Bricks, Glass, Water,
    Lamp, LampOff, Mirror, AutumnLeaves, PineLeaves, Cactus, Crystal,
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
    Item drops = {};                             // what you get for breaking it; nothing given = the block itself
    char letter = 0;                             // stands for this block in Blueprints.cpp
    void (*onUse)(Game&, Cell) = nullptr;        // what happens when the player presses Use on it
};

const BlockType& typeOf(Block block);
