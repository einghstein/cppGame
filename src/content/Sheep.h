#pragma once
#include "game/Entity.h"

// Walks around and stands about. Hitting it gives wool and scares it away; the wool grows back.
// Follows whoever holds wheat.
// The example to copy for creatures that walk on legs.
class Sheep : public Entity
{
public:
    explicit Sheep(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override;

    bool following = false; // the player, who holds wheat

private:
    bool walking = false;
    float untilChange = 0; // seconds until it starts or stops walking
    float untilWool = 0;   // seconds; 0 = it has wool
    float scared = 0;      // seconds
    float walked = 0;      // metres, moves the legs
};
