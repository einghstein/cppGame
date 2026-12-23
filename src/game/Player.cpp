#include "Player.h"
#include "Game.h"
#include "content/Controls.h"

namespace
{
constexpr float Width = 0.6f, Height = 1.8f, EyeHeight = 1.62f;
constexpr float WalkSpeed = 4.6f, SprintSpeed = 7.5f, SwimSpeed = 3.2f;
constexpr float GroundGrip = 55, AirGrip = 14, WaterGrip = 16; // how quickly speed changes
constexpr float JumpSpeed = 8.4f;     // enough to clear one block, not two
constexpr float JumpGrace = 0.1f;     // you can still jump this long after walking off an edge
constexpr float Reach = 5;
constexpr float HandInterval = 0.22f; // delay between blocks while holding the button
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
}

void Player::update(Game& game, float dt)
{
    look(game.input);
    move(game.input, dt);
    applyPhysics(game.world, dt);

    // Things that only make walking feel right
    const float speed = std::hypot(velocity.x, velocity.z);
    sinceGround = onGround ? 0 : sinceGround + dt;
    walked += onGround ? speed * dt : 0;
    bob = approach(bob, onGround ? std::min(speed / WalkSpeed, 1.3f) : 0, 6 * dt);
    stepLag = (stepLag + steppedUp) * std::exp(-14 * dt);

    useHands(game, dt);
}

void Player::look(const Input& input)
{
    yaw = std::remainder(yaw + input.lookX * Controls::MouseSensitivity, 2 * Pi);
    pitch = std::clamp(pitch - input.lookY * Controls::MouseSensitivity, -1.55f, 1.55f);
}

void Player::move(const Input& input, float dt)
{
    Vec3 wish;
    if (input.down(Controls::Forward)) wish += directionFrom(yaw, 0);
    if (input.down(Controls::Back)) wish -= directionFrom(yaw, 0);
    if (input.down(Controls::Right)) wish += directionFrom(yaw + Pi / 2, 0);
    if (input.down(Controls::Left)) wish -= directionFrom(yaw + Pi / 2, 0);

    const float topSpeed = inWater ? SwimSpeed : input.down(Controls::Sprint) ? SprintSpeed : WalkSpeed;
    const float grip = inWater ? WaterGrip : onGround ? GroundGrip : AirGrip;
    const Vec3 change = normalize(wish) * topSpeed - Vec3{velocity.x, 0, velocity.z};
    velocity += normalize(change) * std::min(length(change), grip * dt);

    if (input.down(Controls::Jump))
    {
        if (inWater)
            velocity.y = approach(velocity.y, SwimSpeed, 30 * dt);
        else if (sinceGround < JumpGrace && velocity.y <= 0)
        {
            velocity.y = JumpSpeed;
            sinceGround = JumpGrace;
        }
    }
}

void Player::useHands(Game& game, float dt)
{
    const Input& input = game.input;
    for (int slot = 0; slot < Inventory::SlotCount; ++slot)
        if (input.pressed(Controls::hotbarSlot(slot)))
            inventory.select(slot);
    inventory.select(inventory.selectedSlot() - input.wheel);
    if (input.pressed(Controls::Torch))
        torchOn = !torchOn;
    discardCooldown -= dt;
    if (input.pressed(Controls::Discard) || (input.down(Controls::Discard) && discardCooldown <= 0))
    {
        discardCooldown = input.pressed(Controls::Discard) ? 0.4f : 0.03f; // one at first, then quickly
        inventory.useSelected();
    }

    target = game.world.raycast(eyePosition(), lookDirection(), Reach);

    // Clicking acts at once, holding the button repeats.
    handCooldown -= dt;
    const auto acts = [&](Button button) { return input.pressed(button) || (input.down(button) && handCooldown <= 0); };
    const bool hitting = acts(Controls::Break), placing = acts(Controls::Place);
    if (hitting || placing)
        handCooldown = HandInterval;

    if (hitting)
        hit(game);
    else if (placing)
    {
        if (const Item held = inventory.selectedItem(); held && typeOf(held).onUse && typeOf(held).onUse(game))
            inventory.useSelected();
    }
    else if (target && input.pressed(Controls::Use))
        if (const auto use = typeOf(game.world.get(target->cell)).onUse)
            use(game, target->cell);
}

// Hits the creature in front of us, or breaks the block if there is none.
void Player::hit(Game& game)
{
    Entity* closest = nullptr;
    float distance = target ? target->distance : Reach;
    for (const auto& entity : game.entities)
        if (const float away = entity->bounds().hitBy(eyePosition(), lookDirection()); entity.get() != this && away < distance)
        {
            closest = entity.get();
            distance = away;
        }
    if (closest)
        return closest->onHit(game);

    if (!target)
        return;
    const BlockType& type = typeOf(game.world.get(target->cell));
    if (!type.breakable)
        return;
    game.world.remove(target->cell);
    game.give(type.drops ? type.drops : type.id);
}

bool Player::placeSelectedBlock(Game& game)
{
    if (!target)
        return false;
    const Cell place = target->cell + target->normal;
    if (game.world.solid(place))
        return false;
    for (const auto& entity : game.entities)
        if (entity->bounds().overlaps(place))
            return false;
    const Block block = inventory.selectedItem().block();
    game.world.set(place, block);
    return game.world.get(place) == block;
}

Vec3 Player::eye(Vec3 feet) const
{
    const float sway = std::sin(walked * 1.9f) * bob * 0.02f, lift = std::abs(std::cos(walked * 1.9f)) * bob * 0.05f;
    return feet + turned({sway, EyeHeight + lift - stepLag, 0});
}

void Player::draw(Scene& scene, float blend) const
{
    const Vec3 feet = drawPosition(blend);
    scene.camera = {eye(feet), yaw, pitch};
    if (target)
        scene.highlight = target->cell;

    // Our own body: not visible from inside, but it casts a shadow and shows up in mirrors.
    const Material skin{.color = {0.75f, 0.5f, 0.36f}}, shirt{.color = {0.08f, 0.3f, 0.42f}}, trousers{.color = {0.1f, 0.1f, 0.16f}};
    const float swing = std::sin(walked * 1.9f) * bob * 0.22f;
    scene.object(true);
    for (const float side : {-1.f, 1.f})
    {
        scene.box(feet + turned({side * 0.12f, 0.375f, side * swing}), {0.2f, 0.75f, 0.22f}, yaw, trousers);
        scene.box(feet + turned({side * 0.32f, 1.08f, -side * swing}), {0.14f, 0.65f, 0.18f}, yaw, skin);
    }
    scene.box(feet + turned({0, 1.08f, 0}), {0.48f, 0.66f, 0.26f}, yaw, shirt);
    scene.box(feet + turned({0, 1.6f, 0}), {0.36f, 0.36f, 0.36f}, yaw, skin);

    if (torchOn)
        scene.light(eye(feet) + turned({0.25f, -0.2f, -0.3f}), {8, 5.6f, 3.2f}, 0.05f);
}
