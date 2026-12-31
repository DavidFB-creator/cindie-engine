# Platforms

**The loop:** run, jump, get to the end, and do it better.

## Made with

- `rules/tiles.h` for the map and the bodies, `draw/tile_set.h`, `camera_follow()`, `sprite.h`.
- The whole movement of `examples/caves`: take it as it is, and change the numbers.

## First numbers

| | Start from |
|---|---|
| run | 330 a second, with tiles of 48 |
| jump | 930, and gravity 2600: 3.5 tiles high, 4.9 across |
| a jump that still counts, before landing and after the edge | 0.1 s |
| camera | looks 90 ahead, `quick` of 5 |

They are where to start: change them while you play.

## What goes wrong nearly always

- Tuning the jump when there are already ten levels: all of them break. Do it first.
- A camera stuck to the hero: it makes people dizzy. Let it be late, and do not follow the small jumps up and down.
- Enemies on the edge where one lands.
- Three new things in the first level.

## The smallest one that is already fun

One screen, one hero, spikes and five coins. When it is nice to run round it for nothing, make the second screen.

Also: `level-design`, `game-feel`.
