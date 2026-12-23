#include "Inventory.h"

bool Inventory::add(Item item, int count)
{
    for (const bool wantEmptySlot : {false, true}) // first top up a slot that already has this item
        for (Stack& stack : slots)
            if (wantEmptySlot ? stack.count == 0 : stack.count > 0 && stack.item == item)
            {
                stack = {item, stack.count + count};
                return true;
            }
    return false;
}

void Inventory::useSelected()
{
    if (slots[selected].count > 0)
        --slots[selected].count;
}
