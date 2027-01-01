# Rubber hose, the cartoons of the 1930s

Everything dances, even the teapot, and it is a bit sinister. Joy with teeth.

## Look at

- **Cuphead**: even ink line of 2.5 to 4 units over soft watercolour; the edges of the picture come apart in red and blue.
- **Cuphead**, title card of Ms. Chalice: mint ground over 70 % of it, one dark purple for line and letters, and two yellows.
- **Felix the Cat**, redrawn rounder in the 1920s because it was quicker and more elastic.
- **Fleischer's cartoons**, the studio that kept the style the longest.

## Rules that make it

1. Arms and legs are hoses: curves with no elbow or knee. Width 10-14 units with its line, the same from end to end.
2. Bodies are made of circles and pears; head, a third to a half of the height.
3. Pie eyes: a tall black oval with a wedge cut out. White gloves, big shoes.
4. Line of 3-4 units outside, 2 inside, clean and even.
5. Two worlds: characters in flat colour with line; backgrounds painted, soft and **without** line.
6. Objects have faces, but only those that matter in play.
7. No modern thing: no neon, no glass, no thin letters.

## Colours

Aged colours: nothing whiter than cream, nothing blacker than warm ink. Characters one step stronger than the background. Example, from **an old biscuit tin**:

| Role | Hex |
|---|---|
| Cream, faces and lights | `#F2E3C2` |
| Line and letters | `#241C1A` |
| Wood, floors | `#8A5A3C` |
| Player and danger marks | `#B8453A` |
| Backgrounds | `#6F9A94` |
| Prizes | `#C99A3E` |

## Light and depth

Nearly none on characters: flat. The background has its own painted light, a pool in the middle. Oval shadow below. Near objects, dark and out of focus, frame the scene.

## Letters and menus

**Limelight** for titles and **Chango** for shouting (OFL, checked); small text in the plain typeface of the game. Menus are title cards: ornate frame, a curved line of text, two sizes. No buttons with boxes: a gloved hand points.

## How it moves

Cuphead's drawings run at 24 per second, a new one in each, while the game and positions run at 60. Loops were common in the thirties to save time and money, and they suit a game. So: loops of 8-16 poses, all on one shared beat of 0.4-0.5 s; bounce from the knees even when idle. Warn of an attack for 0.4-0.7 s with the whole body. Never: still poses, or a stop without bouncing.

## How to draw it

1. **Hose**: `curve_quadratic()` between shoulder and hand, 12 points; `draw_stroke()` at 12 units in ink, and again at 6 in colour. Keep its length: the shorter the distance, the more it bends.
2. **Pie eye**: black ellipse, and a cream triangle towards the side opposite to where it looks.
3. **Shared beat**: `bounce = fabsf(sinf(pi * beat))`; everybody's height is multiplied by `1 - .08f * bounce`, and width by the opposite.
4. **24 poses**: `floorf(time * 24) / 24` for shapes, never for position.
5. **Background**: big soft ellipses in a layer, paper noise with `multiply`, and no line.
6. **Film**: `grain = .12f`, `corners = .3f`, `split = .08f`. All at 0 when `settings.calm` is on.

## Goes well / badly with

Well: bosses, rhythm, platforms, one-screen arcade. Badly: strategy with many units, long reading, realism.

## What gives it away

- Pie eyes on a modern mascot → hoses, gloves and beat come first.
- Everybody bounces at their own time → one clock.
- Too much grain and scratches to hide the drawing → halve it.
- Old cartoons also carried racist caricatures: take the movement, never those faces.

From: [Game Developer](https://gamedeveloper.com/art/animating-i-cuphead-i-the-verve-of-the-1930s-with-the-tech-of-now); [Unity](https://unity.com/madewith/cuphead); [Wikipedia](https://en.wikipedia.org/wiki/Rubber_hose_animation); pictures of [Cuphead](https://store.steampowered.com/app/268910/). The numbers that do not say that they are measured are ours, to start from.
