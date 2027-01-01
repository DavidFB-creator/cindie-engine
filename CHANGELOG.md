# Changelog

## Next

- An MCP server, `tools/mcp.py`, with which an AI agent makes, plays, looks at, listens to and tests games. See `docs/agents.md`.
- Playing with others: the `online` module, with a player who is the host; by address, local network, code, list of rooms or quick match. `meet`, a server for whoever wants one: the engine brings none in use. What the players say goes encrypted. A new example, `tag`, and a new skill, `online`.
- A new skill, `plan-game`: choosing an idea, trying its biggest doubt with a toy, and a plan of one page that is checked by playing. `new_game` leaves it in each game, and `build` says what is missing.
- A new example, `menus`: six first screens that are not a list of boxes, and a page about them in `game-ui`.
- `--live assets`: what is saved is seen with the game open. Drawings, texts, sounds and songs change on their own, and the rest is told in `Game.on_change`.
- Controls that the player can change: `base/controls.h`. The game says what can be done, and `ui_options()` has the screen to choose the key and the button of each thing, and to press once what others hold. `{jump}` in a text draws the one it has now.
- `input_rumble()`: gamepads shake, as much as the player wants.
- What is under something else, with `ui_block()`, is not moved with the arrows any more, and agents are not told that it cannot be read.
- Things that were wrong, each with its test now:
  - an image could not be let go in the middle of a picture without closing the game;
  - small circles far from the corner of a big screen had spikes;
  - when a score repeated, its first notes were not heard, and those that were held were lost in a pause;
  - a recording with only one side was only heard on the left;
  - the file of an instrument with nonsense could close the game, or leave it silent;
  - on Windows, a folder with letters such as é was not found by `--shot` nor `--live`, and agents could not play;
  - a text that was only in one language stayed on the screen after going to another one;
  - very big scores stopped one short of their number.
  - online, a message that had to arrive could be lost without a word if somebody was stuck: now they are cut, and they know;
  - somebody who only pretended to come could keep a room full: now they have to prove where they are;
  - `meet` stopped answering while it was flooded, and passed on addresses that could be of anybody;
  - on the phones, a new sentence took the stick out of the hand, two tabs threw each other out, a late tap counted for the next question, and a name with broken letters disconnected all of them.
