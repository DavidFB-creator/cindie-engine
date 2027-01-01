# Ships and bullets

**The loop:** find the gap, move a little, and go on shooting.
**What it promises:** what looks impossible has a way through, and you find it.

## What the best ones do

- **What hurts of the ship is a point**, and the ship is big (*DonPachi*, *Touhou*). Nearly being hit happens all the time, and it feels like being good.
- **Many slow bullets, and not a few fast ones:** the eye can plan.
- **Two speeds:** fast, and slow for going through narrow places and shooting harder. Attacking and dodging are the same decision.
- **Three things, one over another:** what is aimed at you makes you move, what goes always the same makes it hard to, and a bit of chance keeps it alive.
- **Chance with a leash:** first the gap, and then the bullets around it.
- **Each wave comes while the last one is still there:** who kills quickly has a clean screen.

## Made with

- Fixed arrays for the bullets, with a `here`. Thousands are no problem; `gfx.triangles` in `Game` if they do not fit.
- What hurts is a distance: `dx * dx + dy * dy < r * r`.
- `particles.h` for what breaks, always **under** the bullets.

## First numbers

| | Start from |
|---|---|
| the ship | 420 a second, and two thirds of it when slow. It starts and stops at once |
| what hurts of it | 4 to 6 across, and seen when it goes slow |
| what hurts of a bullet | well under its drawing; in the games of Cave, about a fifth |
| a slow bullet crosses the screen | in 3 to 5 s (ours) |
| one that is aimed | in 1.2 to 2 s (ours) |
| after being hit | 2 s without being hurt, and the bullets go |
| a first game | one stage of 3 minutes, and a boss of 1 |

## How it grows

A pattern alone. Then with small enemies. Then over another one. And a rest. If all is strong, nothing is. Harder is **not** more bullets, nor faster ones: it is a pattern that asks for something else, says the author of *Touhou*.

Three jobs for the enemies: one aims at you, one closes places, and one has a beautiful pattern for itself.

## What goes wrong nearly always

- **"What has hit me?":** bullets that get lost. A light middle and a dark edge, over everything, and with a colour that not even the explosions have.
- **Bullets all by chance:** sometimes there is no gap. Choose the gap first.
- **A corner where nothing arrives:** everybody waits there.
- **Strong enemies that do nothing:** the best is to leave them. Less life, and more danger.
- **Shots from out of the screen.** Nobody shoots, nor is hurt, until they are seen.

## The smallest one that is already fun

One ship with two speeds, one enemy, and three patterns: aimed, a ring, and both. **Do you smile after going through the third one?**

## To check it

- For each pattern, look for a way in place **and time** going slowly. Is there always one? How wide?
- A bot that dodges with the delay of a person, `Person` in `playtest`. Draw where it stays alive: one corner that is always safe is a mistake.
- The picture in grey: the bullets are still what is seen best.

Look at any one of *Touhou*, in normal, and say in a sentence what each pattern asks for.

Also: `game-feel`, `playtest`.

From: [a guide by somebody who plays them very well](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101), [the author of Touhou](https://www.4gamer.net/specials/shanghai_alice/zone_t.shtml), in Japanese, and [the history of DonPachi](https://www.timeextension.com/features/cave-story-the-history-of-donpachi-the-shmup-series-that-changed-everything).
