# Factories

**The loop:** put, turn and join pieces, see something begin to flow, and widen what is slowing it down.
**What it promises:** what you did by hand, now something that you thought up does it.

## What the best ones do

- **The first machine, at once.** In *Factorio* it took from 30 to 45 minutes, and its authors say that it was too long.
- **They ask for a speed, and not for an amount:** if it asks for 50 and no more, people wait. *shapez* begins to ask for 8 a second in level 14.
- **What is made is for using**, and not for handing in. And each new thing asks for an old one.
- **Few pieces that say a lot** (*Opus Magnum*): you do not draw the best answer. People find better ones.
- **Three numbers, and none is compulsory:** what it costs, what it takes up, and how long. Who wants makes it better.
- **Without enemies and without prices** it also works (*shapez*).

## Made with

- The map in an array, and each belt with fixed places for what it carries: nothing can be over another thing, nor get lost.
- Steps that are always equal, apart from drawing. In each step, all look at how it was before, and then all change.
- `transform_rotate()` for turning pieces, and `clip_begin()` so as not to draw what is not seen.
- Undoing, and copying a piece: it is an array of what has been put.

## First numbers

| | Start from |
|---|---|
| something that moves on its own | before a minute |
| a belt | 2 things a second |
| a mine | a fifth of a belt, so five fill it |
| cutting, painting, joining | a quarter, a sixth and an eighth of a belt |
| what is asked for, in *shapez* | 30, 40, 70, 70, 170, 270, 300, 480 |
| something new | every 15 minutes at most |
| what goes into a recipe | 2 or 3 things |

**Those "a quarter" and "a sixth" are the puzzle.** If all go at the same speed, there is nothing to think. Small whole numbers.

## How it grows

From where it comes out to where it is wanted. A machine in the middle. A slow one: several side by side, so splitting and joining. Two things into one machine. Crossing: give them the bridge **after** it has been missed. Something made of two older things. Copying, when building by hand tires. And then, speeds.

## What goes wrong nearly always

- **Too long by hand.**
- **It is not known what has stopped:** a sign over each machine. It lacks something, it is full.
- **Changing costs:** then nobody tries. All of it comes back when it is taken away.
- **What is asked for is only bigger:** another kind, or a speed.
- **The best is always the same row:** places with another shape.
- **With a big factory it goes slowly:** move whole rows, and not one thing at a time. `--bench`.

## The smallest one that is already fun

A grid, a belt, something that cuts and something that joins. Five orders. All of it free. **When it works, do they stay looking at it, and then make it better without being asked?**

## To check it

- **Nothing gets lost:** what has been made is what has arrived and what is on its way. Always.
- The same factory gives the same at 30 and at 144 pictures a second.
- For each order, the smallest number of machines. It grows by steps, and never by three times at once.
- An answer saved for each level, which is played after each change.

Look at the order of the first twelve levels of *shapez*: its code is open.

Also: `puzzle`, `game-ui`, `clean-code`.

From: the diary of Factorio on [who begins](https://factorio.com/blog/post/fff-241) and on [what it asks for](https://factorio.com/blog/post/fff-275), [the numbers of shapez](https://raw.githubusercontent.com/tobspr-games/shapez.io/master/src/js/core/config.js), and [Opus Magnum](https://gamedeveloper.com/business/road-to-the-igf-zachtronics-i-opus-magnum-i-).
