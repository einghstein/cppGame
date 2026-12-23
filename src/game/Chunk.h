#pragma once
#include "content/Blocks.h"

// A 16 x 16 block wide column of the world, from bedrock to sky. Land is made one chunk at a time.
// Positions are world positions; writing outside the chunk does nothing, so trees and buildings
// that cross a border are simply drawn in full into every chunk they touch.
struct Chunk
{
    static constexpr int Size = 16, Height = 128;

    Cell corner; // lowest x and z, y = 0
    std::vector<Block> blocks = std::vector<Block>(std::size_t(Size) * Height * Size, Block::Air);

    bool contains(Cell c) const
    {
        const Cell local = c - corner;
        return local.x >= 0 && local.y >= 0 && local.z >= 0 && local.x < Size && local.y < Height && local.z < Size;
    }
    Block get(Cell c) const { return contains(c) ? blocks[index(c)] : Block::Air; }
    void set(Cell c, Block block)
    {
        if (contains(c))
            blocks[index(c)] = block;
    }

private:
    std::size_t index(Cell c) const
    {
        const Cell local = c - corner;
        return std::size_t(local.x + Size * (local.y + Height * local.z));
    }
};
