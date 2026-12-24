#pragma once
#include "Scene.h"
#include <filesystem>
#include <initializer_list>
#include <utility>

// Raytraces a Scene with OpenGL. The interesting part is in shaders/trace.frag.
class Renderer
{
public:
    Renderer();
    void draw(const Scene& scene, int windowWidth, int windowHeight);
    void reloadShaders();
    void changeResolution(float amount); // fewer pixels = faster. Turns off the automatic choice.

private:
    using Id = unsigned int;
    using Input = std::pair<const char*, Id>;

    void makeTargets(int width, int height);
    void uploadBlocks(Voxels& voxels);
    void uploadScene(const Scene& scene);
    void keepFast();
    void begin(Id program, std::initializer_list<Id> targets, std::initializer_list<Input> inputs);
    Id loadProgram(const char* fragmentFile) const;

    std::filesystem::path shaderFolder;
    Id traceProgram = 0, accumulateProgram = 0, smoothProgram = 0, finalProgram = 0;
    Id vertexArray = 0, framebuffer = 0;
    Id buffers[4]{};                  // looks, shapes, objects, lights
    Id blockTexture = 0, brickTexture = 0;
    Cell blocksAllocated;
    std::vector<std::uint8_t> usedBricks; // 1 = there is a block in it
    Id albedo = 0, light = 0, sharp = 0;
    Id surface[2]{}, history[2]{}, smooth[2]{}; // this frame and the previous one

    int targetWidth = 0, targetHeight = 0; // size of the textures drawn to, the same as the window
    int width = 0, height = 0;             // the part of them that is traced
    int previousWidth = 0, previousHeight = 0;
    int frame = 0;
    float resolution = 1; // share of the window's pixels that are traced, per axis
    bool automaticResolution = true;
    Id timer = 0;
    bool timing = false;
    float totalMs = 0;
    int timedFrames = 0;

    Camera camera, previousCamera;
    Vec3 origin; // the shaders count from here, which keeps them exact however far the player walks
};
