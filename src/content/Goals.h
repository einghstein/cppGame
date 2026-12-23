#pragma once
#include <span>

class Game;

// Something to aim for. The game shows one after the other, in the order of the table in Goals.cpp.
// To add one, add a line there.
struct Goal
{
    const char* text;
    bool (*reached)(const Game&); // asked all the time while this is the current goal
};

std::span<const Goal> goals();
