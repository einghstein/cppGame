#include "SaveGame.h"
#include "Game.h"
#include "content/Boat.h"
#include "content/Goals.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace
{
constexpr const char* Header = "cppGame world 1";

// ---- What is stored ----

struct Saved
{
    const char* name; // the first word on its line
    void (*write)(std::ostream&, const Game&);
    void (*read)(std::istream&, Game&);
};

void writeStack(std::ostream& out, const Stack& stack) { out << stack.count << ' ' << std::quoted(typeOf(stack.item).name) << ' '; }

Stack readStack(std::istream& in)
{
    int count = 0;
    std::string name;
    in >> count >> std::quoted(name);
    const Item item = itemNamed(name);
    return item && count > 0 ? Stack{item, count} : Stack{}; // items that no longer exist are left out
}

// To remember something new, add an entry. Lines missing from older files are simply skipped.
const Saved table[] = {
    {"hour",
     [](std::ostream& out, const Game& game) { out << game.dayNight.hour(); },
     [](std::istream& in, Game& game)
     {
         float hour = 0;
         in >> hour;
         game.dayNight.setHour(hour);
     }},
    {"player",
     [](std::ostream& out, const Game& game)
     {
         const Player& p = game.player;
         out << p.position.x << ' ' << p.position.y << ' ' << p.position.z << ' ' << p.yaw << ' ' << p.pitch;
     },
     [](std::istream& in, Game& game)
     {
         Vec3 place;
         in >> place.x >> place.y >> place.z >> game.player.yaw >> game.player.pitch;
         game.player.respawnAt(place);
     }},
    {"home",
     [](std::ostream& out, const Game& game) { out << game.home.x << ' ' << game.home.y << ' ' << game.home.z; },
     [](std::istream& in, Game& game) { in >> game.home.x >> game.home.y >> game.home.z; }},
    {"weather",
     [](std::ostream& out, const Game& game) { out << game.weather.wet() << ' ' << game.weather.untilChange(); },
     [](std::istream& in, Game& game)
     {
         bool wet = false;
         float seconds = 0;
         in >> wet >> seconds;
         game.weather.set(wet, seconds);
     }},
    {"health",
     [](std::ostream& out, const Game& game) { out << game.player.health; },
     [](std::istream& in, Game& game) { in >> game.player.health; }},
    {"reached", // the last goal, by its text, so that goals can be added and moved
     [](std::ostream& out, const Game& game) { out << std::quoted(game.goal > 0 ? goals()[std::size_t(game.goal - 1)].text : ""); },
     [](std::istream& in, Game& game)
     {
         std::string text;
         in >> std::quoted(text);
         for (std::size_t i = 0; i < goals().size(); ++i)
             if (text == goals()[i].text)
                 game.goal = int(i) + 1;
     }},
    {"experience",
     [](std::ostream& out, const Game& game) { out << game.progress.experience; },
     [](std::istream& in, Game& game) { in >> game.progress.experience; }},
    {"skills", // how far each one is improved
     [](std::ostream& out, const Game& game)
     {
         for (int i = 0; i < int(Skill::Count); ++i)
             out << std::quoted(typeOf(Skill(i)).name) << ' ' << game.progress.steps(Skill(i)) << ' ';
     },
     [](std::istream& in, Game& game)
     {
         std::string name;
         for (int steps = 0; !(in >> std::ws).eof() && in >> std::quoted(name) >> steps;)
             for (int i = 0; i < int(Skill::Count); ++i)
                 if (name == typeOf(Skill(i)).name)
                     game.progress.restore(Skill(i), steps);
     }},
    {"torch",
     [](std::ostream& out, const Game& game) { out << game.player.torchOn; },
     [](std::istream& in, Game& game) { in >> game.player.torchOn; }},
    {"selected",
     [](std::ostream& out, const Game& game) { out << game.player.inventory.selectedSlot(); },
     [](std::istream& in, Game& game)
     {
         int slot = 0;
         in >> slot;
         game.player.inventory.select(slot);
     }},
    {"inventory", // how many of what, for each slot
     [](std::ostream& out, const Game& game)
     {
         for (const Stack& stack : game.player.inventory.stacks())
             writeStack(out, stack);
     },
     [](std::istream& in, Game& game)
     {
         for (int slot = 0; slot < Inventory::SlotCount && !(in >> std::ws).eof(); ++slot)
             game.player.inventory.put(slot, readStack(in));
     }},
    {"boats", // where they are and which way they point
     [](std::ostream& out, const Game& game)
     {
         for (const auto& entity : game.entities)
             if (dynamic_cast<const Boat*>(entity.get()))
                 out << entity->position.x << ' ' << entity->position.y << ' ' << entity->position.z << ' ' << entity->yaw << ' ';
     },
     [](std::istream& in, Game& game)
     {
         for (Vec3 place; !(in >> std::ws).eof() && in >> place.x >> place.y >> place.z;)
             in >> game.spawn<Boat>(place).yaw;
     }},
    {"chests", // where they are and what is in them
     [](std::ostream& out, const Game& game)
     {
         for (const auto& [place, slots] : game.chests.contents)
         {
             out << place.x << ' ' << place.y << ' ' << place.z << ' ';
             for (const Stack& stack : slots)
                 writeStack(out, stack);
         }
     },
     [](std::istream& in, Game& game)
     {
         while (in && !(in >> std::ws).eof())
         {
             Cell place;
             Chests::Slots slots;
             in >> place.x >> place.y >> place.z;
             for (Stack& stack : slots)
                 stack = readStack(in);
             game.chests.fill(place, slots);
         }
     }},
};

// ---- Land ----

using BlockNumbers = std::array<Block, 256>; // what the block numbers in a file mean

// Blocks are recognised by name, so adding or reordering blocks in the game keeps old files intact.
// A name that no longer exists falls back to its number.
void readBlockName(std::istream& in, BlockNumbers& meaning)
{
    unsigned number = 0;
    std::string name;
    std::getline(in >> number >> std::ws, name);
    if (number >= meaning.size())
        return;
    const Item item = itemNamed(name);
    meaning[number] = item || number >= unsigned(Block::Count) ? item.block() : Block(number);
}

// Neighbouring blocks are mostly equal, so a chunk is stored as "how many, which block" pairs.
void writeChunk(std::ostream& out, const Chunk& chunk)
{
    std::string line = "chunk " + std::to_string(chunk.corner.x) + ' ' + std::to_string(chunk.corner.z);
    for (auto run = chunk.blocks.begin(); run != chunk.blocks.end();)
    {
        const auto end = std::find_if(run, chunk.blocks.end(), [&](Block block) { return block != *run; });
        line += ' ' + std::to_string(end - run) + ' ' + std::to_string(int(*run));
        run = end;
    }
    out << line << '\n';
}

Chunk readChunk(std::istream& in, const BlockNumbers& meaning)
{
    Chunk chunk;
    in >> chunk.corner.x >> chunk.corner.z;
    for (std::size_t filled = 0; filled < chunk.blocks.size();)
    {
        std::size_t count = 0;
        unsigned number = 0;
        if (!(in >> count >> number) || count == 0 || count > chunk.blocks.size() - filled || number >= meaning.size())
            throw std::runtime_error("a piece of land is incomplete");
        std::fill_n(chunk.blocks.begin() + std::ptrdiff_t(filled), count, meaning[number]);
        filled += count;
    }
    return chunk;
}

// The first version stored each slot on its own line, with the number of a block.
void readOldSlot(std::istream& in, Inventory& inventory, const BlockNumbers& meaning)
{
    int slot = 0, count = 0;
    unsigned number = 0;
    in >> slot >> count >> number;
    if (slot < 0 || slot >= Inventory::SlotCount || number >= meaning.size())
        throw std::runtime_error("the inventory is damaged");
    inventory.put(slot, {meaning[number], count});
}

// Runs in the background, so it must not touch the game itself.
bool store(const std::string& beginning, const std::vector<Chunk>& land, const std::filesystem::path& file)
{
    // Write next to the old file and swap at the end: if anything goes wrong, the old one survives.
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    std::filesystem::path unfinished = file;
    unfinished += ".tmp";
    std::ofstream out(unfinished, std::ios::binary);
    out << beginning;
    for (const Chunk& chunk : land)
        writeChunk(out, chunk);
    out << "end\n";
    out.close();
    if (!out)
        return false;
    std::filesystem::rename(unfinished, file, error);
    return !error;
}
}

