# How each thing moves

Times in seconds. Those with a name next to them were read in the code of that game, or worked out from it; the rest are ours, to start from.

**Seven rules came out of reading them.** Poses do not last the same: more than half of a blow is its last one. Few drawings: 2 or 3 for standing, 4 to 8 for running, 3 to 7 for a blow, 3 to 6 for dying. The hero answers at once, and the enemy warns. Feet follow the speed, and not the clock. What stops trembles slower and slower. Take away before adding. Standing already moves, so nothing has to begin softly from there.

## Going

| | Poses and times | What is late | The usual mistake |
|---|---|---|---|
| standing, two drawings | 0.5 each, in the order `0 0 0 1 0 0 1 1` | the head, one drawing | all of them breathing at once |
| standing, by code | 2.4 in all, 2 % taller and back, from the feet | head 0.10, arms 0.15 | growing from the middle |
| out of breath (*Richter*) | 3 poses there and back, from 0.12 to 0.25 in 9 s | | standing the same after running |
| bored (*Sonic*) | at 4.8, a gesture of 3 poses of 0.4 | eyes, head, hand | it cannot be cut |
| walking (*Richter*) | 8, unequal, 0.8 in all | the other shoulder, the hand | feet that slide |
| running | 8 of 0.05 to 0.08, or 4 of 0.16 | hair | fewer drawings, without holding them more |
| starting | one pose leaning back, **while it already moves** | | waiting for the pose |
| stopping (*Richter*) | 2 poses that tremble: 0.03 0.02 0.03 0.05 0.07 0.20 | hair goes past | the running one, still |
| turning | one pose from the front, 0.04 | the weapon | a mirror, in something big |

## In the air

| | | The usual mistake |
|---|---|---|
| before jumping | hero: nothing. Enemy: 0.2 to 0.35, squashed to 0.8 | 3 pictures of getting ready |
| leaving the floor (*Celeste*) | 1.4 tall and 0.6 wide, back in 0.23, and 4 bits of dust | the box changes too |
| at the top (*Richter*) | 3 poses of 0.05, 0.08, 0.05: they say that it is over | from rising to falling in one picture |
| landing (*Celeste*) | down to 0.4 tall, **depending on how fast it fell**, back in 0.34, and 8 bits of dust | the same from any height |

## Blows, and being hurt

| | Gets ready | Blow | Held | Back |
|---|---|---|---|---|
| quick (*Richter*) | 0.03 | 5 of 0.03 | 0.27 | 0.05 |
| bite of an enemy (*DOOM*) | 0.46, in 2 poses | 0.23 | | |
| shot | none | one pose, pushed back 8 units | 0.05 | 0.12 |
| spell | 0.30, the light comes together | 0.07 | 0.20 | 0.15 |
| loaded | 2 poses that tremble; when it is full, one flash | 2 of 0.03 | 0.25 | 0.12 |

From inside to outside, 0.03 late each one: hip, body, shoulder, elbow, hand, weapon. When the body stops, cloth and hair go on for 0.1 to 0.2. Something that crosses more than its own width in a picture needs a smear, and only one.

| | | The usual mistake |
|---|---|---|
| a light hit | one pose, 0.11 to 0.17 (*DOOM*); flash, 0.05 | it cuts the attack of something enormous |
| a heavy one | pose, stop 0.08, pushed 60 units in 0.18, `EASE_OUT` | pushed at the same speed all the way |
| trembling while stopped | 6, 5, 4, 2, 1 units, another one each 0.03 | the box trembles too |
| the hero cannot be hurt | 1.2, at half opacity, still | blinking 10 times a second |
| something small dies | 3 or 4 poses, 0.25 to 0.57 | it goes on being in the way |
| a boss dies (*DOOM*) | 6 of 0.23. The bigger, the longer each pose | twenty flashes in two seconds |
| the hero dies, and tries again | 8 pieces in a circle, and playing at 0.5 (*Celeste Classic*) | 3 s each time |

## Things

