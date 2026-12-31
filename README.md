<p align="center">
  <img src="docs/banner.png" alt="C-Indie Engine: a small 2D engine in C, for indie games" width="100%">
</p>

<p align="center">
  <b>Make 2D games in C, of any kind and with any look, that open on any computer.</b><br>
  You write one function. The engine does the rest. And if you want, an AI agent makes the game with you.
</p>

<p align="center">
  <a href="https://github.com/DavidFB-creator/cindie-engine/actions/workflows/build.yml"><img alt="Tests" src="https://github.com/DavidFB-creator/cindie-engine/actions/workflows/build.yml/badge.svg?branch=main"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-4B8BF5"></a>
  <img alt="Language: C17" src="https://img.shields.io/badge/C-17-2A62D0">
  <img alt="Platforms: Windows and Linux" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux-FF5A4D">
</p>

<p align="center">
  <img src="docs/demo.webp" alt="Five of the examples being played: platforms in pixel art, a duel of cards, a neon shooter, a menu that changes its style, and effects on images" width="100%">
</p>

<p align="center">
  <sub>Five of the <a href="#examples">examples</a>, as they are. Each one is a single file.</sub>
</p>

<p align="center">
  <a href="#try-it">Try it</a> ·
  <a href="#why-this-one">Why this one</a> ·
  <a href="#examples">Examples</a> ·
  <a href="#with-an-ai-agent">With an AI agent</a> ·
  <a href="docs/guide.md">Guide</a> ·
  <a href="#where-it-is-going">Roadmap</a>
</p>

## Try it

