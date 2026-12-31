---
name: make-game
description: Makes a whole 2D game with C-Indie Engine, from an idea to something that is fun to play. Use it when somebody asks for a game, a prototype or a big new part of a game that uses this engine, or when you do not know where to start with it. It says how to plan, build, play and show a game with the MCP tools, and which other skill to use for each part.
license: MIT
---

# Make a game with C-Indie Engine

You can build it, play it, look at it and listen to it yourself. So the person does not find the bugs: you do. They say whether it is fun.

## The way

1. **One sentence.** Write what the player does over and over, and why it is hard: "a ghost catches coins and runs away from bombs, that come faster and faster". If you cannot, the idea is not ready. Ask one question at most, and only if the answer changes the game.
2. **Start from something that works.** `new_game`, then `build` and `start`. The engine has to be beside it, with its submodules; the tool says what to do if it is not.
3. **Read before writing.** `read_docs` with `guide`, and then the headers that you need: `gfx`, `images`, `ui`, `audio`, `tiles`, `tile_set`, `camera`, `sprite`, `particles`, `door`. Do not guess the name of a function: search for it.
4. **The toy first.** Only the thing that is done over and over, with squares for drawings. Play it. If moving a square is not nice yet, drawings will not save it.
5. **Then a game around it:** how it starts, how it gets harder, how it is won or lost, and how to play again without waiting.
6. **Then how it looks, sounds and feels.** Not before.
7. **Show it** with `start` and `shown: true`, and say in one line what you want to know: "is the jump too high?" is better than "do you like it?".

Do 4 to 6 in small steps, and after each one: `build`, `play`, look at the picture. Never write for an hour and then build.

## Which skill for what

| For | Use |
|---|---|
| drawings, sheets, icons | `pixel-art` |
| maps, jumps, how hard it is | `level-design` |
| it works, but it is dull to touch | `game-feel` |
| effects and music | `sound` |
| finding what is wrong, bots, tests | `playtest` |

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

- Everything that moves is multiplied by `dt`. What gets closer to something, such as a speed, uses `SDL_min(dt * 14, 1)`.
- Many equal things go in a fixed array with a `here`, not in memory that you ask for and forget.
- Chance that matters for the rules comes from `rules/chance.h`, with a seed. In a test (`game_testing`), always the same seed.
- Keep what is tuned at the top, with a name and a unit: `#define RUN 330.f`. You will change it twenty times.
- Show what matters with `door.h` from the first day: where the hero is, points, lives, and an action to go to each part. Without it, you are playing blind.
- With `settings.calm`, nothing flashes, shakes or moves on its own.
- Texts go in `assets/lang`, in the three languages, and the code uses `text_get()`.

## Before saying that it is done

- [ ] You have played it from the start to the end, and lost on purpose.
- [ ] After losing, one press starts again.
- [ ] The first ten seconds explain it without a wall of text.
- [ ] It can be played with the keyboard and with a gamepad, and the menus also with the mouse.
- [ ] You have looked at it at 1280x720 and in another shape, such as `size: "1000x700"`.
- [ ] `listen` says that it is not silent, nor too loud.
- [ ] There is a test for the most important thing: see `playtest`.
- [ ] You say what you have not been able to check, such as a real gamepad.

Two whole games to read: `examples/ghost/main.c`, and `examples/caves/main.c`, which has a map, a camera and enemies.
