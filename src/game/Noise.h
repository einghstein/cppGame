#pragma once
#include "engine/Math.h"

// Repeatable randomness for building the world: the same place and seed always give the same
// number, no matter when it is asked for. Everything returns 0..1.
namespace Noise
{
float random(int x, int z, unsigned seed);       // unrelated from one spot to the next
float random(Cell cell, unsigned seed);
float smooth(float x, float z, unsigned seed);   // rolls gently, one bump per unit
float smooth(Vec3 p, unsigned seed);
float layered(float x, float z, int layers, unsigned seed); // big bumps with smaller ones on top
}
