# Stories and adventures

**The loop:** want to know what comes next, and that it depends on you.

## Made with

- `text_block()` with `letters` for texts that come out little by little, and `input.ok` to see them whole at once.
- `ui_press()` for the answers, `transition_start()` between places, `music_play()` for how it feels.
- The story in a text file of `assets`, not in the code: one line for who speaks, one for what they say, and one for each answer and where it goes.
- `player_file_write()` to save, on its own, after each scene.

## First numbers

| | Start from |
|---|---|
| letters | 40 a second, and `ui_style.size` of 24 at least |
| a line | up to 60 letters, and three lines each time |
| something to decide | every one or two minutes |

They are where to start: change them while you play.

## What goes wrong nearly always

- Texts that cannot be hurried, or read again.
- Decisions that change nothing, and it shows. Better few, and that somebody remembers them later.
- The same music for an hour.
- Two characters that speak the same way: hide the names, and see whether they can be told apart.

## The smallest one that is already fun

A scene, two characters, a decision and two ends.

Also: `game-ui`, `art-direction`, `sound`.
