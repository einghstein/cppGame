#pragma once
#include "game/Entity.h"

// Swims around and darts away when the player comes close. Catch one by hitting it.
// The example to copy for creatures that live in water.
class Fish : public Entity
{
public:
    explicit Fish(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override;

private:
    void swim(Game& game, float dt);

    Vec3 color;
    float turning = 0, rising = 0; // where it is heading
    float untilChange = 0;         // seconds
    float wiggle = 0;
};
