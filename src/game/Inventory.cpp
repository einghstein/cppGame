#include "Inventory.h"

bool Inventory::add(Item item, int count)
{
    for (const bool wantEmptySlot : {false, true}) // first top up a slot that already has this item
        for (int i = 0; i < SlotCount; ++i)
            if (Stack& stack = slots[std::size_t((rowStart() + i) % SlotCount)]; // starting with the row in use
                wantEmptySlot ? stack.count == 0 : stack.count > 0 && stack.item == item)
            {
                stack = {item, stack.count + count};
                return true;
            }
    return false;
}

int Inventory::count(Item item) const
{
    int total = 0;
    for (const Stack& stack : slots)
        total += stack.item == item ? stack.count : 0;
    return total;
}

void Inventory::take(Item item, int count)
{
    for (Stack& stack : slots)
        if (stack.item == item)
        {
            const int taken = std::min(stack.count, count);
            stack.count -= taken;
            count -= taken;
        }
}

void Inventory::move()
{
    if (moving >= 0)
        std::swap(slots[std::size_t(moving)], slots[std::size_t(selected)]);
    moving = moving < 0 && selectedItem() ? selected : -1;
}

void Inventory::useSelected()
{
    if (slots[selected].count > 0)
        --slots[selected].count;
}
