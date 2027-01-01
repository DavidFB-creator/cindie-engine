---
name: space
description: Makes games in 3D, or with a piece in 3D, with C-Indie Engine and its space module - shapes made with code, models in .obj, a sun with shadows, lamps, fog, cameras that follow, and choosing things with the mouse. Use it when a game needs depth, when somebody asks for 3D, or when a scene looks flat, dark, empty or like a sample of grey boxes.
license: MIT
---

# Space

It is a module: only the games that ask for it have it, with `engine_game(... MODULES space)` and `#include "space/space.h"`. A whole game, `examples/bay`: a boat, six buoys and a sunset.

## First: does this game need it?

3D costs more in everything: the camera, how far things are, and finding out where one has been hit. It is worth it if the player **goes round something, looks into the distance, or judges a height**. For a look with volume and a game that is flat, use a camera from high up that does not turn: it is played as in 2D, and seen in 3D.

What it does not do: animated people with bones, and physics in 3D. Characters are made of a few pieces that move, as whoever rows in `bay`. If the idea is a person who runs and fights seen from near, choose another idea or another engine, and say so.

## How

```c
static Mesh ground, tree;                                             // in start(), only once

ground = mesh_hills(80, 80, 90, height_at, color_at);                 // two functions of yours: how high, and what colour
tree = mesh_cone(.8f, 1.6f, 7);

SpaceView view = {.from = {hero.x, 8, hero.z + 14}, .to = {hero.x, 1, hero.z - 3}};   // in every picture
space_begin(&view, &light, view_area.w, view_area.h);
space_draw(ground, (SpacePlace){0}, (SpaceLook){0});
space_draw(tree, (SpacePlace){.at = {3, height_at(3, 0), 0}}, (SpaceLook){.color = color_hex(0x3F7F4C)});
image_draw(space_end(), view_area);
text_draw(...);                                                       // and over it, as always
```

- **y goes up**, and z comes towards whoever looks: going ahead is `z -= speed * dt`. `input_move()` gives `x` and `y`, and that `y` is z.
- A thing turns with `.turn`. What was made looking at -z points to `{-sin(turn), 0, -cos(turn)}`.
- Everything has its base at 0, so `.at` is where it stands.
- **A thing made of pieces** is a function that draws them all from its place: `aboard()` in `bay` gives a place that goes with the boat.
- To stand on the ground, ask your own function how high it is. To crash, compare distances from above: `dx * dx + dz * dz < far * far`.
- **With the mouse:** `space_towards()`, and then `space_on_ground()` or `space_hits_ball()`. Names and bars over things: `space_seen()`.

## So that it is nice to look at

Boxes in grey look like a test, and boxes with care look like a style. In this order:

1. **The light first.** A low sun, `{-1, -.6f, -.5f}`, in a warm colour, and `.sky` in a cold one. From above and in white, everything is flat.
2. **The fog in the colour of the sky** where it touches the ground. It gives distance, and hides where the world ends. Draw the sky before `space_begin()`.
3. **Five or six colours**, from `art-direction`. The hero has the one that nothing else has.
4. **Three sizes:** something big to look at, such as a lighthouse, things of the middle, and small ones in groups. Never in rows: `.turn` and `.size` a bit different for each one.
5. **Few faces, seen as they are:** 6 or 7 sides for trees, and 14 or more for what is round and near.
6. **At night,** `.glow` in windows and lamps, and `space_lamp()` for the light that they give. Eight at most.

## Numbers to start with

| | |
|---|---|
| a person | 1.7 high; a door, 2; a house, from 4 to 6 |
| camera behind | from 6 to 10 high and from 12 to 20 behind, with `.wide = .75f` |
| as a model on a table | very far, and `.wide = .3f` |
| who walks inside | `.from` at 1.6, and `.wide = 1.2f` |
| `.shadows` | from 12 to 30. The least with which its end is not seen |
| fog | from half of what is seen, to a bit less than `.far_` |
| walking | 5 a second; running, 9 |

## If something goes wrong

| What is seen | Why |
|---|---|
| nothing | the camera is inside something or looks away. Put it at `{0, 20, 20}` looking at `{0, 0, 0}`, and come nearer from there |
| a thing is only seen from behind | its triangles go the other way: in `mesh_from()`, anticlockwise from outside |
| lines that tremble where two things touch | they are at the same height. Raise one by .02 |
| what is seen through hides something | things that are seen through are ordered by their middle. Cut the big ones, or draw less of them |
| all is black | the colour of the sun has its `a` at 255 and the rest at 0, or `.sky` is missing at night |
| shadows in steps | `.shadows` is too big |
| a model is all white | its `.mtl` is not next to it, or its colours are in an image: load it and put it in `.image` |
| it is slow | thousands of `space_draw()`: join what does not move in a single shape with `mesh_from()` |
