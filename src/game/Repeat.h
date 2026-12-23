#pragma once
#include "engine/Input.h"

// Acts at once when a button is pressed, then again and again while it is held.
struct Repeat
{
    float first, later; // seconds until the second time, and between all the times after that
    float wait = 0;

    // Ask once per tick.
    bool operator()(const Input& input, Button button, float dt)
    {
        wait -= dt;
        const bool pressed = input.pressed(button);
        if (!pressed && (!input.down(button) || wait > 0))
            return false;
        wait = pressed ? first : later;
        return true;
    }
};
