# Cards

**The loop:** choose which one goes first with the little that there is, win, and take one more card, or none.
**What it promises:** this time it is going to be something that nobody had built.

What is around it, from one game to the next, is in `roguelite`.

## What the best ones do

- **What the enemy is going to do, with its number** (*Slay the Spire*). They began by hiding it; then drawings; and at the end, the exact number, because then one can plan.
- **Saying no is also a choice:** each card that comes in makes the others come out less.
- **Strong is all right, and never used is not.** It is for one person: a combination that breaks everything is a party.
- **Bad luck is paid for:** each common card makes it a bit easier that the next one is rare.
- **Something that is already known** (*Balatro*): with the hands of poker, half of the rules are explained.
- **Let it be seen adding up**, one by one, each time higher.

## Made with

- `Bag` in `rules/chance.h` for a deck: nothing comes out again until all of it has.
- Each card is a row of a table: what it does, in numbers. **The text comes out of those numbers**, and never by hand: that is how they say the same.
- A card is a layer: see `card_image()` in `examples/cards`. With it, it tilts, shines and burns. `Spring` for where each one is.
- The rules in functions that do not draw, so that a bot can play a thousand games.

## First numbers

| | Start from |
|---|---|
| the deck at the start | 10 cards, of 3 or 4 kinds, clear and weak |
| to spend, to draw | 3 and 5 |
| offered after a fight | 3, or none |
| common, good, rare | 60, 37 and 3 in a hundred |
| cards in all, for each character | 20 at first; the big ones, 75 |
| a fight | 4 to 8 turns |
| a whole run | 30 to 60 minutes |
| what is asked for, in *Balatro* | 300, 800, 2000, 5000, 11000, 20000: it grows most at the start |

## How it grows

Three fights with a new enemy each. The first hard one, once they have chosen four or five times. Each boss is a question that one kind of deck cannot answer. What makes it harder comes after having won, one rule at a time.

## What goes wrong nearly always

- **All the cards are damage with another number.** Each one has a moment when it is the best, and another when it is the worst.
- **Taking one is always right:** let a fat deck hurt, and sell taking them out.
- **Cards that say a lot:** if it does not fit in ten words, it is two cards.
- **The numbers are not told:** how much is left, how much it will hurt.
- **One that never ends:** let a bot look for it, and decide whether it is funny.
- **It was lost in minute 5, and it ends in 30.** Shops, and ways of taking cards out.

## The smallest one that is already fun

10 cards, 20 to come, three enemies in a row. On paper is enough. **Do two people end with different decks, and does each one defend theirs?**

## To check it

- For each card, how often it is taken, **and** how often it is in the decks that win. The first one low: nobody wants it. The second one high: too strong. Both are needed.
- Bots that always take, never take, and choose. Ten thousand games. The one that chooses wins.
- The longest turn and the biggest number.

Look at the first ten choices of a game of *Slay the Spire*, and at those that you leave.

Also: `playtest`, `game-ui`, `economy`.

From: [how Slay the Spire uses its numbers](https://gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder), its wiki on [cards](https://slaythespire.wiki.gg/wiki/Cards), that of [Balatro](https://balatrowiki.org/w/Blinds_and_Antes), and [Cobalt Core](https://gamedeveloper.com/design/how-cobalt-core-makes-movement-as-exciting-as-fighting-in-its-roguelike-deckbuilder-combat).
