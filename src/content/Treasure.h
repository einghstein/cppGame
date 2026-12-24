#pragma once
#include "Items.h"
#include <vector>

// What can lie in a chest that nobody has opened yet. To add something: add a line in Treasure.cpp.
struct Find
{
    Item item;
    int least, most;
    float chance; // 0..1 that a chest has it
};

std::span<const Find> finds();
std::vector<Stack> randomTreasure();
