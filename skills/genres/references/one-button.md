# One button

**The loop:** press now, or wait a bit more.
**What it promises:** it is understood in one press, and never mastered.

For arcade games, for those that run on their own, and for a first game: it can be made in an afternoon.

## What the best ones do

- **The world is made for your speed** (*Canabalt*): the widest gap depends on how fast you go, so tripping makes you slower, and not dead.
- **The mistake is also the brake:** hitting a box takes a third of the speed. Whoever is suffering gets an easier game, without a menu.
- **The edges help you:** roofs are longer than they look, and boxes are only hit in their last two pixels.
- **An act that nobody has seen:** to jump and to turn are known. To stretch, to split, to change sides (Kenta Cho has made hundreds).
- **One press with two results** (*Downwell*): shooting down also holds you up.
- **To hold is to bet:** the longer, the more points, and the more that can be hit.

## Made with

- `input.ok` when it is pressed and `input.ok_down` while it is held: a key, a click, a finger and any gamepad are the same.
- With only one thing to do, all the screen is the button on a phone: there is nothing to write.
- What comes next is made from what can be reached from the last one, with `chance_between()`.

## First numbers

| | Start from |
|---|---|
| speed | from 0.4 to 1.7 screens a second, rising quickly at first and then slowly |
| what is seen ahead | never less than 0.6 s |
| the widest gap | 0.67 s of running at the speed of now |
| something special | each 3 to 8 pieces; between one and the next, the usual |
| from losing to playing | less than 0.5 s |
| the first games | from 10 to 30 s |
| a person | takes 0.29 s to react, and misses the moment by 0.04 to 0.06 s |

## How it grows

The act alone; with a danger; the danger with another rhythm; two at once. There are two ways: always the same, and only you get better (*Flappy Bird*), or faster and faster (*Canabalt*). Choose one.

## What goes wrong nearly always

- **Pressing all the time, or never, gives points.** The act has to cost something.
- **By chance, it cannot be done:** the perfect bot dies.
- **It answers late:** act when it is pressed, and not when it is let go.
- **A menu to start again:** the same button, at once.
- **Thirty quiet seconds each time:** start nearer to the danger.
- **Only the points change:** say how near the best one was.

## The smallest one that is already fun

A box, an act, a danger and the points. **When they lose, does the finger press before the head decides?**

## To check it

There is nothing that can be measured so well:

1. The perfect bot hardly ever dies. If it does, a piece cannot be done.
2. The same one with the mistakes of a person: `Person` in `playtest`. In a study, what it said was hard was also hard for people nearly eight times in ten.
3. A thousand games, and **how many die in each piece**, not the average. Flat is always the same; going up is a curve; a peak is a piece that is not fair.
4. Bots that never press, always press, or press each half second: all of them do badly.

Look at what happens after tripping in *Canabalt*.

Also: `game-feel`, `playtest`.

From: [the numbers of Canabalt](https://gamedeveloper.com/design/tuning-canabalt), by its author; [the study of the bot and the people](http://www.fdg2015.org/papers/fdg2015_paper_02.pdf); [what can be done with a button](https://dev.to/abagames/how-to-realize-various-actions-in-a-one-button-game-fak), by Kenta Cho.
