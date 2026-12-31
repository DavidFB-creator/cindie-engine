<p align="center">
  <img src="docs/banner.png" alt="C-Indie Engine: a small 2D engine in C, for indie games" width="100%">
</p>

<p align="center">
  <b>A small 2D game engine in C, for indie games that open on any computer.</b><br>
  Native, light, easy to read, and made so that both people and AI agents can work with it.
</p>

<p align="center">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-4B8BF5"></a>
  <img alt="Language: C17" src="https://img.shields.io/badge/C-17-2A62D0">
  <img alt="Platforms: Windows and Linux" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux-FF5A4D">
  <a href="CONTRIBUTING.md"><img alt="Pull requests welcome" src="https://img.shields.io/badge/PRs-welcome-FFC93C"></a>
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> ·
  <a href="docs/guide.md">Guide</a> ·
  <a href="#examples">Examples</a> ·
  <a href="#where-it-is-going">Roadmap</a> ·
  <a href="CONTRIBUTING.md">Contributing</a>
</p>

<p align="center">
  <img src="docs/caves.png" alt="A blue explorer jumps between ledges at dusk, over slimes and coins, in pixel art" width="90%">
</p>

> [!NOTE]
> This is version 0.1: it works, but it is young, and names can still change.

## Highlights

- **You write a function, and it is a game.** It is called once per picture: what happens and what is drawn, together. There are no objects to create, no scenes to register and nothing to free.
- **Sharp at any size.** Shapes and letters are drawn as geometry, always in a space of 1280 × 720, whatever the window is.
- **Worlds bigger than the screen.** Maps that you write as a text, bodies that never go through a wall, enemies that find the way, a camera, animations and particles.
- **Images that feel like objects.** Tilt them in 3D, and make them shine, burn, glow or turn into a hologram. With a *layer*, so can anything that you draw.
- **Effects for the whole screen.** Bloom, an old television, blur, grain, screen shake. When they are off, they cost nothing.
- **Three kinds of sound, together.** WAV for effects, Ogg for songs, and scores played live with instruments, that can speed up, change key or lose their drums while you play.
- **Any look.** Flat shapes, neon, paper, painted images or pixel art. The engine has no style of its own, and a new game starts without one.
- **Interfaces like those of the big ones.** Menus, sliders, bars, tips and a whole screen of options, dressed with four colours of yours. They come in, go out and change of screen in one line.
- **On any screen.** Monitors, televisions, handheld consoles and phones standing up: what is on the screen finds its place. The same button works with mouse, keyboard, gamepad and touch.
- **It opens on old computers.** Direct3D 12 in its oldest format, Vulkan when that is not there and, on Linux, even without a graphics card.
- **At home with pixel art too.** Images that stay sharp, buttons in pixels, and two pixel typefaces of its own, with accents.
- **It tests itself.** Any game can press its own keys and save what is seen and what is heard, without opening a window. The same command always gives the same result.

## Quick start

