#pragma once
#include "engine/Scene.h"
#include <cstdint>

// To add a sound: add its name here and describe it in the table in Sounds.cpp. There are no sound
// files, the engine makes the sounds from their description. Play one with game.sound(Sound::Yours, place).
enum class Sound : std::uint8_t
{
    Stone, Soft, Wood, Glass,                 // what blocks are made of, see `sound` in Blocks.cpp
    Squish, Splash, Throw, Click, Craft, Hurt, Whisper, Vanish, Reached, Door, Eat, Baa, Bang, Whistle,
    Bird, Cricket, Wind, Drip, Rain,                // heard around you, see Biomes.cpp
    Count
};

struct SoundType
{
    Sound id;
    Tone tone;
};

const Tone& toneOf(Sound sound);
