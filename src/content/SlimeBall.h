#pragma once
#include "game/Entity.h"

// Thrown by the player: bounces, comes to rest and lights up the surroundings for a while.
// Also the example to copy for anything else that flies.
class SlimeBall : public Entity
{
public:
    static constexpr Vec3 Color{0.25f, 0.95f, 0.35f};

    explicit SlimeBall(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

private:
    float timeLeft;
};
