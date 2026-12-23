// Pasted on top of every shader by Renderer.cpp.
#version 450

uniform ivec2 uSize, uPrevSize; // resolution being raytraced, now and one frame ago
uniform vec3 uEye, uPrevEye;
uniform mat3 uView, uPrevView; // columns: right, up, forward
uniform vec2 uLens;        // tangent of half the field of view

vec3 cameraRay(mat3 view, vec2 pixel, ivec2 size)
{
    return normalize(view * vec3((pixel / vec2(size) * 2.0 - 1.0) * uLens, 1.0));
}
vec3 cameraRay(mat3 view, vec2 pixel) { return cameraRay(view, pixel, uSize); }
