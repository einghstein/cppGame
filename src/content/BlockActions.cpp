#include "BlockActions.h"
#include "Shade.h"
#include "Treasure.h"

namespace
{
constexpr float ShadesKeepAwake = 12, LampProtects = 6; // metres
constexpr float WakeUp = 7;           // o'clock
constexpr float GrowChance = 0.35f;   // each time a seed is looked at, about once a minute
}

void BlockActions::openChest(Game& game, Cell chest)
{
    game.chests.open(chest);
    game.sound(Sound::Door, chest.center());
}

void BlockActions::openTreasure(Game& game, Cell chest)
{
    Chests::Slots slots;
    const std::vector<Stack> treasure = randomTreasure();
    std::copy_n(treasure.begin(), std::min(treasure.size(), slots.size()), slots.begin());
    game.world.set(chest, Block::Chest);
    game.chests.fill(chest, slots);
    game.sound(Sound::Reached, chest.center());
    game.progress.gain(game, Experience::Treasure);
    openChest(game, chest);
}

void BlockActions::sleep(Game& game, Cell)
{
    Player& player = game.player;
    if (!player.onGround)
        return;
    game.home = player.position;
    if (!game.dayNight.dark())
        return game.hud.say("From now on you wake up here. At night you can sleep.", 5);
    const bool lit = game.world.lampNear(player.eyePosition(), LampProtects).has_value();
    for (const auto& entity : game.entities)
        if (!lit && dynamic_cast<const Shade*>(entity.get()) && length(entity->position - player.position) < ShadesKeepAwake)
            return game.hud.say("You can't sleep with a shade so close. A lamp keeps them away.", 6);

    game.letTimePass(game.dayNight.secondsUntil(WakeUp));
    player.health = game.progress[Skill::Health];
    game.hud.blink();
    game.hud.say("Good morning. You slept well.", 5);
}

void BlockActions::growPlant(Game& game, Cell soil)
{
    const Cell root = soil + Cell{0, 1, 0};
    if (randomBetween(0, 1) > GrowChance || game.world.groundHeight(root.x, root.z) > root.y || game.world.liquid(root))
        return;

    // Grow it in an empty piece of land around the root first, then move it into the world.
    Chunk plant{{root.x - Chunk::Size / 2, 0, root.z - Chunk::Size / 2}};
    const Biome& biome = *game.world.generator.groundAt(root.x, root.z).biome;
    biome.plant(plant, root, unsigned(randomBetween(0, 1e6f)));
    const std::vector<Cell> cells = plant.used();
    for (const auto& entity : game.entities)
        for (const Cell cell : cells)
            if (entity->bounds().overlaps(cell))
                return; // someone is in the way, so try again later
    for (const Cell cell : cells)
        if (const Block there = game.world.get(cell); there == Block::Air || typeOf(there).plant)
            game.world.set(cell, plant.get(cell));
    game.world.set(soil, biome.below);
    game.sound(typeOf(plant.get(root)).sound, root.center());
}

void BlockActions::spreadGrass(Game& game, Cell dirt)
{
    if (const Block above = game.world.get(dirt + Cell{0, 1, 0}); typeOf(above).solid || typeOf(above).liquid)
        return;
    for (int z = -1; z <= 1; ++z)
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
                if (game.world.get(dirt + Cell{x, y, z}) == Block::Grass)
                    return game.world.set(dirt, Block::Grass);
}
