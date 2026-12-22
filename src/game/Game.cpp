#include "Game.h"
#include "Controls.h"
#include "SaveGame.h"
#include "Slime.h"
#include "WorldGen.h"

namespace
{
constexpr float AutosaveSeconds = 60;
}

Game::Game(unsigned seed, std::filesystem::path file)
    : world(seed),
      startPosition(world.generator.startPosition().center()),
      player(spawn<Player>(startPosition)),
      saveFile(std::move(file))
{
    if (!saveFile.empty() && std::filesystem::exists(saveFile))
    {
        SaveGame::read(*this, saveFile);
        world.loadAround(player.position);
        if (world.overlapsSolid(player.bounds())) // the land may have changed if WorldGen was edited
            player.respawnAt(world.standingPlace(player.position));
    }
    else
        goToStart();

    for (int i = 0; i < 40; ++i)
        populate(15);
}

void Game::goToStart()
{
    world.loadAround(startPosition);
    startPosition = world.standingPlace(startPosition);
    player.respawnAt(startPosition);
}

bool Game::save()
{
    startSaving();
    return finishSaving();
}

void Game::startSaving()
{
    finishSaving(); // never two at once
    sinceSave = 0;
    if (!saveFile.empty())
        saving = SaveGame::write(*this, saveFile);
}

// Waits for the save being written, if any, and tells the player how it went.
bool Game::finishSaving()
{
    if (!saving.valid())
        return true;
    const bool saved = saving.get();
    if (saved)
        hud.say("Saved");
    else
        hud.say("COULD NOT SAVE - is the disk full?", 20);
    return saved;
}

void Game::populate(float minDistance)
{
    constexpr int WantedCreatures = 14;
    const auto isCreature = [](const auto& entity) { return entity->leaveDistance > 0; };
    if (std::count_if(entities.begin(), entities.end(), isCreature) >= WantedCreatures)
        return;

    // Try one random spot; if it is no good, there is always the next time.
    const Vec3 spot = player.position + directionFrom(randomBetween(0, 2 * Pi), 0) * randomBetween(minDistance, 90);
    const Vec3 place = world.standingPlace(spot);
    const Cell feet = cellAt(place);
    const Block ground = world.get(feet + Cell{0, -1, 0});
    if ((ground == Block::Grass || ground == Block::Snow || ground == Block::Sand) && world.get(feet) == Block::Air)
        spawn<Slime>(place);
}

void Game::tick(const Input& newInput)
{
    input = newInput;
    time += TickSeconds;
    dayNight.update(TickSeconds, input.down(Controls::SkipTime));
    if (input.pressed(Controls::Respawn))
        goToStart();

    // By index, because update() may spawn new entities.
    for (std::size_t i = 0; i < entities.size(); ++i)
    {
        entities[i]->previousPosition = entities[i]->position;
        entities[i]->update(*this, TickSeconds);
        if (const float limit = entities[i]->leaveDistance; limit > 0 && length(entities[i]->position - player.position) > limit)
            entities[i]->gone = true;
    }
    std::erase_if(entities, [](const auto& entity) { return entity->gone; });
    world.follow(player.position);
    populate(50);
    hud.update(*this, TickSeconds);

    sinceSave += TickSeconds;
    if (sinceSave > AutosaveSeconds)
        startSaving();
    if (saving.valid() && saving.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        finishSaving();
}

void Game::draw(Scene& scene, float blend)
{
    scene.time = time;
    dayNight.draw(scene);
    world.draw(scene, player.position);
    for (const auto& entity : entities)
        entity->draw(scene, blend);
    hud.draw(scene, *this);
}
