#include "Creatures.h"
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
};
}

std::span<const CreatureKind> creatures() { return table; }
