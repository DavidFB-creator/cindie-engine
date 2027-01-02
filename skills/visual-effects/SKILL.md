---
name: visual-effects
description: Hits, explosions, smoke, fire, water, rain, magic, trails and danger marks that are understood and do not hide the game - their three parts, numbers and recipes. Use it when something happens and is not noticed, or when the screen is a mess of sparks. Not for hit pauses (game-feel).
license: MIT
---

# Effects

An effect answers a question: what has happened, where does it hurt, or how is somebody? **Write its sentence first:** "inside this ring, it will hurt in half a second". If there is none, it is an ornament, and there are enough.

A small game needs six: dust, a hit, an enemy that falls, being hurt, something picked up, and danger that is announced. `examples/sparks` has twenty on the same yard, one by one, slowly if you want, and with how long each part lasts. They are in `src/recipes.c`.

## The order

1. **What matters, alone.** With flat shapes, and as big as what really hurts. Go on when a still picture explains it.
2. **Its three parts:**

| | How it is | How long |
|---|---|---|
| it is announced | small, towards the inside, not bright | the hero, nearly nothing. An enemy, from 0.4 to 0.8 s: it is its warning |
| it happens | the brightest, hard edges, big at once | the first quarter of it, 0.06 to 0.2 s |
| it goes away | it gets darker, smaller, breaks up | the rest. It never asks to be looked at |

3. In grey first, and then the colours.
4. **What only makes it nicer:** darker, softer, less, and **under** everybody.
5. Its sound, when it happens, and not when it is announced.
6. **Look at the worst moment,** and not at the effect alone. Then take out.

Half of the 266 effects of *Mindustry* last half a second or less. If two are seen one over the other, they last too long.

## What goes over what

From behind to in front: stains on the floor, smoke and dust, what can be picked up, enemies, the hero, what the hero throws, **what enemies throw and the danger**, and the numbers.

```c
draw_marks();            // rings and edges on the floor
particles_draw();        // smoke, dust: behind everybody
draw_everybody();
draw_danger();           // rings, beams, shots: by hand, on top
particles_draw_above();  // the sparks of a blow, which are .above
```

- **What hurts, on top, and never transparent.** When it stops hurting, it goes **at once**: if it fades slowly, people wait for a smoke that does nothing.
- The hero's and the enemies', in two ways: a family of colours **and** a shape. Long and thin is mine, round and with a dark edge is theirs.
- What is behind, in the middle: neither white nor black, so that both are free. That is how the yard of `sparks` is.

## Something hot

It always gets darker: white, `FFF3B0`, `FFC93C`, `F07A28`, `A83A24`, and grey smoke. Take yours from the colours of your game: the same purple and blue light on everything is what comes out of any machine.

## Numbers to start with

For a hero of some 90 units, as in `sparks`. They are ours, and have been looked at there. `drag` is what makes an explosion: without it, sparks go at the same speed and look like a screensaver.

| | How many, and how long | How it moves | What it must not hide |
|---|---|---|---|
| **a hit** | 8 sparks, 0.12 to 0.28 s, and a star of 0.06 | away from who hits, 150 to 450, drag .97 | the pose of who is hit |
| **a big hit** | 20, up to 0.42 s; a ring from 12 to 92 in 0.16 | the same, up to 800 | the hero |
| **an explosion** | a white disc of 0.07 s, a ring of 0.2, 24 sparks up to 0.5, and 11 of smoke up to 1.1 | 250 to 900, drag .98 | what enemies throw, and who is still there |
| **somebody falls** | 20 bits **of their own colours**, up to 0.9 s | up and then down, gravity 900 | what they leave |
| **dust** | 4 when jumping, 10 when landing, 0.5 s | to both sides, drag .93 | the feet |
| **a dash** | 4 copies in one colour, 0.28 s each | they stay where they were | which one is the real one |
| **picked up** | 12 glints, 0.45 s, a ring, and the number going up | all round, 120 to 340 | the next one |
| **healing** | 8 **crosses** that go up, 0.8 s | slower and slower | the bar of life |
| **poison** | an edge that is seen, and bubbles that burst | up | where it begins |
| **danger on the floor** | the edge, which is where, and it fills up, which is when | | it is the one that is over the others |
| **a beam** | a thin line, 0.6 s; then as wide as what hurts, white inside; it gets thin in 0.1 | | its true width |
| **magic that is coming** | 16 dots **towards** the middle, and a core that grows | quicker and quicker | |
| **smoke that goes on** | 11 a second, up to 1.8 s, from 26 to 96 | up, gravity -40 | where one stands |
| **fire** | 34 a second, `light`, up to 0.75 s, over a base that does not move | up, gravity -190 | its base: it is where it burns |
| **water** | 15 drops, 0.75 s, and flat rings on it | up, gravity 1100 | the edge of the water |
| **rain** | 150 thin lines, not particles | always the same ones, round and round | nothing that hurts is thin and tilted |
| **snow** | 110 dots | slowly, swaying | what is white and can be picked up |

