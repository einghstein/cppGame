#include "WorldGen.h"
#include "Noise.h"
#include "content/Ores.h"
#include <array>

namespace
{
constexpr float ContinentSize = 420, ClimateSize = 240, MountainSize = 230, HillSize = 75, RiverSize = 260; // in metres
constexpr int SnowLine = 84, TreeLine = 74;
constexpr int Region = 72;    // one building at most per 72 x 72 blocks
constexpr int Yard = 2;       // level ground kept around buildings
constexpr int PlantSpacing = 5, PlantReach = 4;

// Different numbers for different uses, so that e.g. rivers don't follow the shape of hills.
enum Use : unsigned { Continent = 1000, Temperature = 2000, Wetness = 3000, Hills = 4000, Mountains = 5000, Ridges = 6000,
                      Rivers = 7000, CaveA = 8000, CaveB = 9000, CaveMouths = 10000, Crystals = 11000, PlantSpots = 12000, Sites = 13000, OreVeins = 14000, Cover = 15000 };

int divideDown(int value, int by) { return value >= 0 ? value / by : -((-value + by - 1) / by); }

float square(float v) { return v * v; }
}

WorldGen::Ground WorldGen::groundAt(int x, int z) const
{
    const float fx = float(x), fz = float(z);
    const auto climate = [&](Use use) { return std::clamp((Noise::layered(fx / ClimateSize, fz / ClimateSize, 3, seed + use) - 0.5f) * 2.4f + 0.5f, 0.f, 1.f); };
    const float temperature = climate(Temperature), wetness = climate(Wetness);

    // The biome with the best matching climate wins, but the shape of the land is a mix of all of them.
    const Biome* best = nullptr;
    float bestWeight = -1, total = 0, height = 0, hills = 0, mountains = 0;
    for (const Biome& biome : biomes())
    {
        const float weight = std::exp(-60 * (square(temperature - biome.temperature) + square(wetness - biome.wetness))) + 1e-9f;
        total += weight;
        height += biome.height * weight;
        hills += biome.hills * weight;
        mountains += biome.mountains * weight;
        if (weight > bestWeight)
        {
            bestWeight = weight;
            best = &biome;
        }
    }

    const float hill = Noise::layered(fx / HillSize, fz / HillSize, 4, seed + Hills);
    const float ridge = 1 - std::abs(2 * Noise::layered(fx / 95, fz / 95, 4, seed + Ridges) - 1);
    const float mountainous = smoothstep(0.52f, 0.75f, Noise::layered(fx / MountainSize, fz / MountainSize, 2, seed + Mountains));
    float land = (height + hills * hill * hill * 1.6f + mountains * mountainous * (0.25f + 0.9f * ridge * ridge)) / total;

    const float river = std::abs(Noise::layered(fx / RiverSize, fz / RiverSize, 3, seed + Rivers) - 0.5f);
    land = mix(-4, land, smoothstep(0.008f, 0.05f + 0.05f * mountainous, river));
    const float inland = smoothstep(0.30f, 0.42f, Noise::layered(fx / ContinentSize, fz / ContinentSize, 3, seed + Continent));
    land = mix(-16, land, inland);

    return {std::clamp(SeaLevel + 1 + int(std::floor(land)), 6, Chunk::Height - 20), best};
}

Chunk WorldGen::generate(Cell corner) const
{
    Chunk chunk{corner};
    const Heights ground = fillGround(chunk);
    carveCaves(chunk, ground);
    hideOres(chunk);
    const std::vector<Site> sites = sitesNear(chunk);
    growPlants(chunk, sites);
    growCover(chunk, ground);
    for (const Site& site : sites)
        putBuilding(chunk, site);
    return chunk;
}

