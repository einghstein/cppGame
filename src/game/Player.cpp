#include "Player.h"
#include "Game.h"
#include "content/Controls.h"
#include "content/Crumbs.h"

namespace
{
constexpr float Width = 0.6f, Height = 1.8f, EyeHeight = 1.62f;
constexpr float WalkSpeed = 4.6f, SprintSpeed = 7.5f, SwimSpeed = 3.2f, ClimbSpeed = 3.5f;
constexpr float GroundGrip = 55, AirGrip = 14, WaterGrip = 16, LadderGrip = 90, GlideGrip = 40; // how quickly speed changes
constexpr float GlideSpeed = 10, GlideFall = 2.2f;
constexpr float GlideFrom = 1.05f;    // the glider opens at this many times the speed of a jump, so after falling further than that
constexpr float JumpSpeed = 8.4f;     // enough to clear one block, not two
constexpr float JumpGrace = 0.1f;     // you can still jump this long after walking off an edge
constexpr float SafeLanding = 7.75f;  // speed of landing unharmed, times the root of how many blocks one can fall
constexpr float LandingDamage = 0.6f; // for each m/s above that
constexpr float HurtPause = 0.7f;     // nothing can hurt you again this soon
constexpr float RecoverAfter = 6, RecoverSpeed = 0.4f; // seconds, health per second
constexpr float StepLength = 1.65f;    // metres
}

Player::Player(Vec3 position) : Entity(position, Width, Height)
{
    stepHeight = 1;
    for (const auto& [item, count] : startingItems())
        inventory.add(item, count);
}

void Player::respawnAt(Vec3 place)
{
    position = previousPosition = place;
    velocity = {};
    vehicle = nullptr;
}

void Player::update(Game& game, float dt)
{
    const bool wasInWater = inWater;
    look(game);
    if (vehicle)
    {
        onGround = inWater = gliding = false;
        landed = steppedUp = 0;
    }
    else
    {
        const bool onLadder = typeOf(game.world.get(cellAt(position))).climbable || typeOf(game.world.get(cellAt(bounds().center()))).climbable;
        move(game, onLadder, dt);
        applyPhysics(game.world, dt);
    }
    if (inWater && !wasInWater && velocity.y < -3)
        game.sound(Sound::Splash, position, -velocity.y / 15);

    sinceHurt += dt;
    if (sinceHurt > RecoverAfter)
        health = approach(health, game.progress[Skill::Health], RecoverSpeed * game.progress[Skill::Healing] / 100 * dt);
    feelGround(game, dt);
    useHands(game, dt);
}

// Footsteps, hard landings, and everything that only makes walking feel right.
void Player::feelGround(Game& game, float dt)
{
    const float speed = std::hypot(velocity.x, velocity.z), walkedBefore = walked;
    sinceGround = onGround ? 0 : sinceGround + dt;
    walked += onGround ? speed * dt : 0;
    bob = approach(bob, onGround ? std::min(speed / WalkSpeed, 1.3f) : 0, 6 * dt);
    stepLag = (stepLag + steppedUp) * std::exp(-14 * dt);

    const Sound ground = typeOf(game.world.get(cellAt(position - Vec3{0, 0.5f, 0}))).sound;
    if (landed > 3)
        game.sound(ground, position, landed / 20);
    else if (std::floor(walked / StepLength) != std::floor(walkedBefore / StepLength))
        game.sound(ground, position, 0.25f);
    if (const float safe = SafeLanding * std::sqrt(game.progress[Skill::Landing]); landed > safe && !inWater)
        hurt(game, (landed - safe) * LandingDamage);
}

void Player::hurt(Game& game, float amount, Vec3 push)
{
    if (sinceHurt < HurtPause)
        return;
    sinceHurt = 0;
    health -= amount;
    velocity += push;
    game.sound(Sound::Hurt, position);
    if (health <= 0)
        game.faint();
}

void Player::look(const Game& game)
{
    const float speed = Controls::MouseSensitivity * game.settings[Option::MouseSpeed] / 100;
    yaw = std::remainder(yaw + game.input.lookX * speed, 2 * Pi);
    pitch = std::clamp(pitch - game.input.lookY * speed, -1.55f, 1.55f);
}

Vec3 Player::wishedDirection(const Input& input) const
{
    Vec3 wish;
    if (input.down(Controls::Forward)) wish += directionFrom(yaw, 0);
    if (input.down(Controls::Back)) wish -= directionFrom(yaw, 0);
    if (input.down(Controls::Right)) wish += directionFrom(yaw + Pi / 2, 0);
    if (input.down(Controls::Left)) wish -= directionFrom(yaw + Pi / 2, 0);
    return normalize(wish);
}

