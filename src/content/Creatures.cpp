#include "Creatures.h"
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
};
}

std::span<const CreatureKind> creatures() { return table; }
