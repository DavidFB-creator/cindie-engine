# Pieces that fall, match or join

**The loop:** put one more, clean a mess that you made yourself, or prepare something big and let it go.
**What it promises:** order out of chaos, with a small explosion each time.

## What the best ones do

- **Chance comes out of a bag** (*Tetris*): the seven pieces are shuffled, and all of them come out before one comes again. *Threes* does the same with twelve.
- **A moment to put it right:** a piece that has landed can still move. So going fast is about deciding, and not about luck.
- **The prize grows much faster than the work** (*Puyo Puyo*): five groups in one chain give 24 times more than one by one. That is why people build.
- **Fewer things to do, more fun** (*Bejeweled*): they tried more movements, people thought too much, and they took them out.
- **Each piece has its own shape**, and not only its colour.
- **Hard, and then light** (*Candy Crush*), and not harder and harder.

## Made with

- A board as an array, in a file that does not draw: `take`, `fall`, `find`. Bots play it a thousand times in a second.
- `Bag` in `rules/chance.h`. `rect_cell()` to know which one is touched.
- `ease()` for falling, `sound_play()` a note higher for each link, and `EFFECT_FLASH`.

## First numbers

| | Start from |
|---|---|
| pieces that fall | 10 x 20 |
| how long a row takes | 1 s in level 1, 0.36 in 5, 0.06 in 10; a level each 10 lines |
| it stays once it lands | after 0.5 s, which starts again if it is moved, 15 times at most |
| holding to a side | again after 0.17 s, and then each 0.03 s |
| three in a row | 8 x 8, with 5 to 7 kinds |
| to change two | 0.2 s |
| a chain, one link after another | 1, 8, 16, 32, 64 times |
| joining, as *2048* | 4 x 4; a 2 nine times in ten, and if not a 4 |

## How it grows

If it has no end, only the speed or the mess grow. By levels: what has to be got, then one thing in the way, alone, and then with the older ones. After a very hard one, a light one.

## What goes wrong nearly always

- **"The long one never comes!":** chance without a bag.
- **Playing well is no use:** a bot that does anything gets the same. Then there is nothing to learn.
- **They fall badly:** it is the mistake of nearly all copies. They go faster and faster, and when they land they squash a bit.
- **It begins already matched, or with nothing to do.** Look at it before showing it.
- **Touches that are lost** while things fall: keep one.
- **It is not known why it exploded:** a short stop for each link, a higher note, and its number.

## The smallest one that is already fun

One board, one thing to do, no levels. **Within five minutes, do they prepare a bigger one on purpose?**

## To check it

- Three bots: one by chance, one that takes the best of now, and one that looks two moves ahead. Their points have to be far apart.
- How many things can be done in each moment, how long a game is, and how many links each fall has.
- By levels: a hundred tries of a bot. At *Candy Crush* it told how many people would pass with an error of 5 in 100.

Look at the half second after landing, in any *Tetris*.

Also: `game-feel`, `sound`.

From: [the rules of Tetris](https://tetris.wiki/Tetris_Guideline), [the points of Puyo Puyo](https://puyonexus.com/wiki/Scoring), [the letters of the authors of Threes](http://asherv.com/threes/threemails/), [the author of Bejeweled](https://www.gamedeveloper.com/design/casual-game-design-popcap-s-jason-kapalka-and-i-bejeweled-twist-i-).
