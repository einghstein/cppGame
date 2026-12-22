#pragma once
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <bitset>

using Key = sf::Keyboard::Scancode; // physical key positions, so layouts (cz, us...) don't matter
using Mouse = sf::Mouse::Button;

// A keyboard key or a mouse button - the game doesn't care which.
struct Button
{
    static constexpr int KeyCount = int(sf::Keyboard::ScancodeCount);
    static constexpr int Total = KeyCount + int(sf::Mouse::ButtonCount);
    int id;

    constexpr Button(Key key) : id(int(key)) {}
    constexpr Button(Mouse button) : id(KeyCount + int(button)) {}
};

// What the player is doing with the keyboard and mouse right now.
struct Input
{
    std::bitset<Button::Total> held, justPressed;
    float lookX = 0, lookY = 0; // mouse movement in pixels
    int wheel = 0;              // notches, positive = up

    bool down(Button b) const { return held[b.id]; }           // true for as long as it is held
    bool pressed(Button b) const { return justPressed[b.id]; } // true once per press

    // Each press and mouse movement must reach the game exactly once.
    void clearOneShots()
    {
        justPressed.reset();
        lookX = lookY = 0;
        wheel = 0;
    }
};
