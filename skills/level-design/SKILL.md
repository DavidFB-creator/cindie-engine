---
name: level-design
description: Makes maps and levels that teach on their own, get harder little by little and can always be finished. A script says if a map can be finished and where one gets stuck. Use it when writing a map, or when a level is confusing, unfair or boring. Not for levels by chance (random-levels).
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# Maps and levels

A map is a text: each letter is a tile, each line a row. You can see it while you write it, so draw it and do not calculate it.

```
 P    ooo         ===
                       #### F
#########^^^###############
```

## The way

1. **Know the jump.** Everything is measured in jumps, so decide first how the hero moves, and do not change it after.
2. **One idea for each place, in four steps,** as in *Super Mario 3D Land*: alone and without danger; with danger; **turned round**, so that it has to be thought of in another way; and a last time, to show that they master it. Then rest. The third step is the one that is remembered, and the one that is always forgotten.
   Write a sentence for each challenge first, with what is wanted and the skill used to get it: "cross **by timing the jump with the platform**". If it only says what is wanted, the place is flat; if two are alike, one is left over.
3. Write the map. Then **check it**:

```sh
python scripts/check_map.py assets/maps/cave.txt --run 330 --jump 930 --gravity 2600 --tile 48 --body 27x39
```

It moves as the engine does, jumps from every place that can be reached, and says which coins, or the goal, nobody can get to, **and from where the goal cannot be reached any more**: a hole without a way out is worse than one that kills. Give it the numbers of your game. It jumps 90 % as high as can be done, and 85 % as far (`--margin`), because people do. It knows nothing about enemies or things that move, and it takes the speed to the sides as if it came at once.

4. **Play it**, with a bot or by hand: see `playtest`. That it can be done does not mean that it is nice.

## How far, how high

These are where to start, not laws.

A jump goes `jump² / (2 · gravity)` up, and `run · 2 · jump / gravity` across. With the numbers above, 3.5 tiles and 4.9. That is to land at the same height: 2 tiles higher, only 4.1 are left; lower, there are more.

| | Of the most that can be done |
|---|---|
| the first ones | half |
| the usual | 60 to 70 % |
| a hard one, with somewhere to try it first | 80 to 85 % |
| more than 90 % | never on the way to the goal; only for a prize |

## What makes it fair

- What kills is seen before it can kill. People take about 0.25 s to react, and a bit over half a second if they have to choose what to do: give at least twice that, half a second and 1.1. Nothing arrives from out of the screen, which shows 26 x 15 tiles of 48.
- Before each danger there is a floor to stop and look, and after it another one to breathe.
- The first time that something kills, going back takes less than ten seconds.
- Coins say where to go: put them along the arc of the jump. If a coin asks for something mad, it is by the side of the way, not on it.
- An enemy that walks needs at least six tiles, or it does not walk: it trembles.
- Do not put an enemy where the hero lands without seeing it.

## What makes it interesting

- Two ways: one below, easy and poor; one above, hard and rich.
- Change the height. A map where all the floor is at the same row is a corridor.
- Something to see far away before being able to get there.
- Every 20 or 30 seconds, something different. It is where to start, and not a fact.
- Light says where to go. With a picture ten times smaller, the way on is the brightest thing. Ways that split join again.

## Harder and harder

Change **one thing at a time**, and never all at once: less time between dangers, faster, more of them, less room. Put a limit on each one, or in a minute it will be impossible: `SDL_max(.75f - played * .009f, .24f)`.

How to put levels together in a map, and how to make a place that is somewhere: `references/worlds.md`. Which shape to give to a level, how long before something has to be seen, how high a jump is, and where to hide things: `references/structures.md`.

## Levels by chance

For a roguelite, do not put tiles by chance: put **rooms**. It is what *Spelunky* does: a grid of 4 x 4, made of rooms written by hand. Each one is a small map. Here it is easiest with the doors always at the same height; there, each kind of room promises which sides are open. For caves, islands, locks and keys, see `random-levels`.

1. Write 12 rooms of the same size to start with, each with one idea, and check all of them with the script. That is used up in a game or two: *Spelunky* has 8 to 16 **of each kind**, and none is twice the same, because some tiles are only "perhaps" (a wall half of the times, a spike a third), some gaps are filled from another list, and rooms are turned round. Check each one with all its perhaps, and with none.
2. **The way first.** Walk over the grid from the entrance to the exit, one room at a time and by chance, and put in each step a room that is open where the way goes. Then fill the rest with whatever you like: nobody needs them, so they can be closed.
3. Choose them with `chance_shuffle()` or a `Bag`, so that they do not repeat, with a seed that can be shown and typed again.
4. The hard ones are further from the start. The first and the last are always written by hand.
5. Join them in one text, and `tiles_read()` it. Then check some hundreds of seeds with the script: one that cannot be finished ruins the whole game.

## One screen, without a camera

The screen shows 26.67 tiles of 48 across and 15 down, so a map does not fit exactly. Make it 28 wide, with walls at both sides, and draw it moved 32 to the left: `transform_move(-32, 0)`, and the same for everybody in it. Or use tiles of 40, which are 32 x 18 exactly. A window with another shape shows more than that: paint what is out of the map.

## In the code

```c
map.kinds['#'] = TILE_SOLID;
map.kinds['='] = TILE_LEDGE;
tile_map_load(&map, "maps/cave.txt", 48);
for (int column = -1, row = 0; tiles_next(&map, 's', &column, &row);) { // the map says where the slimes are
    add_slime(column, row);
    tiles_set(&map, column, row, ' '); // from now on it is somebody, and not something of the map
}
```

A `TILE_LEDGE` is crossed from below, and stood on. To go down through it, `body.drops = input_move().y > .6f`.

Leave three or four rows of ground under the lowest floor, so that a tall window does not see where the world ends.
