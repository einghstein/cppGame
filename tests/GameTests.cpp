// Plays the game without a window and checks that the rules hold. Run with: make test
// To add a test, write a function like the ones below and add it to the list at the very end.
#include "content/Controls.h"
#include "game/Game.h"
#include "content/Creatures.h"
#include "content/Goals.h"
#include "content/Boat.h"
#include "content/Bomb.h"
#include "content/Crumbs.h"
#include "content/Firework.h"
#include "content/Fish.h"
#include "content/Ores.h"
#include "content/Shade.h"
#include "content/Sheep.h"
#include "content/Slime.h"
#include "content/SlimeBall.h"
#include "content/Sparks.h"
#include "content/Treasure.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
int failures = 0;
const float Healthy = typeOf(Skill::Health).usual;
const char* running = "";

void check(bool ok, const std::string& what)
{
    std::printf("%s  %s: %s\n", ok ? "ok  " : "FAIL", running, what.c_str());
    failures += !ok;
}

// The same for long lists, where only problems are worth a line.
void expect(bool ok, const std::string& what)
{
    if (!ok)
        check(false, what);
}

// Holds the given buttons for a while.
void play(Game& game, float seconds, std::initializer_list<Button> buttons = {}, float turnPixels = 0)
{
    Input input;
    input.lookX = turnPixels;
    for (const Button b : buttons)
        input.held[b.id] = input.justPressed[b.id] = true;
    for (int i = 0; i < int(seconds / AppGame::TickSeconds + 0.5f); ++i)
    {
        game.tick(input);
        input.clearOneShots();
    }
}

// A flat stone floor high above the land, with the player in the middle at (0.5, 0, 0.5).
// Positions in these tests count from the middle of the floor: y = 0 is the first block above it.
struct Arena : Game
{
    Cell middle;

    Arena() : Game(7)
    {
        middle = cellAt(startPosition);
        middle.y = 112;
        for (int z = -28; z <= 28; ++z)
            for (int x = -28; x <= 28; ++x)
                for (int y = -1; y < World::Height - middle.y; ++y)
                    put({x, y, z}, y < 0 ? Block::Stone : Block::Air);
        home = middle.corner() + Vec3{0.5f, 0, 0.5f};
        placePlayer({0.5f, 0, 0.5f});
        play(*this, 0.1f);
        std::erase_if(entities, [&](const auto& e) { return e.get() != &player; });
    }
    void put(Cell cell, Block block) { world.set(middle + cell, block); }
    Block at(Cell cell) const { return world.get(middle + cell); }
    int count(Item item) const { return player.inventory.count(item); }
    void placePlayer(Vec3 spot) { player.respawnAt(middle.corner() + spot); }
    Vec3 where() const { return player.position - middle.corner(); }
};

template <class T>
int countOf(const Game& game)
{
    return int(std::count_if(game.entities.begin(), game.entities.end(), [](const auto& entity) { return dynamic_cast<const T*>(entity.get()); }));
}

void walking()
{
    Arena g;
    check(g.player.onGround && std::abs(g.where().y) < 0.01f, "player stands on the floor");
    play(g, 2);
    check(std::abs(g.where().y) < 0.01f, "player does not sink or float while standing still");

    const Vec3 start = g.player.position;
    play(g, 1, {Controls::Forward});
    const Vec3 moved = g.player.position - start;
    check(moved.z < -4 && moved.z > -5 && std::abs(moved.x) < 0.01f, "W walks forward about 4.6 m in a second");
    check(std::abs(g.where().y) < 0.01f && g.player.onGround, "walking stays on the ground");
    play(g, 0.3f);
    check(length(g.player.velocity) < 0.3f, "player stops soon after letting go");

    g.player.respawnAt(start);
    play(g, 1, {Controls::Forward, Controls::Right});
    check(std::hypot(g.player.position.x - start.x, g.player.position.z - start.z) < 5, "walking diagonally is not faster");
}

void jumping()
{
    Arena g;
    float highest = 0;
    play(g, 0.02f, {Controls::Jump});
    for (int i = 0; i < 100; ++i)
    {
        play(g, 0.01f);
        highest = std::max(highest, g.where().y);
    }
    check(highest > 1.1f && highest < 1.6f, "a jump clears one block but not two");
    check(g.player.onGround && std::abs(g.where().y) < 0.01f, "player lands again");
}

void walls()
{
    Arena g;
    for (int x = -28; x <= 28; ++x)
        for (int y = 0; y < 3; ++y)
            g.put({x, y, -4}, Block::Stone);
    play(g, 3, {Controls::Forward, Controls::Sprint});
    check(std::abs(g.where().z - (-3 + 0.3f)) < 0.01f, "a wall stops the player exactly at its face");
    const float x = g.where().x;
    play(g, 1, {Controls::Forward, Controls::Right});
    check(g.where().x > x + 2, "player slides along a wall");
}

void steps()
{
    Arena g;
    for (int z = -28; z <= -2; ++z)
        for (int x = -28; x <= 28; ++x)
            for (int y = 0; y < (z <= -4 ? 3 : 1); ++y)
                g.put({x, y, z}, Block::Stone);
    play(g, 3, {Controls::Forward});
    check(std::abs(g.where().y - 1) < 0.01f, "player walks up one block, not two");
    check(g.where().z > -3 + 0.25f, "the two block step stays a wall");
}

void falling()
{
    Arena g;
    g.placePlayer({0.5f, 12, 0.5f});
    g.player.velocity.y = -200;
    play(g, 1);
    check(std::abs(g.where().y) < 0.01f, "falling fast does not go through the floor");
}

void building()
{
    Arena g;
    const Cell wall{0, 1, -4}, before{0, 1, -3};
    g.put(wall, Block::Bricks);
    play(g, 0.05f);
    check(g.player.target && g.player.target->cell == g.middle + wall && g.player.target->normal == Cell{0, 0, 1}, "player sees the block straight ahead");

    g.player.inventory = {};
    g.player.inventory.put(0, {Block::Planks, 64});
    const int bricks = g.count(Block::Bricks);
    play(g, 0.05f, {Controls::Break});
    check(g.at(wall) == Block::Air && g.count(Block::Bricks) == bricks + 1, "breaking removes the block and puts it in the inventory");

    g.put(wall, Block::Bricks);
    const int planks = g.count(Block::Planks);
    play(g, 0.05f, {Controls::Place});
    check(g.at(before) == Block::Planks && g.count(Block::Planks) == planks - 1, "placing puts the selected block against the face");

    g.put({0, 1, -2}, Block::Lamp);
    play(g, 0.05f, {Controls::Use});
    check(g.at({0, 1, -2}) == Block::LampOff, "using a lamp switches it off");
    play(g, 1, {Controls::Place});
    check(!g.world.overlapsSolid(g.player.bounds()), "blocks cannot be placed inside the player");
}

void upToTheSky()
{
    // Two towers next to each other. From one, build the other as high as the game allows, right where you wake up.
    Arena g;
    const Cell start = cellAt(g.home), beside = start + Cell{0, 0, 2};
    const int top = World::Height - 3;
    for (int y = g.middle.y; y <= top; ++y)
        for (const Cell tower : {start, beside})
            g.world.set({tower.x, y, tower.z}, Block::Stone);
    g.player.inventory = {};
    g.player.inventory.put(0, {Block::Planks, 64});
    g.player.respawnAt(g.world.standingPlace(beside.center()));
    for (const float pitch : {-0.7f, -0.3f})
    {
        g.player.yaw = 0;
        g.player.pitch = pitch;
        play(g, 0.5f, {Controls::Place});
        play(g, 0.1f);
    }
    play(g, 0.1f, {Controls::Respawn});
    const Vec3 before = g.player.position;
    play(g, 1, {Controls::Forward});
    check(length(g.player.position - before) > 1.5f, "a tower up to the sky doesn't trap you where you wake up");
}

// Reaches a ledge and a wall in the same instant, or nearly so: from many places, in many directions.
void ledges()
{
    Arena g;
    for (int z = -6; z <= 0; ++z)
        for (int y = -3; y < 0; ++y)
            for (int x = 0; x <= 2; ++x)
                g.put({x, y, z}, Block::Air);
    for (int z = -6; z <= 0; ++z)
        for (int y = -3; y <= 0; ++y)
            g.put({-1, y, z}, Block::Stone);
    int stuck = 0;
    for (int i = 0; i < 1500; ++i)
    {
        g.placePlayer({0.4f + float(i % 30) * 0.02f, 0, 1.5f + float(i / 30) * 0.008f});
        g.player.yaw = -0.3f - float(i % 7) * 0.1f;
        for (int t = 0; t < 40; ++t)
        {
            play(g, AppGame::TickSeconds, {Controls::Forward});
            stuck += g.world.overlapsSolid(g.player.bounds());
        }
    }
    check(stuck == 0, "stepping off a ledge next to a wall never puts you inside it");
}

void digging()
{
    Arena g;
    const Cell wall{0, 1, -4};
    g.put(wall, Block::Stone);
    g.put(wall + Cell{1, 0, 0}, Block::Water);
    play(g, 0.05f, {Controls::Break});
    check(g.at(wall) == Block::Water, "water runs into a hole next to it");

    g.put(wall, Block::Grass);
    const int dirt = g.count(Block::Dirt);
    play(g, 0.05f, {Controls::Break});
    check(g.count(Block::Dirt) == dirt + 1 && g.count(Block::Grass) == 0, "grass turns into dirt");

    for (int slot = 0; slot < Inventory::SlotCount; ++slot)
        g.player.inventory.put(slot, {Block::Planks, 1});
    g.put(wall, Block::Stone);
    g.put(wall + Cell{1, 0, 0}, Block::Air);
    play(g, 0.05f, {Controls::Break});
    check(g.at(wall) == Block::Air && g.count(Block::Stone) == 0, "a full inventory doesn't stop you from digging");

    g.player.inventory = {};
    g.player.inventory.put(0, {Block::Stone, 40});
    play(g, 0.1f, {Controls::Discard});
    check(g.count(Block::Stone) == 39, "tapping the throw away key throws away one");
    play(g, 3, {Controls::Discard});
    check(g.count(Block::Stone) == 0, "holding it empties the slot");
}

void bits()
{
    Arena g;
    g.put({0, 1, -4}, Block::Stone);
    g.put({0, 1, -5}, Block::Stone);
    play(g, 0.02f, {Controls::Break});
    const auto bitsIn = [&] { return std::count_if(g.entities.begin(), g.entities.end(), [](const auto& e) { return dynamic_cast<Crumbs*>(e.get()); }); };
    const auto seen = bitsIn();
    play(g, 0.02f, {Controls::Place});
    check(seen == 1 && g.at({0, 1, -4}) != Block::Air, "the bits of a broken block are not in the way of the next one");
    play(g, 1);
    check(bitsIn() == 0, "they are gone after a moment");
}

void crafting()
{
    Arena g;
    g.put({0, 1, -4}, Block::Stone);
    const auto select = [&](Item wanted)
    {
        for (std::size_t i = 0; i < recipes().size(); ++i)
            if (recipes()[i].makes.item == wanted)
            {
                Input input;
                input.wheel = g.crafting.selectedRecipe() - int(i);
                return g.tick(input);
            }
    };
    g.player.inventory = {};
    g.player.inventory.put(3, {Block::Wood, 2});
    play(g, 0.02f, {Controls::Craft});
    select(Block::Planks);
    play(g, 0.02f, {Controls::Break});
    check(g.count(Block::Wood) == 1 && g.count(Block::Planks) == 4, "wood becomes planks");
    check(g.at({0, 1, -4}) == Block::Stone && g.player.inventory.selectedSlot() == 0, "meanwhile the mouse does nothing else");
    play(g, 3, {Controls::Break});
    check(g.count(Block::Wood) == 0 && g.count(Block::Planks) == 8, "holding the button makes more, until something runs out");

    for (int slot = 0; slot < Inventory::SlotCount; ++slot)
        g.player.inventory.put(slot, {slot ? Block::Bricks : Block::Wood, 5});
    play(g, 0.02f, {Controls::Break});
    check(g.count(Block::Wood) == 5 && g.count(Block::Planks) == 0, "without room nothing is lost");
    g.player.inventory.put(0, {Block::Wood, 1});
    play(g, 0.02f, {Controls::Break});
    check(g.count(Block::Planks) == 4, "a slot that becomes free counts as room");

    play(g, 0.02f, {Controls::Craft});
    play(g, 0.02f, {Controls::Break});
    check(g.at({0, 1, -4}) == Block::Air, "after closing the list the hands work again");
}