You need GCC, CMake, Ninja and Python 3. On Windows, [MSYS2](https://www.msys2.org) brings the first three, and the Windows SDK the compiler of shaders. On Linux, see [what SDL needs](docs/guide.md#what-it-needs).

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
| `build\game\game.exe` | `./build/linux/game/game` |

That is already something that moves, sounds and speaks three languages, and has no style yet: that is up to you. All of it is in one file, `main.c`. With `pixel` at the end, it starts with letters in pixels.

## What it looks like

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

Names say what they are about from the first word: `draw_`, `text_`, `image_`, `transform_`, `ui_`, `sound_`, `music_`, `settings_`. The [guide](docs/guide.md) goes through all of them.

## Examples

Each one is another kind of game, and looks completely different. The one above is **[caves](examples/caves)**: platforms, with a map, a hero, slimes and a camera.

| | |
|---|---|
| <img src="docs/cards.png" alt="A golem of stone, and a hand of cards open like a fan"> | <img src="docs/neon.png" alt="A ship of light among shapes of neon"> |
| **[cards](examples/cards)**: a duel by turns, in flat shapes. Each card tilts, and burns when it is played. | **[neon](examples/neon)**: hordes seen from above, that find the way round the walls. Only lines and light. |
| <img src="docs/interface.png" alt="The same menu in four styles"> | <img src="docs/ghost.png" alt="A ghost that catches coins between bombs, in pixel art"> |
| **[interface](examples/interface)**: menu, bag, bars and options, in four styles and also on a phone. | **[ghost](examples/ghost)**: a small but whole game on one screen, in pixel art. |
| <img src="docs/music.png" alt="Six round musicians and a marimba"> | <img src="docs/effects.png" alt="Ten stamps with effects"> |
| **[music](examples/music)**: a score of 4 KB played by six musicians. Send them away, speed them up, and play along. | **[effects](examples/effects)**: all that can be done to an image and to the screen. |

[**hello**](examples/hello) is the smallest thing with everything, and [**blank**](examples/blank), where new games start.

To build them, use the same two commands in the folder of the engine; they come out in `build/examples`.

## How heavy it is

Measured with the examples at 1280 × 720, without a limit of pictures per second.

| | hello | ghost | caves | music | effects | effects, with an old TV and bloom |
|---|---|---|---|---|---|---|
| Windows, RTX 4060 Ti, Direct3D 12 | 1,628 fps | 1,536 fps | 1,725 fps | 1,610 fps | 1,561 fps | |
| Linux, **without a graphics card**: everything on an i7-12700K | 239 fps | 353 fps | 213 fps | 201 fps | 218 fps | 91 fps |

The same example can change by a fifth from one time to the next.

A game is one program of 4.5 MB, plus its own files, and takes about 160 MB of memory. An older computer will give less, so run `--bench` on the slowest one that you have.

## Made for people, and for AI agents

The engine has an MCP server, so an AI agent can make a game from beginning to end: write it, build it, **play it**, look at it, listen to it, and open a window for you when it wants your opinion.

In [Claude Code](https://code.claude.com), one line brings it all, the server and the skills:

```
/plugin install cindie --marketplace DavidFB-creator/cindie-engine
```

For any other agent, see [how to set it up](docs/agents.md#setting-it-up).

- **It sees without looking:** each answer has the buttons, the texts and the values of the game, and also the picture.
- **Time stands still while it thinks,** and the same steps always give the same result.
- **It can put anybody anywhere,** instead of playing for ten minutes to test the end.
- **What it plays becomes a test,** that is played again after each change.
- **It has [skills](skills)** for eleven kinds of games, looks, pixel art, interfaces, levels, how a game feels, sound, testing and clean code, with scripts that draw, make sounds, play on their own, and say if a level can be finished.

[Making games with an AI agent](docs/agents.md) says how. And for any person or agent who writes code here, [`AGENTS.md`](AGENTS.md) has the rules on one page.

## Where it is going

The core stays small. What only some games need will be a module that each game turns on.

- [x] Shapes, text, images, layers and effects
- [x] Effects, recorded songs, and scores with instruments
- [x] Windows and Linux
- [x] An MCP server and skills, so that an AI agent can make, play and test games
- [x] Animations, particles, tile maps and a camera
- [ ] Module: physics
- [ ] Module: phones as gamepads, with a QR code
- [ ] Module: playing online
- [ ] Module: 3D
- [ ] macOS, Android and iOS

## Contributing

Ideas, bugs and pull requests are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) says how, and it is short.

## Thanks

To [SDL](https://github.com/libsdl-org/SDL) and [stb](https://github.com/nothings/stb), which are all that this is built on, and to [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), whose free instruments play in the examples. The licences are in [THIRD_PARTY.md](THIRD_PARTY.md).

## License

[MIT](LICENSE): do what you want with it, also games that you sell.
