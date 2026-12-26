#include "Shade.h"
#include "game/Game.h"

namespace
{
constexpr int HitsNeeded = 3;
constexpr float Speed = 3.6f, Agility = 9;          // slower than walking, so you can always get away
constexpr float Sight = 60, Reach = 1.2f, Damage = 1.5f;
constexpr float TouchPause = 4, KeepsBack = 4;      // after a touch it waits this long, this far away
constexpr float LightHurts = 6, LightFelt = 9;      // metres
}

Shade::Shade(Vec3 position) : Entity(position + Vec3{0, 1, 0}, 0.7f, 1.2f), hitsLeft(HitsNeeded), wandering(randomBetween(0, 2 * Pi))
{
    gravity = 0;
    leaveDistance = 110;
}

// Toward the player, or anywhere if they are too far away. Always away from light, and up when
// something is in the way.
Vec3 Shade::whereTo(const Game& game) const
{
    const Vec3 toPlayer = game.player.eyePosition() - bounds().center();
    Vec3 direction = length(toPlayer) < Sight ? normalize(toPlayer) : directionFrom(wandering, 0) * 0.6f;
    if (untilTouch > 0 && length(toPlayer) < KeepsBack)
        direction = -direction;
    if (climbing > 0)
        direction.y = 1;
    if (const auto light = game.lightNear(bounds().center(), LightFelt))
    {
        const Vec3 away = bounds().center() - *light;
        direction = mix(normalize(away), direction, smoothstep(LightHurts, LightFelt, length(away)));
    }
    return direction * Speed;
}

void Shade::update(Game& game, float dt)
{
    age += dt;
    climbing -= dt;
    untilTouch -= dt;
    untilHit -= dt;
    untilWhisper -= dt;
    presence = approach(presence, game.dayNight.dark() && game.settings[Option::Danger] > 0 ? 1 : 0, dt);
    if (presence <= 0)
        gone = true;

    const Vec3 change = whereTo(game) - velocity;
    velocity += normalize(change) * std::min(length(change), Agility * dt);
    const Vec3 before = velocity;
    applyPhysics(game.world, dt);
    if (velocity.x != before.x || velocity.z != before.z)
        climbing = 0.4f;

    const Vec3 toPlayer = game.player.eyePosition() - bounds().center();
    yaw = std::atan2(toPlayer.x, -toPlayer.z);
    if (untilWhisper <= 0)
    {
        game.sound(Sound::Whisper, position);
        untilWhisper = randomBetween(2.5f, 5);
        wandering += randomBetween(-1.5f, 1.5f);
    }
    if (untilTouch <= 0 && presence == 1 && length(toPlayer) < Reach)
    {
        const Vec3 push = normalize({toPlayer.x, 0, toPlayer.z});
        game.player.hurt(game, Damage, push * 6 + Vec3{0, 3, 0});
        velocity = push * -5;
        untilTouch = TouchPause;
    }
}

void Shade::onHit(Game& game)
{
    if (untilHit > 0)
        return;
    untilHit = 0.4f;
    velocity = game.player.lookDirection() * 9;
    if (--hitsLeft > 0)
        return game.sound(Sound::Squish, position);
    gone = true;
    game.sound(Sound::Vanish, position);
    game.give(Block::Crystal);
    game.progress.gain(game, Experience::Shade);
}

void Shade::draw(Scene& scene, float blend) const
{
    const Material dark{.color = {0.012f, 0.010f, 0.02f}, .grain = 0};
    const Material eyes{.color = {0.75f, 0.45f, 1.0f}, .glow = 1.5f};
    const Vec3 middle = drawPosition(blend) + Vec3{0, height * 0.55f + std::sin(age * 2) * 0.08f, 0};
    const float size = presence * (1 + 0.04f * std::sin(age * 5));
    scene.object();
    scene.ball(middle, Vec3{0.62f, 0.8f, 0.62f} * size, yaw, dark);
    for (int i = 1; i <= 3; ++i) // the tail
        scene.ball(middle + turned({std::sin(age * 3 - float(i)) * 0.07f * float(i), -0.24f * float(i), 0.09f * float(i)}), Vec3{1, 1, 1} * (size * (0.55f - 0.12f * float(i))), yaw, dark);
    for (const float side : {-1.f, 1.f})
        scene.ball(middle + turned(Vec3{side * 0.13f, 0.1f, -0.27f} * size), Vec3{0.1f, 0.14f, 0.06f} * size, yaw, eyes);
}
