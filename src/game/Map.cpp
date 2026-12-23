#include "Map.h"
#include "Game.h"
#include "content/Controls.h"

namespace
{
constexpr int Shown = 116; // spots from edge to edge, a bit less than the land that is loaded
constexpr float Space = 200; // pixels left free above and below
}

std::size_t Map::indexOf(Cell cell)
{
    constexpr int Mask = World::ViewSize - 1;
    return std::size_t((cell.z & Mask) / Step * Across + (cell.x & Mask) / Step);
}

void Map::look(const World& world, int row)
{
    const Cell corner = world.visibleCorner();
    for (int i = 0; i < Across; ++i)
    {
        Cell cell = corner + Cell{i * Step + Step / 2, World::Height - 1, row * Step + Step / 2};
        while (cell.y > 0 && world.get(cell) == Block::Air)
            --cell.y;
        const Material& look = typeOf(world.get(cell)).look;
        spots[indexOf(cell)] = {look.topColor.x < 0 || look.pattern == Pattern::Spots ? look.color : look.topColor, cell.y};
    }
}

void Map::update(const Game& game)
{
    if (game.input.pressed(Controls::Map))
    {
        open = !open;
        rowsSeen = 0;
    }
    // Everything within a moment, then a row at a time, to follow the player and show what is being built.
    for (int i = 0; open && i < (rowsSeen < Across ? 16 : 1); ++i)
        look(game.world, rowsSeen++ % Across);
}

void Map::draw(Scene& scene, const Game& game) const
{
    const float size = std::max(2.f, std::floor((scene.screenHeight - Space) / Shown)), width = size * Shown;
    const float left = std::floor((scene.screenWidth - width) / 2), top = std::max(8.f, std::floor((scene.screenHeight - width) / 2 - 40));
    const Cell feet = cellAt(game.player.position);
    const Cell corner = Cell{feet.x & ~(Step - 1), 0, feet.z & ~(Step - 1)} - Cell{Shown / 2 * Step, 0, Shown / 2 * Step};
    const auto onScreen = [&](Vec3 place) // kept inside the frame
    {
        const Vec3 spot = (place - corner.corner()) * (1.f / Step);
        return Vec3{left + std::clamp(spot.x, 0.f, float(Shown)) * size, top + std::clamp(spot.z, 0.f, float(Shown)) * size, 0};
    };
    const auto mark = [&](Vec3 at, float half, Color color)
    {
        scene.rect(at.x - half - 1, at.y - half - 1, 2 * half + 2, 2 * half + 2, {0, 0, 0, 200});
        scene.rect(at.x - half, at.y - half, 2 * half, 2 * half, color);
    };

    scene.rect(left - 6, top - 6, width + 12, width + 12, {12, 15, 20, 230});
    for (int z = 0; z < Shown; ++z)
        for (int x = 0; x < Shown; ++x)
        {
            const Cell cell = corner + Cell{x * Step, 0, z * Step};
            const Spot& spot = spots[indexOf(cell)];
            const int slope = spot.height - spots[indexOf(cell - Cell{Step, 0, Step})].height; // lit from the north west
            scene.rect(left + float(x) * size, top + float(z) * size, size, size, toScreen(spot.color * std::clamp(1 + 0.12f * float(slope), 0.45f, 1.7f)));
        }

    const Vec3 home = onScreen(game.home), here = onScreen(game.player.position);
    mark(home, 4, {255, 90, 70, 255});
    scene.text(std::min(home.x + 8, left + width - 50), std::clamp(home.y - 9, top, top + width - 20), 14, "Home");
    for (int i = 1; i <= 4; ++i) // the way we look
        mark(here + Vec3{std::sin(game.player.yaw), -std::cos(game.player.yaw), 0} * (float(i) * 5), 1, {});
    mark(here, 3, {});
    scene.text(left + width / 2 - 5, top, 15, "N");
    const Vec3 way = game.home - game.player.position;
    scene.text(left, top + width + 10, 15, "Blocks to home: " + std::to_string(int(std::hypot(way.x, way.z))) + "    " + Controls::Map.key + ": close", {255, 255, 255, 190});
}
