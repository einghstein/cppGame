#pragma once
#include "Blocks.h"
#include "game/Entity.h"
#include <memory>
#include <span>

// Creatures that appear by themselves around the player. To add one, write it (copy Slime,
// Sheep, Fish or Shade) and add an entry to the table in Creatures.cpp.
struct CreatureKind
{
    const char* name;
    std::unique_ptr<Entity> (*make)(Vec3 place);
    int howMany;                // of them live around the player
    std::vector<Block> ground;  // what they can appear on; {Block::Water} = in the water
    bool onlyInDark = false;    // at night, away from lamps
    bool dangerous = false;     // can be switched off in the settings
    float nearest = 50, farthest = 90; // how far from the player they appear
};

std::span<const CreatureKind> creatures();
