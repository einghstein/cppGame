#include "Hud.h"
#include "Game.h"
#include "content/Controls.h"
#include "content/Goals.h"
#include <cstdio>

namespace
{
constexpr float SlotSize = 52, SlotGap = 6;
constexpr float RowWidth = Inventory::RowLength * (SlotSize + SlotGap) - SlotGap;

constexpr Color Moving{255, 200, 60, 230}; // frame of the slot that is being moved

// Controls the engine or the inventory take care of, listed after the ones in Controls.h.
constexpr struct { const char *key, *does; } moreControls[] = {
    {"1 - 0, wheel", "choose what to hold"},
    {"F6, F7", "faster, sharper picture"},
    {"F8", "sound on or off"},
    {"F11", "fullscreen on or off"},
    {"Esc", "pause and continue"},
};

Color fading(float secondsLeft) { return {255, 255, 255, std::uint8_t(255 * std::clamp(secondsLeft, 0.f, 1.f))}; }

void drawCrosshair(Scene& scene)
{
    const float x = scene.screenWidth / 2, y = scene.screenHeight / 2;
    const Color color{255, 255, 255, 190};
    scene.rect(x - 8, y - 1, 16, 2, color);
    scene.rect(x - 1, y - 8, 2, 16, color);
}

void drawSlot(Scene& scene, float x, float y, const Stack& stack, bool selected)
{
    scene.rect(x, y, SlotSize, SlotSize, {20, 24, 30, std::uint8_t(selected ? 255 : 150)});
    if (stack.count == 0)
        return;
    const float edge = stack.item.isBlock() ? 9 : 15; // things are drawn smaller than blocks
    scene.rect(x + edge, y + edge, SlotSize - 2 * edge, SlotSize - 2 * edge, toScreen(typeOf(stack.item).color));
    scene.text(x + 5, y + SlotSize - 19, 14, std::to_string(stack.count));
}

void drawHotbar(Scene& scene, const Inventory& inventory)
{
    const float left = (scene.screenWidth - RowWidth) / 2;
    const float top = scene.screenHeight - SlotSize - 16;
    for (int i = 0; i < Inventory::RowLength; ++i)
    {
        const float x = left + float(i) * (SlotSize + SlotGap);
        const int slot = inventory.rowStart() + i;
        const bool selected = slot == inventory.selectedSlot();
        if (selected || slot == inventory.slotToMove())
            scene.rect(x - 3, top - 3, SlotSize + 6, SlotSize + 6, slot == inventory.slotToMove() ? Moving : Color{255, 255, 255, 220});
        drawSlot(scene, x, top, inventory.stacks()[std::size_t(slot)], selected);
    }
    if (const Item held = inventory.selectedItem())
        scene.text(left, top - 28, 17, typeOf(held).name);
}

// The rows that are not in use, small, in the order in which Tab brings them. Empty ones are left out.
void drawBackpack(Scene& scene, const Inventory& inventory)
{
    constexpr float Size = 20, Gap = 4;
    const float left = (scene.screenWidth - Inventory::RowLength * (Size + Gap) + Gap) / 2;
    float top = scene.screenHeight - SlotSize - 16 - 36 - Size;
    for (int row = 1; row < Inventory::Rows; ++row)
    {
        const int start = (inventory.rowStart() + row * Inventory::RowLength) % Inventory::SlotCount;
        const auto first = inventory.stacks().begin() + start;
        if (std::all_of(first, first + Inventory::RowLength, [](const Stack& stack) { return stack.count == 0; }))
            continue;
        for (int i = 0; i < Inventory::RowLength; ++i)
        {
            const float x = left + float(i) * (Size + Gap);
            if (start + i == inventory.slotToMove())
                scene.rect(x - 2, top - 2, Size + 4, Size + 4, Moving);
            scene.rect(x, top, Size, Size, {20, 24, 30, 130});
            if (first[i].count > 0)
                scene.rect(x + 4, top + 4, Size - 8, Size - 8, toScreen(typeOf(first[i].item).color));
        }
        top -= Size + Gap;
    }
}

// Little squares on the right above the slots, one for each point of health.
void drawHealth(Scene& scene, const Player& player, float most)
{
    constexpr float Size = 14, Gap = 4;
    const float right = (scene.screenWidth + RowWidth) / 2;
    const float top = scene.screenHeight - SlotSize - 16 - Size - 10;
    for (int i = 0; i < int(most); ++i)
    {
        const float x = right - (most - float(i)) * (Size + Gap) + Gap;
        scene.rect(x, top, Size, Size, {20, 24, 30, 170});
        if (const float full = std::clamp(player.health - float(i), 0.f, 1.f); full > 0)
            scene.rect(x + 2, top + 2, (Size - 4) * full, Size - 4, {225, 60, 60, 255});
    }
    if (const float flash = 1 - player.sinceHurt / 0.5f; flash > 0)
        scene.rect(0, 0, scene.screenWidth, scene.screenHeight, {200, 20, 10, std::uint8_t(70 * flash)});
}

// A thin line below the slots that fills up until the next level, and the level next to it.
void drawLevel(Scene& scene, const Progress& progress)
{
    constexpr float Height = 5;
    const float left = (scene.screenWidth - RowWidth) / 2, top = scene.screenHeight - Height - 5;
    scene.rect(left, top, RowWidth, Height, {20, 24, 30, 170});
    scene.rect(left, top, RowWidth * progress.towardsNext(), Height, {120, 210, 90, 255});
    const float textLeft = std::max(4.f, left - 112);
    scene.text(textLeft, scene.screenHeight - 32, 16, "Level " + std::to_string(progress.level()));
    if (const int points = progress.points(); points > 0)
        scene.text(textLeft, scene.screenHeight - 54, 15, std::string(Controls::Skills.key) + ": " + std::to_string(points) + (points == 1 ? " point" : " points"), {255, 214, 120, 255});
}

std::string describe(const Stack& stack) { return std::to_string(stack.count) + ' ' + typeOf(stack.item).name; }

// The slots of the open chest, each above the one of the player it swaps with.
void drawChest(Scene& scene, const Chests::Slots& slots, int selected)
{
    const float left = (scene.screenWidth - RowWidth) / 2, top = scene.screenHeight - SlotSize - 16 - 190;
    scene.rect(left - 14, top - 40, RowWidth + 28, SlotSize + 54, {12, 15, 20, 215});
    const Stack& chosen = slots[std::size_t(selected)];
    scene.text(left, top - 32, 17, chosen.count > 0 ? "Chest: " + describe(chosen) : "Chest");
    scene.text(left + 250, top - 30, 15, std::string("Click: swap with the slot below    ") + Controls::Use.key + ": close", {255, 255, 255, 170});
    for (int i = 0; i < Inventory::RowLength; ++i)
    {
        const float x = left + float(i) * (SlotSize + SlotGap);
        if (i == selected)
            scene.rect(x - 3, top - 3, SlotSize + 6, SlotSize + 6, {255, 255, 255, 120});
        drawSlot(scene, x, top, slots[std::size_t(i)], i == selected);
    }
}

// The list of things that can be made. Long lists scroll along with the selection.
void drawCrafting(Scene& scene, const Game& game)
{
    constexpr float Row = 30, Width = 640, Needs = 230, NeedWidth = 190;
    const int count = int(recipes().size()), fits = std::max(1, int((scene.screenHeight - 260) / Row)), shown = std::min(count, fits);
    const int selected = game.crafting.selectedRecipe(), first = std::clamp(selected - shown / 2, 0, count - shown);
    const float left = (scene.screenWidth - Width) / 2, top = (scene.screenHeight - float(shown) * Row) / 2 - 40;

    scene.rect(left - 16, top - 48, Width + 32, float(shown) * Row + 92, {12, 15, 20, 215});
    scene.text(left, top - 38, 20, "Make things");
    for (int i = first; i < first + shown; ++i)
    {
        const Recipe& recipe = recipes()[std::size_t(i)];
        const bool possible = Crafting::possible(game.player.inventory, recipe);
        const float y = top + float(i - first) * Row;
        if (i == selected)
            scene.rect(left - 8, y - 4, Width + 16, Row - 2, {255, 255, 255, 45});
        scene.rect(left, y, 18, 18, toScreen(typeOf(recipe.makes.item).color));
        scene.text(left + 28, y - 1, 17, describe(recipe.makes), {255, 255, 255, std::uint8_t(possible ? 255 : 120)});
        float x = left + Needs;
        for (const Stack& need : recipe.needs)
        {
            const bool enough = game.player.inventory.count(need.item) >= need.count;
            scene.text(x, y - 1, 17, describe(need), enough ? Color{170, 230, 150, 255} : Color{230, 130, 110, 200});
            x += NeedWidth;
        }
    }
    scene.text(left, top + float(shown) * Row + 12, 15, std::string("Wheel: choose    ") + Controls::Break.key + ": make    " + Controls::Craft.key + ": close", {255, 255, 255, 170});
}

// The skills, how far each one is, and what the next step would bring.
void drawSkills(Scene& scene, const Progress& progress)
{
    constexpr float Row = 46, Width = 640, Steps = 330, Values = 440, Step = 14, Gap = 4;
    const float left = (scene.screenWidth - Width) / 2, top = (scene.screenHeight - float(Skill::Count) * Row) / 2 - 40;
    const int points = progress.points();
    scene.rect(left - 16, top - 48, Width + 32, float(Skill::Count) * Row + 92, {12, 15, 20, 215});
    scene.text(left, top - 38, 20, "Skills");
    scene.text(left + Steps, top - 35, 16, points == 0 ? "Level up to improve one" : points == 1 ? "You can improve one" : "You can improve " + std::to_string(points), {255, 214, 120, std::uint8_t(points > 0 ? 255 : 150)});
    for (int i = 0; i < int(Skill::Count); ++i)
    {
        const Skill skill = Skill(i);
        const SkillType& type = typeOf(skill);
        const int steps = progress.steps(skill);
        const bool possible = points > 0 && steps < type.most;
        const float y = top + float(i) * Row;
        if (skill == progress.selectedSkill())
            scene.rect(left - 8, y - 4, Width + 16, Row - 2, {255, 255, 255, 45});
        scene.text(left, y - 1, 17, type.name, {255, 255, 255, std::uint8_t(possible ? 255 : 150)});
        scene.text(left, y + 20, 14, type.does, {255, 255, 255, 150});
        for (int step = 0; step < type.most; ++step)
            scene.rect(left + Steps + float(step) * (Step + Gap), y + 11, Step, Step, step < steps ? Color{120, 210, 90, 255} : Color{70, 76, 86, 255});
        const std::string now = progress.describe(skill, steps);
        scene.text(left + Values, y + 9, 16, steps < type.most ? now + "  >  " + progress.describe(skill, steps + 1) : now, possible ? Color{170, 230, 150, 255} : Color{255, 255, 255, 150});
    }
    scene.text(left, top + float(Skill::Count) * Row + 12, 15, std::string("Wheel: choose    ") + Controls::Break.key + ": improve    " + Controls::Skills.key + ": close", {255, 255, 255, 170});
}

// All controls in a few lines, shown for a moment when the game starts.
void drawHint(Scene& scene, Color color)
{
    constexpr std::size_t LineLength = 100;
    std::string text, line;
    for (const Control& control : Controls::all)
    {
        const std::string next = std::string(control.key) + ' ' + control.does + "    ";
        if (line.size() + next.size() > LineLength)
        {
            text += line + '\n';
            line.clear();
        }
        line += next;
    }
    scene.text(16, 14, 15, text + line + "\nEsc pause, settings and help", color);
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

std::string goalOf(const Game& game)
{
    return game.goal < int(goals().size()) ? std::string("Goal: ") + goals()[std::size_t(game.goal)].text : "";
}

void drawSettings(Scene& scene, const Settings& settings, float left, float top)
{
    constexpr float Row = 28;
    scene.text(left, top, 20, "Settings");
    for (int i = 0; i < int(Option::Count); ++i)
    {
        const float y = top + 34 + float(i) * Row;
        if (Option(i) == settings.selectedOption())
            scene.rect(left - 8, y - 4, 300, Row - 2, {255, 255, 255, 45});
        scene.text(left, y, 16, typeOf(Option(i)).name);
        scene.text(left + 170, y, 16, settings.describe(Option(i)), {255, 214, 120, 255});
    }
    scene.text(left, top + 42 + float(Option::Count) * Row, 14, "Arrow keys: choose and change", {255, 255, 255, 170});
}

void drawPauseScreen(Scene& scene, const Game& game)
{
    constexpr float KeyColumn = 150, Top = 74, Bottom = 40; // the space taken by the title and the last line
    constexpr float Lines = float(std::size(Controls::all) + std::size(moreControls));
    const float lineHeight = std::clamp((scene.screenHeight - Top - Bottom - 24) / Lines, 12.f, 24.f), textSize = lineHeight * 0.7f;
    const float left = std::max(16.f, scene.screenWidth / 2 - 400);
    float y = std::max(12.f, (scene.screenHeight - Top - Bottom - Lines * lineHeight) / 2);
    scene.rect(0, 0, scene.screenWidth, scene.screenHeight, {0, 0, 0, 150});
    scene.text(left, y, 34, "Paused");
    scene.text(left, y + 42, 17, "Click or press Esc to continue. Closing the window saves the game.");
    y += Top;
    drawSettings(scene, game.settings, std::min(left + 490, scene.screenWidth - 310), y);
    const auto line = [&](const char* key, const char* does)
    {
        scene.text(left, y, textSize, key, {255, 214, 120, 255});
        scene.text(left + KeyColumn, y, textSize, does);
        y += lineHeight;
    };
    for (const Control& control : Controls::all)
        line(control.key, control.does);
    for (const auto& [key, does] : moreControls)
        line(key, does);
    scene.text(left, y + 12, 15, "World " + std::to_string(game.world.generator.seed) + "    " + goalOf(game), {255, 255, 255, 190});
}
}

Color toScreen(Vec3 light)
{
    const auto part = [](float value) { return std::uint8_t(std::pow(std::clamp(value, 0.f, 1.f), 1 / 2.2f) * 255); };
    return {part(light.x), part(light.y), part(light.z), 255};
}

void Hud::update(const Game& game, float dt)
{
    eyesClosed = approach(eyesClosed, 0, dt / 2);
    hintTime -= dt;
    goalTime -= dt;
    if (game.goal != shownGoal)
        goalTime = 30;
    shownGoal = game.goal;
    for (Message& message : messages)
        message.timeLeft -= dt;
    std::erase_if(messages, [](const Message& message) { return message.timeLeft <= 0; });
    if (game.input.pressed(Controls::DebugInfo))
        showDetails = !showDetails;
}

void Hud::say(std::string text, float seconds)
{
    constexpr std::size_t Most = 4;
    std::erase_if(messages, [&](const Message& message) { return message.text == text; }); // not the same one twice
    if (messages.size() >= Most)
        messages.erase(messages.begin());
    messages.push_back({std::move(text), seconds});
}

// To show something new, write a function like the ones above and call it here.
void Hud::draw(Scene& scene, const Game& game) const
{
    if (eyesClosed > 0)
        scene.rect(0, 0, scene.screenWidth, scene.screenHeight, {0, 0, 0, std::uint8_t(255 * smoothstep(0, 0.7f, eyesClosed))});
    drawHealth(scene, game.player, game.progress[Skill::Health]);
    drawLevel(scene, game.progress);
    drawHotbar(scene, game.player.inventory);
    drawBackpack(scene, game.player.inventory);
    for (std::size_t i = 0; i < messages.size(); ++i)
        scene.text(16, scene.screenHeight - 160 - 24 * float(messages.size() - 1 - i), 17, messages[i].text, fading(messages[i].timeLeft));
    if (scene.paused)
        return drawPauseScreen(scene, game);

    if (game.crafting.isOpen())
        drawCrafting(scene, game);
    else if (game.progress.isOpen())
        drawSkills(scene, game.progress);
    else if (game.map.isOpen())
        game.map.draw(scene, game);
    else if (const auto& chest = game.chests.opened())
        drawChest(scene, game.chests.contentOf(*chest), game.player.inventory.selectedSlot() - game.player.inventory.rowStart());
    else
        drawCrosshair(scene);
    if (showDetails)
        drawDetails(scene, game);
    else if (hintTime > 0)
        drawHint(scene, fading(hintTime));
    else if (goalTime > 0)
        scene.text(16, 14, 17, goalOf(game), fading(goalTime));
}
