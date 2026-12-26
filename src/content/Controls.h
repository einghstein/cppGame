#pragma once
#include "engine/Input.h"

// Every control in the game. To add one: add it here and to the list below, then ask
// `game.input.down(Controls::Yours)` or `.pressed(...)` wherever something should happen.
// (Taken by the engine: Escape, F5 = reload shaders, F6, F7, F8 and F11.)
struct Control
{
    Button button;
    const char *key, *does; // for the list on the pause screen
    constexpr operator Button() const { return button; }
};

namespace Controls
{
inline constexpr Control Forward{Key::W, "W", "walk"};
inline constexpr Control Left{Key::A, "A", "left"};
inline constexpr Control Back{Key::S, "S", "back"};
inline constexpr Control Right{Key::D, "D", "right"};
inline constexpr Control Jump{Key::Space, "Space", "jump, swim or climb up"};
inline constexpr Control Sprint{Key::LShift, "Shift", "run"};

inline constexpr Control Break{Mouse::Left, "Left click", "break a block, hit a creature"};
inline constexpr Control Place{Mouse::Right, "Right click", "place a block, use what you hold"};
inline constexpr Control Use{Key::E, "E", "use a door, lamp, bed, chest or boat"};
inline constexpr Control Backpack{Key::Tab, "Tab", "next row of your backpack"};
inline constexpr Control Move{Key::G, "G", "move what you hold, G again puts it down"};
inline constexpr Control Discard{Key::Q, "Q", "throw away what you hold, hold for more"};

inline constexpr Control Craft{Key::C, "C", "make things"};
inline constexpr Control Skills{Key::K, "K", "improve your skills"};
inline constexpr Control Map{Key::M, "M", "map"};
inline constexpr Control Torch{Key::F, "F", "torch"};
inline constexpr Control Respawn{Key::R, "R", "back home"};
inline constexpr Control SkipTime{Key::T, "T", "hold to skip time"};
inline constexpr Control DebugInfo{Key::F3, "F3", "show details"};

inline constexpr Control all[] = {
    Forward, Left, Back, Right, Jump, Sprint, Break, Place, Use, Backpack, Move, Discard, Craft, Skills, Map, Torch, Respawn, SkipTime, DebugInfo,
};

// On the pause screen
inline constexpr Button MenuUp = Key::Up, MenuDown = Key::Down, MenuLess = Key::Left, MenuMore = Key::Right;

inline Button hotbarSlot(int place) { return Key(int(Key::Num1) + place); } // keys 1..9, 0

inline constexpr float MouseSensitivity = 0.0022f; // radians per pixel, at 100 %
}