Each material is a `ParticleKind` of its own, and it has to be `static const`: the engine keeps where it is. What goes on all the time is thrown by time, and not by picture:

```c
for (owed += 11 * dt; owed >= 1; owed--) { particles_throw(&SMOKE, x, y, 1); }
```

**How far will it go?** With `keep = 1 - drag` and no gravity, `speed * (1 - keep^life) / -ln(keep)`. Choose how far first, and work out the speed: a spark at 450 with .97 goes some 80 units.

## Not too much

- In a very bad second, with everything at once, some 300 bits are enough: there is room for 4000, but not in the eyes.
- One of smoke covers as much as fifty sparks. Take out smoke first, then half of the sparks when there are more than ten hits a second. **Never a warning, nor the edge of what hurts.**
- White is for 0.07 s. White, `bloom` and everything at once is a stain.
- **Three flashes a second at most,** in the whole screen: one each 0.34 s. Orange does not save it, it also counts. The other explosions begin at the ring.
- With `settings.calm`: no white, no `shake`, no `split`, and a third of what is an ornament. The ring and the warning stay. Particles do not know about it: throw fewer.

## What goes wrong nearly always

| | |
|---|---|
| the same round burst for everything | without sound, a prize is taken for a blow. Another **shape** and another way of moving, and then the colour |
| it lasts too long | half, and look again |
| it did not even touch me | draw what hurts over it, and compare |
| it comes out late | in the same step as the rule |
| smoke and sparks in one throw | orange smoke. One for each material |
| nobody knows where the hero is | the picture of the worst moment, small, and in grey |

## Check it

- [ ] `film: 8` over it: the brightest is at the beginning, and each picture is darker.
- [ ] The same moment with and without what is an ornament: a bot that dodges is hit the same times. If not, something is hidden, or touches the rules.
- [ ] `flashes.py` at the worst moment, also with `setting calm 1`.
- [ ] `colors.py` with what the hero throws, what enemies throw, and a prize.
- [ ] `measure` at the worst moment.

Only a person knows if it feels heavy, or if it tires after ten minutes. After each death, ask: **what hit you?**

From: [how Riot makes those of League of Legends](https://www.vfxapprentice.com/blog/10-league-of-legends-vfx-design-tips), told by others, and [why they are clear](https://www.leagueoflegends.com/en-us/news/dev/clarity-in-league/); the code of [Mindustry](https://github.com/Anuken/Mindustry/blob/master/core/src/mindustry/content/Fx.java) and of [Celeste](https://github.com/NoelFB/Celeste/blob/master/Source/Player/Player.cs); [explosions](https://www.slynyrd.com/blog/2020/12/14/pixelblog-31-shmup-sprite-design) and [beams](https://www.slynyrd.com/blog/2021/2/15/pixelblog-32-shmup-design-part-2), by SLYNYRD; [what goes over what](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101), and [flashes](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html).

Also: `game-feel` for the pause and the push, `enemies` for the warning, `sound`, `accessibility`.
