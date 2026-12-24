#define GL_GLEXT_PROTOTYPES
#include "Renderer.h"
#include "Paths.h"
#include <GL/gl.h>
#include <GL/glext.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>

namespace
{
constexpr int BrickSize = 8;          // must match trace.frag
constexpr int FirstShapeLook = 256;   // must match trace.frag
constexpr std::size_t MostObjects = 1024, MostLights = 1024; // must match trace.frag

// Memory layouts shared with trace.frag
struct GpuLook { Vec3 color; float glow; Vec3 top; float mirror; float clear, murk, grain, pattern; };
struct GpuShape { Vec3 center; float cosYaw; Vec3 half; float sinYaw; int look, round, glows, pad; };
struct GpuObject { Vec3 center; float radius; int first, end, hidden, pad; };
struct GpuLight { Vec3 position; float size; Vec3 color; float brightness; };

GpuLook toGpu(const Material& m)
{
    return {m.color, m.glow, m.topColor.x < 0 ? m.color : m.topColor, m.mirror, m.clear, m.murk, m.grain, float(m.pattern)};
}

// For every brick, how many bricks away the nearest used one is: rays can leap over everything closer
// than that. Sideways the grid wraps around, just like the blocks in it. Each row of bricks is kept in
// the bits of one number, so that letting the used ones grow by one in every direction is quick.
std::vector<std::uint8_t> distances(const std::vector<std::uint8_t>& used, Cell size)
{
    constexpr int Furthest = 8;
    std::vector<std::uint8_t> distance(used.size(), 0);
    const std::size_t across = std::size_t(size.x);
    std::vector<std::uint64_t> near(std::size_t(size.y * size.z)), next(near.size());
    for (std::size_t row = 0; row < near.size(); ++row)
        for (std::size_t x = 0; x < across; ++x)
            near[row] |= std::uint64_t(used[row * across + x]) << x;
    for (int step = 0; step < Furthest; ++step)
    {
        for (std::size_t row = 0; row < near.size(); ++row)
            for (std::uint64_t x = 0, away = ~near[row]; away && x < across; ++x, away >>= 1)
                distance[row * across + x] += std::uint8_t(away & 1);
        for (std::uint64_t& row : near)
            row |= row << 1 | row >> 1 | row << (size.x - 1) | row >> (size.x - 1);
        for (int z = 0; z < size.z; ++z)
            for (int y = 0; y < size.y; ++y)
            {
                std::uint64_t all = 0;
                for (int nearZ = z - 1; nearZ <= z + 1; ++nearZ)
                    for (int nearY = std::max(y - 1, 0); nearY <= std::min(y + 1, size.y - 1); ++nearY)
                        all |= near[std::size_t(nearY + size.y * (nearZ & (size.z - 1)))];
                next[std::size_t(y + size.y * z)] = all;
            }
        near.swap(next);
    }
    return distance;
}

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
        std::cerr << "Cannot open " << path << '\n';
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

GLuint makeTexture(GLenum type, GLenum filter)
{
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(type, id);
    glTexParameteri(type, GL_TEXTURE_MIN_FILTER, GLint(filter));
    glTexParameteri(type, GL_TEXTURE_MAG_FILTER, GLint(filter));
    glTexParameteri(type, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(type, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return id;
}

template <class T>
void uploadBuffer(GLuint buffer, int binding, const std::vector<T>& items)
{
    static const T none{};
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, GLsizeiptr(std::max<std::size_t>(items.size(), 1) * sizeof(T)),
                 items.empty() ? &none : items.data(), GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, GLuint(binding), buffer);
}

// Small and quick to read, but always as large as the shader says. What does not fit is left out.
template <class T>
void uploadUniforms(GLuint buffer, int binding, std::vector<T>& items, std::size_t most)
{
    items.resize(std::min(items.size(), most));
    glBindBuffer(GL_UNIFORM_BUFFER, buffer);
    glBufferData(GL_UNIFORM_BUFFER, GLsizeiptr(most * sizeof(T)), nullptr, GL_STREAM_DRAW);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, GLsizeiptr(items.size() * sizeof(T)), items.data());
    glBindBufferBase(GL_UNIFORM_BUFFER, GLuint(binding), buffer);
}

void set(GLuint program, const char* name, int v) { glUniform1i(glGetUniformLocation(program, name), v); }
void set(GLuint program, const char* name, float v) { glUniform1f(glGetUniformLocation(program, name), v); }
void set(GLuint program, const char* name, Cell v) { glUniform3i(glGetUniformLocation(program, name), v.x, v.y, v.z); }
void set(GLuint program, const char* name, Vec3 v) { glUniform3f(glGetUniformLocation(program, name), v.x, v.y, v.z); }

void setView(GLuint program, const char* name, const Camera& camera)
{
    const Vec3 forward = directionFrom(camera.yaw, camera.pitch);
    const Vec3 right = directionFrom(camera.yaw + Pi / 2, 0);
    const Vec3 columns[] = {right, cross(right, forward), forward};
    glUniformMatrix3fv(glGetUniformLocation(program, name), 1, GL_FALSE, &columns[0].x);
}
}

