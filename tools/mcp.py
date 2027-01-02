"""An MCP server, so that an AI agent can make games with the engine: create them, build them, play them, look at them and listen to them.

It speaks through standard input and output, as MCP says, and needs nothing but Python 3.10. To add it to an agent:

    claude mcp add cindie -- python /path/to/cindie-engine/tools/mcp.py

Everything runs on this computer, with what whoever starts it can do. It opens no port, and sends nothing anywhere.
"""
import base64
import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time

sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent), str(pathlib.Path(__file__).resolve().parent.parent / "skills/plan-game/scripts"), str(pathlib.Path(__file__).resolve().parent.parent / "skills/clean-code/scripts")]
import check_plan  # noqa: E402
import names  # noqa: E402
import repeats  # noqa: E402
import review  # noqa: E402

ENGINE = pathlib.Path(__file__).resolve().parent.parent
PRESET = "default" if os.name == "nt" else "mac" if sys.platform == "darwin" else "linux"
LONG = 20000  # letters: the most that is answered at once
HEARD_S = 10  # how much of what has been heard is sent, from the end
SHORT_DRAWING, MOSTLY_DRAWS = 8, 0.44  # from how many lines, and how many of its orders, a function of an example is only a drawing
SAME_PIECES, SAME_COLORS = 3, 4  # from which a game looks like an example. Of six games made by agents, one had 10 and 11, and the rest none
ON_ITS_OWN = 15  # units that somebody has to move for it to be odd
MOST_IN_ONE = 36000  # the most steps of an order, as in run/door.c
TYPED = 50  # bytes of text that arrive in one picture
LEAST_SIDE, MOST_SIDE = 360, 7680  # of a window, in pixels, as in run/engine.c
WARM_UP, MOST_STEPS = 20, 600  # steps of run/door.c that are played before measuring, and the most that are measured
BUILT = "cindie-built.json"  # from which code each program comes, in the folder where they are built
OTHER_BUILDS = {"debug", "package", "linux", "mac", "android", "iphone", "simulator", "default", "release"}  # inside the folder where games are built
PATIENCE_S = 45  # the most that a tool takes to answer while something is being built
HOW = """C-Indie Engine is a small 2D game engine in C. A game is a folder with a main.c, which has a function that is called once per picture.

How to work:
1. new_game makes a folder that is ready for build. read_docs gives the guide and the headers: read them before writing code.
2. Write the code of the game with your own tools for files, and then build it. What is wrong comes with its file and its line.
3. start opens it without a window. Time stands still until you say so: play does things and goes on, and answers with what is on the \
screen, as text and as a picture. The same steps always give the same result. Each play has a number: it is what PLAN.md needs to say that something has been seen.
4. Show what matters from the code with door_number("hero.x", &x), door_whole, door_flag and door_action("next_level", f), from \
run/door.h: then change moves anything, and you do not have to play for ten minutes to test the end.
5. What you change in assets (drawings, texts, sounds, maps) is seen with the game open: play on for a moment. Only the code needs build. \
Maps are told to the game in Game.on_change.
6. measure says how long each picture takes, and play can change the language and the options: "language es", "setting calm 1". When something works, save_test turns what you have just played into a test, and run_tests plays all of them again: do it after each \
change, and you will know at once if you have broken something.
7. There is a skill for each part of the work, with what makes a game good and scripts that help: read_docs with make-game before starting \
one, which begins by planning it with plan-game, and then genres, art-direction, pixel-art, animation, game-ui, writing, level-design, \
random-levels, enemies, camera, controls, tutorial-and-difficulty, game-feel, visual-effects, sound, online, physics, scenes-3d, economy, saving, accessibility, playtest, performance, \
clean-code, finish-game or releasing when you get there. To change a game that already works, change-game.
8. You play without a window, and nothing comes out in front of whoever is using the computer. Open one, with start and shown: true, only when a \
person says that they want to play it or to watch you, or after asking them. If they are going to play, tell them the keys and what to look at, do not press \
anything meanwhile, and ask them how it was; play with nothing to do says what is on the screen. When they finish, stop, and go on without a window.

The screen is always 1280 x 720, with y downwards. A step is a sixtieth of a second."""


class Wrong(Exception):
    """Something that whoever asked can put right."""


class Game:
    """A game that is open, with its door."""

    def __init__(self, program, shown, size, assets=None):
        args = [str(program), "--door", "shown" if shown else "hidden", "--size", size]
        if assets and assets.is_dir():
            args += ["--live", str(assets)]  # what is changed in them is seen without building again
        self.shown, self.lines, self.there = shown, [], threading.Condition()
        self.done, self.size = [], size  # all that has been done since it was opened, for save_test
        self.written, self.last, self.prepared = 0, None, False  # of done, what has been written down; in which play; and if something was put in its place
        self.stride = 1  # steps between two looks of until
        self.way, self.odd = 0, set()  # to where the hero is being taken, and what has been said of how it moves
        self.told, self.faint = set(), set()  # what has already been said of its screens, and what was half transparent in the last one
        self.process = subprocess.Popen(
            args, cwd=program.parent, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, encoding="utf-8", errors="replace"
        )
        threading.Thread(target=self.listen, daemon=True).start()
        self.answer(30)

    def listen(self):
        for line in self.process.stdout:
            with self.there:
                self.lines.append(line)
                self.there.notify()
        with self.there:
            self.lines.append(None)
            self.there.notify()

    def answer(self, seconds):
        end = time.monotonic() + seconds
        while True:
            line = self.line(end, seconds)
            try:
                answer = json.loads(line)
            except ValueError:
                continue  # something that the game itself has printed
            if isinstance(answer, dict) and "ok" in answer:
                return answer

    def line(self, end, seconds):
        with self.there:
            if not self.there.wait_for(lambda: self.lines, max(end - time.monotonic(), 0)):
                self.process.kill()
                raise Wrong(f"the game did not answer in {seconds} seconds, so it has been closed: is there a loop that never ends?")
            line = self.lines.pop(0)
        if line is None:
            raise Wrong(f"the game has closed on its own, with code {self.process.wait(5)}. If you did not ask for it, it has crashed: build with debug: true to find out where")
        return line

    def order(self, text, seconds=60):
        if "\n" in text or len(text.encode()) > 1000:
            raise Wrong("an order is a single line, of 1000 bytes at most")
        try:
            self.process.stdin.write(text + "\n")
            self.process.stdin.flush()
        except OSError:
            pass  # it has closed: answer() says so
        answer = self.answer(seconds)
        if not answer.get("ok"):
            raise Wrong(answer.get("wrong", "it could not be done"))
        return answer

    def close(self):
        try:
            self.order("quit", 5)
            self.process.wait(5)
        except (Wrong, subprocess.TimeoutExpired):
            self.process.kill()


