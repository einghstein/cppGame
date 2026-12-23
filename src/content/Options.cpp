#include "Options.h"
#include "Table.h"

namespace
{
constexpr OptionType table[] = {
    {.id = Option::MouseSpeed, .name = "Mouse speed", .usual = 100, .low = 10, .high = 400, .step = 10, .unit = " %"},
    {.id = Option::ViewAngle, .name = "View angle", .usual = 75, .low = 50, .high = 110, .step = 5, .unit = " degrees"},
    {.id = Option::Volume, .name = "Volume", .usual = 100, .low = 0, .high = 100, .step = 10, .unit = " %"},
    {.id = Option::Danger, .name = "Shades at night", .usual = 1, .low = 0, .high = 1, .step = 1},
};
static_assert(describesEvery<Option>(table), "every Option needs exactly one entry in this table");
}

const OptionType& typeOf(Option option)
{
    return *std::find_if(std::begin(table), std::end(table), [&](const OptionType& type) { return type.id == option; });
}
