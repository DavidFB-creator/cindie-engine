---
name: art-direction
description: Chooses how a game looks and keeps it that way - 36 drawing styles - flat, cartoon, anime, comic, paper, clay, poster, watercolour, oil, ink, silhouettes, minimal, isometric, one bit, neon... - with their rules, colours, letters and how to draw them. Use it before drawing anything, or when a game looks plain, messy or like an example. Not for drawing pixels (pixel-art).
license: MIT
---

# How a game looks

The engine has no style. It draws sharp shapes at any size, images, light and effects, so nearly any look can be made with code alone. There are many of them below, to choose from. The examples have theirs: look at their pictures, and **do not copy any of them**. An agent that began from the code of `neon` planned a warm fireplace, and made a ship in a grid again.

## Decide this first, in five lines

Write it in the `AGENTS.md` of the game, and follow it to the end:

1. **What it feels like**, in three words: "warm, clumsy, handmade".
2. **How it is drawn**: only one of the ways of the table below, and its page read.
3. **Five colours**: what is behind, the player, what is good, what is bad, and one to be used only for what matters the most.
4. **Letters**: smooth or pixel. Another typeface can be put in `assets/fonts`, if its licence lets you.
5. **What it will never have.** "No lines", "nothing straight", "nothing that shines". This is what makes a style, more than all the rest.

## Ways of drawing

Each one has its page, with its rules in numbers, how it moves, its letters, how to draw it here and what gives it away. **Choose two, read both pages, and keep one.** Nearly all of them can be seen on the same street in `examples/styles`: go from one to another with the arrows.

| | It feels | Goes well with | Page |
|---|---|---|---|
| **Flat, with long shadows** | clear, calm, like a toy | strategy, towers, cities | `references/flat-long-shadows.md` |
| **Cartoon with a thick line** | round, cross and funny | fights, platforms, towers | `references/thick-outline-cartoon.md` |
| **Cartoon of the 1930s** | joy with teeth | bosses, rhythm, one screen | `references/rubber-hose.md` |
| **Clear line** | sunny, curious, exact | exploring, mystery, building | `references/clear-line.md` |
| **Printed comic** | loud and quick | fights, heroes, detectives | `references/comic-halftone.md` |
| **Cut paper** | close, patient, playful | stories, puzzles, children | `references/cut-paper.md` |
| **Clay and felt** | clumsy, tender | comedy, adventures | `references/clay-felt.md` |
| **The fifties** | clever, elegant, dry | puzzles, cards, music | `references/mid-century.md` |
| **Poster** | bold, rebellious | action, heists, loud menus | `references/constructivist-type.md` |
| **Two inks** | popular, made by somebody | villages, food, cards | `references/printed-matter.md` |
| **Folk art** | proud, generous | legends, feasts, cards | `references/folk-pattern.md` |
| **Pen and brush** | alive, intimate | adventures, myths | `references/ink-and-brush.md` |
| **Watercolour** | tender, remembered | stories, gardens, walking | `references/watercolour.md` |
| **Layers of haze** | slow, far away | gliding, running, quiet stories | `references/layered-haze.md` |
| **Silhouettes** | small, alert | fear, chases, sneaking | `references/silhouettes.md` |
| **Minimal** | calm, under control | puzzles, networks, phones | `references/minimal.md` |
| **Seen from a corner** | a world on a table | building, tactics, towers | `references/isometric-toy.md` |
| **One bit** | strict, mysterious | mystery, one button, jams | `references/one-bit.md` |
| **Pixels with lamps** | nostalgic and alive | adventures, role playing, farms | `references/pixel-lights.md`, and the skill `pixel-art` |
| **Neon** | fast, exact | shooters, rhythm, races | `references/vector-neon.md` |
| **Blueprint** | clever, exact, not built yet | building, heists, puzzles | `references/blueprint.md` |
| **Terminal** | lonely, tense | mystery, words, machines | `references/terminal.md` |
| **Collage of old pictures** | learned and absurd | jokes, point and click | `references/photo-collage.md` |
| **Paint on a wall** | free, quick, forbidden | action, skating, sneaking | `references/street-art.md` |
| **Old computer** | funny, and a bit sad | detectives, stories | `references/early-web.md` |
| **Shadow theatre** | a tale told at night | legends, puzzles | `references/shadow-theatre.md` |
| **Pixels on a stage** | a treasured toy theatre | role playing, by turns | `references/hd-pixels.md` |
| **3D of the nineties** | a dream half remembered | fear, exploring | `references/early-3d.md` |
| **Anime** | close, young, dramatic | visual novels, role playing, duels | `references/anime-cel.md` |
| **Japanese print** | calm, wide, a bit cold | travel, weather, cards | `references/woodblock.md` |
| **Old manuscript** | learned, holy and silly | turns, mysteries, beasts | `references/manuscript.md` |
| **Stained glass** | holy, old, fragile | puzzles, legends, bosses | `references/stained-glass.md` |
| **Art nouveau** | elegant, enchanted | cards, romance, magic | `references/art-nouveau.md` |
| **Art deco** | rich, proud | casinos, detectives, cities | `references/art-deco.md` |
| **Oil paint** | heavy, human, true | stories, war, sad places | `references/painted-oil.md` |
| **Chalk and crayons** | warm, funny, free | physics, memories, jams | `references/chalk-crayon.md` |

Lights go over any of them: draw it all as if it were day, and darken it after with `draw/lights.h`, as in `examples/museum`. And images of an artist, in PNG, come in with `image_load(name, false)`.

**Take the rules of the page, and not its colours.** The palettes that are there, and those of the examples, are of the thing that each one says. Somebody else has already read them: look for your own thing.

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

**The ones that you know by heart are the ones that everybody has.** A small model made four games for us, one after the other: three of them had the same night behind, and three exactly the same yellow. `build` tells you if it sees them.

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

**Who is in it** is half of how it looks: kinds of characters, how each one is drawn with code, and how to make several of one family are in `animation`, in its page `characters`.

## Look at it

Put a picture of your game beside those of the examples. If somebody could think that they are the same game with another skin, change point 2 or 5. Then look at it very small: what is seen first has to be the player.

And put one small picture of each place and each screen in a row. If two are the same, or one is from another game, it is seen at once.