void health()
{
    Arena g;
    const auto fallFrom = [&](float height)
    {
        g.player.health = Healthy;
        g.player.sinceHurt = 100;
        g.placePlayer({0.5f, height, 0.5f});
        play(g, 2);
        return Healthy - g.player.health;
    };
    check(fallFrom(3.9f) == 0, "falling less than four blocks is harmless");
    const float eight = fallFrom(8), twelve = fallFrom(12);
    check(eight > 1 && twelve > eight + 1 && twelve < Healthy, "deeper falls hurt more");
    play(g, 25);
    check(g.player.health == Healthy, "health comes back after a while");

    g.put({0, 0, 0}, Block::Jelly);
    g.placePlayer({0.5f, 14, 0.5f});
    float highest = 0;
    play(g, 1.2f);
    for (int i = 0; i < 100; ++i, play(g, 0.01f))
        highest = std::max(highest, g.where().y);
    check(highest > 4 && g.player.health == Healthy, "jelly throws you back up unharmed");
    for (int x = -2; x <= 2; ++x)
        for (int z = -2; z <= 2; ++z)
            for (int y = 0; y < 3; ++y)
                g.put({x, y, z}, Block::Water);
    check(fallFrom(14) == 0, "so does falling into water, without the jumping");

    g.placePlayer({10, 0, 10});
    g.player.inventory.put(2, {Block::Mirror, 3});
    g.dayNight.setHour(23);
    g.player.sinceHurt = 100;
    g.player.hurt(g, 100);
    play(g, 0.5f);
    check(length(g.player.position - g.home) < 0.1f && g.player.health == Healthy && g.count(Block::Mirror) >= 3, "running out of health brings you back home, with everything you had");
    check(std::abs(g.dayNight.hour() - 7) < 0.1f, "and it is morning");
}

void shades()
{
    struct Night : Arena
    {
        Shade& shade;
        float nearest = 1000; // that it ever came
        Night() : shade((dayNight.setHour(0), spawn<Shade>(middle.corner() + Vec3{0.5f, 0, -12}))) {}
        bool there() const // a new creature may get the same address, but not be a Shade that didn't appear by itself
        {
            return std::any_of(entities.begin(), entities.end(), [&](const auto& e) { return e.get() == &shade && dynamic_cast<Shade*>(e.get()) && !e->kind; });
        }
        void wait(float seconds)
        {
            for (float t = 0; t < seconds; t += 0.05f)
            {
                play(*this, 0.05f);
                player.velocity = {};
                nearest = std::min(nearest, length(shade.position - player.position));
            }
        }
    };
    {
        Night g;
        g.wait(8);
        check(g.player.health < Healthy && g.player.health > 2, "a shade comes and hurts the player");
    }
    {
        Night g;
        g.put({0, 0, -2}, Block::Lamp);
        g.wait(15);
        check(g.player.health == Healthy && g.nearest > 3 && g.nearest < 11, "it stays away from a lamp");
        g.put({0, 0, -2}, Block::LampOff);
        g.wait(8);
        check(g.player.health < Healthy, "until that is switched off");
    }
    {
        Night g;
        for (int x = -1; x <= 1; ++x)
            for (int z = -1; z <= 1; ++z)
                for (int y = 0; y < 3; ++y)
                    if (x || z || y == 2)
                        g.put({x, y, z}, Block::Glass);
        g.wait(15);
        check(g.player.health == Healthy && g.nearest < 4, "it can't get into a closed room");
    }
    {
        Night g;
        const int crystals = g.count(Block::Crystal);
        int hits = 0;
        for (int i = 0; i < 400 && g.there(); ++i)
        {
            const Vec3 aim = g.shade.bounds().center() - g.player.eyePosition();
            g.player.yaw = std::atan2(aim.x, -aim.z);
            g.player.pitch = std::asin(aim.y / length(aim));
            const bool hit = length(aim) < 4 && i % 10 == 0;
            hits += hit;
            hit ? play(g, 0.05f, {Controls::Break}) : play(g, 0.05f);
        }
        check(!g.there() && hits >= 3 && g.count(Block::Crystal) == crystals + 1, "hitting it a few times turns it into a crystal");
    }
    {
        int came = 0; // the ones that appear by themselves far away
        for (unsigned seed = 1; seed <= 4; ++seed)
        {
            Game g(seed);
            g.dayNight.setHour(20);
            bool touched = false;
            for (int i = 0; i < 90 && !touched; ++i)
            {
                play(g, 1);
                touched = g.player.health < Healthy;
            }
            came += touched;
        }
        check(came >= 3, "whoever stands outside at night soon meets one");
    }
    {
        Night g;
        g.dayNight.setHour(9);
        play(g, 3);
        check(!g.there(), "daylight makes it disappear");
    }
}

void sounds()
{
    Arena g;
    const auto heard = [&](Sound sound)
    {
        Scene scene;
        g.draw(scene, 0);
        return std::count_if(scene.sounds.begin(), scene.sounds.end(), [&](const Scene::Noise& noise) { return noise.tone == int(sound); });
    };
    g.put({0, 1, -4}, Block::Glass);
    play(g, 0.02f, {Controls::Break});
    check(heard(Sound::Glass) == 1 && heard(Sound::Glass) == 0, "breaking glass is heard once");
    play(g, 3, {Controls::Forward});
    const auto steps = heard(Sound::Stone);
    check(steps >= 7 && steps <= 9, "walking makes footsteps");
    play(g, 2);
    check(heard(Sound::Stone) == 0, "standing still is silent");
    for (int i = 0; i < int(Sound::Count); ++i)
    {
        const Tone& tone = toneOf(Sound(i));
        expect(tone.seconds > 0 && tone.seconds < 5 && tone.from >= 20 && tone.to >= 20 && tone.from < 15000 && tone.to < 15000 && tone.noise >= 0 && tone.noise <= 1 && tone.volume > 0 && tone.volume <= 1 && tone.times >= 1 && tone.swell > 0 && tone.swell < tone.seconds && tone.seconds * float(tone.times) < 5,
               "sound number " + std::to_string(i) + " can be heard");
    }
}

void backpack()
{
    Arena g;
    Inventory& inventory = g.player.inventory;
    inventory = {};
    bool allFit = true;
    for (int id = 1; id <= Inventory::RowLength + 3; ++id)
        allFit &= inventory.add(Block(id));
    check(allFit && inventory.stacks()[Inventory::RowLength].item == Block(Inventory::RowLength + 1), "when the first row is full, things go into the next one");

    play(g, 0.02f, {Controls::hotbarSlot(2)});
    play(g, 0.02f, {Controls::Backpack});
    check(inventory.selectedItem() == Block(Inventory::RowLength + 3), "Tab brings the next row into your hands");
    play(g, 0.02f, {Controls::hotbarSlot(0)});
    check(inventory.selectedItem() == Block(Inventory::RowLength + 1), "the number keys choose from the row in use");
    Input input;
    input.wheel = 1;
    g.tick(input);
    check(inventory.selectedSlot() == 2 * Inventory::RowLength - 1, "the wheel stays in that row");
    inventory.add(Block::Mirror);
    check(inventory.stacks()[std::size_t(inventory.rowStart() + 3)].item == Block::Mirror, "new things go into the row in use if there is room");
    for (int row = 1; row < Inventory::Rows; ++row)
        play(g, 0.02f, {Controls::Backpack});
    check(inventory.rowStart() == 0, "after the last row comes the first again");
}

void movingThings()
{
    Arena g;
    Inventory& inventory = g.player.inventory;
    inventory = {};
    inventory.put(0, {Block::Planks, 5});
    inventory.put(Inventory::RowLength + 3, {Block::Bricks, 7});
    play(g, 0.02f, {Controls::Move});
    check(inventory.slotToMove() == 0, "G marks what you hold");
    play(g, 0.02f, {Controls::Backpack});
    play(g, 0.02f, {Controls::hotbarSlot(3)});
    play(g, 0.02f, {Controls::Move});
    const auto holds = [&](int slot, Item item, int count) { return inventory.stacks()[std::size_t(slot)].item == item && inventory.stacks()[std::size_t(slot)].count == count; };
    check(holds(0, Block::Bricks, 7) && holds(Inventory::RowLength + 3, Block::Planks, 5) && inventory.slotToMove() < 0, "G again swaps it with the other slot, also between rows");
    play(g, 0.02f, {Controls::Move});
    play(g, 0.02f, {Controls::hotbarSlot(5)});
    play(g, 0.02f, {Controls::Move});
    check(holds(Inventory::RowLength + 5, Block::Planks, 5) && inventory.count(Block::Planks) == 5, "or puts it into an empty one");
    play(g, 0.02f, {Controls::Move});
    play(g, 0.02f, {Controls::Move});
    check(holds(Inventory::RowLength + 5, Block::Planks, 5) && inventory.slotToMove() < 0, "in the same slot nothing happens");
    play(g, 0.02f, {Controls::hotbarSlot(8)});
    play(g, 0.02f, {Controls::Move});
    check(inventory.slotToMove() < 0, "an empty hand has nothing to move");
}

void chests()
{
    Arena g;
    Inventory& inventory = g.player.inventory;
    inventory = {};
    inventory.put(0, {Block::Planks, 5});
    inventory.put(1, {Block::Bricks, 7});
    const Cell place = g.middle + Cell{0, 1, -2};
    g.world.set(place, Block::Chest);
    const auto holds = [&](int slot, Item item, int count) { return inventory.stacks()[std::size_t(slot)].count == count && (count == 0 || inventory.stacks()[std::size_t(slot)].item == item); };
    const auto lies = [&](std::size_t slot, Item item, int count) { const Stack stack = g.chests.contentOf(place)[slot]; return stack.count == count && (count == 0 || stack.item == item); };
    play(g, 0.02f, {Controls::Use});
    play(g, 0.1f);
    check(g.chests.opened().has_value(), "E opens a chest");
    play(g, 0.3f, {Controls::Break});
    check(lies(0, Block::Planks, 5) && holds(0, {}, 0), "a click puts what you hold into it");
    inventory.put(0, {Block::Planks, 2});
    play(g, 0.02f, {Controls::Place});
    check(lies(0, Block::Planks, 7) && holds(0, {}, 0), "the same things go together");
    play(g, 0.02f, {Controls::Break});
    check(lies(0, {}, 0) && holds(0, Block::Planks, 7), "another click takes it out again");
    play(g, 0.02f, {Controls::Break});
    play(g, 0.02f, {Controls::hotbarSlot(1)});
    play(g, 0.02f, {Controls::Break});
    check(lies(0, Block::Planks, 7) && lies(1, Block::Bricks, 7) && g.world.get(place) == Block::Chest, "each slot has its own place in it");
    play(g, 0.02f, {Controls::Use});
    play(g, 0.02f);
    check(!g.chests.opened(), "E closes it");
    play(g, 0.02f, {Controls::Break});
    g.spawn<Bomb>(place.corner() + Vec3{0.5f, 0, 1.5f}).onHit(g);
    play(g, 0.3f);
    check(g.world.get(place) == Block::Chest && lies(0, Block::Planks, 7), "a full chest can't be broken, not even by a bomb");
    g.player.health = Healthy;
    g.placePlayer({0.5f, 0, 0.5f});
    g.put({0, -1, 0}, Block::Stone);
    play(g, 0.02f, {Controls::Use});
    g.placePlayer({0.5f, 0, 12.5f});
    g.put({0, -1, 12}, Block::Stone);
    play(g, 0.05f);
    check(!g.chests.opened(), "walking away closes it too");
    g.chests.fill(place, {});
    g.placePlayer({0.5f, 0, 0.5f});
    play(g, 0.02f, {Controls::Break});
    check(g.world.get(place) != Block::Chest && g.count(Block::Chest) == 1, "an empty one can be taken along");
}

