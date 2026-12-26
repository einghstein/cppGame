#pragma once
#include "Blocks.h"
#include "game/Game.h"
#include "game/Random.h"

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

// For doors: all that stand on top of each other move together, unless someone is in the way.
template <Block Becomes>
void swing(Game& game, Cell door)
{
    const Block before = game.world.get(door);
    while (game.world.get(door - Cell{0, 1, 0}) == before)
        door.y -= 1;
    int height = 0;
    for (; game.world.get(door + Cell{0, height, 0}) == before; ++height)
        for (const auto& entity : game.entities)
            if (typeOf(Becomes).solid && entity->bounds().overlaps(door + Cell{0, height, 0}))
                return;
    for (int y = 0; y < height; ++y)
        game.world.set(door + Cell{0, y, 0}, Becomes);
    game.sound(Sound::Door, door.center());
}

// For crops: turns into the next stage after a few minutes.
template <Block Becomes>
void ripen(Game& game, Cell crop)
{
    constexpr float Chance = 0.35f; // each time, about once a minute
    if (randomBetween(0, 1) < Chance)
        game.world.set(crop, Becomes);
}

void openChest(Game& game, Cell chest);
void openTreasure(Game& game, Cell chest); // decides what is in it, and from then on it is an ordinary chest
void sleep(Game& game, Cell bed);     // until the morning, and makes this the place to wake up
void growPlant(Game& game, Cell soil); // whatever belongs in this landscape, if there is open sky above
void spreadGrass(Game& game, Cell dirt);
}
