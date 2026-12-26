#include "Chests.h"
#include "Game.h"
#include "content/Controls.h"

namespace
{
constexpr float Slack = 1; // metres further away than one can reach
}

void Chests::update(Game& game)
{
    if (!current)
        return;
    if (game.crafting.isOpen() || game.map.isOpen() || game.world.get(*current) != Block::Chest || length(current->center() - game.player.eyePosition()) > game.progress[Skill::Reach] + Slack)
        return close();
    if (!game.input.pressed(Controls::Break) && !game.input.pressed(Controls::Place))
        return;

    Slots slots = contentOf(*current);
    Inventory& inventory = game.player.inventory;
    const int slot = inventory.selectedSlot();
    Stack held = inventory.stacks()[std::size_t(slot)];
    Stack& stored = slots[std::size_t(slot - inventory.rowStart())];
    if (held.count > 0 && stored.count > 0 && held.item == stored.item)
    {
        stored.count += held.count; // the same thing: all of it goes into the chest
        held = {};
    }
    else
        std::swap(held, stored);
    inventory.put(slot, held);
    fill(*current, slots);
    game.sound(Sound::Wood, current->center(), 0.6f);
}

Chests::Slots Chests::contentOf(Cell chest) const
{
    const auto found = contents.find(chest);
    return found == contents.end() ? Slots{} : found->second;
}

void Chests::fill(Cell chest, const Slots& slots)
{
    if (std::all_of(slots.begin(), slots.end(), [](const Stack& stack) { return stack.count == 0; }))
        contents.erase(chest);
    else
        contents[chest] = slots;
}
