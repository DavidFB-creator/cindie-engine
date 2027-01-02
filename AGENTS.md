# For whoever writes code here, person or AI

Read the [README](README.md) first, and the [guide](docs/guide.md) for how each thing is used. These are the rules.

## What must not break

1. **The engine knows no game.** No names, addresses or lists of screens and sounds. What changes from one game to another goes in its `Game` (`src/run/engine.h`), or is added with a function, such as `settings_add()`.
2. **A folder only uses the ones under it:** `run` → `draw` → `base` → `graphics`, `audio` → `platform`. `rules` uses nothing, not even SDL, so that it can be tested on its own; `draw` and `run` can use it. `inside.h` is only for its own folder. `tools/layers.py` checks it.
3. **Nothing comes in just in case.** A piece gets into the engine when a game needs it and another one would use it too. What only some games need is a module, in `modules/`: it uses the engine, and the engine does not know it.
4. **Nothing waits.** What can take time goes in its own thread.
5. **What is read from a file is not believed:** it is kept within what is possible.
6. **What is only for one system stays in `platform` and `graphics`,** except for the folder of the settings, in `run/engine.c`.
7. **With `settings.calm` there are no flashes** and nothing big moves on its own.
8. **It has to open on old computers.** Do not ask the graphics card for anything that is not used, and measure before and after with `--bench`.

## How it is written

- C17, and everything in English.
- Each function in a header has its comment right there: what it does, in which units, and what it returns if it fails. A game has to be possible to write reading only the headers.
- Comments inside say **why**, not what. If a line needs to be explained, change the line.
- Short functions, one subject for each file, and whole names that are understood without looking them up. Of one letter, only `x`, `y`, `w`, `h` and the `i` of a loop.
- Numbers that mean something have a name and a unit, such as `TOO_SOON_S`, in seconds.
- **Nothing twice.** Look for it before writing it. If there is something nearly the same, that one is changed so that it is good for both.
- Always braces. `tools/format.sh` does the rest.

## Units

| What | In |
|---|---|
| Places and sizes | design units: 1280 × 720, with `y` downwards |
| Time | seconds (`input.dt`, `input.time`); only `input.now_ms` is in milliseconds |
| Angles | radians, clockwise |
| Volume, opacity and amounts | from 0 to 1 |
| Pitch of an effect | 1 is its own; 2, an octave higher |
| Notes | as in MIDI: 60 is the middle C |
| Place in a song | beats |

## Before saying that something is done

1. `cmake --build --preset default` (or `linux`), without warnings.
2. `ctest --preset default`: also the layers, the comments and the shaders.
3. `doxygen`, without warnings: every function, field and variable is explained.
4. Look at it, and listen to it: `--shot`, `--sound` and `--keys`, with the examples. No test opens a window in front of whoever is using the computer: `nobody_sees()` in `tests/trust_test.py` looks at it.
5. **The documents are part of the change.** The [README](README.md) first, because it is what a person sees before anything else; then the guide, the skills, the examples and the [changelog](CHANGELOG.md). Look at all of them each time, and not only at the one that is about what has changed: numbers, lists and pictures grow old. `tests/docs_test.py` checks that they speak of all there is, that their links go somewhere, and that they do not name what is gone. What it cannot check is whether they are nice to read: that is for you.

## Where each thing is

