#include "Skills.h"
#include "Table.h"

namespace
{
constexpr SkillType table[] = {
    {.id = Skill::Health, .name = "Strong heart", .does = "You can take more", .usual = 10, .step = 2, .most = 5, .unit = " health"},
    {.id = Skill::Healing, .name = "Quick healing", .does = "Health comes back faster", .usual = 100, .step = 50, .most = 3, .unit = " %"},
    {.id = Skill::Speed, .name = "Swift feet", .does = "You walk, run and swim faster", .usual = 100, .step = 7, .most = 5, .unit = " %"},
    {.id = Skill::Jumping, .name = "Strong legs", .does = "You jump higher, in the end two blocks", .usual = 100, .step = 10, .most = 3, .unit = " %"},
    {.id = Skill::Landing, .name = "Soft landing", .does = "You can fall further unharmed", .usual = 4, .step = 2, .most = 3, .unit = " blocks"},
    {.id = Skill::Reach, .name = "Long arms", .does = "You reach further", .usual = 5, .step = 0.5f, .most = 4, .unit = " blocks"},
    {.id = Skill::Luck, .name = "Lucky hand", .does = "Ores and harvests sometimes give double", .usual = 0, .step = 10, .most = 5, .unit = " %"},
};
static_assert(describesEvery<Skill>(table), "every Skill needs exactly one entry in this table");
}

const SkillType& typeOf(Skill skill)
{
    return *std::find_if(std::begin(table), std::end(table), [&](const SkillType& type) { return type.id == skill; });
}

int Experience::neededFor(int level) { return 14 + 6 * level; }
