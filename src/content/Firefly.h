#pragma once
#include "game/Entity.h"

// A little light that floats over the grass at night.
class Firefly : public Entity
{
public:
    explicit Firefly(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

private:
    float age;
    float presence = 0; // 0 not there .. 1 fully there
};
