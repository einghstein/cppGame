#pragma once
#include "game/Chunk.h"
#include <optional>
#include <span>
#include <string>

// A building drawn as text: one string per row, one group of rows per floor, bottom floor first.
// The first row is the far (north) side. Letters stand for blocks, see `letter` in Blocks.cpp;
// '.' clears the spot to air and a space leaves it as it was.
struct Blueprint
{
    const char* name;
    std::vector<std::vector<std::string>> floors;
    std::vector<std::vector<std::string>> cellar = {}; // the same below the ground, again the lowest first

    int width() const { return int(floors[0][0].size()); }  // along x
    int depth() const { return int(floors[0].size()); }     // along z
    int height() const { return int(floors.size()); }
};

namespace Blueprints
{
extern const Blueprint Cabin, Watchtower, Ruin, LampPost;

// The ones found around the world. To add one, draw it in Blueprints.cpp and put it in the list there.
std::span<const Blueprint* const> scattered();

std::optional<Block> fromLetter(char letter); // nothing for a letter that no block has
void build(Chunk& chunk, const Blueprint& blueprint, Cell corner);
}
