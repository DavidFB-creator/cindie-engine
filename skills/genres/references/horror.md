# Being afraid

**The loop:** listen, look at what little can be seen, and decide whether to take one more step.
**What it promises:** it will be your own head that frightens you, and you will have chosen to go in.

## What the best ones do

- **They take away what distracts** (*Amnesia*): without weapons and with simple puzzles, people began to jump at small noises.
- **They do not tell the number:** that of the fear was seen at first, and people managed it. Hidden behind sounds and pictures, it frightened more.
- **They limit what is seen** (*Darkwood*, from above): only ahead is clear. In the rest, things have moved, and nobody saw them. It is the best trick in 2D.
- **The monster does not know where you are** (*Alien: Isolation*): somebody who does know only tells it more or less where to look.
- **And it goes away.** Being near fills something up, and when it is full, it leaves. Without rest, fear turns into being annoyed.
- **It seems that there is not enough**, and there is some more (*Resident Evil*: twice as many bullets as are needed, at the most).
- **It is the player who opens the door.**

## Made with

- `draw/lights.h` and `examples/museum` for a torch; `sight_from()` in `rules/sight.h` for what is ahead. Who is out of it is not drawn.
- Sound is half of it: `sound_play_at()` for where it comes from, `sound_stay()` for what is always there. And to take it away.
- The monster: `paths_measure()` to a place **near** the player, and `tiles_sees()` and the noise to find them.
- With `settings.calm` it has to be just as frightening. If not, it was only flashes.

## First numbers

| | Start from |
|---|---|
| the worst moment | 3 to 5 s |
| and then, rest | 30 to 45 s, and more if it is slow |
| the first time that it is seen | after 5 to 10 minutes of signs |
| what is seen clearly | from 60 to 90 degrees ahead |
| a fright | has a sign from 10 to 30 s before, and some signs have nothing after them |
| bullets, if there are | 1.5 to 2 times those that are needed |
| it kills | at the first, and one comes back near |

The times of rest are those of *Left 4 Dead*, which is quick.

## How it grows

A safe place with its noises: later, their silence will mean something. Signs. What it hears and where it does not go in, seen from a safe place. Meeting it, and getting away by being careful. Rest. The same, with one thing less: less light, no door. And near the end, **once**, it breaks one of its rules. It grows by taking away what was sure, and not with more monsters.

## What goes wrong nearly always

- **Only loud noises:** people jump, and then laugh.
- **It is always near:** see above.
- **When they die, five minutes again:** they swear, and are not afraid any more.
- **All black:** they turn up the screen. Dark shapes over something not so dark.
- **There is a place where it does not get to.** Let a bot look for it.

## The smallest one that is already fun

Three rooms, a light that lasts less than the way, one thing that hears, and a door. Hardly any drawing, and good sound. **Do they stop before opening the door, when nothing has happened yet?**

## To check it

- How near it is, in each second: it goes up and down. More than a minute at the top, or four at the bottom, look at it.
- A bot that is careful and one that runs, two hundred times each: the first one gets there much more.
- A bot that stands still in each tile: where it never comes is a hole.
- No bot is afraid. Ask somebody, at night, and count how long they stop before the doors.

Look at what *Darkwood* draws of what you are not looking at.

Also: `sound`, `art-direction`, `stealth`.

From: [nine years of lessons](https://frictionalgames.blogspot.com/2019/10/9-years-9-lessons-on-horror.html?m=1), by Thomas Grip; [the sanity of Amnesia](https://www.gamedeveloper.com/design/game-design-deep-dive-i-amnesia-i-s-sanity-meter-); [what is seen in Darkwood](https://gamedeveloper.com/design/how-i-darkwood-i-s-visibility-mechanics-create-a-new-kind-of-horror); [the rhythm of Left 4 Dead](https://steamcdn-a.akamaihd.net/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf).