game = None
job = None  # what is being built
packing = None  # what is being packaged
read_before = {}  # the mark of each file, by its name, its size and its date
measured = {}  # of each program and size, what came out the last time that it was measured
built = {}  # of each game, whether the last time it was built with debug


def the_game():
    if game and game.shown and game.process.poll() is not None:
        raise Wrong("whoever had the window has closed it: ask them how it was, and use start to go on without one")
    if not game or game.process.poll() is not None:
        raise Wrong("no game is open: use start")
    return game


def folder_of(path):
    folder = pathlib.Path(path).expanduser().resolve()
    if not (folder / "CMakeLists.txt").exists():
        raise Wrong(f"there is no game in {folder}: use new_game, or give the folder that has its CMakeLists.txt")
    return folder


def with_compiler():
    env = dict(os.environ)
    if os.name == "nt" and not shutil.which("gcc") and pathlib.Path("C:/msys64/ucrt64/bin").exists():
        env["PATH"] = "C:\\msys64\\ucrt64\\bin;" + env["PATH"]  # where MSYS2 is usually installed
    return env


def run(args, cwd, seconds):
    try:
        done = subprocess.run(args, cwd=cwd, env=with_compiler(), capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=seconds, stdin=subprocess.DEVNULL)
    except FileNotFoundError:
        raise Wrong(f"{args[0]} is not installed, or it is not in the PATH") from None
    except subprocess.TimeoutExpired:
        raise Wrong(f"it took more than {seconds} seconds, and has been stopped") from None
    return done.returncode, done.stdout + done.stderr


class Job:
    """Some commands, one after the other, that go on while the agent does something else: most agents do not wait for more than a minute."""

    def __init__(self, folder, orders):
        self.folder, self.orders, self.lines, self.code, self.process, self.stopped = folder, orders, [], None, None, False
        self.over = threading.Event()
        threading.Thread(target=self.work, daemon=True).start()

    def work(self):
        code = 0
        for args in self.orders:
            if self.stopped:
                break
            self.lines = []
            try:
                self.process = subprocess.Popen(
                    args, cwd=self.folder, env=with_compiler(), stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace"
                )
            except OSError:
                self.lines, code = [f"{args[0]} is not installed, or it is not in the PATH"], 1
                break
            for line in self.process.stdout:
                self.lines.append(line.rstrip("\n"))
            code = self.process.wait()
            if code:
                break
        self.code = code
        self.over.set()

    def far(self):
        """How much is done, as Ninja says it."""
        for line in reversed(self.lines[-50:]):
            if step := re.match(r"\[(\d+)/(\d+)\]", line):
                return f"{step[1]} of {step[2]} steps are done"
        return "it is getting ready"

    def stop(self):
        self.stopped = True
        if self.process and self.process.poll() is None:
            self.process.kill()


def build_folder(folder, debug):
    if folder == ENGINE and os.environ.get("CINDIE_BUILD"):  # the tests say where they have been built
        return pathlib.Path(os.environ["CINDIE_BUILD"])
    return folder / "build" / ("debug" if debug else "" if os.name == "nt" else PRESET)


def picture(size=None):
    """What is seen now, for whoever can look at it."""
    with tempfile.TemporaryDirectory() as t:
        file = pathlib.Path(t) / "seen.png"
        the_game().order(f"shot {file}")
        return {"type": "image", "data": base64.b64encode(file.read_bytes()).decode(), "mimeType": "image/png"}


def wrong_on_screen():
    """What is wrong with what is seen now, told only once for each thing: whoever has decided to leave it does not have to read it again."""
    with tempfile.TemporaryDirectory() as t:
        file = pathlib.Path(t) / "seen.rgba"
        screen = the_game().order(f"inspect {file}")
        told = [one for one in review.look(screen, file, game.faint) if one not in game.told]
        game.faint = review.faint(screen)
    game.told.update(told)
    return "Look at this in the picture:\n- " + "\n- ".join(told[:8]) if told else ""


def seen(see, before=None):
    now = the_game().order("look")
    now.pop("ok"), now.pop("open")
    now["notes"] = (before or []) + now["notes"]
    out = [json.dumps({k: v for k, v in now.items() if v not in ([], {})}, ensure_ascii=False)]
    if see:
        wrong = wrong_on_screen()
        out += [wrong] * bool(wrong) + [picture()]
    return out


# ---------- what an agent can ask for


def engine_beside(folder):
    """The engine that a new game will be built with. Not the one of a plugin: its folder goes away with each new version."""
    beside = pathlib.Path(folder).expanduser().resolve().parent / "cindie-engine"
    from_plugin = {"plugins", "cache"} <= set(ENGINE.parts)
    for engine in (beside,) if from_plugin else (ENGINE, beside):
        if (engine / "third_party/SDL/CMakeLists.txt").exists():
            return engine
    raise Wrong(
        "the engine has to be beside the games, with all of its parts, and it is not there. Ask the person if you may download it, and then: "
        f'git clone --recurse-submodules --shallow-submodules https://github.com/DavidFB-creator/cindie-engine "{beside}"'
    )


def package(folder, github=False, android=False, phone=False, iphone=False):
    global packing
    folder = folder_of(folder)
    order = [sys.executable, str(ENGINE / "tools/package.py"), str(folder), *(["--android"] if android else []), *(["--phone"] if phone else []), *(["--iphone"] if iphone else [])]
    if github:
        code, says = run([*order, "--github"], ENGINE, 60)
    else:
        asked = (folder, android, phone, iphone)
        if packing and packing.asked != asked:
            if not packing.over.is_set():
                raise Wrong(f"something else is being packaged, {packing.asked[0].name} for {'Android' if packing.asked[1] or packing.asked[2] else 'iPhone' if packing.asked[3] else 'this system'}: call package for it until it ends, and then ask for this")
            packing = None  # nobody came back for it: what it says is not of this
        if not packing:
            packing = Job(folder, [order])
            packing.asked = asked
        if not packing.over.wait(PATIENCE_S):
            return ["It is still being packaged, and that is fine. Call package again to go on waiting."]
        code, says, packing = packing.code, "\n".join(packing.lines), None
    if code:
        raise Wrong(says)
    return [says]


def new_game(folder, name, letters):
    folder = str(pathlib.Path(folder).expanduser().resolve())  # from where the agent is, as in the other tools, and not from the engine
    engine = engine_beside(folder)
    if letters not in ("smooth", "pixel"):
        raise Wrong("letters is smooth, for anything drawn with soft edges, or pixel, for pixel art")
    code, says = run([sys.executable, str(engine / "tools/new_game.py"), folder, name, letters], engine, 60)
    if code:
        raise Wrong(says.strip())
    return [says.strip() + "\nIts code is in main.c, and its files in assets. It is only a circle that moves: what kind of game it is, and how it looks, is up to you.\nPLAN.md is already there with its gaps: it is part of the game, and it is filled in before writing its code, as plan-game says (read_docs). build tells you what is missing in it.\nNext: build, which takes a while the first time, and the three ideas of the plan in the meantime."]


