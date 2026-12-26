// The raytracer. For every pixel: follow a ray through the block grid, then follow more rays
// from where it landed - toward the sun, toward a lamp, off mirrors and water, and one in a
// random direction to pick up light bouncing off nearby surfaces.

layout(location = 0) out vec4 outAlbedo;  // surface colour, multiplied with outLight at the end
layout(location = 1) out vec4 outLight;   // soft light, noisy: cleaned up by the next passes
layout(location = 2) out vec4 outSharp;   // finished colour that must stay sharp: sun, glow, reflections
layout(location = 3) out vec4 outSurface; // normal, distance (negative = sky)

struct Look { vec4 color; vec4 top; vec4 traits; };  // color.a = glow, top.a = mirror, traits = clear, murk, grain, pattern
struct Shape { vec4 center; vec4 halfSize; ivec4 info; }; // .w = cos/sin of yaw, info = look, round, glows
struct Object { vec4 bounds; ivec4 info; };          // bounding ball, info = first shape, end, hidden from camera
struct Light { vec4 position; vec4 color; };         // position.w = size, color.a = brightness

layout(std430, binding = 0) readonly buffer Looks { Look looks[]; };
layout(std430, binding = 1) readonly buffer Shapes { Shape shapes[]; };
const int MostObjects = 1024, MostLights = 1024; // must match Renderer.cpp
layout(std140, binding = 2) uniform Objects { Object objects[MostObjects]; }; // every ray goes through these two,
layout(std140, binding = 3) uniform Lights { Light lights[MostLights]; };     // and uniforms are the quickest to read

uniform usampler3D uBlocks; // the grid
uniform usampler3D uBricks; // for every 8x8x8 brick of it: how many bricks away the nearest one with anything in it is
uniform int uObjectCount, uOpaqueCount; // those that block light come first
uniform int uLightCount, uFrame;
uniform float uTime, uStars, uClouds, uRain, uSnow;
uniform vec3 uSunDirection, uSunColor, uZenith, uHorizon;
uniform ivec3 uHighlight, uGridSize;
uniform ivec3 uOrigin; // world position of the grid's corner. All positions in here count from that corner.

const int Nothing = -1, FirstShapeLook = 256;
const int SpotsPattern = 3, LadderPattern = 4, ChestPattern = 5; // see Pattern in Scene.h
const int BladesPattern = 6, SproutsPattern = 7, FlowerPattern = 8, EarsPattern = 9; // thin plants
const float Far = 1e6;
const float SkyLight = 1.6;     // brighter than the visible sky, so shade is not too dark
const float BounceReach = 24.0; // light bouncing off anything further away is ignored

struct Hit { float t; vec3 normal; int look; ivec3 cell; };

// ---- Random numbers ----

uint seed;
float random()
{
    seed = seed * 747796405u + 2891336453u;
    uint word = ((seed >> ((seed >> 28u) + 4u)) ^ seed) * 277803737u;
    return float((word >> 22u) ^ word) / 4294967296.0;
}
vec3 randomDirection()
{
    float z = random() * 2.0 - 1.0, a = random() * 6.2831853;
    return vec3(sqrt(max(1.0 - z * z, 0.0)) * vec2(cos(a), sin(a)), z);
}
float hash(vec3 p)
{
    p = fract(p * vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.x + p.y) * p.z);
}
float noise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(vec3(i, 7)), hash(vec3(i + vec2(1, 0), 7)), f.x),
               mix(hash(vec3(i + vec2(0, 1), 7)), hash(vec3(i + vec2(1, 1), 7)), f.x), f.y);
}

// ---- Rays against the world ----

// Where a block is stored: the grid wraps around, see Voxels in Scene.h.
ivec3 stored(ivec3 cell) { return (cell + uOrigin) & (uGridSize - 1); }

bool blocksLight(int id) { return id != 0 && looks[id].traits.x == 0.0 && looks[id].color.a == 0.0; }

// Thin plants are painted, 16 x 16 pixels, on two sheets that cross in the middle of the block.
bool isPlant(int id) { return id != 0 && looks[id].traits.w >= float(BladesPattern); }

