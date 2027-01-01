# Blows against many

**The loop:** choose whom to hit, from where, and when to stop.
**What it promises:** one against many, and it looks like a dance.

From the side, as *Streets of Rage*, or from above. For walking and exploring, `above` too.

## What the best ones do

- **They ask for permission to attack** (*Kingdoms of Amalur*): there are many on the screen, and two or three hitting. Each one costs some points, each attack others, and there is a limit. Harder is only a higher limit.
- **Those who wait are seen waiting:** it is known who is dangerous.
- **Generous in depth** (*Shredder's Revenge*): without having to be exactly at the same height, all blows feel stronger.
- **Each blow has its job:** strong and slow, one that moves you, one for when there are many.
- **A way out that costs:** the special one of *Streets of Rage 4* takes life. In others it is filled by hitting. The first makes people think, and the second, attack.
- **Groups are recipes:** four weak ones and two good ones; eight and a very good one; two very good ones.

## Made with

- From the side, `x` is where they are, `y` how far into the street, and how high they jump is another number. Draw them in order of `y`.
- Each blow is a row of a table: ready, hurts, recovers, how far, how much. The same for the hero and for the enemies.
- `stop` for the freeze, `particles.h`, `EFFECT_FLASH`: see `game-feel`.

## First numbers

| | Start from |
|---|---|
| a light blow | ready 0.08 s, hurts 0.07 s, recovers 0.12 s |
| a heavy one | 0.25, 0.07 and 0.43 s |
| the freeze | 0.04 s and 0.08 s. Those of a duel are double, but here there are many blows |
| an enemy warns | 0.4 to 0.7 s before |
| attacking at once | 2 or 3 |
| a press that is remembered | 0.15 s |
| a group | 20 to 40 s; a stage, 5 to 8 minutes |

## How it grows

One that hardly attacks, to learn to hit. Three, to learn to put them all at the same side. One that punishes a habit: who blocks, who jumps, who is far. Then mixed, and with something of the place: a hole, a train. The boss does one thing that is already known, and a new one.

## What goes wrong nearly always

- **All of them attack:** it hurts from behind, and nothing can be done. Permission, from the first day.
- **They wait for their turn too politely:** two or three, and the others move.
- **Blows without weight:** the freeze, the push, the flash and the sound, all in the same instant.
- **Enemies that are only life:** if you do the same three times to one, take life away and put in more of them.
- **One blow wins it all:** enemies that ask for a throw, for a jump, for waiting.
- **"I pressed it and nothing":** remember the press, and let a dodge cut the blow.

## The smallest one that is already fun

A flat floor, three blows in a row, a throw, and one kind of enemy. **Is it nice to hit one of them ten times? And are three of them another problem?**

## To check it

- How many are attacking in each instant: never over the limit.
- What hurts without warning, or from out of the screen: nothing.
- A bot with one button and a bot with all of them: the second one does much better.
- The longest time in which the player cannot do anything.

Look at which blow is for each thing in *Streets of Rage 4*.

Also: `game-feel`, `playtest`.

From: [how they ask for permission](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter28_Beyond_the_Kung-Fu_Circle_A_Flexible_System_for_Managing_NPC_Attacks.pdf), by who wrote it; [the groups of Streets of Rage 4](https://blog.playstation.com/2021/07/01/streets-of-rage-4s-new-survival-mode-launches-july-15-find-out-how-it-was-created/); [how Shredder's Revenge was made](https://gamedeveloper.com/design/deep-dive-how-tmnt-s-shredder-s-revenge-was-built-from-nostalgia-and-new-ideas). The times are those of a fighting game.
