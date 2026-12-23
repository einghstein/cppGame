#include "Crafting.h"
#include "Game.h"
#include "content/Controls.h"

void Crafting::update(Game& game, float dt)
{
    if (game.input.pressed(Controls::Craft))
    {
        open = !open;
        game.sound(Sound::Click, game.player.position);
    }
    if (!open)
        return;
    selected = std::clamp(selected - game.input.wheel, 0, int(recipes().size()) - 1);
    if (making(game.input, Controls::Break, dt))
        make(game, recipes()[std::size_t(selected)]);
}

bool Crafting::possible(const Inventory& inventory, const Recipe& recipe)
{
    return std::all_of(recipe.needs.begin(), recipe.needs.end(), [&](const Stack& need) { return inventory.count(need.item) >= need.count; });
}

void Crafting::make(Game& game, const Recipe& recipe)
{
    if (!possible(game.player.inventory, recipe))
        return;
    const Inventory before = game.player.inventory;
    for (const auto& [item, count] : recipe.needs)
        game.player.inventory.take(item, count);
    if (game.give(recipe.makes.item, recipe.makes.count))
        game.sound(Sound::Craft, game.player.position);
    else
        game.player.inventory = before;
}
