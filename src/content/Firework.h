#pragma once
#include "game/Entity.h"

// A rocket that rises and bursts into sparks of a random colour.
class Firework : public Entity
{
public:
    explicit Firework(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

private:
    Vec3 color;
    float timeLeft;
};
