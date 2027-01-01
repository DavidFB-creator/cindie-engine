# The early web

A desktop and home-made pages from around the year 2000: loud, badly made and sincere; it feels funny, and a bit sad.

## Look at

- **Hypnospace Outlaw**: pale blue and violet frames, desktops of checks, photos reduced to few colours, letters that shine, and a striped "under construction" band. 20 colours for the system; photos go through a Floyd-Steinberg pattern; if something could not be read, being readable won.
- **Videoverse**: one ink and one ground for each theme: `#0001AA` with `#57FCFF`, or red with black (measured).
- **Emily is Away Too**: beige windows, `#E2E1CF`; each person writes in their own colours, even green on black (measured).

## Rules that make it

- Two hands. The *system*: grey or beige, straight, the same everywhere. The *people*: each page its own ground, letters and mistakes.
- Frame of a window: 2 units of light above and at the left, 2 of dark below and at the right. Pressed, the other way round.
- Title bar of 28, button of 20 × 20. No round corners, no transparency.
- Photos: at most 5 steps in each channel, squares of 2 units, with a pattern.
- Three kinds of letter on a page are a joke; five, noise.
- Each page has one thing that its owner loves, one broken, and one that moves.
- Invent every brand. Hypnospace allows no real one.

## Colours

The system is calm, so that people can shout. Not grey with teal. Example, **a bowl of liquorice allsorts**:

| Hex | Role |
|---|---|
| `#D2C4A1` | windows: the glass of the bowl |
| `#F2F2EE` | light edge, paper |
| `#19100D` | dark edge, letters (10.8:1 on windows), black pages |
| `#1F6889` | bar of the window in use (5.5:1 with white) |
| `#E39BB0`, `#97C1C5` | desktop checks, links on black (8.5 and 9.6:1) |
| `#F67A1F` | alarms and new things: with black letters (6.9:1) |
| `#F7F2B9` | titles on black (16.4:1) |

## Light and depth

Only edges of 2 units: nothing casts a shadow. What is in front has the coloured bar; the others, a dull one. Inside the pages, the opposite: gradients, flames, and balls with a shine.

## Letters and menus

System: **Pixelify Sans**. People: **Comic Relief**; serious people: **Cousine** (OFL). The engine holds two typefaces at once, so choose the system and one person; draw the other titles as images. Menus are icons of 32 pixels at double size, with the name below. Help is a window that gets in the way, and can be closed.

## How it moves

Windows open at once, without a transition. Photos load by bands from above: 8 bands, .1 s each. Small animations of 2 to 6 drawings, 8 a second. An hourglass never lasts more than 1 s of the player's time. At most one thing blinks, once a second; with less motion, none.

## How to draw it

Drawn with it, and looked at.
1. **Window:** three `draw_sharp_rect`: dark whole, light 2 smaller, body 4 smaller and moved 2. Then the bar.
2. **Desktop:** `draw_sharp_rect` of 64 × 64, by turns; keep it with `layer_keep()`.
3. **Photo with a pattern:** own effect: squares of 2 units, a 2 × 2 table `t`, and `floor(c * 4.0 + t) / 4.0`. For Floyd-Steinberg, do it beforehand, in the PNG.
4. **Gradient:** 34 strips of 10 units with `color_mix`, under that same effect.
5. **Load by bands:** `image_draw_part` from the top, one band more each time.
6. **Screen:** nothing. `lines` .1 at most: people looked at it from near.

## Goes well / badly with

Well: investigating, stories by chat, satire, puzzles, collecting. Badly: action, calm landscapes, tiny screens.

## What gives it away

- *A statue, a palm tree and a pink grid:* that came ten years later. Make the page of somebody who breeds canaries.
- *Ugly and also hard to use:* ugly is the page; the system always works.
- *Noise without people:* each page has a name, a date and a worry.
- *Real logos slightly changed:* invent the company.

From: [Hypnospace: palette, pattern, rules](https://gamedeveloper.com/business/road-to-the-igf-tholen-lasch-nelson-jr-and-cochran-s-i-hypnospace-outlaw-i-); [Jay Tholen: 20 colours](https://techraptor.net/gaming/interview/indie-interview-hypnospace-outlaw); [Liquorice](https://commons.wikimedia.org/wiki/File:Liquorice_Allsorts_in_a_glass_bowl.jpg), and [the dark blue and black](https://commons.wikimedia.org/wiki/File:LiquoriceAllsorts2003.jpg); Steam screenshots: [Hypnospace](https://store.steampowered.com/app/844590), [Videoverse](https://store.steampowered.com/app/2079180), [Emily is Away Too](https://store.steampowered.com/app/523780). The numbers that do not say that they are measured are ours, to start from.
