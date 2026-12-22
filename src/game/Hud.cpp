#include "Hud.h"
#include "Controls.h"
#include "Game.h"
#include <cstdio>

namespace
{
constexpr float SlotSize = 52, SlotGap = 6;

std::uint8_t toScreen(float light)
{
    return std::uint8_t(std::pow(std::clamp(light, 0.f, 1.f), 1 / 2.2f) * 255);
}

void drawCrosshair(Scene& scene)
{
    const float x = scene.screenWidth / 2, y = scene.screenHeight / 2;
    const Color color{255, 255, 255, 190};
    scene.rect(x - 8, y - 1, 16, 2, color);
    scene.rect(x - 1, y - 8, 2, 16, color);
}

void drawHotbar(Scene& scene, const Inventory& inventory)
{
    const float left = (scene.screenWidth - Inventory::SlotCount * (SlotSize + SlotGap) + SlotGap) / 2;
    const float top = scene.screenHeight - SlotSize - 16;
    for (int i = 0; i < Inventory::SlotCount; ++i)
    {
        const float x = left + float(i) * (SlotSize + SlotGap);
        const bool selected = i == inventory.selectedSlot();
        if (selected)
            scene.rect(x - 3, top - 3, SlotSize + 6, SlotSize + 6, {255, 255, 255, 220});
        scene.rect(x, top, SlotSize, SlotSize, {20, 24, 30, std::uint8_t(selected ? 255 : 150)});

        const Item& item = inventory.items()[i];
        if (item.count == 0)
            continue;
        const Material& look = typeOf(item.block).look;
        const Vec3 c = look.topColor.x < 0 ? look.color : look.topColor;
        scene.rect(x + 9, top + 9, SlotSize - 18, SlotSize - 18, {toScreen(c.x), toScreen(c.y), toScreen(c.z), 255});
        scene.text(x + 5, top + SlotSize - 19, 14, std::to_string(item.count));
    }
    if (const Block held = inventory.selectedBlock(); held != Block::Air)
        scene.text(left, top - 28, 17, typeOf(held).name);
}
}

void Hud::update(const Game& game, float dt)
{
    hintTime -= dt;
    messageTime -= dt;
    if (game.input.pressed(Controls::DebugInfo))
        showDebug = !showDebug;
}

void Hud::say(std::string text, float seconds)
{
    message = std::move(text);
    messageTime = seconds;
}

void Hud::draw(Scene& scene, const Game& game) const
{
    if (messageTime > 0)
        scene.text(16, scene.screenHeight - 36, 16, message, {255, 255, 255, std::uint8_t(255 * std::min(messageTime, 1.f))});
    drawCrosshair(scene);
    drawHotbar(scene, game.player.inventory);

    if (hintTime > 0 && !showDebug)
        scene.text(16, 14, 16,
                   "WASD walk   Shift run   Space jump / swim\n"
                   "Left click break   Right click place   1-0 / wheel pick block\n"
                   "E switch lamp   F torch   T (hold) skip time   R back to start\n"
                   "F3 info   F6 / F7 faster / sharper picture   Esc release mouse",
                   {255, 255, 255, std::uint8_t(255 * std::min(hintTime, 1.f))});
    else if (showDebug)
    {
        const Player& p = game.player;
        char line[300];
        std::snprintf(line, sizeof line, "%.0f fps\nposition %.1f %.1f %.1f\nspeed %.1f  %s\ntime %02d:%02d\n%zu entities\n%s, world seed %u", double(scene.fps),
                      double(p.position.x), double(p.position.y), double(p.position.z), double(std::hypot(p.velocity.x, p.velocity.z)),
                      p.onGround ? "on ground" : p.inWater ? "swimming" : "in air", int(game.dayNight.hour()),
                      int(game.dayNight.hour() * 60) % 60, game.entities.size(),
                      game.world.generator.groundAt(int(p.position.x), int(p.position.z)).biome->name, game.world.generator.seed);
        scene.text(16, 14, 16, line);
    }
}
