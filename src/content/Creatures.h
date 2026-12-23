#pragma once
#include "Blocks.h"
#include "game/Entity.h"
#include <memory>
#include <span>

// Creatures that appear by themselves around the player. To add one, write it (Slime is the
// example to copy) and add an entry to the table in Creatures.cpp.
struct CreatureKind
{
    const char* name;
    std::unique_ptr<Entity> (*make)(Vec3 place);
    int howMany;                // of them live around the player
    std::vector<Block> ground;  // what they can appear on
};

std::span<const CreatureKind> creatures();
