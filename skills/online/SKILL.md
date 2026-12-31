---
name: online
description: Makes games of C-Indie Engine that are played with others over the network - a player who is the host, joining by address, by local network, by code, by a list of open rooms or by quick match, keeping everybody in step, and setting up a server of your own. Use it when a game is for playing online, on a local network or against somebody on another computer, or when somebody asks for a server for it.
license: MIT
---

# Play with others

One of the players is **the host**: their computer has the game that counts, and the others connect to it. It works without any server. `examples/tag` is a whole game made like this, in one file: read it for how its players talk to each other, and not for how it looks. Yours has another place, other shapes and other rules.

Everything is in `modules/online/online.h`. A game asks for it in its `CMakeLists.txt`:

```cmake
engine_game(game ASSETS assets SOURCES ${SRC} MODULES online)
```

## First, choose who decides

| Your game | How | Read |
|---|---|---|
| by turns: cards, board, chess | each one sends what they do, for sure, to the host; the host looks whether it can be done, does it, and sends how everything is now | below |
| each one moves their own, and little depends on a hundredth of a second: tag, racing, building together, cooperative | each one sends where they are, not for sure; `smooth.h` draws the others; the host decides all that is shared | `examples/tag` |
| a fight, a platform or a strategy game of two to four, where all has to be the same for all | only what is pressed is sent, with `together.h` | `references/together.md` |

If you doubt, the second one. It is the easiest, and forgives the most.

## The six rules

1. **The host decides what is shared:** points, who has won, what comes out, the time. If two computers decide the same thing, one day they will not agree.
2. **For sure, or not:** what happens once (a card, a goal, a chat) is sent with `sure` true. What is sent again in a moment (where somebody is) goes with false, some 20 times a second and not in every picture. What is not sure has at most 990 bytes: send where things are in few numbers, and not the whole game. What hardly changes, such as the walls, goes for sure and only when it changes.
3. **Do not believe what arrives.** It comes from somebody else's computer. Look at its size, its kind, that numbers are within what is possible and that whoever sends it can do that. `from` is true: it cannot be faked.
4. **Something that comes late does not go back in time.** Give a number to what is sent without being sure and also for sure, and do not listen to an older one.
5. **Anybody can leave at any moment,** also whoever has the ball. Go through `online_player()` in every picture; do not keep a list of your own.
6. **Whoever comes in late needs to know everything.** The host sends how all is now every so often, not only what changes.

## The code that there always is

```c
#include "online/online.h"

static Online *online;

static void start(void) {
    online = online_new(&(OnlineSetup){.game = "dev.example.mygame", .version = "0.1.0", .name = "Ana", .most = 4, .only_here = game_testing});
}

static void frame(void) {
    if (online) { // NULL if the computer has no network: the game still has to open
        online_update(online, input.dt);
        Move move;
        for (int from, size; (size = online_receive(online, &from, &move, sizeof move)) > 0;) {
            if (size == sizeof move && move.kind == A_MOVE) { ... }
        }
    }
    ...
}
```

- A message is a `struct` with only numbers, whose first one says which kind it is. Never a pointer, and never a `bool` or an `enum` that comes from outside without looking at it.
- `version` changes each time that the messages do. Two versions that do not understand each other are told so, instead of breaking.
- With `only_here`, tests do not open anything to the rest of the network.

## Ways to get in

| Way | With | Server |
|---|---|---|
| open a room | `online_host()` | no |
| the same house | `online_look()`, `online_rooms()`, `online_join_room()`: they are found on their own | no |
| an address | `online_join()`; the host reads theirs with `online_address()` | no, but from another house the router of the host has to let them in |
| a code for friends | `online_code()`, `online_join_code()` | yes |
| a list of open rooms | the same `online_rooms()` | yes |
| quick match | `online_quick()`; if there is no room, open one | yes |

**The engine brings no server, and never points to one.** The whole of it is optional: a small program that you, or whoever the game is of, puts where they want. Ask the person before buying, opening or installing anything, and never write somebody's address in a game on your own. How to do it: `references/server.md`.

## The screens that are needed

- One to get in, with what there is: do not show codes nor quick match without a server. A `ui_field()` for the name and for the code or the address. Leave the name empty the first time, and use "Player" only when it is still empty: what comes already written has to be erased letter by letter.
- "Going in…", with a way back. It can take ten seconds.
- In the room, before starting: who is there, and how the others can come in, in large letters.
- Why it could not be, in words: `online_why()` has eight reasons. "Error" is not one.
- If the host leaves, it is over for all. Say it, and take them back to the first screen.

What they say to each other is encrypted on its own, and there is nothing to do for that. But it is not known who is who: do not ask for passwords, real names or money in a game.

With strangers, `hides` keeps each one's address from the others; all goes through the server, which is slower. And think about the names that they can write.

## Try it alone

A person: open the game twice with `--another yes`. You: with two players of `bot.py`, from `playtest`. Take small steps in turns, because each game has its own time:

```python
from bot import Player

games = [Player(ENGINE, GAME) for _ in range(2)]

def go_on(steps):
    for _ in range(steps):
        now = [game.play("step 1") for game in games]
    return now

games[0].play("press Open a room")
now = go_on(90)
```

Then make it worse: `.loses = .2f` in `OnlineSetup` loses a fifth of everything. If it is still nice to play, it is well made.

- [ ] One leaves in the middle, in the worst moment, and the game goes on.
- [ ] The host leaves, and nobody stays looking at a still picture.
- [ ] One comes in with the game half played, and sees the same as the rest.
- [ ] With 20 % lost it can still be played.
- [ ] You say what you have not been able to check: two houses with their routers, for example.
