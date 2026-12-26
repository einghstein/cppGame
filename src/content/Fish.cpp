#include "Fish.h"
#include "game/Game.h"

namespace
{
constexpr float Speed = 1.1f, DartSpeed = 3.5f, Agility = 6;
constexpr float ShyWithin = 2.5f; // metres
}

Fish::Fish(Vec3 position) : Entity(position, 0.35f, 0.25f), color(randomBetween(0, 1) < 0.5f ? Vec3{0.85f, 0.32f, 0.06f} : Vec3{0.35f, 0.45f, 0.55f})
{
    yaw = randomBetween(-Pi, Pi);
    leaveDistance = 80;
}

void Fish::update(Game& game, float dt)
{
    if (inWater)
        swim(game, dt);
    else if (onGround) // on land it can only hop
        velocity = directionFrom(randomBetween(-Pi, Pi), 0) * 1.5f + Vec3{0, 3, 0};
    gravity = inWater ? 0 : 1;
    applyPhysics(game.world, dt);
}

void Fish::swim(Game& game, float dt)
{
    untilChange -= dt;
    if (untilChange <= 0)
    {
        turning = randomBetween(-1, 1);
        rising = randomBetween(-0.4f, 0.4f);
        untilChange = randomBetween(1, 4);
    }
    const Vec3 middle = bounds().center(), fromPlayer = middle - game.player.eyePosition();
    const bool shy = length(fromPlayer) < ShyWithin;
    if (shy)
        yaw = std::atan2(fromPlayer.x, -fromPlayer.z);
    else if (!game.world.liquid(cellAt(middle + directionFrom(yaw, 0) * 0.7f)))
        yaw += 5 * dt; // turn until there is water ahead
    else
        yaw += turning * dt;
    const bool nearSurface = !game.world.liquid(cellAt(middle + Vec3{0, 0.35f, 0}));

    const float speed = shy ? DartSpeed : Speed;
    const Vec3 change = directionFrom(yaw, 0) * speed + Vec3{0, nearSurface ? std::min(rising, -0.2f) : rising, 0} - velocity;
    velocity += normalize(change) * std::min(length(change), Agility * dt);
    wiggle += speed * 8 * dt;
}

void Fish::onHit(Game& game)
{
    if (!game.give(Thing::Fish))
        return;
    gone = true;
    game.progress.gain(game, Experience::Fish);
    game.sound(Sound::Squish, position);
}

void Fish::draw(Scene& scene, float blend) const
{
    const Material scales{.color = color, .mirror = 0.08f};
    const Vec3 middle = drawPosition(blend) + Vec3{0, height / 2, 0};
    scene.object();
    scene.ball(middle, {0.14f, 0.24f, 0.5f}, yaw, scales);
    scene.box(middle + turned({std::sin(wiggle) * 0.06f, 0, 0.3f}), {0.03f, 0.2f, 0.16f}, yaw + std::sin(wiggle) * 0.5f, scales);
}
