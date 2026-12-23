#include "World.h"
#include <atomic>
#include <thread>

namespace
{
constexpr Cell ChunkSize{Chunk::Size, Chunk::Height, Chunk::Size};

Cell chunkCorner(Cell cell) { return {cell.x & ~(Chunk::Size - 1), 0, cell.z & ~(Chunk::Size - 1)}; }
}

float Box::hitBy(Vec3 from, Vec3 direction) const
{
    float enter = 0, leave = INFINITY;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (std::abs(direction[axis]) < 1e-6f)
        {
            if (from[axis] < min[axis] || from[axis] > max[axis])
                return INFINITY;
            continue;
        }
        const float a = (min[axis] - from[axis]) / direction[axis], b = (max[axis] - from[axis]) / direction[axis];
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
    }
    return enter <= leave ? enter : INFINITY;
}

World::World(unsigned seed) : generator(seed)
{
    voxels.size = {ViewSize, Height, ViewSize};
    voxels.ids.resize(std::size_t(ViewSize) * Height * ViewSize);
    slots.resize(ChunksAcross * ChunksAcross);
}

// ---- Loading land ----

std::size_t World::slotIndex(Cell cell) const
{
    constexpr int Mask = ViewSize - 1;
    return std::size_t((cell.z & Mask) / Chunk::Size * ChunksAcross + (cell.x & Mask) / Chunk::Size);
}

void World::follow(Vec3 place)
{
    constexpr float Slack = 20; // walk this far off centre before the view moves along
    const Vec3 centre = (voxels.origin + Cell{ViewSize / 2 + Chunk::Size / 2, 0, ViewSize / 2 + Chunk::Size / 2}).corner();
    if (std::max(std::abs(place.x - centre.x), std::abs(place.z - centre.z)) > Slack)
        moveView(place);

    if (!missing.empty())
    {
        const Cell nearest = missing.back();
        missing.pop_back();
        put(create(nearest));
    }
}

void World::loadAround(Vec3 place)
{
    moveView(place);
    std::vector<std::optional<Chunk>> made(missing.size());
    {
        std::atomic<std::size_t> next = 0;
        std::vector<std::jthread> workers; // they are waited for at the end of this block
        for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i)
            workers.emplace_back([&]
            {
                for (std::size_t job; (job = next++) < missing.size();)
                    made[job] = create(missing[job]);
            });
    }
    for (const auto& chunk : made)
        put(*chunk);
    missing.clear();
}

void World::moveView(Vec3 place)
{
    voxels.origin = chunkCorner(cellAt(place)) - Cell{ViewSize / 2, 0, ViewSize / 2};
    missing.clear();
    for (int z = 0; z < ChunksAcross; ++z)
        for (int x = 0; x < ChunksAcross; ++x)
        {
            const Cell corner = voxels.origin + Cell{x * Chunk::Size, 0, z * Chunk::Size};
            Slot& slot = slots[slotIndex(corner)];
            if (slot.loaded && slot.corner == corner)
                continue;
            if (slot.loaded)
                unload(slot);
            slot.corner = corner;
            missing.push_back(corner);
        }
    std::erase_if(lamps, [&](Cell lamp) { return !loaded(lamp); });

    const auto distance = [&](Cell c) { return std::hypot(float(c.x + Chunk::Size / 2) - place.x, float(c.z + Chunk::Size / 2) - place.z); };
    std::sort(missing.begin(), missing.end(), [&](Cell a, Cell b) { return distance(a) > distance(b); });
}

Chunk World::create(Cell corner) const
{
    const auto edited = editedChunks.find({corner.x, corner.z});
    return edited != editedChunks.end() ? edited->second : generator.generate(corner);
}

void World::put(const Chunk& chunk)
{
    Slot& slot = slots[slotIndex(chunk.corner)];
    slot.loaded = true;
    slot.edited = editedChunks.erase({chunk.corner.x, chunk.corner.z}) > 0;
    for (int z = 0; z < Chunk::Size; ++z)
        for (int y = 0; y < Chunk::Height; ++y)
            for (int x = 0; x < Chunk::Size; ++x)
            {
                const Cell cell = chunk.corner + Cell{x, y, z};
                const Block block = chunk.get(cell);
                voxels.ids[voxels.index(cell)] = std::uint8_t(block);
                if (typeOf(block).look.glow > 0)
                    lamps.push_back(cell);
            }
    voxels.changed.push_back({chunk.corner, ChunkSize});
}

Chunk World::copyOf(const Slot& slot) const
{
    Chunk copy{slot.corner};
    auto to = copy.blocks.begin(); // both store rows along x, then y, then z
    for (int z = 0; z < Chunk::Size; ++z)
        for (int y = 0; y < Chunk::Height; ++y)
        {
            const auto row = voxels.ids.begin() + std::ptrdiff_t(voxels.index(slot.corner + Cell{0, y, z}));
            to = std::transform(row, row + Chunk::Size, to, [](std::uint8_t id) { return Block(id); });
        }
    return copy;
}

std::vector<Chunk> World::editedLand() const
{
    std::vector<Chunk> land;
    for (const Slot& slot : slots)
        if (slot.edited)
            land.push_back(copyOf(slot));
    for (const auto& [corner, chunk] : editedChunks)
        land.push_back(chunk);
    return land;
}