def colors_in(files):
    return {c.upper() for f in files for c in re.findall(r"0x([0-9A-Fa-f]{6})\b", f.read_text(encoding="utf-8", errors="replace"))}


BY_HEART = {"FFD166", "FF6B6B", "4ECDC4", "E76F51", "2A9D8F", "1A1A2E", "06D6A0", "EF476F", "118AB2", "073B4C", "F4A261", "E9C46A", "264653"}  # the colours that come out of any agent when it does not choose


def taken_from(folder):
    """The example that a game looks like: whoever begins from the code of one keeps its look without noticing, whatever the plan says."""
    ours, out = repeats.files_of(folder), []
    for example in [] if folder == ENGINE else sorted((ENGINE / "examples").iterdir()):
        theirs = repeats.files_of(example)
        if not theirs or example.name == "blank":  # where all of them begin
            continue
        pieces = [one for one in repeats.look(theirs + ours) if (one[0] in ours) != (one[3] in ours)]
        colors = colors_in(ours) & colors_in(theirs)
        if len(pieces) >= SAME_PIECES or len(colors) >= SAME_COLORS:
            out.append((len(pieces) + len(colors), example.name, len(pieces), len(colors)))
    palettes = {f"the page {p.stem} of art-direction": p for p in (ENGINE / "skills/art-direction/references").glob("*.md")} | {"the tool of pixel-art": ENGINE / "skills/pixel-art/scripts/pixels.py"}
    for where, page in palettes.items() if folder != ENGINE else []:
        theirs = {c.upper() for c in re.findall(r"(?:#|0x)([0-9A-Fa-f]{6})\b", page.read_text(encoding="utf-8"))}
        if len(same := colors_in(ours) & theirs) >= SAME_COLORS and not out:
            return f"\n\n{len(same)} of the colours of this game are those of the example of {where}. Take its rules, and not its colours: they come from a thing that has to do with your game."
    if not out:
        known = sorted(colors_in(ours) & BY_HEART)
        return f"\n\n{', '.join('#' + c for c in known)}: these colours come out on their own, to everybody. Take yours from a thing that exists, as art-direction says." if len(known) > 1 and folder != ENGINE else ""
    _, name, pieces, colors = max(out)
    return f"\n\nThis still looks like examples/{name}: {pieces} pieces of its code and {colors} of its colours are here. Learn from an example how things are done, but how it looks is what PLAN.md says: its own colours, its own shapes, and its own way of drawing. read_docs with art-direction has 36."


def planned_colors(folder, text):
    """Are the colours that were decided in the plan those of the code? It is what is forgotten first."""
    planned = {c.upper() for c in re.findall(r"#([0-9A-Fa-f]{6})\b", text)}
    there = planned & colors_in(repeats.files_of(folder))
    if len(planned) < 3 or len(there) * 2 >= len(planned):
        return ""
    return f"\n\nOf the {len(planned)} colours of PLAN.md, {len(there)} {'is' if len(there) == 1 else 'are'} in the code: it is being drawn with others."


def plan_of(folder):
    """How the plan of a game is: whoever builds is told, because a page that nobody asks about is a page that nobody fills in."""
    plan = folder / "PLAN.md"
    if not plan.exists():  # it is a game without one, and that is up to them
        return ""
    text, played = plan.read_text(encoding="utf-8", errors="replace"), check_plan.played_in(folder) or []
    wrong, better, (done, asked) = check_plan.look(text, played, changed_since(folder))
    if wrong:
        return f"\n\nPLAN.md is part of this game, and is not ready: {len(wrong)} things. The first one: {wrong[0]}. Do it before writing more code: read_docs with plan-game says how."
    wrong_colors = planned_colors(folder, text)
    left = check_plan.not_seen(text)
    old = check_plan.of_before(text, played, changed_since(folder))
    common = [b for b in better if "first idea" in b] if not done else []  # once it is being played, it is too late to say it
    common_says = f"\n\nAbout PLAN.md: {common[0]}" if common else ""
    done_says = f"\n\nOf PLAN.md, {done} of {asked} things have been seen by playing."
    again = f" But {len(old)} of them only in the game of before, with {old[0][1]}: play them again, and write the new number. The first one: {old[0][0]}" if old else ""
    return wrong_colors + common_says + done_says + again + (f" The next one: {left[0]}" if left else "")


def repeated_in(folder):
    """What is written more than once in a game: it is told while it is cheap to change, and not when there are fifteen of them."""
    found = [] if folder == ENGINE else repeats.look(repeats.files_of(folder))
    if not found:
        return ""
    most = "\n".join("  - " + repeats.told(folder, one) for one in found[:3])
    return f"\n\nIn {len(found)} place{'s' if len(found) > 1 else ''} the same code is written again, with other names or numbers:\n{most}\nIf it is the same thing, make one function or one table of it now, before there are more: read_docs with clean-code says how. If it is alike only by chance, write there a comment that says why, // apart: why, and it is not told again."


def build(folder, debug=False):
    global game, job
    folder = folder_of(folder)
    out = build_folder(folder, debug)
    if job and job.name != out:
        raise Wrong(f"{job.folder} is still being built: {job.far()}. Call build for it until it ends")
    if not job:
        if game and game.process.poll() is None:
            game.close()  # Windows does not let a program be written while it is open
            game = None
        orders = [["cmake", "--build", str(out)]]
        if not (out / "build.ninja").exists():
            orders.insert(0, ["cmake", "-S", ".", "-B", str(out), "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={'Debug' if debug else 'Release'}"])
        job = Job(folder, orders)
        job.name, job.source = out, program_of(folder)
    if not job.over.wait(PATIENCE_S):
        return [f"It is still being built, and that is fine: {job.far()}. Call build again to go on waiting."]
    code, lines, source, job = job.code, job.lines, job.source, None
    if not code:
        built[folder] = debug
        write_built(folder, debug, source)
    told = [i for i, l in enumerate(lines) if re.search(r"\b(error|warning|undefined reference)\b", l) and "header save" not in l]
    kept = sorted({k for i in told for k in range(i, min(i + 3, len(lines)))})
    says = "\n".join(lines[k] for k in kept)[:8000]
    if code:
        said = names.help_with(says)
        raise Wrong((says or "\n".join(lines[-30:])) + ("\n\nWhat the engine has:\n  - " + "\n  - ".join(said) if said else ""))
    return ["It is built." + (f" But look at this:\n{says}" if says else " Next: start.") + repeated_in(folder) + taken_from(folder) + plan_of(folder)]


