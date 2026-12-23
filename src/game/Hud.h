#pragma once
#include "engine/Scene.h"

class Game;

// Everything drawn on top of the 3D view.
class Hud
{
public:
    void update(const Game& game, float dt);
    void draw(Scene& scene, const Game& game) const;
    void say(std::string text, float seconds = 2); // a short message in the corner

private:
    float hintTime = 14; // seconds the controls stay on screen
    bool showDetails = false;
    std::string message;
    float messageTime = 0;
};
