#include "Hud.h"
#include "Game.h"
#include "content/Controls.h"
#include <cstdio>

namespace
{
constexpr float SlotSize = 52, SlotGap = 6;

// Controls the engine or the inventory take care of, listed after the ones in Controls.h.
constexpr struct { const char *key, *does; } moreControls[] = {
    {"1 - 0, wheel", "choose what to hold"},
    {"F6, F7", "faster, sharper picture"},
    {"F11", "fullscreen on or off"},
    {"Esc", "pause"},
};

Color fading(float secondsLeft) { return {255, 255, 255, std::uint8_t(255 * std::clamp(secondsLeft, 0.f, 1.f))}; }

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

        const Stack& stack = inventory.stacks()[std::size_t(i)];
        if (stack.count == 0)
            continue;
        const Vec3 c = typeOf(stack.item).color;
        const float edge = stack.item.isBlock() ? 9 : 15; // things are drawn smaller than blocks
        scene.rect(x + edge, top + edge, SlotSize - 2 * edge, SlotSize - 2 * edge, {toScreen(c.x), toScreen(c.y), toScreen(c.z), 255});
        scene.text(x + 5, top + SlotSize - 19, 14, std::to_string(stack.count));
    }
    if (const Item held = inventory.selectedItem())
        scene.text(left, top - 28, 17, typeOf(held).name);
}

// All controls in a few lines, shown for a moment when the game starts.
void drawHint(Scene& scene, Color color)
{
    std::string text;
    int count = 0;
    for (const Control& control : Controls::all)
        text += std::string(control.key) + ' ' + control.does + (++count % 4 ? "    " : "\n");
    scene.text(16, 14, 15, text + "Esc pause and help", color);
}

void drawDetails(Scene& scene, const Game& game)
{
    const Player& p = game.player;
    const Cell feet = cellAt(p.position);
    const int minutes = int(game.dayNight.hour() * 60);
    char text[300];
    std::snprintf(text, sizeof text, "%.0f fps\nposition %d %d %d\nspeed %.1f, %s\ntime %02d:%02d\n%zu creatures and things around\n%s, world %u",
                  double(scene.fps), feet.x, feet.y, feet.z, double(std::hypot(p.velocity.x, p.velocity.z)),
                  p.onGround ? "on the ground" : p.inWater ? "swimming" : "in the air", minutes / 60, minutes % 60, game.entities.size() - 1,
                  game.world.generator.groundAt(feet.x, feet.z).biome->name, game.world.generator.seed);
    scene.text(16, 14, 16, text);
}

void drawPauseScreen(Scene& scene, unsigned seed)
{
    constexpr float LineHeight = 24, KeyColumn = 150;
    const float left = scene.screenWidth / 2 - 210;
    float y = std::max(12.f, scene.screenHeight / 2 - 290);
    scene.rect(0, 0, scene.screenWidth, scene.screenHeight, {0, 0, 0, 150});
    scene.text(left, y, 34, "Paused");
    scene.text(left, y += 48, 18, "Click to continue. Closing the window saves the game.");
    y += 14;
    const auto line = [&](const char* key, const char* does)
    {
        scene.text(left, y += LineHeight, 17, key, {255, 214, 120, 255});
        scene.text(left + KeyColumn, y, 17, does);
    };
    for (const Control& control : Controls::all)
        line(control.key, control.does);
    for (const auto& [key, does] : moreControls)
        line(key, does);
    scene.text(left, y + LineHeight + 14, 15, "World " + std::to_string(seed), {255, 255, 255, 150});
}
}

void Hud::update(const Game& game, float dt)
{
    hintTime -= dt;
    messageTime -= dt;
    if (game.input.pressed(Controls::DebugInfo))
        showDetails = !showDetails;
}

void Hud::say(std::string text, float seconds)
{
    message = std::move(text);
    messageTime = seconds;
}

// To show something new, write a function like the ones above and call it here.
void Hud::draw(Scene& scene, const Game& game) const
{
    drawHotbar(scene, game.player.inventory);
    if (messageTime > 0)
        scene.text(16, scene.screenHeight - 36, 16, message, fading(messageTime));
    if (scene.paused)
        return drawPauseScreen(scene, game.world.generator.seed);

    drawCrosshair(scene);
    if (showDetails)
        drawDetails(scene, game);
    else if (hintTime > 0)
        drawHint(scene, fading(hintTime));
}
