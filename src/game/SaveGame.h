#pragma once
#include <filesystem>
#include <future>

class Game;

// Stores a game as a text file, one thing per line. To remember something new, add a line in
// write() and read it back in read(). Old files without that line still load.
// Only land the player changed is stored; the rest is generated again from the seed.
namespace SaveGame
{
// Copies what has to be stored, then packs and writes it in the background so the game never
// stutters. The result is false if it could not be stored.
std::future<bool> write(const Game& game, std::filesystem::path file);

void read(Game& game, const std::filesystem::path& file); // throws std::runtime_error if the file is damaged
}
