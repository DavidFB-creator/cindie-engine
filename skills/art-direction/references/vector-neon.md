# Vector arcade, neon done well

Lines of light on a dark glass; it feels fast, exact and electric.

## Look at

- **Geometry Wars**: each enemy is one simple figure with its own colour and way of moving. Star fields did not work behind so much action, so a grid took their place; what matters gets its own shadow, and the rest stays flat.
- **Just Shapes & Beats**: everything pink hurts. Solid fills, no glow needed: `#FC1E6E` over a ground that is 66 to 91 % of the picture (measured).
- **Tempest**: one figure made of a few lines is the whole board.

## Rules that make it

- Ground under 3 % of light, and 70 % or more of the picture.
- Line 3 units for what is played, 1 for the grid, 5 for the player.
- Each enemy: 3 to 8 corners, one colour, 24 to 40 wide. Told apart as a black shape, without its colour.
- A white heart: the middle third of each line is nearly white, its sides have the colour.
- Glow reaches 3 times the width of the line, no more.
- One colour means danger, and nothing else ever has it.
- Brightness in order: shots that kill, player, enemies, prizes, sparks, grid (under 15 %).

## Colours

Not blue and magenta. Example, **the front of an old valve amplifier**:

| Hex | Role |
|---|---|
| `#120D0A` | bakelite: ground |
| `#3A2A1E` | brown: grid, borders (1.4:1, on purpose) |
| `#E9FFE0` | dial: player, letters |
| `#FF8A2A` | valve: enemies |
| `#7CE06A` | needle: prizes, lives |
| `#FF2E4C` | standby lamp: only what kills (5.3:1) |

Red and green are also told apart by shape: points kill, circles are good.

## Light and depth

Lines are the only light. They add up where they cross, so keep each under 80 %. The grid bends near explosions: that is the depth. No lights with shadows, no gradients behind.

## Letters and menus

**Chakra Petch** or **Oxanium** (OFL), medium, not glowing; titles may be drawn with `draw_stroke`, as figures of the game. Scores thin, 20 units, in corners. Buttons: two brackets at the sides, not a box; the chosen one is filled and its letters dark.

## How it moves

Full frame rate, no poses. Enemies appear in .3 s as an outline that closes, and only then hurt. Death: each side flies off as a line of its own, .5 s, slowing down; brightest in the first .08. Grid waves end in .6 s. Everything that waits pulses 5 % to the beat. Never: squash as if it were flesh.

## How to draw it

1. **Three passes in `layer_begin_light()`:** stroke at 9 and .12, at 3 and .9 in its colour, at 1 in near-white.
2. **Bloom:** `bloom` .35, `bloom_from` .7. With the passes above, that is enough.
3. **Grid:** points each 40 units, with a spring to their place (pull 60, damping 6); explosions push them by `force / distance`. Strokes of 1.
4. **Broken figure:** keep its corners; on death each side is a stroke with speed 120 to 260 and a turn.
5. **Trail:** last 10 places of the player as strokes that get thinner from 5 to 0.
6. **Blow:** `split` .25 for .1 s, `shake` 4; with `settings.calm`, neither.

## Goes well / badly with

Well: twin-stick shooters, rhythm, races, dodging. Badly: stories, warmth, villages, long sessions of reading.

## What gives it away

- *Glow on everything, menus too:* light only what moves.
- *Purple gradient, sun with stripes, palms:* borrowed nostalgia. Take your colours from a real device.
- *Thin lines lost on a big screen:* 3 units at least.
- *Explosions that hide shots:* sparks last .4 s and are drawn under what kills.

From: [Bizarre Creations on the look of Geometry Wars](https://www.gamedeveloper.com/pc/the-color-and-the-shape-bizarre-creations-on-i-geowars-i-sensible-aesthetic); [Just Shapes & Beats, seen at GDC](https://www.shacknews.com/article/104019/just-shapes--beats-hands-on-at-gdc-2018); Steam screenshots, measured: [Geometry Wars 3](https://store.steampowered.com/app/310790), [Just Shapes & Beats](https://store.steampowered.com/app/531510). The numbers that do not say that they are measured are ours, to start from.
