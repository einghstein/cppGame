#pragma once
#include "content/Biomes.h"
#include "content/Blueprints.h"
#include <optional>

// Decides what the untouched world looks like. Everything follows from the seed and the position,
// so any piece of land can be made at any time, in any order, and always comes out the same.
class WorldGen
{
public:
    static constexpr int SeaLevel = 40;

    explicit WorldGen(unsigned seed) : seed(seed) {}

    // Makes one chunk. The steps are listed in here: add your own to put new things in the world.
    Chunk generate(Cell corner) const;

    struct Ground
    {
        int height;         // y of the first free spot above the ground
        const Biome* biome;
    };
    Ground groundAt(int x, int z) const;
    Cell startPosition() const; // in front of the cabin closest to the middle of the world

    const unsigned seed;

private:
    struct Site // a place where a building stands
    {
        Cell corner;
        const Blueprint* blueprint;
        bool covers(int x, int z, int margin) const;
    };
    using Heights = std::vector<Ground>; // (Size + 1) x (Size + 1), see fillGround

    Heights fillGround(Chunk& chunk) const;
    void carveCaves(Chunk& chunk, const Heights& ground) const;
    void hideOres(Chunk& chunk) const;
    void growPlants(Chunk& chunk, const std::vector<Site>& sites) const;
    void growCover(Chunk& chunk, const Heights& ground) const;
    void putBuilding(Chunk& chunk, const Site& site) const;

    bool caveMayOpen(int x, int z) const; // spots where caves reach the surface
    std::optional<Site> siteIn(int regionX, int regionZ) const;
    std::vector<Site> sitesNear(const Chunk& chunk) const;
};
