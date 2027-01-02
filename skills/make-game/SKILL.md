---
name: make-game
description: Makes a whole game with C-Indie Engine, from an idea to something that can be given to people. Use it when somebody asks for a game, a prototype or a game jam entry, or wants to go on with one. It says what to do first, which other skill goes with each part, and when it is done.
license: MIT
---

# Make a game with C-Indie Engine

You can build it, play it, look at it and listen to it yourself. So the person does not find the bugs: you do. They say whether it is fun.

## The way

1. **Plan it.** Use `plan-game`: three ideas, the biggest doubt tried with a toy, and `PLAN.md`, one page with what has to be true at the end, which `new_game` leaves in the folder with its gaps. Ask one question at most, and only if the answer changes the game.
   While you write it, read `genres`, and its page: the loop, the first numbers, how it grows, and what goes wrong nearly always.
2. **Start from something that works.** `new_game`, with `smooth` or `pixel` letters, then `build` and `start`. The engine has to be beside it, with its submodules; the tool says what to do if it is not.
3. **Read before writing.** `read_docs` with `guide`, and then **how one that works like yours is made**: `ghost` (one screen), `platforms` (a map, a hero, a camera), `neon` (from above, with hordes), `cards` (by turns), `tag` (online), `floe` (with phones), `menus` (six first screens), `museum` (lights and shadows), `moving` (physics), `bay` (3D), `siesta` (a whole tower defense, with its rules apart and bots that check them), `sparks` (twenty effects) or `interface` (bars, a bag, options). They are in `examples`. They come without their colours and drawings, because those are theirs: what you take is how it is put together. Do not guess the name of a function: ask `read_docs` for it, and if it does not exist it says which one does.
4. **The toy first,** which is the one of the plan. Only the thing that is done over and over, with squares for drawings. Play it. If moving a square is not nice yet, drawings will not save it.
5. **Then a game around it:** how it starts, how it gets harder, how it is won or lost, and how to play again without waiting.
6. **Then how it looks, sounds and feels.** Not before, and with a style of its own: `art-direction`.
7. **Show it**, if there is somebody at the computer who wants to see it, with `start` and `shown: true`; do not open a window without asking, and `stop` it when they finish. If not, leave a picture and how to open it. Say in one line what you want to know: "is the jump too high?" is better than "do you like it?".

Do 4 to 6 in small steps, and after each one: `build`, `play`, look at the picture. Never write for an hour and then build.

## Which skill for what

| For | Use |
|---|---|
| choosing the idea, and a plan of one page | `plan-game` |
| the loop and the first numbers of its kind of game | `genres` |
| how it looks: colours, shapes, light | `art-direction` |
| drawings in pixels | `pixel-art` |
| blows, runs and landings that are understood | `animation` |
| menus, points, options, transitions, and any screen | `game-ui` |
| what it says: names, dialogues, errors, languages | `writing` |
| maps and jumps | `level-design` |
| levels by chance | `random-levels` |
| what acts against the player, and bosses | `enemies` |
| a world bigger than the screen | `camera` |
| that it is understood, and how hard it is | `tutorial-and-difficulty` |
| it works, but it is dull to touch | `game-feel` |
| which button does what, sticks, fingers, several people | `controls` |
| blows, smoke, fire, magic, danger that is seen coming | `visual-effects` |
| effects and music | `sound` |
| playing with others, from another computer | `online` |
| what falls, piles up, rolls or breaks on its own | `physics` |
| coins that are spent, shops, prices, recipes | `economy` |
| it has depth: 3D | `scenes-3d` |
| that more people can play: flashes, colours, hands | `accessibility` |
| finding what is wrong, bots, tests | `playtest` |
| it grows, or something is written twice | `clean-code` |
| going on another day: what is kept, and when | `saving` |
| it goes in jerks, or there are going to be hundreds of things | `performance` |
| changing a game that already works | `change-game` |
| the last days: what to cut, and the last look | `finish-game` |
| giving it to people, or selling it | `releasing` |

Do not read all of them: the one of what you are doing now. In nearly every game, before the first one is shown: `enemies` or `level-design`, `tutorial-and-difficulty`, and the list at the end of `accessibility`.

## How the code is put together

