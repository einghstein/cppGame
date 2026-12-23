#pragma once
#include "Blocks.h"
#include <span>

// What hides in the stone. To add an ore: add a line to the table in Ores.cpp.
struct Ore
{
    Block block;
    int veins;           // how many in each 16 x 16 piece of land
    int size;            // blocks in a vein
    int lowest, highest; // y of the middle of a vein. The sea is at 40
};

std::span<const Ore> ores();
