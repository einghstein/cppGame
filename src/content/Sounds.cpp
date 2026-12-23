#include "Sounds.h"
#include "Table.h"

namespace
{
constexpr SoundType table[] = {
    {Sound::Stone, {.seconds = 0.11f, .from = 1100, .to = 500, .noise = 0.85f, .volume = 0.5f}},
    {Sound::Soft, {.seconds = 0.13f, .from = 420, .to = 200, .noise = 1, .volume = 0.6f}},
    {Sound::Wood, {.seconds = 0.12f, .from = 230, .to = 150, .noise = 0.4f, .volume = 0.6f}},
    {Sound::Glass, {.seconds = 0.25f, .from = 2500, .to = 2200, .noise = 0.2f, .volume = 0.3f}},
    {Sound::Squish, {.seconds = 0.17f, .from = 170, .to = 420, .noise = 0.3f, .volume = 0.5f}},
    {Sound::Splash, {.seconds = 0.5f, .from = 1300, .to = 350, .noise = 1, .volume = 0.5f}},
    {Sound::Throw, {.seconds = 0.2f, .from = 350, .to = 900, .noise = 0.9f, .volume = 0.4f}},
    {Sound::Click, {.seconds = 0.05f, .from = 1500, .to = 1000, .noise = 0.3f, .volume = 0.3f}},
    {Sound::Craft, {.seconds = 0.2f, .from = 440, .to = 880, .volume = 0.3f}},
    {Sound::Hurt, {.seconds = 0.3f, .from = 330, .to = 110, .noise = 0.25f, .volume = 0.6f}},
    {Sound::Whisper, {.seconds = 1.2f, .from = 260, .to = 520, .noise = 0.95f, .volume = 0.7f, .swell = 0.25f}},
    {Sound::Vanish, {.seconds = 0.9f, .from = 700, .to = 60, .noise = 0.5f, .volume = 0.6f}},
    {Sound::Reached, {.seconds = 0.16f, .from = 520, .to = 1040, .volume = 0.35f, .times = 3}},
    {Sound::Door, {.seconds = 0.22f, .from = 140, .to = 260, .noise = 0.35f, .volume = 0.6f, .swell = 0.05f}},
    {Sound::Eat, {.seconds = 0.11f, .from = 900, .to = 350, .noise = 0.85f, .volume = 0.5f, .times = 3}},
    {Sound::Baa, {.seconds = 0.09f, .from = 460, .to = 400, .noise = 0.2f, .volume = 0.4f, .swell = 0.02f, .times = 6}},
    {Sound::Bang, {.seconds = 1.1f, .from = 700, .to = 60, .noise = 1, .volume = 1}},
    {Sound::Whistle, {.seconds = 1.3f, .from = 600, .to = 2300, .noise = 0.35f, .volume = 0.3f, .swell = 0.1f}},
    {Sound::Bird, {.seconds = 0.13f, .from = 2300, .to = 3300, .volume = 0.3f, .times = 3}},
    {Sound::Cricket, {.seconds = 0.045f, .from = 4300, .to = 4100, .noise = 0.1f, .volume = 0.2f, .times = 9}},
    {Sound::Wind, {.seconds = 3, .from = 260, .to = 420, .noise = 1, .volume = 0.9f, .swell = 1.2f}},
    {Sound::Rain, {.seconds = 1.8f, .from = 3200, .to = 2600, .noise = 1, .volume = 0.4f, .swell = 0.5f}},
    {Sound::Drip, {.seconds = 0.12f, .from = 900, .to = 1500, .volume = 0.35f}},
};
static_assert(describesEvery<Sound>(table), "every Sound needs exactly one entry in this table");
}

const Tone& toneOf(Sound sound)
{
    return std::find_if(std::begin(table), std::end(table), [&](const SoundType& type) { return type.id == sound; })->tone;
}
