---
name: physics
description: Makes things fall, pile up, roll, hang, break and be carried in games made with C-Indie Engine, with its physics module - towers, vehicles, ropes, balls, catapults, ragdolls and explosions. Use it when the fun of a game is in how things move on their own, or when something of that kind shakes, sinks, flies away or goes through the floor.
license: MIT
---

# Physics

It is a module: only the games that ask for it have it, with `engine_game(... MODULES physics)` and `#include "physics/physics.h"`. A whole game, `examples/moving`: furniture on a van.

## First: does this game need it?

| The fun is in… | Use |
|---|---|
| a hero that runs and jumps, and does exactly what the player says | `rules/tiles.h`, and not this: see `genres` |
| what happens on its own: it falls, it swings, it is piled up badly | this |
| both | `rules/tiles.h` for the hero, and this for the rest; or the hero as a thing with `.upright = true`, moved with `physics_go()` |

What moves on its own is only fun if the player **expects something, and then something else happens**. So let them prepare it, slowly and without pressure, and then let it go.

## How

```c
world = physics_new((Vec2){0, 1200});
physics_add_map(world, &map, .6f);                 // or physics_add_ground(), for hills
ball = physics_add(world, &(PhysicsSetup){.at = {300, 100}, .radius = 24, .bounce = .5f});

physics_update(world, input.dt);                   // in every picture, before drawing

Vec2 at = physics_at(world, ball);                 // each thing is drawn around its middle
transform_push();
transform_move(at.x, at.y);
transform_rotate(physics_angle(world, ball));
draw_circle(0, 0, 24, COLOR_ORANGE);
transform_pop();
```

- **Sounds and dust come from `physics_events()`:** each `PHYSICS_HITS` says where and how strong. `loud = speed / 700`, and nothing under 80.
- **To carry things**, `physics_find()`, `physics_grab()` and `physics_drag()`. As an agent: `grab 640 360`, `move`, and `let go`.
- **To see what the physics see**, `physics_draw(world)` over your drawings, with a value of the door that turns it on.

## Numbers to start with

| | |
|---|---|
| gravity | 1200; 600 is the moon, and 2000, a game that is in a hurry |
| sizes | from 8 to 700. 64 is a metre |
| `weight` | from .3 to 4. A thing ten times heavier than what holds it makes it shake |
| `grip` | .5 for wood, .9 for what has to stay, 0 for ice |
| wheels | radius 27, `.spring = 4.5f`, `.strength = 1.4f`, for a van of 330 |
| a kick | `physics_push()` with 400 to 900 |

## If something goes wrong

| What is seen | Why |
|---|---|
| things fly away as soon as they come out | they start one inside another. Leave 1 or 2 units between them |
| something goes through the floor | it is thinner than 8, or it is very fast: `.fast = true` |
| the shape is not where it is drawn | the drawing is not around its middle. Look with `physics_draw()` |
| a shape with `points` is wrong, or changes | the array is not there any more. Make it `static const`, and never inside the braces of an `if` |
| it has dents, and they are filled | a shape cannot have them. Make it of pieces, with `physics_add_piece()` |
| the player gets stuck | what falls has to get out of the way: `physics_ignores()`, or remove it. And there is always a button to start again |

The same steps give the same in Windows, Linux and Mac, so a test can say how many things are left on the van. In `tests`, put things with an action of the door instead of carrying them.
