#pragma once
#include "Repeat.h"
#include "content/Recipes.h"

class Game;
class Inventory;

// Making things out of other things. While the list is open, the wheel and the mouse buttons
// belong to it instead of the player's hands.
class Crafting
{
public:
    void update(Game& game, float dt);
    bool isOpen() const { return open; }
    void close() { open = false; }
    int selectedRecipe() const { return selected; }

    static bool possible(const Inventory& inventory, const Recipe& recipe);

private:
    void make(Game& game, const Recipe& recipe);

    bool open = false;
    int selected = 0;
    Repeat making{0.4f, 0.12f};
};
