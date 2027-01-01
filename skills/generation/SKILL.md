---
name: generation
description: Makes worlds and levels by chance for games made with C-Indie Engine - rooms and ways, caves, islands, locks and keys, prizes and enemies - so that all of them can be finished and no two feel the same, and checks thousands of them without looking. Use it for roguelites, infinite worlds, daily levels or anything that has to be different each time, or when generated levels are impossible, empty, or all alike.
license: MIT
---

# Worlds made by chance

It is for games that are played many times, where knowing the map would spoil them. It does not save work: *Dead Cells* draws every one of its rooms by hand. If it is played once, draw it. And shuffling twelve drawn rooms is already this.

## The order

1. **Write what must never happen,** and what makes one good. Go on when a program could say yes or no.
2. **Three by hand.** If they are not fun, chance will not fix them.
3. **The plan, without tiles:** rooms, ways, locks, prizes. Check it on its own.
4. **The place,** which does what the plan says.
5. **What is in it,** each kind of thing with its own chance.
6. **Throw away the bad ones,** 50 tries at most, and then one drawn by hand.
7. **Look at a hundred together,** small, on one sheet. Go on when they can be told apart.

## A chance for each thing

```c
unsigned map = seed + 1, prizes = seed + 2, fights = seed + 3; // and each thing only uses its own
```

- **The same one for two things, and they go in pairs.** In *Slay the Spire*, the first enemy gave away what the first mystery room had. Here two seeds that are near have nothing to do with each other, so adding 1 is enough; in other engines it is not.
- A new one goes at the end. That way, a new decoration does not change the maps that people have shared.
- The seed is shown at the end, and can be typed. Keep the version of the game with it: another version makes other levels.
- What people complain about, such as never getting a good prize, is fixed with a `Bag`: until all of them have come out, none comes out again.

## Which way for what

| You want | Do | As in |
|---|---|---|
| a level with a way in and a way out | first the way, room by room, and then the rest around it | *Spelunky* |
| rooms that fit anywhere | each one can be entered from its four sides | *The Binding of Isaac* |
| places that are told apart | a plan for each one: the sewers are a maze, and the walls a line | *Dead Cells* |
| going out to look for something, and coming back | a ring from the way in to the way out, and not a tree: one side short and dangerous, the other long | *Unexplored* |
| a cave | noise, and some rounds of smoothing it | *Brogue* |
| an island, a world | soft noise, higher in the middle | nearly all |

**A cave.** In 200 of ours, only 6 in 100 came out in one piece, so the last step is not optional:

```
each tile is a wall 55 times in 100; the edge, always
10 times, into a copy: it is a wall if more than 4 of its 8 neighbours are, or if none is
keep the biggest piece, and fill the others. If it is less than 40 % of the map, another seed
the way in is any tile, and the way out is the furthest one: paths_measure()
```

**Locks that can always be opened.**

```
open = the first room
for each lock: close one of the ways out of open, and put its key in open, far from that door
               then add to open what was behind, up to the next lock
```

A key does not have to be a key: it can be a jump, a potion for crossing lava, or knowing something.

**Hills, seas and woods.** Chance that is soft from one place to the next, and the same for the same place, so a world without an end needs no memory:

```c
static float at_corner(unsigned seed, int x, int y) { // from 0 to 1
    unsigned here = seed + (unsigned)x * 73856093u + (unsigned)y * 19349663u;
    return chance_between(&here, 0, 1);
}

static float soft(unsigned seed, float x, float y) {
    int i = (int)floorf(x), j = (int)floorf(y);
    float a = x - (float)i, b = y - (float)j;
    a *= a * (3 - 2 * a), b *= b * (3 - 2 * b);
    float top = at_corner(seed, i, j) * (1 - a) + at_corner(seed, i + 1, j) * a;
    float low = at_corner(seed, i, j + 1) * (1 - a) + at_corner(seed, i + 1, j + 1) * a;
    return top * (1 - b) + low * b;
}
float high = (soft(seed, x, y) + soft(seed, x * 2, y * 2) / 2 + soft(seed, x * 4, y * 4) / 4) / 1.75f; // big hills, with small ones on them
```

`x` and `y` are in hills, and not in tiles: `(float)column / 12`. Under 0.45, sea. For an island, halve it with how far it is from the edge. How wet each place is comes from the same, with another seed, and both together say what there is: sand, grass, wood or snow.

**Dead ends:** join one or two with something near that took long to walk to, more than 20 steps, and put a prize in those that are left.

## Numbers to start with

| | Start from |
|---|---|
| the first version | 12 rooms, and 6 in each level |
| a level, in *Spelunky* | 4 x 4 rooms of 10 x 8 tiles, and 8 to 16 drawings of each kind |
| its next step | left 40, right 40, down 20 |
| rooms, in *Isaac* | 5 or 6, and 2.6 more for each floor |
| doors that are left over and open | 1 in 20 |
| tries, on average, before it is right | fewer than 10. With more, the rules fight each other |

## All different, and all the same

It is what nearly always goes wrong: ten thousand bowls of porridge, as Kate Compton says, each one with its grains in another place, and nobody can tell them apart. Give each level **one thing that only it has**: a lake, a statue, a rule, a light. It is what people will tell.

## Check it

In a test, without drawing, with ten thousand seeds:

- **From everywhere that can be reached, with what one has there, can one get out?** Not only from the start. Moving as the hero does: `check_map.py` of `level-design` says it for platforms.
- **Measure** how long it is, how many dead ends, enemies and prizes, and how many tries it took. Look at the ten worst of each.
- **Two measures in a square,** such as how long and how dangerous: if all the dots are together, they are all the same level.
- **The same seed gives the same level** in all systems. Never with the clock.
- A bot plays a hundred. Look at those that it always loses.

Then show two to somebody, and ask what has changed.

From: Spelunky, [the way](https://tinysubversions.com/spelunkyGen/) and [the rooms](http://tinysubversions.com/spelunkyGen2/), [Dead Cells](https://deepnight.net/tutorial/the-level-design-of-dead-cells-a-hybrid-approach/), [Isaac](https://www.boristhebrave.com/2020/09/12/dungeon-generation-in-binding-of-isaac/), [Unexplored](https://www.boristhebrave.com/2021/04/10/dungeon-generation-in-unexplored/), [the code of Brogue](https://github.com/tmewett/BrogueCE/blob/master/src/brogue/Architect.c), [caves](https://bfnightly.bracketproductions.com/chapter_27.html), [rooms and mazes](https://journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes/), [land from noise](https://www.redblobgames.com/maps/terrain-from-noise/), [chances that go in pairs](https://forgottenarbiter.github.io/Correlated-Randomness), and [Kate Compton](https://galaxykate0.tumblr.com/post/139774965871/so-you-want-to-build-a-generator).

Also: `level-design` for the rooms, and the page `roguelite` of `genres`.
