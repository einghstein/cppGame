#pragma once
#include "Chunk.h"
#include <span>
#include <string>

// A building drawn as text: one string per row, one group of rows per floor, bottom floor first.
// The first row is the far (north) side. Letters are explained in Blueprints.cpp.
struct Blueprint
{
    std::vector<std::vector<std::string>> floors;

    int width() const { return int(floors[0][0].size()); }  // along x
    int depth() const { return int(floors[0].size()); }     // along z
    int height() const { return int(floors.size()); }
};

namespace Blueprints
{
extern const Blueprint Cabin, Watchtower, Ruin, LampPost;

// The ones found around the world. List one more than once to make it more common.
std::span<const Blueprint* const> scattered();

void build(Chunk& chunk, const Blueprint& blueprint, Cell corner);
}
