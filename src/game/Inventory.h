#pragma once
#include "content/Items.h"
#include <array>

// Rows of ten slots. One row is in use, shown along the bottom of the screen, the others wait in the
// backpack.
class Inventory
{
public:
    static constexpr int RowLength = 10, Rows = 3, SlotCount = RowLength * Rows;

    bool add(Item item, int count = 1); // false if there is no room
    Item selectedItem() const { return slots[selected].count > 0 ? slots[selected].item : Item(); }
    int count(Item item) const;
    void take(Item item, int count); // from any slots; stops when there are no more
    void useSelected();              // removes one from the selected slot
    void put(int slot, Stack stack) { slots.at(std::size_t(slot)) = stack; }
    void select(int slot) { selected = (slot % SlotCount + SlotCount) % SlotCount; }
    void selectInRow(int place) { selected = rowStart() + (place % RowLength + RowLength) % RowLength; }
    void nextRow() { select(selected + RowLength); }
    void move(); // the first time marks the selected slot, the second time swaps it with the one selected then

    const std::array<Stack, SlotCount>& stacks() const { return slots; }
    int selectedSlot() const { return selected; }
    int slotToMove() const { return moving; } // -1 = none
    int rowStart() const { return selected / RowLength * RowLength; } // the first slot of the row in use

private:
    std::array<Stack, SlotCount> slots;
    int selected = 0, moving = -1;
};