- Eight new skills: `enemies`, `camera`, `generation`, `teaching`, `accessibility`, `animation`, `writing` and `releasing`, with where each thing comes from. Three scripts: one counts the flashes of a game, another says if its colours can be told apart, and another looks at its languages. Seven of those that there were have been gone over with what has been published.
- A new example, `siesta`: a whole tower defense, in a village that makes noise while grandpa sleeps. It is played as a cartoon, and its first screen is a mural of tiles. Its rules are apart, and some bots play them to see if it is fair.
- `layer_keep()`: what does not change is drawn once, and kept. In `siesta`, from 121 to 347 pictures a second.
- `tap`, for agents: a short press, of `ok` or of a control. Small models left `ok` held without noticing.
- In pixel art, all the pixels are equally wide at any size. Before, at 1080 lines and 3 units, some were 4 wide and others 5.
- `TileBody.slips`: a head that only hits a corner goes round it.
- Two seeds that are near, such as 1 and 2, have nothing to do with each other. Before, two lists made with them went in pairs. So the same seed now gives something else than before.
- In `caves`, looking ahead is seen also when running: what a soft camera stays behind is counted.
- `check_map.py` also says from where the goal cannot be reached any more, and `check_plan.py` asks for what nearly always fails: pausing and closing.
- Lights: `draw/lights.h`, with soft shadows of the map and of whatever is said, torches and dust in the air. It goes over what is drawn, without preparing it. What is seen from a place is in `rules/sight.h`. A new example, `museum`.
- Effects of each game: a file, written once for Direct3D and Vulkan, with `EFFECTS` in `engine_game()`.
- `ImageStyle.multiply`, to darken as a coloured glass.
- Sounds have a place: `sound_play_at()` and `sound_ears()`. `sound_stay()` is for those that last, such as an engine, and joins any recording with itself. And there is an option to hear the same with both ears.
- Saved games: `base/save.h`. A list says what is kept; there are several places, each one with its copy, and a broken file is noticed. `ui_saves()` is the screen to choose one.
- On Windows, if nothing can be written next to the program, the settings and the saved games go in the folder of the player.
- `tools/package.py` leaves a game ready to be given: only what is needed, with its notices, and opened in a clean folder to see that it works. With `--github`, for both systems each time that a version is tagged.
- The programs of Windows say their name and their version in their properties.
- Any language: a game has those of its files in `assets/lang`, of 35 that are known. The screens of the engine speak seventeen. Letters that the typefaces of the game do not have come from the computer, and Chinese and Japanese are cut in lines as they have to be. `language_next()`, to go from one to the next.
- Somebody who is put out of a room online is told for some seconds: with a bad connection, they could think that it had been cut.
- Arabic, Hebrew, Hindi, Thai and others: letters that join, pile up or go from right to left, with numbers and names in the middle, in any text. They are put in their place by HarfBuzz, which makes each game half a megabyte bigger.
- On a Mac, with Metal. Its shaders come from the same files as the others, and all the tests also run there. A game is packaged as an `.app`, for those of Apple and those of Intel.
- The kinds of games are now 35, and each one says what the best ones do, its first numbers, how it grows and how to check it, with where each thing comes from. Among the new ones: metroidvania, hordes, fighting, stealth, tactics, role playing, farms, factories, horror and detectives.
- The kinds of games are also found by the names that people give them, such as *tower defense* or *tycoon*.
- A bot can play with the mistakes of a person, `Person` in the skill `playtest`, and so say how hard each place is.
- A skill for the money of a game, `economy`: what gives it, what takes it, shops and recipes. Its script plays with the prices, and finds who gets stuck and what makes money from nothing.
- 3D: the `space` module, only for the games that ask for it. Shapes, hills and models in `.obj`, a sun with shadows, lamps and fog, in an image over which everything else is drawn as always. A new example, `bay`, and the skill `space`.
- Physics: the `physics` module, with Box2D 3.2, only for the games that ask for it. Things that fall, roll, hang and break, vehicles, and carrying things with the mouse. The same steps end the same in all systems. A new example, `moving`, and a new skill, `physics`.
- With each picture, agents are also told if a text says a key by its name instead of drawing it.
- `grab=X=Y`, for tests and agents: the mouse is held until `let_go`.
- On Android: `package.py --android` leaves an `.apk` with the tools of Android Studio, without Gradle, and `--phone` opens it in the one that is plugged in. On a phone the game starts lying down, fills the screen, and draws fingers.
- Fingers play without asking for it: a stick on the left and a button on the right if the game asks for `input_move()`, and all the screen if there is only one thing to do. `touch_plays` is not yes or no any more: see `Touch`.
- On iPhone and iPad: `package.py --iphone` leaves an `.ipa` on a Mac with Xcode, for you to sign it with your account of Apple.
- Phones as gamepads: the `phones` module, only for the games that ask for it. They point their camera at a code, the game itself gives the page, and nothing is installed. A new example, `floe`.
- With each picture, agents are told which texts are cut, half covered, are one over another or cannot be read: `tools/review.py`.
- `ui_field()`, to write in a menu, and `--another yes`, to open the same game twice.
- `draw/prompts.h`: the buttons, drawn, and not written. Those of the keyboard, Xbox, PlayStation, Nintendo, any other gamepad or a touch screen, by what was used last. The sticks say which one they are, and move as they have to be moved.
- `input_look()`: the right stick, for aiming.
- The same steps are now heard exactly the same: how loud an effect is that is repeated depended on how fast the computer was.
- A button that has not come in yet cannot be selected with the arrows. Before, it could.
- Texts can be as long as they want, and `\n` ends a line. Before, they were cut at 160 bytes without a word.
- Interfaces: `draw/widgets.h`, with a style that each game chooses, and a whole screen of options.
- Movement: `draw/motion.h`, with curves, and things that come in and go out; and `draw/transition.h`, from one screen to another.
- Any screen: `base/layout.h`, screens higher than wide, and the parts that cannot be used.
- `text_block()`, for texts of several lines; `rules/paths.h`, for finding the way; and `tiles_sees()`.
- New games start from `blank`, without a style, and choose between smooth letters and pixels.
- New examples: `cards`, `neon` and `interface`.
- `input_move()`, for moving with anything, also a gamepad: before, the examples only heard the keyboard. `input.ok_down`, for jumps that are shorter if they are let go.
- When something does not exist, building says what does; and it does not make an agent wait.
- Skills for AI agents: `make-game`, `pixel-art`, `level-design`, `game-feel`, `sound` and `playtest`, and a plugin for Claude Code that brings them with the server.
- Worlds: maps made of tiles that are written as a text, bodies that do not go through them, a camera, animations and particles.
- A new example, `caves`: a game of platforms.
- A look of its own, in pixel art: logo, typefaces, colours, buttons and examples. `art/` draws all of it.
- A new example, `ghost`: a small but whole game.
- `draw_pixel_rect()`, `ui_pixel_button()`, `chance_yes()`, and an icon for the window and the program.
- `run/door.h`: what a game lets others read and change while it is open.

## 0.1.0

The first version.

- Shapes, text, images, layers, ten effects for images and eight for the screen.
- Effects in WAV, songs in Ogg Vorbis, and MIDI scores played with SFZ instruments.
- Buttons for mouse, keyboard, gamepad and touch; settings, languages and files closed in one.
- Windows, with Direct3D 12 and Vulkan, and Linux, with Vulkan.
- Three examples, a guide, and a tool to start a new game.
