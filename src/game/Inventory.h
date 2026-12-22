#pragma once
#include "Blocks.h"
#include <array>

struct Item
{
    Block block = Block::Air;
    int count = 0;
};

// Ten slots shown along the bottom of the screen.
class Inventory
{
public:
    static constexpr int SlotCount = 10;

    bool add(Block block, int count = 1); // false if there is no room
    Block selectedBlock() const { return slots[selected].count > 0 ? slots[selected].block : Block::Air; }
    void useSelected(); // removes one from the selected slot
    void put(int slot, Item item) { slots.at(std::size_t(slot)) = item; }
    void select(int slot) { selected = (slot % SlotCount + SlotCount) % SlotCount; }

    const std::array<Item, SlotCount>& items() const { return slots; }
    int selectedSlot() const { return selected; }

private:
    std::array<Item, SlotCount> slots;
    int selected = 0;
};