void Player::move(const Game& game, bool onLadder, float dt)
{
    const Input& input = game.input;
    const float swift = game.progress[Skill::Speed] / 100, jumpSpeed = JumpSpeed * game.progress[Skill::Jumping] / 100;
    gliding = typeOf(inventory.selectedItem()).glides && !onGround && !inWater && !onLadder && (gliding || velocity.y < -GlideFrom * jumpSpeed);
    const float topSpeed = inWater ? SwimSpeed * swift : gliding ? GlideSpeed : (input.down(Controls::Sprint) ? SprintSpeed : WalkSpeed) * swift;
    const float grip = inWater ? WaterGrip : onGround ? GroundGrip : AirGrip;
    const Vec3 change = wishedDirection(input) * topSpeed - Vec3{velocity.x, 0, velocity.z};
    velocity += normalize(change) * std::min(length(change), grip * dt);

    gravity = onLadder || gliding ? 0 : 1;
    if (gliding)
        velocity.y = approach(velocity.y, -GlideFall, GlideGrip * dt);
    if (onLadder) // up with Jump, or wherever we look while walking. Otherwise we hold on
    {
        const float up = input.down(Controls::Jump) ? 1 : input.down(Controls::Forward) ? std::sin(pitch) : 0;
        velocity.y = approach(velocity.y, up * ClimbSpeed, LadderGrip * dt);
    }
    else if (input.down(Controls::Jump))
    {
        if (inWater)
            velocity.y = approach(velocity.y, SwimSpeed, 30 * dt);
        else if (sinceGround < JumpGrace && velocity.y <= 0)
        {
            velocity.y = jumpSpeed;
            sinceGround = JumpGrace;
        }
    }
}

void Player::useHands(Game& game, float dt)
{
    const Input& input = game.input;
    for (int place = 0; place < Inventory::RowLength; ++place)
        if (input.pressed(Controls::hotbarSlot(place)))
            inventory.selectInRow(place);
    if (input.pressed(Controls::Backpack))
        inventory.nextRow();
    if (input.pressed(Controls::Move))
    {
        inventory.move();
        game.sound(Sound::Click, position);
    }
    if (input.pressed(Controls::Torch))
    {
        torchOn = !torchOn;
        game.sound(Sound::Click, position);
    }
    if (!game.crafting.isOpen() && !game.progress.isOpen())
        inventory.selectInRow(inventory.selectedSlot() - inventory.rowStart() - input.wheel);
    if (game.crafting.isOpen() || game.map.isOpen() || game.progress.isOpen() || game.chests.opened())
    {
        if (input.pressed(Controls::Use))
            game.chests.close();
        return target.reset();
    }
    if (discarding(input, Controls::Discard, dt))
        inventory.useSelected();

    target = game.world.raycast(eyePosition(), lookDirection(), game.progress[Skill::Reach], true);

    swing = approach(swing, 0, 5 * dt);
    if (breaking(input, Controls::Break, dt))
    {
        swing = 1;
        hit(game);
    }
    else if (placing(input, Controls::Place, dt))
    {
        if (const Item held = inventory.selectedItem(); held && typeOf(held).onUse && typeOf(held).onUse(game))
        {
            swing = 1;
            inventory.useSelected();
        }
    }
    else if (input.pressed(Controls::Use) || (vehicle && input.pressed(Controls::Jump)))
        use(game);
}

void Player::use(Game& game)
{
    constexpr float GetUp = 0.5f, HopOut = 5;
    if (vehicle)
    {
        vehicle = nullptr;
        position.y += GetUp;
        velocity.y = HopOut;
    }
    else if (Entity* entity = entityAhead(game))
        entity->onUse(game);
    else if (target)
        if (const auto onUse = typeOf(game.world.get(target->cell)).onUse)
            onUse(game, target->cell);
}

Entity* Player::entityAhead(const Game& game) const
{
    Entity* closest = nullptr;
    float distance = target ? target->distance : game.progress[Skill::Reach];
    for (const auto& entity : game.entities)
        if (const float away = entity->bounds().hitBy(eyePosition(), lookDirection()); entity->touchable && entity.get() != this && entity.get() != vehicle && away < distance)
        {
            closest = entity.get();
            distance = away;
        }
    return closest;
}

// Hits the creature in front of us, or breaks the block if there is none.
void Player::hit(Game& game)
{
    if (Entity* entity = entityAhead(game))
        return entity->onHit(game);
    if (!target)
        return;
    const BlockType& type = typeOf(game.world.get(target->cell));
    if (!game.dig(target->cell))
        return;
    game.sound(type.sound, target->cell.center());
    game.spawn<Crumbs>(target->cell, type.look);
}