// Is there something on the sheet at this place? 0 = no, 1 = a leaf or stem, 2 = a blossom or ear.
int plantAt(int id, vec2 uv, vec3 place, float side)
{
    int pattern = int(looks[id].traits.w);
    vec2 pixel = floor(uv * 16.0);
    if (pattern == FlowerPattern)
    {
        vec2 fromMiddle = pixel - vec2(7.5, 9.5);
        return dot(fromMiddle, fromMiddle) < 7.0 ? 2 : pixel.y < 9.0 && (abs(fromMiddle.x) < 1.0 || (pixel.y == 3.0 && abs(fromMiddle.x) < 4.0)) ? 1 : 0;
    }
    float height = hash(vec3(place.x * 16.0 + pixel.x, place.z + side * 0.3, place.y)); // each column is a blade
    if (pattern == EarsPattern)
        return mod(pixel.x, 3.0) == 0.0 || pixel.y > 11.0 + height * 5.0 ? 0 : pixel.y > 7.0 + height * 4.0 ? 2 : mod(pixel.x, 3.0) == 1.0 ? 1 : 0;
    return pixel.y < (pattern == SproutsPattern ? height * 7.0 : height * 17.0 - 3.0) ? 1 : 0;
}

bool hitPlant(vec3 from, vec3 dir, ivec3 cell, int id, inout Hit hit)
{
    vec3 place = vec3((cell + uOrigin) & 1023), start = from - vec3(cell) - vec3(0.5, 0, 0.5);
    bool found = false;
    for (float side = -1.0; side < 2.0; side += 2.0)
    {
        float t = (side * start.z - start.x) / (dir.x - side * dir.z);
        vec3 at = start + dir * t;
        if (t > 0.005 && t < hit.t && max(abs(at.x), abs(at.z)) < 0.5 && at.y >= 0.0 && at.y < 1.0
            && (t - 40.0) / 50.0 < hash(place) // they would only flicker far away
            && plantAt(id, vec2(at.x + 0.5, at.y), place, side) != 0)
        {
            hit = Hit(t, vec3(0, 1, 0), id, cell); // lit like the ground it stands on
            found = true;
        }
    }
    return found;
}

// Walks the grid from block to block and stops where the block differs from `medium`, the block
// the ray is travelling in (0 = air). With onlyOpaque it instead stops at anything blocking light.
void traceBlocks(vec3 from, vec3 dir, int medium, bool onlyOpaque, inout Hit hit)
{
    dir = mix(dir, vec3(1e-7), lessThan(abs(dir), vec3(1e-7)));
    vec3 inverse = 1.0 / dir;
    ivec3 forward = ivec3(greaterThan(dir, vec3(0)));
    ivec3 cell = ivec3(floor(from));
    vec3 entered = vec3(0, 1, 0); // the axis we last moved along
    float t = 0.0;

    for (int i = 0; i < 512 && t < hit.t; ++i)
    {
        if (any(lessThan(cell, ivec3(0))) || any(greaterThanEqual(cell, uGridSize)))
            break;
        ivec3 place = stored(cell);
        int room = int(texelFetch(uBricks, place >> 3, 0).r);
        int id = room > 0 ? 0 : int(texelFetch(uBlocks, place, 0).r);
        if (onlyOpaque ? blocksLight(id) : id != medium)
        {
            if (isPlant(id))
            {
                if (hitPlant(from, dir, cell, id, hit))
                    return;
            }
            else
            {
                hit = Hit(t, entered * vec3(1 - 2 * forward), id, cell);
                return;
            }
        }
        int size = room > 0 ? 16 * room - 8 : 1; // leap over all the empty bricks around this one
        ivec3 low = room > 0 ? (cell & ~7) - 8 * (room - 1) : cell;
        vec3 exits = (vec3(low + forward * size) - from) * inverse;
        t = min(min(exits.x, exits.y), exits.z);
        entered = exits.x == t ? vec3(1, 0, 0) : exits.y == t ? vec3(0, 1, 0) : vec3(0, 0, 1);
        cell = clamp(ivec3(floor(from + dir * t)), low, low + size - 1);
        cell = mix(cell, low - 1 + forward * (size + 1), bvec3(entered));
    }
}

