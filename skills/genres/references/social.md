# Lying, drawing and guessing what others think

**The loop:** look at a face, think about what it knows, and say something that tells enough and not too much.
**What it promises:** you will know your friends better, or find out that you did not.

## What the best ones do

- **Something to do while one lies** (*Among Us*): it gives a reason for being somewhere, and something to talk about.
- **Questions that are dangerous for both** (*Spyfall*): if it is clear, it helps the spy; if it is not, you look like one.
- **The bad one can win on their own:** by guessing the place. Being found out is not the end.
- **Neither all nor none** (*Dixit*): who gives the clue only wins if some guess it.
- **One word** (*Codenames*): it is quick, and all the difficulty is in thinking.
- **What is secret is on the phone** (Jackbox). And people are who make the jokes: the game only asks.

## Made with

- `phones/phones.h` and `examples/floe`: to each one, what is theirs. From different houses, `online`.
- **What goes to a phone never says what another one is.** Look at it in the test: somebody will.
- All get a text of the same length, and all press something: if not, it is known by who is reading.
- The host can take out a name or a drawing at once.

## First numbers

How many bad ones there can be **grows much more slowly than how many people there are**. If all vote by chance, somebody goes each night, and the bad ones win as soon as there are as many of them as of the others, they win:

| People | With 1 | With 2 | With 3 |
|---|---|---|---|
| 5 | 53 % | 87 % | |
| 7 | 46 % | 77 % | 94 % |
| 9 | 41 % | 70 % | 89 % |
| 10 | 49 % | 78 % | 93 % |
| 11 | 37 % | 65 % | 84 % |
| 13 | 34 % | 61 % | 79 % |

So with one person more it can be **worse** for the good ones: from 9 to 10, for example. Clues and things to do lower all of it, so begin over 50: 1 up to 6 people, and 2 from 7. And work out yours, for each number of people, with your own rules.

| | Start from |
|---|---|
| a round | 5 to 8 minutes |
| to talk, and to vote | from 30 to 45 s, and 30 |
| to draw, and to write | 80 s, and from 30 to 45 |
| places, for a spy | 26 |
| points, when giving a clue | 3 if some guess it, and 0 if all do, or nobody |

## How it grows

A round in which all are good, or with the cards seen. Then one bad one, whose card says what to do **and a first lie to tell**. Talking in turns of ten seconds, and then freely. More roles, from the third game, one at a time. When drawing: easy words, then ideas, and at the end something that has come out today.

## What goes wrong nearly always

- **At first there is nothing to talk about:** they accuse by chance. The first round gives a clue, and nobody goes out.
- **Who goes out waits ten minutes.** They go on with something, or it is short.
- **Two people decide it all:** first, each one writes a sentence.
- **An empty box to write in:** an example, the beginning of a sentence, or a button, "give me one".
- **Jokes written by a machine:** silence. They are funny if they are made by friends.
- **Questions about the body, or that are private:** out.

## The smallest one that is already fun

A page that gives each one a word: the same for all, except for one. Four people, five minutes. **When it is over, do they go on talking about who suspected whom?**

## To check it

- Ten thousand games of bots that vote by chance, for **each** number of people. And then, of bots that use the clues. From 40 to 60 % for each side.
- How long it is until the first one goes out, and how much they miss.
- For guessing: take out the words that less than 10 % get, and those that more than 90 % do.
- Read all that gets to each phone.

Write down ten questions of *Spyfall*, and what each one gives away.

Also: `together`, `words`, `online`.

The table is ours: it has been worked out, and also played 200,000 times. From: [the sums of Mafia](https://arxiv.org/pdf/1009.1031), by Piotr Migdał, who ends it with another rule; [the rules of Spyfall](https://ultraboardgames.com/spyfall/game-rules.php); [how Codenames came to be](https://codenamesgame.com/news/the-story-behind-codenames-a-game-of-words-wits-and-worldwide-success); [how Jackbox chooses its games](https://www.builtinchicago.org/articles/jackbox-games-design-party-pack).
