#pragma once

// What the player can get better at, one step for every level reached. To add one: add its name
// here, describe it in the table in Skills.cpp, and use `game.progress[Skill::Yours]` where it matters.
enum class Skill
{
    Health, Healing, Speed, Jumping, Landing, Reach, Luck,
    Count
};

struct SkillType
{
    Skill id;
    const char *name, *does;
    float usual, step; // its value at the beginning, and what each step adds
    int most;          // steps
    const char* unit;
};

const SkillType& typeOf(Skill skill);

// Experience for things that are not blocks. For blocks see `experience` in Blocks.cpp.
namespace Experience
{
inline constexpr int Goal = 20, Treasure = 25, Shade = 15, Fish = 3, Slime = 2, Wool = 2;
int neededFor(int level); // to get there from the level before
}
