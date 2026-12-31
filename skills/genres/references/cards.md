# Cards, dice and roguelites

**The loop:** take what comes, choose the best with it, and get something for the next time.

## Made with

- `Bag` in `rules/chance.h` for a deck: nothing comes out again until everything has.
- A card is a layer: see `card_image()` in `examples/cards`. With it, it tilts, shines and burns.
- `Spring` for where each card is, `text_block()` for what it says.
- The rules in functions that do not draw, so that a bot can play a thousand games.

## First numbers

| | Start from |
|---|---|
| deck at the start | 10 cards, with 3 or 4 kinds |
| in the hand | 4 or 5, with 3 points to spend |
| a fight | 4 to 8 turns |
| a whole run | 20 to 40 minutes, with something to choose every 2 |
| to choose from | 3 things, and also none |

They are where to start: change them while you play.

## What goes wrong nearly always

- The enemy does something that could not be known. Always say what it is going to do: thinking is the game.
- Cards that say much and do little. If it does not fit in ten words, it is two cards.
- The numbers are not told: how much is left, how much it will hurt. Everything is seen.
- A combination that always wins, and nobody has looked for it. Let a bot look for it.

## The smallest one that is already fun

A deck of 10 cards of 3 kinds, an enemy that repeats 3 things, and one fight. Then, a prize and a second enemy.

Also: `playtest`, `game-ui`.
