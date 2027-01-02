# Guide

How to use each part of the engine. The headers in `src/` say everything else: each function is explained there.

[A game](#a-game) · [Any screen](#any-screen) · [Drawing](#drawing) · [Images and layers](#images-and-layers) · [Effects](#effects) · [Lights](#lights) · [Worlds](#worlds) · [Interfaces](#interfaces) · [Movement](#movement) · [Input](#input) · [Sound](#sound) · [Settings and languages](#settings-and-languages) · [Playing with others](#playing-with-others) · [Phones as gamepads](#phones-as-gamepads) · [Physics](#physics) · [3D](#3d) · [Files](#files) · [While you make it](#while-you-make-it) · [Testing](#testing) · [Giving it to people](#giving-it-to-people) · [What it needs](#what-it-needs)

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

## Any screen

[`base/layout.h`](../src/base/layout.h)

A screen with another shape shows more, and `view_area` says what. So that everything has its place in all of them, start from the whole screen and cut pieces from it:

```c
Rect screen = layout_screen(40);           // without the notch of a phone, and with a margin of 40
Rect points = rect_top(&screen, 80);       // the 80 from the top
Rect bag = rect_right(&screen, 300);       // of what is left, the 300 from the right
Rect board = rect_place(screen, 480, 480, .5f, .5f); // and in the middle of the rest, the board
```

With `.gfx.tall = true`, on a screen that is higher than wide the space is 720 x 1280, and `layout_tall()` says so: then put one thing over the other instead of side by side. Try it with `--size 540x960`.

## Drawing

[`graphics/gfx.h`](../src/graphics/gfx.h)

```c
draw_rect(100, 100, 300, 180, 24, COLOR_BLUE); // the 24 rounds its corners
draw_line(0, 0, 640, 360, 6, COLOR_INK);
text_draw(FONT_BOLD, 40, 0, 640, 80, ALIGN_CENTER, COLOR_WHITE, "Hello!");
text_block(FONT_REGULAR, 22, 100, 300, 400, ALIGN_LEFT, COLOR_INK, long_text, -1); // in as many lines as it needs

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

The `true` is for pixel art: its pixels stay as squares, all of them equally wide, at any size. They are sharpest when each one is a whole number of pixels of the screen: with 4 units, in all the usual ones. PNG and JPEG are read.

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

What does not change does not have to be drawn in each picture. `layer_keep()` keeps a layer, and from then on it is an image like any other. `siesta` draws its village once, and goes nearly three times as fast:

```c
if (drawn_at != pixels_per_unit) { // the first time, and when the window changes its size
    drawn_at = pixels_per_unit;
    image_free(&village);
    layer_begin(1280, 720);
    draw_village();
    village = layer_keep(layer_end());
}
image_draw(village, (Rect){0, 0, 1280, 720});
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

And `.light = true` makes it give light instead of covering: for sparks, rays and fire. `.multiply = true` does the opposite, as a coloured glass: for shadows.

For the whole screen, [`graphics/screen.h`](../src/graphics/screen.h) has a struct that you change whenever you want. All of them go from 0 to 1, except `shake`:

```c
screen_effects.bloom = .5f;
screen_effects.shake = 8 * hurt; // in design units; make it smaller in each picture
screen_effects.blur = paused ? 1 : 0;
```

There are also `curve`, `lines`, `split`, `corners` and `grain`. While they are all at 0, the screen does not go through anything.

### Effects of your own

If what you want is not there, write it in a file, once, for all graphics cards, and give it to the game: `engine_game(mygame ... EFFECTS effects.h)`.

```glsl
// one function with this name; which is 0 for the first effect, 1 for the second one...
vec4 own_effect(int which, vec2 at) {
    vec4 c = picture(at + vec2(sin(at.y * 20.0 + SECONDS * 3.0) * 0.02 * AMOUNT, 0.0));
    return vec4(mix(c.rgb, COLOR.rgb * c.a, 0.3), c.a);
}
```

And in the code, `.gfx = {..., .effects = &own_effects}`, and from then on `(ImageStyle){.effect = EFFECT_OWN, .amount = 1}`; the second one is `EFFECT_OWN + 1`. For the whole screen, draw everything on a layer, and the layer with the effect.

- `at` goes from 0, 0 to 1, 1, and `picture(at)` is the image there. `AMOUNT`, `COLOR`, `SEED` and `SIZE` are those of the `ImageStyle`, and `SECONDS`, the time, which stops with less motion.
- Colours come multiplied by how much they cover, and have to leave like that: `vec4(rgb * a, a)`.
- It is GLSL with a few rules, which are in [`shaders/both.h`](../shaders/both.h). `chance()`, `cloud()`, `clouds()`, `rainbow()` and `brightness()`, of [`shaders/draw.h`](../shaders/draw.h), can also be used.
- For Vulkan it is compiled with `glslang`, and what it makes is left next to the file, to be kept in Git with it. On Windows without `glslang` it works with Direct3D, and the build says that the rest is missing.

- A name that is already taken gives an error that does not say so: if one of yours is not accepted, call it something else. `atan(y, x)` is not the same in all of them: use `acos()`.

[`effects`](../examples/effects) has two: water, and a bad signal. [`styles`](../examples/styles) has eight that go over the whole picture, such as watercolour, a pen, clay or two inks, and [`siesta`](../examples/siesta), painted tiles.

## Lights

[`draw/lights.h`](../src/draw/lights.h) goes over what is already drawn, so nothing has to be prepared: neither the drawings nor the map.

```c
camera_begin(&camera);
draw_world();
lights_begin(color_hex(0x2A3156));      // what there is where no light gets
lights_map(&map);                       // what is solid gives shadow
lights_box(crate);                      // and also this
lights_add((Light){.at = lamp, .reach = 300, .color = color_hex(0xFFC070), .size = 12});
lights_add((Light){.at = hand, .reach = 600, .angle = facing, .spread = .9f, .glow = .1f}); // a torch, with some dust in the air
lights_end();
camera_end();
```

![A museum at night: a guard with a torch, the red light of an alarm, and the shadow of what is on show](museum.png)

`size` is how big what gives light is: the bigger, the softer the shadows. What shines on its own, such as fire or a sign, is drawn after `lights_end()`. [`museum`](../examples/museum) uses all of it.

What is seen from a place, with walls in the way, is also in [`rules/sight.h`](../src/rules/sight.h), without drawing anything: it is good to know what a guard sees, or to show it.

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

**The way to a place** ([`rules/paths.h`](../src/rules/paths.h)) is measured once, and then it is good for as many enemies as there are:

```c
paths_measure(&paths, &map, hero_column, hero_row); // when the hero changes tile
paths_next(&paths, &column, &row);                  // for each enemy: which tile comes next
tiles_sees(&map, enemy.x, enemy.y, hero.x, hero.y); // is there no wall between them?
```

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

static const float TIMES[] = {.05f, .05f, .25f};  // a blow: quick, and its end is held
static const Animation BLOW = {.row = 1, .count = 3, .once = true, .lasts = TIMES};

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

`particles_draw()` goes before whoever has to be seen, so that smoke does not hide them, and `particles_draw_above()`, after: it draws the ones that are `.above`, such as the sparks of a blow. [`sparks`](../examples/sparks) has twenty effects, from a hit to rain, with how long each part lasts.

## Interfaces

[`draw/widgets.h`](../src/draw/widgets.h)

Say once how the interface of your game looks, and all of its pieces are dressed with it:

```c
ui_style = ui_style_from(panel, letters, accent, focus); // in start(): four colours, and the rest are mixed from them
ui_style.radius = 18;

ui_panel(area);
if (ui_press(1, place, "Play", true)) { ... }           // the main button; the others, with false
ui_switch(2, row, "Music", &music);
ui_slider(3, row, "Volume", &volume, 0, 10);
ui_field(4, row, "Name", name, sizeof name, false);      // to write in it; true when they press Enter
ui_bar(area, life / 100, &late_life, COLOR_ORANGE);     // what has been lost stays for a moment, so that the blow is seen
ui_tip(near, "What this is for");
if (ui_options(40, area)) { ... }                       // the whole screen of options: volumes, full screen, less motion, language, controls
```

They work with the mouse, the arrows, a gamepad and a finger. For any other button, `ui_area()` says how it is and you draw it: that is how the six first screens of [`menus`](../examples/menus) are made, and there is [a page about them](../skills/game-ui/references/menus.md). There are also three that do not follow the style: `ui_button()`, `ui_text_button()` and `ui_pixel_button()`, the one for pixel art, in [`draw/ui.h`](../src/draw/ui.h).

The number of each one is its own, and is not repeated on the same screen. What comes out over something else needs `ui_block(true)` before what is under it, and `ui_block(false)` after.

## Movement

[`draw/motion.h`](../src/draw/motion.h), [`draw/transition.h`](../src/draw/transition.h)

```c
float shown = motion(EASE_OUT, since_open, .1f, .25f);  // from 0 to 1: it waits .1 s, and takes .25
come_begin(COME_UP, area, shown);                       // what is drawn until come_end() comes in all together
draw_my_panel(area);
come_end();

transition_start(TRANSITION_IRIS, hero_at, COLOR_INK, go_to_the_map); // from one screen to another
transition_draw();                                      // the last line of every picture

points_text = count_to(&shown_points, points, input.dt); // a number that runs
x = follow(x, goal, 8, input.dt);                       // goes after something, softly
```

`Spring` is for what changes its mind while it moves, such as a card under the mouse. With `settings.calm`, `come_begin()`, `count_to()` and the transitions stop moving on their own; what you move with `motion()`, `follow()` or a `Spring`, you have to stop.

Transitions take tones of the colour that they are given. For others, or to make them last less, such as in a door that is crossed a hundred times, there is `transition_style`. And if whoever plays is in another place when it opens, `transition_opens_at()`, inside of the function that changes the screen.

## Input

What the player is doing now is in `input`: `input.mouse`, `input.click`, `input.ok`, `input.back`, `input.step_x`... For moving a character, `input_move()`, in [`base/window.h`](../src/base/window.h), gives a direction from the arrows, WASD, a finger or any gamepad. `input.ok_down` says if the button is still held. For several people on the same computer, `input_stick()` gives that of each one.

### Controls that can be changed

If there is more to do than moving and one button, say what it is, with the usual key and button of each thing. It is in [`base/controls.h`](../src/base/controls.h), and `caves` and `interface` use it:

```c
enum { JUMP, RUN };

static const Control CONTROLS[] = {
    {"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH},
    {"run", SDL_SCANCODE_LSHIFT, CONTROL_TRIGGER_RIGHT, .holds = true},
};
```

They go in `.controls` and `.control_count` of your `Game`, and then you ask for what is done, and not for which key it was:

```c
if (control_pressed(JUMP)) { ... }
float speed = control_down(RUN) ? 520 : 330;
```

With that, whoever plays can change every key and every button: `ui_options()` has the screen for it, which is also apart, in `ui_controls()`. No key is lost, because if another one had it, they change places. What `.holds` can be only pressed once, for whoever cannot hold a button for long. The name of each one is a text of `assets/lang`, such as `jump = Jump`, and `{jump}` in any text draws the button that it has now. The arrows always move.

![The screen where the controls are changed: a row for each thing, with its key and its button, and how much the gamepad shakes](controls.webp)

`input_rumble(0, .8f, .3f, .2f)`, in [`base/window.h`](../src/base/window.h), shakes the gamepad as in a blow, as much as the player has chosen.

### Buttons, drawn

To say which buttons are used, do not write them: draw them, with [`draw/prompts.h`](../src/draw/prompts.h).

```c
prompt_text(FONT_REGULAR, 26, 640, 640, ALIGN_CENTER, COLOR_WHITE, "{move}   {ok}   {x|E}");
```

![The same buttons with a keyboard, with gamepads of Xbox, PlayStation, Nintendo and any other, and with fingers](prompts.webp)

They change on their own to those of whatever was pressed last. A stick says which one it is, and moves as it has to be moved, or is pushed in.

| | |
|---|---|
| `{move}` `{across}` `{up}` `{down}` | the left stick, or the arrows |
| `{aim}` | the right stick, which is `input_look()`, or the mouse |
| `{l3}` `{r3}` | to push a stick in |
| `{ok}` `{back}` `{x}` `{y}` | the four buttons |
| `{l}` `{r}` `{lt}` `{rt}` | the upper ones, and the triggers |
| `{pad}` `{pause}` `{click}` | the cross, the one in the middle, and the mouse |

After a bar goes the key, for those that depend on the game. They can also be put in the texts of `assets/lang`. A game can draw its own, with `prompts_own`: see [how to make a set of icons](../skills/game-ui/references/icons.md).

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

In a world, each thing is heard where it is, on its side and less the farther it is:

```c
sound_ears(hero.x, hero.y, 1100);                      // in every picture: from where it is heard, and how far
sound_play_at(S_HIT, slime.x, slime.y, .8f, 1);
sound_stay(S_FIRE, i, fire[i].x, fire[i].y, .5f, 1);   // it lasts while it is called in every picture
```

`sound_stay()` is for engines, fires and alarms. Any recording is good: its end is joined with its beginning. Whoever only hears with one ear has an option to hear the same with both, which is already in `ui_options()`.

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

### Saved games

[`base/save.h`](../src/base/save.h). What has to be kept is said once, in a list, and it is good for saving and for reading:

```c
static const SaveField KEPT[] = {SAVE_WHOLE("coins", &coins, 0, 9999), SAVE_NUMBER("hero.x", &hero.x, 0, 9000),
    SAVE_FLAGS("doors", doors), SAVE_TEXT("name", name)};

if (!save_write(1, "Cave 3, 24 coins", KEPT, SDL_arraysize(KEPT))) { ... } // the disk is full: say so
save_read(1, KEPT, SDL_arraysize(KEPT));
```

There are 16 places, and [`ui_saves()`](../src/draw/widgets.h) is the whole screen to choose one, with what each one says, when it was, and a button to erase it. `interface` uses it.

![The screen of the saved games: one with its date, which is going to be erased, and two empty places](saves.webp)

- **It does not get lost.** The one before is always kept as a copy, and the new one takes its place only when it is whole and on the disk. If the power goes off, the disk is full or somebody has the file open, `save_write()` says so, and there is still a good one. It takes a millisecond or two, so save at a door, and not in each picture.
- **It lasts from one version to the next.** It is a text with names: what is new in the game stays as it was, and what is not there any more is left out. So put everything at its start before reading, or the second place has things of the first.
- **It is not believed:** what is read never goes out of the limits of the list.
- In a test nothing is written: the saved games are only in memory, and yours are not touched. Their clock is not that of the computer either, but one that begins on 1 January 2027, so that the same steps give the same.

They go next to the program on Windows or, if nothing can be written there, in the folder of the player; on Linux, in `~/.local/share/ID/`, and on a Mac, in `~/Library/Application Support/ID/`. For any other file, `player_file_write()`.

### Languages

Texts are in `assets/lang`, a file for each language: `en.txt`, `es.txt`, `fr.txt`, `ja.txt`, `zh-TW.txt`... with a line for each text, such as `play = Play`; `text_get("play")` gives it in the language of the player. What is missing stays in English, and `\n` ends a line. To have one more, it is enough with its file: there are 35, which are in [`base/settings.h`](../src/base/settings.h).

The screens of the engine, such as the options, already speak seventeen: English, Spanish, Catalan, Galician, French, German, Italian, Portuguese, Polish, Russian, Japanese, Chinese, Korean, Arabic, Hebrew, Hindi and Thai. Somebody who speaks them should read them before you give a game to people. To say something in another way, its key goes in the same file: `own.options = Settings`. They are in [`base/own_texts.h`](../src/base/own_texts.h).

![The options and the controls in English, German, Russian, Japanese and Chinese](languages.webp)

**Letters that your typefaces do not have** come from those of the computer of whoever plays, also in what they write. If you want them to be yours, put a typeface that has them. Without spaces, as in Japanese, lines are cut where they can be.

**Arabic, Hebrew, Hindi, Thai** and the others whose letters join, pile up or go from right to left need nothing of you: `text_draw()` knows it. `text_block()` with `ALIGN_LEFT` starts from the right if the text does, and `text_from_right()` says it, in case you want to turn a screen over: the menus of the engine are not turned. In Thai, which has no spaces between words, put the invisible `U+200B` where a line can be cut.

![The same greeting in Arabic, Hebrew, Hindi and Thai, with numbers and names in the middle](alphabets.png)

## Playing with others

[`online/online.h`](../modules/online/online.h), which is a module: only the games that ask for it have it.

```cmake
engine_game(game ASSETS assets SOURCES main.c MODULES online)
```

One of the players is the host, and the others connect to them. No server is needed, and the engine does not bring or use any.

```c
online = online_new(&(OnlineSetup){.game = "dev.example.mygame", .version = "0.1.0", .name = my_name, .most = 4});
online_host(online, "My room", true);            // one of them
online_join(online, "192.168.1.20");             // the others; online_look() finds those of the same network on its own

online_update(online, input.dt);                 // in every picture
online_send(online, ONLINE_ALL, &move, sizeof move, true); // true: it arrives always and in order
while ((size = online_receive(online, &from, &move, sizeof move)) > 0) { ... }
```

- [`online/smooth.h`](../modules/online/smooth.h) draws the others smoothly, though what they send comes late and with gaps.
- [`online/together.h`](../modules/online/together.h) is for when everything has to be the same for all, such as a fight: only what is pressed is sent.

**From another house**, the router of the host has to let them in, or there has to be a server that introduces them. It is a small program, [`meet`](../modules/online/server/meet.c), which whoever makes the game puts where they want, or not at all. It also gives codes for friends, a list of open rooms and quick matches: see [how to have one](../skills/online/references/server.md).

**What is sent goes encrypted.** Each connection makes new keys with [Monocypher](https://monocypher.org), and nobody else can read the messages, change them or send them again, not even the server that passes them on. The names of the rooms and their codes are not hidden.

**What it does not do:** it does not prove who is at the other side, so somebody who controls the network, or a server that lies, could put themselves in the middle at the start. Do not use it for passwords or money. If the host leaves, the room is over. When two of them play directly, each one can know the address of the other; with `hides`, all goes through the server. It has been tried between several games in one computer, losing up to 30 % of what is sent, but not yet between houses with all kinds of routers.

[`tag`](../examples/tag) is a whole game for eight, in one file. To try it alone, open it twice, with `--another yes`.

## Phones as gamepads

[`phones/phones.h`](../modules/phones/phones.h), another module that a game has only if it asks for it, with `MODULES phones`. It is for playing together in front of a television, when there are not enough gamepads.

```c
phones = phones_new(&(PhonesSetup){.title = "My game", .most = 8}); // from here on, whoever has its address comes in
phones_draw_code(phones, (Rect){480, 170, 320, 320}); // for their cameras
text_draw(..., phones_address(phones));          // and for those who write it: http://192.168.1.20:27480/K7MPQ

phones_update(phones, input.dt);                 // in every picture
const Phone *who = phones_player(phones, 0);     // who->here, who->name, who->stick, who->pressed[0], who->chosen, who->wrote
phones_show(phones, 0, &(PhoneScreen){.stick = true, .buttons = {"Jump"}}); // what is seen on their phone now
phones_buzz(phones, 0, 80);
```

Nothing is installed, and there is no server of anybody: the game itself gives the page. A phone can show a stick and buttons, things to choose from, a place to write in, or only a sentence. If it sleeps, it comes back to its place. In a quiz, give each `question` another number: an answer that comes late is then not for the next one.

**The phones have to be on the same network** as the computer, and Windows asks once if the game can use it. Only whoever has the address gets in, but what is said is not encrypted: do not ask for anything secret. A phone cannot be tilted to play, nor kept awake, because browsers only let pages with a certificate do that. It has been tried with a browser of the size of a phone, and not yet with real ones.

[`floe`](../examples/floe) is a whole game made like this. Without a phone, open its address in several tabs, each with something else at its end: `#1`, `#2`... With the same address, they are the same player.

## Physics

[`physics/physics.h`](../modules/physics/physics.h), another module, with `MODULES physics` and [Box2D](https://box2d.org) inside. It is for when the fun is in how things fall, roll and pile up. For a hero that runs and jumps, the [maps](#worlds) are easier and answer better.

```c
world = physics_new((Vec2){0, 1200});
physics_add_map(world, &map, .6f);               // what is solid in a map, all in one piece: nothing trips on its joins
box = physics_add(world, &(PhysicsSetup){.at = {300, 100}, .size = {64, 64}});
ball = physics_add(world, &(PhysicsSetup){.at = {400, 100}, .radius = 20, .weight = 2, .bounce = .4f});

physics_update(world, input.dt);                 // in every picture
Vec2 at = physics_at(world, box);                // its middle, and physics_angle(), how it is turned: draw it there
```

![A red van that carries a piano and a wardrobe, stuck on the fridge that has just fallen](moving.png)

- **Joins:** hinges, wheels with springs and a motor, ropes, rods, and glue that breaks if it is pulled too hard.
- **Things to do:** push, pull, blow up, and hold something with the mouse, with its weight.
- **What has happened** comes in `physics_events()`: who has touched whom, and how strong each blow was, for sounds and damage.
- **The same steps always end the same**, to the last bit, on Windows, on Linux and on a Mac. So it can be tested, and played online with `together.h`.
- With 60 things, it takes a hundredth of what a picture lasts.

[`moving`](../examples/moving) is a whole game: all the furniture is piled up on a van, and then somebody has to drive it.

## 3D

[`space/space.h`](../modules/space/space.h), another module, with `MODULES space`. What it draws is an image, as that of a layer: under it goes any sky, and over it the same menus, texts and effects as in any other game.

```c
tree = mesh_cone(.8f, 1.6f, 7);                  // in start(): shapes are made only once

space_begin(&view, &light, view_area.w, view_area.h);
space_draw(tree, (SpacePlace){.at = {2, 0, -1}}, (SpaceLook){.color = COLOR_GREEN});
image_draw(space_end(), view_area);
```

![Somebody rows at sunset among buoys, in front of an island with a lighthouse](bay.png)

- **Shapes:** boxes, balls, columns, cones, a line that is turned around, a drawing with some height, hills from a function of yours, and any model in `.obj`, with its colours.
- **Light:** a sun with its shadows, the sky, what comes back from the ground, up to eight lamps, what shines on its own, and fog.
- **The mouse:** `space_towards()` says where it points, `space_on_ground()` where that gets to the ground, and `space_seen()`, the other way round, where to write a name over somebody.
- **It is for small worlds, of few faces.** There are no animated people, nor physics in 3D. Lamps give no shadow. It needs a graphics card, though a small one: without any, `bay` stays at 32 pictures per second on an i7-12700K.
- Without any image, only with colours and light, it already looks like something: that is what [the skill](../skills/scenes-3d/SKILL.md) is about.

[`bay`](../examples/bay) is a whole game: all of it is made with code, except for the gulls.

## Files

What is in `assets/` is closed in a single file, `data.pak`, when the game is built. It keeps out who is only curious, not who takes the program apart. What has to stay readable, such as a licence, goes in `assets/open/`.

## While you make it

```sh
./build/game/game.exe --live assets
```

Opened like this, the game reads its files from that folder, and **what you save is seen at once**, without closing it nor building again: drawings, texts, sounds and songs. If what is saved is not good, or is empty for a moment, what there was goes on.

What the engine cannot change on its own, such as a map, is told to the game in `on_change`, of its `Game`:

```c
static void on_change(const char *name) {
    if (!SDL_strcmp(name, "maps/cave.txt") && tile_map_load(&drawn, name, 48)) { // if it is not good, drawn stays as it was
        begin(); // a new game, which starts with tiles_copy(&map, &drawn)
    }
}
```

Two maps, then: `drawn`, as it is in the file, and `map`, where the coins are taken. An editor leaves the file empty for a moment while it saves it, and somebody may be playing.

What is changed in the code does need building. When you give the game to somebody, its files go closed inside `data.pak` as always, and this is not used.

## Testing

Any game understands these, and does not open a window for the first four:

| Option | What it does |
|---|---|
| `--shot seen.png` | saves what is seen |
| `--sound heard.wav` | saves what is heard from the start until that second, and nothing else: with `--at 2`, two seconds |
| `--at 3` | at which second |
| `--keys "0.5:right,1:ok"` | plays: `ok`, `let_go`, `back`, `pause`, `left`, `right`, `up`, `down`, `click=640=360`, `move=X=Y`, `grab=X=Y` until `let_go`, `stick0=X=Y`, `type=Ana`, `erase`, `language=es`, `setting=calm=1`, and `control=jump` until `drop=jump` |
| `--size 1920x1080` | another size |
| `--safe 0,90,0,60` | as if that many pixels could not be used at the left, the top, the right and the bottom |
| `--live assets` | reads its files from that folder, and changes them while it is open |
| `--another yes` | opens the game though it is already open, to play online with yourself |
| `--door hidden` | another program gives the orders: see [agents](agents.md) |
| `--bench 5` | measures the pictures per second and writes `bench.txt`, without opening a window |
| `--shown yes` | with `--bench`, opens it, to count the screen too |

What a game shows with [`run/door.h`](../src/run/door.h) can be read and changed from outside while it is tested: where the hero is, how many lives there are, or an action such as going to another level.

Time goes by in steps of a sixtieth of a second and chance is always the same, so the same command gives the same picture in the same computer, whether the sound is also asked for or not. What is saved and what is heard are worked out in the same steps. Rules that are kept apart from the drawing, with the chance of [`rules/chance.h`](../src/rules/chance.h), can be tested on their own.

`python tools/review.py path/of/the/game.exe` looks at its first screen, and says which texts are cut, are one over another or cannot be read. Agents are told on their own, with each picture.

`doxygen` makes a web page of the code, in `build/docs/html`.

## Giving it to people

```sh
python engine/tools/package.py mygame
```

It builds the game, and leaves in `mygame/dist` a `.zip` on Windows, a `.tar.gz` on Linux, or a `.zip` with its `.app` on a Mac, with only what is needed to play and the notices that the licences ask for. Then it opens it in a clean folder, as whoever downloads it will, and looks at whether something is seen. It also checks that it does not need anything that is only in your computer, and that no folder of yours goes inside.

The name comes from `.name` in your `Game`, and the version, from `project(mygame VERSION 1.0.0)`. Before the first one, change `.id`: on Linux, the saved games are in a folder with that name.

**For the three systems at once**, `--github` writes the instructions for GitHub, without touching them if you have changed them: each time that you tag a version, it builds it on Windows, on a Mac and on an old Ubuntu, so that it opens in nearly all of them, and leaves all of it in a release that only you see until you publish it. So you do not need to have the three.

- On [itch.io](https://itch.io/docs/butler/pushing), each file goes in its own channel, `windows`, `linux` and `mac`.
- Windows says that it does not know who has made a program that is not signed. It is so with nearly all small games: "More info", and "Run anyway". Signing costs money. A Mac says the same, and then it is opened from its settings, in Privacy and Security.

### On a phone

```sh
python engine/tools/package.py mygame --android
python engine/tools/package.py mygame --phone      # it also installs it and opens it in the phone that is plugged in
python engine/tools/package.py mygame --iphone     # for iPhone and iPad, only on a Mac
```

It is the same game: the finger already moves, and there is a place for each button, so `input_move()` and `input.ok` are enough: a stick comes out under the left thumb, and touching on the right is the button. If it is played by touching or dragging things, say `touch_plays = TOUCH_NOTHING`. The first command leaves an `.apk` in `mygame/dist`, for Android 8 or later with Vulkan, and for the processors of phones and of emulators. It is made with the tools of [Android Studio](https://developer.android.com/studio), which has to be installed with its NDK, and without Gradle, so nothing else is downloaded.

![Caves on a phone, with the drawings of the fingers](phone.webp)

- A game is held lying down, unless its `.gfx.tall` is `true`: then it is also played standing up. What is read goes in `safe_area`, where neither the camera nor the round corners get in the way.
- `prompt_text()` draws fingers until something else is used, such as a gamepad.
- A phone closes what is not in front, without saying anything: save after each thing, and not when leaving.
- Android tells versions apart by a number that only goes up. It comes from yours, 10203 for 1.2.3, so the second and the third go up to 99; if you need another one, `--code`.
- The `.apk` goes signed with a key that is only for trying. To give it to people, make yours once with `keytool`, never lose it, and say it with `--key mine.keystore`, with its password in `ANDROID_KEY_PASSWORD`: a new version with another key is not taken as the same game. Google Play asks for another format, `.aab`, which is not made for now.

**On an iPhone**, the game is made on a Mac with Xcode, and it leaves an `.ipa` for iOS 15 or later. Apple only lets it be installed once it is signed, and for that each one needs an account of theirs: the `.ipa` comes without a signature, so that you put yours. It has been seen in a simulator, and not on a real one yet.

![The same game on an iPhone, away from the hole of its camera](iphone.webp)

## What it needs

**To play:** Windows 10 or later, with a card that has Direct3D 12 (Intel, from 2013) or Vulkan; or Linux with Vulkan, also the one that works without a graphics card (`lavapipe`); or a Mac with macOS 11 or later.

**To build, on Windows.** In PowerShell, once:

```powershell
winget install MSYS2.MSYS2
winget install Microsoft.WindowsSDK.10.0.26100
```

[MSYS2](https://www.msys2.org) brings the compiler, and the Windows SDK, `fxc`, the compiler of shaders. Then open **MSYS2 UCRT64** from the start menu, and from now on work there:

```sh
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-python
```

Its folders are written like this: `E:\games` is `/e/games`.

**To build, on Linux.** GCC, CMake, Ninja, Python 3 and [what SDL asks for](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies). On Arch:

```sh
sudo pacman -S --needed base-devel git cmake ninja python glslang vulkan-icd-loader wayland wayland-protocols libxkbcommon libx11 libxext libxrandr libxcursor libxfixes libxi libxss libxtst alsa-lib libpulse
```

On Ubuntu and Debian:

```sh
sudo apt install build-essential git cmake python3 ninja-build glslang-tools mesa-vulkan-drivers libasound2-dev libpulse-dev libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libegl-dev libdrm-dev libgbm-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev
```

The compiler of shaders for Vulkan, `glslang`, is only needed to change them.

**To build, on a Mac.** The tools of Apple, with `xcode-select --install`, and `brew install cmake ninja python`. The preset is `mac`.
