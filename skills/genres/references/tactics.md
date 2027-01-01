# Battles by turns, on squares

**The loop:** look at where each one can go and what it would do there, and find the best order.
**What it promises:** if it went wrong, it was a decision, and you know which.

## What the best ones do

- **The enemy says what it is going to do** (*Into the Breach*). Each turn is a puzzle: move, push or block before it happens.
- **What is not understood goes out**, however good it is. A small drawing that moves is worth three sentences.
- **Something to look after that cannot run away.** If only your own people are in danger, running away is too easy.
- **Small numbers that hurt:** with twice the life, nobody cared about losing any.
- **Try before deciding** (*Tactical Breach Wizards*): all can be undone until the turn ends.
- **A 85 % that is nearly always** (*XCOM 2*, when it is easy): nobody reads it as "one in seven fails". Or no dice at all.

## Made with

- The state in a struct without pointers, and one function that applies an action. **What is shown before is the same function, over a copy.** Then it never lies.
- `paths_measure()` for where each one gets to, `tiles_sees()` for who can shoot whom.
- `camera_from_screen()` for the square under the mouse; with a gamepad, a square that jumps.

## First numbers

| | Start from |
|---|---|
| the board | 8 x 8, drawn by hand |
| yours | 3, each one with something that only it does |
| a battle | 5 turns |
| enemies at once | 3 to 6 |
| between battles | all are healed |
| a square | 0.1 s, and it can be skipped |
| all of the turn of the enemy | less than 5 s |

## How it grows

With **questions**, and not with life. Moving and hitting. Something to look after. The ground counts: water, holes, walls. An enemy that asks for the opposite. And then together. What goes on to the next battle is little, and it has a name.

## What goes wrong nearly always

- **Waiting is the best:** give them a reason to go forwards, or count the turns.
- **All the enemies are life and damage.** One verb for each one.
- **"I did it all right, and I lost":** the dice decided alone.
- **Two turns walking:** that they meet in the first or in the second. Cut the map in half.
- **Nobody knows who goes first:** a number over each one.
- **Losing one is losing it all:** they load the game again.

## The smallest one that is already fun

8 x 8, three of yours, one of which pushes, and two enemies that warn. Five turns, and undo. **Is there a turn in which you stop for a minute, and then smile?**

## To check it

As it does not draw, try all the orders of a turn:

- how many avoid all the damage? If none does, often, it is not fair; if nearly all do, there is no puzzle;
- bots: by chance, one that attacks, one that waits, and one that looks for the best turn. The one that waits cannot win;
- what is shown against what happens, in a thousand turns: never different;
- a weapon that is never in the best turns, or always, is wrong.

Look at the arrows and the numbers of *Into the Breach*.

Also: `game-ui`, `playtest`.

From: [the authors of Into the Breach](https://www.gamedeveloper.com/design/reimagining-failure-in-strategy-game-design-in-i-into-the-breach-i-), also on [its screen](https://gamedeveloper.com/design/-i-into-the-breach-i-dev-on-ui-design-sacrifice-cool-ideas-for-the-sake-of-clarity-every-time-), and [the one of XCOM 2 on chance](https://www.gamedeveloper.com/design/jake-solomon-explains-the-careful-use-of-randomness-in-i-xcom-2-i-).
