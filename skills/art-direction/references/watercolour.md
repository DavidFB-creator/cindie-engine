# Watercolour and gouache

Pale paper that the paint only half covers; it feels tender, remembered and quiet.

## Look at

- **Gris**: two or three hues in each picture, over cream. In six shots, half of the picture is lighter than 60 % in four of them (measured). Structures are thin lines of about 1.5 units; stains behind have one crisp side and one that fades.
- **Dordogne**: whites are bare paper; light and shadow are painted in the picture, not calculated, and characters get a white rim to come off the background.
- **Child of Light**: nearly one hue, teal, and a small red heroine as the only warm thing.

## Rules that make it

- Paper shows in 30 to 50 % of the picture.
- Three hues in each scene, each in three strengths: 25, 50 and 85 %.
- Every wash is darker at its edge: a band of 3 to 5 units, 15 to 20 % darker.
- Lines of 1.5 to 2 units in a dark tint of the scene, never black, and only on what is built.
- One edge in three is lost: it fades into the paper.
- The figure is 5 to 12 % of the height, and the only opaque (gouache) thing.
- Detail gathers in one place; the rest is stain.

## Colours

Start from the paper, not from a background colour. Mix by laying one wash over another. Example, **figs and melon on a washed linen cloth**:

| Hex | Role |
|---|---|
| `#F6EFE2` | paper, and all the light |
| `#F2B88A` | melon: big washes |
| `#7F9A6B` | fig leaf: second wash, safe ground |
| `#C8596A` | fig flesh: what matters |
| `#6E4A63` | fig skin: shadows, danger |
| `#3B2E3A` | ink: player, letters (11:1 on paper) |

## Light and depth

Light is paper left alone. Far things have less pigment and more water: 25 % strength, no line. Shadows are a second wash of `#6E4A63` at .25, multiplied, with a hard edge. No black, no bloom.

## Letters and menus

A light book face: **Cormorant Infant** at 28 or more; **Gaegu** for handwriting (both OFL). No boxes: a word on a single stain, 20 units wider than it. The chosen one gets a wet, darker stain, not a frame.

## How it moves

Figures at 12 drawings a second, 6 to 8 poses a cycle; washes appear by spreading in .8 to 1.5 s, easing out. Cloth and hair drag behind. Dordogne's team avoids animated watercolour shaders because they look false: **paint texture never crawls** over a still thing.

## How to draw it

1. **Paper:** one 512 × 512 image of soft noise (values from .94 to 1), drawn with `multiply` over everything, fixed to the world, not to the screen.
2. **Wash:** in a layer, 4 to 6 polygons of the same shape with corners moved by up to 6 units, each at .15 to .2. Overlaps make the strengths.
3. **Dark edge:** own effect: sample `picture()` at 8 points 4 units away; where their mean cover is under 1, darken by up to .2.
4. **Granulation:** in the same effect, multiply by `1 - .12 * clouds(at * 40)`.
5. **Glazes:** draw the layer with `multiply`, so paper and lower washes show.
6. **Lost edge:** three ellipses of paper colour at .3 over one side.

## Goes well / badly with

Well: stories, walking, puzzles, gardens, calm platforms. Badly: many small enemies, bullets, dense numbers.

## What gives it away

- *A watercolour filter over flat shapes:* same noise everywhere. Vary water: some stains flat, some grainy.
- *Everything soft:* keep two edges in three crisp.
- *Rainbow splashes:* three hues, no more.
- *Brush-stroke frames and splatter in corners:* remove them.

From: [Dordogne, art director](https://gamedeveloper.com/design/q-a-hand-painting-the-watercolor-world-of-i-dordogne-i-); [Gris, Nomada Studio](https://www.gamereactor.eu/what-does-gris-mean-we-talk-to-nomada-studio/): frames drawn digitally, colours unlocked; [Curtis and others, Computer-Generated Watercolor](https://www.cs.princeton.edu/courses/archive/fall00/cs597b/papers/curtis97.pdf): dark edges, granulation, glazing; Steam screenshots, seen and measured: [Gris](https://store.steampowered.com/app/683320), [Dordogne](https://store.steampowered.com/app/1272840), [Child of Light](https://store.steampowered.com/app/256290). The numbers that do not say that they are measured are ours, to start from.
