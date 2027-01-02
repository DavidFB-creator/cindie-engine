# Changelog

## Next

### For AI agents

- An agent only opens a window if you want to play or to watch, and it does not take it away while you are in it. If you close it, it is told. See [with a window, or without one](docs/agents.md#with-a-window-or-without-one).
- What cannot be done is always said: a value that is not a number, something that nobody can do, more than fits in a single picture. Orders are not lost if many arrive at once, and something drawn in a place that is no number is said, instead of leaving the agent without an answer.
- What is written in the log while a game opens reaches the agent, such as an image that is missing. With `--live`, that image is seen as soon as it is put right.
- An MCP server, `tools/mcp.py`, with which an AI agent makes, plays, looks at, listens to and tests games. See `docs/agents.md`.
- `--live assets`: what is saved is seen with the game open. Drawings, texts, sounds and songs change on their own, and the rest is told in `Game.on_change`.
- `play` says if somebody goes to the other side from the one that is held, or moves on its own. A game was lost for it for an hour without the agent noticing.
- What is marked in `PLAN.md` has to have been played: `play` gives a number, and it is looked for. What cannot be seen from here is marked `[?]`.
- Agents read how the examples work without their colours and their drawings, and `build` tells them if a game looks like an example, if its colours are not those of its plan, or if they are the ones that come out on their own.
- `repeats.py`, in the skill `clean-code`: where the same code is written again, also with other names and other numbers. `build` tells agents, while it is cheap to change.
- The plan of a game also asks about its code: what there are several of, and what all of them share.
- `measure`: how long each picture takes at any moment of a game, and how much of it is thinking and how much drawing. Before, only the first screen could be measured.
- `play` can change the language and the options: `language es`, `setting calm 1`.
- What is written down of what is played is of the program that was really open. Before, if the code was changed and not built, it was said to be of the new one; a file of `assets` that changed was not noticed; and what was changed with `change` was left out. What was seen in the game of before is told apart, and a value, such as `r17: lives = 0`, is looked for.
- `until` looks at each step, also at the last one, and if it gives up, what has gone by is written down, so that its test can be played again. Tests of before are still played as they were.
- `start` without `debug` never opens the one for a debugger, nor the one that was packaged; and a size that cannot be is said.
- A picture that could not be written is not said to be there any more.
- Two buttons that say the same are both seen, and long texts are not cut in the middle of a letter. They can be pressed by all of their text, or by their number.
- Who plays in a window that an agent has opened can use the keys and the gamepad.
- `tap`, for agents: a short press, of `ok` or of a control. Small models left `ok` held without noticing.
- With each picture, agents are also told if a text says a key by its name instead of drawing it.
- `grab=X=Y`, for tests and agents: the mouse is held until `let_go`.
- With each picture, agents are told which texts are cut, half covered, are one over another or cannot be read: `tools/review.py`.
- When something does not exist, building says what does; and it does not make an agent wait.
- `run/door.h`: what a game lets others read and change while it is open.

### Skills

- A new skill, `plan-game`: choosing an idea, trying its biggest doubt with a toy, and a plan of one page that is checked by playing. `new_game` leaves it in each game, and `build` says what is missing.
- Six new skills: `finish-game`, with a script that does the last look at a game; `change-game`, with another one that compares a game before and after a change; `visual-effects`, `performance`, `saving` and `controls`.
- Shelves of kinds of things, with who does them, when to take each one and when not: screens and ways of showing the life and the points, letters, characters, maps and places, what gets better and what is won, ways of telling, of choosing and of ending, music and sets of sounds, cameras, kinds of difficulty, and all that one button can do.
- Eight new skills: `enemies`, `camera`, `random-levels`, `tutorial-and-difficulty`, `accessibility`, `animation`, `writing` and `releasing`, with where each thing comes from. Three scripts: one counts the flashes of a game, another says if its colours can be told apart, and another looks at its languages. Seven of those that there were have been gone over with what has been published.
- Games with a calendar, friends and a dungeon, which kind of battle by turns to choose, with its numbers, and how to make screens with character.
- 36 drawing styles in the skill `art-direction`, each one with its page: its rules in numbers, where its colours can come from, its letters, how it moves, how to draw it with code and what gives it away. A new example, `styles`, draws the same street in nineteen of them.
- What a hundred big games and a hundred small ones do, cut down to what one person can make: kinds of fights and bosses, shapes for a level, what is forgiven in secret, the pieces of a role playing game, fair play between people, and ideas for a week.
- How each thing moves, with times read in the code of games, and which transition to choose, in the skills `animation` and `game-ui`.
- Shorter descriptions of the skills, that also say what each one is not for. `space`, `generation` and `teaching` are now called `scenes-3d`, `random-levels` and `tutorial-and-difficulty`, which are understood without opening them.
- `check_map.py` also says from where the goal cannot be reached any more, and `check_plan.py` asks for what nearly always fails: pausing and closing.
- The kinds of games are now 36, and each one says what the best ones do, its first numbers, how it grows and how to check it, with where each thing comes from. Among the new ones: metroidvania, hordes, fighting, stealth, tactics, role playing, farms, factories, horror and detectives.
- The kinds of games are also found by the names that people give them, such as *tower defense* or *tycoon*.
- A bot can play with the mistakes of a person, `Person` in the skill `playtest`, and so say how hard each place is.
- A skill for the money of a game, `economy`: what gives it, what takes it, shops and recipes. Its script plays with the prices, and finds who gets stuck and what makes money from nothing.
- Skills for AI agents: `make-game`, `pixel-art`, `level-design`, `game-feel`, `sound` and `playtest`, and a plugin for Claude Code that brings them with the server.

### Examples

- A new example, `sparks`: twenty effects on the same yard, from a hit to rain, with how long each part lasts.
- A new example, `menus`: six first screens that are not a list of boxes, and a page about them in `game-ui`.
- A new example, `siesta`: a whole tower defense, in a village that makes noise while grandpa sleeps. It is played as a cartoon, and its first screen is a mural of tiles. Its rules are apart, and some bots play them to see if it is fair.
- In `caves`, looking ahead is seen also when running: what a soft camera stays behind is counted.
- New games start from `blank`, without a style, and choose between smooth letters and pixels.
- New examples: `cards`, `neon` and `interface`.
- A new example, `caves`: a game of platforms.
- A new example, `ghost`: a small but whole game.

### Drawing

- `Animation.lasts`: each drawing is seen for its own time, so that a blow is quick and its end is held.
- `particles_draw_above()`: some particles go over everybody, and the rest under.
- `clip_begin()` also works in a mirror, or upside down.
- `layer_keep()`: what does not change is drawn once, and kept. In `siesta`, from 121 to 347 pictures a second.
- In pixel art, all the pixels are equally wide at any size. Before, at 1080 lines and 3 units, some were 4 wide and others 5. Without a graphics card, those with a glow or an outline are not slower because of it any more.
- Lights: `draw/lights.h`, with soft shadows of the map and of whatever is said, torches and dust in the air. It goes over what is drawn, without preparing it. What is seen from a place is in `rules/sight.h`. A new example, `museum`.
- Effects of each game: a file, written once for Direct3D and Vulkan, with `EFFECTS` in `engine_game()`.
- `ImageStyle.multiply`, to darken as a coloured glass.
- Texts can be as long as they want, and `\n` ends a line. Before, they were cut at 160 bytes without a word.
- `text_block()`, for texts of several lines; `rules/paths.h`, for finding the way; and `tiles_sees()`.
- A look of its own, in pixel art: logo, typefaces, colours, buttons and examples. `art/` draws all of it.
- `draw_pixel_rect()`, `ui_pixel_button()`, `chance_yes()`, and an icon for the window and the program.

### Screens and movement

- What is under something else, with `ui_block()`, is not moved with the arrows any more, and agents are not told that it cannot be read.
- Transitions take tones of the colour of the game, last what `transition_style` says, and can open where whoever plays is now. Before, some had always the same pink and yellow.
- Saving never risks the last good game: it is written apart, it is waited for until it is on the disk, and the one of before is only moved. Before, with the disk full or a file that somebody else had open, both could be lost. The options are kept in the same way.
- Opening a game on Windows does not take away a file called `can_write.tmp` any more.
- In the screen of the saved games, changing page, or saving, while it asks if one is to be erased, forgets the question. It could erase another one.
- What a saved game says of itself is not cut in the middle of a letter.
- Erasing a saved game with the keys does not choose it as well. And if it cannot be taken away whole, it stays, instead of giving back an older one.
- A number that is not one, in a list that is saved, does not take away those that come after it.
- A file of texts with the mark that some editors put at its beginning does not lose its first text.
- A word of 507 letters, or one bigger than the screen, neither reads what is not its own nor stops the game. A text with more than 1024 letters from right to left is drawn, though not in order.
- `transform_pop()`, `layer_end()` or `come_end()` that are missing, or too many, are said in the log, and nothing breaks.
- A screen that is closed while something of it is held, written or changed does not go on with it when it is opened again. In `siesta`, closing the options from the controls opened them there the next time.
- The button that is selected is read as well as the others: its light took contrast from some colours.
- Long texts with buttons are drawn whole, and the buttons that only some gamepads have are said by their name.
- A click on a slider that is over in the same picture also moves it.
- Saved games: `base/save.h`. A list says what is kept; there are several places, each one with its copy, and a broken file is noticed. `ui_saves()` is the screen to choose one.
- `ui_field()`, to write in a menu, and `--another yes`, to open the same game twice.
- A button that has not come in yet cannot be selected with the arrows. Before, it could.
- Interfaces: `draw/widgets.h`, with a style that each game chooses, and a whole screen of options.
- Movement: `draw/motion.h`, with curves, and things that come in and go out; and `draw/transition.h`, from one screen to another.
- Any screen: `base/layout.h`, screens higher than wide, and the parts that cannot be used.

### Playing

- Sticks go little by little from nothing: before, the slowest walk was already a fifth of all the speed. And an old one that does not reach its edge also gets to all of it.
- Each gamepad is apart: a trigger that was pulled when it was unplugged left the next one without its first press, and with two of them, letting go of one let go of both.
- A button that has been given to something, and that is also the one for going back, does not go back either when it is pressed and let go at once.
- Choosing to press once what is held does not leave anything on.
- Controls that the player can change: `base/controls.h`. The game says what can be done, and `ui_options()` has the screen to choose the key and the button of each thing, and to press once what others hold. `{jump}` in a text draws the one it has now.
- `input_rumble()`: gamepads shake, as much as the player wants.
- Fingers play without asking for it: a stick on the left and a button on the right if the game asks for `input_move()`, and all the screen if there is only one thing to do. `touch_plays` is not yes or no any more: see `Touch`.
- Two quick taps are two, though the second begins in the same picture in which the first ends; a quick tap on the side of the stick is also the main control; and on a screen with `curve`, a finger touches what is seen under it.
- Going back to the first controls with a button held does not leave it held for ever.
- A stick that is held gives as many steps in a menu at any number of pictures a second, and a letter that is taken away at once is the one just written.
- A phone that comes back holds nothing of before: a button that was pressed when its line was lost stayed so. Only what is on its screen can be touched, whatever a page says; and if the game stops for a moment, nothing of what they say is lost.
- Phones as gamepads: the `phones` module, only for the games that ask for it. They point their camera at a code, the game itself gives the page, and nothing is installed. A new example, `floe`.
- `draw/prompts.h`: the buttons, drawn, and not written. Those of the keyboard, Xbox, PlayStation, Nintendo, any other gamepad or a touch screen, by what was used last. The sticks say which one they are, and move as they have to be moved.
- `input_look()`: the right stick, for aiming.
- `input_move()`, for moving with anything, also a gamepad: before, the examples only heard the keyboard. `input.ok_down`, for jumps that are shorter if they are let go.

### Sound

- A number that is not one, such as the volume of 0 / 0, is not listened to. Before, a single one left the game without sound until it was closed.
- In an instrument, `loop_mode` is obeyed wherever it is written; a note that lasts less than nothing ends; and a drum rings to its end though the score begins again.
- A small recording that says that it has one moment a second is not read: it asked for 2 GB.
- Sounds have a place: `sound_play_at()` and `sound_ears()`. `sound_stay()` is for those that last, such as an engine, and joins any recording with itself. And there is an option to hear the same with both ears.
- In a test the music is always a clock: what goes with it is seen the same whether the sound is asked for or not, and also after two minutes. `--sound` with `--at 2` saves two seconds, and not some more.
- The volumes are changed without the one who mixes finding them half changed.
- The same steps are now heard exactly the same: how loud an effect is that is repeated depended on how fast the computer was.

### Worlds

- `tiles_sees()`: if one sees the other, the other sees the first one, also through a corner; and a wall is there however far one looks from.
- `tiles_touch()` gives the column without the row, or the other way round.
- `tiles_touch()` ends at once in an empty map, and with something enormous: a map that could not be read stopped the game for ever. Who leans on a wall is on it in every picture, also at 500 a second. And a letter that is not of the usual ones is not taken for one that is.
- From right on any side of a wall, what is out of it is seen: on two of them it was the other way round. Lights with shadows have room for all the walls of any map.
- `tiles_copy()`, to begin again with a map as it was. And `tile_map_load()` leaves the one that there was if the new one cannot be read: in `caves`, saving the map lost the game for a moment.
- `TileBody.slips`: a head that only hits a corner goes round it.
- Two seeds that are near, such as 1 and 2, have nothing to do with each other. Before, two lists made with them went in pairs. So the same seed now gives something else than before.
- 3D: the `space` module, only for the games that ask for it. Shapes, hills and models in `.obj`, a sun with shadows, lamps and fog, in an image over which everything else is drawn as always. A new example, `bay`, and the skill `scenes-3d`. What nobody is going to see is not drawn: without a graphics card, going on 150 steps in `bay` took 35 seconds, and now a quarter of one.
- In the physics: `physics_pull()` does the same at any number of pictures a second, and not eight times more at 500 than at 60; one sees through ghosts, as it was said; what rests on something that is moved away falls; a blast pushes the nearest piece; and maps with thousands of corners, things with many pieces and floors with many boxes are whole.
- In 3D: faces with any number of sides, corners without their last number, and raised shapes that are closed or have a hole.
- Physics: the `physics` module, with Box2D 3.2, only for the games that ask for it. Things that fall, roll, hang and break, vehicles, and carrying things with the mouse. The same steps end the same in all systems. A new example, `moving`, and a new skill, `physics`.
- Worlds: maps made of tiles that are written as a text, bodies that do not go through them, a camera, animations and particles.

### Online

- Playing with others: the `online` module, with a player who is the host; by address, local network, code, list of rooms or quick match. `meet`, a server for whoever wants one: the engine brings none in use. What the players say goes encrypted. A new example, `tag`, and a new skill, `online`.
- What is said just before leaving a room arrives. Who is cut is told that it was for not keeping up, and who loses their place to somebody quicker, that it is full, and not after ten seconds of silence. What is said to all is not said to have failed because one of them does not keep up.
- Who is seen moving smoothly does not stay still for ever if the clock of their computer begins again.
- Somebody who is put out of a room online is told for some seconds: with a bad connection, they could think that it had been cut.

### Languages

- While a game is being made, a file of texts that is badly saved leaves the ones that there were.
- Any language: a game has those of its files in `assets/lang`, of 35 that are known. The screens of the engine speak seventeen. Letters that the typefaces of the game do not have come from the computer, and Chinese and Japanese are cut in lines as they have to be. `language_next()`, to go from one to the next.
- Arabic, Hebrew, Hindi, Thai and others: letters that join, pile up or go from right to left, with numbers and names in the middle, in any text. They are put in their place by HarfBuzz, which makes each game half a megabyte bigger.

### Systems, and giving it to people

- On Windows, if nothing can be written next to the program, the settings and the saved games go in the folder of the player.
- What is taken out of `assets/open` is not given any more in the next package.
- `package.py` reads the name of a game in any order, with comments, and of the one that is opened if there are several. For Android, two versions never have the same number: `--code` says another one. `--github` does not touch instructions that somebody has changed, and says which engine it is going to use.
- Asking for the package of Android while the one of Windows is being made does not give that one.
- `tools/package.py` leaves a game ready to be given: only what is needed, with its notices, and opened in a clean folder to see that it works. With `--github`, for both systems each time that a version is tagged.
- The programs of Windows say their name and their version in their properties.
- On a Mac, with Metal. Its shaders come from the same files as the others, and all the tests also run there. A game is packaged as an `.app`, for those of Apple and those of Intel.
- On Android: `package.py --android` leaves an `.apk` with the tools of Android Studio, without Gradle, and `--phone` opens it in the one that is plugged in. On a phone the game starts lying down, fills the screen, and draws fingers.
- On iPhone and iPad: `package.py --iphone` leaves an `.ipa` on a Mac with Xcode, for you to sign it with your account of Apple.

### Put right

- `--bench` does not open a window any more: no test puts anything in front of whoever is using the computer. `--shown yes` opens it. What it gives is not to be compared with what it gave before.
- With the window minimized, or playing with nobody looking, the memory grew for ever in Direct3D: about 1.7 GB an hour.
- Things that were wrong, each with its test now:
  - an image could not be let go in the middle of a picture without closing the game;
  - small circles far from the corner of a big screen had spikes;
  - when a score repeated, its first notes were not heard, and those that were held were lost in a pause;
  - a recording with only one side was only heard on the left;
  - the file of an instrument with nonsense could close the game, or leave it silent;
  - on Windows, a folder with letters such as é was not found by `--shot` nor `--live`, and agents could not play;
  - a text that was only in one language stayed on the screen after going to another one;
  - very big scores stopped one short of their number;
  - online, a message that had to arrive could be lost without a word if somebody was stuck: now they are cut, and they know;
  - somebody who only pretended to come could keep a room full: now they have to prove where they are;
  - `meet` stopped answering while it was flooded, and passed on addresses that could be of anybody;
  - on the phones, a new sentence took the stick out of the hand, two tabs threw each other out, a late tap counted for the next question, and a name with broken letters disconnected all of them.

## 0.1.0

The first version.

- Shapes, text, images, layers, ten effects for images and eight for the screen.
- Effects in WAV, songs in Ogg Vorbis, and MIDI scores played with SFZ instruments.
- Buttons for mouse, keyboard, gamepad and touch; settings, languages and files closed in one.
- Windows, with Direct3D 12 and Vulkan, and Linux, with Vulkan.
- Three examples, a guide, and a tool to start a new game.
