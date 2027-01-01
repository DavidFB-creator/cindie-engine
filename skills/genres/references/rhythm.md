# Rhythm

**The loop:** feel the beat, and land on it.
**What it promises:** it is you who is making the music.

## What the best ones do

- **First the song, and then the rules.** For those of *Guitar Hero* there was only one question: does this rock?
- **It is heard, and then it is done** (*Melatonin*): one, two, and bite. What warns is part of the place.
- **All of it moves with the beat**, even who stands still.
- **Hitting is easy, and hitting well is for who wants to:** two widths, one inside the other.
- **Harder is also seeing less:** the drawings go away, and the ear stays.
- **Missing does not throw you out**, and the song goes on.

## Made with

- `music_beat()` is the clock. **Never** count the time on your own: it ends out of step.
- With a score (`.mid`), the notes of the song and those of the game are the same. `music_speed()` for practising.
- `note_play()` so that what is hit sounds in tune, and `music_part()` so that an instrument goes quiet when it is missed.
- `input.now_ms` is the exact moment of a press.

## First numbers

How far from the beat, before or after:

| | Very good | Good | It counts as tried |
|---|---|---|---|
| a first game | 70 ms | 130 | 180 |
| *osu!*, easy | 68 | 124 | 180 |
| *osu!*, hard | 32 | 76 | 120 |
| *DDR*, for those who play a lot | 17 | 33 | |

Copying those of an arcade game is the usual mistake: people hit it, and it says that they have not.

| | Start from |
|---|---|
| a note is seen | 1.2 s before, and 0.75 when it is hard |
| how many, at first | one each beat, or each two |
| the first song | 90 to 110 beats a minute |
| a television is late | from 30 to 100 ms; a monitor, 5 |

## How it grows

Only the beat, with one button. **Not** pressing. Half beats, holding, and between beats. A second button, with the first rhythm again. Each new one is heard alone, repeated, mixed, and at last in the chorus. In a song: quiet, up, chorus, **rest**, big chorus. And one thing at a time: faster, or more notes, or less help.

## What goes wrong nearly always

- **It begins well, and ends out of step:** the time was counted with `dt`.
- **On a television nobody can play.** They are **two** settings: what is seen against what is heard, and the hand. Let them press along ten times **without any sound when they press**, take out the best one and the worst one, and keep the average.
- **Notes put by a program that listens:** they fall where the ear does not expect them. By hand, over what is sung.
- **A noise when it is missed:** one miss brings ten.
- **Flashes with each beat.** A bit bigger, a bit brighter, and less with `settings.calm`.

## The smallest one that is already fun

30 seconds of a song, one button, and a shape that beats. Without points. **Do they move their head? And do they still hit with their eyes closed?**

## To check it

- A bot that hits exactly: all very good. The same one 40 ms late, and with mistakes of 15, 30 and 60 ms: that is how hard it is.
- Ten minutes playing: the clock of the game and that of the music differ less than 5 ms.
- Notes a second in each bar, and the longest stretch without rest.
- With people: how late they are **on average** is the setting. What all of them miss is badly written.

Look at the same song in easy and in hard, in *osu!*.

Also: `fair-play`, `sound`, `game-feel`.

From: [how osu! judges](https://osu.ppy.sh/wiki/en/Gameplay/Judgement/osu%21), [setting the delays in Rhythm Quest](https://rhythmquestgame.com/devlog/10.html), [Melatonin](https://www.gamedeveloper.com/design/finding-the-beat-through-environmental-cues-in-the-rhythm-game-melatonin), [Guitar Hero](https://gamedeveloper.com/audio/classic-postmortem-guitar-hero).
