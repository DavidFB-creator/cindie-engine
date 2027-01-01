# One bit, and very limited palettes

Only ink and paper, and the eye does the rest; it feels strict, mysterious and very sure of itself.

## Look at

- **Return of the Obra Dinn**: not black and white but `#333319` and `#E6FEFD` (measured); clear lines at every edge, and as few dots as possible: being readable came first.
- **Downwell**: black, white, and one red for gems and enemies; 67 to 91 % is plain black (measured).
- **World of Horror**: dense pages of black and white drawn in MS Paint, with patterns as greys.
- **Minit**: 71 to 94 % black; white shapes of a few pixels (measured).

## Rules that make it

- Two colours, and a third only for what can be touched or kills. Under 10 % of the picture.
- Choose who is the ground: about 75 % of one, 25 % of the other, never half and half.
- Every thing is either a filled shape or an outline: one code for solid, one for empty.
- Line: 1 pixel for inside, 2 for outside. One pixel = 3 or 4 units.
- Three patterns at most: 25, 50 and 75 %. Nothing under 16 pixels has a pattern.
- A clear ring of 1 or 2 pixels of the ground around everything that moves.
- No half tones, no opacity, no soft edges, anywhere.

## Colours

Take a dark that is not black and a light that is not white, at 10:1 or more. Example, **the pink copy of a delivery note, with its rubber stamp**:

| Hex | Role |
|---|---|
| `#F2D9D3` | copy paper: ground |
| `#2C2440` | carbon ink: everything drawn (10.9:1) |
| `#0F7A5A` | green stamp: only what can be used or kills (4:1 on paper) |

For caves, swap the first two, and lift the stamp to `#3FBF93` (6.3:1): the old green falls to 2.8:1 on ink.

## Light and depth

Light is a change of pattern: 25 % far from the lamp, none near. A lamp cuts a circle with a dotted edge. Depth: near things filled, far ones only outline, the farthest dotted.

## Letters and menus

**Silkscreen**, **VT323** or **DotGothic16** on the grid; for a ship's book, **IM Fell DW Pica** cut at 50 % without smoothing (all OFL). Obra Dinn sets its title page like a printed notice. Buttons: outline; the chosen one, swapped colours. Panels: 2-pixel line and plain ground inside.

## How it moves

Few drawings: 2 to 4 a cycle, 8 a second. A hit swaps the two colours of that thing for .06 s. Screens change by pattern: 25, 50, 75, 100 %, .05 s each. With less motion, no swaps of the whole screen. Patterns on the world move *with* it; fixed to the screen they swim and flicker: Pope's great problem.

## How to draw it

1. **Greys, then cut:** the game on a layer; own effect: `brightness(c)` against a threshold gives ink or paper.
2. **Pattern:** the threshold comes from a Bayer table of 4 × 4, by place on the grid plus that of the camera: `mod(cell + camera, 4)`.
3. **Grid:** in the effect, round `at` to 320 × 180 cells before `picture()`.
4. **Third colour:** draw those things on another layer, cut at .5, and put it on top.
5. **Clear ring:** the figure's layer with `EFFECT_OUTLINE`, `size` 6, in ground colour, before the cut.
6. **No cut needed:** `draw_sharp_rect` and `draw_pixel_rect` of step 4 are already hard.

## Goes well / badly with

Well: mystery, horror, tiny arcades, one-button games, jams. Badly: matching by colour, crowds of different units, food, sunny places.

## What gives it away

- *A dither filter over a normal game:* mud. Design by shapes; patterns for under 20 % of the area.
- *Pure black and white with a glow:* pick a paper, and no bloom.
- *Five "limited" colours plus opacity:* count the colours of a capture with a program: 2 or 3.
- *Player lost in the texture:* clear ring, and plain ground under paths.

From: [Lucas Pope on the art of Obra Dinn](https://blog.playstation.com/archive/2019/10/17/lucas-pope-on-return-of-the-obra-dinns-art-style); [Alan Zucconi on its dither](https://www.alanzucconi.com/?p=10365): edges found afterwards, pattern put on a sphere; [World of Horror and MS Paint](https://www.engadget.com/2019-09-20-world-of-horror-junji-ito-hp-lovecraft-hypercard-game.html); Steam screenshots, measured: [Obra Dinn](https://store.steampowered.com/app/653530), [Downwell](https://store.steampowered.com/app/360740), [World of Horror](https://store.steampowered.com/app/913740), [Minit](https://store.steampowered.com/app/609490). The numbers that do not say that they are measured are ours, to start from.
