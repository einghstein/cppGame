#include "Game.h"
#include "SaveGame.h"
#include "content/Controls.h"
#include "content/Creatures.h"
#include "content/Goals.h"

namespace
{
constexpr float AutosaveSeconds = 60;
constexpr float SometimesChance = 0.2f; // of getting BlockType::sometimes
constexpr float SkipSpeed = 60; // how much faster time passes while the skip key is held
}

Game::Game(unsigned seed, std::filesystem::path file)
    : world(seed),
      startPosition(world.generator.startPosition().center() - Vec3{0, 0.5f, 0}),
      home(startPosition),
      player(spawn<Player>(startPosition)),
      saveFile(std::move(file))
{
    if (!saveFile.empty())
        settings.remember(saveFile.parent_path() / "settings.txt");
    if (!saveFile.empty() && std::filesystem::exists(saveFile))
    {
        SaveGame::read(*this, saveFile);
        world.loadAround(player.position);
        if (world.overlapsSolid(player.bounds())) // the land may have changed if WorldGen was edited
            player.respawnAt(world.standingPlace(player.position));
    }
    else
    {
        goHome();
        home = player.position; // a cave may have opened under the usual place
    }

    for (int i = 0; i < 40; ++i)
        populate(15);
}

void Game::goHome()
{
    world.loadAround(home);
    player.respawnAt(home);
    Box under = player.bounds();
    under.min.y -= 0.1f;
    if (world.overlapsSolid(player.bounds()) || !world.overlapsSolid(under)) // built over, or dug away
        player.respawnAt(world.standingPlace(home));
}

void Game::faint()
{
    goHome();
    player.health = progress[Skill::Health];
    dayNight.setHour(7);
    hud.blink();
    hud.say("You fainted. You wake up at home, the next morning.", 8);
}

void Game::letTimePass(float seconds)
{
    const bool wasDark = dayNight.dark();
    dayNight.pass(seconds);
    if (dayNight.dark() && !wasDark)
        hud.say(settings[Option::Danger] > 0 ? "Night falls. Shades stay away from lamps." : "Night falls.", 8);
    weather.pass(seconds);
    changeBlocks(seconds);
}

// Looks at random blocks around the player, so often that each one gets its turn about once a minute.
// Untouched land stays as it was made, so it doesn't have to be saved.
void Game::changeBlocks(float seconds)
{
    constexpr float Reach = 32, Up = 16, PerSecond = 4 * Reach * Reach * 2 * Up / 60;
    for (blocksToVisit += seconds * PerSecond; blocksToVisit >= 1; --blocksToVisit)
    {
        const Cell cell = cellAt(player.position + Vec3{randomBetween(-Reach, Reach), randomBetween(-Up, Up), randomBetween(-Reach, Reach)});
        if (const auto change = typeOf(world.get(cell)).asTimePasses; change && world.changed(cell))
            change(*this, cell);
    }
}

std::optional<Vec3> Game::lightNear(Vec3 place, float radius) const
{
    std::optional<Vec3> nearest = world.lampNear(place, radius);
    for (const auto& entity : entities)
        if (const float distance = length(entity->position - place); entity->shines && distance < (nearest ? length(*nearest - place) : radius))
            nearest = entity->position;
    return nearest;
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

// They appear as far away as their kind wants, or a bit closer while the game starts.
void Game::populate(float nearest)
{
    for (const CreatureKind& kind : creatures())
    {
        if (std::count_if(entities.begin(), entities.end(), [&](const auto& entity) { return entity->kind == &kind; }) >= kind.howMany)
            continue;

        if ((kind.onlyInDark && !dayNight.dark()) || (kind.dangerous && settings[Option::Danger] == 0))
            continue;

        // Try one random spot; if it is no good, there is always the next time.
        const Vec3 spot = player.position + directionFrom(randomBetween(0, 2 * Pi), 0) * randomBetween(std::min(nearest, kind.nearest), kind.farthest);
        const Vec3 place = world.standingPlace(spot);
        const Cell feet = cellAt(place);
        const Block here = world.get(feet), ground = here == Block::Air || typeOf(here).plant ? world.get(feet + Cell{0, -1, 0}) : here;
        if (std::find(kind.ground.begin(), kind.ground.end(), ground) == kind.ground.end())
            continue;
        if (kind.onlyInDark && lightNear(feet.center(), 12))
            continue;
        entities.push_back(kind.make(place));
        entities.back()->kind = &kind;
    }
}

void Game::checkGoal()
{
    if (goal >= int(goals().size()) || !goals()[std::size_t(goal)].reached(*this))
        return;
    hud.say(std::string("Done: ") + goals()[std::size_t(goal)].text, 6);
    sound(Sound::Reached, player.position);
    ++goal;
    progress.gain(*this, Experience::Goal);
}

void Game::makeNature(float dt)
{
    untilNature -= dt;
    if (untilNature > 0)
        return;
    untilNature = randomBetween(3, 10);
    const Cell feet = cellAt(player.position);
    const auto ground = world.generator.groundAt(feet.x, feet.z);
    const bool deepDown = feet.y < ground.height - 6;
    const Vec3 somewhere = player.position + directionFrom(randomBetween(0, 2 * Pi), 0.4f) * randomBetween(5, 15);
    sound(deepDown ? Sound::Drip : dayNight.dark() ? ground.biome->atNight : ground.biome->byDay, somewhere);
}

bool Game::give(Item item, int count)
{
    if (player.inventory.add(item, count))
        return true;
    hud.say(std::string("No room for ") + typeOf(item).name);
    return false;
}

bool Game::dig(Cell cell)
{
    const BlockType& type = typeOf(world.get(cell));
    if (!type.breakable)
        return false;
    if (!chests.empty(cell))
    {
        hud.say("There is something in this chest. Empty it first.", 4);
        return false;
    }
    world.remove(cell);
    if (type.howMany > 0)
    {
        const bool lucky = type.drops && type.experience > 0 && randomBetween(0, 100) < progress[Skill::Luck];
        give(type.drops ? type.drops : type.id, type.howMany * (lucky ? 2 : 1));
    }
    if (type.experience > 0)
        progress.gain(*this, type.experience);
    if (type.sometimes && randomBetween(0, 1) < SometimesChance)
        give(type.sometimes);
    if (const Cell above = cell + Cell{0, 1, 0}; typeOf(world.get(above)).plant) // it has nothing to stand on any more
        dig(above);
    return true;
}

void Game::tick(const Input& newInput)
{
    input = newInput;
    time += TickSeconds;
    letTimePass(TickSeconds * (input.down(Controls::SkipTime) ? SkipSpeed : 1));
    weather.update(*this, TickSeconds);
    if (input.pressed(Controls::Respawn))
        goHome();
    crafting.update(*this, TickSeconds);
    map.update(*this);
    chests.update(*this);
    progress.update(*this);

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
    populate();
    checkGoal();
    makeNature(TickSeconds);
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
    scene.volume = settings[Option::Volume] / 100;
    if (scene.tones.empty())
        for (int i = 0; i < int(Sound::Count); ++i)
            scene.tones.push_back(toneOf(Sound(i)));
    std::swap(scene.sounds, sounds);
    sounds.clear();
    dayNight.draw(scene);
    weather.draw(scene);
    world.draw(scene, player.position);
    for (const auto& entity : entities)
        entity->draw(scene, blend);
    scene.camera.fov = settings[Option::ViewAngle];
    hud.draw(scene, *this);
}
