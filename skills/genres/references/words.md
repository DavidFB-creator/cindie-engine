# Words, quizzes and typing

**The loop:** look for a word, or type it, and "of course!".
**What it promises:** you already know all that you need.

## What the best ones do

- **Two lists** (*Wordle*): a short one of words that people know, for what has to be guessed; and a long one, for what is accepted. So nobody loses by a word that they had never seen, and nobody is told that a real one does not exist.
- **Somebody reads the short one**, word by word: I know it, I do not, maybe.
- **One a day, the same for all:** three minutes, and something to talk about. What is shared tells how it went, and not the answer.
- **When typing, something to decide** (*Epistory*): one is fast, one has a long word. Which one first? If not, it is only copying.
- **More on the screen than what can be typed:** choosing is the game.

## Made with

- `input.typed` for the letters: they are letters and not keys, so each keyboard works. `ui_field()` for writing a whole line.
- The lists in `assets`, one for each language: five letters in English are not five in another one.
- `text_has_letter()` to know that all of it can be drawn.
- To compare, without accents and in small letters, if that is what you have decided; and to show, well written.

## First numbers

| | Start from |
|---|---|
| to guess a word | 5 letters, 6 tries |
| words to guess, and accepted | some 2,300 and 13,000 in *Wordle* |
| people type | from 30 to 60 words a minute; count on from 20 to 110 |
| a word of 6 letters | 1.4 s for somebody usual, and 3.6 s for somebody slow, and half a second to read it |
| what is asked for | 60 to 80 % of what they did in the first minute |
| a question | 10 to 20 s, once it has been read, and four answers of the same length |

## How it grows

To guess: by how known the word is, and by how many are nearly the same. To type: short ones, longer ones, two at once, choosing, and words that do things. In a quiz, one that nearly everybody knows first, and the one worth most at the end.

## What goes wrong nearly always

- **The list as it came from the internet:** words that nobody knows, and insults. Order it by how used they are, and read it.
- **"It is not a word", and it is.** Note down all that is not accepted, and look at it.
- **Accents and letters such as ñ** are not taken.
- **Two words that begin the same:** it attacks the other one. Not two at once.
- **Questions made by a machine:** false, or with two right answers, or the right one is the longest. Each one with where it comes from, and somebody who has read it.
- **Only red and green:** a shape too.

## The smallest one that is already fun

Fifty chosen words, one rule, three minutes, and an end that fits in a message. **Do they ask for the one of tomorrow, or show it to somebody?**

## To check it

- A simple bot solves all of them: how many tries, and which are the traps.
- All that has to be guessed is in the long list, and none is repeated in a year.
- To type: bots of 20, 52 and 100 words a minute, with 5 % of mistakes. All of them get to the third wave.
- In a quiz, whoever sees **only the answers**: if they guess more than one in four, the right one is given away.

Look at what the second try of *Wordle* already tells.

Also: `game-ui`, `social`, for playing with others.

From: [how the words of Wordle were chosen](https://www.techradar.com/news/think-wordle-is-hard-now-one-woman-saved-it-from-being-a-lot-tougher), [how fast people type](https://www.aalto.fi/en/news/the-traits-of-fast-typists-discovered-by-analysing-136-million-keystrokes), and [typing games with something to think about](https://www.gamedeveloper.com/game-platforms/finding-gameplay-depth-in-typing-games).
