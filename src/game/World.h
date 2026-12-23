#pragma once
#include "WorldGen.h"
#include <map>
#include <optional>

struct Box
{
    Vec3 min, max;
    bool overlaps(Cell c) const
    {
        return min.x < c.x + 1 && max.x > c.x && min.y < c.y + 1 && max.y > c.y && min.z < c.z + 1 && max.z > c.z;
    }
    Vec3 center() const { return (min + max) * 0.5f; }
    float hitBy(Vec3 from, Vec3 direction) const; // how far a ray flies before it enters; INFINITY if it misses
};

// The blocks and every question the game asks about them. The world is endless: only the land around
// the player is kept, the rest is generated when it comes into view. Changed land is remembered.
class World
{
public:
    static constexpr int Height = Chunk::Height;
    static constexpr int ViewSize = 512; // width of the land that is kept. A power of two

    explicit World(unsigned seed); // empty until loadAround is called

    Block get(Cell cell) const;   // Bedrock where nothing is loaded, so nothing can fall out of the world
    void set(Cell cell, Block block);
    void remove(Cell cell); // leaves air, or water if that runs in from a neighbour
    bool solid(Cell cell) const { return typeOf(get(cell)).solid; }
    bool liquid(Cell cell) const { return typeOf(get(cell)).liquid; }

    bool changed(Cell cell) const { return loaded(cell) && slots[slotIndex(cell)].edited; } // by the player, somewhere in that chunk

    bool overlapsSolid(const Box& box) const;
    int groundHeight(int x, int z) const; // y of the first free spot above the highest solid block
    Vec3 standingPlace(Vec3 near) const;  // on top of everything in that column

    struct Target { Cell cell, normal; float distance; }; // normal points out of the face that was hit
    std::optional<Target> raycast(Vec3 from, Vec3 direction, float reach, bool byHand = false) const; // byHand: also stops at what can be broken, such as open doors

    // The middle of the nearest lamp within this distance whose light gets there.
    std::optional<Vec3> lampNear(Vec3 place, float radius) const;

    void follow(Vec3 place);     // every tick: keeps the loaded land centred here, a chunk at a time
    void loadAround(Vec3 place); // all at once, for starting and teleporting

    std::vector<Chunk> editedLand() const; // everything the player changed, for saving
    void restore(Chunk chunk);             // puts back changed land. Call before loadAround

    void draw(Scene& scene, Vec3 viewer);
    Cell visibleCorner() const { return voxels.origin; } // of the land that is kept, ViewSize wide

    const WorldGen generator;

private:
    static constexpr int ChunksAcross = ViewSize / Chunk::Size;

    // Voxels is a grid of slots, one chunk each, that are reused as the player moves.
    struct Slot
    {
        Cell corner;
        bool loaded = false;
        bool edited = false; // changed by the player, so it can't be generated again
    };
    std::size_t slotIndex(Cell cell) const;
    bool loaded(Cell cell) const { return voxels.contains(cell) && slots[slotIndex(cell)].loaded; }

    void moveView(Vec3 place);
    Chunk create(Cell corner) const;
    void put(const Chunk& chunk);
    Chunk copyOf(const Slot& slot) const;
    void unload(Slot& slot);

    Voxels voxels;
    std::vector<Slot> slots;
    std::vector<Cell> missing;            // chunks in view still to be made, nearest last
    std::map<std::pair<int, int>, Chunk> editedChunks; // changed chunks that are out of view
    std::vector<Cell> lamps;              // blocks that glow
};
