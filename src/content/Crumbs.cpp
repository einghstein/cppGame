#include "Crumbs.h"
#include "game/Game.h"

namespace
{
constexpr float Size = 0.13f, Seconds = 0.6f, Fall = 16;
}

Crumbs::Crumbs(Cell cell, const Material& blockLook) : Entity(cell.center(), 1, 1), look(blockLook), timeLeft(Seconds)
{
    touchable = false;
    look.clear = 0; // small shapes are always solid
    for (Crumb& crumb : crumbs)
    {
        const Vec3 offset{randomBetween(-0.35f, 0.35f), randomBetween(-0.35f, 0.35f), randomBetween(-0.35f, 0.35f)};
        crumb = {position + offset, position + offset, offset * 5 + Vec3{0, 2, 0}};
    }
}

void Crumbs::update(Game& game, float dt)
{
    timeLeft -= dt;
    if (timeLeft <= 0)
        gone = true;
    for (Crumb& crumb : crumbs)
    {
        crumb.before = crumb.position;
        crumb.velocity.y -= Fall * dt;
        const Vec3 next = crumb.position + crumb.velocity * dt;
        if (game.world.solid(cellAt(next - Vec3{0, Size / 2, 0})))
            crumb.velocity = {};
        else
            crumb.position = next;
    }
}

void Crumbs::draw(Scene& scene, float blend) const
{
    const float size = Size * std::min(1.f, timeLeft / Seconds * 2);
    scene.object();
    for (std::size_t i = 0; i < crumbs.size(); ++i)
        scene.box(mix(crumbs[i].before, crumbs[i].position, blend), {size, size, size}, float(i), look);
}