void treasure()
{
    for (const Find& find : finds())
        expect(find.item && find.least > 0 && find.most >= find.least && find.chance > 0 && find.chance <= 1, std::string(typeOf(find.item).name) + " can lie in a treasure chest");
    std::set<int> seen;
    bool never = true;
    for (int i = 0; i < 300; ++i)
    {
        const auto all = randomTreasure();
        never &= !all.empty() && all.size() <= std::size_t(Inventory::RowLength);
        for (const Stack& stack : all)
        {
            seen.insert(stack.item.id);
            for (const Find& find : finds())
                never &= !(find.item == stack.item) || (stack.count >= find.least && stack.count <= find.most);
        }
    }
    check(never && seen.size() == finds().size(), "treasure is never empty, fits into a chest, and holds everything now and then");

    Arena g;
    const Cell place = g.middle + Cell{0, 1, -2};
    g.world.set(place, Block::TreasureChest);
    play(g, 0.5f, {Controls::Break});
    check(g.world.get(place) == Block::TreasureChest, "a treasure chest can't be broken before it is opened");
    play(g, 0.02f, {Controls::Use});
    check(g.world.get(place) == Block::Chest && g.chests.opened() && !g.chests.empty(place), "opening it shows what is inside");

    // Follow the way down from the crystal of a ruin.
    Game far(5);
    std::optional<Cell> ruin;
    const Cell start = cellAt(far.player.position);
    for (int z = -240; z < 240 && !ruin; ++z)
        for (int x = -240; x < 240 && !ruin; ++x)
            for (int y = WorldGen::SeaLevel; y < 80 && !ruin; ++y)
                if (const Cell cell{start.x + x, y, start.z + z}; far.world.get(cell) == Block::Crystal && far.world.get(cell - Cell{0, 1, 0}) == Block::Ladder)
                    ruin = cell;
    check(ruin.has_value(), "there is a ruin with a way down not far away");
    if (!ruin)
        return;
    far.settings.set(Option::Danger, 0);
    far.dig(*ruin);
    far.player.respawnAt(ruin->corner() + Vec3{0.5f, 0, 0.5f});
    far.player.yaw = Pi;
    far.player.pitch = -1.3f;
    play(far, 1.7f, {Controls::Forward});
    far.player.pitch = -0.9f;
    play(far, 0.1f);
    const bool ahead = far.player.target && far.world.get(far.player.target->cell) == Block::TreasureChest;
    check(ahead && far.player.position.y < float(ruin->y) - 5, "climbing down leads to a treasure chest");
}

// A pool in the arena, with its surface at the height of the floor plus `deep`.
void fillPool(Arena& g, int deep)
{
    for (int y = 0; y <= deep; ++y)
        for (int z = -20; z <= 20; ++z)
            for (int x = -20; x <= 20; ++x)
            {
                const bool wall = std::abs(x) == 20 || std::abs(z) == 20;
                g.put({x, y, z}, wall ? Block::Glass : y < deep ? Block::Water : Block::Air);
            }
}

void boats()
{
    Arena g;
    g.player.inventory.put(0, {Thing::Boat, 2});
    g.player.inventory.select(0);
    g.player.pitch = -0.5f;
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Boat) == 2 && countOf<Boat>(g) == 0, "a boat needs water");
    fillPool(g, 3);
    g.placePlayer({0.5f, 1.6f, 0.5f});
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Boat) == 1 && countOf<Boat>(g) == 1, "on water it can be set down");
    Boat* boat = nullptr;
    for (const auto& entity : g.entities)
        if (auto* found = dynamic_cast<Boat*>(entity.get()))
            boat = found;
    if (!boat)
        return;
    play(g, 2);
    const auto surface = [&] { return float(g.middle.y) + 3; };
    check(std::abs(boat->position.y - surface()) < 0.3f, "it floats on the surface");

    boat->position = g.middle.corner() + Vec3{0.5f, 2.9f, 10.5f};
    boat->velocity = {};
    g.player.respawnAt(boat->position + Vec3{0, 0, 2});
    g.player.yaw = 0;
    g.player.pitch = -0.7f;
    play(g, 0.02f, {Controls::Use});
    check(g.player.vehicle == boat, "E gets in");
    g.player.pitch = 0;
    const float from = g.where().z;
    play(g, 2, {Controls::Forward});
    check(from - g.where().z > 8 && std::abs(boat->position.y - surface()) < 0.3f && length(boat->position - g.player.position) < 1, "it carries you across the water, faster than swimming");
    play(g, 3, {Controls::Forward});
    check(g.where().z > -19 && !g.world.overlapsSolid(boat->bounds()), "the shore stops it");
    play(g, 0.3f, {Controls::Break});
    check(!boat->gone && g.player.vehicle == boat, "you can't take it away while you sit in it");
    play(g, 0.02f, {Controls::Jump});
    play(g, 0.1f);
    check(!g.player.vehicle && g.where().y > 2.8f, "Space gets out");
    play(g, 2);
    check(g.player.inWater, "and then you swim");
    g.player.respawnAt(boat->position + Vec3{0, 0, 2});
    g.player.yaw = 0;
    g.player.pitch = -0.7f;
    play(g, 0.02f, {Controls::Use});
    play(g, 0.02f, {Controls::Respawn});
    play(g, 0.1f);
    check(!g.player.vehicle, "going home leaves it behind");
    const Vec3 left = boat->position, away = left + Vec3{3000, 0, 0};
    g.world.loadAround(away);
    g.player.respawnAt(g.world.standingPlace(away));
    play(g, 2);
    g.world.loadAround(left);
    g.player.respawnAt(left);
    play(g, 0.5f);
    check(length(boat->position - left) < 0.2f, "it waits where you left it, however far you go");
    g.player.respawnAt(boat->position + Vec3{0, 0, 2});
    play(g, 0.02f, {Controls::Break});
    check(countOf<Boat>(g) == 0 && g.count(Thing::Boat) == 2, "hitting it puts it back into the backpack");
}

void gliding()
{
    Arena g;
    g.player.inventory.put(0, {Thing::Glider, 1});
    g.player.inventory.select(0);
    play(g, 0.02f, {Controls::Jump});
    bool opened = false;
    for (int i = 0; i < 80; ++i)
    {
        play(g, 0.01f);
        opened |= g.player.gliding;
    }
    check(g.player.onGround && !opened, "a jump is too low for a glider");
    g.placePlayer({0.5f, 14, 25.5f});
    play(g, 1);
    check(g.player.gliding && g.player.velocity.y > -2.5f, "holding one, you sink slowly");
    play(g, 2, {Controls::Forward});
    check(g.where().z < 25.5f - 14, "and sail forward");
    play(g, 5);
    check(g.player.onGround && !g.player.gliding && g.player.health == Healthy, "it lands softly");
    g.placePlayer({0.5f, 14, 0.5f});
    play(g, 0.5f);
    play(g, 0.02f, {Controls::hotbarSlot(5)});
    play(g, 1.5f);
    check(g.player.onGround && g.player.health < Healthy, "letting go of it is a bad idea");
}

void levels()
{
    Arena g;
    Progress& progress = g.progress;
    check(progress.level() == 0 && progress.points() == 0 && !progress.learn(Skill::Speed), "you start without a level");
    const int first = Experience::neededFor(1), second = Experience::neededFor(2);
    progress.gain(g, first - 1);
    check(progress.level() == 0 && progress.towardsNext() > 0.9f && progress.towardsNext() < 1, "a level takes some experience");
    progress.gain(g, 1);
    check(progress.level() == 1 && progress.points() == 1 && progress.towardsNext() == 0, "then you reach it and get a point");
    progress.gain(g, second);
    check(progress.level() == 2 && second > first, "the next one takes more");

    const auto shows = [&](const std::string& text)
    {
        Scene scene;
        g.draw(scene, 0);
        return std::any_of(scene.hud.begin(), scene.hud.end(), [&](const HudItem& item) { return item.text.find(text) != std::string::npos; });
    };
    check(shows("Level 2") && shows("2 points"), "the screen shows it");
    const Cell wall{0, 1, -2};
    g.put(wall, Block::Bricks);
    play(g, 0.02f, {Controls::Craft});
    play(g, 0.02f, {Controls::Skills});
    play(g, 0.02f);
    check(progress.isOpen() && !g.crafting.isOpen() && shows("Strong heart") && shows("10 health  >  12 health"), "K shows the skills, and closes other lists");
    const int slot = g.player.inventory.selectedSlot();
    Input wheel;
    wheel.wheel = -1;
    g.tick(wheel);
    check(progress.selectedSkill() == Skill(1) && g.player.inventory.selectedSlot() == slot, "the wheel chooses one");
    play(g, 0.5f, {Controls::Break});
    check(progress.steps(Skill(1)) == 1 && progress.points() == 1 && g.at(wall) == Block::Bricks, "a click improves it once, and breaks nothing");
    play(g, 0.02f, {Controls::Map});
    play(g, 0.02f);
    check(!progress.isOpen() && g.map.isOpen(), "opening the map closes the list");
    play(g, 0.02f, {Controls::Map});

    progress.gain(g, 100000);
    int all = 0;
    for (int i = 0; i < int(Skill::Count); ++i)
    {
        const SkillType& type = typeOf(Skill(i));
        expect(type.name && type.does && type.step > 0 && type.most > 0, "every skill can be improved");
        int steps = progress.steps(Skill(i));
        while (progress.learn(Skill(i)))
            ++steps;
        all += steps == type.most && progress[Skill(i)] > type.usual;
    }
    check(all == int(Skill::Count) && progress.points() == 0, "each skill has an end, and then no points are left over");
}

void experience()
{
    Arena g;
    auto gained = [&, before = 0]() mutable { return g.progress.experience - std::exchange(before, g.progress.experience); };
    g.goal = int(goals().size());
    const Cell spot = g.middle + Cell{3, 0, 3};
    for (const Block block : {Block::CoalOre, Block::GoldOre, Block::RipeWheat})
    {
        g.world.set(spot, block);
        g.dig(spot);
        expect(gained() == typeOf(block).experience && typeOf(block).experience > 0, std::string(typeOf(block).name) + " gives experience");
    }
    for (int i = 0; i < int(Block::Count); ++i)
        expect(typeOf(Block(i)).experience == 0 || typeOf(Block(i)).drops, std::string(typeOf(Block(i)).name) + " can't be placed and broken again and again for experience");
    g.world.set(spot, Block::Stone);
    g.dig(spot);
    check(gained() == 0, "ordinary blocks give none, ores and harvests do");
    g.spawn<Slime>(g.player.position).onHit(g);
    check(gained() == Experience::Slime, "a slime does");
    Sheep& sheep = g.spawn<Sheep>(g.player.position);
    sheep.onHit(g);
    sheep.onHit(g);
    check(gained() == Experience::Wool, "a sheep does while it has wool");
    g.world.set(spot, Block::TreasureChest);
    typeOf(Block::TreasureChest).onUse(g, spot);
    g.chests.close();
    check(gained() == Experience::Treasure && g.world.get(spot) == Block::Chest, "treasure does, once");
    g.goal = 0;
    g.give(Block::Wood, 3);
    play(g, 0.05f);
    check(gained() == Experience::Goal, "and so do goals");
}

