---
name: art-direction
description: Chooses how a game made with C-Indie Engine looks, and keeps it that way - flat shapes, paper, cartoon, neon, minimal, silhouettes, pixel art, painted images - with its colours, letters, light and what to draw each thing with. Use it before drawing anything in a new game, when a game looks like the examples, plain, messy or as if each part were from another place, or when somebody asks for a style that is not pixel art.
license: MIT
---

# How a game looks

The engine has no style. It draws sharp shapes at any size, images, light and effects, so nearly any look can be made with code alone. The examples have five different ones: look at their pictures, and **do not copy any of them**.

## Decide this first, in five lines

Write it in the `AGENTS.md` of the game, and follow it to the end:

1. **What it feels like**, in three words: "warm, clumsy, handmade".
2. **What everything is made of**: only one of the ways of the table below.
3. **Five colours**: what is behind, the player, what is good, what is bad, and one to be used only for what matters the most.
4. **Letters**: smooth or pixel. Another typeface can be put in `assets/fonts`, if its licence lets you.
5. **What it will never have.** "No lines", "nothing straight", "nothing that shines". This is what makes a style, more than all the rest.

## Ways of drawing

| | With what | Goes well with |
|---|---|---|
| **Flat** | `draw_round_polygon`, `draw_circle`, `draw_ellipse`; two tones of each colour, no lines. See `examples/cards` | nearly everything; the best one to start |
| **Paper** | the same, with a shadow under each piece: draw it in black at `.2f`, 4 to 8 units lower. Rough edges and slow movements | stories, puzzles, children |
| **Cartoon** | the shape in dark, 5 bigger, and over it in colour; big eyes; everything stretches when it moves | platforms, fights, jokes |
| **Neon** | black behind, only lines with `draw_stroke`, and `screen_effects.bloom` at .75. See `examples/neon` | shooters, rhythm, racing |
| **Minimal** | two or three colours, a lot of air, and one shape for each idea | puzzles, mobile |
| **Silhouettes** | everything in front in nearly black, and light only behind, in three layers | sad, scary or quiet adventures |
| **Pixels** | the skill `pixel-art`. See `examples/caves` | all the classics |
| **Lights** | `draw/lights.h` over any of the others: draw it all as if it were day, and then darken it. See `examples/museum` | hiding, fear, caves, nights in a city |
| **Images** | PNG from an artist, with `image_load(name, false)`. Layers, tilts and effects make them alive | cards, adventures |

A drawing in code is a function that draws around 0, 0. Then it can be moved, turned, made bigger and flipped with `transform_`, and it moves on its own if it takes the time.

```c
static void frog(float squash) { // squash: from -1, stretched, to 1, flat
    transform_push();
    transform_scale(1 / (1 - .25f * squash), 1 - .25f * squash); // what it loses one way, it gains the other
    draw_ellipse(0, -18, 26, 20, color_hex(0x5FA84E));
    for (int k = -1; k <= 1; k += 2) {
        draw_circle(13 * (float)k, -36, 9, color_hex(0x5FA84E));
        draw_circle(13 * (float)k, -37, 5, COLOR_WHITE);
        draw_circle(13 * (float)k + 1, -37, 2.5f, COLOR_INK);
    }
    transform_pop();
}
```

When a drawing takes many shapes, `layer_begin()` turns it into an image, which can shine, flash, burn or have a shadow of its own shape.

## Colours

**The ones that you know by heart are the ones that everybody has.** A small model made four games for us, one after the other: three of them had a night blue behind, and three had exactly the same yellow, `0xFFD166`. Others that come out on their own: `0xFF6B6B`, `0x4ECDC4`, `0xE76F51` with `0x2A9D8F`, and `0x1A1A2E`. If yours are among those, you have not chosen yet.

Take them from **a thing that exists** and has to do with your game, and say which: the tin of some sardines, a bus ticket, the tiles of a kitchen, a football shirt from the eighties, a box of plasters. Write its colours as you would to somebody who does not see it, and only then in numbers. Things have odd colours together, and that is why they look true.

- Start from what is behind. Dark behind and light in front, or the other way round, but **the same in the whole game**.
- What is played has more colour than what is behind. If everything shouts, nothing is heard.
- Shadows are not grey: they are the same colour, darker, and turned a bit towards the one of the place: bluer by day, and something else under a green lamp. `color_mix(color, night, .35f)`.
- Good and bad are not told apart only by red and green: one man in twelve does not see it well. They also have another shape.
- `color_contrast(letters, behind)` has to be 4.5 at least, and 3 if they are big. **Measure also the player, what is good and what is bad**, over the lightest and the darkest thing that can be behind them: 3 at least, or a line around that gives it. It can be done before drawing anything.
- **Who shouts most.** Put in order, from 1 to 5, what the player has to notice, by how much it hurts, and whether it can still be avoided. Each step has less light, less colour and less size than the one before.
- **What is drawn is what hits**, or a bit more. In a still picture of a shot, it is seen where it goes.
- An explosion is at its brightest at once, in the first quarter of its life, and then it goes out. If it grows slowly, it looks soft.

## So that it does not look poor

- The same thickness of line, the same roundness and the same light in everything.
- Nothing is completely still: what is alive breathes, what is light sways, what is magic floats. A couple of units are enough.
- Every thing that touches the floor has a shadow.
- Behind there are at least two layers, and one of them moves a little with the camera.
- Leave air. An empty place beside what matters is not wasted.

## So that it does not look made by a machine

People notice it in a second, and stop trusting the rest. It is not one thing: it is having taken the first idea in all of them.

| The first idea | Instead |
|---|---|
| a night with stars and a moon, in dark blue and yellow | an hour and a place that are of this game: a kitchen at seven, a car park in the rain, a beach at noon |
| a gradient from blue to purple, and everything shines | two flat colours that nobody would put together, and light in one place only |
| the same rounded box for everything | what goes together, without a box; and if there is one, each kind with its own shape |
| three equal cards in a row | one big thing and two small ones. Order them by what matters |
| all centred, all the same size | a side that weighs more. Something enormous, and something tiny |
| "Lumina", "Echo", "Nova", "Aether" | a name with something of this game: what is done in it, a joke, a word of the one who makes it |
| "Embark on a magical journey through a world of wonder" | "Catch the coins, not the bombs" |
| a line under each title that explains the title | nothing. If it needs to be explained, change the title |
| tips, versions, credits and little icons all over the screen | only what is needed now. Each text has to earn its place |
| everything perfect and symmetrical | something a bit crooked, that somebody has decided |

Give it **one thing that only somebody would have put there**: the ghost that yawns if you leave it alone, the golem with moss in its hair, a sound made with the mouth. One is enough, and it is what will be remembered.

## Look at it

Put a picture of your game beside those of the examples. If somebody could think that they are the same game with another skin, change point 2 or 5. Then look at it very small: what is seen first has to be the player.

And put one small picture of each place and each screen in a row. If two are the same, or one is from another game, it is seen at once.
