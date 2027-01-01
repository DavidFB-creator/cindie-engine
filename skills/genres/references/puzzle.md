# Puzzles

**The loop:** look, have an idea, try it, see that it was not that, and understand why.
**What it promises:** all of it is in view, and the answer feels like your own.

With pieces that fall or join, `matching`. To find out who did it, `deduction`.

## What the best ones do

- **First find something that the rules do on their own, and then make a level that cannot be done without it** (*Patrick's Parabox*). It shows the rules, and not how clever you are.
- **The easiest version in which the idea is still there.** Take out steps, walls, room.
- **Few rules, and all of them with all the things:** write a table with each pair, and try them.
- **Another way of solving it is welcome** if it goes through the idea (*Baba Is You*). If it does not, the level changes.
- **The mistakes of who tries it are levels:** if somebody had a good idea that did not work, make the level where it does.
- **Never only one door:** there are always two or three levels to choose from.

## Made with

- The state in a small struct that can be copied: undoing is keeping the copies in an array. Without undo there is no puzzle, and starting again can be undone too.
- `rect_cell()` for boards, `ui_area()` for each piece, `motion()` for what moves.
- The rules in a file that does not draw, so that the program that solves it uses the same ones.

## First numbers

| | Start from |
|---|---|
| a level | 30 seconds to 3 minutes |
| something new | every 4 or 5 levels, alone in a very easy one |
| a movement of a piece | 0.10 to 0.15 s, and the next one can be asked for before it ends |
| levels thrown away | more than those that stay: *Patrick's Parabox* kept 364, and threw away 600 |

## How it grows

For each thing: a room where nothing else can be done; one where it is needed; one where what is obvious does not work; with something older; and a hard one that can be left out.

**How hard it is cannot be told by the longest solution.** It was measured with people and *Sokoban*: the number of steps hardly says anything, and that of possible states, nothing. What makes it hard is having to go **away** from the goal, and pieces that depend on one another.

## What goes wrong nearly always

- **A level that is good and empty:** if you cannot say in a sentence what it teaches, take it out. Those made by a program are nearly all like that.
- **A way round:** it is solved without the thing that it was for.
- **It was lost a minute ago, and nobody said so.** Small rooms, and undo.
- **Explaining with texts:** an easier level before.
- **You think that it is easy:** you made it. Whoever makes it is the worst judge.

## The smallest one that is already fun

One rule, five levels. **After the third one, does somebody say "ah, then I can also…" before you show it?**

## To check it

Write a search over all the states: 40 lines. Pass it to every level:

- is there a way, and how many that are different?
- with each thing **turned off**, can it still be solved? Then that thing is only there to look at;
- without each wall, does anything change? If not, it is left over.

And people: how long, how many undos, and in which level they stop.

Look at the first three levels of each world of *Patrick's Parabox*.

Also: `game-ui`, `level-design`.

From: [Patrick Traynor's talk](https://media.gdcvault.com/gdc2024/Slides/GDC+slide+presentations/Traynor_Patrick_SystemCentricPuzzle.pdf), [what makes Sokoban hard](https://www.fi.muni.cz/~xpelanek/publications/stairs2010-final.pdf), [the author of Baba Is You](https://mcvuk.com/development-news/when-we-made-baba-is-you/).