WorldGen::Heights WorldGen::fillGround(Chunk& chunk) const
{
    constexpr int Row = Chunk::Size + 1; // one extra on two sides, to see how steep the ground is
    Heights ground;
    for (int z = 0; z < Row; ++z)
        for (int x = 0; x < Row; ++x)
            ground.push_back(groundAt(chunk.corner.x + x, chunk.corner.z + z));

    for (int z = 0; z < Chunk::Size; ++z)
        for (int x = 0; x < Chunk::Size; ++x)
        {
            const auto& [height, biome] = ground[std::size_t(z * Row + x)];
            const int steepness = std::max(std::abs(ground[std::size_t(z * Row + x + 1)].height - height),
                                           std::abs(ground[std::size_t((z + 1) * Row + x)].height - height));
            Block surface = biome->surface, below = biome->below;
            if (height <= SeaLevel + 1)
                surface = below = Block::Sand;
            else if (steepness > 2 || height > TreeLine)
                surface = below = Block::Stone;
            if (height > SnowLine && steepness <= 3)
                surface = Block::Snow;

            const Cell column = chunk.corner + Cell{x, 0, z};
            chunk.set(column, Block::Bedrock);
            for (int y = 1; y < height; ++y)
                chunk.set(column + Cell{0, y, 0}, y == height - 1 ? surface : y > height - 5 ? below : Block::Stone);
            for (int y = height; y < SeaLevel; ++y)
                chunk.set(column + Cell{0, y, 0}, Block::Water);
        }
    return ground;
}

bool WorldGen::caveMayOpen(int x, int z) const
{
    return Noise::smooth(float(x) / 26, float(z) / 26, seed + CaveMouths) > 0.68f;
}

// Tunnels run where two noises are both close to their middle value: each alone would be a winding
// wall, and two walls cross in a winding line.
void WorldGen::carveCaves(Chunk& chunk, const Heights& ground) const
{
    // The noise is worked out for every 4th block and blended in between, which is many times faster.
    constexpr int Step = 4, Wide = Chunk::Size / Step + 1, Tall = 96 / Step + 1;
    constexpr float ThicknessSquared = 0.0045f;
    std::array<std::array<float, Wide * Wide * Tall>, 2> samples;
    for (int z = 0; z < Wide; ++z)
        for (int y = 0; y < Tall; ++y)
            for (int x = 0; x < Wide; ++x)
            {
                const Vec3 p = (chunk.corner + Cell{x * Step, y * Step, z * Step}).corner() * Vec3{1 / 30.f, 1 / 18.f, 1 / 30.f};
                const std::size_t i = std::size_t(x + Wide * (y + Tall * z));
                samples[0][i] = Noise::smooth(p, seed + CaveA) - 0.5f;
                samples[1][i] = Noise::smooth(p, seed + CaveB) - 0.5f;
            }
    const auto sampleAt = [&](const auto& field, int x, int y, int z)
    {
        const float fx = float(x % Step) / Step, fy = float(y % Step) / Step, fz = float(z % Step) / Step;
        const auto at = [&](int dx, int dy, int dz) { return field[std::size_t(x / Step + dx + Wide * (y / Step + dy + Tall * (z / Step + dz)))]; };
        return mix(mix(mix(at(0, 0, 0), at(1, 0, 0), fx), mix(at(0, 1, 0), at(1, 1, 0), fx), fy),
                   mix(mix(at(0, 0, 1), at(1, 0, 1), fx), mix(at(0, 1, 1), at(1, 1, 1), fx), fy), fz);
    };

    for (int z = 0; z < Chunk::Size; ++z)
        for (int x = 0; x < Chunk::Size; ++x)
        {
            const Cell column = chunk.corner + Cell{x, 0, z};
            const int height = ground[std::size_t(z * (Chunk::Size + 1) + x)].height;
            const bool open = height > SeaLevel + 4 && caveMayOpen(column.x, column.z);
            const int top = std::min(open ? height : height - 6, (Tall - 1) * Step);
            for (int y = 4; y < top; ++y)
            {
                if (square(sampleAt(samples[0], x, y, z)) + square(sampleAt(samples[1], x, y, z)) > ThicknessSquared)
                    continue;
                const Cell cell = column + Cell{0, y, 0};
                const bool onFloor = typeOf(chunk.get(cell + Cell{0, -1, 0})).solid;
                const bool crystal = onFloor && y < height - 8 && Noise::random(cell, seed + Crystals) < 0.012f;
                chunk.set(cell, crystal ? Block::Crystal : Block::Air);
            }
        }
}

