#pragma once
#include "Inventory.h"
#include <map>
#include <optional>

class Game;

// What lies in the chests of this world, and the one that is open. Each has a slot for every slot of the
// row in use: a click swaps what you hold with what lies above it.
class Chests
{
public:
    using Slots = std::array<Stack, Inventory::RowLength>;

    void update(Game& game);
    void open(Cell chest) { current = chest; }
    void close() { current.reset(); }
    const std::optional<Cell>& opened() const { return current; }

    Slots contentOf(Cell chest) const; // all empty if nothing was ever put in
    void fill(Cell chest, const Slots& slots);
    bool empty(Cell chest) const { return !contents.contains(chest); }

    std::map<Cell, Slots> contents; // only of chests that are not empty

private:
    std::optional<Cell> current;
};
