#include "Inventory.h"

bool Inventory::add(Block block, int count)
{
    for (const bool wantEmptySlot : {false, true}) // first top up a slot that already has this block
        for (Item& item : slots)
            if (wantEmptySlot ? item.count == 0 : item.count > 0 && item.block == block)
            {
                item = {block, item.count + count};
                return true;
            }
    return false;
}

void Inventory::useSelected()
{
    if (slots[selected].count > 0)
        --slots[selected].count;
}
