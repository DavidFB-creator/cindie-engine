# Walking, exploring and fighting, seen from above

**The loop:** clear a room, see a door that cannot be opened yet, find the tool, and come back.
**What it promises:** the world is a big lock, and you are turning into its key.

## What the best ones do

- **A dungeon is nearly a line, and it feels like a maze** (*The Legend of Zelda*): small turns and rooms at the sides give the feeling of choosing.
- **No fight is repeated:** the same enemies with another rock in the middle are another fight.
- **The new tool is a key and a weapon.** It opens, and it also beats the boss.
- **Simple enemies, together** (*Hyper Light Drifter*): one that stopped every blow was good alone, and impossible with others. Out.
- **They warn with the body:** the outline changes before the blow.
- **Shooting is paid for by hitting:** then nobody stays far away.
- **Some doors are closed at the start.** With all of them open, people felt lost.

## Made with

- `tiles_move()` works the same without gravity: give the body both speeds. `input_move()` already takes care of diagonals.
- `paths_measure()` once for the player, and `paths_next()` for each enemy. `tiles_sees()` for whether they have seen you, or can shoot.
- A room for each screen, or `camera_follow()` with limits.
- The dungeon as a table of rooms, doors and keys, before drawing it.

## First numbers

| | Start from |
|---|---|
| walk | 270 a second; in *A Link to the Past* the screen is crossed in 2.8 s, which here would be 450 |
| dash | 3 times as fast for 0.15 s, with nothing hurting meanwhile, and 0.6 s until the next one |
| an enemy warns before hitting | 0.4 to 0.6 s; 0.8 the first ones |
| your blow | ready in 0.05 s, hurts for 0.1, and 0.15 of recovering |
| after being hurt | 1 s without it happening again |
| to beat a usual enemy | 1 to 3 blows; you stand 3 at first |
| the first dungeon | 10 rooms |

## How it grows

For each tool: **see** what it is for before having it; get it in a quiet place; use it without danger; in a fight; and with the one before. In a dungeon: an empty room, an enemy, the same one with something in the middle, a closed door, its key, the tool, a short way back, and the boss.

## What goes wrong nearly always

- **It hurts without warning.**
- **Big empty rooms:** one screen, one idea.
- **The box of whoever walks as big as the drawing:** it gets caught in the doors. Make it the size of the feet.
- **The sword goes through without touching:** what hits is wider than its drawing.
- **The same enemies with more life:** better the same ones, and another room.
- **They end as only one:** push them apart when they are nearer than their size.
- **Drawn over whoever is behind them:** sort them by their feet, from top to bottom.

## The smallest one that is already fun

One room, one enemy that warns, a blow and a dodge. If that duel is good: six rooms, one tool, and something that was seen before having it. **Do they remember where to go without being told?**

## To check it

- With the table: from **every** state that can be reached (room, and what one has), the end can be reached.
- A bot that hits and never dodges loses against the third kind of enemy.
- Each time that they are hurt, how long since the warning. Less than 0.3 s is not their fault.

Look at the first dungeon of *The Legend of Zelda*: draw it again on paper.

Also: `level-design`, `game-feel`, `metroidvania`, for a world that opens.

From: [Mike Stout on its dungeons](https://gamedeveloper.com/design/learning-from-the-masters-level-design-in-i-the-legend-of-zelda-i-), [Hyper Light Drifter](https://gamedeveloper.com/design/how-i-hyper-light-drifter-i-balances-difficulty-with-fairness), and [locks and keys](https://www.boristhebrave.com/2021/02/27/lock-and-key-dungeons/).
