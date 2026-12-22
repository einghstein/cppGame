#include "Noise.h"

namespace
{
float toUnit(unsigned h)
{
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 15)) * 2654435761u;
    return float((h ^ (h >> 16)) & 0xFFFFFF) / float(0x1000000);
}
}

float Noise::random(int x, int z, unsigned seed)
{
    return toUnit(unsigned(x) * 374761393u + unsigned(z) * 668265263u + seed * 2246822519u);
}

float Noise::random(Cell c, unsigned seed)
{
    return toUnit(unsigned(c.x) * 374761393u + unsigned(c.y) * 3266489917u + unsigned(c.z) * 668265263u + seed * 2246822519u);
}

float Noise::smooth(float x, float z, unsigned seed)
{
    const int ix = int(std::floor(x)), iz = int(std::floor(z));
    const float fx = smoothstep(0, 1, x - float(ix)), fz = smoothstep(0, 1, z - float(iz));
    return mix(mix(random(ix, iz, seed), random(ix + 1, iz, seed), fx),
               mix(random(ix, iz + 1, seed), random(ix + 1, iz + 1, seed), fx), fz);
}

float Noise::smooth(Vec3 p, unsigned seed)
{
    const Cell c = cellAt(p);
    const float fx = smoothstep(0, 1, p.x - float(c.x)), fy = smoothstep(0, 1, p.y - float(c.y)), fz = smoothstep(0, 1, p.z - float(c.z));
    const auto row = [&](int y, int z) { return mix(random(c + Cell{0, y, z}, seed), random(c + Cell{1, y, z}, seed), fx); };
    return mix(mix(row(0, 0), row(1, 0), fy), mix(row(0, 1), row(1, 1), fy), fz);
}

float Noise::layered(float x, float z, int layers, unsigned seed)
{
    float sum = 0, strength = 1, total = 0;
    for (int i = 0; i < layers; ++i, x *= 2, z *= 2, strength *= 0.5f)
    {
        sum += smooth(x, z, seed + unsigned(i) * 101) * strength;
        total += strength;
    }
    return sum / total;
}
