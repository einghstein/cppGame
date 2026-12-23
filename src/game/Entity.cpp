#include "Entity.h"

namespace
{
constexpr float FallGravity = 26;
constexpr float MaxFallSpeed = 50;
constexpr float SinkGravity = 7;
constexpr float WaterDrag = 3;
constexpr float SoftLanding = 2; // slower than this nothing bounces
constexpr float Gap = 0.001f; // tiny distance kept from walls so rounding never puts us inside one
}

Box Entity::bounds() const
{
    const float r = width / 2;
    return {position - Vec3{r, 0, r}, position + Vec3{r, height, r}};
}

Vec3 Entity::turned(Vec3 offset) const
{
    return directionFrom(yaw + Pi / 2, 0) * offset.x + Vec3{0, offset.y, 0} - directionFrom(yaw, 0) * offset.z;
}

void Entity::applyPhysics(const World& world, float dt)
{
    inWater = world.liquid(cellAt(position + Vec3{0, height * 0.4f, 0}));
    velocity.y -= (inWater ? SinkGravity : FallGravity) * gravity * dt;
    if (inWater)
        velocity.y *= 1 - WaterDrag * dt;
    velocity.y = std::max(velocity.y, -MaxFallSpeed);

    const bool wasOnGround = onGround, canStep = onGround || inWater;
    const bool hit = slide(world, 1, velocity.y * dt);
    onGround = hit && velocity.y <= 0;
    landed = onGround && !wasOnGround ? -velocity.y : 0;
    if (const float bounce = typeOf(world.get(cellAt(position - Vec3{0, 0.5f, 0}))).bounce; bounce > 0 && landed > SoftLanding)
    {
        velocity.y *= -bounce;
        landed = 0;
        onGround = false;
    }
    else if (hit)
        velocity.y = 0;
    walk(world, dt, canStep && velocity.y <= 0.5f);
}

// Moves along one axis and stops at the first solid block. Returns true if one was in the way.
bool Entity::slide(const World& world, int axis, float distance)
{
    position[axis] += distance;
    if (distance == 0 || !world.overlapsSolid(bounds()))
        return false;
    if (distance > 0)
    {
        const float edge = bounds().max[axis];
        position[axis] -= edge - std::floor(edge) + Gap;
    }
    else
    {
        const float edge = bounds().min[axis];
        position[axis] += std::floor(edge) + 1 - edge + Gap;
    }
    return true;
}

// Sideways movement. When a wall is in the way, tries again from one step higher.
void Entity::walk(const World& world, float dt, bool canStep)
{
    const auto slideSideways = [&](bool& hitX, bool& hitZ)
    {
        const Vec3 from = position;
        hitX = slide(world, 0, velocity.x * dt);
        hitZ = slide(world, 2, velocity.z * dt);
        return std::hypot(position.x - from.x, position.z - from.z);
    };

    steppedUp = 0;
    const Vec3 start = position;
    bool hitX, hitZ;
    const float progress = slideSideways(hitX, hitZ);

    if ((hitX || hitZ) && canStep && stepHeight > 0)
    {
        const Vec3 withoutStep = position;
        position = start + Vec3{0, stepHeight + Gap * 2, 0};
        bool stepHitX = true, stepHitZ = true;
        if (!world.overlapsSolid(bounds()) && slideSideways(stepHitX, stepHitZ) > progress + 1e-4f)
        {
            slide(world, 1, -stepHeight - Gap * 2);
            steppedUp = std::max(position.y - start.y, 0.f);
            hitX = stepHitX;
            hitZ = stepHitZ;
        }
        else
            position = withoutStep;
    }
    if (hitX)
        velocity.x = 0;
    if (hitZ)
        velocity.z = 0;
}
