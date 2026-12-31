# Puzzles

**The loop:** look, have an idea, try it, and feel clever.

## Made with

- The state in a small struct that can be copied: then undoing is keeping the copies in an array. Without undo there is no puzzle.
- `rect_cell()` for boards, `ui_area()` for each piece, `motion()` for what falls.
- A program that solves it: see below.

## First numbers

| | Start from |
|---|---|
| a level | 30 seconds to 3 minutes |
| something new | every 4 or 5 levels, alone in a very easy one |
| a movement of a piece | 0.12 to 0.18 s, and the next one can be asked for before it ends |

They are where to start: change them while you play.

## What goes wrong nearly always

- Explaining it with texts. Make a level where there is nothing else that can be done.
- Levels that can be solved by trying everything: take away what is not needed.
- Not knowing whether it can be done. Write a search over all the states (it is 40 lines of Python or C), and pass it to every level: it says if there is a way, and how long the shortest one is.
- Waiting for the animation in order to play.

## The smallest one that is already fun

One rule, five levels. If the fifth one makes you smile, there is a game.

Also: `game-ui`, `level-design`.
