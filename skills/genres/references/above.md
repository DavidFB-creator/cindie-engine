# Seen from above

**The loop:** explore, find danger, get something, go a bit further.

## Made with

- `tiles_move()` works the same without gravity: give the body both speeds.
- `paths_measure()` once for the player, and `paths_next()` for each enemy. `tiles_sees()` for whether they have seen you, or can shoot.
- A room for each screen, or `camera_follow()` with limits.

## First numbers

| | Start from |
|---|---|
| walk | 270 a second |
| dash | 3 times as fast for 0.15 s, with nothing hurting meanwhile, and 0.6 s until the next one |
| an enemy warns before hitting | 0.4 to 0.6 s |
| a sword | is ready in 0.05 s, hurts for 0.1 s |

They are where to start: change them while you play.

## What goes wrong nearly always

- The box of whoever walks as big as the drawing: it gets caught in the doors. Make it the size of the feet.
- Diagonals that are faster: `input_move()` already takes care.
- Enemies that all go to the same point and end as only one: push them apart when they are nearer than their size.
- Things that are drawn over whoever is behind them: draw them sorted by their feet, from top to bottom.

## The smallest one that is already fun

One room, one enemy that warns, a hit and a dodge. If that duel is good, the rest are more rooms.

Also: `level-design`, `game-feel`.