void traceShapes(vec3 from, vec3 dir, bool onlyOpaque, bool fromCamera, inout Hit hit)
{
    int count = onlyOpaque ? uOpaqueCount : uObjectCount; // light passes through what glows
    for (int o = 0; o < count; ++o)
    {
        vec4 bounds = objects[o].bounds;
        vec3 away = from - bounds.xyz;
        float b = dot(away, dir), c = dot(away, away) - bounds.w * bounds.w;
        if (c > 0.0 && (b > 0.0 || b * b < c || -b - bounds.w > hit.t)) // misses the ball, or hits something else before it
            continue;
        Object object = objects[o];
        if (fromCamera && object.info.z != 0)
            continue;
        for (int i = object.info.x; i < object.info.y; ++i)
        {
            Shape shape = shapes[i];
            if (onlyOpaque && shape.info.z != 0) continue;
            mat3 turn = mat3(shape.center.w, 0, shape.halfSize.w, 0, 1, 0, -shape.halfSize.w, 0, shape.center.w);
            vec3 inside = 1.0 / shape.halfSize.xyz; // seen from the shape it is a cube or ball of size 1
            vec3 p = (from - shape.center.xyz) * turn * inside;
            vec3 d = dir * turn * inside + 1e-7;
            if (shape.info.y != 0)
            {
                float A = dot(d, d), B = dot(p, d), D = B * B - A * (dot(p, p) - 1.0);
                float t = (-B - sqrt(max(D, 0.0))) / A;
                if (D >= 0.0 && t > 0.0 && t < hit.t)
                    hit = Hit(t, normalize(turn * ((p + d * t) * inside)), shape.info.x, ivec3(-1));
            }
            else
            {
                vec3 middle = -p / d, half_ = abs(1.0 / d);
                vec3 enter = middle - half_, leave = middle + half_;
                float t = max(max(enter.x, enter.y), enter.z);
                if (t > 0.0 && t < hit.t && t <= min(min(leave.x, leave.y), leave.z))
                    hit = Hit(t, normalize(turn * (-sign(d) * step(enter.yzx, enter) * step(enter.zxy, enter))), shape.info.x, ivec3(-1));
            }
        }
    }
}

Hit trace(vec3 from, vec3 dir, float reach, int medium, bool onlyOpaque, bool fromCamera)
{
    Hit hit = Hit(reach, vec3(0), Nothing, ivec3(-1));
    traceBlocks(from, dir, medium, onlyOpaque, hit);
    traceShapes(from, dir, onlyOpaque, fromCamera, hit);
    return hit;
}

bool blocked(vec3 from, vec3 dir, float reach)
{
    Hit hit = Hit(reach, vec3(0), Nothing, ivec3(-1));
    traceBlocks(from, dir, 0, true, hit);
    if (hit.look == Nothing)
        traceShapes(from, dir, true, false, hit);
    return hit.look != Nothing;
}

// ---- Colours ----

vec3 skyGlow(vec3 dir)
{
    float toSun = max(dot(dir, uSunDirection), 0.0);
    return mix(uHorizon, uZenith, sqrt(clamp(dir.y, 0.0, 1.0)))
         + uSunColor * (0.03 * pow(toSun, 8.0) + 0.08 * pow(toSun, 90.0));
}

// Far away land fades into the sky, completely so before the edge of the grid comes into view.
float haze(float dist)
{
    float limit = float(uGridSize.x) * 0.5 - 32.0;
    return 1.0 - exp(-4.5 * pow(dist / limit, 3.0));
}