Renderer::Renderer()
    : shaderFolder(projectFolder() / "src/engine/shaders")
{
    glGenVertexArrays(1, &vertexArray);
    glGenFramebuffers(1, &framebuffer);
    glGenBuffers(4, buffers);
    glGenQueries(1, &timer);
    blockTexture = makeTexture(GL_TEXTURE_3D, GL_NEAREST);
    brickTexture = makeTexture(GL_TEXTURE_3D, GL_NEAREST);
    reloadShaders();
}

Renderer::Id Renderer::loadProgram(const char* fragmentFile) const
{
    const std::string common = readFile(shaderFolder / "common.glsl");
    const GLuint program = glCreateProgram();
    char log[4096] = "";
    for (const auto& [type, file] : {std::pair{GL_VERTEX_SHADER, "screen.vert"}, std::pair{GL_FRAGMENT_SHADER, fragmentFile}})
    {
        const std::string source = common + "\n#line 1\n" + readFile(shaderFolder / file);
        const char* text = source.c_str();
        const GLuint shader = glCreateShader(GLenum(type));
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);
        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        if (!ok)
            std::cerr << file << ":\n" << log << '\n';
        glAttachShader(program, shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok)
        return program;
    glDeleteProgram(program);
    return 0;
}

// A shader that fails to compile keeps its previous version, so F5 is safe to press mid-game.
void Renderer::reloadShaders()
{
    for (const auto& [program, file] : {std::pair{&traceProgram, "trace.frag"}, std::pair{&accumulateProgram, "accumulate.frag"},
                                        std::pair{&smoothProgram, "smooth.frag"}, std::pair{&finalProgram, "final.frag"}})
        if (const Id fresh = loadProgram(file))
        {
            glDeleteProgram(*program);
            *program = fresh;
        }
}

void Renderer::changeResolution(float amount)
{
    automaticResolution = false;
    resolution = std::clamp(resolution + amount, 0.2f, 1.f);
}

// Measures how long the graphics card needs and picks a resolution that allows 60 frames a second.
void Renderer::keepFast()
{
    constexpr float TooSlowMs = 15, TooFastMs = 9, GoalMs = 12;
    GLint done = 0;
    if (timing)
        glGetQueryObjectiv(timer, GL_QUERY_RESULT_AVAILABLE, &done);
    if (!done)
        return;
    timing = false;
    GLuint64 nanoseconds = 0;
    glGetQueryObjectui64v(timer, GL_QUERY_RESULT, &nanoseconds);
    totalMs += float(nanoseconds) * 1e-6f;
    if (++timedFrames < 20)
        return;

    const float ms = totalMs / float(timedFrames);
    totalMs = 0;
    timedFrames = 0;
    if (automaticResolution && (ms > TooSlowMs || (ms < TooFastMs && resolution < 1)))
        resolution = std::clamp(resolution * std::sqrt(GoalMs / ms), 0.25f, 1.f);
}

