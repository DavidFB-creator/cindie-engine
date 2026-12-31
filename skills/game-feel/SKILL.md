---
name: game-feel
description: Makes a game made with C-Indie Engine nice to touch - jumps that forgive, hits that are felt, coins that sound better and better, screens that answer. Use it when a game works but is dull, stiff, floaty, slippery or "does not feel right", when somebody asks for juice, polish or impact, or after the first version of any movement, attack or pick-up.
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
| hit something | short and dry | `EFFECT_FLASH` for 0.08 s, it is pushed, 10 to 20 bits |
| be hurt | low | shake of 14, `split` of 1 that goes away, and 1.2 s without being hurt again |
| win | the longest one | confetti |

```c
screen_effects.shake = settings.calm ? 0.f : 14.f;                              // when it happens
screen_effects.shake = SDL_max(screen_effects.shake - dt * 40, 0);              // in every picture
```

**Stop for a moment.** When something hits, freeze whoever hits and whoever is hit: 0.04 s for a light one, 0.08 s for a heavy one, and up to 0.2 s for the biggest of the whole game. `if ((stop -= input.dt) > 0) { dt = 0; }`. The sparks go on. It is the cheapest way to make a hit heavy.

**Springs.** What appears, grows or is chosen uses `Spring` or `appear()`, in `draw/ui.h`, and not a straight line.

## 3. Hold back

- If everything shakes, nothing does. Shake is for being hurt and for what is very big.
- No effect hides what the player has to see. After adding one, look at the picture in the worst moment.
- `settings.calm` takes away flashes and shakes, always. Some people get ill with them.
- The same thing always gives the same answer. That is how the player learns.

## How to check it

You do not have hands, so measure:

- `play` with `film: 8` over the action, and look: can you tell what has happened from the pictures alone?
- How many steps go by between pressing and seeing something? `play(["ok", "step 1"])`: the first answer has to be there already.
- `listen` after the action: `something_starts_at` has to match it.
- Press jump 3 steps before landing, and 3 steps after leaving an edge. Both have to jump.

Then ask a person. "Too fast or too slow?" gets a better answer than "how does it feel?".