void skills()
{
    Arena g;
    g.goal = int(goals().size());
    const auto most = [&](Skill skill) { g.progress.restore(skill, 100); };
    const auto run = [&] { g.placePlayer({0.5f, 0, 20.5f}); g.player.yaw = 0; g.player.pitch = 0; play(g, 0.5f, {Controls::Forward}); const float from = g.where().z; play(g, 2, {Controls::Forward}); return from - g.where().z; };
    const auto jump = [&] { g.placePlayer({0.5f, 0, 0.5f}); float top = 0; play(g, 0.02f, {Controls::Jump}); for (int i = 0; i < 100; ++i) { play(g, 0.01f); top = std::max(top, g.where().y); } return top; };
    const auto fall = [&](float height) { g.player.health = Healthy; g.player.sinceHurt = 5; g.placePlayer({0.5f, height, 0.5f}); play(g, 1.5f); return Healthy - g.player.health; };

    const float slow = run(), low = jump(), hard = fall(8);
    most(Skill::Speed);
    most(Skill::Jumping);
    most(Skill::Landing);
    check(run() > slow * 1.3f, "swift feet run faster");
    const float high = jump();
    check(low > 1 && low < 2 && high > 2 && high < 3, "strong legs jump two blocks instead of one");
    check(hard > 1 && fall(8) == 0 && fall(14) > 1, "a soft landing is less hard, but has its limits");
    g.player.inventory.put(9, {Thing::Glider, 1});
    g.player.inventory.select(9);
    g.placePlayer({0.5f, 0, 0.5f});
    bool glided = false;
    play(g, 0.02f, {Controls::Jump});
    for (int i = 0; i < 120; ++i)
    {
        play(g, 0.01f);
        glided |= g.player.gliding;
    }
    check(!glided, "a high jump is still too low for a glider");

    g.player.inventory = {};
    g.player.pitch = 0;
    g.put({0, 1, -6}, Block::Chest);
    g.placePlayer({0.5f, 0, 0.5f});
    play(g, 0.02f, {Controls::Use});
    const bool tooFar = !g.chests.opened();
    most(Skill::Reach);
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Use});
    play(g, 0.1f);
    check(tooFar && g.chests.opened(), "long arms open a chest further away");
    g.chests.close();

    most(Skill::Health);
    g.player.health = Healthy;
    g.player.sinceHurt = 100;
    play(g, 5);
    const float usual = g.player.health - Healthy;
    most(Skill::Healing);
    play(g, 5);
    check(usual > 1.5f && usual < 2.5f && g.player.health - Healthy - usual > 2 * usual, "a strong heart holds more health, and it can come back faster");
    play(g, 20);
    check(g.player.health == g.progress[Skill::Health] && g.player.health == 20, "until it is full");
    Scene scene;
    scene.screenWidth = 1280;
    scene.screenHeight = 720;
    g.draw(scene, 0);
    check(std::count_if(scene.hud.begin(), scene.hud.end(), [](const HudItem& item) { return item.color.r == 225 && item.color.g == 60; }) == 20, "all of it can be seen");

    const auto dig = [&](Block block, Item item) { g.player.inventory = {}; for (int i = 0; i < 200; ++i) { g.put({5, 0, 5}, block); g.dig(g.middle + Cell{5, 0, 5}); } return g.count(item); };
    const int plain = dig(Block::CoalOre, Thing::Coal);
    most(Skill::Luck);
    const int lucky = dig(Block::CoalOre, Thing::Coal), stone = dig(Block::Stone, Block::Stone);
    check(plain == 200 && lucky > 250 && lucky < 350 && stone == 200, "a lucky hand gets more out of ores, but does not double blocks");
}

void ladders()
{
    Arena g;
    for (int z = -28; z <= -2; ++z)
        for (int x = -28; x <= 28; ++x)
            for (int y = 0; y < 6; ++y)
                g.put({x, y, z}, Block::Stone);
    for (int y = 0; y < 6; ++y)
        g.put({0, y, -1}, Block::Ladder);
    play(g, 0.5f, {Controls::Forward});
    check(std::abs(g.where().y) < 0.01f && g.where().z < -0.6f, "you can walk into a ladder");
    play(g, 0.8f, {Controls::Jump});
    const float high = g.where().y;
    play(g, 2);
    check(high > 1.5f && std::abs(g.where().y - high) < 0.3f, "Space climbs it, and you hold on when you let go");
    g.player.pitch = -1.2f;
    play(g, 0.4f, {Controls::Forward});
    check(g.where().y < high - 0.7f, "looking down and walking climbs down");
    g.player.pitch = 0;
    play(g, 3, {Controls::Jump, Controls::Forward});
    check(g.where().y >= 6 && g.where().z < -2.5f && g.player.health == Healthy, "at the top you step off");

    g.placePlayer({0.5f, 0, 3.5f});
    g.player.yaw = Pi;
    g.player.inventory.put(0, {Block::Ladder, 5});
    g.player.inventory.select(0);
    for (int y = 0; y < 3; ++y)
        g.put({0, y, 4}, Block::Stone);
    play(g, 0.02f, {Controls::Place});
    play(g, 0.5f);
    check(g.at({0, 1, 3}) == Block::Ladder && g.count(Block::Ladder) == 4, "a ladder fits where you stand");
    play(g, 0.02f, {Controls::Place});
    play(g, 0.5f);
    check(g.count(Block::Ladder) == 4 && g.at({0, 1, 3}) == Block::Ladder, "but not a second one in the same place");
    g.placePlayer({0.5f, 0, 1.5f});
    play(g, 0.02f, {Controls::Break});
    check(g.at({0, 1, 3}) == Block::Air && g.count(Block::Ladder) == 5, "it can be taken down again");
}

void oresInTheGround()
{
    const WorldGen generator(3);
    std::map<Block, int> found;
    bool right = true;
    constexpr int Pieces = 100;
    for (int i = 0; i < Pieces; ++i)
    {
        const Chunk chunk = generator.generate({(i % 10) * 160, 0, (i / 10) * 160});
        for (const Cell cell : chunk.used())
            for (const Ore& ore : ores())
                if (chunk.get(cell) == ore.block)
                {
                    ++found[ore.block];
                    right &= cell.y > ore.lowest - ore.size && cell.y < ore.highest + ore.size;
                }
    }
    for (const Ore& ore : ores())
    {
        std::printf("      %s: %.1f blocks in each piece of land\n", typeOf(ore.block).name, double(found[ore.block]) / Pieces);
        check(found[ore.block] > Pieces, std::string(typeOf(ore.block).name) + " can be found");
        check(typeOf(ore.block).drops && ore.lowest < ore.highest, "and gives something useful");
    }
    check(right, "only as high and as deep as the table says");
}

void bombs()
{
    Arena g;
    for (int y = -4; y < -1; ++y)
        for (int z = -28; z <= 28; ++z)
            for (int x = -28; x <= 28; ++x)
                g.put({x, y, z}, Block::Dirt);
    g.put({0, -2, -9}, Block::Bedrock);
    Sheep& sheep = g.spawn<Sheep>(g.middle.corner() + Vec3{2.5f, 0, -8.5f});
    Bomb& bomb = g.spawn<Bomb>(g.middle.corner() + Vec3{0.5f, 0, -8.5f});
    g.player.inventory = {};
    play(g, 2.5f);
    check(!bomb.gone && g.at({0, -1, -9}) == Block::Stone, "a bomb takes a moment");
    sheep.position = g.middle.corner() + Vec3{2.5f, 0, -8.5f};
    play(g, 0.6f);
    check(g.at({0, -1, -9}) == Block::Air && g.at({1, -2, -9}) == Block::Air && g.at({0, -1, -13}) == Block::Stone, "and blows a hole into the ground");
    check(g.at({0, -2, -9}) == Block::Bedrock, "but not into bedrock");
    check(g.count(Block::Stone) > 8 && g.count(Block::Dirt) > 8, "you get what was there");
    check(g.count(Block::Wool) == 2, "creatures feel it too");
    check(g.player.health == Healthy && countOf<Sparks>(g) == 1, "from far away it is only pretty");
    play(g, 1);
    check(countOf<Sparks>(g) == 0 && countOf<Bomb>(g) == 0, "nothing is left of it");

    g.player.inventory.put(0, {Thing::Bomb, 2});
    g.player.inventory.select(0);
    g.placePlayer({0.5f, 0, 10.5f});
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Bomb) == 1 && countOf<Bomb>(g) == 1, "you can throw them");
    play(g, 5);
    check(g.player.health == Healthy, "far enough not to get hurt");
    g.spawn<Bomb>(g.player.position + Vec3{2, 0, 0});
    g.spawn<Bomb>(g.player.position + Vec3{4, 0, 0}).onHit(g);
    play(g, 0.5f);
    check(countOf<Bomb>(g) == 0, "one sets off the next");
    check(g.player.health < Healthy - 3, "standing next to one hurts");

    Arena sea;
    for (int y = -8; y < 5; ++y)
        for (int z = 6; z <= 20; ++z)
            for (int x = -7; x <= 7; ++x)
                sea.put({x, y, z}, y < 0 || std::abs(x) == 7 || z == 6 || z == 20 ? Block::Stone : Block::Water);
    sea.spawn<Bomb>(sea.middle.corner() + Vec3{0.5f, 0, 13.5f});
    play(sea, 3.5f);
    int water = 0, air = 0;
    for (int y = -4; y < 4; ++y)
        for (int z = 8; z <= 18; ++z)
            for (int x = -5; x <= 5; ++x)
            {
                water += y < 0 && sea.at({x, y, z}) == Block::Water;
                air += sea.at({x, y, z}) == Block::Air;
            }
    check(water > 20 && air == 0, "a hole under water fills with it");
}

void fireworks()
{
    Arena g;
    g.player.inventory.put(0, {Thing::Firework, 2});
    g.player.inventory.select(0);
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Firework) == 1 && countOf<Firework>(g) == 1, "a firework can be lit");
    play(g, 1.8f);
    check(countOf<Firework>(g) == 0 && countOf<Sparks>(g) == 1, "it bursts into sparks");
    const auto lights = [&]
    {
        Scene scene;
        g.draw(scene, 0);
        return std::count_if(scene.lights.begin(), scene.lights.end(), [&](const Light& light) { return light.position.y > float(g.middle.y) + 8; });
    };
    check(lights() == 1, "high up, and lights up the land");
    play(g, 2.5f);
    check(countOf<Sparks>(g) == 0 && lights() == 0, "which fade");
    for (int z = -3; z <= 3; ++z)
        for (int x = -3; x <= 3; ++x)
            g.put({x, 4, z}, Block::Stone);
    play(g, 0.02f, {Controls::Place});
    play(g, 0.6f);
    check(countOf<Sparks>(g) == 1 && g.at({0, 4, 0}) == Block::Stone, "under a roof it bursts right there");
}

void map()
{
    Arena g;
    const auto picture = [&]
    {
        Scene scene;
        scene.screenWidth = 1280;
        scene.screenHeight = 720;
        g.draw(scene, 0);
        return scene.hud;
    };
    const auto shows = [&](const std::string& text)
    {
        const auto hud = picture();
        return std::any_of(hud.begin(), hud.end(), [&](const HudItem& item) { return item.text.find(text) != std::string::npos; });
    };
    const auto spots = [&](Block block) // of exactly this colour, so only where the land is flat
    {
        const Color wanted = toScreen(typeOf(block).look.color);
        const auto hud = picture();
        return std::count_if(hud.begin(), hud.end(), [&](const HudItem& item) { return item.w == 4 && item.color.r == wanted.r && item.color.g == wanted.g && item.color.b == wanted.b; });
    };
    check(!shows("Blocks to home"), "the map is closed at first");
    play(g, 0.1f, {Controls::Map});
    check(shows("Blocks to home: 0") && spots(Block::Stone) > 100, "M shows the land around you");
    g.placePlayer({20.5f, 0, 0.5f});
    play(g, 0.02f);
    check(shows("Blocks to home: 20"), "and how far home is");
    const auto before = spots(Block::Snow);
    for (int z = -28; z <= 28; ++z)
        for (int x = -28; x <= 28; ++x)
            g.put({x, 0, z}, Block::Snow);
    play(g, 1.2f);
    check(spots(Block::Snow) > before + 100, "it shows what has been built");
    g.placePlayer({0.5f, 1, 0.5f});
    g.player.pitch = -1.5f;
    play(g, 0.5f, {Controls::Break});
    check(g.at({0, 0, 0}) == Block::Snow, "your hands rest while you look at it");
    play(g, 0.02f, {Controls::Map});
    check(!shows("Blocks to home"), "M closes it");
}

