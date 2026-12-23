#pragma once
#include "engine/Scene.h"

class Game;

Color toScreen(Vec3 light); // from the colours of blocks to those of the screen

// Everything drawn on top of the 3D view.
class Hud
{
public:
    void update(const Game& game, float dt);
    void draw(Scene& scene, const Game& game) const;
    void blink() { eyesClosed = 1; } // everything is black for a moment
    void say(std::string text, float seconds = 2); // a short message on the left

private:
    float hintTime = 14; // seconds the controls stay on screen
    float eyesClosed = 0; // 1 = completely, 0 = open
    float goalTime = 40; // seconds the current goal stays on screen
    int shownGoal = 0;
    bool showDetails = false;
    struct Message { std::string text; float timeLeft; };
    std::vector<Message> messages; // newest last
};
