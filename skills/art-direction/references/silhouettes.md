# Silhouettes and atmosphere

The world is a black cut-out in front of lit air; it makes people feel small, alert and curious.

## Look at

- **Limbo**: 3 to 7 greys make 90 % of each picture, and 39 to 75 % of it is nearly black (measured). The boy is about 15 % of the height, with two white eyes; the light is one soft hole.
- **Inside**: not black but cold dark greys, with the lit air *behind* the figures; small red or skin accents. Its makers speak of fog lights with shadows and separate bounce lights.
- **Badland**: black fronts over burning orange or green; detail only in the middle planes.
- **Kingdom Two Crowns**: a thin lit strip of life, dark mountains behind, and its reflection under it.

## Rules that make it

- Four values: front at 5 % light, near 20, middle 45, far 75 or more.
- The front plane covers 40 to 60 % of the picture, mostly at the edges.
- One source of light, off centre, and the path leads towards it.
- Outlines are read at 40 units high: gaps between arms, legs and tools of 4 units at least.
- Fronts have rough edges: a bump of 3 to 12 units every 20 to 60.
- No lines and nothing inside the black, except eyes of 2 to 3 units.
- The player stands before a light plane, at 3:1 or more, always.

## Colours

Choose the colour of the air; the others are that air with less light. One accent, under 1 % of the picture. Example, **weak tea with milk in a glass**:

| Hex | Role |
|---|---|
| `#FFF4DC` | source of light, eyes |
| `#E9D8BD` | far air |
| `#C9A27A` | middle plane |
| `#8A6247` | near plane |
| `#1E1512` | front, player, ground |
| `#C23B22` | the tea tag: only what kills or calls, on far air (3.8:1) |

On the middle plane that red falls to 2.3:1, so put light behind it.

## Light and depth

Each plane away from the eye is mixed 30 % more with the air. Put a sheet of fog *between* planes, denser at the ground. Parallax: 1, .6, .3, .1. The front-most branches move at 1.3 and are blurred.

## Letters and menus

Few words. **Josefin Sans** light, widely spaced, or **IM Fell DW Pica** for an old tale (OFL). Menus are places: words in the lit air, the chosen one brighter and with a figure looking at it. No panels.

## How it moves

Slow air (fog 4 to 8 units a second), quick deaths. Figures with weight: .12 s to start, .2 to stop, at full frame rate. A still second before a fright. Nothing bounces; menus fade in .6 s.

## How to draw it

1. **Planes:** each one a layer, made once in black and white; draw it with `tint` for its air colour.
2. **Fog:** 6 to 10 ellipses, 400 × 60, at .05 each, in `layer_begin_light()`, between planes.
3. **Lamp:** `lights_add` with `reach` 420, `size` 24 and `glow` .35; `lights_wall` for the trunks.
4. **Rough edge:** walk the outline, adding a triangle or a stroke of 2 to 4 units each 20 to 60; fixed seed.
5. **Out-of-focus front:** draw the same layer 8 times around a circle of 5 units, at .15.
6. **Screen:** `corners` .35, `grain` .12 (hides bands), `bloom` .15.

## Goes well / badly with

Well: platforms, fear, chases, sneaking. Badly: many kinds of unit, collecting by colour, strategy, comedy by day.

## What gives it away

- *Black clip art on a gradient:* planes with the same edge and detail. Simplify the far ones.
- *Big moon behind the hero:* light from a door, a lamp, a fog bank.
- *Traps nobody can see:* give each a glint or a sound first.
- *Dead trees everywhere:* take outlines from a real place: cranes, pylons, awnings.

From: [Inside, talk by Playdead](https://gamedeveloper.com/programming/gdc-2016-i-limbo-i-devs-share-tips-on-coding-games-with-striking-art-styles); Steam screenshots, seen and measured: [Limbo](https://store.steampowered.com/app/48000), [Inside](https://store.steampowered.com/app/304430), [Badland](https://store.steampowered.com/app/269670), [Kingdom Two Crowns](https://store.steampowered.com/app/701160). The numbers that do not say that they are measured are ours, to start from.
