#pragma once
#include "Math.h"
#include <cstdint>
#include <string>
#include <vector>

// Scene is the ONLY thing the game and the engine share. Every frame the game describes what
// exists (blocks, shapes, lights, sky, sounds, HUD) and the engine raytraces and plays it. Game code
// never needs to know how.

// Spots, the metal of a Chest, blossoms and ears have the topColor. A Ladder has holes, give it clear = 1.
// From Blades on they are thin plants instead of cubes: tall grass, sprouts, a flower, and corn.
enum class Pattern { Plain, Bricks, Planks, Spots, Ladder, Chest, Blades, Sprouts, Flower, Ears };

// How a surface looks. Used by blocks and by shapes.
struct Material
{
    Vec3 color{1, 1, 1};
    Vec3 topColor{-1, -1, -1};       // different colour on upward faces (grass); negative = same as color
    float glow = 0;                  // > 0 shines
    float mirror = 0;                // 0..1 how reflective
    float clear = 0;                 // > 0 you can see through it, 1 = almost without colour (blocks only)
    float murk = 0;                  // how quickly things fade inside it (water)
    float grain = 0.12f;             // strength of the pixel texture
    Pattern pattern = Pattern::Plain;
};

// The part of the world that can be seen: a box of blocks starting at `origin`. Moving `origin`
// does not move the blocks in memory. Positions wrap around, so land that comes into view
// overwrites the land that went out of view on the opposite side.
struct Voxels
{
    Cell size;                     // each a power of two, 8 .. 512
    Cell origin;                   // multiples of 8
    std::vector<std::uint8_t> ids; // 0 = empty, otherwise an index into Scene::blockLooks

    struct Area { Cell corner, size; };
    std::vector<Area> changed;     // what the engine has to refresh; must not cross a multiple of `size`

    std::size_t index(Cell c) const
    {
        return std::size_t(c.x & (size.x - 1)) + std::size_t(size.x) * (std::size_t(c.y & (size.y - 1)) + std::size_t(size.y) * std::size_t(c.z & (size.z - 1)));
    }
    bool contains(Cell c) const
    {
        const Cell local = c - origin;
        return local.x >= 0 && local.y >= 0 && local.z >= 0 && local.x < size.x && local.y < size.y && local.z < size.z;
    }
};

struct Shape
{
    Vec3 center, half; // half = half the size on each axis
    float yaw;
    Material look;
    bool round;
};

struct Light
{
    Vec3 position, color; // brighter colour = brighter light
    float size;           // bigger = softer shadows
};

// How something sounds: a short note or rustle that fades out.
struct Tone
{
    float seconds = 0.1f;
    float from = 440, to = from; // pitch at the beginning and at the end, in Hz
    float noise = 0;             // 0 = a clear note, 1 = rustling
    float volume = 0.5f;         // 0..1
    float swell = 0.004f;        // seconds until it is at its loudest, longer for wind
    int times = 1;               // more than 1 repeats it, for chirping and jingling
};

struct Sky
{
    Vec3 sunDirection{0.4f, 0.8f, 0.3f}, sunColor{3, 2.8f, 2.4f};
    Vec3 zenith{0.2f, 0.4f, 0.8f}, horizon{0.6f, 0.75f, 0.9f};
    float stars = 0;
    float exposure = 1;
    float clouds = 0;         // 0 = a few .. 1 = everywhere
    float rain = 0, snow = 0; // how much is falling, 0..1. Never under a roof
};

struct Camera
{
    Vec3 position;
    float yaw = 0, pitch = 0;
    float fov = 75; // vertical, in degrees
};

struct Color { std::uint8_t r = 255, g = 255, b = 255, a = 255; };
struct HudItem { float x, y, w, h; Color color; std::string text; float textSize; };

class Scene
{
public:
    // Set once
    Voxels* voxels = nullptr;
    std::vector<Material> blockLooks;
    std::vector<Tone> tones;

    // Set every frame
    Camera camera;
    Sky sky;
    float time = 0;
    Cell highlight{-1, -1, -1};             // block to draw an outline around
    float screenWidth = 0, screenHeight = 0; // filled in by the engine, for placing HUD items
    float fps = 0;                           // filled in by the engine
    bool paused = false;                     // filled in by the engine: the mouse is free, time stands still

    // Shapes: everything that is not a block. Call object() first for each separate thing.
    void object(bool hiddenFromCamera = false) { objects.push_back({int(shapes.size()), hiddenFromCamera}); }
    void box(Vec3 center, Vec3 size, float yaw, const Material& look) { shapes.push_back({center, size * 0.5f, yaw, look, false}); }
    void ball(Vec3 center, Vec3 size, float yaw, const Material& look) { shapes.push_back({center, size * 0.5f, yaw, look, true}); }
    void light(Vec3 position, Vec3 color, float size = 0.3f) { lights.push_back({position, color, size}); }

    // What can be heard from now on: a sound from `tones`, where it is, and how loud (0..1)
    struct Noise { int tone; Vec3 position; float volume; };
    std::vector<Noise> sounds;
    float volume = 1; // of everything, 0..1

    // HUD, in pixels from the top left
    void rect(float x, float y, float w, float h, Color color) { hud.push_back({x, y, w, h, color, {}, 0}); }
    void text(float x, float y, float size, std::string text, Color color = {}) { hud.push_back({x, y, 0, 0, color, std::move(text), size}); }

    void clearFrame()
    {
        objects.clear();
        shapes.clear();
        lights.clear();
        sounds.clear();
        hud.clear();
        highlight = {-1, -1, -1};
    }

    struct Object { int firstShape; bool hiddenFromCamera; };
    std::vector<Object> objects;
    std::vector<Shape> shapes;
    std::vector<Light> lights;
    std::vector<HudItem> hud;
};
