#include "Settings.h"
#include "content/Controls.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

Settings::Settings()
{
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = typeOf(Option(i)).usual;
}

void Settings::set(Option option, float value)
{
    if (const OptionType& type = typeOf(option); std::isfinite(value))
        values[std::size_t(option)] = std::clamp(value, type.low, type.high);
}

void Settings::choose(const Input& input)
{
    const int count = int(Option::Count);
    selected = (selected + input.pressed(Controls::MenuDown) - input.pressed(Controls::MenuUp) + count) % count;
    if (const int change = input.pressed(Controls::MenuMore) - input.pressed(Controls::MenuLess))
    {
        const Option option = selectedOption();
        set(option, (*this)[option] + float(change) * typeOf(option).step);
        save();
    }
}

std::string Settings::describe(Option option) const
{
    const OptionType& type = typeOf(option);
    const float value = (*this)[option];
    if (type.low == 0 && type.high == 1 && type.step == 1)
        return value > 0 ? "on" : "off";
    return std::to_string(int(std::lround(value))) + type.unit;
}

void Settings::remember(std::filesystem::path place)
{
    file = std::move(place);
    std::ifstream in(file);
    std::string name;
    for (float value; in >> value >> std::quoted(name);) // names that no longer exist are skipped
        for (std::size_t i = 0; i < values.size(); ++i)
            if (name == typeOf(Option(i)).name)
                set(Option(i), value);
}

void Settings::save() const
{
    if (file.empty())
        return;
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    std::ofstream out(file);
    for (std::size_t i = 0; i < values.size(); ++i)
        out << values[i] << ' ' << std::quoted(typeOf(Option(i)).name) << '\n';
}
