# Blueprint and assembly instructions

The world is a sheet that an engineer has drawn: only lines, measures and numbers; it feels clever, exact, and not built yet.

## Look at

- **A real blueprint of 1902**: one blue, `#1D3C57`, is 54 % of the sheet; thin pale lines, and a name under each drawing (measured).
- **Monaco**: what nobody sees is a grey floor plan, with the name of each room written on its floor; `#2D2D2D` is 48 to 64 % of it. Colour only where your thieves look (measured).
- **Door Kickers**: rooms not seen yet are flat dark blue; once seen, full colour.
- **Blueprint Tycoon**: pale walls on blue, and each room says what it is in big letters.
- **Furniture leaflets**: black and white, grey only for what matters now; each step shows the thing as it looks then; parts have numbers.

## Rules that make it

- Three widths of line, each double the last: 1 unit for measures, 2 for insides, 4 for outlines and ground. A real norm goes from .1 to 1.5 mm.
- Solid line: it is there. Dashes of 8 and gaps of 5: hidden behind. Dashes of 20: an axis.
- No fills, except what the player moves. Solid things get hatching: lines at 45°, every 12.
- Everything starts and ends on a grid of 20.
- Only 0, 30, 45, 60 and 90°, and circles.
- Each sheet has a frame at 20 from the edge, and a title box, 357 × 97, low on the right.
- 70 % of the sheet, empty.

## Colours

One dark ground, one pale line, and two signals. Not blue. Example, **raw beetroot, sliced on a green chopping board**:

| Hex | Role |
|---|---|
| `#451118` | sheet |
| `#6D323C` | grid: barely seen (1.6:1) |
| `#F6E6E2` | outlines, titles (12.9:1) |
| `#D7B4B0` | measures, notes (8.2:1) |
| `#4FC4A3` | the player, and all that moves (7.2:1) |
| `#FF7B86` | corrections: what kills (6.3:1) |

Green and red are only 1.2:1 apart: red things always carry a crossed circle too.

## Light and depth

No light, no shadows. Depth is a cut through the wall, a second view at the side, or an isometric one. Near is a thick line, far a thin one.

## Letters and menus

**B612 Mono** for notes, **Share Tech** for titles; **Architects Daughter** if it is by hand (OFL). Sizes in steps, as in the real norm: 21, 28, 42 and 84 units, and nothing under 14. Menus are the title box: sheet number, scale, revision. Levels are sheets, and lives, revisions.

## How it moves

Lines are drawn from one end to the other, .25 s each, outlines first, measures last. Machines move in straight lines or around an axis that is drawn. A mistake is crossed out in red, in two strokes of .1 s. Nothing bounces.

## How to draw it

Steps 1 to 5: drawn with it, and looked at.
1. **Grid:** `draw_line` every 20 units, .75 thick, at .55; each fifth one, 1.5 and whole.
2. **Outline:** `draw_stroke` of 4 through the corners; circles with `draw_ring`.
3. **Dashes:** there is no function: a loop of short `draw_line`, 8 on and 5 off.
4. **Measure:** two thin lines up from the corners, one across, and a triangle of 10 × 6 at each end with `draw_polygon`.
5. **Balloon:** a thin line, and a ring of 20 with its number. Fill it with the sheet colour first.
6. **Drawing itself:** keep the length of the stroke, and draw only the first part of it.

## Goes well / badly with

Well: building, puzzles, machines, robberies, strategy, teaching. Badly: feelings, faces, crowds, long fights.

## What gives it away

- *White lines on bright blue:* use three widths.
- *Numbers that mean nothing:* each measure must be true: the jump, the reach, the cost.
- *Player lost among lines:* it is the only thing filled.

From: [Drawing norms of the HAER, USA](https://www.nps.gov/subjects/heritagedocumentation/upload/HAER-Guidelines-Measured-Drawings_508.pdf): widths and letter sizes; [On instructions without words](https://justinzhuang.com/posts/wordless-instructions/); [Blueprint of 1902](https://commons.wikimedia.org/wiki/File:The_United_Insurance_Company,_Brisbane_Office_(architectural_drawing),_Jun_1902_(25478962321).jpg); beetroots: [1](https://commons.wikimedia.org/wiki/File:Beetroot_Carpaccio_(12536390013).jpg), [2](https://commons.wikimedia.org/wiki/File:Round_textured_slices_of_beetroot_(40640184925).jpg), light colours raised; Steam screenshots: [Monaco](https://store.steampowered.com/app/113020), [Door Kickers](https://store.steampowered.com/app/248610), [Blueprint Tycoon](https://store.steampowered.com/app/454060). The numbers that do not say that they are measured are ours, to start from.
