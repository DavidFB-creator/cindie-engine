---
name: performance
description: Finds why a game is slow or stutters by measuring each picture, and what to do. Use it when it goes in jerks, before adding hundreds of things or lights, and for old computers and phones. Not for a game that feels slow (game-feel).
license: MIT
---

# That it goes smoothly

Nobody guesses what is slow, not even who has written it. Measure, change **one** thing, and measure again. And if it is already quick enough at its worst moment, leave it: each trick makes the code harder to change.

## The order

1. **Go to the worst moment,** with the most enemies, sparks and lights at once. The title is always quick. With `change` or an action of `door_action()` you are there in a second; if there is none, make one: "do worst".
2. **`measure`.** It says apart how long the game takes **to think**, and how long **to be drawn**.
3. Look at the big one in the table below. If you do not see which part it is, **cut in halves**: take out half of what is drawn or done, measure, and go on with the half where the time was.
4. **One change.** `measure` at the same moment: it also says what came out the last time.
5. Nothing gained? **Take it out.** It is what happens most often, and a trick that does nothing is only more code.
6. The same picture before and after, if it was only to go quicker.
7. Stop when it fits. Write in `AGENTS.md` what came out, and where.

What comes out changes a bit each time, also with nothing changed. Measure three times; if the difference is smaller than that, there is none.

## How much there is

| | For each picture |
|---|---|
| 60 a second | 16.7 ms |
| 120 a second | 8.3 ms |
| the worst ones, for 60 | 11 ms, so that there is some left |
| a phone, for 60 | 10.8 ms: with more it gets hot, and then slower |
| what to ask for here | half of that, 8 ms: whoever plays may have a slower computer |

**Milliseconds, and not pictures a second.** From 900 to 450 a second only 1.1 ms are lost; from 60 to 56, the same.

To have an idea, without a graphics card the examples of this engine take from 3 to 11 ms where a good one takes half of one. It is the computer that is hurt the most by big glows and by effects of the whole screen. To draw 1920 x 1080 once, a card of 2016 takes 0.07 ms, and the one inside a laptop of 2015, a whole one: it can cover the screen five or six times, and no more.

## What is slow, and what to do

From what gives the most to what gives the least.

**It takes long to be drawn:**

| | |
|---|---|
| a glow or an outline on something big | they read the image 64 times for each pixel. On small things only, or drawn once on a layer |
| big images one over another, such as five skies | one. And nothing that is so transparent that it is not seen |
| several effects of the whole screen | each one costs the same with an empty screen. Keep one or two |
| many lights | only those that are seen, and that they do not reach far |

To be sure, `start` with `size: "640x360"` and with `"1920x1080"`, and `measure` in both. If it only takes long in the big one, it is this table.

**It takes long to think:**

| | |
|---|---|
| **what does not move is drawn again in each picture** | once, on a layer that is kept with `layer_keep()`. `siesta` went from 121 to 347 pictures a second with its village alone |
| thousands of vertices, in what `measure` says | the same. And what is out of `transform_seen()` is not drawn |
| all against all: 200 things are 19,900 pairs, and 1000, half a million | a grid: see below |
| what is far thinks as often as what is near | every 10 or 20 steps, each one in its turn: `if ((step + i) % 20 == 0)`. Only what is not noticed: never the one who is about to hit |
| finding the way, for each enemy | `paths_measure()` once from the hero, and all of them read it with `paths_next()` |
| memory that is asked for in each picture | fixed arrays |

**It goes well, and now and then it jerks.** It is another illness, and `measure` shows it in "the slowest of each hundred":

- something is loaded in the middle: `image_load()` and the like go in `start()`, or behind a transition;
- a hundred things are born in the same step: in several;
- a layer is kept again in each picture, because what it is kept for changes all the time.

**A grid,** for many that touch each other. Cells as wide as the widest one; each one only looks at its cell and at the eight around:

```c
#define CELL 48.f
static int first[ROWS][COLUMNS], next[MOST];            // the first one of each cell, and the one after each one
memset(first, -1, sizeof first);
for (int i = 0; i < count; i++) {
    int *cell = &first[row_of(foes[i].y)][column_of(foes[i].x)];  // y / CELL, kept within the grid
    next[i] = *cell;
    *cell = i;
}
// and to ask: for each one of the nine cells, for (int k = first[r][c]; k >= 0; k = next[k])
```

Under 100 things, all against all is good, and simpler.

## What others found

- *Factorio* went on drawing smoke that could not be seen any more. Without it, 15 % fewer particles. And its robots think every 20 steps when they fly, and every 60 when they wait.
- It also tried to do the electricity in several threads: 0.39 ms and not 0.5, with the computer thirty times busier. **They took it out.**
- A menu of *Democracy 4* went at 19 pictures a second on a laptop. Drawing first all the lines, then all the icons and then all the texts, 109. Here the engine joins what comes in a row with the same image: an image, a shape and another image are three.
- In *I Was a Teenage Exocolonist*, 1600 plants, each one with its light, were 6000 things to draw. In one sheet, and with the light painted, 6.

## What goes wrong nearly always

| | |
|---|---|
| it is measured with `debug`, or at the title | as it will be given, and at its worst moment |
| five changes at once | one is good, another one is bad, and both stay |
| it is quicker, and uglier | if somebody had chosen that glow, show them both |
| what comes out of an array that is used again still has its old wounds | put **all** of it at its start: `foes[i] = (Foe){.here = true, ...}` |
| the grid is as slow as before | everybody is in the same cell: smaller cells |
| what sleeps does not wake up | it stops thinking, and never stops counting its time |

`input.dt` is never over 0.05 s: on a computer that does not reach 20 pictures a second, the game goes slower, and nobody goes through a wall.

## Check it

- [ ] `measure` at the worst moment, three times: less than 8 ms here, and the slowest of each hundred, less than 11.
- [ ] The same after playing for ten minutes: if it grows, something is never taken away. Show how many there are with `door_whole()`.
- [ ] Many pictures in a row: `--bench 10` with `--keys`, which opens no window. With `--shown yes` it opens one, and the screen also counts: tell whoever is at the computer before.
- [ ] The same picture as before, if nothing else had to change.

On a phone, play for a quarter of an hour: if the end is slower than the start, it is too hot. Whether a jerk bothers, a person says.

From: [milliseconds](https://unity.com/how-to/best-practices-for-profiling-game-performance) and phones, by Unity; [cutting in halves](https://docs.godotengine.org/en/stable/tutorials/performance/general_optimization.html), by Godot; *Factorio*, [its smoke](https://factorio.com/blog/post/fff-281), [each card](https://factorio.com/blog/post/fff-264), and [its robots and its threads](https://factorio.com/blog/post/fff-421); [Democracy 4](https://www.positech.co.uk/cliffsblog/?p=5978); [Exocolonist](https://northwaygames.com/?p=5850); [grids](https://gameprogrammingpatterns.com/spatial-partition.html) and [using things again](https://gameprogrammingpatterns.com/object-pool.html), by Robert Nystrom. What is said of this engine has been measured. The rest of the numbers are ours, to start from.

Also: `visual-effects` for how many sparks are enough, `clean-code`, `releasing`.
