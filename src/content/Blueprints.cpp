#include "Blueprints.h"

const Blueprint Blueprints::Cabin{"Cabin", {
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

const Blueprint Blueprints::LampPost{"Lamp post", {{"S"}, {"W"}, {"W"}, {"L"}}};

const Blueprint Blueprints::Watchtower{"Watchtower", {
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

const Blueprint Blueprints::Ruin{"Ruin", {
    {"SS SSSS", "S SS SS", "SSS SSS", "SSSSS S", "S SSSSS", "SSSS SS", "SS SSSS"},
    {"S.S.S.S", ".......", "S.....S", "...C...", "S......", ".......", "S.S...S"},
    {"S.S.S.S", ".......", "S.....S", ".......", "S......", ".......", "S.....S"},
    {"S...S.S", ".......", "S......", ".......", ".......", ".......", "S......"},
    {"S...SSS", ".......", "S......", ".......", ".......", ".......", "......."},
}};

std::span<const Blueprint* const> Blueprints::scattered()
{
    // List one more than once to make it more common.
    static const Blueprint* const list[] = {&Cabin, &Cabin, &Watchtower, &Ruin, &Ruin, &LampPost};
    return list;
}

std::optional<Block> Blueprints::fromLetter(char letter)
{
    if (letter == '.')
        return Block::Air;
    for (int id = 0; id < int(Block::Count); ++id)
        if (letter != 0 && typeOf(Block(id)).letter == letter)
            return Block(id);
    return std::nullopt;
}

void Blueprints::build(Chunk& chunk, const Blueprint& blueprint, Cell corner)
{
    for (int y = 0; y < blueprint.height(); ++y)
        for (int z = 0; z < int(blueprint.floors[y].size()); ++z)
        {
            const std::string& row = blueprint.floors[y][z];
            for (int x = 0; x < int(row.size()); ++x)
                if (const auto block = fromLetter(row[x]))
                    chunk.set(corner + Cell{x, y, z}, *block);
        }
}