// They are as large as the window. Tracing fewer pixels uses only a corner of them, so changing the
// resolution costs nothing and keeps everything collected so far.
void Renderer::makeTargets(int newWidth, int newHeight)
{
    if (newWidth == targetWidth && newHeight == targetHeight)
        return;
    targetWidth = newWidth;
    targetHeight = newHeight;
    for (Id* texture : {&albedo, &light, &sharp, &surface[0], &surface[1], &history[0], &history[1], &smooth[0], &smooth[1]})
    {
        glDeleteTextures(1, texture);
        *texture = makeTexture(GL_TEXTURE_2D, GL_LINEAR);
        const bool precise = texture == &surface[0] || texture == &surface[1];
        glTexImage2D(GL_TEXTURE_2D, 0, precise ? GL_RGBA32F : GL_RGBA16F, targetWidth, targetHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
        glClearTexImage(*texture, 0, GL_RGBA, GL_FLOAT, nullptr);
    }
}

void Renderer::uploadBlocks(Voxels& voxels)
{
    const Cell size = voxels.size;
    const Cell bricks{size.x / BrickSize, size.y / BrickSize, size.z / BrickSize};
    if (blocksAllocated != size)
    {
        blocksAllocated = size;
        glBindTexture(GL_TEXTURE_3D, blockTexture);
        glTexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, size.x, size.y, size.z, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, nullptr);
        glBindTexture(GL_TEXTURE_3D, brickTexture);
        glTexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, bricks.x, bricks.y, bricks.z, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, nullptr);
        voxels.changed = {{{0, 0, 0}, size}};
        usedBricks.assign(std::size_t(bricks.x * bricks.y * bricks.z), 0);
    }

    const auto brickUsed = [&](Cell corner) -> std::uint8_t
    {
        for (int z = 0; z < BrickSize; ++z)
            for (int y = 0; y < BrickSize; ++y)
            {
                const auto row = voxels.ids.begin() + std::ptrdiff_t(voxels.index(corner + Cell{0, y, z}));
                if (std::any_of(row, row + BrickSize, [](std::uint8_t id) { return id != 0; }))
                    return 1;
            }
        return 0;
    };

    // Only whole bricks are sent, and empty ones never: rays don't look into them.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, size.x);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, size.y);
    glBindTexture(GL_TEXTURE_3D, blockTexture);
    bool otherBricks = false;
    for (const auto& [corner, area] : voxels.changed)
    {
        const Cell at{corner.x & (size.x - 1), corner.y & (size.y - 1), corner.z & (size.z - 1)};
        const Cell first{at.x / BrickSize, at.y / BrickSize, at.z / BrickSize};
        const Cell last{(at.x + area.x - 1) / BrickSize, (at.y + area.y - 1) / BrickSize, (at.z + area.z - 1) / BrickSize};
        int low = bricks.y, high = -1; // the used ones
        for (int y = first.y; y <= last.y; ++y)
            for (int z = first.z; z <= last.z; ++z)
                for (int x = first.x; x <= last.x; ++x)
                {
                    std::uint8_t& known = usedBricks[std::size_t(x + bricks.x * (y + bricks.y * z))];
                    const std::uint8_t used = brickUsed({x * BrickSize, y * BrickSize, z * BrickSize});
                    otherBricks |= known != used;
                    known = used;
                    if (used)
                    {
                        low = std::min(low, y);
                        high = y;
                    }
                }
        const Cell from{first.x * BrickSize, low * BrickSize, first.z * BrickSize};
        if (high >= low)
            glTexSubImage3D(GL_TEXTURE_3D, 0, from.x, from.y, from.z, (last.x - first.x + 1) * BrickSize, (high - low + 1) * BrickSize, (last.z - first.z + 1) * BrickSize,
                            GL_RED_INTEGER, GL_UNSIGNED_BYTE, &voxels.ids[voxels.index(from)]);
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
    voxels.changed.clear();
    if (otherBricks)
    {
        glBindTexture(GL_TEXTURE_3D, brickTexture);
        glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, bricks.x, bricks.y, bricks.z, GL_RED_INTEGER, GL_UNSIGNED_BYTE, distances(usedBricks, bricks).data());
    }
}

