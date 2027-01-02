---
name: writing
description: The words of a game - names, buttons, dialogues, errors, objectives, jokes and translations. A script says what is missing in each language. Use it when writing any text that is seen, when it sounds like a machine, or before translating.
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# The words of a game

The best text is the one that is not needed. `game-ui` already asks you to take away half of the words, twice. This is for those that are left.

## The order

1. **Play it without sound and without text.** Only write where somebody gets lost.
2. **One page with a name for each thing** and for each action, and the same one always. If "energy" and "stamina" are the same bar, one is left over.
3. **Each one who speaks, in three lines:** what they want, how they talk, and **what they would never say**.
4. First the plain sentence, that says what it has to. Then the voice.
5. In `assets/lang`, and the code with `text_get()`. A line that begins with `#`, before it, is for whoever translates.
6. Read it aloud, inside the game, as fast as it is played.
7. Look at somebody playing, and **ask what they remember**. In *Portal* they asked after each test, and what had not arrived was cut, or put on the walls. Saying more only made people listen less.

## Numbers

| | Start from |
|---|---|
| words at once, while playing | 8 at most |
| a line of somebody who speaks | 40 letters, 2 lines, one idea |
| a line that goes away on its own | 1 s, and 0.3 more for each word; never under 2 |
| letters that come out one by one | 30 to 50 a second, and one press shows them all: `text_block()` |
| what is shouted while playing | 3 to 8 words, 5 different ones or more, never the same twice in a row, and 8 to 20 s of silence after |

## So that it does not sound as if a machine had written it

| The first thing that comes out | Instead |
|---|---|
| "ancient evil", "echoes of the void", "embark on a journey" | something that is only in this game: the bakery on the corner, a bike without a bell |
| everybody polite, in whole sentences, and with a joke at the end | one who never finishes a sentence, one who only asks, one who talks about her knees |
| "It is not just a sword: it is a promise" | "Cuts twice. Breaks on a Tuesday" |
| three things in each list, and a big word at the end | the one that matters |
| saying what one feels: "I am so scared" | what one does: "Is the door locked? Look again" |
| the lesson of the story, in the last line | nothing. They have played it |

A joke goes where it is heard once: on a sign, in a thing that is looked at. Never in an error, in losing or in a shop, which are seen fifty times.

## People who seem to notice

You do not need branches: you need small rules, and that the most exact one wins. *Left 4 Dead 2* and *Hades* do it, and it seems that the game has been looking at you.

```
when something happens: take the lines whose conditions are all true, and that have not just been said
none? then silence, which is a good answer
of the ones with more conditions, one by chance. Note it down, and be quiet for 12 s
```

"You again", with no conditions. "With that leg?", if they come badly hurt. "Third time today", if they have lost twice. With thirty of these there is somebody there.

Ways of telling something, of choosing, of ending and of being funny, with what each one costs: `references/stories.md`.

## Each kind of text

- **The name of the game:** something of what is done in it, that can be said aloud and looked for. Not a word with a beautiful sound that could be of a perfume.
- **A button:** what is going to happen. "Keep it", "Delete it".
- **A thing:** its name, what it does with its number, and when it ends. Then, if you want, one line with flavour. Without that line it is still understood: `Springs. You jump 20 % higher, until the night.`
- **An error:** what has happened, what is safe, what can be done. No jokes, and nobody is to blame. `It could not be saved. The disk is full. Your game of 18:40 is safe.`
- **Losing:** why. `The gull saw you.` It is the text that is read the most.

## Other languages

- **Whole sentences,** and never pieces put together by the code: in another language they go in another order. `Coins: %d` needs no plural; some languages have six.
- A short text can need **two or three times as much room**, and a long one, a third more.
- Somebody translates "Level" without seeing the game, and makes the plane fly level. It has happened. So: `# a button, 12 letters at most: to go up a level`, and who says it to whom, with what they are, because in many languages it changes.
- What a machine translates is a draft. If nobody who speaks it has played it, do not announce that language.

```sh
python scripts/check_texts.py path/of/the/game
```

It says what is missing in each language, whether the `{}` and the `%` are the same, what is still in English, and what is much longer. Then look at all the screens in all of them.

## Check it

- [ ] Cover the names: is it known who says each line?
- [ ] More than 8 words while playing: look for them in `texts`, which `play` gives.
- [ ] A bot plays for ten minutes: nothing is said twice in a row.
- [ ] Read aloud. What you would not say is not written.

Whether it is funny, only people know. Tell it to somebody, and do not explain it.

From: [how Portal was written](https://www.gamedeveloper.com/business/still-alive-kim-swift-and-erik-wolpaw-talk-portal), [the eight words of Plants vs. Zombies](https://gamedeveloper.com/design/gdc-2012-10-tutorial-tips-from-i-plants-vs-zombies-i-creator-george-fan), [the rules of Left 4 Dead 2](https://emshort.blog/2012/03/16/gdc-2012-talk-on-dynamic-dialogue/), [Hades](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death), [Disco Elysium](https://gamedeveloper.com/business/understanding-the-meaningless-micro-reactive-and-marvellous-writing-of-i-disco-elysium-i-), [how much longer texts get](https://www.w3.org/International/articles/article-text-size) and [why not to put pieces together](https://www.w3.org/International/articles/composite-messages/), and [the plane](https://legendsoflocalization.com/articles/localizing-skies-of-fury-dx/). How long a line stays and how many are shouted are ours.

Also: `game-ui`, `tutorial-and-difficulty`, `releasing` for the page of a shop.
