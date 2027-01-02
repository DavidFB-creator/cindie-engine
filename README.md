<p align="center">
  <img src="docs/banner.png" alt="C-Indie Engine: a small 2D engine in C, for indie games" width="100%">
</p>

<p align="center">
  <b>A 2D game engine in C.</b> One function, one file, any look.
</p>

<p align="center">
  <a href="https://github.com/DavidFB-creator/cindie-engine/actions/workflows/build.yml"><img alt="Tests" src="https://github.com/DavidFB-creator/cindie-engine/actions/workflows/build.yml/badge.svg?branch=main"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-4B8BF5"></a>
</p>

<p align="center">
  <img src="docs/demo.webp" alt="Five of the examples: the same street in ten drawing styles, a village that defends its siesta, platforms in pixel art, a duel of cards, and a menu that changes its style" width="100%">
</p>

All of that is in [`examples`](#examples), and nearly every one is a single `main.c`.

## An engine that can be asked

Any game made with this can be opened without a window, and asked what is on the screen, what is being heard and where everybody is. Time stops until you say so. The same steps always give the same result.

We made it to test our own games. It turned out that an AI agent can use it to *play* what it is making, so it notices on its own that the jump is too low. And if a text cannot be read, or its hero goes left when right is held, it is told. Nor can it say that something works without having played it: each time has a number, and the plan of the game asks for it.

These three were made by a small model, `mistral-5-0-nano`, that had never seen the engine. Nobody touched their code.

| | | |
|---|---|---|
| <img src="docs/made/moon-moth.png" alt="A moth among moons and meteors"> | <img src="docs/made/ember-leap.png" alt="A frog with a helmet at the foot of a tower"> | <img src="docs/made/kindred-garden.png" alt="A title among flowers, in soft colours"> |
| *"One screen, your idea"* | *"A firefighter frog that climbs a burning tower"* | *"A puzzle game for phones, about joining flowers in a garden. No pixel art"* |

In Claude Code:

```
/plugin install cindie --marketplace DavidFB-creator/cindie-engine
```

[For any other agent](docs/agents.md). It brings a server with which it builds and plays, and [twenty-nine skills](skills) about making games: from planning one before writing a line, to enemies that warn before they hurt, a camera that does not make anybody dizzy, finding out why it is not fun yet, or the last look before saying that it is done. Two of them are whole shelves: [36 kinds of games](skills/genres/SKILL.md), from metroidvania to farms, with what the best ones do and the numbers they use; and [36 drawing styles](skills/art-direction/SKILL.md), from cut paper to stained glass, with their rules and how to draw them with code. Each page says where it comes from.

## Start

[Install the tools](docs/guide.md#what-it-needs) once, and then:

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/DavidFB-creator/cindie-engine
cd cindie-engine
python tools/new_game.py ../my-game "My game"
cd ../my-game
cmake --preset default && cmake --build --preset default
./build/game/game.exe
```

On Linux, the preset is `linux` and the game is `./build/linux/game/game`; on a Mac, `mac` and `./build/mac/game/game`.

You get a circle that moves. This is what a card that tilts and a button look like:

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
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .start = start,
    .frame = frame,
};

int main(int argc, char **argv) {
    return engine_run(&GAME, argc, argv);
}
```

Save a drawing, a map or a sound, and it changes with the game open. The [guide](docs/guide.md) has the rest: buttons that are drawn like those of the gamepad in your hands, maps, enemies that find the way, a camera, lights with soft shadows, particles, effects of your own, menus, transitions, music that follows the game, saved games, playing online, phones and televisions. And when it is finished, [one command](docs/guide.md#giving-it-to-people) leaves the file that is given to people.

## Examples

| | |
|---|---|
| <img src="docs/styles.webp" alt="One street with a fruit shop, a tree and somebody with a dog, drawn in nineteen styles, one after the other: cartoon, watercolour, silhouettes, cut paper, ink, a printed comic, neon and more"> | <img src="docs/siesta.webp" alt="A mural of blue tiles falls piece by piece, and behind it there is a village: grandpa sleeps in a hammock, and a brass band comes up the street"> |
| [**styles**](examples/styles), one street in nineteen styles | [**siesta**](examples/siesta), a tower defense so that grandpa can sleep |
| <img src="docs/caves.png" alt="A blue explorer jumps between ledges at dusk"> | <img src="docs/cards.png" alt="A golem of stone, and a hand of cards"> |
| [**caves**](examples/caves), platforms | [**cards**](examples/cards), by turns |
| <img src="docs/neon.png" alt="A ship of light among shapes of neon"> | <img src="docs/interface.png" alt="The same menu in four styles"> |
| [**neon**](examples/neon), hordes from above | [**interface**](examples/interface), one menu in four styles |
| <img src="docs/ghost.png" alt="A ghost that catches coins between bombs"> | <img src="docs/music.png" alt="Six round musicians and a marimba"> |
| [**ghost**](examples/ghost), a whole game in 260 lines | [**music**](examples/music), a score of 4 KB played live |
| <img src="docs/tag.png" alt="Five round players with eyes run round a court"> | <img src="docs/menus.webp" alt="Six menus: a cable car, a poster, a board of trains, a hand of cards, the dial of a safe and one in pixels"> |
| [**tag**](examples/tag), online, for eight | [**menus**](examples/menus), six first screens |
| <img src="docs/floe.png" alt="Penguins with scarves push each other on a piece of ice"> | <img src="docs/museum.png" alt="A guard with a torch in a museum at night, with the red light of an alarm"> |
| [**floe**](examples/floe), each one with their phone | [**museum**](examples/museum), lights and shadows |
| <img src="docs/moving.png" alt="A red van that carries a piano and a wardrobe, stuck on the fridge that has just fallen"> | <img src="docs/bay.png" alt="Somebody rows at sunset among buoys, in front of an island with a lighthouse"> |
| [**moving**](examples/moving), furniture on a van, with physics | [**bay**](examples/bay), a sunset in 3D |
| <img src="docs/sparks.webp" alt="A small wizard and a dummy of straw in a yard: blows, an explosion, a beam, poison, fire and rain, with a bar that says how long each part lasts"> | <img src="docs/effects.png" alt="Twelve stamps, each one with an effect: shine, rainbow, metal, burning, glow, water and more"> |
| [**sparks**](examples/sparks), twenty effects and how long they last | [**effects**](examples/effects), what can be done to an image |

Also [hello](examples/hello) and [blank](examples/blank), where new games start.

## Is it for you?

It is version 0.1, and nobody has sold a game made with it yet. There is no editor: you write code and look at the result. It is made for 2D. For 3D there is a module, good for small worlds of few faces, without animated people or physics in 3D. It runs on Windows, Linux and Mac, and on Android and iPhone. Nobody has played on a Mac or on a phone yet: they have been tried in the Macs of GitHub, in an emulator of Android and in a simulator of iPhone.

If you want to place things with the mouse, [Godot](https://godotengine.org) is great. If you prefer Lua, [LÖVE](https://love2d.org). If what you like is C and starting from nearly nothing, [raylib](https://www.raylib.com). This one is for whoever likes C, and wants the menus, the sound and the tests already done.

## Playing with others

One player opens a room, and the rest go in: those of the same network see it on their own, and the others write its address. **There is no server of ours** that your game depends on, and that could be closed some day.

If you want codes for friends, quick matches, or to get through routers that do not let anybody in, there is a server that you can put wherever you like: two files of C, without a database. [How it is used](docs/guide.md#playing-with-others), and what it does not do yet.

What the players say to each other is encrypted, also when it goes through that server.

## How heavy it is

A game is one program of about 5 MB, and `caves` uses 145 MB of memory. Pictures per second at 1280 × 720:

| | hello | ghost | caves | music | effects | effects, with an old TV and bloom |
|---|---|---|---|---|---|---|
| Windows, RTX 4060 Ti, Direct3D 12 | 1,940 fps | 1,920 fps | 1,880 fps | 1,970 fps | 1,940 fps | |
| Linux, **without a graphics card**: everything on an i7-12700K | 254 fps | 353 fps | 215 fps | 199 fps | 218 fps | 90 fps |

The same example can change by a fifth from one time to the next.

## What comes next

- [ ] Menus that are turned over in Arabic and in Hebrew, with each name on the right
- [ ] Trying it on real phones, on a Mac with somebody in front of it, and on old computers

## Contributing

Ideas, bugs and code are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) is short.

## Thanks

To [SDL](https://github.com/libsdl-org/SDL), [stb](https://github.com/nothings/stb) and [HarfBuzz](https://github.com/harfbuzz/harfbuzz), which knows how each alphabet is written: they are all that this is built on. To [Box2D](https://github.com/erincatto/box2d) for the physics, to [Monocypher](https://github.com/LoupVaillant/Monocypher), which closes what is said online, to [Project Nayuki](https://github.com/nayuki/QR-Code-generator), whose codes let the phones in, and to [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), whose free instruments play in the examples. The licences are in [THIRD_PARTY.md](THIRD_PARTY.md).

## License

[MIT](LICENSE): do what you want with it, also games that you sell.