void Renderer::uploadScene(const Scene& scene)
{
    std::vector<GpuLook> looks;
    std::vector<GpuShape> shapes;
    std::vector<GpuObject> objects, glowing; // what only glows does not block light
    std::vector<GpuLight> lights;

    for (const Material& look : scene.blockLooks)
        looks.push_back(toGpu(look));
    looks.resize(FirstShapeLook);

    for (const Shape& s : scene.shapes)
    {
        shapes.push_back({s.center - origin, std::cos(s.yaw), s.half, std::sin(s.yaw), int(looks.size()), s.round, s.look.glow > 0, 0});
        looks.push_back(toGpu(s.look));
    }
    for (std::size_t i = 0; i < scene.objects.size(); ++i)
    {
        const int first = scene.objects[i].firstShape;
        const int end = i + 1 < scene.objects.size() ? scene.objects[i + 1].firstShape : int(scene.shapes.size());
        if (first == end)
            continue;
        // A ball around the whole object lets rays that miss it skip all of its shapes.
        Vec3 center;
        for (int s = first; s < end; ++s)
            center += (scene.shapes[s].center - origin) * (1.f / float(end - first));
        float radius = 0;
        bool allGlows = true;
        for (int s = first; s < end; ++s)
        {
            radius = std::max(radius, length(scene.shapes[s].center - origin - center) + length(scene.shapes[s].half));
            allGlows &= scene.shapes[s].look.glow > 0;
        }
        (allGlows ? glowing : objects).push_back({center, radius, first, end, scene.objects[i].hiddenFromCamera, 0});
    }
    const int opaque = int(objects.size());
    objects.insert(objects.end(), glowing.begin(), glowing.end());
    for (const Light& l : scene.lights)
        lights.push_back({l.position - origin, l.size, l.color, (l.color.x + l.color.y + l.color.z) * 0.33f});

    uploadBuffer(buffers[0], 0, looks);
    uploadBuffer(buffers[1], 1, shapes);
    uploadUniforms(buffers[2], 2, objects, MostObjects);
    uploadUniforms(buffers[3], 3, lights, MostLights);
    glUseProgram(traceProgram);
    set(traceProgram, "uObjectCount", int(objects.size()));
    set(traceProgram, "uOpaqueCount", std::min(opaque, int(objects.size())));
    set(traceProgram, "uLightCount", int(lights.size()));
}

// Starts a pass: use this shader, write to these textures (none = the window), read from those.
void Renderer::begin(Id program, std::initializer_list<Id> targets, std::initializer_list<Input> inputs)
{
    glUseProgram(program);
    glBindFramebuffer(GL_FRAMEBUFFER, targets.size() ? framebuffer : 0);
    if (targets.size())
    {
        GLenum slots[4] = {GL_NONE, GL_NONE, GL_NONE, GL_NONE};
        for (GLuint i = 0; i < 4; ++i)
        {
            const bool used = i < targets.size();
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, used ? targets.begin()[i] : 0, 0);
            slots[i] = used ? GL_COLOR_ATTACHMENT0 + i : GL_NONE;
        }
        glDrawBuffers(4, slots);
        glViewport(0, 0, width, height);
    }
    int unit = 0;
    for (const auto& [name, texture] : inputs)
    {
        glActiveTexture(GLenum(GL_TEXTURE0 + unit));
        glBindTexture(texture == blockTexture || texture == brickTexture ? GL_TEXTURE_3D : GL_TEXTURE_2D, texture);
        set(program, name, unit++);
    }
    glUniform2i(glGetUniformLocation(program, "uSize"), width, height);
    glUniform2i(glGetUniformLocation(program, "uPrevSize"), previousWidth, previousHeight);
    const float lens = std::tan(camera.fov * Pi / 360);
    glUniform2f(glGetUniformLocation(program, "uLens"), lens * float(width) / float(height), lens);
    set(program, "uEye", camera.position - origin);
    set(program, "uPrevEye", previousCamera.position - origin);
    setView(program, "uView", camera);
    setView(program, "uPrevView", previousCamera);
}

