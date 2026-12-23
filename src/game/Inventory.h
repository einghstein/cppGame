#pragma once
#include "content/Items.h"
#include <array>

// Ten slots shown along the bottom of the screen.
class Inventory
{
public:
    static constexpr int SlotCount = 10;

    bool add(Item item, int count = 1); // false if there is no room
    Item selectedItem() const { return slots[selected].count > 0 ? slots[selected].item : Item(); }
    int count(Item item) const;
    void take(Item item, int count); // from any slots; stops when there are no more
    void useSelected();              // removes one from the selected slot
    void put(int slot, Stack stack) { slots.at(std::size_t(slot)) = stack; }
    void select(int slot) { selected = (slot % SlotCount + SlotCount) % SlotCount; }

    const std::array<Stack, SlotCount>& stacks() const { return slots; }
    int selectedSlot() const { return selected; }

private:
    std::array<Stack, SlotCount> slots;
    int selected = 0;
};