// A vein starts at a random spot and wanders through the stone from there.
void WorldGen::hideOres(Chunk& chunk) const
{
    unsigned use = seed + OreVeins;
    const auto random = [&](int choices) { return int(Noise::random(chunk.corner, use++) * float(choices)); };
    for (const Ore& ore : ores())
        for (int vein = 0; vein < ore.veins; ++vein)
        {
            Cell cell = chunk.corner + Cell{random(Chunk::Size), ore.lowest + random(ore.highest - ore.lowest + 1), random(Chunk::Size)};
            for (int i = 0; i < ore.size; ++i)
            {
                if (chunk.get(cell) == Block::Stone)
                    chunk.set(cell, ore.block);
                const int step = random(2) * 2 - 1, axis = random(3);
                cell = cell + Cell{axis == 0 ? step : 0, axis == 1 ? step : 0, axis == 2 ? step : 0};
            }
        }
}

void WorldGen::growPlants(Chunk& chunk, const std::vector<Site>& sites) const
{
    // At most one plant per patch. Also look a bit outside the chunk, for leaves that hang into it.
    const Cell low = chunk.corner - Cell{PlantReach, 0, PlantReach}, high = chunk.corner + Cell{Chunk::Size + PlantReach, 0, Chunk::Size + PlantReach};
    for (int pz = divideDown(low.z, PlantSpacing); pz * PlantSpacing < high.z; ++pz)
        for (int px = divideDown(low.x, PlantSpacing); px * PlantSpacing < high.x; ++px)
        {
            const int x = px * PlantSpacing + int(Noise::random(px, pz, seed + PlantSpots) * 3);
            const int z = pz * PlantSpacing + int(Noise::random(px, pz, seed + PlantSpots + 1) * 3);
            const float chance = Noise::random(px, pz, seed + PlantSpots + 2);
            if (chance > 0.95f) // quick way out before working out the ground
                continue;
            const auto [height, biome] = groundAt(x, z);
            const float clump = 0.35f + 1.3f * Noise::smooth(float(x) / 35, float(z) / 35, seed + PlantSpots + 3); // thickets and glades
            if (chance > biome->plantDensity * clump || height <= SeaLevel + 1 || height > TreeLine || caveMayOpen(x, z))
                continue;
            if (std::any_of(sites.begin(), sites.end(), [&](const Site& site) { return site.covers(x, z, 7); }))
                continue;
            biome->plant(chunk, {x, height, z}, seed + PlantSpots + 4);
        }
}

// Grass and flowers, wherever the ground is still as the biome made it and nothing else stands there.
void WorldGen::growCover(Chunk& chunk, const Heights& ground) const
{
    for (int z = 0; z < Chunk::Size; ++z)
        for (int x = 0; x < Chunk::Size; ++x)
        {
            const auto& [height, biome] = ground[std::size_t(z * (Chunk::Size + 1) + x)];
            const Cell cell = chunk.corner + Cell{x, height, z};
            if (chunk.get(cell) != Block::Air || chunk.get(cell - Cell{0, 1, 0}) != biome->surface || height > TreeLine)
                continue;
            const float patches = 0.2f + 1.6f * Noise::smooth(float(cell.x) / 11, float(cell.z) / 11, seed + Cover);
            float dice = Noise::random(cell.x, cell.z, seed + Cover + 1);
            for (const Share& share : biome->cover)
            {
                dice -= share.chance * patches;
                if (dice < 0)
                {
                    chunk.set(cell, share.block);
                    break;
                }
            }
        }
}

