# Low Tide

## In one line

A crab moves house on a beach, carrying one shell at a time, before each wave takes what is not under cover.

## Why this one

- Headline: "The game in which you move house every twelve seconds"
- Known: walking with the arrows, taking things and leaving them with one button
- New: the sea draws the map again with each wave, and what you build is what saves you
- The first idea that came out: a hermit crab in a platform game; this one decides something every few seconds, and that one only jumped
- Left out: a lighthouse that is tuned like a radio (nothing to decide); bees that deliver letters (the same as many others)

## The loop

- Every few seconds: take the near shell, or the big one that makes you slow
- Every minute: four waves; each one goes further in, and leaves new things
- The whole game: 5 tides, about 6 minutes. It is won with a house of 12 shells, and lost when a wave catches the crab outside. One plays again because the beach is different each time

## The biggest doubt

- Question: is waiting for the wave tense, or is it only waiting?
- I will know with: a bot that always takes the nearest shell gets from 3 to 8 of 12, and in each wave there are at least 3 moments to choose
- What came out: with waves every 20 s it was only waiting; with 12 s, the bot gets 5, and I left the big shell twice to get home in time

## What there is

Must have:
- 1 crab: walks, takes, leaves; slower the more it carries
- 3 shells: small (1 point, fast), big (3, slow), broken (0, but it stops a wave once)
- 1 house that grows with what is brought
- 1 wave, with a line of foam that says two seconds before how far it will get
- 1 gull from the third tide, which takes shells that are left alone

Would be nice:
- A bottle with a message in each tide
- Two crabs on the same computer

Will not have:
- Levels made by hand, fights, a shop, a story in words

## How it grows

| Part | New | Harder |
|---|---|---|
| Tides 1 and 2 | carrying, and the line of foam | the wave gets further in |
| Tides 3 and 4 | the gull | 10 s between waves |
| Tide 5 | rocks that come out and give cover | the wave gets to the house |

## How it looks and sounds

- Three words: warm, wet, tiny
- Drawn as: cut paper
- Colours: those of a beach towel left in the sun. The sand is its pale stripe, #EADFC4, and has nothing that shines; the crab, #7A3B2E; what can be taken, a washed coral, #E08A72; the sea and its danger, petrol, #1E5B66; only the foam is #FFFDF4
- Sound: the sea, louder as the wave comes near, so that it can be played by ear; a wooden click for each shell

## Screens

- The first one: the beach from above, with the title written in the sand. The choices are four shells; the crab walks to the one that is selected, and a wave takes them away when one is pressed
- Playing -> pause and options -> the end, won or lost, with the house that was built -> playing again with one press, or the title.

## In the code

- There are several of: shells, 3, and tides, 5. Each one is a line of a table, `SHELLS` and `TIDES`, with its numbers
- Written once, for all: being carried, by the crab or by the gull; what a wave takes away; the shell that is a button, in the first screen and in the pause
- To add one more: a shell is a line of `SHELLS` and its drawing; a tide, only its line

## Done when

- [ ] From the title one is playing with one press, and in 10 seconds has taken a shell without reading anything
- [ ] The foam is seen 2 s before each wave, and the wave gets exactly to it
- [ ] A wave that catches the crab outside ends the game, and one that finds it at home does not
- [ ] A broken shell stops one wave, and the second one goes through
- [ ] With 12 shells it is won, also if the last one is brought in the same instant as a wave
- [ ] After winning and after losing, one press starts again with everything at its start
- [ ] Closing it in tide 3 and opening it again starts from the title, and the best house is still there
- [ ] A pause while the wave is coming breaks nothing, and does not give time to think: the beach is covered
- [ ] The simple bot wins fewer than 1 of 10, and one that goes home in time, more than 5
- [ ] It is played whole with the keyboard and with a gamepad