Start with one `main.c`. Up to 400 lines, one file is easier to follow than five.

```c
/** @brief What the game is doing. */
typedef enum { ON_TITLE, ON_PLAY, ON_OVER } Stage;

static void begin(void); // a new game: puts everything at its start, so that "again" is only calling it
static void step(float dt); // what happens: no drawing
static void draw(void); // how it looks: changes nothing

static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f); // after a pause, nobody jumps through a wall
    if (stage == ON_PLAY) {
        step(dt);
    }
    draw();
}
```

- To move, `input_move()`: it is the arrows, WASD, a finger and any gamepad. `input.ok` is jump, shoot or accept with all of them. With only those two, the game can already be played with anything.
- If there is more to do, such as jump and also run, do not look at keys: put each thing in `Game.controls`, as `caves` does, and ask with `control_pressed(JUMP)` and `control_down(RUN)`. The player can then change them all, and `{jump}` in a text draws the right button.
- If it lasts more than a quarter of an hour, it is saved on its own: see `saving`.
- A blow, a landing or an explosion can also be felt: `input_rumble(0, .8f, .3f, .2f)`. Little and short, or it tires.
- Everything that moves is multiplied by `dt`. What gets closer to something, such as a speed, uses `SDL_min(dt * 14, 1)`.
- Many equal things go in a fixed array with a `here`, not in memory that you ask for and forget.
- Chance that matters for the rules comes from `rules/chance.h`, with a seed. In a test (`game_testing`) it starts from a `test_seed` that is always the same, and that is shown with `door_whole("test_seed", &test_seed)`, so that a bot can try others.
- Keep what is tuned at the top, with a name and a unit: `#define RUN 330.f`. You will change it twenty times.
- Show what matters with `door.h` from the first day: where the hero is, points, lives, and an action to go to each part. Without it, you are playing blind.
- With `settings.calm`, nothing flashes or shakes, and the scenery is still. **The rules are the same:** enemies and platforms go on moving, or it would be another game.
- If there are `Game.controls` and the game also uses `input.ok`, put that one in them too, with its button, `SDL_GAMEPAD_BUTTON_SOUTH`. If not, the button that is drawn for the fingers does the first one of the list.
- Texts go in `assets/lang`, in the three languages, and the code uses `text_get()`.

## Before saying that it is done

Four times over it, each one looking for one thing only, and with what it is checked with:

1. **Is it all there?** `build`: no warnings, nothing repeated, no colours of an example, and all of **Done when** in `PLAN.md` with its number of `play`.
2. **Does it hold?** `play`, from the title to the end and back to the title, and another time losing on purpose. Pause at the worst moment, and start again twice. After losing, the button comes out after half a second, or nobody sees how it ended: `appear(since_end, .5f, .3f)`.
3. **Is it understood, and with anything?** Look at the pictures. The first ten seconds need no wall of text, with the buttons drawn by `prompt_text()`. `start` also with `size: "1000x700"` and `"2560x1080"`. Play it with the keys, with `use xbox`, and the menus with the mouse. Nothing covers the points nor the lives, and good and bad are told apart by shape.
4. **Is it alive?** `listen`: not silent, nor too loud. Never two seconds without having to decide something, and crossing the screen takes from 3 to 8 seconds. The first screen could not be that of another game.

Then `finish-game`, whose script does the last look for you, `save_test` for the most important thing, and `package` if it is for somebody. Uploading it is for whoever asked for the game.

| If you are about to say | It is not that yet |
|---|---|
| "it builds, so it works" | building says nothing about playing |
| "I tried it before the last change" | try it again: the number of `play` is of another code |
| "the bot wins, so it is fun" | it can be won. Whether it is fun, a person says |
| "I read the code and it is right" | look at it while it is played |
| "I could not get there" | `change` puts you there; if not, it is `[?]`, and you say so |

The headers, for what is not in the examples: `gfx` shapes and letters, `images`, `ui` buttons and `input`, `window` for `input_move()`, `text`, `settings`, `audio`, `screen` effects of the whole screen, `chance`, `door`, `engine`; and for worlds, `tiles`, `tile_set`, `camera`, `lights`, `sprite` and `particles`.

`SDL3/SDL_main.h` goes only in the file that has `main()`. In two of them, it does not link.
