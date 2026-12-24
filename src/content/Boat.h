#pragma once
#include "game/Entity.h"

// Floats on water. The player gets in with Use and steers it by walking. Copy it for anything else to ride.
class Boat : public Entity
{
public:
    explicit Boat(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override; // back into the backpack
    void onUse(Game& game) override;

private:
    bool ridden(const Game& game) const;

    float age = 0, untilSplash = 0;
};
