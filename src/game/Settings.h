#pragma once
#include "content/Options.h"
#include "engine/Input.h"
#include <array>
#include <filesystem>
#include <string>

// The current value of every option. They are the same for all worlds, so they have their own file.
class Settings
{
public:
    Settings();

    float operator[](Option option) const { return values[std::size_t(option)]; }
    void set(Option option, float value); // kept within the limits of that option

    void choose(const Input& input); // on the pause screen: up and down choose, left and right change
    Option selectedOption() const { return Option(selected); }
    std::string describe(Option option) const; // its value in words

    void remember(std::filesystem::path file); // reads it if it exists, and stores every change there

private:
    void save() const;

    std::array<float, std::size_t(Option::Count)> values;
    int selected = 0;
    std::filesystem::path file; // empty = not stored
};
