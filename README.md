# cppGame

A first-person block world with raytraced light. You walk through endless generated land, dig, build and meet slimes. This guide explains where everything is and how to add more.

## Playing

| Command | What it does |
|---|---|
| `./run.sh` | Builds the game if needed and continues your last world |
| `./run.sh new` | Makes a new random world |
| `./run.sh 1234` | Goes to world 1234 |
| `make test` | Plays the game automatically and checks the rules, in about 10 seconds |

Press **Esc** in the game to pause and see all controls. `run.sh` is not in git; without it, use `make -j build/game` and `./build/game`. You need SFML 3, a C++20 compiler and OpenGL 4.5.

## How it fits together

The code has three parts, and most of the time you only need the first one:

- **`src/content/`** is what exists: blocks, items, creatures, landscapes, buildings, controls. Mostly tables you add lines to.
- **`src/game/`** is the rules: how walking, digging, the world and saving work.
- **`src/engine/`** is the window, the input and the raytracer. You rarely need to touch it.

The engine calls `Game::tick` 120 times a second, which moves everything a little. For each picture it calls `Game::draw`, where the game fills in a `Scene`: these blocks, these shapes, these lights. The engine then draws it. The game never needs to know how.

## What each file does

A name without an ending means a pair: the `.h` says what it offers, the `.cpp` how it works.

### `src/content/`: what exists

| File | What it does |
|---|---|
| `Blocks` | Every block: its name, look, what it drops, and what pressing E on it does |
| `Items` | Things you can carry that are not blocks, and what a new player starts with |
| `Creatures` | Which creatures appear by themselves, how many, and on what ground |
| `Slime` | The hopping slime. Copy it to make a new creature |
| `SlimeBall` | The glowing ball you throw. Copy it for anything else you want to throw |
| `Biomes` | Kinds of landscape: climate, ground, height of the hills, what grows there |
| `Plants` | Functions that grow a tree or a cactus |
| `Blueprints` | Buildings, drawn floor by floor with letters |
| `Controls.h` | Every key and mouse button, with the text for the pause screen |

### `src/game/`: the rules

| File | What it does |
|---|---|
| `Game` | Holds everything together and decides what happens in which order. Also keeps creatures around you and saves every minute |
| `World` | The blocks around you. Loads and unloads land as you walk, remembers what you changed, and answers questions such as "is this solid?" and "what am I looking at?" |
| `WorldGen` | Makes untouched land from the world number: hills, rivers, caves, plants, buildings |
| `Chunk.h` | A 16 × 16 piece of land, the unit in which land is made and saved |
| `Noise` | Repeatable randomness: the same place always gives the same number |
| `Random.h` | Ordinary randomness, for things that happen while playing |
| `Entity` | The base of everything that is not a block: gravity, water, collisions, being hit |
| `Player` | Looking, walking, jumping, breaking, placing, and your own body in mirrors |
| `Inventory` | The ten slots |
| `DayNight` | Time of day, sun and moon, sky colours |
| `Hud` | Everything drawn on top: slots, crosshair, messages, details, pause screen |
| `SaveGame` | Writes a world to a file and reads it back |

### `src/engine/`: window and picture

| File | What it does |
|---|---|
| `App` | Opens the window, reads the input, runs the main loop, pauses |
| `Input.h` | Which keys and buttons are down, and how far the mouse moved |
| `Scene.h` | The only thing game and engine share: the list of what should be drawn |
| `Math.h` | Vectors, block positions and small helpers |
| `Renderer` | Sends the scene to the graphics card and picks a resolution that stays fast |
| `Fullscreen` | Switches fullscreen on and off |
| `FontLoader` | Finds a font for the text |
| `Paths.h` | Finds the project folder, wherever the game is started from |
| `shaders/trace.frag` | The raytracer: follows light rays for every pixel |
| `shaders/accumulate.frag`, `smooth.frag` | Remove the grain, using earlier pictures and neighbouring pixels |
| `shaders/final.frag` | Combines it all, sets the brightness and smooths jagged edges |
| `shaders/common.glsl`, `screen.vert` | Small parts every shader needs |

### Everything else

| File | What it does |
|---|---|
| `src/main.cpp` | Starts the game: picks which world to open and saves at the end |
| `tests/GameTests.cpp` | The automatic checks |
| `Makefile` | How to build. New `.cpp` files are found automatically |
| `saves/` | Your worlds, one text file each. Copy one to back it up. Not in git |

## Adding something

| You want | What to do |
|---|---|
| A block | Add its name in `Blocks.h` and a line in the table in `Blocks.cpp` |
| An item | The same in `Items.h` and `Items.cpp`. `onUse` is what a right click does |
| A creature | Copy `Slime`, then add a line in `Creatures.cpp`. For one that flies, set `gravity = 0` |
| A landscape | Add an entry in `Biomes.cpp`; a new plant goes in `Plants` |
| A building | Draw it in `Blueprints.cpp`, name it in `Blueprints.h`, add it to the list at the bottom of the `.cpp` |
| A control | Add it to `Controls.h`, in both places there. Ask for it with `game.input.pressed(Controls::Yours)` |
| Something on screen | Write a function in `Hud.cpp` and call it in `Hud::draw` |
| Something saved | Add an entry to the table in `SaveGame.cpp`. Old worlds still load |
| Something bigger, like weather | Write a class like `DayNight`, add it to `Game.h`, and call it in `Game::tick` and `Game::draw` |

Then run `make test`. It tries out everything in the tables and names what is wrong, such as a letter in a building that no block uses. If you change biomes, plants or buildings, land you have built on stays as it is, but untouched land in existing worlds changes.