void goalsInOrder()
{
    std::set<std::string> texts;
    Game untouched(7);
    untouched.goal = int(goals().size());
    play(untouched, 1);
    for (const Goal& goal : goals())
    {
        expect(goal.text && texts.insert(goal.text).second, "every goal has its own text");
        expect(!goal.reached(untouched), std::string("\"") + goal.text + "\" is not reached before you do anything");
    }
    check(true, std::to_string(goals().size()) + " goals looked at");

    Arena g;
    const auto shows = [&](const std::string& text)
    {
        Scene scene;
        g.draw(scene, 0);
        return std::any_of(scene.hud.begin(), scene.hud.end(), [&](const HudItem& item) { return item.text.find(text) != std::string::npos; });
    };
    play(g, 15);
    check(g.goal == 0 && shows(goals()[0].text), "the first goal is shown");
    g.give(Block::Wood, 3);
    play(g, 0.1f);
    check(g.goal == 1 && shows("Done: ") && shows(std::string("Goal: ") + goals()[1].text), "reaching it brings the next one");
    g.goal = int(goals().size());
    play(g, 8);
    check(!shows("Goal: "), "after the last one there are none");
}

void nature()
{
    const auto heard = [](Game& g, float seconds)
    {
        std::set<int> sounds;
        for (float t = 0; t < seconds; ++t)
        {
            play(g, 1);
            Scene scene;
            g.draw(scene, 0);
            for (const Scene::Noise& noise : scene.sounds)
                sounds.insert(noise.tone);
        }
        return sounds;
    };
    Game g(21);
    const Biome& here = *g.world.generator.groundAt(cellAt(g.player.position).x, cellAt(g.player.position).z).biome;
    g.dayNight.setHour(10);
    const auto day = heard(g, 25);
    g.dayNight.setHour(20);
    const auto night = heard(g, 25);
    check(day.contains(int(here.byDay)) && night.contains(int(here.atNight)), std::string("the ") + here.name + " sounds different by day and at night");

    Arena deep;
    deep.placePlayer({0.5f, 8.f - float(deep.middle.y), 0.5f});
    deep.world.set(cellAt(deep.player.position), Block::Air);
    deep.world.set(cellAt(deep.player.position) + Cell{0, 1, 0}, Block::Air);
    check(heard(deep, 25).contains(int(Sound::Drip)), "deep down you hear drops falling");
}

void bed()
{
    Arena g;
    for (const Cell cell : {Cell{5, 3, 5}, Cell{5, 3, 4}, Cell{5, 3, 6}}) // a roof
        g.put(cell, Block::Planks);
    g.put({5, 0, 4}, Block::Bed);
    g.placePlayer({5.5f, 0, 5.9f});
    g.player.yaw = 0;
    g.player.pitch = -0.6f;
    const auto pressUse = [&] { play(g, 0.1f); play(g, 0.02f, {Controls::Use}); };

    g.dayNight.setHour(14);
    pressUse();
    check(g.dayNight.hour() < 14.5f && length(g.home - g.player.position) < 0.1f, "by day a bed only becomes your home");
    g.placePlayer({-10.5f, 0, 9.5f});
    play(g, 0.1f, {Controls::Respawn});
    play(g, 0.3f);
    check(std::abs(g.where().x - 5.5f) < 0.1f && std::abs(g.where().z - 5.9f) < 0.1f && g.where().y < 0.1f, "going home leads to the bed, not onto the roof above it");

    g.player.yaw = 0;
    g.player.pitch = -0.6f;
    g.player.health = 4;
    g.dayNight.setHour(22);
    g.spawn<Shade>(g.middle.corner() + Vec3{5.5f, 1, 13.5f});
    pressUse();
    check(g.dayNight.dark(), "nobody sleeps next to a shade");
    g.put({3, 0, 6}, Block::Lamp);
    pressUse();
    check(std::abs(g.dayNight.hour() - 7) < 0.1f && g.player.health == Healthy, "next to a lamp you sleep until the morning and wake up healthy");

    g.world.remove(cellAt(g.home) + Cell{0, -1, 0});
    play(g, 0.1f, {Controls::Respawn});
    play(g, 0.5f);
    check(!g.world.overlapsSolid(g.player.bounds()), "a home that was dug away is no trap");
}

void growing()
{
    Arena g;
    const Cell spot{0, -1, -2}, covered{8, -1, 8}, beside{-8, -1, -8};
    g.put(spot, Block::Dirt);
    g.player.inventory = {};
    g.player.inventory.put(0, {Thing::Seeds, 5});
    g.player.pitch = -0.8f;
    play(g, 0.05f, {Controls::Place});
    check(g.at(spot) == Block::SeededSoil && g.count(Thing::Seeds) == 4, "seeds go into the ground");
    g.player.pitch = 0;
    play(g, 0.05f, {Controls::Place});
    check(g.count(Thing::Seeds) == 4, "and nowhere else");

    g.put(covered, Block::SeededSoil);
    g.put(covered + Cell{0, 5, 0}, Block::Glass);
    g.put(beside, Block::Dirt);
    g.put(beside + Cell{1, 0, 0}, Block::Grass);
    g.placePlayer({0.5f, 0, -1.5f}); // on top of the seeds
    g.letTimePass(900);
    check(g.at(spot) == Block::SeededSoil && !g.world.overlapsSolid(g.player.bounds()), "nothing grows into the player");
    g.placePlayer({10.5f, 0, 0.5f});
    g.letTimePass(900);
    check(g.at(spot + Cell{0, 1, 0}) == Block::Wood && g.at(spot + Cell{0, 3, 0}) == Block::Wood, "a tree grows after a while");
    check(g.at(covered) == Block::SeededSoil && g.at(covered + Cell{0, 1, 0}) == Block::Air, "but not under a roof");
    check(g.at(beside) == Block::Grass, "grass spreads over dirt");

    Game untouched(3);
    untouched.letTimePass(3600);
    check(untouched.world.editedLand().empty(), "untouched land stays as it was made");

    g.player.inventory = {};
    g.placePlayer({0.5f, 0, 10.5f});
    for (int i = 0; i < 100; ++i)
    {
        g.put({0, 1, 6}, Block::Leaves);
        play(g, 0.02f);
        play(g, 0.02f, {Controls::Break});
        play(g, 0.25f);
    }
    check(g.count(Block::Leaves) == 100 && g.count(Thing::Seeds) > 5 && g.count(Thing::Seeds) < 50, "leaves sometimes give seeds");
}

void smallPlants()
{
    Arena g;
    Inventory& inventory = g.player.inventory;
    inventory = {};
    const Cell ground{0, -1, -2}, spot{0, 0, -2};
    const auto lookDown = [&] { g.placePlayer({0.5f, 0, 0.5f}); g.player.yaw = 0; g.player.pitch = -0.8f; };
    g.put(ground, Block::Grass);
    g.put(spot, Block::Poppy);
    g.placePlayer({0.5f, 0, 0.5f});
    g.player.pitch = 0;
    play(g, 1.2f, {Controls::Forward});
    check(g.where().z < -3 && g.at(spot) == Block::Poppy, "you can walk through flowers");
    lookDown();
    play(g, 0.02f, {Controls::Break});
    check(g.at(spot) == Block::Air && g.at(ground) == Block::Grass && g.count(Block::Poppy) == 1, "and pick them");
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Place});
    check(g.at(spot) == Block::Poppy && g.count(Block::Poppy) == 0, "a flower can be planted again");
    inventory.put(1, {Block::Bricks, 5});
    inventory.select(1);
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Place});
    check(g.at(spot) == Block::Bricks && g.count(Block::Bricks) == 4 && g.count(Block::Poppy) == 1, "a block takes its place, and you get the flower back");
    g.put(spot, Block::Dandelion);
    g.dig(g.middle + ground);
    check(g.at(spot) == Block::Air && g.count(Block::Dandelion) == 1, "without ground it comes loose");
    g.put({0, 0, -3}, Block::Bricks);
    inventory = {};
    inventory.put(0, {Block::Poppy, 1});
    inventory.select(0);
    g.put(ground, Block::Air);
    g.player.pitch = -0.35f;
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Place});
    check(g.count(Block::Poppy) == 1, "it can't be planted in the air");

    inventory = {};
    int wheat = 0;
    for (int i = 0; i < 200; ++i)
    {
        g.put({4, 0, 4}, Block::TallGrass);
        g.dig(g.middle + Cell{4, 0, 4});
        wheat = g.count(Thing::Wheat);
    }
    check(wheat > 15 && wheat < 80 && g.count(Block::TallGrass) == 0, "tall grass sometimes gives wheat");
}

void farming()
{
    Arena g;
    Inventory& inventory = g.player.inventory;
    inventory = {};
    inventory.put(0, {Thing::Wheat, 2});
    const Cell ground{0, -1, -2}, spot{0, 0, -2};
    g.player.pitch = -0.8f;
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Wheat) == 2, "wheat does not grow on stone");
    g.put(ground, Block::Dirt);
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Place});
    check(g.at(spot) == Block::YoungWheat && g.count(Thing::Wheat) == 1, "but on dirt");
    g.letTimePass(1200);
    check(g.at(spot) == Block::RipeWheat, "it ripens after a while");
    play(g, 0.3f);
    play(g, 0.02f, {Controls::Break});
    check(g.at(spot) == Block::Air && g.count(Thing::Wheat) == 4, "and gives more than was sown");

    inventory.select(0);
    g.placePlayer({0.5f, 0, 0.5f});
    Sheep& sheep = g.spawn<Sheep>(g.middle.corner() + Vec3{0.5f, 0, 10.5f});
    play(g, 6);
    const float near = length(sheep.position - g.player.position);
    check(sheep.following && near > 1 && near < 3, "a sheep comes to whoever holds wheat, but not too close");
    g.placePlayer({12.5f, 0, 6.5f});
    play(g, 8);
    check(length(sheep.position - g.player.position) < 3, "and follows");
    inventory.select(5);
    play(g, 0.1f);
    check(!sheep.following, "until you put it away");
    inventory.select(0);
    g.placePlayer({-34.5f, 0, 6.5f}); // beyond the edge, on a pillar
    for (int y = -20; y < 0; ++y)
        g.put({-35, y, 6}, Block::Stone);
    sheep.position = g.middle.corner() + Vec3{-24.5f, 0, 6.5f};
    play(g, 6);
    check(sheep.position.y > float(g.middle.y) - 0.1f, "but never over an edge");

    for (const auto& [food, health] : {std::pair{Thing::Bread, 5}, std::pair{Thing::FriedFish, 7}})
    {
        inventory = {};
        inventory.put(0, {food, 1});
        g.player.sinceHurt = 0;
        g.player.health = 2;
        play(g, 0.02f, {Controls::Place});
        play(g, 0.3f);
        check(std::abs(g.player.health - 2 - float(health)) < 0.1f && g.count(food) == 0, std::string(typeOf(food).name) + " is healthier than raw fish");
    }
}

