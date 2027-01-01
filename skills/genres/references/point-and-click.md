# Looking, using and talking

**The loop:** look all over the place, have an idea, and get an answer that is worth it even when it is no.
**What it promises:** you are cleverer than the lock, and this world is fun to touch.

To find out who did it, `deduction`. To choose what to say, `story`.

## What the best ones do

- **First the problem, and then what solves it** (Ron Gilbert, of *Monkey Island*). Who has seen the hole takes the rope because they have had an idea.
- **Several things open at once:** who gets stuck in one goes to another. In the big part of *Monkey Island 2* there are four.
- **They open and they close:** solving one opens two or three, and those join in one. Then, another place, and the old things go away.
- **They are thought out from the end to the beginning**, in a drawing of what each thing needs.
- **Pointing at something says what will happen**, and it is already a joke (*Return to Monkey Island*).
- **Each room is good for something:** a problem, a person, a bit of the story.

## Made with

- The puzzles as data: what each one needs, and what it gives. The game and the test read the same.
- `ui_area()` for each thing that can be touched, `ui_tip()` for its name, and a button that shows all of them.
- `EFFECT_OUTLINE` for what is under the mouse. `text_block()` for what is said. What one carries, as the bag of `examples/interface`.

## First numbers

| | Start from |
|---|---|
| a first game | 3 to 5 rooms, 6 to 10 things, 5 to 8 puzzles, half an hour |
| open at once | 2 to 4 |
| what can be touched | 28 units at least, and 50 with fingers |
| a hint is offered | after 3 to 5 minutes without anything new |
| the answers to what does not work | the 20 most usual ones, each with its own |

## How it grows

**A cage:** one room, one thing to get, one object. It teaches to look, to take and to use. It opens: three rooms, and two or three problems that are all seen. Something from one helps in another. All of it meets, and what was carried is spent. Harder is more steps between one thing and another, and **never** less sense, or smaller things.

## What goes wrong nearly always

- **Looking for the pixel:** the mouse goes by rows. Let all that can be touched be shown.
- **"How would I have known?":** two clues for each thing, in two places.
- **"That does not work", two hundred times:** the answers are half of the game.
- **A good idea that is not taken:** take it, or say why not in a way that helps.
- **Something that was left behind, and now it cannot be finished.**
- **Walking again and again:** pressing twice goes at once.
- **Beautiful rooms where nothing answers:** draw less.

## The smallest one that is already fun

One room, a door, five things, two puzzles that cross, and an answer for **each pair**. With rectangles and words. **Do they try silly things only to read what it says?**

## To check it

- With the data, go through all the states: it can be finished **from any of them**. It is the test that is worth most.
- How many puzzles are open at each moment.
- A list of the pairs that only have the usual answer.
- Things that are too small, or one over another.
- With people, how long each one takes, and look at those who take longest.

Write down what you could be solving at each moment in *Monkey Island 2*.

Also: `art-direction`, `game-ui`, `puzzle`.

From: Ron Gilbert, on [why many are bad](https://grumpygamer.com/why_adventure_games_suck/) and on [drawing what each thing needs](https://grumpygamer.com/puzzle_dependency_charts); and [Monkey Island 2, counted](https://www.gamedeveloper.com/design/designing-puzzles-for-adventure-games-analyzing-monkey-island-2-puzzle-dependencies-and-balancing).