| To… | Look at |
|---|---|
| draw a new shape | `src/graphics/shapes.c`: it all ends in `add_triangle()` |
| change how maps stop whoever moves | `src/rules/tiles.c`; its test is `tests/tiles_test.c` |
| change how maps, animations, the camera or particles look | `src/draw/tile_set.c`, `sprite.c`, `camera.c` and `particles.c` |
| change how the pixels of pixel art are made bigger | `squared()` and `image_mixed()` in `shaders/draw.h`; its test is in `tests/picture_test.c` |
| add an effect to images | `Effect` in `src/graphics/images.h`, and `shaders/draw.h` |
| change the lights | `src/draw/lights.c`, and what is seen from each one, `src/rules/sight.c`; its test is `tests/sight_test.c` |
| change how the effects of a game are compiled | `engine_effects()` in `CMakeLists.txt`, `tools/vulkan_shaders.py`, and the end of `shaders/draw.h` |
| add an effect to the screen | `ScreenEffects` in `src/graphics/screen.h`, `screen.c` and `shaders/screen.h` |
| change how a picture is sent | `src/graphics/batches.c` and `gfx.c` |
| change how it is mixed | `src/audio/audio.c`; songs in `songs.c`, instruments in `instruments.c` |
| change how pieces of a menu look or work | `src/draw/widgets.c`; the buttons under them, in `ui.c` |
| change how things move, or go from one screen to another | `src/draw/motion.c` and `transition.c` |
| change how it fits in each screen | `src/base/layout.c`, and `gfx_frame_begin()` in `src/graphics/gfx.c`; the tests of these three are in `tests/kit_test.c` |
| change what the player can choose of the controls | `src/base/controls.c`, and its screen, `ui_controls()` in `src/draw/widgets.c`; its test is `tests/controls_test.c` |
| change how the buttons are drawn | `src/draw/prompts.c`; which ones, in `kind_of()` |
| change how games are saved | `src/base/save.c`, and its screen, `ui_saves()` in `src/draw/widgets.c`; its test is `tests/save_test.c` |
| change how input arrives | `src/run/input.c`, which fills in `input` |
| change how packets are sent for sure | `modules/online/link.c`; its test is `tests/link_test.c` |
| change how what is said online is encrypted | `modules/online/secret.c`, and nothing of your own: only what Monocypher gives. Its test is `tests/secret_test.c` |
| change how scenes in 3D are drawn | `modules/space/space.c`, and its shaders, `modules/space/shaders`; the shapes in `shapes.c`, and what is read from a file in `model.c`. Its test is `tests/space_test.c` |
| change the physics | `modules/physics/physics.c`; its test is `tests/physics_test.c`, which also says where everything has to end |
| change the page of the phones | `modules/phones/page.html`; how they are talked to, `phones.c`, and the server, `web.c`. Their test is `tests/phones_test.py` |
| change rooms, or how one gets into them | `modules/online/online.c` and, for the server, `meet.h` and `server/meet.c`; `tests/online_test.c` |
| change what is looked for in a screen | `tools/review.py`; its test is `tests/review_test.py`, which also looks at all the examples |
| change what an agent can do | `src/run/door.c`, and `tools/mcp.py`; its test is `tests/mcp_test.py` |
| change what is written down of what has been played, and what it proves | `written_down()`, `built_from()` and `changed_since()` in `tools/mcp.py`, and `receipt()` in `skills/plan-game/scripts/check_plan.py`; its test is `tests/trust_test.py` |
| change how time, pictures and sound go in a test | `fixed_step()` in `src/run/engine.c`; the same test |
| change how a mistake in a name is explained | `tools/names.py`, which reads the headers |
| change what an agent is told about its plan, and what it has to have played | `skills/plan-game/scripts/check_plan.py`, and `plan_of()` in `tools/mcp.py` |
| change what an agent is told about its code | `skills/clean-code/scripts/repeats.py`, and `taken_from()` in `tools/mcp.py` |
| add a drawing style | its page, in `skills/art-direction/references`, its row in the skill, and its look, in `examples/styles/src/looks.c` |
| change what an agent knows | `skills/`, one folder for each; `tests/skills_test.py` checks that what they name exists |
| change what is seen at once when a file is saved | `src/run/live.c`, and who watches the files, `src/platform/asset.c`; its test is `tests/live_test.py` |
| add something to `Game` | `src/run/engine.h` and `engine.c` |
| change what the screens of the engine say | `src/base/own_texts.c`; its test is `tests/languages_test.py` |
| change how texts that join or go from right to left are written | `src/graphics/writing.c`, and the order, `src/graphics/order.c`; their tests are `tests/order_test.c` and `tests/languages_test.py` |
| change where missing letters come from | `src/graphics/borrowed.c`, and which ones, `src/platform/system_fonts.c` |
| add a setting for all games | `Settings` and `list`, in `src/base/settings.c` |
| change the logo, the drawings or the letters | `art/sprites.py` and `art/font.py`, which draw them with `skills/pixel-art/scripts/pixels.py`; their colours are those of the whole project |
| change what is given to people | `tools/package.py`, and `tools/release.yml` for GitHub; its test is `tests/package_test.py` |
| change what is given to those who have Android | `tools/android.py`, and what Android opens, `tools/android/GameActivity.java` |
| change what is given to those who have an iPhone | `tools/ios.py`, and where it begins, `tools/ios/main.c` |
| see how files are packed | `src/platform/pack.h`, and `engine_game()` in `CMakeLists.txt` |

Shaders are written once, in `shaders/*.h`, for Direct3D, for Vulkan and for Metal: `shaders/both.h` has the rules. After changing them, run `python tools/vulkan_shaders.py` where there is `glslang`; what it makes goes in Git.
