#include "Goals.h"
#include "Firework.h"
#include "Sheep.h"
#include "SlimeBall.h"
#include "game/Game.h"

namespace
{
template <auto Item, int Count = 1>
bool has(const Game& game)
{
    return game.player.inventory.count(Item) >= Count;
}

template <class T>
bool around(const Game& game)
{
    return std::any_of(game.entities.begin(), game.entities.end(), [](const auto& entity) { return dynamic_cast<const T*>(entity.get()); });
}

constexpr Goal table[] = {
    {"Chop down a tree: gather 3 wood", has<Block::Wood, 3>},
    {"Press C and make stone bricks", has<Block::StoneBricks>},
    {"Press K and improve one of your skills", [](const Game& game) { return game.progress.level() > game.progress.points(); }},
    {"Get wool from a sheep", has<Block::Wool>},
    {"Make a bed, place it and press E on it", [](const Game& game) { return std::hypot(game.home.x - game.startPosition.x, game.home.z - game.startPosition.z) > 0.1f; }},
    {"Hit a slime to get slime balls", has<Thing::SlimeBall>},
    {"Throw a slime ball with the right mouse button", around<SlimeBall>},
    {"Go for a swim", [](const Game& game) { return game.player.inWater; }},
    {"Catch a fish", has<Thing::Fish>},
    {"Find coal in a cave or on a mountain", has<Thing::Coal>},
    {"Make a ladder and climb it", [](const Game& game) { return typeOf(game.world.get(cellAt(game.player.position))).climbable; }},
    {"Cross the water in a boat", [](const Game& game) { return game.player.vehicle != nullptr; }},
    {"Break tall grass until you find wheat", has<Thing::Wheat>},
    {"Hold wheat, so that a sheep follows you", [](const Game& game) { return std::any_of(game.entities.begin(), game.entities.end(), [](const auto& entity) { const auto* sheep = dynamic_cast<const Sheep*>(entity.get()); return sheep && sheep->following; }); }},
    {"Sow the wheat, and make bread out of the harvest", has<Thing::Bread>},
    {"Find a crystal in a cave, or win one from a shade at night", has<Block::Crystal>},
    {"Make jelly out of slime balls", has<Block::Jelly>},
    {"Place the jelly and jump onto it from high up", [](const Game& game) { return game.player.velocity.y > 9; }},
    {"Find the treasure below a ruin: there is a way down in the middle",
     [](const Game& game) { return game.player.target && game.world.get(game.player.target->cell) == Block::TreasureChest; }},
    {"Find gold, deep under the ground", has<Thing::GoldLump>},
    {"Light a firework at night", [](const Game& game) { return game.dayNight.dark() && around<Firework>(game); }},
    {"Climb a mountain, 80 blocks high", [](const Game& game) { return game.player.position.y >= 80 && game.player.onGround; }},
    {"Sail down from a mountain with a glider", [](const Game& game) { return game.player.gliding; }},
    {"Walk 1000 blocks away from where you started", [](const Game& game) { return length(game.player.position - game.startPosition) > 1000; }},
};
}

std::span<const Goal> goals() { return table; }
