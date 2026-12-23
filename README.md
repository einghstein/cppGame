# cppGame

A first-person block world with raytraced light. You walk through endless generated land, dig, build, make things out of what you find, plant trees, and look out for shades at night, or sleep through it. This guide explains where everything is and how to add more.

## Playing

| Command | What it does |
|---|---|
| `./run.sh` | Builds the game if needed and continues your last world |
| `./run.sh new` | Makes a new random world |
| `./run.sh 1234` | Goes to world 1234 |
| `make test` | Plays the game automatically and checks the rules, in about 15 seconds |

Press **Esc** in the game to pause and see all controls. `run.sh` is not in git; without it, use `make -j build/game` and `./build/game`. You need SFML 3, a C++20 compiler and OpenGL 4.5.

## How it fits together

The code has three parts, and most of the time you only need the first one:

- **`src/content/`** is what exists: blocks, items, recipes, goals, creatures, sounds, landscapes, buildings, controls. Mostly tables you add lines to.
- **`src/game/`** is the rules: how walking, digging, making things, health, the world and saving work.
- **`src/engine/`** is the window, the input, the raytracer and the speaker. You rarely need to touch it.

The engine calls `Game::tick` 120 times a second, which moves everything a little. For each picture it calls `Game::draw`, where the game fills in a `Scene`: these blocks, shapes, lights and sounds. The engine then draws and plays it. The game never needs to know how.

## What each file does

A name without an ending means a pair: the `.h` says what it offers, the `.cpp` how it works.

### `src/content/`: what exists

| File | What it does |
|---|---|
| `Blocks` | Every block: its name, look, sound, what it drops, and what it does |
| `BlockActions` | What blocks can do: switch, let you sleep, grow into a tree, spread grass |
| `Items` | Things you can carry that are not blocks, and what a new player starts with |
| `Recipes` | What can be made out of what, in the list you open with C |
| `Goals` | What the game suggests you do next, one after the other |
| `Creatures` | Which creatures appear by themselves, how many, where, and if only at night |
| `Slime` | The hopping slime. Copy it for a creature that walks or hops |
| `Shade` | The dark ghost that comes at night, hurts you and avoids lamps. Copy it for one that flies or is dangerous |
| `Firefly` | A small light that floats over grass at night. The shortest example |
| `SlimeBall` | The glowing ball you throw. Copy it for anything else you want to throw |
| `Crumbs` | The bits that fly when a block breaks |
| `Sounds` | Every sound, described in numbers. There are no sound files |
| `Biomes` | Kinds of landscape: climate, ground, height of the hills, what grows and falls there, what you hear |
| `Plants` | Functions that grow a tree or a cactus |
| `Blueprints` | Buildings, drawn floor by floor with letters |
| `Controls.h` | Every key and mouse button, with the text for the pause screen |
| `Table.h` | A check that no block, item or sound was forgotten in its table |

### `src/game/`: the rules

| File | What it does |
|---|---|
| `Game` | Holds everything together and decides what happens in which order. Also lets time pass, keeps creatures around you, checks the goal and saves every minute |
| `World` | The blocks around you. Loads and unloads land as you walk, remembers what you changed, and answers questions such as "is this solid?" and "what am I looking at?" |
| `WorldGen` | Makes untouched land from the world number: hills, rivers, caves, plants, buildings |
| `Chunk.h` | A 16 × 16 piece of land, the unit in which land is made and saved |
| `Noise`, `Random.h` | Randomness: the same number for the same place every time, and a new one every time |
| `Entity` | The base of everything that is not a block: gravity, water, collisions, being hit |
| `Player` | Looking, walking, jumping, breaking, placing, health, and your own hand and body |
| `Inventory` | Three rows of ten slots |
| `Crafting` | The list of recipes: choosing one and making it |
| `Repeat.h` | Lets a held button act again and again |
| `DayNight` | Time of day, sun and moon, sky colours |
| `Weather` | When it rains or snows, and how that looks and sounds |
| `Hud` | Everything drawn on top: slots, health, recipes, goal, messages, details, pause screen |
| `SaveGame` | Writes a world to a file and reads it back |

### `src/engine/`: window and picture

| File | What it does |
|---|---|
| `App` | Opens the window, reads the input, runs the main loop, pauses |
| `Input.h` | Which keys and buttons are down, and how far the mouse moved |
| `Scene.h` | The only thing game and engine share: the list of what should be drawn |
| `Math.h` | Vectors, block positions and small helpers |
| `Renderer` | Sends the scene to the graphics card and picks a resolution that stays fast |
| `Speaker` | Calculates the sounds and plays them from where they happen |
| `Fullscreen` | Switches fullscreen on and off |
| `FontLoader` | Finds a font for the text |
| `Paths.h` | Finds the project folder |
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
| A block that does something | Write a function in `BlockActions` and give it to the block: `onUse` for pressing E, `asTimePasses` for changing by itself |
| An item | The same in `Items.h` and `Items.cpp`. `onUse` is what a right click does |
| A recipe or a goal | Add a line in `Recipes.cpp` or `Goals.cpp` |
| A sound | Add its name in `Sounds.h` and a line in `Sounds.cpp`, then play it with `game.sound(Sound::Yours, place)` |
| A creature | Copy `Slime` or `Shade`, then add a line in `Creatures.cpp` |
| A landscape | Add an entry in `Biomes.cpp`; a new plant goes in `Plants` |
| A building | Draw it in `Blueprints.cpp`, name it in `Blueprints.h`, add it to the list at the bottom of the `.cpp` |
| A control | Add it to `Controls.h`, in both places there. Ask for it with `game.input.pressed(Controls::Yours)` |
| Something on screen | Write a function in `Hud.cpp` and call it in `Hud::draw` |
| Something saved | Add an entry to the table in `SaveGame.cpp`. Old worlds still load |
| Something bigger | Write a class like `Weather`, add it to `Game.h`, and call it in `Game::tick` and `Game::draw` |

Then run `make test`. It tries out everything in the tables and names what is wrong, such as a letter in a building that no block uses. If you change biomes, plants or buildings, land you have built on stays as it is, but untouched land in existing worlds changes.