void Renderer::draw(const Scene& scene, int windowWidth, int windowHeight)
{
    if (windowWidth < 1 || windowHeight < 1)
        return;
    glBindVertexArray(vertexArray);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);

    if (!scene.paused) // a resting graphics card is slow, which says nothing about the game
        keepFast();
    const bool timeThisFrame = !timing;
    if (timeThisFrame)
        glBeginQuery(GL_TIME_ELAPSED, timer);

    makeTargets(windowWidth, windowHeight);
    previousWidth = width;
    previousHeight = height;
    width = std::max(1, int(float(windowWidth) * resolution));
    height = std::max(1, int(float(windowHeight) * resolution));
    uploadBlocks(*scene.voxels);
    origin = scene.voxels->origin.corner();
    uploadScene(scene);
    previousCamera = frame ? camera : scene.camera;
    camera = scene.camera;
    const int now = ++frame & 1, before = 1 - now;
    const auto fillScreen = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };

    begin(traceProgram, {albedo, light, sharp, surface[now]}, {{"uBlocks", blockTexture}, {"uBricks", brickTexture}});
    set(traceProgram, "uFrame", frame);
    set(traceProgram, "uTime", scene.time);
    set(traceProgram, "uOrigin", scene.voxels->origin);
    set(traceProgram, "uGridSize", scene.voxels->size);
    set(traceProgram, "uHighlight", scene.highlight - scene.voxels->origin);
    set(traceProgram, "uSunDirection", normalize(scene.sky.sunDirection));
    set(traceProgram, "uSunColor", scene.sky.sunColor);
    set(traceProgram, "uZenith", scene.sky.zenith);
    set(traceProgram, "uHorizon", scene.sky.horizon);
    set(traceProgram, "uStars", scene.sky.stars);
    set(traceProgram, "uClouds", scene.sky.clouds);
    set(traceProgram, "uRain", scene.sky.rain);
    set(traceProgram, "uSnow", scene.sky.snow);
    fillScreen();

    begin(accumulateProgram, {history[now]},
          {{"uLight", light}, {"uSurface", surface[now]}, {"uPrevLight", history[before]}, {"uPrevSurface", surface[before]}});
    fillScreen();

    Id cleaned = history[now];
    for (int pass = 0; pass < 3; ++pass)
    {
        begin(smoothProgram, {smooth[pass & 1]}, {{"uLight", cleaned}, {"uSurface", surface[now]}});
        set(smoothProgram, "uStep", 1 << pass);
        fillScreen();
        cleaned = smooth[pass & 1];
    }

    begin(finalProgram, {}, {{"uAlbedo", albedo}, {"uLight", cleaned}, {"uSharp", sharp}});
    glViewport(0, 0, windowWidth, windowHeight);
    glUniform2f(glGetUniformLocation(finalProgram, "uWindow"), float(windowWidth), float(windowHeight));
    set(finalProgram, "uExposure", scene.sky.exposure);
    fillScreen();

    if (timeThisFrame)
    {
        glEndQuery(GL_TIME_ELAPSED);
        timing = true;
    }

    glBindVertexArray(0);
    glUseProgram(0);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
}
