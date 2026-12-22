#include "SaveGame.h"
#include "Game.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
constexpr const char* Header = "cppGame world 1";
constexpr int BlockCount = int(Block::Count);

// What the block numbers in a file mean. Blocks are recognised by name, so adding or reordering
// blocks in the game keeps old files intact. A name that no longer exists falls back to its number.
Block fromFile(int number, const std::string& name)
{
    for (int i = 0; i < BlockCount; ++i)
        if (name == typeOf(Block(i)).name)
            return Block(i);
    return number < BlockCount ? Block(number) : Block::Air;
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

Chunk readChunk(std::istream& in, const std::array<Block, 256>& meaning)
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
    const Player& player = game.player;
    out << Header << '\n';
    out << "hour " << game.dayNight.hour() << '\n';
    out << "player " << player.position.x << ' ' << player.position.y << ' ' << player.position.z << ' ' << player.yaw << ' ' << player.pitch << '\n';
    out << "torch " << player.torchOn << '\n';
    for (int i = 0; i < BlockCount; ++i)
        out << "block " << i << ' ' << typeOf(Block(i)).name << '\n';
    out << "selected " << player.inventory.selectedSlot() << '\n';
    for (int slot = 0; slot < Inventory::SlotCount; ++slot)
        if (const Item& item = player.inventory.items()[std::size_t(slot)]; item.count > 0)
            out << "item " << slot << ' ' << item.count << ' ' << int(item.block) << '\n';

    return std::async(std::launch::async, store, out.str(), game.world.editedLand(), std::move(file));
}

void SaveGame::read(Game& game, const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    std::string line;
    if (!std::getline(stream, line) || line != Header)
        throw std::runtime_error("this is not a world file this version can read");

    Player& player = game.player;
    player.inventory = {};
    std::array<Block, 256> meaning{};
    bool complete = false;
    while (std::getline(stream, line))
    {
        std::istringstream words(line);
        std::string what;
        words >> what;
        if (what == "hour")
        {
            float hour = 0;
            words >> hour;
            game.dayNight.setHour(hour);
        }
        else if (what == "player")
        {
            Vec3 place;
            words >> place.x >> place.y >> place.z >> player.yaw >> player.pitch;
            player.respawnAt(place);
        }
        else if (what == "torch")
            words >> player.torchOn;
        else if (what == "block")
        {
            unsigned number = 0;
            std::string name;
            std::getline(words >> number >> std::ws, name);
            if (number < meaning.size())
                meaning[number] = fromFile(int(number), name);
        }
        else if (what == "selected")
        {
            int slot = 0;
            words >> slot;
            player.inventory.select(slot);
        }
        else if (what == "item")
        {
            int slot = 0, count = 0;
            unsigned number = 0;
            words >> slot >> count >> number;
            if (slot < 0 || slot >= Inventory::SlotCount || number >= meaning.size())
                throw std::runtime_error("the inventory is damaged");
            player.inventory.put(slot, {meaning[number], count});
        }
        else if (what == "chunk")
            game.world.restore(readChunk(words, meaning));
        else if (what == "end")
            complete = true;

        if (words.fail())
            throw std::runtime_error("cannot understand \"" + line.substr(0, 60) + "\"");
    }
    if (!complete)
        throw std::runtime_error("the end is missing");
}
