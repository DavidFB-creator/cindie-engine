---
name: clean-code
description: Keeps the code of a game made with C-Indie Engine easy to read, to change and to trust - nothing written twice, functions that do one thing, names that explain themselves, rules apart from drawing. Use it when a file passes 400 lines, when changing something breaks another thing, before adding a second enemy, card or level that is like the first, when cleaning up, or before giving a game to somebody else.
license: MIT
---

# Code that can be changed

A game is changed a hundred times. What is easy to change gets better; what is not, is left as it was.

## Nothing twice

Before writing something, **look for it**: in the game, and in the engine with `read_docs`. The third time that something is written the same, it was already late.

| If you see | Do |
|---|---|
| two enemies with the same code and other numbers | one struct with the numbers, and a table: `static const Kind KINDS[] = {{...}, {...}};` |
| `if (kind == A) ... else if (kind == B)...` in five places | the same: what changes from one to another goes in the table |
| the same four lines to draw something | a function that draws it around 0, 0 |
| the same number in two places | a `#define` with its unit |
| the same fact kept twice, such as `points` and `level` that comes out of the points | keep one, and work out the other |
| a text on the screen, in the code | `assets/lang`, and `text_get()` |
| something that the engine already does | take yours away |

The one that comes back the most is **the steps of an enemy**. An agent that made a game with three of them wrote three times "warn, attack, get tired, chase again", each with other seconds, and then one change was three. Write the steps once, and put in the table of each enemy its seconds, its speed, and the function of what only that one does.

`build` tells you where the same code is written again, also with other names and other numbers. You can ask whenever you want:

```sh
python skills/clean-code/scripts/repeats.py path/of/the/game
```

It does not see two functions that do the same in a different way: for those, look for the name of what they do before writing one more.

But two things that are the same **by chance** are not the same: if tomorrow one can change without the other, leave them apart. Say so there, in a comment that begins with `// apart:` and says why, and `build` will not tell you again.

## How it is put together

- **What happens, apart from how it is seen.** `step()` changes, `draw()` only looks. Then the rules can be played by a bot, and a picture never changes the game.
- One function, one thing. If its comment needs an "and", they are two. More than 40 lines is a sign.
- Get out early: `if (!foe->here) { continue; }`, and the rest without another level of braces.
- Each thing knows only what it needs: give it the `Foe`, and not look for it in a global.
- `begin()` puts **everything** at its start. The bugs that only happen in the second game are born there.
- Many equal things go in a fixed array. When it is full, nothing breaks: the new one waits, or the oldest one goes.

## One file, or several

Up to 400 lines, one `main.c`. Over that, split it by **subject**, and not by kind of thing: `cards.c` has the cards, all of them, with their rules and their drawing; not `structs.c`, `draw.c` and `utils.c`. All that is in `src/` is built.

- Each `.c` has its `.h`, with only what others need, and a comment for each function. The rest is `static`.
- They go one way: `main` uses `cards`, and `cards` does not know that `main` exists.
- If two files need each other, they are one, or there is a third one missing.

## Names and comments

- The name says **what it is**, and not how it is made: `since_floor`, and not `timer2`. With whole words.
- What is true or false is read as a question: `on_floor`, `can_shoot`.
- Comments say **why**. `// so that nobody chooses by mistake` is good; `// adds one to i` is noise.
- Take out what is not used. Git remembers it.

## Cleaning up without breaking it

1. First, a test of what already works: `save_test` for two or three moments. If there is chance, with its seed.
2. One change at a time. `build`, `run_tests`, and the next one.
3. The same picture before and after: `--shot` in both, and compare them. If it was only to clean, **not a pixel changes**.
4. Do not clean and add something new at the same time.

## Before giving it to somebody

- [ ] It builds without a single warning, and `repeats.py` finds nothing.
- [ ] No function that nobody calls, no image nor sound that is not used.
- [ ] Somebody new finds where to change how high it jumps in less than a minute.
- [ ] There is a file, `AGENTS.md`, that says what the game is and what has been decided.
- [ ] `assets/open/CREDITS.md` says where each thing that is not yours comes from.
