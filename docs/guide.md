# Guide

How to use each part of the engine. The headers in `src/` say everything else: each function is explained there.

[A game](#a-game) · [Drawing](#drawing) · [Images and layers](#images-and-layers) · [Effects](#effects) · [Worlds](#worlds) · [Buttons and input](#buttons-and-input) · [Sound](#sound) · [Settings and languages](#settings-and-languages) · [Files](#files) · [Testing](#testing) · [What it needs](#what-it-needs)

## A game

A game is a `Game`, in [`run/engine.h`](../src/run/engine.h), with a function that is called once per picture:

```c
static void frame(void) {
    x += 200 * input.dt; // 200 units a second, whatever the computer is
    draw_circle(x, 360, 40, COLOR_ORANGE);
}
```

Everything is drawn again each time, and what is drawn later goes on top. `input.dt` is how long it has been since the last picture; whatever moves is multiplied by it.

The screen is always **1280 × 720** units, with `y` downwards. A window with another shape shows more at the sides, or above and below: `view_area` says what can be seen.

## Drawing

[`graphics/gfx.h`](../src/graphics/gfx.h)

```c
draw_rect(100, 100, 300, 180, 24, COLOR_BLUE); // the 24 rounds its corners
draw_line(0, 0, 640, 360, 6, COLOR_INK);
text_draw(FONT_BOLD, 40, 0, 640, 80, ALIGN_CENTER, COLOR_WHITE, "Hello!");

transform_push(); // from here to transform_pop(), everything is moved and turned
transform_move(640, 360);
transform_rotate(input.time);
draw_rect(-50, -50, 100, 100, 12, COLOR_YELLOW);
transform_pop();
```

## Images and layers

[`graphics/images.h`](../src/graphics/images.h)

```c
static Image hero; // in start(): hero = image_load("art/hero.png", true);

image_draw(hero, (Rect){100, 100, 64, 64});
image_draw_part(hero, (Rect){16, 0, 16, 16}, (Rect){200, 100, 64, 64}, (ImageStyle){0}); // one drawing of a sheet
```

The `true` is for pixel art: its pixels stay as squares. PNG and JPEG are read.

An `ImageStyle` says what is done to an image. Say only what you want to change:

```c
image_draw_as(hero, area, (ImageStyle){.tint = COLOR_ORANGE, .opacity = .8f});
image_draw_as(hero, area, (ImageStyle){.tilt_x = .4f, .tilt_y = -.2f});      // as if it were a card in the hand
image_draw_as(hero, under, (ImageStyle){.tint = {0, 0, 0, 255}, .opacity = .3f}); // its shadow
```

A **layer** turns whatever you draw into an image, and then all of the above can be done to it:

```c
layer_begin(200, 280); // inside, 0, 0 is its corner
draw_rect(0, 0, 200, 280, 18, COLOR_PAPER);
text_draw(FONT_BOLD, 60, 0, 100, 140, ALIGN_CENTER, COLOR_INK, "7");
Image card = layer_end(); // good for this picture; in the next one it is drawn again

image_draw_as(card, (Rect){540, 200, 200, 280}, (ImageStyle){.effect = EFFECT_FOIL, .tilt_x = tilt});
```

## Effects

For an image or a layer, in `ImageStyle.effect`:

| Effect | What `amount` is | Also |
|---|---|---|
| `EFFECT_SHINE` | where the light is: 0 before going in, 1 when it has gone out | `color` |
| `EFFECT_HOLO` | how much | it moves with the tilt |
| `EFFECT_FOIL` | how much | `color` of the metal; it moves with the tilt |
| `EFFECT_DISSOLVE` | how much has burnt | `color` of the embers |
| `EFFECT_GLOW` | how bright | `color`, `size` |
| `EFFECT_OUTLINE` | how much it is seen | `color`, `size` |
| `EFFECT_FLASH` | how much it is covered | `color` |
| `EFFECT_GRAY` | how much | |
| `EFFECT_WAVE` | how far it moves | |

And `.light = true` makes it give light instead of covering: for sparks, rays and fire.

For the whole screen, [`graphics/screen.h`](../src/graphics/screen.h) has a struct that you change whenever you want. All of them go from 0 to 1, except `shake`:

```c
screen_effects.bloom = .5f;
screen_effects.shake = 8 * hurt; // in design units; make it smaller in each picture
screen_effects.blur = paused ? 1 : 0;
```

There are also `curve`, `lines`, `split`, `corners` and `grain`. While they are all at 0, the screen does not go through anything.

## Worlds

What a game needs when its world is bigger than the screen. The example [`caves`](../examples/caves/main.c) uses all of it.

**Maps** ([`rules/tiles.h`](../src/rules/tiles.h), [`draw/tile_set.h`](../src/draw/tile_set.h)) are made of tiles, and are a text: each letter is a tile.

```
 P   ooo
        ====
######^^######
```

```c
static TileMap map;
static TileSet tiles;

map.kinds['#'] = TILE_SOLID;                       // what each letter is for whoever moves
map.kinds['='] = TILE_LEDGE;                       // it can be jumped through, and stood on
tiles.sheet = image_load("art/tiles.png", true);   // and how it looks
tiles.size = 16;
tiles.looks['#'] = (TileLook){.seen = true, .joined = true}; // 4 x 4 drawings: the edges are put on their own
tile_map_load(&map, "maps/cave.txt", 48);

tile_set_draw(&tiles, &map); // only what is seen, so it can be as big as you want
```

**Bodies** are boxes that move in a map. However fast they go, they do not go through anything:

```c
hero.speed_x = input_move().x * 330;
hero.speed_y += 2600 * input.dt;
if (input.ok && hero.on_floor) {
    hero.speed_y = -930;
}
tiles_move(&map, &hero, input.dt); // now hero.x, hero.y, hero.on_floor and hero.on_wall are right
```

`tiles_touch()` says if a body touches a letter, such as a coin or some spikes, and `tiles_next()` finds where the map has put each one.

**The camera** ([`draw/camera.h`](../src/draw/camera.h)) goes after somebody, without going out of the map:

```c
camera.limits = (Rect){0, 0, map.width * map.size, map.height * map.size};
camera_follow(&camera, hero.x, hero.y, 5, input.dt);
camera_begin(&camera);
// here, what is in the world
camera_end();
// and here, what is on the screen, such as the points
```

**Animations** ([`draw/sprite.h`](../src/draw/sprite.h)) take their drawings from a sheet:

```c
static const Animation RUNNING = {.row = 0, .first = 2, .count = 4, .per_second = 12};
static Sprite look; // in start(): look = (Sprite){.sheet = image_load("art/hero.png", true), .width = 16, .height = 16};

sprite_play(&look, &RUNNING); // it can be called in every picture: it only starts when it changes
sprite_update(&look, input.dt);
sprite_draw(&look, x, y, 3, goes_left, (ImageStyle){0}); // x is its middle, and y its feet
```

**Particles** ([`draw/particles.h`](../src/draw/particles.h)) are dust, sparks, smoke... You say once what they are like, and throw them whenever you want:

```c
static const ParticleKind DUST = {.angle = -PI / 2, .spread = PI, .speed_low = 20, .speed_high = 90, .life_low = .2f, .life_high = .5f,
    .size_from = 9, .size_to = 3, .from = {255, 255, 255, 200}, .to = {255, 255, 255, 0}};
particles_throw(&DUST, x, y, 8);
```

## Buttons and input

[`draw/ui.h`](../src/draw/ui.h)

```c
if (ui_button(1, (Rect){540, 400, 200, 72}, 18, COLOR_ORANGE, COLOR_WHITE, 24, "Play", 1)) {
    start_game();
}
```

The first number is its own, and is not repeated on the same screen. It already works with the mouse, the keyboard, a gamepad and a finger. The last one is how far it has come in: with `appear(time, .2f, .4f)` it jumps in after a while. To make anything else a button, `ui_area()` says how it is, and you draw it.

For pixel art, `ui_pixel_button()` has a dark line, light above and shadow below, and sinks when it is pressed. Its third argument is how big its pixels are.

What the player is doing now is in `input`: `input.mouse`, `input.click`, `input.ok`, `input.back`, `input.step_x`... For moving a character, `input_move()`, in [`base/window.h`](../src/base/window.h), gives a direction from the arrows, WASD, a finger or any gamepad. `input.ok_down` says if the button is still held. For several people on the same computer, `input_stick()` gives that of each one.

## Sound

[`audio/audio.h`](../src/audio/audio.h)

A game has a list of each thing, and the number of each one is its place in the list:

```c
enum { S_HIT, S_COIN };
static const SoundFile SOUNDS[] = {{"hit", .takes = 3, .vary = .08f}, {"coin", .tuned = true}};
enum { M_TITLE, M_CAVE };
static const SongFile SONGS[] = {{"title"}, {"cave", .score = true}};
static const InstrumentFile INSTRUMENTS[] = {{"harp", 46}, {"drums", DRUMS}};

sound_play(S_HIT, .8f, 1);
music_play(M_CAVE); // one song fades into the other
```

| | File | Good for |
|---|---|---|
| Effects | `assets/sfx/NAME.wav` | anything short: it sounds at once |
| Recorded songs | `assets/music/NAME.ogg`, at 48 kHz | music that is already finished |
| Scores | `assets/music/NAME.mid` | music that follows the game, in a few KB |
| Instruments | `assets/instruments/NAME.sfz`, with their WAV | playing scores, and notes on their own |

A **score** is a MIDI file from any program for writing music, and an **instrument** a text that says which recording is heard for each note. Both are common formats, and there are many free instruments. What you win is that the music can change while it plays:

```c
music_part(9, 0);     // the drums leave, little by little
music_speed(1.3f);    // in a hurry
music_shift(2);       // two semitones higher
float beat = (float)music_beat();                     // to move things with the music
note_play(I_HARP, 60 + combo * 2, .8f, .4f);          // the game plays along
```

It repeats from the marker called `loopStart` to the one called `loopEnd` or, without them, all of it. A recorded song can also have parts: with `.parts = 3`, it is `NAME1.ogg`, `NAME2.ogg` and `NAME3.ogg`, which go together, and `music_part()` brings them in and out.

Of SFZ, these words are understood: `sample`, `key`, `lokey`, `hikey`, `lovel`, `hivel`, `pitch_keycenter`, `tune`, `volume`, `pan`, `loop_mode`, `loop_start`, `loop_end`, `ampeg_attack`, `ampeg_decay`, `ampeg_sustain`, `ampeg_release`, `seq_length`, `seq_position`, `group` and `off_by`, in `<global>`, `<group>` and `<region>`.

## Settings and languages

[`base/settings.h`](../src/base/settings.h) and [`base/text.h`](../src/base/text.h)

`settings` has what every game needs: volumes, language, full screen, less motion... After changing any, `settings_save()`. A game adds its own before `engine_run()`:

```c
static int hard;
settings_add("hard", &hard, 0, 2);
```

To save a game, `player_file_write()`: the file is written whole or not at all. On Windows it goes next to the program and, on Linux, in `~/.local/share/ID/`.

Texts are in `assets/lang/en.txt`, `es.txt` and `ca.txt`, with a line for each one, such as `play = Play`; `text_get("play")` gives it in the language of the player. What is missing stays in English.

## Files

What is in `assets/` is closed in a single file, `data.pak`, when the game is built. It keeps out who is only curious, not who takes the program apart. What has to stay readable, such as a licence, goes in `assets/open/`.

## Testing

Any game understands these, and does not open a window for the first four:

| Option | What it does |
|---|---|
| `--shot seen.png` | saves what is seen |
| `--sound heard.wav` | saves what is heard until then |
| `--at 3` | at which second |
| `--keys "0.5:right,1:ok"` | plays: `ok`, `let_go`, `back`, `pause`, `left`, `right`, `up`, `down`, `click=640=360`, `move=X=Y`, `stick0=X=Y` |
| `--size 1920x1080` | another size |
| `--door hidden` | another program gives the orders: see [agents](agents.md) |
| `--bench 5` | opens the window, measures the pictures per second and writes `bench.txt` |

Time goes by in steps of a sixtieth of a second and chance is always the same, so the same command gives the same picture. Rules that are kept apart from the drawing, with the chance of [`rules/chance.h`](../src/rules/chance.h), can be tested on their own.

`doxygen` makes a web page of the code, in `build/docs/html`.

## What it needs

**To play:** Windows 10 or later, with a card that has Direct3D 12 (Intel, from 2013) or Vulkan; or Linux with Vulkan, also the one that works without a graphics card (`lavapipe`).

**To build, on Windows:** [MSYS2](https://www.msys2.org) with GCC, CMake and Ninja, Python 3, and the Windows SDK, which brings the compiler of shaders (`fxc`).

**To build, on Linux:** GCC, CMake, Ninja, Python 3 and [what SDL asks for](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies). On Arch:

```sh
sudo pacman -S --needed base-devel cmake ninja python glslang vulkan-icd-loader wayland wayland-protocols libxkbcommon libx11 libxext libxrandr libxcursor libxfixes libxi libxss libxtst alsa-lib libpulse
```

The compiler of shaders for Vulkan, `glslang`, is only needed to change them.
