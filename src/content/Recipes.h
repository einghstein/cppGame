#pragma once
#include "Blocks.h"
#include <span>
#include <vector>

// Something the player can make. To add one, add a line to the table in Recipes.cpp.
struct Recipe
{
    Stack makes;
    std::vector<Stack> needs;
};

std::span<const Recipe> recipes();
