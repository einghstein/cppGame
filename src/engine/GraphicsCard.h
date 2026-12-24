#pragma once

// Computers with two graphics cards start programs on the slow one, but raytracing wants the fast one.
// Call this before opening a window. Does nothing if the choice was already made from outside.
void useFastGraphicsCard();
