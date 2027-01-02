# Kinds of cameras, and which game each one is for

How to follow, to look ahead and to shake is in the skill. Here, which one to choose. Numbers are parts of the width or the height of the screen, worked out from the code of the games.

## Four questions

1. Does it all fit, with a hero of 6 % of the height or more? **Do not move it.**
2. Is the world made of places, each one with its problem? **Rooms.**
3. Running, jumping or aiming? That says what has to be seen: what is in front, the floor, or where one aims.
4. Several people? Make the place smaller before moving the camera away.

## All of them

| | How it goes | Take it if | Not if |
|---|---|---|---|
| **still** | *Overcooked*: its kitchens were kept small for this | several people, puzzles | the world is the prize |
| **screen by screen** | the first *Zelda* | each screen is a test | one jumps without seeing where |
| **a room, with its own rules** | *Celeste*: it follows inside, never leaves the room, and each one says where the hero is seen | rooms of 1 to 4 screens | an open world |
| **only forwards** | *Super Mario Bros.*: still until he is at 31 % of the width, and with him from 44. It never goes back | short levels, one way | searching |
| **a band, and stuck out of it** | *Sonic*: still between 45 and 50 %; out of it, as quick as it has to be | very quick heroes | slow games |
| **the floor decides** | *Sonic*, *Super Mario World*: in the air nothing moves, for 14 % up or down | much jumping | falling far, if it does not hurry then |
| **ahead, where one looks** | *Cave Story*: up to 20 %, 2.6 s from one side to the other | exploring and shooting | turning round each second |
| **ahead, by how fast** | *Celeste*, when flying: just what the softness loses | flying, cars | walking and jumping |
| **towards the aim** | a third of the way to the pointer, 20 % at most | shooting with a mouse | |
| **it pushes** | chases, ships | a song | people who need time |
| **things that call it** | *Limbo*: each place says what to look at, and things pull | bosses, views, hints without words | many at once: it floats |
| **half way to the middle** | *Geometry Wars* | an arena a bit bigger than the screen | long maps |
| **all of them in it** | *Smash Bros.* | 2 to 4, in one place | each one goes their way |
| **one is the owner** | *Kirby Super Star*: it follows who plays Kirby | a child and an adult | equals |
| **a rope** | *Gauntlet*: who goes too far is stopped | side by side | somebody stands still on purpose |
| **cut in two, or in four** | each one sees 640 x 720, or 640 x 360 | races | small screens |

Between rooms, a cut, or from 0.4 to 0.65 s of sliding; and the hero comes in by a whole body, or goes back without wanting to.

**Cut in two only when they are far:** it parts at 70 % of the screen, and joins again at 60, or it blinks. The line goes across the way from one to the other.

```c
float apart = SDL_sqrtf(SDL_powf((a.x - b.x) / 1280, 2) + SDL_powf((a.y - b.y) / 720, 2));
split = split ? apart > .6f : apart > .7f;
open = follow(open, split ? 1 : 0, 6, dt);      // 0, one in the middle of both; 1, one for each
```

## What makes people ill

- **What goes and comes each 2.5 to 5 seconds** is the worst, in a study with 24 people, of things that came near and went away. So no zoom that breathes, and nothing that sways, not even in a menu.
- The guideline of Xbox: no shaking, no swaying and no blur, or that they can be taken off; and nothing moving behind what is read.
- It stops in less than a second. The zoom, a tenth each second at most. Something always still: a frame, the points.
- We have found no study of games seen from the side, nor a speed that is safe. These last ones are from craft.
- **Who watches gets iller than who plays.** Ask them.

## What goes wrong

| | |
|---|---|
| three of them at once, and it floats | take out all but one |
| running, one sees more of what is behind | the band goes further back: Mario's ends at 44 % |
| four people, and they are ants | a smaller place |
| the end of the world is seen | the limits, after everything, and also after shaking |

Count how many times it changes way in a minute, and for how long it moves: in a game of jumps, under six of each ten seconds.

From the code of [Super Mario Bros.](https://gist.github.com/1wErt3r/4048722), [Sonic](https://github.com/sonicretro/s1disasm), [Cave Story](https://github.com/gameblabla/CSE2), all three written down by others, and [Celeste](https://github.com/NoelFB/Celeste/blob/master/Source/Player/Player.cs); [Scroll Back](https://www.gamedeveloper.com/design/scroll-back-the-theory-and-practice-of-cameras-in-side-scrollers), by Itay Keren; [Overcooked](https://mcvuk.com/the-develop-post-mortem-overcooked/); [Kirby](https://www.nintendo.com/en-gb/News/2017/October/Nintendo-Classic-Mini-SNES-developer-interview-Volume-6-Kirby-Super-Star-1298937.html); [one for four](https://gamedeveloper.com/programming/single-camera-system-for-four-players); [what makes people ill](https://doi.org/10.1177/0018720812469046), and [Xbox](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117).
