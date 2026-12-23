#pragma once
#include "game/Entity.h"

// A harmless blob that hops around. Hitting it turns it into slime balls.
// Also the example to copy for new creatures.
class Slime : public Entity
{
public:
    explicit Slime(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override;

private:
    bool safeAhead(const World& world) const;

    Vec3 color;
    float untilHop = 1;
    float squash = 0; // -1 flat .. 1 stretched
};
