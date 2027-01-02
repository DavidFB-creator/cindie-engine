---
name: change-game
description: Changes a game that already works without breaking it - find the cause, the smallest change, and a script that compares before and after. Use it when asked to fix, improve, rebalance or add to an existing game, yours or not. Not for tidying its code (clean-code).
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# Change it without breaking it

Somebody already likes this game. What they ask for is one thing; what they expect, without saying it, is that **all the rest stays as it was**.

## The order

1. **Play it before reading it.** Then `PLAN.md`, `AGENTS.md` and what its history says. Say in three lines what it is, and what is good in it.
2. **See it with your own eyes.** What they tell you about has to happen to you too, with as few steps as you can. If it does not happen, ask; do not mend what you have not seen.
3. **Turn it into a number.** "It jumps badly" is how high, how long, or how late it answers? `film`, and the values.
4. **Keep how it is now.** Write in `moments.txt` from five to ten moments of the game, also those that have nothing to do with the change, and:

```sh
python scripts/before_after.py path/of/the/game before moments.txt
```

```
title: wait 2
first hole: press Play; wait 1; hold right; wait 1.4; ok; step 12
losing: do lose; wait 1
```

5. **The smallest change.** A number before a rule, and a rule before something new.
6. `build`, `run_tests`, and:

```sh
python scripts/before_after.py path/of/the/game after
```

It says what is another one in each moment, and leaves a picture with before, now, and where they differ. **Go over it line by line:** each one is either what you wanted, or something that you have broken.

7. **A test of what you have mended,** with `save_test`, and the line in `AGENTS.md` if something has been decided.
8. Say what you have touched, what you have seen, and how to go back.

If the third try does not work either, put it back as it was: the cause is another one.

## They ask for one thing, and it is another one

| They say | Look first at | The smallest change | What must not move |
|---|---|---|---|
| "the jump, better" | whether it answers: pressing just before the floor, just after the edge | the first table of `game-feel`, then its sound and its dust | **how high and how far:** the maps are made for them |
| "another level" | the last thing that was taught, and how the others are made | one file, with pieces that there are already | the other levels, their order, the saved games |
| "it is too hard" | **where** they die, and if they saw it coming | that place: a warning, a floor to rest, going back nearer | the rest. Who has already won |
| "it is boring" | seconds without deciding anything, and when something new comes | less waiting, and the second idea sooner | what one does over and over |
| "it is slow" | the one who walks, or the computer? | the way, shorter; or `performance` | how fast they all go |
| "make it prettier" | the colours, the letters and the light, in this order | `art-direction`: only the colours, first | sizes, where it hurts, what is told apart |
| "sometimes it breaks" | chance, time, and the second game | what `begin()` does not put back | |

**A change that they have not asked for is a fault, though it is better.** What you would change goes in a list, at the end of what you say.

## What was already liked

- *Darkest Dungeon* added corpses that got in the way, and people were furious. They left them, **and with a switch to take them out**. What takes away something liked is an option.
- A patch of *Celeste* broke a jump that the game itself teaches. It was found by those who were trying it before the others, and never came out. Give it to somebody first.
- In *Dead Cells*, putting right the bows left them useless against the bosses, and another change was needed. After moving a number, look at **all** that uses it.
- *Risk of Rain 2* came out with its blows tied to how many pictures a second there were. Everything that moves is multiplied by `dt`.

## Whoever was half way through

They have a saved game of before. Before giving the new one, read `saving`: the names of what is kept do not change, what is new has its value from `begin()`, and nobody appears inside a wall that was not there. Keep a saved game of each version that you have given, and open them all.

## When it is better to write it again

Nearly never: in old code there are mends that nobody remembers, and they all have to be made again. Piece by piece, with its tests, yes. Whole, only if it takes less than a day, or if what they ask cannot be done on it. Then the old one is the exam: the new one has to do the same.

## What goes wrong nearly always

| | |
|---|---|
| "while I was there", and ten files have changed | one thing. Look at the list of files before finishing |
| the test fails, and it is saved again so that it does not | first know why. It is there for that |
| it was asked for harder, and it was boring | the number of step 3 says which one it is |
| the new look hides the hero | `colors.py`, and the picture in the worst moment |
| it works, and nobody knows what was done | what was touched, what was seen, and how to go back |

From: [Darkest Dungeon](https://gamedeveloper.com/design/-i-darkest-dungeon-i-dev-lets-players-disable-unwanted-features), [Celeste](https://www.vice.com/en/article/how-celeste-found-success-in-embracing-speedrunners-who-broke-the-game/), [Dead Cells](https://www.gamedeveloper.com/design/how-watching-people-play-i-dead-cells-i-incorrectly-influenced-its-designers), [Risk of Rain 2](https://riskofrain2.wiki.gg/wiki/Seekers_of_the_Storm_-_First_Patch), from its wiki; [not writing it again](https://www.joelonsoftware.com/2000/04/06/things-you-should-never-do-part-i/), by Joel Spolsky. The table is ours, and has not been tried with people.

Also: `playtest` to find the cause, `clean-code` before adding the second of something, `finish-game`.