bool WorldGen::Site::covers(int x, int z, int margin) const
{
    return x >= corner.x - margin && x < corner.x + blueprint->width() + margin && z >= corner.z - margin && z < corner.z + blueprint->depth() + margin;
}

std::optional<WorldGen::Site> WorldGen::siteIn(int regionX, int regionZ) const
{
    const auto random = [&](unsigned i) { return Noise::random(regionX, regionZ, seed + Sites + i); };
    if (random(0) > 0.7f)
        return std::nullopt;
    const auto choices = Blueprints::scattered();
    const Blueprint& blueprint = *choices[std::size_t(random(1) * float(choices.size()))];
    const int x = regionX * Region + int(random(2) * float(Region - blueprint.width()));
    const int z = regionZ * Region + int(random(3) * float(Region - blueprint.depth()));

    // Only on dry and fairly level ground
    int lowest = Chunk::Height, highest = 0;
    for (const int dz : {0, blueprint.depth() / 2, blueprint.depth()})
        for (const int dx : {0, blueprint.width() / 2, blueprint.width()})
        {
            const int height = groundAt(x + dx, z + dz).height;
            lowest = std::min(lowest, height);
            highest = std::max(highest, height);
        }
    if (lowest <= SeaLevel + 1 || highest - lowest > 3 || highest > TreeLine)
        return std::nullopt;
    return Site{{x, (lowest + highest) / 2 - 1, z}, &blueprint};
}

std::vector<WorldGen::Site> WorldGen::sitesNear(const Chunk& chunk) const
{
    constexpr int Margin = 12; // how far a building can matter to its surroundings
    std::vector<Site> sites;
    for (int rz = divideDown(chunk.corner.z - Margin, Region); rz * Region < chunk.corner.z + Chunk::Size + Margin; ++rz)
        for (int rx = divideDown(chunk.corner.x - Margin, Region); rx * Region < chunk.corner.x + Chunk::Size + Margin; ++rx)
            if (const auto site = siteIn(rx, rz))
                sites.push_back(*site);
    return sites;
}

void WorldGen::putBuilding(Chunk& chunk, const Site& site) const
{
    // Level the ground first: fill up holes underneath, clear away what sticks out above.
    for (int z = -Yard; z < site.blueprint->depth() + Yard; ++z)
        for (int x = -Yard; x < site.blueprint->width() + Yard; ++x)
        {
            const Cell floor = site.corner + Cell{x, 0, z};
            if (!chunk.contains(floor))
                continue;
            const Biome& biome = *groundAt(floor.x, floor.z).biome;
            for (int y = 1; y < 12 && !typeOf(chunk.get(floor - Cell{0, y, 0})).solid; ++y)
                chunk.set(floor - Cell{0, y, 0}, biome.below);
            chunk.set(floor, biome.surface);
            for (int y = 1; y <= site.blueprint->height(); ++y)
                chunk.set(floor + Cell{0, y, 0}, Block::Air);
        }
    Blueprints::build(chunk, *site.blueprint, site.corner);
}

Cell WorldGen::startPosition() const
{
    for (int ring = 0; ring < 100; ++ring) // search outward from the middle
        for (int rz = -ring; rz <= ring; ++rz)
            for (int rx = -ring; rx <= ring; ++rx)
                if (std::max(std::abs(rx), std::abs(rz)) == ring)
                    if (const auto site = siteIn(rx, rz); site && site->blueprint == &Blueprints::Cabin)
                    {
                        Cell place = site->corner + Cell{site->blueprint->width() / 2, 0, site->blueprint->depth() + Yard + 4};
                        place.y = groundAt(place.x, place.z).height;
                        return place;
                    }
    return {0, groundAt(0, 0).height, 0};
}
