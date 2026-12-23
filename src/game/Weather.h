#pragma once
#include "engine/Scene.h"

class Game;

// Decides when it rains. What falls depends on the landscape, see Biomes.cpp.
class Weather
{
public:
    void pass(float seconds);          // time goes by, perhaps a whole night at once
    void update(Game& game, float dt); // what the player sees and hears of it
    void draw(Scene& scene) const;     // changes the sky DayNight has drawn

    bool wet() const { return raining; }
    float untilChange() const { return timeLeft; }
    void set(bool wet, float seconds) { raining = wet; timeLeft = seconds; }

private:
    bool raining = false;
    float timeLeft = 400;     // seconds until it starts or stops
    float rain = 0, snow = 0; // how much falls right here, 0..1
    float untilSound = 0;     // seconds
};
