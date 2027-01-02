# Making games with an AI agent

The engine has an [MCP](https://modelcontextprotocol.io) server. With it, an agent such as Claude can start a game, write it, build it, play it, look at it and listen to it, and call you when it wants your opinion. You direct; it does.

## Setting it up

It only needs [what the engine needs](guide.md#what-it-needs), with Python 3.10 or later.

**Claude Code.** This brings the server and the skills:

```
/plugin install cindie --marketplace DavidFB-creator/cindie-engine
```

The folder of a plugin changes with each version, so to build games the engine has to be beside them too, in a folder called `cindie-engine`. The agent will ask you before downloading it.

**Any other agent that speaks MCP.** Download [the engine](../README.md#start), and tell your agent where the server is:

```json
{
  "mcpServers": {
    "cindie": { "command": "python", "args": ["/path/to/cindie-engine/tools/mcp.py"] }
  }
}
```

On Linux, the command can be `python3`. The skills come through the server too, with `read_docs`, so nothing else is needed. If your agent has its own folder of skills, such as `~/.agents/skills`, you can also copy there the ones in [`skills/`](../skills).

Then ask for a game: *"Make a game in ../moon where a ghost jumps between planets. Play it yourself until it is fun, and then show it to me."*

## What an agent can do

| Tool | What it does |
|---|---|
| `new_game` | makes a game that is ready to be built, without a style yet, and with a `PLAN.md` to fill in |
| `read_docs` | gives the guide, the rules, any header, or looks for a word in all of them |
| `build` | builds it, and says what is wrong with its file and its line. The first time takes minutes, so it says how it goes instead of making the agent wait |
| `start` | opens it: without a window for the agent, or with one if you want to play or to watch |
| `play` | presses, moves, waits, goes on until something happens, and says what is on the screen |
| `change` | puts anybody anywhere: changes any value that the game shows |
| `listen` | says what has been heard, and gives the sound |
| `measure` | says how many milliseconds each picture takes at this moment, apart: thinking and drawing |
| `save_test` | turns what has just been played into a test |
| `package` | leaves the game ready to be given to anybody, and opens it in a clean folder to see that it works. Uploading it is not its business |
| `run_tests` | plays all the tests again, and says what is not as it was |
| `stop` | closes it |

**It sees without looking.** Each answer has the buttons and the texts of the screen, with their places, and the values of the game. The picture is there too, for what words cannot say; and with `film`, several of them along the way, to see how something moves.

**It is told what is wrong with what it sees.** With each picture comes a list of what nobody would be able to read: texts that are cut, one over another, with something across them, or with the colour of what is behind. The engine knows where each text is, so nothing is guessed. A screen without mistakes says nothing.

**It is told when somebody goes the wrong way.** If right is held and the hero goes left, or moves with nothing held, `play` says so. A small model lost its own game for an hour because of that, and blamed the enemies.

**It cannot say that it works without having played it.** Each `play` has a number, kept in `tests/played.jsonl` with what was done and what was seen. In `PLAN.md`, what is marked as done needs one of those numbers, and it is looked for. What cannot be seen from there, such as whether it is fun, has its own mark.

What that proves, and what it does not:

- Each line has all that was done since the one before, also with `change`, and which one that was. Following them, the same can be played again. It says if one got there by playing, or if something was put in its place (`prepared`).
- It is of the program that was really open: if the code has changed and has not been built, it is said. If it was built by somebody else and there is no way to know from which code, that is said too. When the code or a file of `assets` changes, what was seen before is of the game of before, and `build` says what has to be played again.
- A number does not prove a sentence. Only what is written as a value, such as `r17: lives = 0`, is compared with what there was. The rest is the word of whoever wrote it, and a person has to look.
- With a window, somebody is playing with their hands: it is written down as `by a person`, and it cannot be played again.

**It learns from the examples without copying them.** `read_docs` gives how each one works without its colours and its drawings, and `build` says if the game still looks like one of them, if its colours are not those of its plan, or if the same code is written twice.

**What it draws is seen at once.** A game that is opened with `start` reads its files from its folder of assets: after changing a drawing, a text, a sound or a map, it is enough with going on playing. Only the code needs `build`.

**Its mistakes come with the answer.** If it calls something that does not exist, `build` says what the engine has instead, how it is called and in which header. So nothing has to be known by heart, and small models get there too.

**Time stands still while it thinks.** A game without a window only goes on when it is told to, always in the same steps, with the same chance, the same clock for the saved games and the same music, so what has been played once can be played again exactly in the same computer. `until` looks at each step, and if it gives up, what has gone by is written down too.

```json
{ "do": ["press Play", "hold 1 0", "until hero.x > 900 10", "hold 0 0", "ok", "wait 0.5"], "film": 4 }
```

## With a window, or without one

The agent plays without opening anything, so you can go on using your computer. So do the tests, `measure`, and measuring with `--bench`. A window only comes out if you ask for it, in your own words:

| If you say… | The agent… |
|---|---|
| nothing | plays on its own, and shows you pictures |
| *"I want to try it"* | opens a window, tells you the keys, and lets you play. It can see what is on the screen, and it does not take the game away from you: to open another one, it has to ask you first |
| *"Let me watch you play"* | opens a window and plays in it, at its real speed |
| *"Close it"*, *"without windows"* | closes it and goes on without one. You can also close the window yourself: the agent is told |

## Skills

Tools say what can be done. Skills say how to do it well. They are texts that an agent reads when it gets to that part of the work, and some have scripts:

| Skill | For | Script |
|---|---|---|
| [`make-game`](../skills/make-game/SKILL.md) | going from an idea to a whole game | |
| [`plan-game`](../skills/plan-game/SKILL.md) | choosing an idea, trying its biggest doubt, and a plan of one page | `check_plan.py` says what is missing in the plan, and how much of it has been seen by playing |
| [`genres`](../skills/genres/SKILL.md) | 36 kinds of games: the loop, what the best ones do, the first numbers, how they grow, their usual mistakes, and how to check them | |
| [`art-direction`](../skills/art-direction/SKILL.md) | choosing a look that is only of that game: 36 styles, each one with its rules, its colours and how to draw it | |
| [`game-ui`](../skills/game-ui/SKILL.md) | menus that are remembered, points, options, which transition to choose, and any screen | |
| [`pixel-art`](../skills/pixel-art/SKILL.md) | drawings, animations and tiles, written as code | `pixels.py` draws them |
| [`animation`](../skills/animation/SKILL.md) | how each thing moves, how long each pose lasts, and what moves with code | |
| [`level-design`](../skills/level-design/SKILL.md) | maps, which shape to give to a level, where to hide things, and how hard they are | `check_map.py` says if a map can be finished, and where somebody would be stuck |
| [`random-levels`](../skills/random-levels/SKILL.md) | worlds and levels by chance | |
| [`enemies`](../skills/enemies/SKILL.md) | enemies, bosses and kinds of fights: what each one asks, how it warns, how many attack at once, and when it is quiet | |
| [`camera`](../skills/camera/SKILL.md) | that what is needed is seen, and nobody gets dizzy | |
| [`tutorial-and-difficulty`](../skills/tutorial-and-difficulty/SKILL.md) | the first minute, hints, how hard it is, what is forgiven in secret, and help | |
| [`game-feel`](../skills/game-feel/SKILL.md) | making it nice to touch | |
| [`controls`](../skills/controls/SKILL.md) | what each key and each button does in each kind of game, fingers, several people, and phones as gamepads | |
| [`visual-effects`](../skills/visual-effects/SKILL.md) | blows, smoke, fire, magic and danger that is seen coming, without hiding the game | |
| [`writing`](../skills/writing/SKILL.md) | names, dialogues, errors, and translating them | `check_texts.py` says what is missing in each language |
| [`accessibility`](../skills/accessibility/SKILL.md) | that more people can play | `flashes.py` counts the flashes, and `colors.py` says if the colours can be told apart |
| [`sound`](../skills/sound/SKILL.md) | effects and music | `effects.py` makes effects of an old console |
| [`online`](../skills/online/SKILL.md) | playing with others, and a server of one's own | |
| [`physics`](../skills/physics/SKILL.md) | what falls, piles up, rolls or breaks on its own, and what to do when it goes wrong | |
| [`scenes-3d`](../skills/scenes-3d/SKILL.md) | games in 3D, or with a piece in 3D: the camera, the light, and that it does not look like a test | |
| [`economy`](../skills/economy/SKILL.md) | money, shops, prices, recipes, and what is risked | `economy.py` says in which run each thing is bought, and if money can be made from nothing |
| [`saving`](../skills/saving/SKILL.md) | what is kept, when, and what happens to the saved games when the game changes | |
| [`playtest`](../skills/playtest/SKILL.md) | finding what is wrong, and tests | `bot.py` plays on its own |
| [`clean-code`](../skills/clean-code/SKILL.md) | keeping it easy to change: nothing written twice | `repeats.py` says where the same code is written again, also with other names |
| [`performance`](../skills/performance/SKILL.md) | finding why it is slow, by measuring | |
| [`change-game`](../skills/change-game/SKILL.md) | changing a game that already works, without breaking the rest | `before_after.py` says what has changed between two versions, with pictures |
| [`finish-game`](../skills/finish-game/SKILL.md) | getting to the end: what to cut, and what proves that it is done | `last_look.py` does the last look: other screens, languages, each button, and somebody who presses anything |
| [`releasing`](../skills/releasing/SKILL.md) | the page, the trailer, the dates, and how much could be sold. Publishing is for you | |

A new game has an `AGENTS.md` that says where they are, so any agent that opens its folder finds them.

## What the game shows

A game decides what can be read and changed from outside, with [`run/door.h`](../src/run/door.h):

```c
door_number("hero.x", &hero.x);
door_whole("lives", &lives);
door_flag("night", &night);
door_action("next_level", next_level);
door_note("the boss has been beaten"); // the agent reads it in the next answer
```

It costs nothing, so it can stay in the game. The door is only open when a program starts the game with `--door`, and it speaks through the standard input and output of that program: nothing listens on the network, and whoever plays the game does not have it.

## Without MCP

Any program can use the door: an order in each line, and an answer in JSON in each line.

```
$ game --door hidden
{"ok":true,"open":true,"ready":true}
press Play
{"ok":true,"open":true,"notes":[]}
step 60
{"ok":true,"open":true,"notes":[]}
look
{"ok":true,"open":true,"time":1.000,"buttons":[...],"texts":[...],"values":{...}}
```

The orders are `step N`, `act WHAT` (as in `--keys`), `press BUTTON`, `set NAME VALUE`, `do ACTION`, `look`, `shot FILE.png`, `sound FILE.wav`, `run`, `pause` and `quit`. If one of them cannot be done, the answer has `"ok":false` and `wrong`, which says why.

## What it can and cannot reach

The server runs on your computer with your permissions: it creates folders, runs CMake, and opens the games that it builds. It opens no port and sends nothing anywhere. What the agent reads and writes apart from that depends on the agent, not on this.
