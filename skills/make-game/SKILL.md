---
name: make-game
description: Makes a whole game with C-Indie Engine, from an idea to something that is fun to play. Use it when somebody asks for a game, a prototype or a big new part of a game that uses this engine, or when you do not know where to start with it. It says how to plan, build, play and show a game with the MCP tools, and which other skill to use for each part.
license: MIT
---

# Make a game with C-Indie Engine

You can build it, play it, look at it and listen to it yourself. So the person does not find the bugs: you do. They say whether it is fun.

## The way

1. **Plan it.** Use `plan-game`: three ideas, the biggest doubt tried with a toy, and `PLAN.md`, one page with what has to be true at the end, which `new_game` leaves in the folder with its gaps. Ask one question at most, and only if the answer changes the game.
   While you write it, read `genres`, and its page: the loop, the first numbers, how it grows, and what goes wrong nearly always.
2. **Start from something that works.** `new_game`, with `smooth` or `pixel` letters, then `build` and `start`. The engine has to be beside it, with its submodules; the tool says what to do if it is not.
3. **Read before writing.** `read_docs` with `guide`, and then a whole game: the one that is most like yours: `ghost` (one screen), `platforms` (a map, a hero, a camera), `neon` (from above, with hordes), `cards` (by turns), `tag` (online), `floe` (with phones) `menus` (six first screens), `museum` (lights and shadows), `moving` (physics), `bay` (3D), `siesta` (a whole tower defense, with its rules apart and bots that check them) or `interface` (bars, a bag, options). They are in `examples`. Most of what you need is already there. Do not guess the name of a function: ask `read_docs` for it, and if it does not exist it says which one does.
4. **The toy first,** which is the one of the plan. Only the thing that is done over and over, with squares for drawings. Play it. If moving a square is not nice yet, drawings will not save it.
5. **Then a game around it:** how it starts, how it gets harder, how it is won or lost, and how to play again without waiting.
6. **Then how it looks, sounds and feels.** Not before, and with a style of its own: `art-direction`.
7. **Show it**, if there is somebody at the computer who wants to see it, with `start` and `shown: true`. If not, leave a picture and how to open it. Say in one line what you want to know: "is the jump too high?" is better than "do you like it?".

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
| levels by chance | `generation` |
| what acts against the player, and bosses | `enemies` |
| a world bigger than the screen | `camera` |
| that it is understood, and how hard it is | `teaching` |
| it works, but it is dull to touch | `game-feel` |
| effects and music | `sound` |
| playing with others, from another computer | `online` |
| what falls, piles up, rolls or breaks on its own | `physics` |
| coins that are spent, shops, prices, recipes | `economy` |
| it has depth: 3D | `space` |
| that more people can play: flashes, colours, hands | `accessibility` |
| finding what is wrong, bots, tests | `playtest` |
| it grows, or something is written twice | `clean-code` |
| giving it to people, or selling it | `releasing` |

Do not read all of them: the one of what you are doing now. In nearly every game, before the first one is shown: `enemies` or `level-design`, `teaching`, and the list at the end of `accessibility`.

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
- If it lasts more than a quarter of an hour, it is saved on its own with `save_write()`, and the first screen has `ui_saves()`. With a test: save, change everything, read.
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

- [ ] All of **Done when** in `PLAN.md` is marked, each thing with what you have seen, and `check_plan.py` says so.
- [ ] You have played it from the start to the end, and lost on purpose.
- [ ] After losing, one press starts again, but not at once: if jump is also `ok`, the button comes out after half a second, or nobody sees how it ended. `appear(since_end, .5f, .3f)`, with the seconds since the end.
- [ ] The first ten seconds explain it without a wall of text: the buttons are drawn with `prompt_text()`.
- [ ] It can be played with the keyboard and with a gamepad, and the menus also with the mouse.
- [ ] You have looked at it at 1280x720 and in other shapes, such as `size: "1000x700"` and `"2560x1080"`: see `game-ui`.
- [ ] Nothing behind hides the points or the lives, and what is good and what is bad are told apart at a glance.
- [ ] The first screen could not be the one of another game.
- [ ] It does not look like the examples: its place, its colours and its hero are its own.
- [ ] If it had to last a while, it is because there is a lot to do. Crossing the screen takes from 3 to 8 seconds, and not 30.
- [ ] There is always something to do: never more than two seconds without having to decide anything.
- [ ] `listen` says that it is not silent, nor too loud.
- [ ] There is a test for the most important thing: see `playtest`.
- [ ] If it is going to be given to somebody, `package` leaves the file and opens it in a clean folder. Uploading it is for whoever asked for the game.
- [ ] You say what you have not been able to check, such as a real gamepad.

The headers, for what is not in the examples: `gfx` shapes and letters, `images`, `ui` buttons and `input`, `window` for `input_move()`, `text`, `settings`, `audio`, `screen` effects of the whole screen, `chance`, `door`, `engine`; and for worlds, `tiles`, `tile_set`, `camera`, `lights`, `sprite` and `particles`.

`SDL3/SDL_main.h` goes only in the file that has `main()`. In two of them, it does not link.
