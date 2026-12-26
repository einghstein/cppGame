#pragma once
#include "engine/Math.h"
#include <cstdint>
#include <span>
#include <string>

class Game;
enum class Block : std::uint8_t; // see Blocks.h

// Things you can carry that are not blocks. To add one: add its name here and describe it in the
// table in Items.cpp.
enum class Thing : std::uint8_t
{
    SlimeBall, Seeds, Fish, Coal, GoldLump, Bomb, Firework, Glider, Boat, Wheat, Bread, FriedFish,
    Count
};

// What lies in an inventory slot: a block or a thing - the inventory doesn't care which.
struct Item
{
    static constexpr int FirstThing = 256;
    int id = 0; // 0 = nothing

    constexpr Item() = default;
    constexpr Item(Block block) : id(int(block)) {}
    constexpr Item(Thing thing) : id(FirstThing + int(thing)) {}

    bool operator==(const Item&) const = default;
    explicit operator bool() const { return id != 0; }
    bool isBlock() const { return id < FirstThing; }
    Block block() const { return isBlock() ? Block(id) : Block(0); } // Air if it is not a block
};

struct Stack
{
    Item item;
    int count = 0;
};

struct ItemType
{
    Item id;
    const char* name;
    Vec3 color;                       // of its picture at the bottom of the screen
    bool (*onUse)(Game&) = nullptr;   // the Place button; returns true if one was used up
    bool glides = false;              // holding it lets you sail through the air instead of falling
};

ItemType typeOf(Item item);           // works for blocks too: using one places it
Item itemNamed(const std::string& name); // blocks and things; nothing if there is none
std::span<const ItemType> things();
std::span<const Stack> startingItems(); // what a new player carries
