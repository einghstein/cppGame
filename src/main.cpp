#include "engine/App.h"
#include "engine/Paths.h"
#include "game/Game.h"
#include <charconv>
#include <cstdlib>
#include <iostream>

namespace
{
namespace fs = std::filesystem;

std::optional<unsigned> toNumber(const std::string& text)
{
    unsigned number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    return error == std::errc() && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
}

fs::path fileOf(unsigned seed) { return projectFolder() / "saves" / (std::to_string(seed) + ".world"); }

unsigned unusedSeed()
{
    std::random_device random;
    unsigned seed;
    do
        seed = random() % 1'000'000;
    while (fs::exists(fileOf(seed)));
    return seed;
}

std::optional<unsigned> lastPlayed()
{
    std::optional<unsigned> newest;
    fs::file_time_type newestTime;
    std::error_code noFolder;
    for (const auto& entry : fs::directory_iterator(projectFolder() / "saves", noFolder))
        if (const auto seed = toNumber(entry.path().stem()); seed && entry.path().extension() == ".world")
            if (!newest || entry.last_write_time() > newestTime)
            {
                newest = seed;
                newestTime = entry.last_write_time();
            }
    return newest;
}
}

// ./run.sh         continues the world played last, or makes a new one if there is none
// ./run.sh new     makes a new random world
// ./run.sh 1234    goes to world number 1234, continuing it if it was played before
int main(int argc, char* argv[])
{
    const std::string wish = argc > 1 ? argv[1] : "";
    const auto seed = wish.empty() ? lastPlayed().value_or(unusedSeed()) : wish == "new" ? unusedSeed() : toNumber(wish);
    if (!seed)
    {
        std::cerr << "Usage: ./run.sh [new | world number]\n";
        return EXIT_FAILURE;
    }

    const fs::path file = fileOf(*seed);
    std::cout << (fs::exists(file) ? "Continuing" : "Creating") << " world " << *seed << " (./run.sh " << *seed << " brings it back)" << std::endl;
    std::optional<Game> game;
    try
    {
        game.emplace(*seed, file);
    }
    catch (const std::runtime_error& error)
    {
        std::cerr << "Cannot open " << file.string() << ": " << error.what()
                  << ".\nThe file was left as it is. Start another world with ./run.sh new\n";
        return EXIT_FAILURE;
    }

    const int result = runApp(*game, "cppGame", argv[0]);
    if (!game->save())
    {
        std::cerr << "Could not save to " << file.string() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "Saved to " << file.string() << '\n';
    return result;
}
