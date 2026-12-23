#pragma once
#include "Blocks.h"
#include "game/Game.h"

// What blocks do: when the player presses Use on them, or by themselves as time passes.
// The table in Blocks.cpp says which block does what.
namespace BlockActions
{
template <Block Becomes>
void turnInto(Game& game, Cell cell) // for switches
{
    game.world.set(cell, Becomes);
    game.sound(Sound::Click, cell.center());
}

void sleep(Game& game, Cell bed);     // until the morning, and makes this the place to wake up
void growPlant(Game& game, Cell soil); // whatever belongs in this landscape, if there is open sky above
void spreadGrass(Game& game, Cell dirt);
}
