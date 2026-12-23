#include "Creatures.h"
#include "Firefly.h"
#include "Shade.h"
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
    {.name = "Shade", .make = make<Shade>, .howMany = 2, .ground = {Block::Grass, Block::Snow, Block::Sand, Block::Stone}, .onlyInDark = true},
    {.name = "Firefly", .make = make<Firefly>, .howMany = 16, .ground = {Block::Grass}, .onlyInDark = true, .nearest = 6, .farthest = 30},
};
}

std::span<const CreatureKind> creatures() { return table; }
