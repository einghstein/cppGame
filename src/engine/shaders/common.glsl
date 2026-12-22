// Pasted on top of every shader by Renderer.cpp.
#version 450

uniform ivec2 uSize;       // resolution being raytraced
uniform vec3 uEye, uPrevEye;
uniform mat3 uView, uPrevView; // columns: right, up, forward
uniform vec2 uLens;        // tangent of half the field of view

vec3 cameraRay(mat3 view, vec2 pixel)
{
    return normalize(view * vec3((pixel / vec2(uSize) * 2.0 - 1.0) * uLens, 1.0));
}
