#pragma once
#include "engine/Scene.h"

// Moves the sun and moon and decides the colours of the sky and sunlight.
class DayNight
{
public:
    void pass(float seconds);
    void draw(Scene& scene) const;

    float hour() const { return time * 24; }
    bool dark() const { return hour() < 5.5f || hour() > 19; }
    float secondsUntil(float hour) const;
    void setHour(float hour) { time = hour / 24; }

private:
    float time = 9.f / 24; // 0 = midnight, 0.5 = noon
};