def start(folder, shown=False, debug=None, size="1280x720", which=None):
    global game
    folder = folder_of(folder)
    if game and game.shown and game.process.poll() is None:
        raise Wrong("the window that was opened for a person is still there, and perhaps they are playing: ask them, and then use stop")
    if debug is None:  # the last one that was built, whichever it is
        debug = folder in built and built[folder]
    if job and job.name == build_folder(folder, debug):
        raise Wrong(f"it is still being built: {job.far()}. Call build until it ends")
    if not re.fullmatch(r"\d{3,4}x\d{3,4}", size):
        raise Wrong("size is like 1280x720")
    asked_size, size = size, "x".join(str(min(max(int(n), LEAST_SIDE), MOST_SIDE)) for n in size.split("x"))
    found = [p for p in programs_in(folder, debug) if which in (None, p.stem)]
    if not found:
        raise Wrong("it is not built yet: use build" if not which else f"there is no program called {which}: use build")
    if game and game.process.poll() is None:
        game.close()
    program = max(found, key=lambda p: p.stat().st_mtime)
    game = Game(program, shown, size, (folder / "examples" / program.stem if folder == ENGINE else folder) / "assets")
    game.folder, game.program, game.code = folder, program, built_from(folder, debug, program)
    out = seen(True)
    if folder != ENGINE and game.code != program_of(folder):
        out.insert(1, "Look: this is not the code of now, but " + ("the one that was there when it was built" if game.code else "a program that was built from something else, and nobody knows what") + ". What is seen here does not say anything of your last changes: build, and start it again.")
    if size != asked_size:
        out.insert(1, f"It is open at {size}: a window has from {LEAST_SIDE} to {MOST_SIDE} pixels on each side.")
    if '"buttons"' not in out[0]:  # nearly always because they come in little by little
        out.insert(1, 'Nothing can be pressed yet: this is the very first moment. If there should be buttons, let them come in: play with "wait 1".')
    return out


WAYS = {"right": "1=0", "left": "-1=0", "up": "0=-1", "down": "0=1", "nothing": "0=0"}


def order_of(one):
    """What the door understands, from what an agent writes."""
    word, _, rest = one.partition(" ")
    if word in ("wait", "step"):
        try:
            steps = max(1, round(float(rest) * 60) if word == "wait" else int(rest or 1))
        except (ValueError, OverflowError):
            raise Wrong(f'"{one}" is not a time: write "wait 1.5", in seconds, or "step 3"')
        if steps > MOST_IN_ONE:
            raise Wrong(f'"{one}" is more than what is played at once, which is {MOST_IN_ONE // 3600} minutes: say it in several')
        return f"step {steps}"
    if word in ("press", "do") and rest:
        return one
    if word == "use" and rest in ("keyboard", "xbox", "playstation", "nintendo", "gamepad", "fingers"):
        return f"act with={rest}"
    if word == "language" and rest:
        return f"act language={rest}"
    if word == "setting" and (two := re.fullmatch(r"(\w+) (\d+)", rest)):
        return f"act setting={two[1]}={two[2]}"
    if word == "type" and rest:
        return f"act type={rest}"
    if one == "let go":
        return "act let_go"
    if one.startswith("let go "):
        return f"act drop={one[7:]}"
    if word == "control" and rest:
        return f"act control={rest}"
    if word in ("ok", "back", "pause", "left", "right", "up", "down", "erase"):
        return f"act {word}"
    two = re.fullmatch(r"(-?[\d.]+) (-?[\d.]+)", rest)
    if word == "hold" and rest in WAYS:
        return f"act stick0={WAYS[rest]}"
    if word == "hold" and two:
        return f"act stick0={two[1]}={two[2]}"
    if word in ("click", "move", "grab") and two:
        return f"act {word}={two[1]}={two[2]}"
    raise Wrong(f'"{one}" is not something that can be done: see the description of play')


def until(what):
    """Goes on until a value of the game is what is asked for, or time is over."""
    asked = re.fullmatch(r"(.+?) (<=|>=|!=|==|=|<|>) (-?[\d.]+|true|false)(?: (\d+))?", what)
    if not asked:
        raise Wrong('until is like "until hero.x > 500 20": a value of the game, what it has to be, and how many seconds at most')
    name, how, value, seconds = asked[1], asked[2], asked[3], int(asked[4] or 20)
    value = float({"true": 1, "false": 0}.get(value, value))
    good = {"<": float.__lt__, ">": float.__gt__, "<=": float.__le__, ">=": float.__ge__, "=": float.__eq__, "==": float.__eq__, "!=": float.__ne__}[how]
    notes, left = [], seconds * 60
    end = time.monotonic() + seconds
    while True:
        now = the_game().order("look")
        notes += now["notes"]
        if name not in now["values"]:
            left_at(seconds * 60 - left)
            raise Wrong(f"the game does not show {name}. It shows: {', '.join(now['values']) or 'nothing'}")
        if now["values"][name] is not None and good(float(now["values"][name]), value):
            return notes
        if left <= 0 or game.shown and time.monotonic() >= end:
            left_at(seconds * 60 - left)
            raise Wrong(f"{seconds} seconds have gone by, and {name} is {now['values'][name]}")
        if game.shown:
            time.sleep(1 / 60)
        else:
            go = min(game.stride, left)
            notes += game.order(f"step {go}")["notes"]
            left -= go


def left_at(steps):
    """Something has been given up half way, and the game has gone on meanwhile: it is written down as it was, so that it can be played again."""
    if steps and not game.shown:
        game.done.append(f"step {steps}")


def tapped(one):
    """What is more than one thing for the game: a short press is pressing and letting go, and a long text arrives in several pictures."""
    word, _, which = one.partition(" ")
    if word == "type" and len(which.encode()) > TYPED:  # the game reads some letters in each picture
        parts = [""]
        for letter in which:
            parts.append("") if len((parts[-1] + letter).encode()) > TYPED else None
            parts[-1] += letter
        return [f"type {part}" for part in parts]
    return [one] if word != "tap" else [f"control {which}", f"let go {which}"] if which else ["ok", "let go ok"]


def hero_in(values):
    """Who is moved: the first one of which the game shows where it is, as NAME.x and NAME.y."""
    name = next((k[:-2] for k in values if k.endswith(".x") and k[:-2] + ".y" in values), None)
    return (name, float(values[name + ".x"] or 0)) if name else None


