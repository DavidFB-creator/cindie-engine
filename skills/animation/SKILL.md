---
name: animation
description: How many poses each movement needs, how long each one lasts, and what moves with code - walking, jumping, hitting, idling, bosses. Use it when something slides, floats, looks stiff or robotic, or when drawing any movement. Not for how a hit is felt (game-feel).
license: MIT
---

# Animation

In a game, moving is saying something: what is about to happen, what has happened, and how much it weighs. Begin where the player decides: the attacks of the enemies, the one of the hero, landing, and being hurt. Few drawings well timed are better than many: the people of *Shovel Knight*'s villages stand with two.

## The order

1. **The times first, with boxes:** warning, blow, recovery. Go on when the fight is fair without any drawing.
2. **One drawing for each pose that matters.** All in black, each one says what it is.
3. **Into the game, with uneven times:** the poses are held, and the way between them is rushed. In an `Animation`, `lasts` says how long each drawing is seen. The whip of Richter, in *Symphony of the Night*, is six poses of 0.03 s, and the last one of 0.27.
4. **Code before more drawings:** squash, lean, a trail, a push, dust.
5. **One more drawing only where the eye gets lost.**
6. Take them out one by one until it gets worse, and put the last one back. In *Skullgirls*, a fall went from 21 drawings to 15, and hit harder.

## How long

| | Warning | Blow | Held | Back |
|---|---|---|---|---|
| a sword | 0.10 s | 3 of 0.05 | 0.10 | 0.05 |
| a spear | 0.20 | 3 of 0.05 | 0.15 | 0.05 |
| a hammer | 0.25 | 2 of 0.05, and 1 where it bounces | 0.30 | 0.10 |

- **The hero warns hardly at all,** up to 0.05 s in a quick game: more is felt as delay. The weight is in the end, which is held. **An enemy warns a lot:** 0.34 s at least, and 0.8 the first time.
- What hurts is there only during the blow, and right where it is drawn.
- Running: 4 drawings of 0.16 s, or 8 of 0.08. A small quick hero, half of that. In *Sonic* and in *Mario* it depends on how fast one goes, and not on the clock.
- Standing: 2 of 0.5 s, and each one of them begins at another moment, or they all breathe together.
- The drawings can go at 12 or 24 a second; **the movement always goes at all that the screen gives.** *Cuphead* does it, and nobody waits for a drawing.

```c
// a blow with three drawings. What is pressed at the end is kept, and starts when it is over
since += dt;
if (since < .05f) { pose = READY; }
else if (since < .10f) { pose = SMEAR; }       // now it hurts
else if (since < .25f) { pose = END; }
else { pose = STAND; attacks = false; }
```

## With code, and one drawing

**Squash and stretch.** It keeps its size: what it loses one way, it gains the other. And it is done from the feet, or it leaves the floor. Only what is seen; the box never changes.

```c
if (jumped) { tall = 1.3f; }
if (landed) { tall = 1 - .4f * SDL_min(fell / 1100, 1); }   // the harder it falls, the flatter
tall = follow(tall, 1, 14, dt);                            // back in 0.2 s, the same on any screen
transform_push();
transform_move(hero.x + hero.w / 2, hero.y + hero.h);      // the feet
transform_scale(1 / tall, tall);
the_hero();                                                // drawn around 0, 0, from there upwards
transform_pop();
```

**Lean** 5 to 10 degrees towards where it runs, and the other way when it stops. `transform_rotate()`.

**What follows late,** such as hair, a cape or a tail: a few points, each one going to its place behind the one before, and never further than a length.

```c
for (int i = 1; i < TAIL; i++) {
    tail[i].x = follow(tail[i].x, tail[i - 1].x - 6 * way, 14, dt);
    tail[i].y = follow(tail[i].y, tail[i - 1].y + 4, 14, dt);
    draw_circle(tail[i].x, tail[i].y, 8 - (float)i, color);
}
```

**Stop for a moment** when a blow lands: see `game-feel`. Whoever is hit trembles, less and less; where it can be hit does not.

## What goes wrong nearly always

| What is seen | What to do |
|---|---|
| it floats: all the drawings last the same | hold the poses, and 0.05 s for the rest |
| the feet slide | the drawing changes with the distance: `frame = (int)(walked / 27) % 4` |
| the hero answers late | it hits at once, and the weight goes at the end |
| something hurts in its first picture | a pose, a light and a sound before |
| what is squashed grows, or leaves the floor | `1 / tall`, and from the feet |
| each drawing is another character, which is what machines do | take one, and move its parts: the same size, the same feet, the same colours |
| everything wobbles, which is also theirs | what waits is still. What moves is looked at |

## Check it

- `film: 8` over the blow. Show only the first picture of a warning: which attack is it?
- From pressing until something changes: one picture.
- Measure on the pictures that what hurts is over its drawing, and that the foot on the floor stays there.
- Make two versions, and ask a person: **which one hits harder?**

From: [the blows, timed](https://www.slynyrd.com/blog/2025/5/23/pixelblog-56-top-down-character-attack-animation) and [the runs](https://slynyrd.com/blog/2018/8/19/pixelblog-8-intro-to-animation), by SLYNYRD, [Skullgirls](https://media.gdcvault.com/gdcchina14/presentations/833784_MarielCartwright_PowerfulAndEffective_EN.pdf), by Mariel Cartwright, [Dead Cells](https://www.gamedeveloper.com/production/art-design-deep-dive-using-a-3d-pipeline-for-2d-animation-in-i-dead-cells-i-), [Cuphead](https://gamedeveloper.com/art/animating-i-cuphead-i-the-verve-of-the-1930s-with-the-tech-of-now), [a villager of Shovel Knight](https://old.yachtclubgames.com/2020/03/creating-a-shovel-knight-character-sprite), and [following without depending on the screen](https://theorangeduck.com/page/spring-roll-call).

**Who it is** - kinds of characters, how each one is drawn with code, a cast, faces with three lines - is in `references/characters.md`. How each thing moves, with its numbers - standing, stopping, falling, being hurt, dying, opening, talking, creatures without bones, machines, water, letters - is in `references/kinds.md`, and the code for limbs, things that hang and trails, in `references/recipes.md`.

Also: `pixel-art` for the drawings, `enemies` for the warnings, `game-feel`.