std::future<bool> SaveGame::write(const Game& game, std::filesystem::path file)
{
    std::ostringstream out;
    out.precision(9);
    out << Header << '\n';
    for (const Saved& entry : table)
    {
        out << entry.name << ' ';
        entry.write(out, game);
        out << '\n';
    }
    for (int i = 0; i < int(Block::Count); ++i)
        out << "block " << i << ' ' << typeOf(Block(i)).name << '\n';

    return std::async(std::launch::async, store, out.str(), game.world.editedLand(), std::move(file));
}

void SaveGame::read(Game& game, const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    std::string line;
    if (!std::getline(stream, line) || line != Header)
        throw std::runtime_error("this is not a world file this version can read");

    game.player.inventory = {};
    BlockNumbers meaning{};
    bool complete = false;
    while (std::getline(stream, line))
    {
        std::istringstream words(line);
        std::string what;
        words >> what;
        if (what == "block")
            readBlockName(words, meaning);
        else if (what == "chunk")
            game.world.restore(readChunk(words, meaning));
        else if (what == "item")
            readOldSlot(words, game.player.inventory, meaning);
        else if (what == "end")
            complete = true;
        else
            for (const Saved& entry : table)
                if (what == entry.name)
                    entry.read(words, game);

        if (words.fail())
            throw std::runtime_error("cannot understand \"" + line.substr(0, 60) + "\"");
    }
    if (!complete)
        throw std::runtime_error("the end is missing");
}