def goes_wrong(way, before, after, seconds):
    """What is odd in how the hero has moved: it goes to the other side, or on its own. A game can be lost for it without anybody noticing."""
    if not before or not after or before[0] != after[0] or seconds < 0.4:
        return None
    name, moved = before[0], after[1] - before[1]
    if way and moved * way < -ON_ITS_OWN:
        return f"Look at this: {'right' if way > 0 else 'left'} was held for {seconds:.1f} s, and {name}.x went from {before[1]:.0f} to {after[1]:.0f}, which is the other way. Is it pushed by something, or is what moves it wrong?"
    if not way and abs(moved) > ON_ITS_OWN * 2:
        return f"Look at this: nothing was held for {seconds:.1f} s, and {name}.x went from {before[1]:.0f} to {after[1]:.0f} on its own. Should it?"
    return None


def do_all(do, film=0):
    """Does them, and takes some pictures on the way."""
    notes, seen_on_the_way = [], []
    do = [part for one in do for part in tapped(one.strip())]
    orders = [(one.strip(), None if one.strip().startswith("until ") else order_of(one.strip())) for one in do]
    total = sum(int(o.split()[1]) for _, o in orders if o and o.startswith("step"))
    every, gone = max(1, total // film) if film else 0, 0
    for one, order in orders:
        held = re.fullmatch(r"act stick0=(-?[\d.]+)=(-?[\d.]+)", order or "")
        if held:
            game.way = float(held[1])
        before = hero_in(the_game().order("look")["values"]) if order and order.startswith("step") and int(order.split()[1]) > 20 else None
        if order is None:
            notes += until(one[6:])
        elif film and order.startswith("step") and not game.shown:
            left = int(order.split()[1])
            while left:
                go = min(left, every - gone % every)
                notes += game.order(f"step {go}", 300)["notes"]
                left, gone = left - go, gone + go
                if gone % every == 0 and gone < total:
                    seen_on_the_way.append(picture())
        else:
            notes += the_game().order(order, 300)["notes"]
            if order.startswith(("act", "press")) and not one.startswith("hold") and not game.shown:
                # what has been pressed is noticed in the next picture; what a button does is only seen in the one after
                notes += game.order("step 2" if order.startswith("press") else "step 1")["notes"]
        if before and (odd := goes_wrong(game.way, before, hero_in(game.order("look")["values"]), int(order.split()[1]) / 60)) and odd[:30] not in game.odd:
            game.odd.add(odd[:30])  # once is enough: it can be how the game is
            notes.append(odd)
        game.done.append(one)
    return notes, seen_on_the_way


def play(do=(), see=True, film=0):
    the_game()
    do = [do] if isinstance(do, str) else do
    notes, on_the_way = do_all(do, max(0, min(int(film), 8)))
    now = seen(see, notes)
    number = written_down()
    return now[:1] + on_the_way + now[1:] + ([f"This is play {number}. If it shows something of Done when, mark it in PLAN.md with that number and what was seen, such as {number}: lives = 0. What is written like this is looked for in it; the rest is your word."] if number else [])


def change(values=None, see=True, **bare):
    notes, values = [], {**(values or {}), **bare}  # small models often forget to put them inside of values
    if not values:
        raise Wrong('change needs which values: {"values": {"hero.x": 100}}')
    for name, value in values.items():
        value = str(value).lower() if isinstance(value, bool) else value
        notes += the_game().order(f"set {name} {value}")["notes"]
        game.done.append({"set": name, "to": value})
    if not the_game().shown:
        notes += game.order("step 1")["notes"]
        game.done.append("step 1")
    return seen(see, notes)


def programs_in(folder, debug):
    """The games that have been built in one way. Inside the folder of a release there can also be the one for a debugger, and what is packaged."""
    out, end = build_folder(folder, debug), ".exe" if os.name == "nt" else ""
    found = [p for p in out.glob(f"**/*{end}") if p.suffix == end and p.is_file() and os.access(p, os.X_OK) and (p.parent / "assets/data.pak").exists()]
    return [p for p in found if p.relative_to(out).parts[0] not in OTHER_BUILDS]


def write_built(folder, debug, code):
    """Writes down from which code each program comes, next to them. If it has changed while it was being built, nobody knows."""
    if folder != ENGINE:
        known = code if code == program_of(folder) else None
        says = {p.name: {"size": p.stat().st_size, "when": p.stat().st_mtime_ns, "code": known} for p in programs_in(folder, debug)}
        (build_folder(folder, debug) / BUILT).write_text(json.dumps(says), encoding="utf-8")


def built_from(folder, debug, program):
    """The mark of the code that a program was built from, or None if it is not known: it may have been built from outside, and then it is asked to Ninja
    whether there would be anything to build."""
    if folder == ENGINE:
        return None
    try:
        said = json.loads((build_folder(folder, debug) / BUILT).read_text(encoding="utf-8")).get(program.name, {})
    except (OSError, ValueError):
        said = {}
    if (said.get("size"), said.get("when")) == (program.stat().st_size, program.stat().st_mtime_ns):
        return said["code"]
    try:
        code, says = run(["cmake", "--build", str(build_folder(folder, debug)), "--", "-n"], folder, 20)
    except (Wrong, OSError, subprocess.SubprocessError):
        return None
    return program_of(folder) if not code and "no work to do" in says else None


def marks_of_files(files, folder):
    """A short mark of some files: their names and what is in them. Each one is only read again if its size or its date is another one."""
    made = hashlib.sha1()
    for file in files:
        stat = file.stat()
        key = (str(file), stat.st_size, stat.st_mtime_ns)
        if key not in read_before:
            read_before[key] = hashlib.sha1(file.read_bytes()).hexdigest()
        made.update(f"{file.relative_to(folder).as_posix()} {read_before[key]}\n".encode())
    return made.hexdigest()[:10]


def program_of(folder):
    """A short mark of what a program is made from: its code, and how it is built. It changes when they change."""
    return marks_of_files([*repeats.files_of(folder), *([folder / "CMakeLists.txt"] if (folder / "CMakeLists.txt").exists() else [])], folder)


def assets_of(folder):
    """A short mark of each part of its files: maps, art, sfx... They are read by the game while it is open, so they are looked at in each play."""
    parts = {}
    for file in sorted(p for p in (folder / "assets").rglob("*") if p.is_file()):
        where = file.relative_to(folder / "assets").parts
        parts.setdefault(where[0] if len(where) > 1 else "assets", []).append(file)
    return {name: marks_of_files(files, folder) for name, files in parts.items()}


def changed_since(folder):
    """A function that says what has changed since something was played, or None if nothing has."""
    program, assets, before = program_of(folder), assets_of(folder), code_of(folder)

    def changed(one):
        if "assets" not in one:  # of a version of this server that only knew about the code and the texts
            return None if one["code"] == before else "other code"
        if not one["code"]:
            return "a program that nobody knows what it was built from"
        other = sorted(name for name in {*assets, *one["assets"]} if assets.get(name) != one["assets"].get(name))
        return "other code" if one["code"] != program else f"other files in {', '.join(other)}" if other else None

    return changed


def code_of(folder):
    """The mark that was written down before there were two of them, for what was played then: the code and the texts."""
    made = hashlib.sha1()
    for file in [*repeats.files_of(folder), *sorted((folder / "assets/lang").glob("*.txt"))]:
        made.update(file.read_bytes().replace(b"\r", b""))
    return made.hexdigest()[:10]


def written_down():
    """Writes down what has been played, and gives its number: it is what PLAN.md has to show to say that something has been seen.

    Each line has what was done since the one before, also what was changed with change, and says which one that was: following them back to the start, the
    same can be played again. It also says how one got there: played, or prepared, if something was put where it is instead of playing up to it."""
    if game.folder == ENGINE:
        return None
    do = game.done[game.written :]
    game.prepared = game.prepared or any(isinstance(one, dict) or one.startswith("do ") for one in do)
    how = "by a person" if game.shown else "prepared" if game.prepared else "played"
    file = game.folder / check_plan.PLAYED
    number = f"r{len(check_plan.played_in(game.folder) or []) + 1}"
    now = what_is_left()
    file.parent.mkdir(exist_ok=True)
    with file.open("a", encoding="utf-8", newline="\n") as out:
        out.write(json.dumps({"play": number, "after": game.last, "how": how, "code": game.code, "assets": assets_of(game.folder), "size": game.size, "do": do, **now}, ensure_ascii=False) + "\n")
    game.written, game.last = len(game.done), number
    return number


def what_is_left():
    """What a test looks at: the texts, the buttons and the values, without the pictures."""
    now = the_game().order("look")
    return {"texts": [t["says"] for t in now["texts"]], "buttons": [b["says"] for b in now["buttons"]], "values": now["values"]}


def save_test(name):
    if not re.fullmatch(r"[\w-]{1,60}", name):
        raise Wrong("the name of a test has letters, numbers, - and _")
    if the_game().shown:
        raise Wrong("a test is played without a window: start it without shown")
    file = game.folder / "tests" / f"{name}.json"
    file.parent.mkdir(exist_ok=True)
    test = {"size": game.size, "program": game.program.stem, "until_each": game.stride, "do": game.done, "then": what_is_left()}
    file.write_text(json.dumps(test, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    return [f"Saved in {file}: {len(game.done)} things done, and what there is at the end. run_tests plays it again."]


def differences(test):
    """Plays a test, and says what is not as it was."""
    for one in test["do"]:
        if isinstance(one, dict):
            the_game().order(f"set {one['set']} {one['to']}")
        else:
            do_all([one])
    now, out = what_is_left(), []
    for k in ("texts", "buttons"):
        if now[k] != test["then"][k]:
            out.append(f"{k} were {test['then'][k]}, and are {now[k]}")
    for k, v in test["then"]["values"].items():
        new = now["values"].get(k)
        if new != v and not (isinstance(v, float) and isinstance(new, (int, float)) and abs(new - v) < 1e-3 * max(1, abs(v))):
            out.append(f"{k} was {v}, and is {new}")
    return out


def run_tests(folder):
    files = sorted((folder_of(folder) / "tests").glob("*.json"))
    if not files:
        raise Wrong("there are no tests yet: play something and use save_test")
    says, bad = [], 0
    for file in files:
        test = json.loads(file.read_text(encoding="utf-8"))
        try:
            start(folder, size=test["size"], which=test["program"])
            game.stride = test.get("until_each", 4)  # those of before looked only at one of each four steps, and ended up to three later
            wrong = differences(test)
        except Wrong as e:
            wrong = [str(e)]
        bad += bool(wrong)
        says.append(f"{'FAIL' if wrong else 'ok  '} {file.stem}" + "".join(f"\n     {w}" for w in wrong))
    if game:
        stop()
    text = "\n".join(says)
    if bad:
        raise Wrong(text)
    return [text]


def listen():
    with tempfile.TemporaryDirectory() as t:
        file = pathlib.Path(t) / "heard.wav"
        the_game().order(f"sound {file}")
        data = file.read_bytes()
    samples = memoryview(data[44:]).cast("h")
    seconds = len(samples) / 2 / 48000
    slices = [samples[i : i + 9600] for i in range(0, len(samples), 9600)]  # a tenth of a second each
    loud = [max((abs(v) for v in s), default=0) / 32768 for s in slices]
    starts = [round(i / 10, 1) for i in range(1, len(loud)) if loud[i] > 0.02 and loud[i] > loud[i - 1] * 1.6]
    says = {
        "seconds": round(seconds, 2),
        "loudest": round(max(loud, default=0), 3),
        "silent": max(loud, default=0) < 0.002,
        "too_loud": max(loud, default=0) > 0.98,
        "something_starts_at": starts[:60],
    }
    out = [json.dumps(says)]
    if samples:  # only the last seconds: all of it would not fit in the answer of many agents
        last = samples[-HEARD_S * 2 * 48000 :].tobytes()
        head = data[:4] + (36 + len(last)).to_bytes(4, "little") + data[8:40] + len(last).to_bytes(4, "little")
        out.append({"type": "audio", "data": base64.b64encode(head + last).decode(), "mimeType": "audio/wav"})
    return out


def measure(seconds=2):
    """How long each picture takes now, apart from the game and from drawing it."""
    if the_game().shown:
        raise Wrong("it is measured without a window: start it without shown")
    steps = max(1, min(round(float(seconds) * 60), MOST_STEPS))
    now = game.order(f"measure {steps}", 300)
    game.done.append(f"step {steps + WARM_UP}")
    thinks, draws, both, worst = now["thinks_ms"], now["draws_ms"], now["both_ms"], now["both_ms_at_worst"]
    says = f"Each picture takes {both:.2f} ms here, usually: {thinks:.2f} to think, which is the code of the game and what it asks to be drawn, and {draws:.2f} to be drawn, with {now['vertices']} vertices at {game.size}. The slowest of each hundred, {worst:.2f}."
    says += " For 60 pictures a second there are 16.7 ms, also on a computer slower than this one."
    which = (game.program, game.size)  # another example, size or way of building it is not to be compared
    before, measured[which] = measured.get(which), (thinks, draws)
    if before:
        says += f" The last time that it was measured at this size, {before[0]:.2f} and {before[1]:.2f}: it is only good to compare if it was the same moment."
    return [says]


def stop():
    global game
    the_game().close()
    game = None
    return ["The game is closed."]


def without_its_look(name, code):
    """The code of an example, without its colours and without what only draws: whoever reads them makes the same game again with another name."""
    colors = {}
    code = re.sub(r"0x[0-9A-Fa-f]{6}\b", lambda m: colors.setdefault(m[0].upper(), f"COLOR_OF_YOURS_{len(colors) + 1}"), code)
    out, folded, lines, i = [], 0, code.split("\n"), 0
    while i < len(lines):
        end = next((k for k in range(i, len(lines)) if lines[k] == "}"), i) if re.match(r"(static )?[\w *]+\(.*\{$", lines[i]) else i
        body = lines[i + 1 : end]
        does = " ".join(body)
        draws = len(re.findall(r"\b(?:draw_|transform_|text_draw|image_draw|layer_|curve_|color_|particles_draw)\w*\(", does))
        if end - i > SHORT_DRAWING and draws > does.count(";") * MOSTLY_DRAWS:
            out += [lines[i], f"    // {len(body)} lines that draw it: here go yours", "}"]
            folded += 1
        else:
            out += lines[i : end + 1]
        i = end + 1
    if not colors and not folded:
        return code
    return f"This is how {name} works. Its colours and its drawings are left out on purpose: yours come from your PLAN.md and from a page of art-direction. To see them, read_docs {name} whole.\n\n" + "\n".join(out)


def read_docs(about="guide"):
    about = re.sub(r"^(the )?(skill|header|page)s? +|\.h$", "", about.strip())
    pages = {"guide": "docs/guide.md", "rules": "AGENTS.md", "readme": "README.md", "blank": "examples/blank/main.c", "example": "examples/hello/main.c", "ghost": "examples/ghost/main.c", "platforms": "examples/caves/main.c", "neon": "examples/neon/main.c", "cards": "examples/cards/main.c", "tag": "examples/tag/main.c", "menus": "examples/menus/main.c", "floe": "examples/floe/main.c", "museum": "examples/museum/main.c", "moving": "examples/moving/main.c", "bay": "examples/bay/main.c", "siesta": "examples/siesta/main.c", "styles": "examples/styles/src/corner.c", "sparks": "examples/sparks/src/recipes.c", "interface": "examples/interface/main.c"}
    pages |= {p.parent.name: p.relative_to(ENGINE).as_posix() for p in sorted((ENGINE / "examples").glob("*/main.c")) if p.parent.name not in pages}
    skills = {p.parent.name: p.relative_to(ENGINE).as_posix() for p in sorted((ENGINE / "skills").glob("*/SKILL.md"))}
    bare, whole_one = re.sub(r" +whole$", "", about), about.endswith(" whole")
    if pages.get(bare, "").startswith("examples/") and bare not in ("blank", "example", "hello", "styles", "effects", "sparks"):
        code = (ENGINE / pages[bare]).read_text(encoding="utf-8")
        return [code if whole_one else without_its_look(bare, code)]
    if about == "input":  # it is in two places: what has been pressed, and where one wants to go
        first = "To move somebody: input_move(), in base/window.h. What has just been pressed is in input, in draw/ui.h. Both come here. More things to do, that the player can change: read_docs controls."
        return ["\n\n".join([first, *((ENGINE / path).read_text(encoding="utf-8") for path in ("src/base/window.h", "src/draw/ui.h"))])]
    if about in skills:
        path = ENGINE / skills[about]
        module = {"scenes-3d": "space"}.get(about, about)
        header = f" The functions of its module, one by one, are in read_docs {module}/{module}.h." if (ENGINE / f"modules/{module}/{module}.h").exists() else ""
        return [f"This skill is in {path.parent}, and its scripts are there too.{header}\n\n" + path.read_text(encoding="utf-8")]
    pages |= {f"{p.parent.parent.name}/{p.stem}": p.relative_to(ENGINE).as_posix() for p in sorted((ENGINE / "skills").glob("*/references/*.md"))}
    headers = {p.stem: p.relative_to(ENGINE).as_posix() for p in sorted((ENGINE / "src").rglob("*.h")) if p.relative_to(ENGINE / "src").as_posix() not in names.ONLY_ENGINE}
    for where in ("src", "modules"):  # also as they are written in an #include
        inside = [p.relative_to(ENGINE / where) for p in sorted((ENGINE / where).rglob("*.h")) if "shaders" not in p.parts]
        headers |= {p.with_suffix("").as_posix(): f"{where}/{p.as_posix()}" for p in inside if p.as_posix() not in names.ONLY_ENGINE}
    if about in pages or about in headers:
        return [(ENGINE / (pages.get(about) or headers[about])).read_text(encoding="utf-8")]
    if whole := names.about(about):
        return [whole]
    found = []
    for path in sorted({*pages.values(), *skills.values(), *headers.values()}):
        lines = (ENGINE / path).read_text(encoding="utf-8").splitlines()
        found += [f"{path}:{i + 1}: {l.strip()}" for i, l in enumerate(lines) if about.lower() in l.lower()]
    if found:
        return ["\n".join(found[:80])]
    if close := names.like(about, 5):
        return [f"{about} is not there. What looks the most like it:\n  " + "\n  ".join(map(names.short, close))]
    raise Wrong(f"nothing speaks of {about}. There is: {', '.join([*pages, *skills, *headers])}; or any word, to look for it")


TEXT, YES_NO = {"type": "string"}, {"type": "boolean"}
FOLDER = {**TEXT, "description": "Its whole path is the safest; if not, from the folder where the agent was started"}
SEE = {**YES_NO, "description": "Send also the picture. Usually yes; no when the texts and the values are enough"}
TOOLS = {
    "new_game": (new_game, "Starts a new game in a folder that does not exist or is empty. It is ready to be built with build, and has no style on purpose: decide yours first, with the skill art-direction. letters is smooth or pixel, to go with it.", {"folder": FOLDER, "name": {**TEXT, "description": "What it is called for now. Have the idea first, and not from its name: it can be changed later in main.c and in PLAN.md"}, "letters": {**TEXT, "enum": ["smooth", "pixel"]}}, ["folder", "name", "letters"]),
    "build": (build, "Builds a game, and says what is wrong with its file and its line. The first time it takes a few minutes, because it also builds SDL: if it has not ended, it says how it goes, and you call it again.", {"folder": FOLDER, "debug": {**YES_NO, "description": "With what a debugger needs"}}, ["folder"]),
    "start": (start, "Opens a game that is built, and answers with what is seen. Without a window, which is the usual thing, time only goes by with play. With shown, a window opens in front of the person and time goes by on its own: only if they want to play it or to watch.", {"folder": FOLDER, "shown": YES_NO, "debug": YES_NO, "size": {**TEXT, "description": "1280x720 if it is not said"}, "which": {**TEXT, "description": "Its name, if the folder makes several programs"}}, ["folder"]),
    "play": (play, 'Does things, one after the other, and answers with what is seen after them: the buttons, the texts, the values that the game shows, the picture, and what is wrong in it: texts that are cut, one over another, or that cannot be read. Each one is a text: "wait 1.5" (seconds), "step 1" (a sixtieth of a second), "press Play" (a button, by what it says or by its id), "click 640 360", "move 640 360" (the mouse), "grab 640 360" (presses the mouse there and holds it until "let go", to carry things with move), "tap" (presses ok and lets go, for one blow or one jump), "ok" (goes on held until "let go": for a high jump), "tap run" and "control run" (the same with one of the "controls" of the game; the second one is held until "let go run"), "back", "pause", "left", "right", "up", "down" (one step, for menus), "hold right" or "hold 1 0" (the stick or the arrows, for moving somebody, until "hold nothing"; time goes by with the wait or the step that comes after), "use playstation" (draws the buttons as if that were in the hands: keyboard, xbox, playstation, nintendo, gamepad or fingers), "type Ana" (in the field that is selected; "erase" takes a letter back), "do next_level" (an action of the game), "language es" (one of those of assets/lang), "setting calm 1" (one of the options: calm, press_once, mono, music and fx, from 0 to 10, or one of the game), and "until hero.x > 500 20" (goes on until a value is like that, 20 seconds at most). To see how something moves, film gives some pictures of the way there, in order; the last one is always how it is now.', {"do": {"type": "array", "items": TEXT}, "see": SEE, "film": {"type": "integer", "minimum": 0, "maximum": 8}}, ["do"]),
    "change": (change, "Changes values that the game shows with door_number(), door_whole() or door_flag(): put anybody anywhere, give lives, open doors. play and start say which ones there are.", {"values": {"type": "object", "additionalProperties": {"type": ["number", "boolean"]}}, "see": SEE}, ["values"]),
    "listen": (listen, "What has been heard since the last time, or the last two minutes of it: how high its peaks are, when things start, to a tenth of a second, and the sound of the last 10 seconds. Only without a window.", {}, []),
    "measure": (measure, "How many milliseconds each picture takes from now on, apart: thinking, which is the code of the game, and drawing. Go first to the worst moment, with the most enemies and sparks. Time goes by while it is measured. The last result of the same game is said too, to compare before and after a change. Only without a window.", {"seconds": {"type": "number", "description": "2 if it is not said; 10 at most"}}, []),
    "save_test": (save_test, "Turns all that has been done since start into a test, with the texts, the buttons and the values that there are now. It goes in the folder tests of the game.", {"name": TEXT}, ["name"]),
    "run_tests": (run_tests, "Plays all the tests of a game again, and says what is not as it was. Do it after each change.", {"folder": FOLDER}, ["folder"]),
    "stop": (stop, "Closes the game.", {}, []),
    "package": (package, "Leaves a game ready to be given to anybody, in its folder dist: a .zip on Windows, a .tar.gz on Linux or an .app in a .zip on a Mac, with only what is needed to play and the notices of its licences. Then it opens it in a clean folder, to see that it works. It takes a few minutes. With android, it leaves an .apk instead, and with phone, it also installs it and opens it in the one that is plugged in; both need Android Studio. With iphone, only on a Mac, it leaves an .ipa that has to be signed by whoever has an account of Apple. With github, it builds nothing: it writes the instructions for GitHub to build it for the three systems each time that a version is tagged. Giving it to anybody, or uploading it, is for whoever you work with to decide.", {"folder": FOLDER, "github": {**YES_NO, "description": "Only the instructions for GitHub"}, "android": YES_NO, "phone": YES_NO, "iphone": YES_NO}, ["folder"]),
    "read_docs": (read_docs, "The documentation: guide, rules, readme, example (the smallest game), how a whole game works, to learn from it (ghost, platforms, neon, cards, interface, menus, tag, floe, museum, moving, bay, siesta, styles, sparks), a skill (make-game, plan-game, genres, art-direction, pixel-art, animation, game-ui, writing, level-design, random-levels, enemies, camera, controls, tutorial-and-difficulty, game-feel, visual-effects, sound, online, physics, scenes-3d, economy, saving, accessibility, playtest, performance, clean-code, change-game, finish-game, releasing), a page of a skill (genres/hordes, art-direction/cut-paper), the name of a header, such as gfx, images, audio, ui or door, the name of a function or a type, such as draw_rect or ImageStyle, or any word to look for it.", {"about": TEXT}, []),
}  # fmt: skip
ONLY_READS = {"listen", "read_docs"}


def call(name, args):
    if name not in TOOLS:
        raise Wrong(f"there is no tool called {name}")
    function, _, takes, needs = TOOLS[name]
    unknown, missing = set(args) - set(takes), [n for n in needs if n not in args]
    if name == "change" and unknown:
        unknown, missing = set(), []
    if unknown or missing:
        raise Wrong(f"{name} takes {', '.join(takes) or 'nothing'}" + (f", and {', '.join(missing)} is missing" if missing else ""))
    out = function(**args)
    return [{"type": "text", "text": o if len(o) < LONG * 3 else o[: LONG * 3] + "\n[...]"} if isinstance(o, str) else o for o in out]


def answer(message):
    method, params = message.get("method"), message.get("params") or {}
    if method == "initialize":
        return {
            "protocolVersion": params.get("protocolVersion", "2025-06-18"),
            "capabilities": {"tools": {}},
            "serverInfo": {"name": "cindie-engine", "version": "0.1.0"},
            "instructions": HOW,
        }
    if method == "tools/list":
        return {
            "tools": [
                {"name": n, "description": d, "inputSchema": {"type": "object", "properties": p, "required": r}, "annotations": {"readOnlyHint": n in ONLY_READS, "openWorldHint": False}}
                for n, (_, d, p, r) in TOOLS.items()
            ]
        }
    if method == "tools/call":
        try:
            return {"content": call(params.get("name"), params.get("arguments") or {})}
        except Wrong as wrong:
            return {"content": [{"type": "text", "text": str(wrong)}], "isError": True}
        except Exception as wrong:  # whatever has been asked for, the server goes on
            return {"content": [{"type": "text", "text": f"{type(wrong).__name__}: {wrong}"}], "isError": True}
    if method == "ping":
        return {}
    return None


def main():
    sys.stdin.reconfigure(encoding="utf-8")
    sys.stdout.reconfigure(encoding="utf-8", newline="\n")
    for line in sys.stdin:
        try:
            message = json.loads(line)
        except ValueError:
            continue
        if not isinstance(message, dict) or "id" not in message or "method" not in message:
            continue  # it does not wait for an answer
        result = answer(message)
        out = {"jsonrpc": "2.0", "id": message["id"]}
        out |= {"result": result} if result is not None else {"error": {"code": -32601, "message": f"{message['method']} is not known"}}
        print(json.dumps(out, ensure_ascii=False), flush=True)
    if game and game.process.poll() is None:
        game.close()
    if job:
        job.stop()


if __name__ == "__main__":
    main()
