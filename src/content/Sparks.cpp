#include "Sparks.h"
#include "game/Game.h"

namespace
{
constexpr float Size = 0.3f, Fall = 5, Drag = 1.6f;
}

Sparks::Sparks(Vec3 place, const Kind& kind) : Entity(place, Size, Size), kind(kind), timeLeft(kind.seconds)
{
    touchable = false;
    shines = true;
    for (int i = 0; i < kind.count; ++i)
        sparks.push_back({place, place, directionFrom(randomBetween(0, 2 * Pi), std::asin(randomBetween(-1, 1))) * kind.speed * randomBetween(0.6f, 1)});
}

void Sparks::update(Game& game, float dt)
{
    timeLeft -= dt;
    if (timeLeft <= 0)
        gone = true;
    for (Spark& spark : sparks)
    {
        spark.before = spark.position;
        spark.velocity = spark.velocity * (1 - Drag * dt) - Vec3{0, Fall * dt, 0};
        const Vec3 next = spark.position + spark.velocity * dt;
        if (game.world.solid(cellAt(next)))
            spark.velocity = {};
        else
            spark.position = next;
    }
}

void Sparks::draw(Scene& scene, float blend) const
{
    const float left = timeLeft / kind.seconds, size = Size * std::min(1.f, left * 2);
    scene.object();
    for (const Spark& spark : sparks)
        scene.ball(mix(spark.before, spark.position, blend), {size, size, size}, 0, {.color = kind.color, .glow = 0.35f + left * left});
    scene.light(position, kind.color * (kind.light * left * left), 1);
}
