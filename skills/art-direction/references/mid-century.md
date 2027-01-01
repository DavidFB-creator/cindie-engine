# Mid-century poster and geometric illustration

An idea cut with a ruler and a compass, and a smile at the end. Clever, elegant, dry.

## Look at

- **Charley Harper**: birds reduced to circles, triangles and fine lines. He called it minimal realism, said he counted the wings and not the feathers, and gave his pictures punning titles.
- **Saul Bass**, The Man with the Golden Arm: white bars on black that move to the music and end as a jagged arm.
- **Saul Bass**, Anatomy of a Murder: a body in seven pieces of cut paper.
- **Thomas Was Alone**: coloured rectangles on black, told apart by proportion and colour; in one picture, black fills more than 90 %.

## Rules that make it

1. Only circle, arc, triangle and bar. Two or three kinds in each picture.
2. Say it with one shape fewer. If it is still understood, take away another.
3. Each character is **one** shape with one joke: a pelican is a beak.
4. 4-5 colours, flat, and no outline.
5. Choose between ruler (Harper) and scissors (Bass: no right angles, edges off by 3-8°). Never both.
6. Lines only as rhythm: bundles of 5-9, of 1-1.5 units, equally apart.
7. Asymmetry: the weight at a third of the picture; 50-60 % empty.
8. Colours that overlap make a third one.

## Colours

Warm paper, a dark that is not black, and two colours that argue. Example, from **a wool blanket on a teak sofa**:

| Role | Hex |
|---|---|
| Ground | `#EFE6D0` |
| Player, pumpkin | `#CF5A24` |
| Places, teal | `#1F6F73` |
| Plants, olive | `#8A8A3C` |
| Soft accent | `#E9A8A0` |
| Letters, danger | `#2A2826` |

Player on ground 3.3: 1; teal, 4.7.

## Light and depth

None on objects. Depth is size and overlapping. Night is another ground colour, not darkness. A shadow, if any, is one more geometric shape.

## Letters and menus

**Jost** or **Josefin Sans** (OFL, checked); for Bass, capitals cut by hand, each turned 1-3°. Big titles, aligned to one side, in two sizes: 96 and 24. Buttons are only text and a shape that comes beside it: a circle, a bar. No frames.

## How it moves

Like a title sequence: bars enter in a straight line in 0.25 s, stop dead, and wait for the beat. Shapes become others: a sun is a wheel. Things turn round a visible centre. Few poses: 2-4. Never: bounces of rubber, trembling, particles like dust.

## How to draw it

1. **Half circles and wedges**: `curve_arc()` and its centre, into `draw_polygon()` (at most half a turn at a time: no dents).
2. **Mixed inks**: the second shape in a layer with `multiply = true`: teal over pink gives its own dark.
3. **Wing**: 7 strokes of 1.5 units, the same angle between them, from one point.
4. **Cut by hand**: a rectangle as `draw_polygon()` with each corner moved up to 5 units, always the same for each one.
5. **Ink of a poster**: `grain = .05f`, and each colour with a fixed noise of 2 %. Nothing else on the screen.
6. **Change of screen**: a bar 1.4 screens long crosses at 20° in 0.35 s, and behind it is the new one.

## Goes well / badly with

Well: puzzles, cards, music, nature, elegant strategy, spies. Badly: role-playing with much equipment, gore, fine expressions.

## What gives it away

- Shapes thrown around as decoration → each one is a thing of the game.
- The teal, orange and cream of every retro poster → begin with another object.
- Atomic stars and boomerangs → look at a bird instead.
- Rectangles because there was no time → give them proportion, weight and a way to jump. Bithell did choose them because he could not draw.

From: [Design Observer](https://designobserver.com/flat-simple-and-funny-the-world-of-charley-harper/); [The Henry Ford](https://www.thehenryford.org/explore/blog/charley-harper-ford-motor-company-and-minimal-realism/); [Art of the Title](https://www.artofthetitle.com/title/the-man-with-the-golden-arm/); [BFI](https://www.bfi.org.uk/lists/celebrating-saul-basss-centenary-10-essential-title-sequences); pictures of [Thomas Was Alone](https://store.steampowered.com/app/220780/). The numbers that do not say that they are measured are ours, to start from.
