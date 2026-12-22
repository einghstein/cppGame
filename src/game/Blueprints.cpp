#include "Blueprints.h"

namespace
{
Block fromLetter(char letter)
{
    switch (letter)
    {
    case 'S': return Block::Stone;
    case 'W': return Block::Wood;
    case 'P': return Block::Planks;
    case 'B': return Block::Bricks;
    case 'G': return Block::Glass;
    case 'L': return Block::Lamp;
    case 'M': return Block::Mirror;
    case 'C': return Block::Crystal;
    default: return Block::Air; // '.' = cleared to air, ' ' = left as it was
    }
}
}

const Blueprint Blueprints::Cabin{{
    {
        "SSSSSSSSS",
        "SPPPPPPPS",
        "SPPPPPPPS",
        "SPPPPPPPS",
        "SPPPPPPPS",
        "SPPPPPPPS",
        "SPPPPPPPS",
        "SSSSPSSSS",
    },
    {
        "WBBMMMBBW",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "WBBB.BBBW",
    },
    {
        "WBBMMMBBW",
        "B.......B",
        "G.......G",
        "G.......G",
        "G.......G",
        "G.......G",
        "B.......B",
        "WGGB.BGGW",
    },
    {
        "WBBBBBBBW",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "B.......B",
        "WBBBBBBBW",
    },
    {
        "PPPPPPPPP",
        "PWWWWWWWP",
        "PWWWWWWWP",
        "PWWWLWWWP",
        "PWWWWWWWP",
        "PWWWWWWWP",
        "PWWWWWWWP",
        "PPPPPPPPP",
    },
    {
        "         ",
        "PPPPPPPPP",
        "P       P",
        "P       P",
        "P       P",
        "P       P",
        "PPPPPPPPP",
        "         ",
    },
    {
        "         ",
        "         ",
        "PPPPPPPPP",
        "P       P",
        "P       P",
        "PPPPPPPPP",
        "         ",
        "         ",
    },
    {
        "         ",
        "         ",
        "         ",
        "PPPPPPPPP",
        "PPPPPPPPP",
        "         ",
        "         ",
        "         ",
    },
}};

const Blueprint Blueprints::LampPost{{{"S"}, {"W"}, {"W"}, {"L"}}};

const Blueprint Blueprints::Watchtower{{
    {"SSSSS", "SSSSS", "SSSSS", "SSSSS", "SSSSS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SS.SS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SS.SS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SSSSS"},
    {"SSGSS", "S...S", "G...G", "S...S", "SSGSS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SSSSS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SSSSS"},
    {"SSGSS", "S...S", "G...G", "S...S", "SSGSS"},
    {"SSSSS", "S...S", "S...S", "S...S", "SSSSS"},
    {"PPPPP", "PPPPP", "PPPPP", "PPPPP", "PPPPP"},
    {"W...W", ".....", "..L..", ".....", "W...W"},
    {"W...W", ".....", ".....", ".....", "W...W"},
    {"PPPPP", "PPPPP", "PPPPP", "PPPPP", "PPPPP"},
    {"     ", " PPP ", " PPP ", " PPP ", "     "},
}};

const Blueprint Blueprints::Ruin{{
    {"SS SSSS", "S SS SS", "SSS SSS", "SSSSS S", "S SSSSS", "SSSS SS", "SS SSSS"},
    {"S.S.S.S", ".......", "S.....S", "...C...", "S......", ".......", "S.S...S"},
    {"S.S.S.S", ".......", "S.....S", ".......", "S......", ".......", "S.....S"},
    {"S...S.S", ".......", "S......", ".......", ".......", ".......", "S......"},
    {"S...SSS", ".......", "S......", ".......", ".......", ".......", "......."},
}};

std::span<const Blueprint* const> Blueprints::scattered()
{
    static const Blueprint* const list[] = {&Cabin, &Cabin, &Watchtower, &Ruin, &Ruin, &LampPost};
    return list;
}

void Blueprints::build(Chunk& chunk, const Blueprint& blueprint, Cell corner)
{
    for (int y = 0; y < blueprint.height(); ++y)
        for (int z = 0; z < int(blueprint.floors[y].size()); ++z)
        {
            const std::string& row = blueprint.floors[y][z];
            for (int x = 0; x < int(row.size()); ++x)
                if (row[x] != ' ')
                    chunk.set(corner + Cell{x, y, z}, fromLetter(row[x]));
        }
}