void World::restore(Chunk chunk)
{
    const std::pair corner{chunk.corner.x, chunk.corner.z};
    editedChunks.insert_or_assign(corner, std::move(chunk));
}

void World::unload(Slot& slot)
{
    if (slot.edited)
        editedChunks[{slot.corner.x, slot.corner.z}] = copyOf(slot);
    for (int z = 0; z < Chunk::Size; ++z) // empty until the new land is ready
        for (int y = 0; y < Chunk::Height; ++y)
            std::fill_n(voxels.ids.begin() + std::ptrdiff_t(voxels.index(slot.corner + Cell{0, y, z})), Chunk::Size, std::uint8_t(0));
    voxels.changed.push_back({slot.corner, ChunkSize});
    slot.loaded = slot.edited = false;
}

// ---- Blocks ----

Block World::get(Cell cell) const
{
    return loaded(cell) ? Block(voxels.ids[voxels.index(cell)]) : Block::Bedrock;
}

void World::set(Cell cell, Block block)
{
    const Block old = get(cell);
    if (!loaded(cell) || old == block)
        return;
    voxels.ids[voxels.index(cell)] = std::uint8_t(block);
    voxels.changed.push_back({cell, {1, 1, 1}});
    slots[slotIndex(cell)].edited = true;

    if (typeOf(old).look.glow > 0)
        std::erase(lamps, cell);
    if (typeOf(block).look.glow > 0)
        lamps.push_back(cell);
}

void World::remove(Cell cell)
{
    for (const Cell side : {Cell{1, 0, 0}, Cell{-1, 0, 0}, Cell{0, 0, 1}, Cell{0, 0, -1}, Cell{0, 1, 0}})
        if (const Block neighbour = get(cell + side); typeOf(neighbour).liquid)
            return set(cell, neighbour);
    set(cell, Block::Air);
}

bool World::overlapsSolid(const Box& box) const
{
    const Cell low = cellAt(box.min), high = cellAt(box.max);
    for (int z = low.z; z <= high.z; ++z)
        for (int y = low.y; y <= high.y; ++y)
            for (int x = low.x; x <= high.x; ++x)
                if (solid({x, y, z}))
                    return true;
    return false;
}

int World::groundHeight(int x, int z) const
{
    int y = Height;
    while (y > 0 && !solid({x, y - 1, z}))
        --y;
    return y;
}

Vec3 World::standingPlace(Vec3 near) const
{
    const Cell column = cellAt(near);
    return Cell{column.x, groundHeight(column.x, column.z), column.z}.center() - Vec3{0, 0.5f, 0};
}

std::optional<World::Target> World::raycast(Vec3 from, Vec3 direction, float reach, bool byHand) const
{
    // Walk from block to block, always crossing whichever block edge comes first.
    Cell cell = cellAt(from), normal;
    for (float distance = 0; distance <= reach;)
    {
        if (loaded(cell) && (solid(cell) || (byHand && distance > 0 && typeOf(get(cell)).breakable)))
            return Target{cell, normal, distance};

        const Vec3 corner = cell.corner();
        int axis = 0;
        float nearest = INFINITY;
        for (int i = 0; i < 3; ++i)
        {
            if (std::abs(direction[i]) < 1e-6f)
                continue;
            const float edge = corner[i] + (direction[i] > 0 ? 1.f : 0.f);
            const float toEdge = (edge - from[i]) / direction[i];
            if (toEdge < nearest)
            {
                nearest = toEdge;
                axis = i;
            }
        }
        const int step = direction[axis] > 0 ? 1 : -1;
        const Cell move{axis == 0 ? step : 0, axis == 1 ? step : 0, axis == 2 ? step : 0};
        cell = cell + move;
        normal = {-move.x, -move.y, -move.z};
        distance = nearest;
    }
    return std::nullopt;
}

std::optional<Vec3> World::lampNear(Vec3 place, float radius) const
{
    std::optional<Vec3> nearest;
    for (const Cell lamp : lamps)
    {
        const Vec3 toLamp = lamp.center() - place;
        const float distance = length(toLamp);
        if (distance >= radius)
            continue;
        const auto hit = raycast(place, normalize(toLamp), radius);
        if (!hit || !(hit->cell == lamp))
            continue; // something is in between
        nearest = lamp.center();
        radius = distance;
    }
    return nearest;
}

void World::draw(Scene& scene, Vec3 viewer)
{
    if (!scene.voxels)
    {
        scene.voxels = &voxels;
        for (int i = 0; i < int(Block::Count); ++i)
            scene.blockLooks.push_back(typeOf(Block(i)).look);
    }

    // Only the closest lamps light their surroundings, which keeps huge builds fast.
    constexpr std::size_t MaxLamps = 32;
    const auto distance = [&](Cell c) { return length(c.center() - viewer); };
    std::vector<Cell> closest(std::min(MaxLamps, lamps.size()));
    std::partial_sort_copy(lamps.begin(), lamps.end(), closest.begin(), closest.end(),
                           [&](Cell a, Cell b) { return distance(a) < distance(b); });
    for (const Cell lamp : closest)
    {
        const Material& look = typeOf(get(lamp)).look;
        scene.light(lamp.center(), look.color * (look.glow * 7), 0.4f);
    }
}
