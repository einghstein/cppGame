#pragma once
#include "Input.h"
#include "Scene.h"

// What the engine needs from a game.
class AppGame
{
public:
    static constexpr float TickSeconds = 1.f / 120.f;

    virtual ~AppGame() = default;
    virtual void tick(const Input& input) = 0;           // advance the world by TickSeconds
    virtual void whilePaused(const Input&) {}            // instead of tick; only key presses arrive
    virtual void draw(Scene& scene, float blend) = 0;    // blend 0..1 = how far we are between the last two ticks
};

// Opens the window and runs the game until the window is closed or the program is asked to stop.
int runApp(AppGame& game, const char* title, const char* executablePath);
