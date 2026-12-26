#pragma once
#include "Entity.h"
#include "Inventory.h"
#include "Repeat.h"
#include "content/Skills.h"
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
    void hurt(Game& game, float amount, Vec3 push = {}); // the push is added to the velocity
    Vec3 wishedDirection(const Input& input) const; // where the walking keys point, level
    bool placeSelectedBlock(Game& game); // against the block being looked at; false if it doesn't fit there

    Inventory inventory;
    std::optional<World::Target> target; // the block being looked at
    Entity* vehicle = nullptr;           // what we sit in. It moves us along
    bool gliding = false;
    float pitch = 0;
    bool torchOn = false;
    float health = typeOf(Skill::Health).usual;
    float sinceHurt = 100; // seconds

private:
    void look(const Game& game);
    void move(const Game& game, bool onLadder, float dt);
    void feelGround(Game& game, float dt);
    void useHands(Game& game, float dt);
    void hit(Game& game);
    void use(Game& game);
    Entity* entityAhead(const Game& game) const; // that we look at, unless a block is in front of it
    Vec3 eye(Vec3 feet) const;
    void drawHand(Scene& scene, Vec3 eyes) const;
    void drawGlider(Scene& scene, Vec3 feet) const;

    float sinceGround = 0;  // seconds since we last stood on something
    Repeat breaking{0.22f, 0.22f}, placing{0.22f, 0.22f}, discarding{0.4f, 0.03f};
    float walked = 0;       // metres walked, drives the legs and head bob
    float bob = 0;          // 0 standing .. 1 walking
    float swing = 0;        // 1 when the hand starts to hit or place something, then back to 0
    float stepLag = 0;      // how far the view still has to rise after walking up a block
};
