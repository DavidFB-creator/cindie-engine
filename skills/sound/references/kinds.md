# Kinds of music, and of sounds

**Decide first what is heard when nothing happens, what changes it, and what stops it.** One tune in three ways, calm, whole, and only its bass, goes further than three tunes.

Tempos are beats in a minute. Most of them come from people who have written down the songs by ear.

## Music

| | Seen in | Made of | How it follows the game | Take it if | Not if |
|---|---|---|---|---|---|
| **the one that runs** | *Super Mario Bros.*, 200 | a tune, a bass, drums of noise, short notes | with little time left, 300 | short levels | one has to think |
| **an old console, heroic** | *Shovel Knight*, 150, A minor | two squares, a triangle, noise | one for each level | pixels, heroes | hours: it is shrill |
| **a puzzle that turns** | *Tetris*, 150 | an old tune over a bass that walks | quicker, or a semitone up, in each level | minutes | an hour of thinking |
| **by layers** | *Celeste*, its first city, 90 | piano, synths, drums | each place brings in one more, in some 4 s | there is an order | one comes and goes |
| **the one that turns into another** | *Celeste*, the hotel, from 72 to 112 | a piano, and at the end a band | each part waits for the story | a chapter of a quarter of an hour | any order |
| **two sisters** | *FTL* | the same chords; one has drums | it changes when a fight begins | many fights | fights of 5 s |
| **the tune that comes back** | *Undertale*: it is in 13 songs or more | from 4 to 8 notes that can be sung | slower, with another instrument, another rhythm | people, stories | twenty minutes of game |
| **every day** | *Stardew Valley*, 90, in three | guitar, flute, soft piano | by the season, the hour, the rain | villages | danger |
| **the network plays** | *Mini Metro* | each line is a rhythm and a note | what you do is the music | building | a hundred things at once |
| **the pianist who looks** | *Untitled Goose Game* | a prelude cut into small pieces | nothing, a little or all, by what the goose does | comedy, hiding | there are no clear moments |
| **synths that breathe** | *Cocoon* | four of them, wind, drops | made as it goes, with long rests | being stuck | a tune is wanted |
| **nearly never** | *Minecraft*: ten minutes or more between songs | slow piano, and much echo | by chance | building for hours | ten minutes |
| **none in the fight** | *Dome Keeper* | each monster has its sound, and a bell ends it | music is a treat | listening | the effects are poor |
| **sounds without a name** | *Limbo* | recordings that nobody knows what they are | the place, and danger | unease | joy |
| **the song is the clock** | *Crypt of the NecroDancer* | clear drums | it ends, and so does the level | moving with it | it may be played without sound |
| **a band of a time** | *Cuphead* | brass, brushes, solos | one for each boss | one style rules it all | there is nobody to play |
| **of the same stuff** | *Tearaway*: paper, with sounds of paper | what the world is made of | | it is made by hand | |

*Dome Keeper* took the music out of the fights because tension went away with it; *FTL* does the opposite. To **hear** the danger, none. To **feel** it, music.

**Chords to begin with.** Calm: I, IV. To leave home: i, bVII, bVI, bVII. Curious: I, II. Hope, with a doubt: I, bVII, IV. A threat: i, bII. Sad: i, bVI, bIII, bVII.

## That it does not tire

- It begins saying where one is, in one or two bars that are heard only once.
- **Three times at most without a change:** take the tune away for 8 bars, or rest from 20 to 60 s. Eight bars at 120 are 16 s; sixteen, 32.
- If one dies each ten seconds, **it does not begin again when one dies**. Losing says "again", and not "it is over".
- Notes by chance: of five (C D E G A), never the same one twice, and one of each three is a silence.
- Who wrote the one of *Super Mario* lay down and listened to it for hours. If he could not, something was wrong with it. Ask somebody to play for half an hour, and then whether they took it off.

## From one to another

| | When | How |
|---|---|---|
| danger begins | in the next beat | the drums, in one beat |
| it ends | after 4 s of calm, in the next bar | out in 2 to 4 bars |
| another place | in the next bar | they cross in one bar, if they have the same tempo and key |
| another tempo | at the end of 4 bars | a cymbal covers it |
| a boss | at once | cut, half a second of nothing, and the first beat |
| a prize | in the next half beat | one or two bars in the same key, and the song at half |
| dying | at once | dull in 0.2 s, and it goes on |

`music_beat()` says where the song is. They are where to start.

## Sets of sounds: one for each game

| | Made of | Goes with | Careful |
|---|---|---|---|
| **what each thing is made of** | real things, knocked together and recorded, as in *Celeste* | jumping, touching | 4 to 6 takes of each |
| **the mouth** | pops, "tk", "fff". The one who did those of *Celeste* begins like this | comedy, one person, a weekend | the breath |
| **an old console** | squares and noise: `effects.py` | pixels | too high, and it hurts |
| **paper** | one sheet, quick or slow. In *Tearaway*, the slow ones were not softer | cut paper, cards | all alike |
| **toys** | wood, springs, little bells | children, physics | too cute |
| **metal** | blows with a tail of a second | machines, swords | three tails at once |
| **soft notes** | in the key of the music, as the buttons of *Mini Metro* | little of everything | under 300 Hz a phone is not heard |
| **made-up voices** | a note for each two letters: high or low, still or jumping, by how they feel | talking | it can be turned off |

## How loud

Sony asks for -24 LUFS at home and -18 in the hands, 2 up or down, and never over -1 dB, measured over half an hour of all kinds of moments. We have found nothing official for a computer: -20 is in the middle.

Inside: the music, from 6 to 10 dB under what the player does; the place, from 15 to 20; and the music from 4 to 6 lower while somebody talks.

**All machines write the same one:** minor, 120, piano, slow strings. Take three lines of the first table that have nothing to do with each other, and try those.

From: [Mini Metro](https://designingsound.org/2016/02/18/the-programmed-music-of-mini-metro-interview-with-rich-vreeland-disasterpeace), [the goose](https://gamedeveloper.com/audio/getting-goosey-with-debussy-creating-an-adaptive-score-for-i-untitled-goose-game-i-), [Cocoon](https://www.asoundeffect.com/cocoon-game-audio/), [Dome Keeper](https://www.gamedeveloper.com/business/how-dome-keeper-focuses-on-systems-that-feed-into-one-another), [Limbo](https://gamedeveloper.com/audio/-i-limbo-i-sound-design-ambiguity-is-the-key-to-atmosphere), [Tearaway](https://designingsound.org/2013/12/12/the-sound-of-tearaway/), [FTL](https://www.pcgamer.com/ftl-faster-than-light-soundtrack-ben-prunty), [Undertale](https://www.gamedeveloper.com/audio/an-examination-of-leitmotifs-and-their-use-to-shape-narrative-in-undertale-part-1-of-2), [the effects of Celeste](https://www.nintendolife.com/features/the-secrets-of-sounds-and-the-joy-of-door-noises-an-interview-with-celestes-audio-designer), [the music of Mario](https://www.nintendo.com/en-gb/Iwata-Asks/Iwata-Asks-Super-Mario-All-Stars/Vol-1-Super-Mario-History-Soundtrack-CD/2-Listening-Over-and-Over/2-Listening-Over-and-Over-219867.html) and [how loud](https://gameaudiopodcast.com/ASWG-R001.pdf), by Sony; the other tempos, from [Hooktheory](https://www.hooktheory.com/theorytab). *Minecraft* is from [its wiki](https://minecraft.wiki/w/Music). When to take each one, the chords and the seconds are ours.
