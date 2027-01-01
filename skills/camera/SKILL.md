---
name: camera
description: Makes the camera of a 2D game with C-Indie Engine show what has to be seen - following somebody, looking ahead, falling, rooms, bosses, several players, shaking and zooming - without making anybody dizzy, and checks it with numbers. Use it when a world is bigger than the screen, when people run into things that they could not see, or when the picture rocks, trembles, is late or makes somebody feel ill.
license: MIT
---

# The camera

It answers one question: what has to be seen in the next second? Ask first if it has to move at all: one screen for each room makes nobody dizzy, and with several players it is nearly always the best.

## The order

1. **Write what has to be seen,** in order: the hero, what can hurt in the next second, where one lands.
2. **Stuck to the hero,** with `limits`, and nothing else. Tune the movement of the hero like this: a soft camera hides its faults.
3. **Take movement away.** A small jump on the spot does not move the world.
4. **Make soft what is left,** with `camera_follow()`. At full speed, the hero never gets near the edge.
5. **Look ahead,** counting what it stays behind.
6. Places with their own camera, only where the general rule fails: a boss, a view, a well.
7. Shaking and zoom, last. With `settings.calm` they go away, and nothing that is needed goes with them.

## What nobody tells you: it stays behind

A soft camera stays behind what it follows, by its speed divided by `quick`. Running at 330 with 5, that is 66 units: if you ask for 90 ahead, **only 24 are seen**. Falling at 1100, 220: of the 360 that there are under the middle of the screen, 140 are left. So add it:

```c
if (facing == side) { since_turn = 0; }
else if ((since_turn += dt) > .3f) { side = facing; }              // not at each doubt, or it rocks
if (hero.on_floor) { floor_y = hero.y; }
bool falls = hero.speed_y > 600, away = falls || hero.y < floor_y - JUMP_HIGH;
float to_x = hero.x + side * AHEAD + hero.speed_x / 5;
float to_y = (away ? hero.y : floor_y) - LOOK_UP + (falls ? (hero.speed_y - 600) / 10 : 0);
camera_follow(&camera, to_x, camera.y, 5, dt);                     // first across
camera_follow(&camera, camera.x, to_y, falls ? 10 : 5, dt);        // and then down, which is quicker when falling
```

## Numbers to start with

| | Start from |
|---|---|
| `quick` | 5. *Celeste* uses 4.6; 3 is lazy, and 10 nervous |
| ahead, really seen | 5 to 10 % of the width: 64 to 128 units. *Defender*, a quarter |
| it changes side after | 0.3 s going the same way |
| it does not move for | a jump, upwards, and 8 % of the width |
| going into a place with its own camera | 0.5 to 1 s |
| the most that it shakes | 2 % of the height: 14 units |
| a shake is gone in | 0.8 s |

## What the best ones do

- **Upwards, only when one lands** (*Super Mario World*): the floor is what one looks at.
- **Looking ahead forgets the doubts** (the same one).
- **Each place says how it is looked at** (*Celeste*), and there is no general rule for looking ahead.
- **Halfway between the ship and the middle** (*Geometry Wars*): half the movement, and one always knows where the walls are.
- **All of them in the picture** (*Smash Bros.*): the middle of all, and further away the more apart they are.

## Small recipes

**Shaking that grows with the blows.** Each one adds, and what is seen is the square: small ones are hardly noticed, and big ones are.

```c
trauma = SDL_min(trauma + .2f, 1);                         // a blow; .5f, a big one
trauma = SDL_max(trauma - dt / .8f, 0);                    // in every picture
screen_effects.shake = 14 * trauma * trauma;               // with settings.calm the engine does not shake
```

**A place that calls the camera,** such as a boss: what it pulls goes from 0, at its outer edge, to 1.

```c
float pull = SDL_clamp((OUTER - far) / (OUTER - INNER), 0, 1);
pull = pull * pull * (3 - 2 * pull);
camera.zoom = 1 + (ZOOM - 1) * pull;                       // and the same between the hero and the middle of the place
```

**Several people:** a box with all of them and 15 % more; `zoom` is what makes it fit, from 0.5 to 1; it moves away quickly, with 6, and comes back slowly, with 2. When it cannot go further, the edges of the screen are walls.

## What goes wrong nearly always

| What is noticed | What to do |
|---|---|
| people run into things, though it looks ahead | add `speed / quick` |
| one falls without seeing where | `quick` of 10 when falling, and look down |
| it rocks when somebody corrects left and right | change side after 0.3 s |
| after a door, it crosses all the map | `camera_jump()`, and then follow |
| on another screen it is another camera | never `x += (to - x) * .1f`; `camera_follow()` and `follow()` know the time |
| after shaking it is somewhere else | do not move the camera to shake: `screen_effects.shake` |
| the points shake, or move | they are drawn after `camera_end()` |

## Check it

Show `camera.x`, `camera.y` and the hero with `door_number()`, play with a bot, and write them down in each step:

- **Is the hero always inside,** with 10 % to spare on each side?
- **How many seconds are seen ahead?** From the hero to the edge, divided by the speed. Look at every place under 1 s.
- **Each danger:** from when it is seen until it can hurt. Look at the ten worst.
- **Standing still, it stops** in a second.

Whether it makes somebody dizzy, only people know. Ask after ten minutes, and ask whoever was **watching** too.

From: [Scroll Back](https://www.gamedeveloper.com/design/scroll-back-the-theory-and-practice-of-cameras-in-side-scrollers), by Itay Keren, where nearly all the examples come from, [the maths of shaking](http://www.mathforgameprogrammers.com/gdc2016/GDC2016_Eiserloh_Squirrel_JuicingYourCameras.pdf), by Squirrel Eiserloh, [the code of Celeste](https://github.com/NoelFB/Celeste/blob/master/Source/Player/Player.cs), and [what makes people dizzy](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117). Those of the table without a name are ours.

Also: `level-design`, `game-feel`, `accessibility`.