| | |
|---|---|
| a coin | 4 drawings of 0.11, as wide as 10, 8, 4, 8 |
| picking up | up 30 and to 1.3 in 0.08; to nothing in 0.15; the number jumps 0.25 after |
| a chest | trembles 3 of 0.05; the lid goes past and comes back; what is inside, 0.10 late |
| a door | handle 0.08, leaf 0.3, and a knock at the end |
| a lever | down in 0.05, and **what it does, at 0.15** |
| drinking | up 0.15, held 0.25, down 0.10: it works when the holding begins |
| a smasher | still 0.8, **trembles 0.35**, down in 0.08, still 0.25, up in 1 |
| a gear, a belt | always at the same speed. Alive is curve and delay; a machine is steady, and stops dead |

## Faces

| | |
|---|---|
| mouth | 2 or 3 drawings of 0.1, by chance, never the same twice, tied to the letters that come out |
| blinking | 0.13, each 2 to 6 by chance, and now and then twice |
| eyes | they jump, 0.15 before the head |
| another face | one pose of 0.03 with the eyes shut. Never one face fading into another |
| whoever does not speak | at 60 % of light |

## Without bones

| | |
|---|---|
| a slime that jumps | 0.7 tall for 0.25, 1.3 going up, round at the top, 0.6 landing |
| one that crawls | it goes forward **only while it stretches** |
| a worm | 8 to 14 points: a wave of 0.8 that grows from nothing in the head to 14 units in the tail |
| a tentacle | each piece has the angle of the one before, 0.05 late |
| a jellyfish | closes in 0.25 and goes up; opens in 0.9 and falls a bit |
| a spider | its feet are nailed; a step of 0.10 when one is 30 units from its place, never half of them at once |

## What is around

| | | The usual mistake |
|---|---|---|
| grass | its tip, 6 degrees in 2.4, a bit later the further it is | it moves from the root |
| water | 2 to 4 drawings of 0.3 to 0.5 | it moves more than the hero |
| fire | 6 of 0.10; its light, 8 % up and down | the whole screen blinks |
| smoke | small and quick at birth, 3 times bigger, gone in 1 to 2 | it shrinks |
| an explosion | 0.04 of light, 0.15 of fire, 0.5 of smoke | all of it lasts the same |
| a flag | the wave travels from the pole, and grows | it moves at the pole |

## Words

| | |
|---|---|
| letter by letter | 25 to 45 a second; a comma 0.15, a full stop 0.30; one press shows all of it |
| a title that hits | from 1.6 to 1 in 0.10, and a stop of 0.05 |
| trembling | 1 or 2 units, 0.4, and **one word** |

With `settings.calm`, what is around stays in its best pose, and words come out whole.

## What looks made by a machine

Everything comes in from below with a fade. Everything lasts 0.3: use 0.10, 0.22 and 0.45. Everything goes past and comes back: one thing in each screen. All of it moves at once: one moves, and the rest wait. The whole body beats: only the chest, and the head late. Loops that fit together: 2.4, 3.1 and 4.3, never 1, 2 and 4. Straight ways: give them an arc of 15 % of the distance.

From: the code of [Symphony of the Night](https://github.com/Xeeynamo/sotn-decomp/blob/master/src/ric/pl_anims.c), [Sonic](https://github.com/sonicretro/s1disasm/blob/AS/_anim/Sonic.asm), [DOOM](https://github.com/id-Software/DOOM/blob/master/linuxdoom-1.10/info.c), [Celeste](https://github.com/NoelFB/Celeste/blob/master/Source/Player/Player.cs), [Mario](https://gist.github.com/1wErt3r/4048722) and [Shattered Pixel Dungeon](https://github.com/00-Evan/shattered-pixel-dungeon/tree/master/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites); [Skullgirls](https://media.gdcvault.com/gdcchina14/presentations/833784_MarielCartwright_PowerfulAndEffective_EN.pdf), by Mariel Cartwright; [twelve principles, for games](https://www.gamedeveloper.com/game-platforms/12-principles-for-game-animation); [how long in an interface](https://www.nngroup.com/articles/animation-duration/).
