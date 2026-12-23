#pragma once
#include "game/Entity.h"
#include <array>

// The bits that fly around for a moment when a block breaks.
class Crumbs : public Entity
{
public:
    Crumbs(Cell cell, const Material& look);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

private:
    struct Crumb { Vec3 position, before, velocity; };
    std::array<Crumb, 6> crumbs;
    Material look;
    float timeLeft;
};
