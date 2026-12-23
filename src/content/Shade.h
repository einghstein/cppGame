#pragma once
#include "game/Entity.h"

// Comes at night, floats after the player and hurts them. It keeps away from light and is gone by
// morning. The example to copy for creatures that fly or are dangerous.
class Shade : public Entity
{
public:
    explicit Shade(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;
    void onHit(Game& game) override;

private:
    Vec3 whereTo(const Game& game) const;

    int hitsLeft;
    float wandering;        // the way it goes while the player is out of sight
    float presence = 0;     // 0 not there .. 1 fully there
    float climbing = 0;     // seconds it still rises to get over something
    float untilTouch = 0;   // seconds until it can hurt again
    float untilHit = 0;     // seconds until it can be hit again
    float untilWhisper = 1;
    float age = 0;
};
