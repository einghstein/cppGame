#include "Items.h"
#include "Blocks.h"
#include "Bomb.h"
#include "Firework.h"
#include "SlimeBall.h"
#include "Table.h"
#include "game/Game.h"

namespace
{
// Throws a new T from the player's eyes.
template <class T>
bool throwIt(Game& game)
{
    constexpr float Speed = 14;
    const Player& player = game.player;
    const Vec3 direction = player.lookDirection();
    T& thrown = game.spawn<T>(player.eyePosition() + direction * 0.3f - Vec3{0, 0.2f, 0});
    if (game.world.overlapsSolid(thrown.bounds()))
    {
        thrown.gone = true; // no room, for example with your nose against a wall
        return false;
    }
    thrown.velocity = player.velocity + direction * Speed;
    game.sound(Sound::Throw, thrown.position);
    return true;
}

// Lights a firework on what we look at, or in front of us.
bool launch(Game& game)
{
    const Player& player = game.player;
    const Vec3 place = player.target ? (player.target->cell + player.target->normal).center() : player.eyePosition() + player.lookDirection();
    if (game.world.solid(cellAt(place)))
        return false;
    game.spawn<Firework>(place);
    game.sound(Sound::Whistle, place);
    return true;
}

template <int Health>
bool eat(Game& game)
{
    if (game.player.health >= Player::MaxHealth)
        return false;
    game.player.health = std::min(game.player.health + float(Health), Player::MaxHealth);
    game.sound(Sound::Eat, game.player.position);
    return true;
}

// Puts seeds into the ground we look at.
bool sow(Game& game)
{
    const auto& target = game.player.target;
    if (!target || target->normal.y != 1)
        return false;
    const Block ground = game.world.get(target->cell);
    const Biome& biome = *game.world.generator.groundAt(target->cell.x, target->cell.z).biome;
    if (ground != Block::Dirt && ground != Block::Grass && ground != biome.surface && ground != biome.below)
        return false;
    game.world.set(target->cell, Block::SeededSoil);
    game.sound(Sound::Soft, target->cell.center());
    return true;
}

constexpr ItemType table[] = {
    {.id = Thing::SlimeBall, .name = "Slime ball", .color = SlimeBall::Color, .onUse = throwIt<SlimeBall>},
    {.id = Thing::Seeds, .name = "Seeds", .color = {0.42f, 0.55f, 0.10f}, .onUse = sow},
    {.id = Thing::Fish, .name = "Fish", .color = {0.85f, 0.32f, 0.06f}, .onUse = eat<3>},
    {.id = Thing::Coal, .name = "Coal", .color = {0.03f, 0.03f, 0.035f}},
    {.id = Thing::GoldLump, .name = "Gold lump", .color = {0.95f, 0.62f, 0.12f}},
    {.id = Thing::Bomb, .name = "Bomb", .color = {0.08f, 0.08f, 0.1f}, .onUse = throwIt<Bomb>},
    {.id = Thing::Firework, .name = "Firework", .color = {0.8f, 0.1f, 0.2f}, .onUse = launch},
};
static_assert(describesEvery<Thing>(table), "every Thing needs exactly one entry in this table");

const Stack beginning[] = {
    {Block::Planks, 64}, {Block::Bricks, 64}, {Block::Stone, 64}, {Block::Glass, 32}, {Block::Lamp, 16}, {Block::Mirror, 16},
};

bool placeBlock(Game& game) { return game.player.placeSelectedBlock(game); }
}

ItemType typeOf(Item item)
{
    for (const ItemType& type : table)
        if (type.id == item)
            return type;
    const BlockType& block = typeOf(item.block());
    return {item, block.name, block.look.topColor.x < 0 ? block.look.color : block.look.topColor, placeBlock};
}

Item itemNamed(const std::string& name)
{
    for (int id = 0; id < int(Block::Count); ++id)
        if (name == typeOf(Block(id)).name)
            return Block(id);
    for (const ItemType& type : table)
        if (name == type.name)
            return type.id;
    return {};
}

std::span<const ItemType> things() { return table; }
std::span<const Stack> startingItems() { return beginning; }
