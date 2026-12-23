#include "SlimeBall.h"
#include "game/Game.h"

namespace
{
constexpr float Size = 0.25f;
constexpr float GlowSeconds = 90, FadeSeconds = 5;
constexpr float Bounce = 0.55f;  // share of the speed that is left after hitting something
constexpr float Rolling = 2.5f;  // how quickly it stops on the ground
constexpr float TooSlow = 1.5f;  // hits softer than this don't bounce
}

SlimeBall::SlimeBall(Vec3 position) : Entity(position, Size, Size), timeLeft(GlowSeconds)
{
    leaveDistance = 150;
    shines = true;
}

void SlimeBall::update(Game& game, float dt)
{
    timeLeft -= dt;
    if (timeLeft <= 0)
        gone = true;

    const float slowdown = onGround ? std::exp(-Rolling * dt) : 1;
    velocity = {velocity.x * slowdown, velocity.y, velocity.z * slowdown};
    const Vec3 before = velocity;
    applyPhysics(game.world, dt);
    for (int axis = 0; axis < 3; ++axis) // physics stops what hits something; send it back instead
        if (velocity[axis] == 0 && std::abs(before[axis]) > TooSlow)
        {
            velocity[axis] = -before[axis] * Bounce;
            game.sound(Sound::Squish, position, std::abs(before[axis]) / 20);
        }
}

void SlimeBall::draw(Scene& scene, float blend) const
{
    const float glow = std::min(timeLeft / FadeSeconds, 1.f);
    const Vec3 middle = drawPosition(blend) + Vec3{0, Size / 2, 0};
    scene.object();
    scene.ball(middle, {Size, Size, Size}, 0, {.color = Color, .glow = 0.5f * glow});
    scene.light(middle, Color * (3 * glow), Size / 2);
}
