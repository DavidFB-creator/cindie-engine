# Racing

**The loop:** choose the line, and feel the wheels let go a little.
**What it promises:** going faster than you should, and getting away with it.

## What the best ones do

- **What comes is seen** (*Art of Rally*): a camera from high up, that looks ahead.
- **That it can be known what the car will do**, before being like a real one.
- **Sliding has a prize, in steps** (*Mario Kart*): the longer, the more it pushes after.
- **The help goes by how far one is, and not by the place:** who is first gets coins, and who is very far, a rocket.
- **Going out of the screen is the point** (*Micro Machines*): with all of them in one screen, who leaves the others behind gets one, and they start together again.
- **Short tracks**, each with **one** place that is remembered.

## Made with

- The track is a line of points: `curve_cubic()` for drawing it, and the nearest point to know how much is done, and who goes first.
- What the car slides: split its speed in ahead and to the side, and take away from the one to the side, **up to a limit** in each step. Under it, it grips; over it, it slides.
- `camera_follow()`, looking ahead of the car, and further the faster it goes; with `zoom`, a bit further away.
- `draw_stroke()` for the marks of the wheels, `particles.h` for the smoke, and `sound_stay()` for the engine, higher the faster it goes.

## First numbers

| | Start from |
|---|---|
| a lap, and how many | 25 to 40 s, and 3 |
| what is seen ahead | from 1 to 1.5 s at full speed |
| to get to it | 2 or 3 s; off the track, half |
| what is lost of the speed to the side, in a second | 90 % gripping, and 40 % sliding |
| sliding pushes | 0.6, 1.7 and 2.6 s, for longer and longer slides |
| touching a wall | takes from 20 to 30 %, and it goes along it |
| the help to the others | none at the start, none near you, and nothing from 80 % of the race |

## How it grows

A wide oval, alone. A closed bend: brake, or slide. Two bends in a row: how one comes out of the first decides the second. Another ground. The others. Things to throw, and short ways that are dangerous. A new car is good at another thing, and not better at all.

## What goes wrong nearly always

- **It goes on rails, or on ice:** the limit of above is missing.
- **It turns when it is stopped:** how much it turns depends on how fast it goes, and at the top it turns less.
- **The camera is just over the car:** each bend is a surprise.
- **The world turns with the car:** some people get ill. Only if they ask for it.
- **The others fly past you on a straight:** the help is seen. Let them drive better or worse, before giving them more engine.
- **The last one stays the last one:** in one screen, all together again after each point.
- **Going fast does not look fast:** lines that go by, the camera behind, and the sound.

## The smallest one that is already fun

A car, a track and the best time, with a ghost that does your best lap. Nobody else. **Without any prize, do they ask for one more lap?**

## To check it

- A bot that goes by the middle and another one that cuts the bends: the second one, from 5 to 10 % faster. If not, there is nothing to learn.
- One that always slides and one that never does: neither wins in all the tracks.
- A hundred races between bots of three levels: the best one wins from 60 to 80 %, if there are things to throw.

In *Mario Kart*, go first and then last on purpose, and write down what you are given.

Also: `fair-play`, `game-feel`, `together`.

From: [the camera of Art of Rally](https://jalopnik.com/how-a-small-change-in-camera-angle-completely-transform-1849152549), [helping without it being seen](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter42_A_Rubber-Banding_System_for_Gameplay_and_Race_Management.pdf), [how Pure does it](https://www.gamedeveloper.com/design/the-pure-advantage-advanced-racing-game-ai), [a car from above](https://www.iforce2d.net/b2dtut/top-down-car), and [what Mario Kart 8 gives](https://www.mariowiki.com/Mario_Kart_8_item_probability_distributions).