You need GCC, CMake, Ninja and Python 3: [what to install, step by step](docs/guide.md#what-it-needs).

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/DavidFB-creator/cindie-engine
cd cindie-engine
python tools/new_game.py ../my-game "My game"
cd ../my-game
```

| Windows | Linux |
|---|---|
| `cmake --preset default` | `cmake --preset linux` |
| `cmake --build --preset default` | `cmake --build --preset linux` |
| `./build/game/game.exe` | `./build/linux/game/game` |

The first time it takes a couple of minutes. What comes out already moves, sounds and speaks three languages, and has no style yet: that is up to you. All of it is in one file, `main.c`.

This is a whole program, with a card that tilts as a hologram and a button that works with anything:

```c
#include "draw/ui.h"
#include "graphics/images.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

static Image card;

static void start(void) {
    card = image_load("art/card.png", false);
}

// Once per picture: what happens, and what is drawn.
static void frame(void) {
    float tilt = (input.mouse.x - 640) / 900;
    image_draw_as(card, (Rect){540, 140, 200, 280}, (ImageStyle){.effect = EFFECT_HOLO, .tilt_x = tilt});

    if (ui_button(1, (Rect){540, 480, 200, 72}, 18, COLOR_ORANGE, COLOR_WHITE, 24, "Quit", 1)) {
        game_quit = true;
    }
}

static const Game GAME = {
    .name = "My game",
    .id = "dev.example.mygame",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
    .start = start,
    .frame = frame,
};

int main(int argc, char **argv) {
    return engine_run(&GAME, argc, argv);
}
```

Names say what they are about from the first word: `draw_`, `text_`, `image_`, `ui_`, `sound_`, `camera_`. The [guide](docs/guide.md) goes through all of them.

> [!NOTE]
> This is version 0.1. It works and it is tested, but it is young, and names can still change.

## Why this one

| | |
|---|---|
| **Simple** | One function per picture: what happens and what is drawn. No scenes to register, no objects to create, nothing to free. |
| **Any look** | Flat shapes, neon, paper, painted images or pixel art. Everything is sharp at any size. |
| **Any screen** | Monitors, televisions, handheld consoles, and windows that stand up like a phone. Mouse, keyboard, gamepad and touch, all with the same code. |
| **Finished menus** | Buttons, sliders, bars, tips and a whole screen of options, dressed with four colours of yours. They come in, go out and change of screen in one line. |
| **Whole worlds** | Maps that you write as a text, bodies that never go through a wall, enemies that find the way, a camera, animations and particles. |
| **Effects that are felt** | Images that shine, burn, tilt or turn into a hologram. Bloom, an old television, shakes. When they are off, they cost nothing. |
| **Music that plays along** | WAV, Ogg, and scores played live with instruments, that speed up, change key or lose their drums while you play. |
| **Light** | One program of 4.5 MB, about 160 MB of memory, and it opens on old computers. On Linux, even without a graphics card. |
| **It can be trusted** | A game can play itself, without a window, and always gives the same result. So a bug that has been seen once can be seen again. |

## Examples

Each one is another kind of game, and looks completely different.

| | |
|---|---|
| <img src="docs/caves.png" alt="A blue explorer jumps between ledges at dusk, over slimes and coins"> | <img src="docs/cards.png" alt="A golem of stone, and a hand of cards open like a fan"> |
| **[caves](examples/caves)**: platforms, with a map, a hero, slimes and a camera. | **[cards](examples/cards)**: a duel by turns. Each card tilts, and burns when it is played. |
| <img src="docs/neon.png" alt="A ship of light among shapes of neon"> | <img src="docs/interface.png" alt="The same menu in four styles"> |
| **[neon](examples/neon)**: hordes seen from above, that find the way round the walls. | **[interface](examples/interface)**: menu, bag, bars and options, in four styles and also on a phone. |
| <img src="docs/ghost.png" alt="A ghost that catches coins between bombs, in pixel art"> | <img src="docs/music.png" alt="Six round musicians and a marimba"> |
| **[ghost](examples/ghost)**: a small but whole game on one screen. | **[music](examples/music)**: a score of 4 KB played by six musicians. Send them away, and play along. |

There is also **[effects](examples/effects)**, all that can be done to an image and to the screen; **[hello](examples/hello)**, the smallest thing with everything; and **[blank](examples/blank)**, where new games start.

To play them, use the same two commands in the folder of the engine; they come out in `build/examples`.

## With an AI agent

Tell your agent what game you want. It writes it, builds it, **plays it**, looks at it, listens to it, and opens a window for you when it wants your opinion.

In [Claude Code](https://code.claude.com), one line brings it all:

```
/plugin install cindie --marketplace DavidFB-creator/cindie-engine
```

For any other one, see [how to set it up](docs/agents.md#setting-it-up). It has two parts:

- **A server** ([MCP](https://modelcontextprotocol.io)) with which it can do everything that you can. Time stands still while it thinks, it can put anybody anywhere, and what it plays becomes a test. If it makes up a function that does not exist, it is told the one that does.
- **[Ten skills](skills)** that say how to do it well: eleven kinds of games, choosing a look, interfaces, levels, how a game feels, sound, testing and clean code. Some have scripts that draw, make sounds, play on their own, or say if a level can be finished.

It has been tried with a small model that did not know the engine: it found the skills on its own, and made a whole game.

## How fast it is

The examples at 1280 × 720, without a limit of pictures per second.

| | hello | ghost | caves | music | effects | effects, with an old TV and bloom |
|---|---|---|---|---|---|---|
| Windows, RTX 4060 Ti, Direct3D 12 | 1,628 fps | 1,536 fps | 1,725 fps | 1,610 fps | 1,561 fps | |
| Linux, **without a graphics card**: everything on an i7-12700K | 239 fps | 353 fps | 213 fps | 201 fps | 218 fps | 91 fps |

The same example can change by a fifth from one time to the next.

An older computer will give less, so run `--bench` on the slowest one that you have.

## Where it is going

The core stays small. What only some games need will be a module that each game turns on.

- [x] Shapes, text, images, layers and effects
- [x] Effects, recorded songs, and scores with instruments
- [x] Animations, particles, tile maps, ways to a place and a camera
- [x] Interfaces, transitions, and screens of any shape
- [x] Windows and Linux
- [x] A server and skills for AI agents
- [ ] Module: playing online, in all the usual ways
- [ ] Module: phones as gamepads, with a QR code
- [ ] Module: physics
- [ ] Module: 3D
- [ ] macOS, Android and iOS

## Contributing

Ideas, bugs and pull requests are welcome, also the first one of your life. [CONTRIBUTING.md](CONTRIBUTING.md) says how, and it is short. For whoever writes code here, person or agent, [AGENTS.md](AGENTS.md) has the rules on one page.

## Thanks

To [SDL](https://github.com/libsdl-org/SDL) and [stb](https://github.com/nothings/stb), which are all that this is built on, and to [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), whose free instruments play in the examples. The licences are in [THIRD_PARTY.md](THIRD_PARTY.md).

## License

[MIT](LICENSE): do what you want with it, also games that you sell.
