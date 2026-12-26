#include "Sheep.h"
#include "game/Game.h"

namespace
{
constexpr float WalkSpeed = 1.3f, RunSpeed = 5;
constexpr float WoolGrowsIn = 240, ScaredFor = 4; // seconds
constexpr float SeesWheat = 14, CloseEnough = 2.2f, FollowSpeed = 3; // metres, metres, metres a second
}

Sheep::Sheep(Vec3 position) : Entity(position, 0.8f, 1.1f)
{
    yaw = randomBetween(-Pi, Pi);
    stepHeight = 1;
    leaveDistance = 110;
}

void Sheep::update(Game& game, float dt)
{
    untilWool = approach(untilWool, 0, dt);
    scared = approach(scared, 0, dt);
    untilChange -= dt;
    if (untilChange <= 0)
    {
        walking = !walking;
        untilChange = randomBetween(2, 7);
        if (walking)
            yaw += randomBetween(-1.5f, 1.5f);
        if (randomBetween(0, 1) < 0.15f)
            game.sound(Sound::Baa, position, 0.6f);
    }

    const Vec3 toPlayer = game.player.position - position;
    const float distance = std::hypot(toPlayer.x, toPlayer.z);
    following = scared <= 0 && distance < SeesWheat && game.player.inventory.selectedItem() == Thing::Wheat;
    if (following)
        yaw = std::atan2(toPlayer.x, -toPlayer.z);
    const float speed = scared > 0 ? RunSpeed : following ? (distance > CloseEnough ? FollowSpeed : 0) : walking ? WalkSpeed : 0;
    if (speed > 0 && onGround && !safeAhead(game.world, 1))
    {
        if (following)
            velocity = {0, velocity.y, 0};
        else
            yaw += 3 * dt; // turn until there is a way
    }
    else if (onGround || inWater)
    {
        const Vec3 wish = directionFrom(yaw, 0) * speed;
        velocity.x = approach(velocity.x, wish.x, 20 * dt);
        velocity.z = approach(velocity.z, wish.z, 20 * dt);
    }
    if (inWater)
        velocity.y = approach(velocity.y, 2, 20 * dt);

    const Vec3 before = velocity;
    applyPhysics(game.world, dt);
    if (velocity.x != before.x || velocity.z != before.z) // ran into something
        yaw += randomBetween(1, 2);
    if (onGround)
        walked += std::hypot(velocity.x, velocity.z) * dt;
}

void Sheep::onHit(Game& game)
{
    if (untilWool <= 0 && game.give(Block::Wool, 2))
    {
        untilWool = WoolGrowsIn;
        game.progress.gain(game, Experience::Wool);
    }
    scared = ScaredFor;
    const Vec3 away = position - game.player.position;
    yaw = std::atan2(away.x, -away.z);
    game.sound(Sound::Baa, position);
}

void Sheep::draw(Scene& scene, float blend) const
{
    const Material wool{.color = {0.80f, 0.77f, 0.70f}, .grain = 0.3f}, skin{.color = {0.55f, 0.38f, 0.32f}}, dark{.color = {0.07f, 0.06f, 0.06f}};
    const Vec3 feet = drawPosition(blend);
    const float stride = std::sin(walked * 4) * 0.12f;
    const bool woolly = untilWool <= 0;
    scene.object();
    for (const float side : {-1.f, 1.f})
        for (const float end : {-1.f, 1.f})
            scene.box(feet + turned({side * 0.18f, 0.2f, end * 0.28f + side * end * stride}), {0.13f, 0.4f, 0.13f}, yaw, dark);
    scene.box(feet + turned({0, 0.68f, 0.05f}), woolly ? Vec3{0.66f, 0.62f, 0.95f} : Vec3{0.44f, 0.44f, 0.82f}, yaw, woolly ? wool : skin);
    scene.box(feet + turned({0, 0.95f, -0.56f}), {0.32f, 0.36f, 0.36f}, yaw, dark);
    if (woolly)
        scene.box(feet + turned({0, 1.1f, -0.48f}), {0.36f, 0.14f, 0.3f}, yaw, wool);
}
