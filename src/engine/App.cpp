#include "App.h"
#include "FontLoader.h"
#include "Renderer.h"
#include <SFML/Graphics.hpp>
#include <csignal>
#include <cstdlib>
#include <iostream>

namespace
{
// Ctrl+C or closing the terminal ends the game normally, so it still gets to save.
volatile std::sig_atomic_t quitRequested = 0;
void requestQuit(int signal)
{
    quitRequested = 1;
    std::signal(signal, SIG_DFL); // a second time ends it at once
}

// Mouse is captured while playing: Escape lets go of it, clicking the window grabs it again.
void setCaptured(sf::RenderWindow& window, bool& captured, bool capture)
{
    captured = capture;
    window.setMouseCursorVisible(!capture);
    window.setMouseCursorGrabbed(capture);
    if (capture)
        sf::Mouse::setPosition(sf::Vector2i(window.getSize() / 2u), window);
}

void readInput(sf::RenderWindow& window, Renderer& renderer, Input& input, bool& captured)
{
    while (const auto event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            window.close();
        else if (event->is<sf::Event::FocusLost>())
            setCaptured(window, captured, false);
        else if (const auto* size = event->getIf<sf::Event::Resized>())
            window.setView(sf::View(sf::FloatRect({0, 0}, sf::Vector2f(size->size))));
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->scancode == Key::Escape)
                setCaptured(window, captured, false);
            else if (key->scancode == Key::F5)
                renderer.reloadShaders();
            else if (key->scancode == Key::F6 || key->scancode == Key::F7)
                renderer.changeResolution(key->scancode == Key::F7 ? 0.1f : -0.1f);
            else if (captured && key->scancode != Key::Unknown)
                input.justPressed[Button(key->scancode).id] = true;
        }
        else if (const auto* button = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (captured)
                input.justPressed[Button(button->button).id] = true;
            else
                setCaptured(window, captured, true);
        }
        else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
            input.wheel += captured ? int(wheel->delta) : 0;
    }

    input.held.reset();
    if (!captured || !window.isOpen())
        return;
    for (int i = 0; i < Button::KeyCount; ++i)
        input.held[i] = sf::Keyboard::isKeyPressed(Key(i));
    for (int i = 0; i < int(sf::Mouse::ButtonCount); ++i)
        input.held[Button::KeyCount + i] = sf::Mouse::isButtonPressed(Mouse(i));

    const sf::Vector2i center(window.getSize() / 2u);
    const sf::Vector2i moved = sf::Mouse::getPosition(window) - center;
    input.lookX += float(moved.x);
    input.lookY += float(moved.y);
    if (moved != sf::Vector2i())
        sf::Mouse::setPosition(center, window);
}

void drawHud(sf::RenderWindow& window, const sf::Font& font, const Scene& scene)
{
    for (const HudItem& item : scene.hud)
    {
        const sf::Color color(item.color.r, item.color.g, item.color.b, item.color.a);
        if (item.text.empty())
        {
            sf::RectangleShape shape({item.w, item.h});
            shape.setPosition({item.x, item.y});
            shape.setFillColor(color);
            window.draw(shape);
            continue;
        }
        sf::Text text(font, item.text, unsigned(item.textSize));
        text.setPosition({item.x, item.y});
        text.setFillColor(color);
        text.setOutlineColor(sf::Color(0, 0, 0, item.color.a / 2));
        text.setOutlineThickness(1);
        window.draw(text);
    }
}
}

int runApp(AppGame& game, const char* title, const char* executablePath)
{
    sf::ContextSettings settings;
    settings.majorVersion = 4;
    settings.minorVersion = 5;
    sf::RenderWindow window(sf::VideoMode({1280, 720}), title, sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);

    sf::Font font;
    if (!FontLoader::load(font, executablePath))
        return EXIT_FAILURE;

    Renderer renderer;
    Scene scene;
    Input input;
    sf::Clock clock;
    bool captured = false;
    setCaptured(window, captured, true);

    for (const int signal : {SIGINT, SIGTERM, SIGHUP})
        std::signal(signal, requestQuit);

    for (float unspent = 0; window.isOpen() && !quitRequested;)
    {
        const float frameSeconds = clock.restart().asSeconds();
        scene.fps = mix(scene.fps, 1 / std::max(frameSeconds, 1e-4f), 0.05f);
        readInput(window, renderer, input, captured);

        // The game always advances in equal steps, so it plays the same at any frame rate.
        for (unspent += std::min(frameSeconds, 0.1f); unspent >= AppGame::TickSeconds; unspent -= AppGame::TickSeconds)
        {
            game.tick(input);
            input.clearOneShots();
        }

        const sf::Vector2u size = window.getSize();
        scene.clearFrame();
        scene.screenWidth = float(size.x);
        scene.screenHeight = float(size.y);
        game.draw(scene, unspent / AppGame::TickSeconds);

        (void)window.setActive(true);
        renderer.draw(scene, int(size.x), int(size.y));
        window.resetGLStates();
        drawHud(window, font, scene);
        window.display();
    }
    return EXIT_SUCCESS;
}
