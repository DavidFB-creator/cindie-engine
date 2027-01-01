# One against one

**The loop:** keep the distance at which your blow arrives and theirs does not, and guess what they will do.
**What it promises:** you lose to a person, and never to the game.

## What the best ones do

- **A ring of answers:** a blow beats a throw, a throw beats the guard, and the guard beats a blow. Without the throw, guarding always wins.
- **Each blow has three times:** it gets ready, it hurts, it recovers. What is far or strong is paid for with the last one.
- **The good part can be answered:** distance, moment and guessing, and not long rows of blows learnt alone (*Fantasy Strike*).
- **Two buttons are enough** (*Divekick*).
- **One button with layers** (*TowerFall*): dodging moves you, and then it is found out that it also catches arrows.
- **It is understood by who only looks:** trails, and big movements.

## Made with

- Steps of 1/60 of a second that are always equal: add up `input.dt`, and do as many as fit. Times are in steps.
- A table of blows. Boxes with `Rect`, and **always drawn** while you build, with `door_flag()` to see them.
- In this order: read both, move both, hit both. `on_step` and `input_stick(dev)` for who is who.
- From another computer, `online/together.h`: with equal steps it only sends what is pressed.

## First numbers

In steps of 1/60 of a second, those of *Guilty Gear Strive*:

| | Ready, hurts, recovers |
|---|---|
| a quick blow | 5, 4, 7 |
| a long one | 10, 3, 20 |
| a heavy one | 15, 4, 26 |
| one that has to be seen coming | 20 until it hurts |
| a throw | 2, and 38 of recovering |

| | Start from |
|---|---|
| the freeze | 6, and a bit more than half of the damage |
| a press is remembered | 9 |
| a person takes to react | 17. Less than that is guessed; what has to be **seen** needs more than 20 |
| life | 10 quick blows, or 5 heavy ones |
| a game | rounds of 60 s, the best of three |

## How it grows

It grows by having more to think about, and not by having more things: walk, a blow and the guard; the throw; the jump, and what stops it; what is thrown from far; and one thing for each character that breaks a rule. Begin with one against itself. The second one has to win in another way.

## What goes wrong nearly always

- **Guarding always wins:** the throw is missing.
- **One blow is four of each ten:** more time to recover, before less damage.
- **The first one ends the round:** each blow in a row hurts less and holds less.
- **Player 1 wins all the draws:** they are not moved at the same time.
- **The machine answers in one step:** it reads your buttons. Give it 0.25 s, and mistakes.
- **Ten characters, and none finished:** two.

## The smallest one that is already fun

Two equal figures, one blow, guard and throw, three to win, on one keyboard. **After ten rounds, do they laugh, and do they change how they play?**

## To check it

- From the table: who can move first after each blow, if it hits and if it is guarded. One that is quick, far **and** safe is a mistake.
- Bots that only hit, only guard, or only throw: each one has to lose to another.
- The same bot against itself, a thousand times: half for each side.

Look at *Divekick*: how much is left with two buttons.

Also: `fair-play`, `game-feel`, `online`, `together`.

From: [the tables of Guilty Gear Strive](https://dustloop.com/w/GGST/Ky_Kiske), [Sirlin on a simpler one](https://kotaku.com/risking-scorn-former-pro-is-trying-to-make-a-simpler-f-1797131152), [the author of TowerFall](https://www.gamedeveloper.com/design/the-magic-of-i-towerfall-i-depth-simplicity-community), [the freezes of Smash](https://ssbwiki.com/Hitlag).