void wildPlants()
{
    const WorldGen land(5);
    std::map<Block, int> found;
    bool standing = true;
    for (int z = -12; z < 12; ++z)
        for (int x = -12; x < 12; ++x)
        {
            const Chunk chunk = land.generate({x * 16, 0, z * 16});
            for (const Cell cell : chunk.used())
                if (typeOf(chunk.get(cell)).plant)
                {
                    ++found[chunk.get(cell)];
                    standing &= chunk.get(cell - Cell{0, 1, 0}) == Block::Grass;
                }
        }
    check(standing, "grass and flowers only stand on grass");
    check(found[Block::TallGrass] > 500 && found[Block::Poppy] > 20 && found[Block::Dandelion] > 20 && found[Block::TallGrass] > 5 * found[Block::Poppy], "there is much grass and there are some flowers");
    check(!found.contains(Block::RipeWheat) && !found.contains(Block::YoungWheat), "wheat has to be sown");
    for (const Biome& biome : biomes())
    {
        float all = 0;
        bool plants = true;
        for (const Share& share : biome.cover)
        {
            all += share.chance;
            plants &= share.chance == 0 || typeOf(share.block).plant;
        }
        expect(plants && all < 0.5f, std::string(biome.name) + " leaves room between its small plants");
    }
}

void weather()
{
    const auto standIn = [](Game& g, const std::string& biome)
    {
        for (int r = 0; r < 6000; r += 40)
            for (float a = 0; a < 6.2f; a += 0.4f)
            {
                const Vec3 place = g.startPosition + directionFrom(a, 0) * float(r);
                if (const auto ground = g.world.generator.groundAt(int(place.x), int(place.z)); ground.biome->name == biome && ground.height > 36)
                {
                    g.world.loadAround(place);
                    g.player.respawnAt(g.world.standingPlace(place));
                    return true;
                }
            }
        return false;
    };
    Arena g;
    g.dayNight.setHour(12);
    Scene dry, wet;
    g.draw(dry, 0);
    g.weather.set(true, 1000);
    play(g, 12);
    g.draw(wet, 0);
    const bool heard = std::any_of(wet.sounds.begin(), wet.sounds.end(), [](const Scene::Noise& noise) { return noise.tone == int(Sound::Rain); });
    check(dry.sky.rain == 0 && wet.sky.rain == 1 && wet.sky.snow == 0 && length(wet.sky.sunColor) < length(dry.sky.sunColor) * 0.5f && heard, "when it rains the sky turns grey and you hear it");

    check(standIn(g, "Snowfield"), "there is a snowfield");
    play(g, 12);
    Scene cold;
    g.draw(cold, 0);
    check(cold.sky.snow == 1 && cold.sky.rain == 0, "where it is cold it snows");
    check(standIn(g, "Desert"), "there is a desert");
    play(g, 12);
    Scene desert;
    g.draw(desert, 0);
    check(desert.sky.snow == 0 && desert.sky.rain == 0, "in the desert it stays dry");

    Weather alone;
    int wetHours = 0;
    for (int i = 0; i < 10000; ++i)
    {
        alone.pass(30);
        wetHours += alone.wet();
    }
    check(wetHours > 1000 && wetHours < 4000, "it rains now and then, not all the time");
}

void settings()
{
    for (int i = 0; i < int(Option::Count); ++i)
    {
        const OptionType& type = typeOf(Option(i));
        expect(type.low <= type.usual && type.usual <= type.high && type.step > 0 && type.low < type.high, std::string(type.name) + " has sensible limits");
    }
    const auto press = [](Game& g, Button button)
    {
        Input input;
        input.justPressed[button.id] = true;
        g.whilePaused(input);
    };
    const auto folder = std::filesystem::temp_directory_path() / ("cppGame-settings-" + std::to_string(std::random_device{}()));
    {
        Game g(5, folder / "5.world");
        check(g.settings.selectedOption() == Option::MouseSpeed && g.settings[Option::MouseSpeed] == 100, "settings start with their usual values");
        press(g, Controls::MenuMore);
        press(g, Controls::MenuUp);
        check(g.settings.selectedOption() == Option::Danger, "the list goes round");
        press(g, Controls::MenuLess);
        press(g, Controls::MenuLess);
        check(g.settings[Option::Danger] == 0 && g.settings.describe(Option::Danger) == "off", "values stay within their limits");

        const float yaw = g.player.yaw;
        play(g, 0.02f, {}, 100);
        check(std::abs(g.player.yaw - yaw - 110 * Controls::MouseSensitivity) < 1e-4f, "the mouse speed changes how fast you turn");
        g.dayNight.setHour(0);
        g.spawn<Shade>(g.player.position + Vec3{0, 0, 10});
        play(g, 40);
        check(std::none_of(g.entities.begin(), g.entities.end(), [](const auto& e) { return dynamic_cast<Shade*>(e.get()); }), "without danger there are no shades");
    }
    {
        Game g(6, folder / "6.world");
        check(g.settings[Option::MouseSpeed] == 110 && g.settings[Option::Danger] == 0, "settings are remembered, for every world");
    }
    std::ofstream(folder / "settings.txt") << "1e30 \"Volume\"\n40 \"Something old\"\nnan \"View angle\"\nrubbish";
    Game g(6, folder / "6.world");
    check(g.settings[Option::Volume] == 100 && g.settings[Option::ViewAngle] == 75, "a damaged settings file does no harm");
    std::filesystem::remove_all(folder);
}

void doors()
{
    Arena g;
    const Cell low{0, 0, -2}, high{0, 1, -2};
    for (int y = 0; y < 3; ++y) // a wall with a doorway
        for (int x = -28; x <= 28; ++x)
            g.put({x, y, -2}, x == 0 && y < 2 ? Block::Door : Block::Bricks);
    play(g, 1.5f, {Controls::Forward});
    check(g.where().z > -1, "a closed door is in the way");
    play(g, 0.02f, {Controls::Use});
    check(g.at(low) == Block::OpenDoor && g.at(high) == Block::OpenDoor, "both halves open together");
    play(g, 0.3f, {Controls::Forward});
    check(g.where().z < -1.2f && g.where().z > -2.5f, "and let you in");
    play(g, 0.02f);
    check(!g.player.target || g.player.target->distance > 0, "standing in a doorway you can look out of it");
    g.placePlayer({0.5f, 0, -1.5f});
    g.player.pitch = -1.5f;
    play(g, 0.02f);
    const bool atDoor = g.player.target && g.player.target->cell == g.middle + low;
    play(g, 0.02f, {Controls::Use});
    check(atDoor && g.at(low) == Block::OpenDoor, "a door doesn't close on somebody");
    g.player.pitch = 0;
    play(g, 0.5f, {Controls::Forward});
    g.player.yaw = Pi;
    play(g, 0.02f, {Controls::Use});
    check(g.at(low) == Block::Door && g.at(high) == Block::Door, "from the other side it closes again");
}

void animals()
{
    Arena g;
    Sheep& sheep = g.spawn<Sheep>(g.middle.corner() + Vec3{0.5f, 0, -1.5f});
    g.player.pitch = -0.4f;
    play(g, 0.02f, {Controls::Break});
    check(g.count(Block::Wool) == 2 && !sheep.gone, "hitting a sheep gives wool");
    play(g, 2);
    check(length(sheep.position - g.player.position) > 5, "and scares it away");
    sheep.onHit(g);
    check(g.count(Block::Wool) == 2, "a bare sheep has none");
    float lowest = 1000;
    for (int i = 0; i < 260; ++i)
    {
        play(g, 1);
        lowest = std::min(lowest, sheep.position.y);
    }
    check(lowest > float(g.middle.y) - 0.1f, "sheep don't fall off edges");
    sheep.onHit(g);
    check(g.count(Block::Wool) == 4, "the wool grows back");

    for (int z = 4; z <= 14; ++z) // a pond with a wall around it
        for (int x = -6; x <= 6; ++x)
            for (int y = 0; y < 3; ++y)
                g.put({x, y, z}, x == -6 || x == 6 || z == 4 || z == 14 ? Block::Glass : Block::Water);
    Fish& fish = g.spawn<Fish>(g.middle.corner() + Vec3{0.5f, 1, 9.5f});
    g.placePlayer({0.5f, 0, -20.5f});
    bool swims = true;
    float way = 0;
    for (int i = 0; i < 600; ++i)
    {
        const Vec3 before = fish.position;
        play(g, 0.1f);
        swims &= g.world.liquid(cellAt(fish.bounds().center()));
        way += length(fish.position - before);
    }
    check(swims && way > 20, "fish swim around and stay in the water");
    g.placePlayer(fish.position - g.middle.corner() + Vec3{1.5f, -1, 0});
    play(g, 1);
    check(length(fish.position - g.player.position) > 2, "they dart away from you");

    fish.onHit(g);
    check(fish.gone && g.count(Thing::Fish) == 1, "a fish can be caught");
    g.player.inventory = {};
    g.player.inventory.put(0, {Thing::Fish, 2});
    g.placePlayer({0.5f, 0, -20.5f});
    g.player.sinceHurt = 0;
    g.player.health = 5;
    play(g, 0.02f, {Controls::Place});
    check(g.player.health == 8 && g.count(Thing::Fish) == 1, "eating one is healthy");
    g.player.health = Healthy;
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::Fish) == 1, "but not needed when you are");
}

void slimes()
{
    Arena g;
    g.put({0, 0, -3}, Block::Stone); // so that it stands at eye height, on two blocks
    Slime& slime = g.spawn<Slime>(g.middle.corner() + Vec3{0.5f, 1, -2.5f});
    g.put({0, 1, -2}, Block::Glass);
    play(g, 0.02f, {Controls::Break});
    check(!slime.gone && g.at({0, 1, -2}) == Block::Air, "a block in front of a slime is hit first");
    play(g, 0.02f, {Controls::Break});
    const auto left = std::count_if(g.entities.begin(), g.entities.end(), [](const auto& e) { return dynamic_cast<Slime*>(e.get()) && e->leaveDistance > 0 && !e->kind; });
    check(left == 0 && g.count(Thing::SlimeBall) == 3, "hitting a slime gives slime balls");

    Slime& other = g.spawn<Slime>(g.middle.corner() + Vec3{0.5f, 1, -2.5f});
    for (int slot = 0; slot < Inventory::SlotCount; ++slot)
        g.player.inventory.put(slot, {Block::Planks, 1});
    play(g, 0.02f, {Controls::Break});
    check(!other.gone, "without room for them the slime stays");
}

void slimeBalls()
{
    Arena g;
    g.player.inventory.put(0, {Thing::SlimeBall, 5});
    g.player.inventory.select(0);
    const auto thrown = [&]() -> const SlimeBall*
    {
        for (const auto& e : g.entities)
            if (const auto* ball = dynamic_cast<SlimeBall*>(e.get()))
                return ball;
        return nullptr;
    };
    play(g, 0.02f, {Controls::Place});
    check(g.count(Thing::SlimeBall) == 4 && thrown(), "a slime ball can be thrown without aiming at a block");
    if (!thrown())
        return;
    const Entity& ball = *thrown();
    float highestLater = 0;
    bool stuck = false, landed = false;
    for (int i = 0; i < 800; ++i)
    {
        play(g, 0.01f);
        stuck |= g.world.overlapsSolid(ball.bounds());
        landed |= ball.onGround;
        if (landed)
            highestLater = std::max(highestLater, ball.position.y - g.middle.corner().y);
    }
    check(highestLater > 0.2f, "it bounces");
    check(!stuck && ball.onGround && length(ball.velocity) < 0.3f && ball.position.z < g.player.position.z - 5, "it flies away and comes to rest on the ground");
    Scene scene;
    g.draw(scene, 0);
    check(std::any_of(scene.lights.begin(), scene.lights.end(), [&](const Light& l) { return length(l.position - ball.position) < 0.3f; }), "it gives light");
    play(g, 85);
    check(!thrown(), "it burns out");

    g.put({0, 1, -1}, Block::Stone);
    g.placePlayer({0.5f, 0, 0.31f});
    play(g, 0.02f, {Controls::Place});
    bool inside = false;
    for (int i = 0; i < 100; ++i, play(g, 0.01f))
        inside |= thrown() && g.world.overlapsSolid(thrown()->bounds());
    check(!inside, "throwing one against a wall right in front doesn't put it inside the wall");
}

// ---- Everything in src/content. These find typing mistakes in the tables. ----

