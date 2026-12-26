#pragma once
#include "content/Skills.h"
#include <array>
#include <string>

class Game;

// Experience, levels, and the skills chosen for them. While the list of skills is open, the wheel
// and the mouse buttons belong to it instead of the player's hands.
class Progress
{
public:
    void update(Game& game);
    void gain(Game& game, int amount);
    bool learn(Skill skill); // costs a point; false if there is none, or nothing more to learn

    float operator[](Skill skill) const { return valueAt(skill, steps(skill)); } // what it is worth now
    int steps(Skill skill) const { return learned[std::size_t(skill)]; }
    std::string describe(Skill skill, int steps) const; // "12 health"

    int level() const;
    float towardsNext() const; // 0..1
    int points() const;        // levels not used for a skill yet

    int experience = 0; // everything ever gained
    void restore(Skill skill, int steps);

    bool isOpen() const { return open; }
    Skill selectedSkill() const { return Skill(selected); }

private:
    static float valueAt(Skill skill, int steps) { return typeOf(skill).usual + typeOf(skill).step * float(steps); }

    std::array<int, std::size_t(Skill::Count)> learned{};
    bool open = false;
    int selected = 0;
};
