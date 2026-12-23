#include "Items.h"
#include "Blocks.h"
#include "SlimeBall.h"
#include "game/Game.h"
#include <iterator>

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
    return true;
}

constexpr ItemType table[] = {
    {.id = Thing::SlimeBall, .name = "Slime ball", .color = SlimeBall::Color, .onUse = throwIt<SlimeBall>},
};
static_assert([] {
    for (int id = 0; id < int(Thing::Count); ++id)
        if (std::count_if(std::begin(table), std::end(table), [&](const ItemType& type) { return type.id == Thing(id); }) != 1)
            return false;
    return true;
}(), "every Thing needs exactly one entry in this table");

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
