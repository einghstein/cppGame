#pragma once
#include "World.h"

class Game;

// The land around the player seen from above, drawn over the picture while it is open.
class Map
{
public:
    void update(const Game& game);
    void draw(Scene& scene, const Game& game) const;
    bool isOpen() const { return open; }
    void close() { open = false; }

private:
    // One spot for every few blocks. Like the blocks in World, spots wrap around as the player moves.
    static constexpr int Step = 4, Across = World::ViewSize / Step;
    struct Spot { Vec3 color; int height = 0; };
    static std::size_t indexOf(Cell cell); // of the spot this block belongs to
    void look(const World& world, int row); // at the land along one row, from above

    bool open = false;
    int rowsSeen = 0; // since it was opened
    std::vector<Spot> spots = std::vector<Spot>(std::size_t(Across) * Across);
};
