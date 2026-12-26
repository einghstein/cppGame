# cppGame

A first-person block world with raytraced light: walk through endless land, dig, build, make things, and look out for shades at night. This guide explains where everything is and how to add more.

## Playing

| Command | What it does |
|---|---|
| `./run.sh` | Builds the game if needed and continues your last world |
| `./run.sh new` | Makes a new random world |
| `./run.sh 1234` | Goes to world 1234 |
| `make test` | Plays the game automatically and checks the rules, in under half a minute |

Press **Esc** in the game to pause, see all controls and change settings. `run.sh` is not in git; without it, use `make -j build/game` and `./build/game`. You need SFML 3, a C++20 compiler and OpenGL 4.5.

## How it fits together

The code has three parts. Most of the time you only need the first:

- **`src/content/`** is what exists: blocks, items, recipes, goals, skills, creatures, sounds, landscapes, ores, treasure, buildings, controls, settings. Mostly tables you add lines to.
- **`src/game/`** is the rules: how walking, digging, making things, health, the world and saving work.
- **`src/engine/`** is the window, the input, the raytracer and the speaker. You rarely need to touch it.

The engine calls `Game::tick` 120 times a second, which moves everything a little. For each picture it calls `Game::draw`, where the game fills in a `Scene` with blocks, shapes, lights and sounds. The engine draws and plays it.

## What each file does

A name without an ending means a pair: the `.h` says what it offers, the `.cpp` how it works.

### `src/content/`: what exists

| File | What it does |
|---|---|
| `Blocks` | Every block: its name, look, sound, what it drops, and what it does |
| `BlockActions` | What blocks can do: switch, open, let you sleep, grow, ripen, spread |
| `Items` | Things to carry that are not blocks, and what a new player starts with |
| `Recipes` | What can be made out of what |
| `Goals` | What the game suggests you do next, one after the other |
| `Skills` | What you can get better at, and how much experience things give |
| `Creatures` | Which creatures appear, how many, where, and if only at night |
| `Slime`, `Sheep`, `Fish` | Creatures that hop, walk on legs, and swim |
| `Shade` | The dangerous ghost that flies at night and avoids lamps |
| `Firefly` | A floating light. The shortest creature to copy |
| `SlimeBall`, `Bomb`, `Firework` | Things to throw or light. Copy one for anything else that flies |
| `Boat` | Copy it for anything else to ride |
| `Crumbs`, `Sparks` | The bits that fly when a block breaks or something bursts |
| `Sounds` | Every sound, in numbers. There are no sound files |
| `Biomes` | Landscapes: climate, ground, hills, trees, flowers, weather, sounds |
| `Ores` | What hides in the stone: how much, and how deep |
| `Treasure` | What can lie in a treasure chest |
| `Plants` | Functions that grow a tree or a cactus |
| `Blueprints` | Buildings and their cellars, drawn floor by floor with letters |
| `Controls.h` | Every key and mouse button |
| `Options` | The settings on the pause screen, with their limits |
| `Table.h` | A check that nothing was forgotten in a table |

### `src/game/`: the rules

| File | What it does |
|---|---|
| `Game` | Holds everything together and decides what happens in which order. Lets time pass, brings creatures, checks the goal, saves every minute |
| `World` | The blocks around you: loads land as you walk, remembers what you changed, and knows what is solid and what you look at |
| `WorldGen` | Makes untouched land from the world number: hills, rivers, caves, ores, trees, flowers, buildings |
| `Chunk.h` | A 16 × 16 piece of land, made and saved as one |
| `Noise`, `Random.h` | Random numbers: always the same for a place, or new every time |
| `Entity` | The base of everything that is not a block: gravity, water, collisions |
| `Player` | Looking, walking, climbing, gliding, breaking, placing, health, your body |
| `Inventory` | Three rows of ten slots, and moving things between them |
| `Chests` | What lies in every chest, and the one that is open |
| `Crafting` | The list of recipes: choosing one and making it |
| `Progress` | Experience, levels, and choosing skills for them |
| `Repeat.h` | Lets a held button act again and again |
| `DayNight` | Time of day, sun and moon, sky colours |
| `Weather` | When it rains or snows, and how that looks and sounds |
| `Hud` | Everything drawn on top: slots, health, messages, pause screen |
| `Map` | The land from above, with the way home |
| `SaveGame` | Writes a world to a file and reads it back |
| `Settings` | The current settings, stored in `saves/settings.txt` |

### `src/engine/`: window and picture

| File | What it does |
|---|---|
| `App` | Opens the window, reads the input, runs the main loop, pauses |
| `Input.h` | Which keys and buttons are down, and how far the mouse moved |
| `Scene.h` | The only thing game and engine share: what to draw and play |
| `Math.h` | Vectors, block positions and small helpers |
| `Renderer` | Sends the scene to the graphics card and keeps it fast |
| `Speaker` | Calculates the sounds and plays them from where they happen |
| `Fullscreen` | Switches fullscreen on and off |
| `GraphicsCard` | Picks the fast graphics card if there are two |
| `FontLoader` | Finds a font for the text |
| `Paths.h` | Finds the project folder |
| `shaders/trace.frag` | The raytracer: follows light rays for every pixel |
| `shaders/accumulate.frag`, `smooth.frag` | Remove the grain |
| `shaders/final.frag` | Combines it all and smooths jagged edges |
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
| A block that does something | Write a function in `BlockActions` and give it to the block: `onUse` for E, `asTimePasses` for changing by itself |
| A flower or crop | A block with `.plant = true` and one of the thin patterns in `Scene.h`. To let it grow wild, add it to `cover` in `Biomes.cpp` |
| An item | The same in `Items.h` and `Items.cpp`. `onUse` is what a right click does |
| A recipe, a goal or treasure | Add a line in `Recipes.cpp`, `Goals.cpp` or `Treasure.cpp` |
| A skill | Add its name in `Skills.h` and a line in `Skills.cpp`, then use `game.progress[Skill::Yours]` where it matters |
| A sound | Add its name in `Sounds.h` and a line in `Sounds.cpp`, then play it with `game.sound(Sound::Yours, place)` |
| A creature | Copy the one closest to it, then add a line in `Creatures.cpp` |
| A landscape or an ore | Add a line in `Biomes.cpp` or `Ores.cpp`; a new plant goes in `Plants` |
| A building | Draw it in `Blueprints.cpp`, name it in `Blueprints.h`, add it to the list at the bottom of the `.cpp` |
| A setting | Add its name in `Options.h` and a line in `Options.cpp`, then read it with `game.settings[Option::Yours]` |
| A control | Add it to `Controls.h`, in both places there. Ask for it with `game.input.pressed(Controls::Yours)` |
| Something on screen | Write a function in `Hud.cpp` and call it in `Hud::draw` |
| Something saved | Add an entry to the table in `SaveGame.cpp`. Old worlds still load |
| Something bigger | Write a class like `Weather`, add it to `Game.h`, and call it in `Game::tick` and `Game::draw` |

Then run `make test`. It tries out everything in the tables and names what is wrong. If you change biomes, ores, plants or buildings, land you have built on stays, but untouched land in existing worlds changes.