vec3 sky(vec3 dir)
{
    vec3 color = skyGlow(dir);
    color += uSunColor * 12.0 * smoothstep(0.9994, 0.9997, dot(dir, uSunDirection));
    if (dir.y > 0.01)
    {
        color += uStars * step(0.9985, hash(floor(dir * 180.0)));
        vec2 p = (uEye.xz + vec2(uOrigin.xz) + dir.xz / dir.y * 160.0) * 0.008 + uTime * 0.004;
        float cloud = noise(p) * 0.55 + noise(p * 2.3 + 5.0) * 0.3 + noise(p * 5.1) * 0.15;
        vec3 lit = uHorizon * 0.6 + uSunColor * 0.25;
        color = mix(color, lit, mix(0.85, 0.6, uClouds) * smoothstep(0.52 - 0.5 * uClouds, 0.72 - 0.1 * uClouds, cloud) * smoothstep(0.01, 0.25, dir.y));
    }
    return color;
}

vec3 surfaceColor(Hit hit, vec3 p, float dist)
{
    Look look = looks[hit.look];
    if (hit.look >= FirstShapeLook)
        return look.color.rgb;

    if (isPlant(hit.look))
    {
        vec3 at = p - vec3(hit.cell), place = vec3((hit.cell + uOrigin) & 1023);
        float side = abs(at.x - at.z) < abs(at.x + at.z - 1.0) ? 1.0 : -1.0;
        vec3 paint = plantAt(hit.look, at.xy, place, side) == 2 ? look.top.rgb : look.color.rgb * (0.65 + 0.5 * at.y);
        return paint * (1.0 - look.traits.z * hash(vec3(floor(at.xy * 16.0), place.x + place.z)));
    }

    ivec3 cell = ivec3(floor(p - hit.normal * 0.5));
    p += vec3(((cell + uOrigin) & 1023) - cell); // textures stay in place when the grid moves
    bool top = hit.normal.y > 0.5, side = hit.normal.y == 0.0;
    vec2 uv = !side ? p.xz : hit.normal.x != 0.0 ? p.zy : p.xy;
    vec2 pixel = floor(uv * 16.0);
    vec3 face = floor(p - hit.normal * 0.5) + hit.normal * 0.3;
    float detail = clamp(1.3 - dist / 70.0, 0.0, 1.0); // fine texture only flickers far away

    float fringe = 0.72 + 0.2 * hash(vec3(pixel.x, face.xz));
    int pattern = int(look.traits.w);
    bool topColor = pattern == SpotsPattern ? hash(vec3(floor(uv * 5.0), dot(face, vec3(5, 13, 29)))) > 0.72 : top || (side && fract(p.y) > fringe);
    if (pattern == ChestPattern)
    {
        vec2 q = abs(fract(uv) - 0.5); // metal along the edges, and a lock in the middle of the sides
        topColor = max(q.x, q.y) > 0.43 || (side && q.x < 0.1 && q.y < 0.14);
        if (side && abs(fract(p.y) - 0.62) < 0.025 && !topColor) // the gap below the lid
            return look.color.rgb * 0.25;
    }
    vec3 color = topColor ? look.top.rgb : look.color.rgb;

    if (pattern == 1 || pattern == 2)
    {
        float row = floor(uv.y * 4.0);
        float along = pattern == 1 ? uv.x * 2.0 + 0.5 * mod(row, 2.0) : uv.x * 0.5 + hash(vec3(row, 3, 9)) * 4.0;
        bool gap = fract(uv.y * 4.0) < (pattern == 1 ? 0.2 : 0.12) || fract(along) < (pattern == 1 ? 0.1 : 0.03);
        color *= mix(1.0, (gap ? 0.6 : 1.0) * (0.85 + 0.25 * hash(vec3(row, floor(along), 5))), detail);
    }
    float speckle = hash(vec3(pixel, dot(face, vec3(3, 17, 31))));
    return color * (1.0 - look.traits.z * (speckle * detail + 0.5 * hash(face)));
}

// ---- Light arriving at a surface ----

vec3 sunlight(vec3 p, vec3 normal)
{
    float facing = dot(normal, uSunDirection);
    return facing <= 0.0 || blocked(p, uSunDirection, Far) ? vec3(0) : uSunColor * facing;
}

