# Flat vector with hard long shadows

A tiny model village at five in the afternoon: few colours, and the shadow is half of the drawing. It feels clear, calm and a bit toy-like.

## Look at

- **Thronefall**, green level: one ground colour fills about 45 % of the picture; every shadow is the same navy.
- **Thronefall**, orange level: ground near 48 %, shadow near 17 %, and nearly nothing else. The whole palette changes from level to level.
- **Thronefall**, trees: a lit face and a dark face, no leaves.

## Rules that make it

1. Five or six colours in each level. The ground is one flat colour over 40-50 % of the screen.
2. Each solid has two or three faces: lit, side, and shadow. No gradient.
3. One shadow colour for everything, and it is also the line colour. It is a dark colour, never black.
4. All shadows go the same way. In the green level, to the left and a little down. Start with 170° and a length of 0.8 to 1.2 times the height.
5. Shadows that touch become one shape. They never get darker where they overlap.
6. Line of 1 to 1.5 units, only to separate faces; corners sharp or up to 2 units round.
7. The makers say that the silhouette tells the player the most, and put an outline around things. So change the roof, not the details.
8. Group the detail: a dense village, then empty ground.

## Colours

Choose ground and shadow first: they are two thirds of the picture. Then one light for all lit faces. Example, from **a flowerpot against a limewashed patio wall**:

| Role | Hex |
|---|---|
| Ground | `#E8C48A` |
| Lit face | `#FFF4DC` |
| Side face | `#C65A3C` |
| Shadow and line | `#23423F` |
| Player, and only the player | `#2A6CA8` |
| Danger | `#8E1F3F` |

Player on ground gives 3.3: 1, but only 2.0 on shadow: there it needs a light edge.

## Light and depth

One sun, never lamps. Depth comes from what covers what, and from shadow length: taller means longer. No haze.

## Letters and menus

Geometric capitals, heavy: **League Spartan** or **Jost** (both OFL, checked). Panels are flat blocks with a hard shadow of 6 units in the same direction as the world. Buttons: when pressed, they move onto their shadow.

## How it moves

Buildings pop up in 0.25 s, with 10 % too much and back. Units hop, two poses, 0.3 s each step. The shadow moves with its owner in the same picture. Never: soft fades, blur, or a light that swings.

## How to draw it

1. **Shadow of a box**: take the corners of its base and the same corners moved by `(-h, .18h)`; the convex shape around the eight points is one `draw_polygon()`.
2. **All shadows first**, opaque, in one pass before any object: overlaps disappear on their own.
3. **See-through shadow over a textured ground**: draw them opaque inside one layer, then put the layer with `opacity = .8f`.
4. **Faces**: three polygons per house, lit, side and dark, from one function with width, depth and height.
5. **Separation**: group a building in a layer and use `EFFECT_OUTLINE`, `size = 1.5f`, with the shadow colour.
6. **New level**: the palette is a struct of six colours; only it changes.

## Goes well / badly with

Well: strategy, tower defence, city builders, top-down racing. Badly: faces and talk, horror, close-up fighting.

## What gives it away

- Shadows at different angles → one constant for the direction.
- Grey, half-transparent shadows → one opaque dark colour.
- Everything equally small and spread out → groups, and one big rock or tree.
- Shadows that do not start at the foot of the object → share the base corners.

From: [Game Developer](https://gamedeveloper.com/design/mastering-minimalism-and-layering-complexity-with-strategy-game-thronefall); pictures of [Thronefall](https://store.steampowered.com/app/2239150/Thronefall/). The numbers that do not say that they are measured are ours, to start from.
