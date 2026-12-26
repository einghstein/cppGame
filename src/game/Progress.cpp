#include "Progress.h"
#include "Game.h"
#include "content/Controls.h"
#include <numeric>
#include <sstream>

void Progress::update(Game& game)
{
    if (game.input.pressed(Controls::Skills))
    {
        open = !open;
        if (open)
        {
            game.crafting.close();
            game.map.close();
            game.chests.close();
        }
        game.sound(Sound::Click, game.player.position);
    }
    if (game.crafting.isOpen() || game.map.isOpen())
        open = false;
    if (!open)
        return;
    selected = std::clamp(selected - game.input.wheel, 0, int(Skill::Count) - 1);
    if (game.input.pressed(Controls::Break) && learn(selectedSkill()))
        game.sound(Sound::Craft, game.player.position);
}

void Progress::gain(Game& game, int amount)
{
    const int before = level();
    experience += amount;
    if (level() == before)
        return;
    game.sound(Sound::Reached, game.player.position);
    const std::string reached = "You reached level " + std::to_string(level());
    game.hud.say(points() > 0 ? reached + ". Press " + Controls::Skills.key + " to improve a skill." : reached + ".", 8);
}

bool Progress::learn(Skill skill)
{
    if (points() <= 0 || steps(skill) >= typeOf(skill).most)
        return false;
    ++learned[std::size_t(skill)];
    return true;
}

void Progress::restore(Skill skill, int steps) { learned[std::size_t(skill)] = std::clamp(steps, 0, typeOf(skill).most); }

std::string Progress::describe(Skill skill, int steps) const
{
    std::ostringstream text;
    text << valueAt(skill, steps) << typeOf(skill).unit;
    return text.str();
}

int Progress::level() const
{
    int level = 0;
    for (int left = experience; left >= Experience::neededFor(level + 1); ++level)
        left -= Experience::neededFor(level + 1);
    return level;
}

float Progress::towardsNext() const
{
    int left = experience;
    for (int i = 1; i <= level(); ++i)
        left -= Experience::neededFor(i);
    return float(left) / float(Experience::neededFor(level() + 1));
}

int Progress::points() const
{
    int open = 0; // steps that can still be learned
    for (int i = 0; i < int(Skill::Count); ++i)
        open += typeOf(Skill(i)).most - learned[std::size_t(i)];
    return std::clamp(level() - std::accumulate(learned.begin(), learned.end(), 0), 0, open);
}