float lampStrength(Light light, vec3 p, vec3 normal)
{
    vec3 to = light.position.xyz - p;
    float d2 = dot(to, to), fade = 1.0 - d2 / 900.0, facing = dot(normal, to);
    if (fade <= 0.0 || facing <= 0.0)
        return 0.0;
    return facing / sqrt(d2 + 1e-4) / (d2 + 0.5) * fade * fade;
}

// Picks one lamp at random, preferring those that matter most here, and checks if it is visible.
vec3 lamplight(vec3 p, vec3 normal)
{
    float total = 0.0, dice = random(); // one roll is enough: what is left of it decides about the next lamp
    int pick = -1;
    for (int i = 0; i < uLightCount; ++i)
    {
        float weight = lampStrength(lights[i], p, normal) * lights[i].color.a;
        if (weight <= 0.0)
            continue;
        total += weight;
        float chance = weight / total;
        if (dice < chance)
        {
            pick = i;
            dice /= chance;
        }
        else
            dice = (dice - chance) / (1.0 - chance);
    }
    // Lamps that hardly show next to the sky are checked now and then only, and count for more when they are.
    float worthIt = min(total / (0.03 * dot(uHorizon, vec3(0.33)) + 1e-6), 1.0);
    if (pick < 0 || random() >= worthIt)
        return vec3(0);
    vec3 color = lights[pick].color.rgb;
    vec3 to = lights[pick].position.xyz + randomDirection() * lights[pick].position.w - p;
    float dist = length(to);
    return blocked(p, to / dist, dist - 0.02) ? vec3(0) : color / lights[pick].color.a * total / worthIt;
}

// What a mirror or water surface shows. No randomness here, so reflections are never noisy.
vec3 reflection(vec3 from, vec3 dir)
{
    Hit hit = trace(from, dir, Far, 0, false, false);
    if (hit.look > 0 && looks[hit.look].traits.x > 0.0 && looks[hit.look].traits.y == 0.0) // look through glass
        hit = trace(from, dir, Far, 0, true, false);
    if (hit.look == Nothing)
        return sky(dir);
    vec3 p = from + dir * hit.t, out_ = p + hit.normal * 1e-3;
    vec3 ambient = mix(uHorizon, uZenith, 0.5) * (0.5 + 0.2 * hit.normal.y);
    vec3 light = sunlight(out_, hit.normal) + ambient * (blocked(out_, normalize(hit.normal + vec3(0.1, 1.2, 0.1)), Far) ? 0.12 : 1.0);
    for (int i = 0; i < uLightCount; ++i)
        light += lights[i].color.rgb * lampStrength(lights[i], out_, hit.normal);
    vec3 color = surfaceColor(hit, p, hit.t + 30.0);
    return mix(color * (light + looks[hit.look].color.a), skyGlow(dir), haze(hit.t));
}

// How much rain or snow covers what lies `dist` away. The air is divided into thin columns, in each of
// which everything falls along one line. The ray is checked against that line in every column it passes.
float falling(vec3 from, vec3 dir, float dist)
{
    const float Column = 0.6, Reach = 16.0;
    bool snow = uSnow > uRain;
    float amount = max(uRain, uSnow), size = snow ? 0.018 : 0.005, streak = snow ? 0.036 : 0.45, gap = snow ? 1.1 : 2.6, speed = snow ? 1.3 : 15.0;
    vec2 start = from.xz + vec2(uOrigin.xz & 1023), along = dir.xz + 1e-5;
    vec2 cell = floor(start / Column), forward = sign(along), inverse = 1.0 / along;
    float end = min(dist, Reach), covered = 0.0;
    for (int i = 0; i < 48; ++i)
    {
        float chance = hash(vec3(cell, 1)), side = hash(vec3(cell, 2)), phase = hash(vec3(cell, 3));
        vec2 line = (cell + 0.25 + 0.5 * vec2(side, phase)) * Column;
        if (snow)
            line += 0.12 * vec2(sin(uTime * 0.9 + side * 40.0), cos(uTime * 0.7 + phase * 40.0));
        float t = dot(line - start, along) / dot(along, along); // where the ray comes closest
        float halfPixel = t * uLens.y / float(uSize.y), width = max(size, halfPixel);
        if (chance < amount && t > 1.0 && t < end && length(start + along * t - line) < width)
        {
            float height = from.y + float(uOrigin.y) + dir.y * t;
            if (fract((height + uTime * speed) / gap + phase) * gap < max(streak, 2.0 * halfPixel))
            {
                Hit roof = Hit(Far, vec3(0), Nothing, ivec3(-1));
                traceBlocks(from + dir * t, vec3(0, 1, 0), 0, false, roof);
                if (roof.look == Nothing)
                    covered = 1.0 - (1.0 - covered) * (1.0 - (snow ? 0.9 : 0.35) * size / width * min(t - 1.0, 1.0) * (1.0 - t / Reach));
            }
        }
        vec2 exits = ((cell + max(forward, 0.0)) * Column - start) * inverse;
        if (min(exits.x, exits.y) > end)
            break;
        cell += exits.x < exits.y ? vec2(forward.x, 0) : vec2(0, forward.y);
    }
    return covered;
}

