#pragma once
#include <SFML/Window/WindowBase.hpp>

// Asks the desktop to switch the window between fullscreen and normal. The window stays the same
// one, so nothing has to be loaded again.
void toggleFullscreen(const sf::WindowBase& window);
