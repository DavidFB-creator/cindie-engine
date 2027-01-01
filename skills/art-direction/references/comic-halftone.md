# Comic book with printed dots

A cheap comic, just printed and still smelling of ink: loud, quick and proud of it.

## Look at

- **Hi-Fi Rush**: a purple floor covered with a fine grid of dots; blows are flat white and yellow shapes with points. Its team worked with three words: colourful, clean, sharp.
- **Hi-Fi Rush**, effects: big, very short, on the beat, and mostly without transparency; they go by dissolving.

## Rules that make it

1. Black does a lot: 15-25 % of the picture, in solid pieces.
2. Line from 2 to 5 units, thick outside, pointed at its ends.
3. Real comics mixed three inks in few steps: 64 colours with white, and some publishers used 32. Take 6-8 and no gradient.
4. Dots only in **one** middle tone: every 8 units, radius from 1.5 to 3.5.
5. Inks had each its own angle: 45°, 75° and 105°. With one only, use 45°.
6. Dots stay fixed to the page, not to the character.
7. Each ink a bit out of place: 1-1.5 units.
8. White gutters of 8-12 units between panels, and borders of 3.

## Colours

Pure inks, and their tints of a quarter and a half. Example, from **the wrapper of a chewing gum with a comic strip**:

| Role | Hex |
|---|---|
| Paper | `#F5EBD2` |
| Line, shadow, letters | `#15130F` |
| Player and blows | `#D92B2B` |
| Places, cold shadow | `#2FA4D9` |
| Noises, prizes | `#F7D417` |
| Skin, red at a quarter | `#F4B3A0` |

Yellow on paper is 1.2: 1: always with a black line. Black on yellow gives 12.7.

## Light and depth

One hard light; half of a face may be plain black. Far things: no black, only cyan and dots.

## Letters and menus

**Bangers** for noises and titles; **Comic Neue** for speech (both OFL, checked). Panels are vignettes, one of them tilted 3-5°. Buttons are captions: yellow boxes with a line of 3. A balloon has one tail, which points to a mouth.

## How it moves

Poses, not paths: 3-4 drawings for a blow, and the strongest stays 0.1 s. Noises enter at 130 % and settle in 0.12 s, live 0.5, and leave at once. Panels slide in 0.2 s. Never: soft fades, slow bounces, blur.

## How to draw it

1. **Dots**: an effect of the game for layers: turn the place on the screen 45°, take its distance to the centre of the nearest cell of 8 units, and compare with the tone. Edge of 0.7 units so that it does not boil.
2. **Without a shader**: rows of `draw_circle()` in a layer with `multiply`, radius from 3.5 to 0 along the shape.
3. **Ink out of place**: draw the colour layer moved (1.2, .8) under a layer that has only the line.
4. **Star of a blow**: a fan of triangles, 9-13 points, radii changing between 1 and .55; black at 1.1, yellow at 1, white at .6.
5. **Speed lines**: 20-30 thin triangles from the border to the centre, leaving free a circle of 180; 0.15 s, and none with less motion.
6. **Panels**: `clip_begin()` for straight ones, each with its own camera.

## Goes well / badly with

Well: fights, rhythm, detectives, heroes, turn-based blows. Badly: calm games, tiny units (dots eat them), long sessions of numbers.

## What gives it away

- Dots over everything → one tone, in shadow or sky.
- "POW!" each time → noises of this game: what does a pan sound like?
- Dots that swim when the camera moves → fix them to the screen.
- Yellow star behind every title → a caption, or a cut panel.

From: [CGWorld](https://cgworld.jp/article/202306-hifirush01.html); [Legion of Andy](https://legionofandy.com/2016/08/26/ben-day-dots-part-8-1930s-to-1950s-the-golden-age-of-comics/); pictures of [Hi-Fi Rush](https://store.steampowered.com/app/1817230/). The numbers that do not say that they are measured are ours, to start from.
