---
name: pixel-art
description: Draws pixel art by writing it as code - heroes, enemies, animations, tiles that join on their own, objects and icons, with a script that needs nothing but Python and the colours of your plan. Use it for a sprite, a sheet, a tile set or an icon in pixels. Not for choosing the style (art-direction).
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# Pixel art, written as code

`scripts/pixels.py` has what all the drawings of the engine are made with: it lights a shape from the top left and puts a dark line around it. That is why drawings look like one family. The light and the line are its; **the colours are yours**: make the tones from the ones in `PLAN.md`, and not from those that it brings, which are the ones of the engine.

## The way

1. Copy `scripts/pixels.py` to `art/` in the game, and write `art/draw.py` beside it. The drawings are made again whenever you want, and changes can be seen in Git.
2. Decide the size of a pixel once, and **never mix two sizes** on the same screen:
   - **4 units** is the sharpest: it falls exactly on the pixels of all the usual screens, 720, 1080, 1440 and 2160 lines. The screen is then 320 x 180, as in *Celeste*. Tiles of 16 are 64 units, and those of 10 are 40, which fit exactly: 32 x 18.
   - **3 units**, as in `caves`, gives tiles of 48. At 1080 lines each one is 4.5 pixels; the engine shares the one in the middle between both, so that all are equally wide, and it is a bit less sharp.
3. Draw the shape first, in one colour. If it cannot be told what it is without details, details will not help.
4. `preview([...]).save("look.png")`, and **look at it** before going on: big over light and dark, and below as it will be seen in the game, turned round, and without its colours. Turned round, bad proportions are seen; without colours, whether light and shadow are understood. Ask yourself what it is, looking only at the small ones. If you doubt, the player will too: change the shape, not the details.

```python
from pixels import *

def slime(step):
    a = Art(16, 16)
    a.shade(["....####....", "..########..", ".##########.", "############", "############"], 2, 10 - step, GREEN)
    a.rows(["#...#", "#...#"], 5, 12 - step, {"#": INK})
    return a

preview([slime(0), slime(1)]).save("look.png")
sheet([[slime(0), slime(1)]], 16).save("assets/art/sheet.png")
```

| | |
|---|---|
| `Art(w, h)` | an empty drawing |
| `.shade(shape, x, y, tones)` | a shape made of rows of text, lit and with its line; a `.` is a hole. The line takes one pixel more on each side |
| `.rows(rows, x, y, {"#": INK})` | details, with a colour for each letter |
| `.box(x, y, w, h, c)`, `.put(x, y, c)` | a rectangle, a pixel |
| `.paste(other, x, y)` | one over the other |
| `ball(n)`, `plate(w, h, cut)` | shapes: a circle, and a rectangle without its corners |
| `mirror(half)` | a shape from its left half. Use it for whatever is alive, looks at you or flies |
| `BLUE RED YELLOW GREEN PINK WHITE DARK` | four tones each, from light to dark |
| `PLACES["forest"]` | six tones for what is behind, from the top to the floor: forest, desert, sea, cave, snow, city, candy and fire |

## What makes it look good

- **Few colours.** Three tones and the line for each thing. What matters most to the player has the colour that nothing else has.
- **It has to be read against what is behind.** Look at it over the lightest and the darkest place of the game. The dark line is what saves it.
- **It is told by its outline.** What flies has its wings open and the same on both sides; what falls burning is a ball with its tail behind; what is taken is round. Nobody looks at a small drawing for more than a moment.
- **Big heads, few details.** In 16 pixels, two eyes of 1 x 3 are a face. A mouth of one pixel is already a mood.
- **What kills is sharp and light; what is good is round and warm.**
- **Nothing that sticks out is one pixel wide.** Arms, legs, tails and branches, two at least, or they look weak and cannot be lit.
- **Colours of your own:** in each tone, turn the hue a bit, 20 degrees at most, warmer towards the light. The fullest one is in the middle. Two tones that are nearly the same are one.
- In a curve, the pieces grow or shrink in order: 1, 2, 3, 5, and not 1, 3, 2, 5.
- No pixels on their own, except for sparks and faces. No line that is two pixels thick in one place and one in another.

## What is behind

The dusk in stripes of the examples is theirs. **Give your game its own place**: choose one of `PLACES`, or make another, and draw something that is only there, such as trees, waves, windows or stalactites.

- It is quieter than everything that is played: darker or paler, with few colours, and nothing that shines. The brightest thing of the screen is what the player wants.
- Nothing behind has the colour, nor the shape, of what is taken or of what kills. If coins are taken, there is no golden moon.
- Nothing big behind the points, the lives and the titles.
- Three layers are enough: far, middle and near, each one darker, or each one paler.

To check it, look at a picture of the game with your eyes half closed, or made ten times smaller: what is still seen has to be the player, what is good and what is bad.

## Moving

| | Drawings | A second |
|---|---|---|
| standing | 2, one of them a pixel higher | 2 |
| running | 4: apart, together, apart the other way, together; when together, the body is a pixel higher | 12 if it is small and quick, 6 if it is big |
| going up, falling | 1 each | |
| a blow | 3: prepared, a smear, and the end | 0.05 s, 0.05 s, and the end held for 0.1 to 0.3 s |
| a coin that turns | 4, with its width 10, 8, 4 and 8 | 9 |

**Feet do not slide if the drawing changes with the distance**, and not with time: `frame = (int)(walked / 27) % 4`, with a drawing for each 20 to 30 units in a hero of 48. Running at 330, that is the 12 a second of the table; at any other speed, it is not. Look at it with `film`: the foot that is down stays where it is. More about this, in `animation`.

All the drawings of a sheet have the same size, and the feet are always in the last row: `sprite_draw()` stands them on the floor.

## Tiles that join on their own

With `TileLook.joined`, a tile is 4 x 4 drawings, and the engine takes the right one by its neighbours:

- column 0, nothing beside it; 1, more on its right; 2, on both sides; 3, on its left
- row 0, nothing over or under it; 1, more under it; 2, both; 3, over it

So write one function, and let it draw its edges:

```python
def ground(across, down):
    a = Art(16, 16)
    left, right, top, bottom = across in (0, 1), across in (0, 3), down in (0, 1), down in (0, 3)
    a.box(0, 0, 16, 16, DARK[2])
    if left: a.box(0, 0, 1, 16, INK)
    if right: a.box(15, 0, 1, 16, INK)
    if bottom: a.box(0, 15, 16, 1, INK)
    if top: a.box(0, 0, 16, 1, INK), a.box(0, 1, 16, 4, GREEN[1])
    return a

sheet([[ground(x, y) for x in range(4)] for y in range(4)], 16).save("assets/art/tiles.png")
```

What is in the middle must not draw the eye: it is repeated a thousand times.

## In the game

```c
sheet = image_load("art/sheet.png", true); // true: its pixels stay as squares
```

For the icon, a drawing of 16 x 16 in `assets/art/icon.png`, and `.icon = "art/icon.png"` in `Game`. The buttons that go with this are `ui_pixel_button()`.

The drawings of the engine, to learn from them: `art/sprites.py`.
