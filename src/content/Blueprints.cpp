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
    {"SS SSSS", "S SS SS", "SSS SSS", "SSSHS S", "S SSSSS", "SSSS SS", "SS SSSS"}, // the way down is below the crystal
    {"S.S.S.S", ".......", "S.....S", "...C...", "S......", ".......", "S.S...S"},
    {"S.S.S.S", ".......", "S.....S", ".......", "S......", ".......", "S.....S"},
    {"S...S.S", ".......", "S......", ".......", ".......", ".......", "S......"},
    {"S...SSS", ".......", "S......", ".......", ".......", ".......", "......."},
}, {
    {"KKKKKKK", "KKKKKKK", "KKKKKKK", "KKKKKKK", "KKKKKKK", "KKKKKKK", "KKKKKKK"},
    {"KKKKKKK", "KC...CK", "K.....K", "K..H..K", "K.....K", "K..T..K", "KKKKKKK"},
    {"KKKKKKK", "K.....K", "K.....K", "K..H..K", "K.....K", "K.....K", "KKKKKKK"},
    {"KKKKKKK", "K.....K", "K.....K", "K..H..K", "K.....K", "K.....K", "KKKKKKK"},
    {"KKKKKKK", "KKKKKKK", "KKKKKKK", "KKKHKKK", "KKKKKKK", "KKKKKKK", "KKKKKKK"},
    {"       ", "       ", "   K   ", "  KHK  ", "   K   ", "       ", "       "},
    {"       ", "       ", "   K   ", "  KHK  ", "   K   ", "       ", "       "},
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
    const auto draw = [&](const auto& floors, int lowest)
    {
        for (int y = 0; y < int(floors.size()); ++y)
            for (int z = 0; z < int(floors[y].size()); ++z)
                for (int x = 0; x < int(floors[y][z].size()); ++x)
                    if (const auto block = fromLetter(floors[y][z][x]))
                        chunk.set(corner + Cell{x, lowest + y, z}, *block);
    };
    draw(blueprint.cellar, -int(blueprint.cellar.size()));
    draw(blueprint.floors, 0);
}