bool Player::placeSelectedBlock(Game& game)
{
    if (!target)
        return false;
    const Cell place = typeOf(game.world.get(target->cell)).plant ? target->cell : target->cell + target->normal;
    const Block block = inventory.selectedItem().block(), there = game.world.get(place);
    if (there == block || (typeOf(block).plant && !game.world.solid(place - Cell{0, 1, 0})))
        return false;
    if (typeOf(there).solid || (typeOf(there).breakable && !typeOf(there).plant) || place.y >= World::Height - 2) // there must be room to stand on top
        return false;
    for (const auto& entity : game.entities)
        if (typeOf(block).solid && entity->touchable && entity->bounds().overlaps(place))
            return false;
    if (typeOf(there).plant)
        game.dig(place);
    game.world.set(place, block);
    if (game.world.get(place) != block)
        return false;
    game.sound(typeOf(block).sound, place.center(), 0.7f);
    return true;
}

Vec3 Player::eye(Vec3 feet) const
{
    const float sway = std::sin(walked * Pi / StepLength) * bob * 0.02f, lift = std::abs(std::cos(walked * Pi / StepLength)) * bob * 0.05f;
    return feet + turned({sway, EyeHeight + lift - stepLag, 0});
}

// What the player holds, at the right edge of the view.
void Player::drawHand(Scene& scene, Vec3 eyes) const
{
    const Item held = inventory.selectedItem();
    if (!held || gliding)
        return;
    const Vec3 right = directionFrom(yaw + Pi / 2, 0), ahead = lookDirection(), up = cross(right, ahead);
    const float push = std::sin(swing * Pi) * 0.15f, sway = std::sin(walked * Pi / StepLength) * bob * 0.012f;
    const Vec3 place = eyes + right * (0.4f + sway - push * 0.6f) - up * (0.29f - push * 0.3f) + ahead * (0.5f + push);
    const float size = held.isBlock() ? 0.15f : 0.11f;
    Material look = held.isBlock() ? typeOf(held.block()).look : Material{.color = typeOf(held).color};
    look.clear = 0;
    if (torchOn) // it is right next to it and would look burnt out
        look.color *= 0.3f;
    look.glow = std::max(look.glow, 0.05f); // so that it can be seen anywhere, and throws no shadow
    scene.object();
    if (held.isBlock())
        scene.box(place, {size, size, size}, yaw + 0.5f, look);
    else
        scene.ball(place, {size, size, size}, yaw, look);
}

void Player::drawGlider(Scene& scene, Vec3 feet) const
{
    const Material cloth{.color = typeOf(inventory.selectedItem()).color}, wood{.color = {0.36f, 0.20f, 0.09f}};
    scene.object();
    scene.box(feet + turned({0, 2.3f, -0.35f}), {2.8f, 0.05f, 1.1f}, yaw, cloth);
    scene.box(feet + turned({0, 2.24f, -0.35f}), {0.07f, 0.07f, 1.3f}, yaw, wood);
    for (const float side : {-1.f, 1.f})
        scene.box(feet + turned({side * 0.32f, 1.98f, -0.45f}), {0.025f, 0.55f, 0.025f}, yaw, wood);
}

void Player::draw(Scene& scene, float blend) const
{
    const Vec3 feet = drawPosition(blend);
    scene.camera = {eye(feet), yaw, pitch};
    if (target)
        scene.highlight = target->cell;

    // Our own body: not visible from inside, but it casts a shadow and shows up in mirrors.
    const Material skin{.color = {0.75f, 0.5f, 0.36f}}, shirt{.color = {0.08f, 0.3f, 0.42f}}, trousers{.color = {0.1f, 0.1f, 0.16f}};
    const float stride = std::sin(walked * Pi / StepLength) * bob * 0.22f;
    scene.object(true);
    for (const float side : {-1.f, 1.f})
    {
        scene.box(feet + turned({side * 0.12f, 0.375f, side * stride}), {0.2f, 0.75f, 0.22f}, yaw, trousers);
        scene.box(feet + turned({side * 0.32f, 1.08f, -side * stride}), {0.14f, 0.65f, 0.18f}, yaw, skin);
    }
    scene.box(feet + turned({0, 1.08f, 0}), {0.48f, 0.66f, 0.26f}, yaw, shirt);
    scene.box(feet + turned({0, 1.6f, 0}), {0.36f, 0.36f, 0.36f}, yaw, skin);

    drawHand(scene, scene.camera.position);
    if (gliding)
        drawGlider(scene, feet);

    if (torchOn)
        scene.light(eye(feet) + turned({-0.3f, -0.2f, -0.3f}), {8, 5.6f, 3.2f}, 0.05f);
}
