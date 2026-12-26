#pragma once
#include "Chests.h"
#include "Crafting.h"
#include "DayNight.h"
#include "Hud.h"
#include "Map.h"
#include "Player.h"
#include "Progress.h"
#include "Random.h"
#include "Settings.h"
#include "Weather.h"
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
    void whilePaused(const Input& input) override { settings.choose(input); }
    void draw(Scene& scene, float blend) override;

    // Puts something in the player's inventory. False, with a message, if there is no room.
    bool give(Item item, int count = 1);

    bool dig(Cell cell); // breaks a block and gives the player what it drops; false if that is not possible

    // Lets the player hear something. The volume is 0..1 and fades with the distance.
    void sound(Sound sound, Vec3 place, float volume = 1) { sounds.push_back({int(sound), place, volume}); }

    // The nearest lamp whose light gets there, or shining creature or thing, within this distance.
    std::optional<Vec3> lightNear(Vec3 place, float radius) const;

    void faint(); // the player ran out of health

    // Everything that happens by itself: the sun moves, the weather changes, plants grow. Normally
    // a tick at a time, or a whole night at once when the player sleeps.
    void letTimePass(float seconds);

    // Creates anything derived from Entity:  game.spawn<Slime>(position);
    template <class T, class... Args>
    T& spawn(Args&&... args)
    {
        auto entity = std::make_unique<T>(std::forward<Args>(args)...);
        T& reference = *entity;
        entities.push_back(std::move(entity));
        return reference;
    }

    Settings settings;
    Input input; // this tick's controls
    World world;
    DayNight dayNight;
    Weather weather;
    std::vector<std::unique_ptr<Entity>> entities; // everything alive, including the player
    const Vec3 startPosition;
    Vec3 home; // where the player wakes up; changed by sleeping in a bed
    Player& player;
    Crafting crafting;
    Map map;
    Chests chests;
    Progress progress;
    Hud hud;
    int goal = 0; // the current one of goals(), or their number if all are reached

private:
    void goHome();
    void changeBlocks(float seconds); // calls BlockType::asTimePasses here and there
    void startSaving();
    bool finishSaving();
    void populate(float nearest = INFINITY); // keeps creatures around, wherever the player goes
    void checkGoal();
    void makeNature(float dt); // birds, wind and so on

    std::vector<Scene::Noise> sounds; // since the last picture
    float time = 0;
    float untilNature = 5; // seconds
    float blocksToVisit = 0;
    std::filesystem::path saveFile;
    float sinceSave = 0;      // seconds
    std::future<bool> saving; // set while a save is being written in the background
};
