// Plays the game without a window and checks that the rules hold. Run with: make test
#include "game/Controls.h"
#include "game/Game.h"
#include "game/Slime.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
int failures = 0;

void check(bool ok, const char* what)
{
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failures += !ok;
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
        placePlayer({0.5f, 0, 0.5f});
        play(*this, 0.1f);
        std::erase_if(entities, [&](const auto& e) { return e.get() != &player; });
    }
    void put(Cell cell, Block block) { world.set(middle + cell, block); }
    Block at(Cell cell) const { return world.get(middle + cell); }
    void placePlayer(Vec3 spot) { player.respawnAt(middle.corner() + spot); }
    Vec3 where() const { return player.position - middle.corner(); }
};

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

    const auto count = [&](Block b) { for (const Item& i : g.player.inventory.items()) if (i.block == b) return i.count; return 0; };
    const int bricks = count(Block::Bricks);
    play(g, 0.05f, {Controls::Break});
    check(g.at(wall) == Block::Air && count(Block::Bricks) == bricks + 1, "breaking removes the block and puts it in the inventory");

    g.put(wall, Block::Bricks);
    const int planks = count(Block::Planks);
    play(g, 0.05f, {Controls::Place});
    check(g.at(before) == Block::Planks && count(Block::Planks) == planks - 1, "placing puts the selected block against the face");

    g.put({0, 1, -2}, Block::Lamp);
    play(g, 0.05f, {Controls::Use});
    check(g.at({0, 1, -2}) == Block::LampOff, "using a lamp switches it off");
    play(g, 1, {Controls::Place});
    check(!g.world.overlapsSolid(g.player.bounds()), "blocks cannot be placed inside the player");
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
        const bool ok = g.player.onGround && !g.player.inWater && !g.world.overlapsSolid(g.player.bounds()) && std::abs(g.player.position.y - g.startPosition.y) < 0.1f;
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
    bool stuck = false, ranOut = false, swam = false;
    std::map<std::string, int> visited;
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
        ++visited[g.world.generator.groundAt(feet.x, feet.z).biome->name];
        ranOut |= g.world.get({feet.x + 60, 1, feet.z}) == Block::Bedrock || g.world.get({feet.x - 60, 1, feet.z}) == Block::Bedrock;
        for (const auto& e : g.entities)
            stuck |= g.world.overlapsSolid(e->bounds());
        farthest = std::max(farthest, std::hypot(g.player.position.x - g.startPosition.x, g.player.position.z - g.startPosition.z));
    }
    check(!stuck, "nobody gets stuck in a block during a ten minute run");
    check(!ranOut, "the land ahead is always ready in time");
    check(farthest > World::ViewSize, "the run leaves the land that was loaded at the start");
    std::printf("      (got %.0f m from the start, went swimming: %s, biomes visited: %zu)\n", double(farthest), swam ? "yes" : "no", visited.size());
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
        g.player.inventory.put(8, {Block::Crystal, 7});
        g.player.inventory.select(8);
        g.dayNight.setHour(21.5f);
        check(g.save(), "a game can be saved");
    }
    const std::string saved = contentOf(file);
    {
        Game g(5, file);
        const Player& p = g.player;
        check(length(p.position - far) < 0.001f && p.yaw == 1.25f && p.pitch == -0.5f && p.torchOn, "the player is back in the same spot, looking the same way");
        check(p.inventory.selectedBlock() == Block::Crystal && p.inventory.items()[8].count == 7 && p.inventory.items()[0].count == 64, "the inventory is back");
        check(std::abs(g.dayNight.hour() - 21.5f) < 0.001f, "the time of day is back");
        check(g.world.get(nearFar) == Block::Mirror, "blocks placed nearby are back");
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

// Without arguments runs everything; with a number runs only that group, so groups can run side by side.
int main(int argc, char* argv[])
{
    void (*const groups[])() = {walking, jumping, walls, steps, falling, building, sameSeedSameWorld, everyBiomeAppears, editsAreRemembered, startingPlaces, longWalk, savingAndLoading, strangeFiles, autosave};
    const int only = argc > 1 ? std::atoi(argv[1]) : -1;
    for (int i = 0; i < int(std::size(groups)); ++i)
        if (only < 0 || only == i)
            groups[i]();
    std::printf(failures ? "\n%d FAILED\n" : "\nAll good\n", failures);
    return failures != 0;
}
