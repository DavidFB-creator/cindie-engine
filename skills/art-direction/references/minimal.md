# Minimal and abstract

A diagram that is alive; it feels calm, clever and under control, until it is not.

## Look at

- **Mini Metro**: one colour is 60 to 91 % of the picture, and 1 to 5 tones make 90 % of it (measured). Lines of about 7 units, stations of 10 of radius with a white ring, turns only at 45°.
- **Mini Motorways**: same calm, but solid: roads of about 30 units, blocks with a long flat shadow at 45° to the lower right.
- **Monument Valley**: one building, air all around, and a figure of 33 units.

## Rules that make it

- Background: one flat tone, 60 % or more of the picture.
- At most 3 line widths: 1 (grid), 3 (detail), 7 (what is played).
- One set of angles: 0, 45, 90. One radius: 12.
- At most 6 shapes that mean something, and each means just one thing.
- Colour is information. Nothing decorative has a saturated colour.
- Margins of 48; 24 between things; nothing nearer than 12.
- Each thing on screen answers "what does the player do with it?"; if not, out.

## Colours

Choose the ground, then an ink, then as many signal colours as the rules need, all of similar strength. Always pair colour with shape: Mini Metro does, on a neutral ground. Example, **the painted lines on a school gym floor**:

| Hex | Role |
|---|---|
| `#E8C48F` | varnished floor: ground |
| `#FDFBF4` | tape: rings, paths not in use |
| `#33281E` | ink: letters, stations (8.7:1) |
| `#1F6547` | handball green: line A |
| `#2B5C8A` | volleyball blue: line B |
| `#A92E20` | basketball red: line C, and overload |

The three signals have 4.1 to 4.2:1, so none shouts over the others.

## Light and depth

None, or exactly one trick: a flat shadow at 45°, 12 to 20 long, ground colour × .8, no blur. Order is by overlap only.

## Letters and menus

A geometric or road-sign sans: **Jost**, **Overpass** (OFL). Mini Metro kept Helvetica. Two sizes: 18 and 44. Buttons are the pieces of the game: a circle of 22 with a mark. Panels are empty ground, not boxes. The menu is a level that plays itself.

## How it moves

Things grow along their own path: a line at 900 units a second, a new station from 0 to 1 in .25 s with 8 % overshoot. Trouble is a slow pulse (1 s), faster as it gets worse. Camera zooms out so slowly that it is not noticed. Never: shaking, sparks, spinning.

## How to draw it

1. **Lines:** `draw_stroke` at 7; round each corner with `curve_quadratic`, 12 before and after it, 8 steps.
2. **Two lines together:** offset them by 7 along the normal, no gap, as in the metro maps.
3. **Station:** `draw_circle` 12 in tape colour, then 10 in ink.
4. **Long shadow:** the shape drawn 14 times, one unit further each, in a layer of one solid colour; then the layer at .2. Overlaps do not add up.
5. **River:** one stroke of 46 in a tint, and one of 42 over it: a border for free.
6. **Overload:** `draw_stroke` of 4 along a `curve_arc` that closes as time runs out.

## Goes well / badly with

Well: puzzles, traffic, networks, management, phones. Badly: characters, stories, jokes, horror.

## What gives it away

- *Empty instead of minimal:* no tension in the placing. Put the weight to one side, leave one big void.
- *Pastel cards with soft shadows:* that is an office app. Flat ground, no cards.
- *Icons with four widths:* redraw all at 3.
- *Seven signal colours that look alike:* stop at 5, and add shapes.

From: [Mini Metro, postmortem](https://www.gamedeveloper.com/audio/postmortem-dinosaur-polo-club-s-i-mini-metro-i-): metro graphics, Helvetica, nothing heavy in art; [Mini Motorways](https://gamedeveloper.com/audio/-i-mini-motorways-i-and-the-delicate-art-of-marrying-complexity-and-minimalism): colour, shape and colour blindness; Steam screenshots, measured with a ruler: [Mini Metro](https://store.steampowered.com/app/287980), [Mini Motorways](https://store.steampowered.com/app/1127500), [Monument Valley](https://store.steampowered.com/app/1927720). The numbers that do not say that they are measured are ours, to start from.
