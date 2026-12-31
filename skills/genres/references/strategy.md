# Strategy, towers and towns

**The loop:** look at the whole, decide, and see how it turns out.

## Made with

- `paths_measure()` from the goal: a thousand enemies follow it for the price of one. Measure it again when something is built.
- Before letting somebody build, try it: put it, measure, and if `paths_steps()` of the entrance is -1, take it away.
- `camera_from_screen()` to know which tile is under the mouse. With a gamepad, a cursor that jumps from tile to tile.
- Speeds of x1, x2 and x3: do several steps in each picture.

## First numbers

| | Start from |
|---|---|
| waves | 10, of 30 to 45 s, with the next one seen before it comes |
| towers | 4 kinds, that do different things, and not the same with another number |
| money | enough for the first two decisions at once |

They are where to start: change them while you play.

## What goes wrong nearly always

- There is a best place and a best tower. Let what is good against one thing be bad against another.
- Nobody knows why they have lost: say who got through and where.
- A lot to do and little to decide. Take away the first.
- Orders that need three presses.

## The smallest one that is already fun

A path, one enemy, two towers and ten waves.

Also: `game-ui`, `playtest`.
