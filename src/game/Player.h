#pragma once
#include "Entity.h"
#include "Inventory.h"
#include "engine/Input.h"

class Player : public Entity
{
public:
    explicit Player(Vec3 position);

    void update(Game& game, float dt) override;
    void draw(Scene& scene, float blend) const override;

    Vec3 lookDirection() const { return directionFrom(yaw, pitch); }
    Vec3 eyePosition() const { return eye(position); }
    void respawnAt(Vec3 place);
    bool placeSelectedBlock(Game& game); // against the block being looked at; false if it doesn't fit there

    Inventory inventory;
    std::optional<World::Target> target; // the block being looked at
    float pitch = 0;
    bool torchOn = false;

private:
    void look(const Input& input);
    void move(const Input& input, float dt);
    void useHands(Game& game, float dt);
    void hit(Game& game);
    Vec3 eye(Vec3 feet) const;

    float sinceGround = 0;  // seconds since we last stood on something
    float handCooldown = 0; // seconds until holding a mouse button acts again
    float discardCooldown = 0;
    float walked = 0;       // metres walked, drives the legs and head bob
    float bob = 0;          // 0 standing .. 1 walking
    float stepLag = 0;      // how far the view still has to rise after walking up a block
};
