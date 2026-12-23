#include "Bomb.h"
#include "Sparks.h"
#include "game/Game.h"

namespace
{
constexpr float Size = 0.32f, FuseSeconds = 3, Rolling = 3;
constexpr float HoleRadius = 2.9f, Ragged = 0.7f; // metres, and how uneven the edge is
constexpr float Danger = 7, Damage = 9, Push = 11; // felt this far away; the last two right next to it
}

Bomb::Bomb(Vec3 position) : Entity(position, Size, Size), timeLeft(FuseSeconds) {}

void Bomb::onHit(Game&) { timeLeft = std::min(timeLeft, 0.1f); }

void Bomb::update(Game& game, float dt)
{
    if (std::floor(timeLeft * 3) != std::floor((timeLeft - dt) * 3))
        game.sound(Sound::Click, position, 0.6f);
    timeLeft -= dt;
    const float slowdown = onGround ? std::exp(-Rolling * dt) : 1;
    velocity = {velocity.x * slowdown, velocity.y, velocity.z * slowdown};
    applyPhysics(game.world, dt);
    if (timeLeft <= 0)
        explode(game);
}

void Bomb::explode(Game& game)
{
    gone = true;
    const Vec3 middle = bounds().center();
    std::vector<Cell> hole;
    const Cell low = cellAt(middle - Vec3{HoleRadius, HoleRadius, HoleRadius}), high = cellAt(middle + Vec3{HoleRadius, HoleRadius, HoleRadius});
    for (int z = low.z; z <= high.z; ++z)
        for (int y = low.y; y <= high.y; ++y)
            for (int x = low.x; x <= high.x; ++x)
                if (const Cell cell{x, y, z}; typeOf(game.world.get(cell)).breakable && length(cell.center() - middle) < HoleRadius - randomBetween(0, Ragged))
                {
                    game.dig(cell);
                    hole.push_back(cell);
                }
    for (int i = 0; i < int(2 * HoleRadius) + 1; ++i) // water runs in, a block further each time
        for (const Cell cell : hole)
            game.world.remove(cell);

    for (std::size_t i = 0; i < game.entities.size(); ++i) // by index: being hit may create new ones
        if (Entity& other = *game.entities[i]; &other != this && &other != &game.player && other.touchable && length(other.bounds().center() - middle) < HoleRadius + 1)
            other.onHit(game);

    game.spawn<Sparks>(middle, Sparks::Kind{.color = {1, 0.45f, 0.1f}, .count = 24, .speed = 11, .seconds = 0.7f, .light = 90});
    game.sound(Sound::Bang, middle);

    const Vec3 toPlayer = game.player.bounds().center() - middle;
    if (const float strength = 1 - length(toPlayer) / Danger; strength > 0)
        game.player.hurt(game, Damage * strength, normalize(toPlayer) * (Push * strength));
}

void Bomb::draw(Scene& scene, float blend) const
{
    const bool lit = std::fmod(timeLeft * 3, 1.f) > 0.5f; // blinks along with the ticking
    const Vec3 middle = drawPosition(blend) + Vec3{0, Size / 2, 0};
    scene.object();
    scene.ball(middle, {Size, Size, Size}, 0, {.color = {0.05f, 0.05f, 0.06f}, .mirror = 0.05f});
    scene.ball(middle + Vec3{0, Size * 0.5f, 0}, {0.1f, 0.1f, 0.1f}, 0, {.color = {1, 0.25f, 0.05f}, .glow = lit ? 3.f : 0.f});
    if (lit)
        scene.light(middle + Vec3{0, Size, 0}, {3, 0.8f, 0.2f}, 0.05f);
}
