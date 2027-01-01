# Printed matter: riso, screen print, linocut, matchbox labels

It came out of a press, a bit crooked, with ink you could smell; it feels cheerful, popular and made by somebody.

## Look at

- **Matchbox labels** of Eastern Europe and Japan, middle of the 20th century: a few simple shapes, solid bright colours and big letters, because they were small and the presses poor.
- **Risograph**: one ink at a time, see-through, so two of them make a third; they never line up perfectly, and big blocks come out uneven.
- **Ape Out**: silhouettes in flat colour with the speckle of a dry print.

## Rules that make it

- Paper and **two or three inks**. Any other colour is one ink over another.
- Inks are out of place by 2 to 4 units, the same way in the whole screen.
- Colours overlap by 3 units where they meet, so that no gap shows.
- Tones only as dots or grain: 20, 50 and 100 %.
- Lines 3 to 6, from thick to thin, cut ends; nothing under 2.
- Shapes as if cut with a knife: few corners, flat sides, no perfect curves.
- A border around the picture and letters inside the drawing, not over it.

## Colours

Choose two inks whose overlap is dark enough to draw with. Example, **a tin of smoked paprika**:

| Hex | Role |
|---|---|
| `#F4E3BF` | paper: ground, light |
| `#C8321F` | ink 1, paprika: player's things, roofs, what matters (4.2:1) |
| `#1E4D3B` | ink 2, green: land, letters (7.6:1) |
| `#BF2D17` · `#1D452C` | the same inks as they look multiplied on that paper |
| `#180F07` | both: lines, shadows, enemies |

Half tones of each ink give pink and sage for free.

## Light and depth

Light is paper. Shadow is the second ink at 50 % in dots, at one side, always the same. Far: grain of one ink; near: both, solid. No blur, no gradients without grain, no glow.

## Letters and menus

Letters of a poster press: **Alfa Slab One** for titles, **Patua One** for the rest (OFL); one ink only, since in two they blur when out of place. Menus are labels: a double border, a word in an arc, a number, a little drawing. Chosen: paper and ink change places. Prices, in a star or a seal.

## How it moves

Like paper puppets: 3 to 6 poses at 8 to 10 a second, turns of a few degrees, hops. A stamped thing falls from 1.15 to 1 in .1 s and its ink darkens. The grain stays on the sheet and **does not boil**. Screens change as another ink comes down, .2 s each.

## How to draw it

1. **One layer for each ink:** draw the scene twice, in greys as amount of ink; put each layer with `tint` of its ink and `multiply`, over paper.
2. **Out of place:** the second layer at (3, -2), turned .002.
3. **Dots:** own effect: cell of 6 units turned 45° (75° for the other ink), dot radius `3.4 * sqrt(amount)`.
4. **Dry ink:** cover `*= 1 - .25 * step(.72, clouds(at * 60))`, fixed to the sheet.
5. **Cuts:** in dark areas, strokes of paper colour 2 to 4 wide, 14 to 40 long, following the form, 10 apart.
6. **Paper:** fibres at .04, multiplied over all, letters too.

## Goes well / badly with

Well: villages, food, fairs, politics, cards, tower defense, short funny games. Badly: horror in the dark, realism, many kinds told by colour.

## What gives it away

- *A "retro" texture over ten colours:* count inks. More than three, start again.
- *Everything torn and stained:* wear in one place in five.
- *Dots of different sizes in each object:* one grid for the sheet.
- *Yellowed paper and a western typeface:* choose a country, a year and a thing.

From: [Matchbox art, Collectors Weekly](https://www.collectorsweekly.com/articles/the-mid-20th-centurys-most-brilliant-matchbox-art/); Riso guides: [Illinois](https://web.faa.illinois.edu/app/uploads/sites/6/2021/05/riso_print_guide.pdf), [MCAD](https://intranet.mcad.edu/sites/default/files/docs/riso-info.pdf), [MICA](https://www.mica.edu/campus-life-and-resources/places-and-spaces/maker-spaces-fabrication-studios/printmaking-studio/risograph-file-prep/); [Ape Out screenshots](https://store.steampowered.com/app/447150). The numbers that do not say that they are measured are ours, to start from.
