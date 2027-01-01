---
name: game-feel
description: Makes a game feel good in the hands - weight, hits, jumps, shakes, sparks, pauses and forgiveness, with numbers to start from. Use it when something works but feels flat, floaty, slow or weak, or when somebody asks for juice. Not for how to draw the poses (animation).
license: MIT
---

# How a game feels

Do it in this order. The first part is worth more than all the rest: no spark can save a jump that does not answer. The numbers are where to start, not laws: change them while you play.

## 1. It has to answer at once

| Problem | What to do | Start from |
|---|---|---|
| "I pressed jump and it did not" | count a jump that was pressed just before landing | 0.1 s |
| "I was still on the edge!" | count a jump just after leaving the floor | 0.1 s |
| all the jumps are the same | if it is let go while going up, cut its speed: `if (jumping && !input.ok_down && speed_y < 0)` | multiply it by 0.45, once |
| it slides, or it is stiff | get closer to the speed that is wanted, faster on the floor than in the air | `SDL_min(dt * 16, 1)` and `dt * 9` |
| the jump floats | more gravity and more speed, for the same height | 2600 and 930, for 3.5 tiles of 48 |
| it falls like a stone at the end | a limit when falling | 1100 |
| the head hits a corner, and the jump is lost | go round it: `hero.slips = 16` in `TileBody`, and `tiles_move()` does it | 16 units, a third of a tile |
| there is no time to aim the landing | half the gravity at the top, while the button is held: `if (input.ok_down && SDL_fabsf(speed_y) < 350)`. It goes a bit higher: measure the jump again | 0.5 |
| "it did not even touch me!" | what hurts is smaller than its drawing, and what is good, bigger | 70 % and 120 % |

Height of a jump: `speed * speed / (2 * gravity)`. Time in the air: `2 * speed / gravity`; around 0.7 s feels good for a hero of one tile.

```c
since_jump = input.ok ? 0 : since_jump + dt;
since_floor = hero.on_floor ? 0 : since_floor + dt;
if (since_jump < .1f && since_floor < .1f) {
    hero.speed_y = -JUMP;
    since_jump = since_floor = 1; // so that it does not count twice
}
```

## 2. Every action has an answer

Each thing that the player does or suffers gets **a sound, something that moves, and something that stays for a moment**. The more it matters, the more of them.

| | Sound | On the screen |
|---|---|---|
| jump, land | soft, a different pitch each time (`.vary`) | 6 to 8 bits of dust at the feet |
| pick up | a bit higher each time in a row: `SDL_powf(2, steps / 12.f)` | 12 sparks, and the number jumps |
| hit something | short and dry | `EFFECT_FLASH` for 0.08 s, once in each 0.34 s and no more, it is pushed, 10 to 20 bits |
| be hurt | low | shake of 14, `split` of 1 that goes away, and 1.2 s without being hurt again |
| win | the longest one | confetti |

```c
screen_effects.shake = settings.calm ? 0.f : 14.f;                              // when it happens
screen_effects.shake = SDL_max(screen_effects.shake - dt * 40, 0);              // in every picture
```

**Stop for a moment.** When something hits, freeze whoever hits and whoever is hit: 0.04 s for a light one, 0.08 s for a heavy one, and up to 0.2 s for the biggest of the whole game, or for all the heavy ones in a fight of one against one. With many hits a second, 0.01 to 0.02 s or none: *Nuclear Throne* stops that for a bullet. `if ((stop -= input.dt) > 0) { dt = 0; }`. The sparks go on. It is the cheapest way to make a hit heavy. *Smash Ultimate* works it out from the damage, `0.65 × damage + 6` pictures of 60 a second, and with four people it is shorter, because somebody takes advantage. Whoever is hit trembles much, and who hits, little: sideways on the floor, up and down in the air, from big to nothing, and the box does not move.

**Push the camera, do not only shake it.** A push says where the blow came from, and a shake does not: some 18 units, away from where one shoots, that come back in 0.1 s. None with `settings.calm`.

**Squash and stretch.** Only the drawing, never the box: `transform_scale(1 / tall, tall)` from the feet, with `tall` at 1.3 when jumping and down to 0.6 when landing from high up, and back to 1 in 0.2 s.

**A blow has three parts:** it is prepared, it hits, and it recovers. In the hero, the first is nearly nothing, 0.05 s, because it is felt as delay; the weight goes in the end, which is held for 0.1 to 0.3 s. In an enemy it is the other way round: see `enemies` and `animation`.

**Springs.** What appears, grows or is chosen uses `Spring` or `appear()`, in `draw/ui.h`, and not a straight line.

## 3. Hold back

- If everything shakes, nothing does. Shake is for being hurt and for what is very big.
- **Three flashes in a second at most**, in one thing and in the whole screen, with any settings: more can give a seizure. What is hit ten times a second flashes once, and the rest of the blows push or spark. See `accessibility`.
- No effect hides what the player has to see. After adding one, look at the picture in the worst moment.
- `settings.calm` takes away flashes and shakes, always. Some people get ill with them.
- The same thing always gives the same answer. That is how the player learns.

## How to check it

You do not have hands, so measure:

- `play` with `film: 8` over the action, and look: can you tell what has happened from the pictures alone?
- How many steps go by between pressing and seeing something? `play(["ok", "step 1"])`: one step is what it should take, and never more than two. With the screen and the gamepad, people get some 0.05 s, which is what the best ones of a console give.
- `listen` after the action: `something_starts_at` has to match it, to a tenth of a second. With the music at 0, which hides what is soft.
- Press jump 5 steps before landing, and 5 after leaving an edge: both have to jump. With 8, neither.

Then ask a person. "Too fast or too slow?" gets a better answer than "how does it feel?".
