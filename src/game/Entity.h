#pragma once
#include "World.h"

class Game;
struct CreatureKind;

// Anything in the world that is not a block. To add one: derive from Entity, write update() and
// draw(), and create it with game.spawn<YourThing>(position). Slime, Sheep, Fish and Shade are examples.
// To let it appear by itself around the player, add it to the table in content/Creatures.cpp.
class Entity
{
public:
    Entity(Vec3 position, float width, float height) : position(position), previousPosition(position), width(width), height(height) {}
    virtual ~Entity() = default;

    virtual void update(Game& game, float dt) = 0;
    virtual void draw(Scene& scene, float blend) const = 0;
    virtual void onHit(Game&) {} // the player hit it with the Break button
    virtual void onUse(Game&) {} // the player pressed Use on it

    Box bounds() const;

    Vec3 position; // the middle of its feet
    Vec3 previousPosition;
    Vec3 velocity;
    float width, height;
    float yaw = 0;
    bool onGround = false;
    bool inWater = false;
    bool gone = false;         // set to true to remove it from the game
    bool touchable = true;     // false for decoration: can't be hit and is never in the way
    bool shines = false;       // creatures of the dark keep away from it
    float leaveDistance = 0;   // removed when the player is this far away; 0 = never
    const CreatureKind* kind = nullptr; // set for creatures that appeared by themselves

protected:
    // Gravity, water and collisions. Call this once per update, after changing velocity.
    void applyPhysics(const World& world, float dt);

    // Is there dry ground this far ahead, neither a wall nor a deep drop? For creatures that walk or hop.
    bool safeAhead(const World& world, float distance) const;

    float gravity = 1;        // 0 = floats, for things that fly
    float stepHeight = 0;     // how high it can walk up without jumping
    float steppedUp = 0;      // how far it was lifted by a step during the last applyPhysics
    float landed = 0;         // how fast it hit the ground during the last applyPhysics, 0 if it didn't

    // For drawing: position between the last two ticks, and offsets that turn with the entity
    // (x = to its right, y = up, z = behind it).
    Vec3 drawPosition(float blend) const { return mix(previousPosition, position, blend); }
    Vec3 turned(Vec3 offset) const;

private:
    bool slide(const World& world, int axis, float distance);
    void walk(const World& world, float dt, bool canStep);
};
