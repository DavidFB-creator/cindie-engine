# Rhythm

**The loop:** listen, hit, feel that you are playing it.

## Made with

- `music_beat()` is the clock. **Never** count the time on your own: it ends out of step.
- With a score (`.mid`), the notes of the song and those of the game are the same. `music_speed()` for practising.
- `note_play()` so that what is hit sounds in tune.
- `input.now_ms` is the exact moment of a press.

## First numbers

| | Start from |
|---|---|
| perfect, good | 45 ms and 100 ms, before or after |
| a note is seen | 1.5 to 2 beats before |
| speed | 90 to 110 beats a minute for the first song |

They are where to start: change them while you play.

## What goes wrong nearly always

- Without a setting for the delay of the screen and the speakers, on a television nobody can play. Let them hit along ten times, and keep the average.
- What moves with the music moves a bit late: use the beat, and not `dt`.
- Failing makes a noise that hides the song. Let the instrument go silent instead: `music_part()`.

## The smallest one that is already fun

A song of 30 seconds, one button, and a circle that closes on the beat.

Also: `sound`.
