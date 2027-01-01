# A ball

**The loop:** read where it is going, be there, and hit it as you meant.
**What it promises:** the ball does not lie, and your hand gets better.

Football, tennis, golf, billiards, pinball.

## What the best ones do

- **From far away, and small** (*Sensible Soccer*): much of the pitch is seen, so passing is a decision.
- **It is bent after the kick:** the stick, in the first tenths of a second, turns it or lifts it. One button, and many shots.
- **The ball is of nobody:** it is pushed, and who turns can lose it.
- **It goes faster than people:** from 2 to 2.6 times. So it is waited for, and not run after.
- **Each thing bounces in its own way** (pinball): the rubber grips, and the table slides.
- **In golf, holes by hand** (*Cursed to Golf*): those made by chance did not ask for the shots that they wanted.

## Made with

- For one or two balls, your own sums: place, speed, what it loses each second, and what it bounces. Steps that are always equal, and **never more than half of its radius in each one**.
- If there are many things, or they push one another, `physics`, with `.fast = true` for the ball.
- `input_aim()` for aiming by pulling. Its shadow says how high it is.
- `camera_follow()` to a place between the ball and where it is going.

## First numbers

| | Start from |
|---|---|
| to run along the whole pitch | 5 to 8 s |
| a ball, when it is kicked | 2 times as fast as a player |
| to bend it | during 0.15 to 0.2 s, and the first moments count most |
| it stops on its own | after 2.5 s along the ground |
| the goal | from 13 to 22 % of the width |
| billiards | ball against ball keeps 0.95, and against the edge, from 0.6 to 0.9 |
| the flipper of a pinball | turns 51 degrees, in 0.05 s |
| a game | 2 or 3 minutes, or 5 goals |
| after a goal | 1.5 s, and it can be skipped |

Choose how long things take, and work out the rest from there. The real sizes, on a screen, feel like lead.

## How it grows

A ball and a wall: hitting it is already nice. Where to hit it. Something in the way. Somebody who only defends. And a whole game. Who plays against you gets better at **when they decide** and at how they aim, and not at running.

## What goes wrong nearly always

- **It goes through things**, when it is fast: see the steps of above.
- **The flipper jumps from one place to another:** it has to turn, and give the ball the speed of where it hits.
- **It is stuck to the foot:** small pushes.
- **The machine stops all of it:** it reads your button. It decides 0.2 to 0.35 s late, and aims a bit wrong.
- **A ball that stops, or goes round for ever:** after 5 s without anything new, a push.

## The smallest one that is already fun

A ball, two goals, two people, one button, a minute. Or a flipper and three things to hit. **When it is over, do they go on hitting it?**

## To check it

- Ten thousand shots by chance: none gets out, none goes through anything, and all stop.
- The same shot, the same place. And with 1 % more, somewhere near.
- From where one scores: if from one place it is more than 70 %, that is all the game.
- A bot against itself: half for each side, and from 2 to 4 goals a minute.
- In golf, try all the angles and forces: if less than 2 % is any good, it is a lottery.

Look at the first two tenths of a second after kicking in *Sensible World of Soccer*.

Also: `physics`, `together`, `game-feel`.

From: [the code of Sensible World of Soccer](https://github.com/zlatkok/swos-port), [how billiard balls behave](https://drdavepoolinfo.com/?p=2349), [the physics of a pinball](https://blog.voxagon.se/2016/02/25/pinball-physics.html), [Cursed to Golf](https://limitedrungames.com/blogs/news/interview-cursed-to-golf).