// Blocks with holes: is there wood at this place on a side of a ladder?
bool onLadder(int look, vec3 p, vec3 normal)
{
    if (look < 0 || int(looks[look].traits.w) != LadderPattern)
        return false;
    vec2 uv = fract(normal.y != 0.0 ? p.xz : normal.x != 0.0 ? p.zy : p.xy);
    vec2 edge = min(uv, 1.0 - uv);
    return edge.x < 0.1 || (normal.y != 0.0 ? edge.y < 0.1 : abs(fract(uv.y * 3.0) - 0.5) < 0.2);
}

float fresnel(float base, vec3 dir, vec3 normal)
{
    return base + (1.0 - base) * pow(1.0 - clamp(-dot(dir, normal), 0.0, 1.0), 5.0);
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    seed = uint(pixel.x + pixel.y * uSize.x) * 1973u + uint(uFrame) * 926353u;
    random();

    vec3 dir = cameraRay(uView, gl_FragCoord.xy), from = uEye;
    vec3 passes = vec3(1), sharp = vec3(0); // how much light still gets through / colour collected so far
    int medium = int(texelFetch(uBlocks, stored(ivec3(floor(uEye))), 0).r);
    if (isPlant(medium))
        medium = 0;
    float dist = 0.0;
    Hit hit;
    vec3 p;

    // Go through water and glass until something solid (or the sky) is reached.
    for (int layer = 0; layer < 8; ++layer)
    {
        hit = trace(from, dir, Far, medium, false, true);
        float murk = looks[medium].traits.y;
        if (murk > 0.0)
        {
            float fade = exp(-min(hit.t, 60.0) * murk);
            sharp += passes * (1.0 - fade) * looks[medium].color.rgb * (uSunColor * max(uSunDirection.y, 0.0) * 0.4 + uZenith * 0.6);
            passes *= fade * mix(vec3(1), looks[medium].color.rgb, 1.0 - fade);
        }
        if (hit.look == Nothing)
        {
            sharp += passes * sky(dir);
            break;
        }
        dist += hit.t;
        p = from + dir * hit.t;
        if (hit.look == 0 && onLadder(medium, p, hit.normal)) // the far side of a ladder, seen from inside
            hit.look = medium;
        bool seeThrough = (hit.look == 0 || looks[hit.look].traits.x > 0.0) && !onLadder(hit.look, p, hit.normal);
        if (!seeThrough)
            break;
        if (looks[hit.look].traits.y > 0.0) // water: fog has to end up in front of it
        {
            float fog = haze(dist);
            sharp += passes * fog * skyGlow(dir);
            passes *= 1.0 - fog;
        }
        if (hit.look != 0 && int(looks[hit.look].traits.w) != LadderPattern) // the holes of a ladder are only air
        {
            vec3 normal = hit.normal;
            if (murk == 0.0 && looks[hit.look].traits.y > 0.0 && normal.y > 0.5) // ripples
            {
                vec2 q = p.xz + vec2(uOrigin.xz);
                vec2 wave = vec2(cos(q.x * 1.7 + q.y * 0.6 + uTime * 1.3) + cos(q.x * 3.1 - q.y * 2.3 - uTime * 1.9),
                                 cos(q.y * 1.9 - q.x * 0.8 + uTime * 1.1) + cos(q.y * 3.7 + q.x * 1.4 + uTime * 2.3));
                normal = normalize(vec3(wave.x, 0, wave.y) * 0.025 / (1.0 + dist * 0.03) + vec3(0, 1, 0));
            }
            float shine = fresnel(looks[hit.look].top.a, dir, normal);
            vec3 bounced = reflect(dir, normal);
            bounced.y = hit.normal.y > 0.5 ? max(bounced.y, 0.002) : bounced.y;
            sharp += passes * shine * reflection(p + hit.normal * 1e-3, normalize(bounced));
            passes *= (1.0 - shine) * (murk == 0.0 && looks[hit.look].traits.y == 0.0 ? mix(vec3(1), looks[hit.look].color.rgb, 1.0 - 0.7 * looks[hit.look].traits.x) : vec3(1));
        }
        medium = hit.look;
        from = p - hit.normal * 1e-3;
    }

    float drops = uRain + uSnow > 0.0 ? falling(uEye, cameraRay(uView, gl_FragCoord.xy), hit.look == Nothing ? Far : dist) : 0.0;
    vec3 dropColor = mix(uHorizon, vec3(dot(uHorizon, vec3(0.33))), 0.5) * (uSnow > uRain ? 1.5 : 1.1) + 0.01;

    if (hit.look <= 0)
    {
        outAlbedo = outLight = vec4(0);
        outSharp = vec4(mix(sharp, dropColor, drops), 1);
        outSurface = vec4(0, 0, 0, -1);
        return;
    }

    Look look = looks[hit.look];
    vec3 color = surfaceColor(hit, p, dist);
    vec3 surface = p + hit.normal * 1e-3;

    if (hit.cell == uHighlight && uHighlight.x >= 0) // outline of the block being looked at
    {
        vec3 edge = 0.5 - abs(fract(p - hit.normal * 0.5) - 0.5) + abs(hit.normal);
        float onePixel = dist * 2.0 * uLens.y / float(uSize.y) / max(-dot(dir, hit.normal), 0.15);
        if (isPlant(hit.look) || min(min(edge.x, edge.y), edge.z) < max(0.02, onePixel))
            sharp += passes * (0.12 + 0.5 * uZenith); // glows a little so it shows in the dark
    }
    if (look.top.a > 0.0)
    {
        float shine = fresnel(look.top.a, dir, hit.normal);
        sharp += passes * shine * color * reflection(surface, reflect(dir, hit.normal));
        passes *= 1.0 - shine;
    }
    float fog = medium == 0 ? haze(dist) : 0.0;
    sharp += passes * fog * skyGlow(dir);
    passes *= 1.0 - fog;
    if (fog > 0.98) // too far away to see how it is lit
    {
        outAlbedo = outLight = vec4(0);
        outSharp = vec4(mix(sharp, dropColor, drops), 1);
        outSurface = vec4(0, 0, 0, -1);
        return;
    }
    sharp += passes * color * (look.color.a + sunlight(surface, hit.normal));

    // Soft light: a lamp, plus whatever one random ray finds - the sky, or light off another surface.
    vec3 light = lamplight(surface, hit.normal);
    vec3 bounce = normalize(hit.normal + randomDirection() * 0.999);
    Hit other = trace(surface, bounce, BounceReach, 0, true, false);
    if (other.look == Nothing)
        light += skyGlow(bounce) * SkyLight;
    else
    {
        vec3 q = surface + bounce * other.t, away = q + other.normal * 1e-3;
        light += surfaceColor(other, q, 100.0) * (sunlight(away, other.normal) + lamplight(away, other.normal) + uZenith * 0.06);
    }

    outAlbedo = vec4(passes * color * (1.0 - drops), 1);
    outLight = vec4(light, 1);
    outSharp = vec4(mix(sharp, dropColor, drops), 1);
    outSurface = vec4(hit.normal, dist);
}
