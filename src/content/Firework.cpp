#include "Firework.h"
#include "Sparks.h"
#include "game/Game.h"

namespace
{
constexpr float Size = 0.2f, Speed = 15, Wobble = 2.5f;
constexpr Vec3 Colors[] = {{1, 0.03f, 0.03f}, {1, 0.35f, 0.02f}, {0.05f, 0.9f, 0.08f}, {0.04f, 0.2f, 1}, {0.6f, 0.04f, 1}, {1, 0.7f, 0.35f}};
}

Firework::Firework(Vec3 position)
    : Entity(position, Size, Size * 2), color(Colors[int(randomBetween(0, float(std::size(Colors))))]), timeLeft(randomBetween(1.3f, 1.7f))
{
    gravity = 0;
    shines = true;
    velocity = {randomBetween(-Wobble, Wobble), Speed, randomBetween(-Wobble, Wobble)};
}

void Firework::update(Game& game, float dt)
{
    timeLeft -= dt;
    const float before = velocity.y;
    applyPhysics(game.world, dt);
    if (timeLeft > 0 && velocity.y >= before) // or it hit a ceiling
        return;
    gone = true;
    game.spawn<Sparks>(position, Sparks::Kind{.color = color, .count = 48, .speed = 14, .seconds = 2.2f, .light = 1200});
    game.sound(Sound::Bang, position);
}

void Firework::draw(Scene& scene, float blend) const
{
    const Vec3 middle = drawPosition(blend) + Vec3{0, Size, 0};
    scene.object();
    scene.box(middle, {Size, Size * 2, Size}, 0, {.color = color * 0.6f});
    scene.ball(middle - Vec3{0, Size * 1.6f, 0}, {0.16f, 0.4f, 0.16f}, 0, {.color = {1, 0.6f, 0.2f}, .glow = 4});
    scene.light(middle - Vec3{0, Size * 2.5f, 0}, {9, 5, 2}, 0.1f);
}
