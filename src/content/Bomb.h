#pragma once
#include "game/Entity.h"

// Thrown by the player. After a moment it blows a hole into the ground, and the player gets what was there.
class Bomb : public Entity
{
public:
    explicit Bomb(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override; // goes off at once, also when another bomb does it

private:
    void explode(Game& game);

    float timeLeft;
};
