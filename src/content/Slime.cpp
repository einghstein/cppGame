#include "Slime.h"
#include "game/Game.h"

namespace
{
constexpr float HopUp = 7.5f, HopForward = 3;
}

Slime::Slime(Vec3 position) : Entity(position, 0.8f, 0.7f), color(randomBetween(0, 1) < 0.5f ? Vec3{0.12f, 0.55f, 0.16f} : Vec3{0.65f, 0.16f, 0.5f})
{
    untilHop = randomBetween(0, 3);
    leaveDistance = 110;
}

void Slime::update(Game& game, float dt)
{
    untilHop -= dt;
    if (inWater)
        velocity.y = approach(velocity.y, 2, 20 * dt);
    else if (onGround)
    {
        velocity.x = velocity.z = 0;
        if (untilHop <= 0)
        {
            yaw += randomBetween(-0.9f, 0.9f);
            if (safeAhead(game.world))
                velocity = directionFrom(yaw, 0) * HopForward + Vec3{0, HopUp, 0};
            else
                yaw += Pi * 0.6f; // turn away and look again next time
            untilHop = randomBetween(0.7f, 2.8f);
        }
    }
    const bool wasOnGround = onGround;
    applyPhysics(game.world, dt);

    if (onGround && !wasOnGround)
    {
        squash = -1;
        game.sound(Sound::Squish, position, 0.25f);
    }
    squash = approach(squash, onGround ? 0 : std::clamp(std::abs(velocity.y) / HopUp, 0.f, 1.f), 5 * dt);
}

void Slime::onHit(Game& game)
{
    if (!game.give(Thing::SlimeBall, 3))
        return;
    gone = true;
    game.sound(Sound::Squish, position);
}

// Would the next hop land on dry ground that isn't far below?
bool Slime::safeAhead(const World& world) const
{
    const Cell landing = cellAt(position + directionFrom(yaw, 0) * 1.8f);
    for (int drop = 1; drop >= -3; --drop)
    {
        const Cell below = landing + Cell{0, drop, 0};
        if (world.liquid(below))
            return false;
        if (world.solid(below))
            return true;
    }
    return false;
}

void Slime::draw(Scene& scene, float blend) const
{
    const Vec3 feet = drawPosition(blend);
    const float tall = height * (1 + 0.3f * squash), wide = width * (1 - 0.2f * squash);
    scene.object();
    scene.ball(feet + Vec3{0, tall * 0.48f, 0}, {wide, tall, wide}, yaw, {.color = color, .mirror = 0.06f});
    for (const float side : {-1.f, 1.f})
        scene.ball(feet + turned({side * 0.16f, tall * 0.62f, -wide * 0.4f}), {0.13f, 0.17f, 0.1f}, yaw, {.color = {0.02f, 0.02f, 0.03f}, .mirror = 0.1f});
}
