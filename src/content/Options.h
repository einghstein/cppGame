#pragma once

// What the player can change in the pause screen. To add one: add its name here, describe it in the
// table in Options.cpp, and use `game.settings[Option::Yours]` where it matters.
enum class Option
{
    MouseSpeed, ViewAngle, Volume, Danger,
    Count
};

struct OptionType
{
    Option id;
    const char* name;
    float usual, low, high, step; // from 0 to 1 in steps of 1 = on or off
    const char* unit = "";
};

const OptionType& typeOf(Option option);
