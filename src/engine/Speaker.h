#pragma once
#include "Scene.h"
#include <SFML/Audio.hpp>
#include <list>
#include <optional>
#include <random>

// Plays what the scene says can be heard. There are no sound files: every sound is calculated once
// from its Tone.
class Speaker
{
public:
    void play(const Scene& scene); // once per frame
    void toggle() { on = !on; }

private:
    bool on = true;
    std::vector<sf::SoundBuffer> buffers; // one for each of Scene::tones
    std::list<sf::Sound> playing;
    std::optional<sf::Sound> keepsOpen; // never played: opening the sound device takes long enough to see
    std::minstd_rand random{std::random_device{}()};
};
