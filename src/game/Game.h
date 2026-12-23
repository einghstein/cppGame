#pragma once
#include "DayNight.h"
#include "Hud.h"
#include "Player.h"
#include "Random.h"
#include "World.h"
#include "engine/App.h"
#include <filesystem>
#include <future>
#include <memory>

// The whole game: what exists and in which order things happen.
class Game : public AppGame
{
public:
    // The seed decides what the world looks like. With a save file the game continues from it if it
    // exists, and stores itself there every minute. Throws std::runtime_error if the file is damaged.
    explicit Game(unsigned seed, std::filesystem::path saveFile = {});

    bool save(); // right now, waiting until it is done; false if it could not be stored

    void tick(const Input& input) override;
    void draw(Scene& scene, float blend) override;

    // Puts something in the player's inventory. False, with a message, if there is no room.
    bool give(Item item, int count = 1);

    // Creates anything derived from Entity:  game.spawn<Slime>(position);
    template <class T, class... Args>
    T& spawn(Args&&... args)
    {
        auto entity = std::make_unique<T>(std::forward<Args>(args)...);
        T& reference = *entity;
        entities.push_back(std::move(entity));
        return reference;
    }

    Input input; // this tick's controls
    World world;
    DayNight dayNight;
    std::vector<std::unique_ptr<Entity>> entities; // everything alive, including the player
    Vec3 startPosition;
    Player& player;
    Hud hud;

private:
    void goToStart();
    void startSaving();
    bool finishSaving();
    void populate(float minDistance); // keeps creatures around, wherever the player goes

    float time = 0;
    std::filesystem::path saveFile;
    float sinceSave = 0;      // seconds
    std::future<bool> saving; // set while a save is being written in the background
};
