# Metroidvania: one world that opens

**The loop:** cross a place, find something that cannot be opened yet, win a power, and remember where it was.
**What it promises:** the world is a real place, and it grows because you do.

It moves as `platforms` or as `above`. Read that page too: if moving is not nice, nobody goes back anywhere.

## What the best ones do

- **First the powers, in an order; then the world around them** (*Hollow Knight*).
- **A place in the middle** to which all the others are joined, and as many ways between them as possible. To find one is already a prize.
- **The map is true:** the rooms fit as they would in life, so it can be kept in the head.
- **A room begins as a place**, and not as a gap with ledges: "a cave with a lake on the left" (*Silksong*).
- **A power is also for fighting or for moving** (*Metroid Dread*). If it only opens doors, it is a key.
- **Getting lost pays:** out of the way there is something that is only seen there.

## Made with

- Each room, a map of `rules/tiles.h`, and a list of doors: where each one is, and to which one it goes. Between them, a cut, both rooms sliding in 0.4 s, or a fade of 0.3 in all with `transition_style`: it is seen hundreds of times.
- The world as a table: rooms, doors, and what each door asks for. The game and the test read the same one.
- `save_write()` in some places, and what has been found, in an array of `bool`.

## First numbers

They are ours, and not of any game: few people say theirs.

| | Start from |
|---|---|
| a small world | 40 to 80 rooms, 3 or 4 powers, from 2 to 4 hours |
| the first version | 7 rooms and one power |
| something new | every 3 to 5 rooms |
| where one fights | the screen, and up to three quarters more each way |

## How it grows

A calm place for learning to move. Something closed, **seen before its key**. The key, and at once a room that needs it. A way back that is now shorter. Two open ways, for whoever gets stuck in one. And a place that needs two powers together.

Choose how much people can get lost. Guided is cheaper: you know what each one has when they arrive.

## What goes wrong nearly always

- **A room where one gets in and cannot get out.** It is the worst one, and nobody finds it by hand. See below.
- **Going back through empty rooms.** Make short ways that are opened from the other side.
- **Doors that do not say what opens them:** people try everything. One drawing for each kind, always the same.
- **Equal rooms:** if nobody can say where they are, put something big in each one, and a sentence.
- **Too big.** Take out. *Hollow Knight* took out a whole area when it was well advanced.

## The smallest one that is already fun

Seven rooms in a ring: a start, something closed that is seen early, a power, and a short way home. **When they get the power, do they say where to go without being told?**

## To check it

With the table of the world, and without the game:

- from **every** pair of room and powers that can be reached, the end can be reached. If not, there is a trap;
- each power opens at least three things;
- how many ways are open at each moment: none is a mistake, one is a corridor, and more than five, a fog;
- seconds from each place to save to each boss.

Look at how the first places of *Hollow Knight* are joined: draw it.

Also: `level-design`, `playtest`.

From: [Team Cherry on their map](https://pcgamer.com/how-to-design-a-great-metroidvania-map), [Silksong](https://www.acmi.net.au/stories-and-ideas/from-ludum-dare-to-pharloom/), [a designer of Metroid Dread](https://shinesparkers.net/interviews/jacobo-luengo/).
