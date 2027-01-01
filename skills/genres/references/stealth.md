# Not being seen

**The loop:** look, wait, and move at the right moment.
**What it promises:** you know more than they do.

## What the best ones do

- **Seen or hidden, and nothing in the middle** (*Mark of the Ninja*), and it is told by the hero, who changes colour. There is no bar to look at.
- **Sounds are drawn:** a ring says how far each one arrives, **before** making it.
- **Three states for a guard:** quiet, looking for, after you. Each change has a cause that is seen, and a ghost stays where they saw you for the last time.
- **With the corner of the eye they only get curious.** To be sure takes a moment, and it goes down slowly (*Thief*).
- **It is saved between one group and the next.** If it is far back, people do the same boring thing that works, again and again.
- **Aiming stops time.** What is hard is the plan, and not the hand.

## Made with

- `tiles_sees()` from the eye of the guard to two or three places of the body. It costs hardly anything.
- What a guard sees, cut by the walls: `sight_from()` in `rules/sight.h`, drawn with `image_draw_seen()`. With darkness, `draw/lights.h` and `examples/museum`.
- Their round, with letters of the map; to go after you, `paths_measure()` and `paths_next()`.
- `sound_play_at()` for hearing where they are.

## First numbers

| | Start from |
|---|---|
| a place with guards | the screen, and up to three quarters more each way |
| guards | 1 to 3. *Mark of the Ninja* saw that one too many makes a good place impossible |
| to see | a third or a half of the screen, and a short distance behind |
| from being seen to the alarm | 0.5 s near, and 1.5 s far |
| looking for you | 8 to 15 s |
| a guard, you, and you slowly | 110, 180 and 90 a second |
| they stop at each end | 1.5 to 3 s |

The last ones are ours: nobody has published theirs.

## How it grows

One with their back to you. One that walks to and fro. Somewhere to hide, and a light. Something that makes noise: from waiting to **making them move**. Two that see each other. One that breaks a rule: a dog, a lamp. There are always two ways.

## What goes wrong nearly always

- **"How have they seen me?":** what they see is not drawn, or it goes through walls.
- **The alarm at once:** a mark that fills up, and that can go down.
- **A mistake is the end:** running away and hiding also has to be a game.
- **Waiting without deciding:** if somebody is still for more than five seconds, shorten the rounds, or give them a noise.
- **Fighting is easier than hiding:** then nobody hides.
- **Slower so that it lasts more:** an agent left the thief at 40 a second. It lasted five minutes, and four were walking.
- **A guard that goes through a table**, or looks through it: his round goes over free floor, and is looked at whole.
- **Rounds by chance:** a good plan fails, and it is nobody's fault.

## The smallest one that is already fun

One room, one guard whose sight is drawn, two places to hide, a stone and a door. **Do they stop, look, and say a plan?**

## To check it

- Look for a way in place **and time**: is there one without being seen? How many? How long is its narrowest moment? Less than 0.3 s is cruel.
- A bot that runs to the door: it has to fail. One that fights with all: it has to cost it more.
- Each alarm keeps its cause. None is "I do not know".
- How many seconds each tile is seen: always is a wall, and never, a corridor.

Look at all that *Mark of the Ninja* draws that is not the place.

Also: `level-design`, `art-direction`.

From: [its five rules](https://gamedeveloper.com/design/-i-mark-of-the-ninja-i-s-five-stealth-design-rules), [how it was made](https://media.gdcvault.com/GD_Mag_Archives/GDM_February_2013.pdf), and [what the guards of Thief feel](https://www.gamedeveloper.com/programming/building-an-ai-sensory-system-examining-the-design-of-i-thief-the-dark-project-i-).