void blocksAndThings()
{
    Arena g;
    g.put({0, 1, -4}, Block::Bedrock);
    play(g, 0.05f);
    std::set<std::string> names;
    std::set<char> letters;
    const auto newName = [&](const char* name) { expect(name && *name && names.insert(name).second, std::string("the name \"") + (name ? name : "") + "\" is used once"); };
    expect(int(Block::Air) == 0 && int(Block::Count) <= Item::FirstThing, "Air comes first and there are at most 256 blocks");
    for (int i = 0; i < int(Block::Count); ++i)
    {
        const BlockType& type = typeOf(Block(i));
        newName(type.name);
        if (type.letter)
            expect(letters.insert(type.letter).second && type.letter != '.' && type.letter != ' ', std::string("the letter ") + type.letter + " stands for one block");
        const bool found = type.id == Block::Air || itemNamed(type.name) == Item(type.id);
        expect(found && type.look.color.x >= 0 && type.look.mirror <= 1 && type.look.grain <= 1, std::string(type.name) + " looks right");

        if (!type.solid || !type.breakable)
            continue;
        g.player.inventory = {}; // place it, then break it again
        g.player.inventory.put(0, {type.id, 1});
        play(g, 0.02f, {Controls::Place});
        const bool placed = g.at({0, 1, -3}) == type.id;
        const Item drop = type.drops ? type.drops : type.id;
        const int before = g.count(drop);
        play(g, 0.02f, {Controls::Break});
        expect(placed && g.at({0, 1, -3}) == Block::Air && g.count(drop) == before + 1, std::string(type.name) + " can be placed and broken");
    }
    for (const ItemType& thing : things())
    {
        newName(thing.name);
        g.player.inventory = {};
        g.player.inventory.put(0, {thing.id, 5});
        play(g, 0.5f, {Controls::Place});
        play(g, 2);
        const int left = g.count(thing.id);
        expect(itemNamed(thing.name) == thing.id && left >= 0 && left <= 5, std::string(thing.name) + " can be used");
    }
    check(true, std::to_string(int(Block::Count)) + " blocks and " + std::to_string(things().size()) + " things tried out");
}

void buildingsAndPlants()
{
    for (const Blueprint* b : Blueprints::scattered())
    {
        bool even = true, known = true;
        auto all = b->floors;
        all.insert(all.end(), b->cellar.begin(), b->cellar.end());
        for (const auto& floor : all)
        {
            even &= int(floor.size()) == b->depth();
            for (const std::string& row : floor)
            {
                even &= int(row.size()) == b->width();
                for (const char letter : row)
                    known &= letter == ' ' || Blueprints::fromLetter(letter);
            }
        }
        expect(even, std::string(b->name) + ": all floors have the same size");
        expect(known, std::string(b->name) + ": every letter stands for a block");
    }
    std::set<std::string> names;
    for (const Biome& biome : biomes())
    {
        expect(names.insert(biome.name).second && biome.temperature >= 0 && biome.temperature <= 1 && biome.wetness >= 0 && biome.wetness <= 1, std::string(biome.name) + " has its own name and a possible climate");
        bool close = true, grown = true;
        for (unsigned seed = 0; seed < 200 && biome.plant; ++seed)
        {
            Chunk chunk{{0, 0, 0}};
            const Cell root{8, 40, 8};
            biome.plant(chunk, root, seed);
            grown &= chunk.get(root) != Block::Air;
            for (int z = 0; z < Chunk::Size; ++z)
                for (int x = 0; x < Chunk::Size; ++x)
                    for (int y = 0; y < Chunk::Height; ++y)
                        close &= chunk.get({x, y, z}) == Block::Air || (std::abs(x - root.x) <= 4 && std::abs(z - root.z) <= 4 && y >= root.y);
        }
        expect(close && grown, std::string("plants in ") + biome.name + " stay within 4 blocks of their root");
    }
    check(true, std::to_string(Blueprints::scattered().size()) + " buildings and the plants of " + std::to_string(biomes().size()) + " biomes looked at");
}

void everyRecipe()
{
    std::set<std::string> known;
    for (const Recipe& recipe : recipes())
    {
        Arena g;
        g.player.inventory = {};
        std::string name = typeOf(recipe.makes.item).name;
        bool counts = recipe.makes.item && recipe.makes.count > 0 && !recipe.needs.empty();
        for (const Stack& need : recipe.needs)
        {
            name += std::string(", ") + typeOf(need.item).name;
            counts &= need.item && need.count > 0 && need.item != recipe.makes.item;
            g.player.inventory.add(need.item, need.count);
        }
        expect(counts && known.insert(name).second, "the recipe " + name + " makes sense and is there once");
        play(g, 0.02f, {Controls::Craft});
        Input input;
        input.wheel = -int(&recipe - recipes().data());
        input.justPressed[Button(Controls::Break).id] = true;
        g.tick(input);
        bool usedUp = true;
        for (const Stack& need : recipe.needs)
            usedUp &= g.count(need.item) == 0;
        expect(usedUp && g.count(recipe.makes.item) == recipe.makes.count, "the recipe " + name + " works");
    }
    check(true, std::to_string(recipes().size()) + " recipes tried out");
}

void everyCreature()
{
    for (const CreatureKind& kind : creatures())
    {
        Game g(21);
        g.dayNight.setHour(kind.onlyInDark ? 0 : 12);
        bool stuck = false;
        for (int i = 0; i < 600; ++i) // one minute, with some of them close by
        {
            if (i % 200 == 0)
                for (int n = 0; n < 5; ++n)
                    g.entities.push_back(kind.make(g.world.standingPlace(g.player.position + Vec3{float(n * 3 - 6), 0, 5})));
            const std::size_t first = g.entities.size() - (i % 200 == 0 ? 5 : 0);
            for (std::size_t n = first; n < g.entities.size(); ++n)
                g.entities[n]->kind = &kind;
            play(g, 0.1f);
            for (const auto& e : g.entities)
                stuck |= e->kind == &kind && (g.world.overlapsSolid(e->bounds()) || e->position.y < 0);
        }
        check(!stuck, std::string(kind.name) + " never ends up inside a block");
    }
    for (const CreatureKind& kind : creatures())
    {
        Game g(21);
        g.dayNight.setHour(kind.onlyInDark ? 0 : 12);
        for (int i = 0; i < 60; ++i, play(g, 1))
            g.player.health = Healthy; // whoever faints wakes up in the morning
        const auto alive = std::count_if(g.entities.begin(), g.entities.end(), [&](const auto& e) { return e->kind == &kind; });
        check(alive > 0 && alive <= kind.howMany, std::string(kind.name) + " appears around the player");
    }
}

void controls()
{
    std::set<int> used{int(Key::Escape), int(Key::F5), int(Key::F6), int(Key::F7), int(Key::F8), int(Key::F11)};
    for (int place = 0; place < Inventory::RowLength; ++place)
        used.insert(Controls::hotbarSlot(place).id);
    for (const Control& control : Controls::all)
        expect(used.insert(control.button.id).second, std::string(control.key) + " does only one thing");
    check(true, std::to_string(std::size(Controls::all)) + " controls looked at");
}

void screen()
{
    Arena g;
    const auto shows = [&](const char* text, bool paused)
    {
        Scene scene;
        scene.screenWidth = 1280;
        scene.screenHeight = 720;
        scene.paused = paused;
        g.draw(scene, 0);
        return std::any_of(scene.hud.begin(), scene.hud.end(), [&](const HudItem& item) { return item.text.find(text) != std::string::npos; });
    };
    check(shows("Esc", false), "the controls are shown at the start");
    play(g, 15);
    check(!shows("Esc", false) && !shows("Paused", false), "they disappear after a while");
    check(shows("Paused", true) && shows("throw away", true) && shows("Mouse speed", true), "the pause screen shows them again, and the settings");
    play(g, 0.02f, {Controls::DebugInfo});
    check(shows("fps", false), "F3 shows details");
    g.hud.say("one");
    g.hud.say("two");
    g.hud.say("one");
    check(shows("one", false) && shows("two", false), "messages don't push each other away");
    play(g, 2.5f);
    check(!shows("one", false), "and disappear again");
    const auto shapes = [&]
    {
        Scene scene;
        g.draw(scene, 0);
        return scene.shapes.size();
    };
    const auto holding = shapes();
    g.player.inventory.select(9);
    check(shapes() == holding - 1, "what you hold is in your hand");
    play(g, 0.02f, {Controls::Craft});
    check(shows("Make things", false) && shows("4 Planks", false) && !shows("Make things", true), "C shows what can be made");
}

void sameSeedSameWorld()
{
    const WorldGen a(42), b(42), other(43);
    bool same = true, different = false;
    for (const Cell corner : {Cell{0, 0, 0}, Cell{-160, 0, 48}, Cell{32000, 0, -64000}})
    {
        const Chunk chunk = a.generate(corner);
        same &= chunk.blocks == b.generate(corner).blocks;
        different |= chunk.blocks != other.generate(corner).blocks;
    }
    check(same, "the same seed always gives the same land");
    check(different, "another seed gives other land");
}

void everyBiomeAppears()
{
    const WorldGen generator(1);
    std::map<std::string, int> seen;
    int water = 0, high = 0, total = 0;
    for (int z = -3000; z < 3000; z += 25)
        for (int x = -3000; x < 3000; x += 25, ++total)
        {
            const auto ground = generator.groundAt(x, z);
            ++seen[ground.biome->name];
            water += ground.height < WorldGen::SeaLevel;
            high += ground.height > WorldGen::SeaLevel + 30;
        }
    std::printf("      water %d%%, mountains %d%%", 100 * water / total, 100 * high / total);
    for (const auto& [name, count] : seen)
        std::printf(", %s %d%%", name.c_str(), 100 * count / total);
    std::printf("\n");
    check(seen.size() == biomes().size(), "every biome exists somewhere");
}

void editsAreRemembered()
{
    Game g(5);
    const Vec3 home = g.player.position;
    const Cell mark = cellAt(home) + Cell{2, 3, 0};
    g.world.set(mark, Block::Mirror);
    g.world.loadAround(home + Vec3{3000, 0, 0});
    check(g.world.get(mark) == Block::Bedrock, "land far away is not kept loaded");
    g.world.loadAround(home);
    check(g.world.get(mark) == Block::Mirror, "changes are still there after going away and coming back");
}

void startingPlaces()
{
    bool good = true;
    for (unsigned seed = 100; seed < 112; ++seed)
    {
        Game g(seed);
        play(g, 0.5f);
        const bool ok = g.player.onGround && !g.player.inWater && !g.world.overlapsSolid(g.player.bounds()) && length(g.player.position - g.home) < 0.1f;
        if (!ok)
            std::printf("      bad start with seed %u at %.1f %.1f %.1f\n", seed, double(g.player.position.x), double(g.player.position.y), double(g.player.position.z));
        good &= ok;
    }
    check(good, "twelve different worlds all start on dry, solid ground");
}

// Runs across the world, jumping and turning away when blocked, and makes sure nothing ever breaks.
void longWalk()
{
    Game g(11);
    bool stuck = false, swam = false;
    std::set<std::string> visited;
    float farthest = 0;
    Vec3 before = g.player.position;
    for (int i = 0; i < 3000; ++i)
    {
        const bool blocked = i % 5 == 0 && std::hypot(g.player.position.x - before.x, g.player.position.z - before.z) < 1.5f;
        const float turn = blocked ? randomBetween(-1, 1) * 900 : 0;
        if (i % 5 == 0)
            before = g.player.position;
        if (i % 3)
            play(g, 0.2f, {Controls::Forward, Controls::Sprint}, turn);
        else
            play(g, 0.2f, {Controls::Forward, Controls::Jump}, turn);
        swam |= g.player.inWater;
        const Cell feet = cellAt(g.player.position);
        g.player.health = Healthy; // fainting would bring the player back to the start
        visited.insert(g.world.generator.groundAt(feet.x, feet.z).biome->name);
        for (const auto& e : g.entities)
            stuck |= g.world.overlapsSolid(e->bounds());
        farthest = std::max(farthest, std::hypot(g.player.position.x - g.startPosition.x, g.player.position.z - g.startPosition.z));
    }
    check(!stuck, "nobody gets stuck in a block during a ten minute run");
    std::printf("      (got %.0f m from the start, went swimming: %s, biomes visited: %zu)\n", double(farthest), swam ? "yes" : "no", visited.size());
}

