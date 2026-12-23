#include "Creatures.h"
#include "Firefly.h"
#include "Fish.h"
#include "Shade.h"
#include "Sheep.h"
#include "Slime.h"

namespace
{
template <class T>
std::unique_ptr<Entity> make(Vec3 place)
{
    return std::make_unique<T>(place);
}

const CreatureKind table[] = {
    {.name = "Slime", .make = make<Slime>, .howMany = 14, .ground = {Block::Grass, Block::Snow, Block::Sand}},
    {.name = "Sheep", .make = make<Sheep>, .howMany = 6, .ground = {Block::Grass}, .nearest = 30, .farthest = 80},
    {.name = "Fish", .make = make<Fish>, .howMany = 10, .ground = {Block::Water}, .nearest = 15, .farthest = 50},
    {.name = "Shade", .make = make<Shade>, .howMany = 2, .ground = {Block::Grass, Block::Snow, Block::Sand, Block::Stone}, .onlyInDark = true, .dangerous = true},
    {.name = "Firefly", .make = make<Firefly>, .howMany = 16, .ground = {Block::Grass}, .onlyInDark = true, .nearest = 6, .farthest = 30},
};
}

std::span<const CreatureKind> creatures() { return table; }
