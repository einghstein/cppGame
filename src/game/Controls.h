#pragma once
#include "engine/Input.h"

// Every control in the game. Add a line here, then ask `game.input.down(...)` or `.pressed(...)`.
// (Taken by the engine: Escape, F5 = reload shaders, F6/F7 = lower/raise resolution.)
namespace Controls
{
inline constexpr Button Forward = Key::W;
inline constexpr Button Back = Key::S;
inline constexpr Button Left = Key::A;
inline constexpr Button Right = Key::D;
inline constexpr Button Jump = Key::Space;
inline constexpr Button Sprint = Key::LShift;

inline constexpr Button Break = Mouse::Left;
inline constexpr Button Place = Mouse::Right;
inline constexpr Button Use = Key::E;
inline constexpr Button Torch = Key::F;
inline constexpr Button Respawn = Key::R;
inline constexpr Button SkipTime = Key::T;
inline constexpr Button DebugInfo = Key::F3;

inline constexpr float MouseSensitivity = 0.0022f; // radians per pixel

inline Button hotbarSlot(int slot) { return Key(int(Key::Num1) + slot); } // keys 1..9, 0
}