// Crosses 1.5 km in a straight line at running speed, high above anything in the way.
void farAway()
{
    Game g(11);
    const float start = g.player.position.x;
    bool ranOut = false;
    g.player.yaw = Pi / 2;
    for (int i = 0; i < 2000; ++i)
    {
        g.player.position.y = 120;
        g.player.velocity = {7.5f, 0, 0};
        play(g, 0.1f, {Controls::Forward, Controls::Sprint});
        const Cell under = cellAt(g.player.position);
        for (const int side : {-100, 0, 100})
            for (const int ahead : {-100, 0, 100})
                ranOut |= g.world.get({under.x + ahead, 1, under.z + side}) == Block::Bedrock;
    }
    check(g.player.position.x - start > 2 * World::ViewSize, "the player gets far beyond the land loaded at the start");
    check(!ranOut, "the land all around is always ready in time");
}

std::string contentOf(const std::filesystem::path& file)
{
    std::stringstream text;
    text << std::ifstream(file).rdbuf();
    return text.str();
}

bool opens(const std::filesystem::path& file)
{
    try
    {
        Game game(5, file);
        return true;
    }
    catch (const std::runtime_error&)
    {
        return false;
    }
}

// A folder for one test to save in, removed again afterwards.
struct SaveFolder
{
    std::filesystem::path folder, file;
    explicit SaveFolder(const char* name) : folder(std::filesystem::path("build") / name), file(folder / "5.world") { std::filesystem::remove_all(folder); }
    ~SaveFolder() { std::filesystem::remove_all(folder); }
};

void savingAndLoading()
{
    const SaveFolder saves("test-saves-a");
    const auto& file = saves.file;
    Vec3 home, far;
    Cell nearHome, nearFar;
    {
        Game g(5, file);
        home = g.player.position;
        nearHome = cellAt(home) + Cell{3, 2, 0};
        g.world.set(nearHome, Block::Lamp);
        g.world.loadAround(home + Vec3{-2000, 0, 900}); // so that the change at home is out of view while saving
        far = g.world.standingPlace(home + Vec3{-2000, 0, 900});
        g.player.respawnAt(far);
        nearFar = cellAt(far) + Cell{0, 3, 2};
        g.world.set(nearFar, Block::Mirror);
        g.player.yaw = 1.25f;
        g.player.pitch = -0.5f;
        g.player.torchOn = true;
        g.player.inventory = {};
        g.player.inventory.put(0, {Block::Planks, 64});
        g.player.inventory.put(7, {Thing::SlimeBall, 3});
        g.player.inventory.put(8, {Block::Crystal, 7});
        g.player.inventory.select(8);
        g.player.health = 6.5f;
        g.goal = 3;
        g.home = g.player.position + Vec3{3, 0, 0};
        g.weather.set(true, 77);
        g.chests.fill(nearFar, {Stack{Thing::Coal, 12}, Stack{}, Stack{Block::Wool, 3}});
        g.chests.fill(nearHome, {Stack{Block::Gold, 1}});
        g.progress.experience = 77;
        g.progress.restore(Skill::Luck, 2);
        g.progress.restore(Skill::Health, 1);
        g.spawn<Boat>(far + Vec3{0, 30, 0}).yaw = 0.75f;
        g.spawn<Boat>(far + Vec3{5, 30, 0});
        g.dayNight.setHour(21.5f);
        check(g.save(), "a game can be saved");
    }
    const std::string saved = contentOf(file);
    {
        Game g(5, file);
        const Player& p = g.player;
        check(length(p.position - far) < 0.001f && p.yaw == 1.25f && p.pitch == -0.5f && p.torchOn && p.health == 6.5f && g.goal == 3 && g.weather.wet() && std::abs(g.home.x - p.position.x) < 4, "the player is back in the same spot, looking the same way");
        check(p.inventory.selectedItem() == Block::Crystal && p.inventory.stacks()[8].count == 7 && p.inventory.stacks()[7].item == Thing::SlimeBall && p.inventory.stacks()[0].count == 64, "the inventory is back");
        check(std::abs(g.dayNight.hour() - 21.5f) < 0.001f, "the time of day is back");
        check(g.world.get(nearFar) == Block::Mirror, "blocks placed nearby are back");
        check(g.progress.experience == 77 && g.progress.steps(Skill::Luck) == 2 && g.progress.steps(Skill::Health) == 1 && g.progress.steps(Skill::Speed) == 0, "experience and skills are back");
        const auto chest = g.chests.contentOf(nearFar);
        check(chest[0].item == Thing::Coal && chest[0].count == 12 && chest[1].count == 0 && chest[2].count == 3 && g.chests.contentOf(nearHome)[0].item == Block::Gold && g.chests.contents.size() == 2, "chests still hold what was put into them");
        check(countOf<Boat>(g) == 2 && g.entities[1]->yaw == 0.75f && length(g.entities[1]->position - far - Vec3{0, 30, 0}) < 0.001f, "boats wait where they were left");
        g.world.loadAround(home);
        check(g.world.get(nearHome) == Block::Lamp, "blocks placed far away are back");
        g.world.loadAround(far);
        g.save();
        check(contentOf(file) == saved, "loading and saving again changes nothing");
    }
    {
        std::string other = saved; // as if Mirror had another number when this was saved
        const std::string from = "block " + std::to_string(int(Block::Mirror)) + " Mirror", to = "block " + std::to_string(int(Block::Mirror)) + " Bricks";
        other.replace(other.find(from), from.size(), to);
        std::ofstream(file) << other;
        Game g(5, file);
        check(g.world.get(nearFar) == Block::Bricks, "blocks are recognised by name, not by number");
    }
    {
        std::string fewer = saved; // as if there were fewer slots, and an item that is gone by now
        const std::size_t line = fewer.find("inventory ");
        fewer.replace(line, fewer.find('\n', line) - line, "inventory 5 \"Planks\" 2 \"Banana\" 3 \"Autumn leaves\"");
        std::ofstream(file) << fewer;
        const Game g(5, file);
        const auto& stacks = g.player.inventory.stacks();
        check(stacks[0].count == 5 && stacks[1].count == 0 && stacks[2].item == Block::AutumnLeaves && stacks[3].count == 0, "a different number of slots or a removed item is no problem");
    }
}

// The way the very first version stored worlds.
void oldFiles()
{
    const SaveFolder saves("test-saves-d");
    std::filesystem::create_directories(saves.folder);
    std::ofstream out(saves.file);
    out << "cppGame world 1\nhour 11.5\nplayer 100.5 90 -20.5 1.5 -0.25\ntorch 1\n"
           "block 0 Air\nblock 1 Bedrock\nblock 2 Stone\nblock 3 Planks\nblock 4 Autumn leaves\n"
           "selected 2\nitem 0 64 3\nitem 2 117 4\nchunk 96 -32 256 1 32000 0 512 2\nend\n";
    out.close();
    const Game g(5, saves.file);
    const Player& p = g.player;
    check(p.inventory.stacks()[0].item == Block::Planks && p.inventory.selectedItem() == Block::AutumnLeaves && p.inventory.stacks()[2].count == 117 && p.inventory.stacks()[1].count == 0, "their inventory is understood");
    check(p.torchOn && p.yaw == 1.5f && p.position.x == 100.5f && std::abs(g.dayNight.hour() - 11.5f) < 0.001f, "so are the player and the time");
    check(g.world.get({96, 0, -32}) == Block::Bedrock && g.world.get({96, 60, -32}) == Block::Air && g.world.get({111, 127, -17}) == Block::Stone, "so is the land");
}

void strangeFiles()
{
    const SaveFolder saves("test-saves-b");
    const auto& file = saves.file;
    Game g(5, file);
    g.world.set(cellAt(g.player.position) + Cell{3, 2, 0}, Block::Lamp);
    g.save();
    const std::string saved = contentOf(file);

    const std::string cutOff = saved.substr(0, saved.size() * 2 / 3);
    std::ofstream(file) << cutOff;
    check(!opens(file) && contentOf(file) == cutOff, "a cut off file is refused and left alone");
    std::ofstream(file) << "something else entirely";
    check(!opens(file), "a file that is not a world is refused");

    std::string buried = saved; // as if the land had been generated differently before
    const std::size_t line = buried.find("player ");
    buried.replace(line, buried.find('\n', line) - line, "player 0.5 10 0.5 0 0");
    std::ofstream(file) << buried;
    Game dugOut(5, file);
    check(!dugOut.world.overlapsSolid(dugOut.player.bounds()), "a player saved inside the ground is put on top of it");

    std::filesystem::remove_all(saves.folder);
    std::ofstream(saves.folder) << "a file where the folder should be";
    check(!g.save(), "failing to save is noticed");
}

void autosave()
{
    const SaveFolder saves("test-saves-c");
    const auto& file = saves.file;
    Game quiet(5);
    play(quiet, 61);
    check(quiet.save(), "a game without a file just isn't saved");
    bool early;
    {
        Game autosaving(5, file);
        play(autosaving, 59);
        early = std::filesystem::exists(file);
        play(autosaving, 2);
    } // leaving the game waits for a save that is still being written
    check(!early && opens(file), "the game saves itself every minute");
}
}

// Without arguments runs everything. With names runs only those tests, so that several can run side
// by side, which is what "make test" does.
int main(int argc, char* argv[])
{
    std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14);
    const struct { const char* name; void (*run)(); } tests[] = {
        {"longWalk", longWalk}, {"farAway", farAway}, {"startingPlaces", startingPlaces}, {"savingAndLoading", savingAndLoading}, // the slow ones first
        {"walking", walking}, {"jumping", jumping}, {"walls", walls}, {"steps", steps}, {"falling", falling},
        {"building", building}, {"upToTheSky", upToTheSky}, {"ledges", ledges}, {"digging", digging}, {"bits", bits}, {"backpack", backpack}, {"movingThings", movingThings}, {"chests", chests}, {"treasure", treasure}, {"boats", boats}, {"gliding", gliding}, {"levels", levels}, {"experience", experience}, {"skills", skills}, {"ladders", ladders}, {"oresInTheGround", oresInTheGround}, {"bombs", bombs}, {"fireworks", fireworks}, {"map", map}, {"goalsInOrder", goalsInOrder}, {"nature", nature}, {"settings", settings}, {"doors", doors}, {"animals", animals}, {"bed", bed}, {"growing", growing}, {"smallPlants", smallPlants}, {"farming", farming}, {"wildPlants", wildPlants}, {"weather", weather}, {"crafting", crafting},
        {"health", health}, {"shades", shades}, {"sounds", sounds}, {"slimes", slimes}, {"slimeBalls", slimeBalls},
        {"blocksAndThings", blocksAndThings}, {"buildingsAndPlants", buildingsAndPlants}, {"everyRecipe", everyRecipe}, {"everyCreature", everyCreature},
        {"controls", controls}, {"screen", screen},
        {"sameSeedSameWorld", sameSeedSameWorld}, {"everyBiomeAppears", everyBiomeAppears}, {"editsAreRemembered", editsAreRemembered},
        {"oldFiles", oldFiles}, {"strangeFiles", strangeFiles}, {"autosave", autosave},
    };
    const std::set<std::string> wanted(argv + 1, argv + argc);
    std::size_t ran = 0;
    for (const auto& [name, run] : tests)
    {
        if (wanted.contains("--list"))
            std::puts(name);
        else if (wanted.empty() || wanted.contains(name))
        {
            running = name;
            run();
            ++ran;
        }
    }
    if (!wanted.empty() && !wanted.contains("--list") && ran != wanted.size())
    {
        std::printf("FAIL  there is no test with that name\n");
        return EXIT_FAILURE;
    }
    return failures != 0;
}
