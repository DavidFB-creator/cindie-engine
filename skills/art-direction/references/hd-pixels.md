# Pixels in a deep stage

Small pixel people on a model stage with depth, blur and real light; it feels like a treasured toy theatre.

## Look at

- **Octopath Traveler II**: one sharp band in the middle; bushes and walls in front, and trees behind, are blurred. 37 to 70 % is darker than a sixth of white (measured). The figures are like flat sheets of paper, say its makers, and fitting them in was hard.
- **The first Octopath**: normal effects did not look good enough; they added a lamp to each one, so that figures cast shadows on the ground.
- **Live A Live**: one hue for each place: orange cave, green bamboo, violet night.
- **Triangle Strategy**: glitter on the water, and edges out of focus, as in a photo of a model.

## Rules that make it

- Figures of 16 to 24 pixels wide, 1 pixel = 4 units. Never turned, never blurred.
- The sharp band takes the middle 45 % of the height. All that is played happens there.
- In front: 2 or 3 dark things, blurred 11 units, only in the lower corners. Behind: blurred 7.
- Figures have a dark outline of 1 pixel; the stage has none.
- Every figure has a shadow on the ground, away from the light, all to the same side.
- One strong light for each scene; the rest, half or less.
- Textures also in pixels of 4.

## Colours

Choose one hue for the scene, then a light against it. Not teal and gold. Example, **a chestnut in its open husk, on dry leaves**:

| Hex | Role |
|---|---|
| `#30180E` | outlines, front things |
| `#653924` | near ground |
| `#A0755F` | far ground, trunks |
| `#C6956D` | air behind |
| `#F5CC9F` | light, faces (11.1:1 on dark) |
| `#E6BD24` | husk: the player (5.4:1 on near ground) |
| `#813A3D` | nut: hair, roofs |

On the far ground the player falls to 2.2:1: there the dark outline does the work (4.1:1).

## Light and depth

Three sheets: behind, stage, front. Darkness multiplies by `#9A7C86`. One lamp with a reach of 460, in the sharp band. Corners darker, .4.

## Letters and menus

Letters are smooth and fine, as in Octopath: **Marcellus** for titles, **EB Garamond** to read (OFL). Dark panels at .8, with a line of 1 unit, and what is behind out of focus.

## How it moves

Figures: 4 to 8 drawings, 8 a second, and they slide smoothly between places. The stage moves in parallax: behind .6, front 1.4. The camera is slow: 1.5 s to go near somebody. Each spell brings its own lamp, for .4 s. With less motion, no parallax in front.

## How to draw it

Steps 1 to 5: drawn with it, and looked at.
1. **Blur:** `transform_scale(.25f, .25f)`, `layer_begin(1280, 720)`, draw, `layer_end()`, and undo the scale. That image has few pixels. Draw it 8 times around a circle of 7 units, with opacities 1, 1/2, 1/3… 1/8.
2. **Front:** the same, with a circle of 11, after the lights.
3. **Figures:** `image_load(name, true)`, at whole multiples; shadow, an ellipse of 34 × 9 at .5.
4. **Light:** `lights_begin`, a lamp with `size` 20 and `glow` .15, `lights_end`.
5. **Screen:** `bloom` .3 from .7, `corners` .4.
6. **Each spell:** one more `lights_add`, and `lights_box` for the feet of each figure.
7. **Truly in 3D:** with the module `space`, and figures drawn on top where `space_seen()` says.

## Goes well / badly with

Well: role-playing, tactics by turns, villages, stories. Badly: fast action, precise jumps, tiny screens, many enemies.

## What gives it away

- *Blur over what is played:* the band is sacred.
- *Pixels of three sizes:* figures and textures at 4.
- *Figures that float:* shadow, and the light of the place on them.
- *Light that burns everything:* under 3 % of white.

From: [Octopath, its makers](https://www.unrealengine.com/en-US/spotlights/octopath-traveler-s-hd-2d-art-style-and-story-make-for-a-jrpg-dream-come-true), and [the second one](https://www.unrealengine.com/developer-interviews/octopath-traveler-ii-builds-a-bigger-bolder-world-in-its-stunning-hd-2d-style); [Chestnut](https://commons.wikimedia.org/wiki/File:Afgevallen_kastanje_van_een_Tamme_kastanje_(Castanea_sativa)_17-10-2021_(d.j.b.)_01.jpg); Steam screenshots: [Octopath II](https://store.steampowered.com/app/1971650), [Live A Live](https://store.steampowered.com/app/2014380), [Triangle Strategy](https://store.steampowered.com/app/1850510). The numbers that do not say that they are measured are ours, to start from.
