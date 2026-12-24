#include "Boat.h"
#include "game/Game.h"

namespace
{
constexpr float Width = 1.4f, Height = 0.5f, HeightWithRider = 1.6f;
constexpr float Draught = 0.12f;             // how deep it lies in the water
constexpr float Speed = 9, Grip = 7;         // on water
constexpr float LandSpeed = 0.8f, LandGrip = 20;
constexpr float Seat = -0.3f;                // where the rider's feet are, so that they seem to sit
}

Boat::Boat(Vec3 position) : Entity(position, Width, Height) {}

bool Boat::ridden(const Game& game) const { return game.player.vehicle == this; }

void Boat::update(Game& game, float dt)
{
    const bool rider = ridden(game);
    height = rider ? HeightWithRider : Height;
    age += dt;

    Cell surface = cellAt(position);
    const bool afloat = game.world.liquid(surface);
    while (game.world.liquid(surface + Cell{0, 1, 0}))
        surface.y += 1;
    gravity = afloat ? 0 : 1;
    if (afloat)
    {
        const float wanted = float(surface.y) + 1 - Draught + 0.03f * std::sin(age * 2);
        velocity.y = approach(velocity.y, std::clamp((wanted - position.y) * 8, -4.f, 4.f), 40 * dt);
    }

    const Vec3 wish = rider ? game.player.wishedDirection(game.input) * (afloat ? Speed : LandSpeed) : Vec3{};
    const Vec3 change = wish - Vec3{velocity.x, 0, velocity.z};
    velocity += normalize(change) * std::min(length(change), (afloat ? Grip : LandGrip) * dt);
    applyPhysics(game.world, dt);

    const float speed = std::hypot(velocity.x, velocity.z);
    if (rider && speed > 0.5f) // the front follows the way it moves
        yaw += std::remainder(std::atan2(velocity.x, -velocity.z) - yaw, 2 * Pi) * std::min(1.f, 4 * dt);
    untilSplash -= speed * dt;
    if (afloat && untilSplash <= 0)
    {
        game.sound(Sound::Splash, position, 0.12f);
        untilSplash = 5; // metres
    }
    if (rider)
    {
        game.player.position = position + Vec3{0, Seat, 0};
        game.player.velocity = velocity;
    }
}

void Boat::onUse(Game& game)
{
    height = HeightWithRider;
    if (game.world.overlapsSolid(bounds()))
        return game.hud.say("There is no room to sit here.");
    game.player.vehicle = this;
    game.sound(Sound::Wood, position);
    game.hud.say("Steer by walking. E or Space: get out", 5);
}

void Boat::onHit(Game& game)
{
    if (ridden(game) || !game.give(Thing::Boat))
        return;
    gone = true;
    game.sound(Sound::Wood, position);
}

void Boat::draw(Scene& scene, float blend) const
{
    const Vec3 middle = drawPosition(blend);
    const Material wood{.color = {0.36f, 0.20f, 0.09f}}, light{.color = {0.50f, 0.31f, 0.15f}};
    scene.object();
    scene.box(middle + turned({0, 0.16f, 0}), {1.0f, 0.1f, 2.0f}, yaw, light);
    for (const float side : {-1.f, 1.f})
    {
        scene.box(middle + turned({side * 0.55f, 0.24f, 0}), {0.1f, 0.42f, 2.1f}, yaw, wood);
        scene.box(middle + turned({0, 0.24f, side * 1.05f}), {1.0f, 0.42f, 0.1f}, yaw, wood);
    }
    scene.box(middle + turned({0, 0.3f, 0.35f}), {1.0f, 0.06f, 0.3f}, yaw, wood);
}
