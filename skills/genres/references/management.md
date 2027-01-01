# Shops, parks, cities and colonies

**The loop:** watch people move, see where they get stuck, spend there, and look whether it was that.
**What it promises:** a small living world that works thanks to you, and that breaks in ways that are good to tell.

## What the best ones do

- **They do not obey** (*SimCity*): the fun is between controlling it and not.
- **The queue is the message** (*Two Point Hospital*): what is wrong is seen in the place where it is wrong.
- **What nobody notices is not worth programming** (*RimWorld*). Small systems, and cheap details that people fill in themselves: names, faces, what they think.
- **Danger and rest:** in *RimWorld*, nearly five days of trouble and six of calm. And after losing somebody, what comes is weaker.
- **New things get old** (*RollerCoaster Tycoon*): two equal ones are worth less, so one has to go on building, and different things.
- **It is understood from one picture** (*Mini Metro*).

## Made with

- Each person is a struct: where they go, what they want, for how long they will wait. `paths_measure()` once for each **place**, and all those who go there follow it with `paths_next()`.
- Steps that are always equal, and several in each picture for x2 and x3.
- What is wrong, drawn over whoever has it. `ui_tip()` for the rest. Building by dragging, with time stopped if they want.

## First numbers

| | Start from |
|---|---|
| a level | 15 to 30 minutes |
| something to decide | every 20 or 30 s |
| from something going wrong to losing money for it | 20 to 40 s |
| to get back what is spent | from 1 to 3 minutes at first, and from 5 to 8 later |
| two or more of the same kind | each one is worth three quarters |

They are ours, except for the last one, which is that of *RollerCoaster Tycoon*.

## How it grows

One kind of person, one thing that they want, one building. Then they want a second thing, and there is a way to walk. People who work, each one with something of their own. Something that breaks. Somebody who wants the opposite. Something from outside, which is announced. Each level puts in **one** thing, and its map makes the old habit useless.

## What goes wrong nearly always

- **It is a table with drawings:** people look at the numbers, and not at the place.
- **"Why am I losing money?":** each day, what came in, what went out, and what was the most.
- **Waiting with nothing to do.** More speed, and things that happen on their own.
- **Who falls behind never gets up:** a small loan, and weaker troubles.
- **One building is always the best.**
- **Months making something that nobody has noticed:** take it out, and see who asks for it.

## The smallest one that is already fun

A shop: they come in, they take, they queue, and they leave if it takes too long. Shelves, a till, and somebody to help. Ten minutes. **When they see the queue grow, do they know what to buy before reading anything?**

## To check it

- Three bots: one buys what is cheapest, one what is dearest, and one looks at the longest queue. The third one wins by far.
- In minute 8, take half of the money away: how many get up again?
- How much time nothing can be bought nor mended.

Look at how *Mini Metro* says what a passenger wants.

Also: `economy`, `game-ui`.

From: [the author of RimWorld on what has to be simulated](https://tynansylvester.com/2013/06/the-simulation-dream/), [how Mini Metro was made](https://www.gamedeveloper.com/audio/postmortem-dinosaur-polo-club-s-i-mini-metro-i-), [the code of OpenRCT2](https://raw.githubusercontent.com/OpenRCT2/OpenRCT2/develop/src/openrct2/ride/RideRatings.cpp), and [an interview with Will Wright](https://kk.org/wp-content/uploads/2010/06/will_wright.pdf).
