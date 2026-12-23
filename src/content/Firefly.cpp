#include "Firefly.h"
#include "game/Game.h"

namespace
{
constexpr float Speed = 0.9f, Agility = 2;
constexpr float Lowest = 0.6f, Highest = 2.5f; // above the ground, in metres
constexpr Vec3 Yellow{0.85f, 1.0f, 0.25f};
}

Firefly::Firefly(Vec3 position) : Entity(position + Vec3{0, 1, 0}, 0.1f, 0.1f), age(randomBetween(0, 100))
{
    gravity = 0;
    touchable = false;
    leaveDistance = 45;
}

void Firefly::update(Game& game, float dt)
{
    age += dt;
    presence = approach(presence, game.dayNight.dark() ? 1 : 0, 0.5f * dt);
    if (presence <= 0)
        gone = true;

    yaw += std::sin(age * 0.7f) * 1.5f * dt;
    const float above = position.y - float(game.world.groundHeight(int(std::floor(position.x)), int(std::floor(position.z))));
    const float climb = above < Lowest ? 1 : above > Highest ? -1 : std::sin(age * 1.3f) * 0.5f;
    const Vec3 change = (directionFrom(yaw, 0) + Vec3{0, climb, 0}) * Speed - velocity;
    velocity += normalize(change) * std::min(length(change), Agility * dt);
    applyPhysics(game.world, dt);
}

void Firefly::draw(Scene& scene, float blend) const
{
    const float glow = presence * smoothstep(-0.8f, 0.3f, std::sin(age * 1.9f)); // blinks slowly
    const Vec3 middle = drawPosition(blend) + Vec3{0, height / 2, 0};
    scene.object();
    scene.ball(middle, {0.09f, 0.09f, 0.09f}, yaw, {.color = Yellow, .glow = 0.05f + 5 * glow});
    if (glow > 0)
        scene.light(middle, Yellow * (2.5f * glow), 0.05f);
}
