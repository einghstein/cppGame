#include "App.h"
#include "FontLoader.h"
#include "Fullscreen.h"
#include "GraphicsCard.h"
#include "Renderer.h"
#include "Speaker.h"
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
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

// While playing, the mouse belongs to the game. Escape or switching to another window pauses,
// Escape or a click continues.
struct Playing
{
    bool now = false;
    bool clickEnded = false; // the click that started it must not reach the game
    int settling = 0;        // frames during which the window changes, which looks like the mouse moving

    void set(sf::RenderWindow& window, bool play)
    {
        now = play;
        clickEnded = false;
        window.setMouseCursorVisible(!play);
        window.setMouseCursorGrabbed(play);
        if (play)
            sf::Mouse::setPosition(sf::Vector2i(window.getSize() / 2u), window);
    }
};

void readInput(sf::RenderWindow& window, Renderer& renderer, Speaker& speaker, Input& input, Playing& playing)
{
    while (const auto event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            window.close();
        else if (event->is<sf::Event::FocusLost>())
            playing.set(window, false);
        else if (const auto* size = event->getIf<sf::Event::Resized>())
        {
            window.setView(sf::View(sf::FloatRect({0, 0}, sf::Vector2f(size->size))));
            playing.settling = 10;
        }
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->scancode == Key::F11)
            {
                toggleFullscreen(window);
                playing.settling = 30;
            }
            else if (key->scancode == Key::Escape)
                playing.set(window, !playing.now);
            else if (key->scancode == Key::F5)
                renderer.reloadShaders();
            else if (key->scancode == Key::F6 || key->scancode == Key::F7)
                renderer.changeResolution(key->scancode == Key::F7 ? 0.1f : -0.1f);
            else if (key->scancode == Key::F8)
                speaker.toggle();
            else if (key->scancode != Key::Unknown)
                input.justPressed[Button(key->scancode).id] = true;
        }
        else if (const auto* button = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (playing.now)
                input.justPressed[Button(button->button).id] = true;
            else
                playing.set(window, true);
        }
        else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>(); wheel && playing.now && wheel->wheel == sf::Mouse::Wheel::Vertical)
            input.wheel += int(wheel->delta);
    }

    input.held.reset();
    if (!playing.now || !window.isOpen())
        return;
    for (int i = 0; i < Button::KeyCount; ++i)
        input.held[i] = sf::Keyboard::isKeyPressed(Key(i));
    bool anyButton = false;
    for (int i = 0; i < int(sf::Mouse::ButtonCount); ++i)
    {
        const bool pressed = sf::Mouse::isButtonPressed(Mouse(i));
        anyButton |= pressed;
        input.held[Button::KeyCount + i] = pressed && playing.clickEnded;
    }
    playing.clickEnded |= !anyButton;

    const sf::Vector2i center(window.getSize() / 2u);
    const sf::Vector2i moved = sf::Mouse::getPosition(window) - center;
    if (playing.settling > 0)
        --playing.settling;
    else
    {
        input.lookX += float(moved.x);
        input.lookY += float(moved.y);
    }
    if (moved != sf::Vector2i())
        sf::Mouse::setPosition(center, window);
}

void drawHud(sf::RenderWindow& window, const sf::Font& font, const Scene& scene)
{
    sf::VertexArray boxes(sf::PrimitiveType::Triangles); // collected and drawn together, which is much faster
    const auto drawBoxes = [&]
    {
        window.draw(boxes);
        boxes.clear();
    };
    for (const HudItem& item : scene.hud)
    {
        const sf::Color color(item.color.r, item.color.g, item.color.b, item.color.a);
        if (item.text.empty())
        {
            const sf::Vector2f a(item.x, item.y), b(item.x + item.w, item.y), c(item.x, item.y + item.h), d(item.x + item.w, item.y + item.h);
            for (const sf::Vector2f corner : {a, b, c, b, c, d})
                boxes.append({corner, color});
            continue;
        }
        drawBoxes();
        sf::Text text(font, item.text, unsigned(item.textSize));
        text.setPosition({item.x, item.y});
        text.setFillColor(color);
        text.setOutlineColor(sf::Color(0, 0, 0, item.color.a / 2));
        text.setOutlineThickness(1);
        window.draw(text);
    }
    drawBoxes();
}
}

int runApp(AppGame& game, const char* title, const char* executablePath)
{
    useFastGraphicsCard();
    sf::ContextSettings settings;
    settings.majorVersion = 4;
    settings.minorVersion = 5;
    sf::RenderWindow window(sf::VideoMode({1280, 720}), title, sf::Style::Default, sf::State::Windowed, settings);
    if (const auto got = window.getSettings(); got.majorVersion * 10 + got.minorVersion < 45)
    {
        std::cerr << "The game needs OpenGL 4.5, but this graphics card or driver only offers " << got.majorVersion << '.' << got.minorVersion << ".\n";
        return EXIT_FAILURE;
    }
    std::cout << "Drawing with " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << std::endl;
    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);

    sf::Font font;
    if (!FontLoader::load(font, executablePath))
        return EXIT_FAILURE;

    Renderer renderer;
    Speaker speaker;
    Scene scene;
    Input input;
    sf::Clock clock;
    Playing playing;
    playing.set(window, true);

    for (const int signal : {SIGINT, SIGTERM, SIGHUP})
        std::signal(signal, requestQuit);

    for (float unspent = 0; window.isOpen() && !quitRequested;)
    {
        const float frameSeconds = clock.restart().asSeconds();
        scene.fps = mix(scene.fps, 1 / std::max(frameSeconds, 1e-4f), 0.05f);
        readInput(window, renderer, speaker, input, playing);
        scene.paused = !playing.now;
        if (scene.paused)
        {
            game.whilePaused(input);
            input.clearOneShots();
        }

        // The game always advances in equal steps, so it plays the same at any frame rate.
        for (unspent += scene.paused ? 0 : std::min(frameSeconds, 0.1f); unspent >= AppGame::TickSeconds; unspent -= AppGame::TickSeconds)
        {
            game.tick(input);
            input.clearOneShots();
        }

        const sf::Vector2u size = window.getSize();
        scene.clearFrame();
        scene.screenWidth = float(size.x);
        scene.screenHeight = float(size.y);
        game.draw(scene, unspent / AppGame::TickSeconds);
        speaker.play(scene);

        (void)window.setActive(true);
        renderer.draw(scene, int(size.x), int(size.y));
        window.resetGLStates();
        drawHud(window, font, scene);
        window.display();
        if (scene.paused)
            sf::sleep(sf::milliseconds(50)); // nothing moves, so give the computer a rest
    }
    return EXIT_SUCCESS;
}
