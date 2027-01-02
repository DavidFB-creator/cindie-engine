"""Tests of whether what is said of a game can be trusted: which program was open, what was done in it, how time goes by, and what was seen and heard.
It needs the examples built: python tests/trust_test.py [part]"""
import array
import json
import os
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

BUILT = pathlib.Path(os.environ.get("CINDIE_BUILD") or mcp.build_folder(ENGINE, False))
END = ".exe" if os.name == "nt" else ""
bad = 0


def check(ok, what, more=""):
    global bad
    bad += not ok
    print(("ok   " if ok else "FAIL ") + what + (f": {more}" if more and not ok else ""), flush=True)


def wrong(what, *args, **more):
    """What a tool says when it refuses, or nothing."""
    try:
        what(*args, **more)
    except mcp.Wrong as e:
        return str(e)
    return ""


def open_one(which="blank", **more):
    mcp.start(str(ENGINE), which=which, **more)


def values(*do):
    return json.loads(mcp.play(list(do), see=False)[0]).get("values", {})


def copy_of(example, to):
    """A folder that looks like a game of somebody, with an example that is already built as its program."""
    shutil.copytree(ENGINE / "examples" / example, to)
    (to / "CMakeLists.txt").write_text("project(one)\n", encoding="utf-8")
    shutil.copytree(BUILT / "examples" / example / example, mcp.build_folder(to, False) / "game")
    (mcp.build_folder(to, False) / f"game/{example}{END}").rename(program(to))
    return to


def program(folder):
    return mcp.build_folder(folder, False) / f"game/game{END}"


def lines_of(folder):
    return [json.loads(line) for line in (folder / "tests/played.jsonl").read_text(encoding="utf-8").splitlines()]


def rgba(*args, which="music"):
    """What is seen and heard, asked for from the command line."""
    with tempfile.TemporaryDirectory() as t:
        picture, sound = pathlib.Path(t) / "seen.rgba", pathlib.Path(t) / "heard.wav"
        args = [str(a).replace("PICTURE", str(picture)).replace("SOUND", str(sound)) for a in args]
        code = subprocess.run([str(BUILT / f"examples/{which}/{which}/{which}{END}"), *args], capture_output=True, timeout=60).returncode
        return code, picture.read_bytes() if picture.exists() else None, sound.read_bytes() if sound.exists() else None


def which_game(t):
    folder = copy_of("blank", t / "one")
    now = mcp.program_of(folder)
    mcp.write_built(folder, False, now)
    said = "\n".join(s for s in mcp.start(str(folder)) if isinstance(s, str))
    mcp.play(["wait 0.1"])
    check("not the code of now" not in said and lines_of(folder)[-1]["code"] == now, "a program that has just been built is known to be of that code")
    main = folder / "main.c"
    main.write_text(main.read_text(encoding="utf-8").replace("SPEED 420", "SPEED 42"), encoding="utf-8")
    said = "\n".join(s for s in mcp.start(str(folder)) if isinstance(s, str))
    mcp.play(["hold right", "wait 1"])
    check("not the code of now" in said and "was there when it was built" in said and lines_of(folder)[-1]["code"] == now, "if the code changes and is not built, what is played is of the code of before, and it is said")
    mcp.write_built(folder, False, now)  # it was built with one code, and there is another one when it ends
    check(mcp.built_from(folder, False, program(folder)) is None, "what changes while it is being built is of nobody knows which code")
    (mcp.build_folder(folder, False) / mcp.BUILT).unlink()
    check(mcp.built_from(folder, False, program(folder)) is None and "nobody knows what" in "\n".join(s for s in mcp.start(str(folder)) if isinstance(s, str)), "a program that comes from elsewhere opens, and it is said that its code is not known")
    mcp.stop()

    from_outside = t / "outside"  # somebody builds it with CMake on their own
    from_outside.mkdir()
    (from_outside / "CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.24)\nproject(one C)\nadd_executable(game main.c)\n", encoding="utf-8")
    (from_outside / "main.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    out = mcp.build_folder(from_outside, False)
    for order in (["cmake", "-S", ".", "-B", str(out), "-G", "Ninja"], ["cmake", "--build", str(out)]):
        mcp.run(order, from_outside, 120)
    check(mcp.built_from(from_outside, False, out / f"game{END}") == mcp.program_of(from_outside), "if it was built from outside, and there is nothing left to build, it is of the code of now")
    time.sleep(1.1)  # the dates of some disks only have seconds
    (from_outside / "main.c").write_text("int main(void) { return 1; }\n", encoding="utf-8")
    check(mcp.built_from(from_outside, False, out / f"game{END}") is None, "and if there is, nobody knows")


def release_or_debug(t):
    folder = copy_of("blank", t / "two")
    for other in ("debug/game", "package/game"):
        shutil.copytree(program(folder).parent, folder / "build" / other)
        os.utime(folder / "build" / other / f"game{END}", (time.time() + 60, time.time() + 60))
    if os.name == "nt":
        check(mcp.programs_in(folder, False) == [program(folder)], "without asking for it, neither the one for a debugger nor the packaged one is opened", mcp.programs_in(folder, False))
    check(mcp.programs_in(folder, True) == [folder / f"build/debug/game/game{END}"], "and that one is opened when it is asked for")
    open_one("hello")
    check(mcp.game.program.stem == "hello", "an example is opened by its name")
    mcp.stop()


def what_changed(t):
    folder = copy_of("blank", t / "three")
    mcp.write_built(folder, False, mcp.program_of(folder))
    mcp.start(str(folder))
    mcp.play(["wait 0.1"])
    one = lines_of(folder)[-1]
    check(mcp.changed_since(folder)(one) is None, "nothing has changed")
    for where, what in (("maps/start.txt", b"#"), ("art/icon.png", b"not a drawing"), ("sfx/press.wav", b"not a sound"), ("lang/en.txt", b"title = Two\n")):
        file = folder / "assets" / where
        was = file.read_bytes() if file.exists() else None
        file.parent.mkdir(exist_ok=True)
        file.write_bytes(what)
        check(where.split("/")[0] in (mcp.changed_since(folder)(one) or ""), f"a change in {where} is noticed", mcp.changed_since(folder)(one))
        file.write_bytes(was) if was is not None else file.unlink()
    check(mcp.changed_since(folder)(one) is None, "and if it is put back, it is the same game")
    (folder / "assets/lang/en.txt").write_text("title = Live\nhow = x\n", encoding="utf-8")
    mcp.play(["step 60"])
    check(mcp.changed_since(folder)(lines_of(folder)[-1]) is None, "what is changed with the game open counts for what is played after it")
    plan = (ENGINE / "skills/plan-game/references/example.md").read_text(encoding="utf-8").replace("What came out: with", "What came out: r1: with")
    foam = "- [ ] The foam is seen 2 s before each wave, and the wave gets exactly to it"
    (folder / "PLAN.md").write_text(plan.replace(foam, foam.replace("[ ]", "[x]") + " -> r1: seen"), encoding="utf-8")
    said = mcp.plan_of(folder)
    check("1 of 10" in said and "1 of them only in the game of before, with other files in lang" in said and "The foam is seen" in said, "what was seen in the game of before is told apart, and what has to be played again", said)
    (folder / "PLAN.md").write_text(plan.replace(foam, foam.replace("[ ]", "[x]") + " -> r2: seen"), encoding="utf-8")
    check("game of before" not in mcp.plan_of(folder), "and with the number of a play of now, it is not said any more")
    old = {"play": "r1", "code": mcp.code_of(folder), "do": []}
    check(mcp.changed_since(folder)(old) is None and mcp.changed_since(folder)({**old, "code": "other"}) == "other code", "what was written down by the server of before is still understood")
    mcp.stop()


def how_it_got_there(t):
    folder = copy_of("hello", t / "four")
    mcp.write_built(folder, False, mcp.program_of(folder))
    mcp.start(str(folder))
    mcp.play(["wait 1"])
    mcp.change({"count": 10})
    mcp.play([])
    mcp.play(["step 3"])
    first, second, third = lines_of(folder)
    check(first["how"] == "played" and first["after"] is None, "what is played is written down as played")
    check(second["how"] == "prepared" and {"set": "count", "to": 10} in second["do"] and second["values"]["count"] == 10 and second["after"] == "r1", "what is changed by hand is in what was written down, and not as if it had been played", second)
    check(third["do"] == ["step 3"] and third["after"] == "r2", "each one has only what is new, and which one goes before")
    mcp.start(str(folder))  # all of them in a row give the same again
    for one in (first, second, third):
        for do in one["do"]:
            mcp.game.order(f"set {do['set']} {do['to']}") if isinstance(do, dict) else mcp.do_all([do])
    check(mcp.what_is_left()["values"] == third["values"], "and playing them in order gives the same again")
    mcp.play(["wait 1", "press Press me"])
    check(lines_of(folder)[-1]["after"] is None and lines_of(folder)[-1]["how"] == "played", "another game begins from nothing")
    receipt, played = mcp.check_plan.receipt, lines_of(folder)
    check(receipt("r2: count = 10", played) is None and "it was 10" in receipt("r2: count = 7", played) and receipt("r2: count >= 9, and it is seen", played) is None and receipt("r2: seen", played) is None, "what is written as a value is looked for in what was played")
    mcp.stop()


def waiting(t):
    open_one()
    now = values("hold right", "until x >= 1060 1")
    check(now["x"] == 1060, "what is true at the last moment is true", now)
    open_one()
    now = values("hold right", "until x == 647 1")
    check(now["x"] == 647, "what only lasts for a picture is seen", now)
    open_one()
    check("x is" in wrong(mcp.play, ["hold right", "until x > 1100 0"]) and mcp.game.order("look")["time"] == 0, "waiting for nothing is looking once")
    check(not wrong(mcp.play, ["until x >= 640 0"], see=False), "and it can be true already")
    with tempfile.TemporaryDirectory() as tests:
        folder = copy_of("blank", pathlib.Path(tests) / "five")
        mcp.start(str(folder))
        said = wrong(mcp.play, ["hold right", "until x > 5000 1", "wait 1"])
        check("x is 1060" in said and mcp.game.done[-1] == "step 60", "what has gone by while waiting in vain is written down", mcp.game.done)
        mcp.play(["hold nothing", "wait 0.2", "hold left", "wait 0.3"], see=False)
        mcp.save_test("waits")
        check(not wrong(mcp.run_tests, str(folder)), "and the test of it gives the same again", wrong(mcp.run_tests, str(folder)))
        file = folder / "tests/waits.json"
        test = json.loads(file.read_text(encoding="utf-8"))
        test.pop("until_each")  # one of before: until looked at one of each four steps, and so it ended later
        test["do"] = ["hold right", "until x >= 650 1", "hold nothing"]
        mcp.start(str(folder))
        mcp.game.order("act stick0=1=0"), mcp.game.order("step 4")
        test["then"] = mcp.what_is_left()
        file.write_text(json.dumps(test), encoding="utf-8")
        check(not wrong(mcp.run_tests, str(folder)), "a test of before is still played as it was", wrong(mcp.run_tests, str(folder)))
    open_one()
    check("more than what is played at once" in wrong(mcp.play, ["wait 601"]) and "is not a time" in wrong(mcp.play, ["wait soon"]) and "is not a time" in wrong(mcp.play, ["wait nan"]), "a wait that is too long, or is not one, is said")
    mcp.play(["wait 1"], see=False, film=3)
    one = mcp.game.order("look")["time"]
    open_one()
    mcp.play(["wait 1"], see=False)
    check(one == mcp.game.order("look")["time"], "a film does not change how long it is played")
    mcp.stop()


def captures(t):
    open_one()
    folder = t / "a folder"
    folder.mkdir(exist_ok=True)
    kept = t / "kept.rgba"
    kept.write_bytes(b"before")
    check("cannot be saved" in wrong(mcp.game.order, f"shot {folder}") and "cannot be saved" in wrong(mcp.game.order, f"inspect {folder}") and "cannot be saved" in wrong(mcp.game.order, f"shot {t / 'not' / 'there.png'}"), "a picture that cannot be written is not said to be there")
    check(not wrong(mcp.game.order, f"shot {kept}") and struct.unpack("<II", kept.read_bytes()[:8]) == (1280, 720), "and the one that can takes the place of the one before")
    code = rgba("--shot", folder, which="blank")[0]
    check(code != 0 and rgba("--shot", "PICTURE", which="blank")[0] == 0, "nor from the command line", code)
    for asked, real in (("100x100", (360, 360)), ("1280x720", (1280, 720))):
        said = mcp.start(str(ENGINE), which="blank", size=asked)
        mcp.game.order(f"shot {kept}")
        check(struct.unpack("<II", kept.read_bytes()[:8]) == real and mcp.game.size == "%dx%d" % real and ("It is open at" in "".join(s for s in said if isinstance(s, str))) == (asked == "100x100"), f"who asks for {asked} is told which one it is")
    mcp.stop()
    sizes = [n for n in (mcp.LEAST_SIDE, mcp.MOST_SIDE)]
    engine = (ENGINE / "src/run/engine.c").read_text(encoding="utf-8")
    door = (ENGINE / "src/run/door.c").read_text(encoding="utf-8")
    check(f"#define LEAST_SIDE {sizes[0]}" in engine and f"LEAST_SIDE, {sizes[1]})" in engine and f"#define MAX_STEPS {mcp.MOST_IN_ONE}" in door, "the limits are the same in the server and in the engine")


def memory(process):
    """How much memory a program has asked for, in MB."""
    if sys.platform != "win32":
        return int(subprocess.run(["ps", "-o", "rss=", "-p", str(process.pid)], capture_output=True, text=True, check=True).stdout) * 1024 / 1e6
    import ctypes
    from ctypes import wintypes

    class Memory(ctypes.Structure):
        _fields_ = [("size", wintypes.DWORD), ("faults", wintypes.DWORD), *((f"n{i}", ctypes.c_size_t) for i in range(8))]

    now = Memory(size=ctypes.sizeof(Memory))
    ask = ctypes.windll.psapi.GetProcessMemoryInfo
    ask.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD]
    ask(int(process._handle), ctypes.byref(now), now.size)
    return now.n6 / 1e6  # what it has asked for, and not only what is in the memory now


def orders(t):
    """What the door says that it has done is done, and it does not lose any order."""
    open_one()
    door = mcp.game
    door.order("step 2")
    for asked in ("set presses abc", "set presses ", "set x nan", "set x 1e999", "act jmp", "act", "act type=" + "a" * 80):
        check(wrong(door.order, asked), f'what cannot be done is said: "{asked[:24]}"')
    check(door.order("look")["values"]["presses"] == 0, "and it changes nothing")
    door.order("set presses 7"), door.order("act stick0=nan=0"), door.order("step 3")
    now = door.order("look")["values"]
    check(now["presses"] == 7 and now["x"] == 640, "what is a number is put, and a stick without one does not move anybody", now)
    for _ in range(16):
        door.order("act ok")
    check("too many" in wrong(door.order, "act ok"), "more things than those that fit in a picture are said")
    door.order("step 1")
    door.process.stdin.write("look\n" * 300)
    door.process.stdin.flush()
    check(all(door.answer(20).get("ok") for _ in range(300)), "three hundred orders at once have three hundred answers")
    door.order("step 9300")  # what is asked for once: in Linux, without a graphics card, it takes that long
    before = memory(door.process)
    door.order("step 6000")
    grown = memory(door.process) - before
    check(grown < 15, "pictures that nobody looks at do not keep any memory", f"{grown:.0f} MB")
    mcp.stop()
    test = mcp.Game(BUILT / f"picture_test/picture_test{END}", False, "1280x720")
    try:
        test.order("step 1"), test.order("set where 0"), test.order("step 1")
        said = test.order("look")
        check(any("no number" in note for note in said["notes"]), "what is drawn nowhere is said, and the answer can still be read", said["notes"])
    finally:
        test.close()


def windows_of(process):
    """How many windows of a program can be seen, on Windows."""
    import ctypes
    from ctypes import wintypes
    user, found = ctypes.windll.user32, []

    def each(window, _):
        whose = wintypes.DWORD()
        user.GetWindowThreadProcessId(wintypes.HWND(window), ctypes.byref(whose))
        found.append(whose.value == process.pid and bool(user.IsWindowVisible(wintypes.HWND(window))))
        return True

    user.EnumWindows(ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)(each), 0)
    return sum(found)


def nobody_sees(t):
    """No test puts a window in front of whoever is using the computer, and a person who wants one is not interrupted."""
    blank = BUILT / f"examples/blank/blank/blank{END}"
    there = (blank.parent / "bench.txt").exists()
    for args in (["--bench", "0.3"], ["--shot", str(t / "a.png"), "--at", "60"], ["--sound", str(t / "a.wav"), "--at", "60"]):
        process, most = subprocess.Popen([str(blank), *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace"), 0
        while process.poll() is None:
            most = max(most, windows_of(process) if sys.platform == "win32" else 0)
            time.sleep(0.01)
        said = process.stdout.read()
        check(process.returncode == 0 and not most, f"{args[0]} opens no window", (process.returncode, most, said))
        if args[0] == "--bench":
            check("without a window" in said and int(re.search(r"(\d+) fps", said)[1]) > 5, "and it measures the same", said)
    if not there:
        (blank.parent / "bench.txt").unlink(missing_ok=True)
    open_one()
    check(not mcp.game.shown and (sys.platform != "win32" or not windows_of(mcp.game.process)), "nor does an agent, if nobody asks for it")
    mcp.game.shown = True  # as if it had been opened for a person, without putting it in front of anybody
    check("ask them" in wrong(open_one), "a game that a person has in front is not taken away")
    mcp.game.process.kill()
    mcp.game.process.wait(10)
    check("closed it" in wrong(mcp.the_game), "and if they close it, the agent is told")
    mcp.game = None


def names(t):
    """Two texts that say the same, and texts that do not fit, in a copy of hello with other words."""
    assets = t / "assets"
    shutil.copytree(ENGINE / "examples/hello/assets", assets)
    texts = (assets / "lang/en.txt").read_text(encoding="utf-8")

    def with_texts(**say):
        out = "\n".join(f"{k.strip()} = {say.get(k.strip(), v.strip())}" for k, v in (line.split("=", 1) for line in texts.splitlines() if "=" in line and not line.startswith("#")))
        (assets / "lang/en.txt").write_text(out + "\n", encoding="utf-8")
        mcp.game = mcp.Game(BUILT / f"examples/hello/hello/hello{END}", False, "1280x720", assets)
        mcp.game.folder = ENGINE
        return json.loads(mcp.play(["wait 1.5"], see=False)[0])

    now = with_texts(music_on="Same", music_off="Same", quit="Same")
    check(sum(x["says"] == "Same" for x in now["texts"]) == 2, "two buttons that say the same are two texts", now["texts"])
    said = json.loads(mcp.play(["press Same"], see=False)[0]) if mcp.game else {}
    check(any("2 buttons say that" in n for n in said.get("notes", [])), "and whoever presses one by what it says is told that there are two", said)
    mcp.stop()
    for letter in ("é", "日", "🐦"):
        long_one = "a" * 94 + letter + " and some more"
        now = with_texts(press=long_one)
        says = next(b["says"] for b in now["buttons"] if b["says"].startswith("aaa"))
        check("�" not in json.dumps(now, ensure_ascii=False) and long_one.startswith(says), f"a long text is not cut in the middle of {letter.encode('unicode_escape').decode()}", says)
        check(values(f"press {long_one}")["count"] == 1, "and it can be pressed by all of it")
        mcp.stop()
    now = with_texts(press="b" * 100 + " one", quit="b" * 100 + " two")
    check("use the number" in wrong(mcp.play, ["press " + "b" * 100 + " one"]), "two that begin the same are not taken one for the other")
    first = next(b["id"] for b in now["buttons"] if b["says"].startswith("bbb"))
    check(values(f"press {first}")["count"] == 1, "and by their number they can be")
    mcp.stop()
    check([p for p in mcp.tapped("type " + "é" * 60)] == ["type " + "é" * 25, "type " + "é" * 25, "type " + "é" * 10], "a long text is typed in several times, and no letter is cut")


def seen_and_heard(t):
    both = {at: rgba("--shot", "PICTURE", "--at", at)[1] for at in (1, 2)}
    _, picture, _ = rgba("--shot", "PICTURE", "--sound", "SOUND", "--at", 2)
    check(both[1] != both[2] and both[2] == picture, "the picture does not depend on whether the sound is also asked for")
    for which in ("music", "hello", "interface"):
        open_one(which)
        mcp.play(["wait 2"], see=False)
        mcp.game.order(f"shot {t / 'door.rgba'}")
        mcp.stop()
        check((t / "door.rgba").read_bytes() == rgba("--shot", "PICTURE", "--at", 2, which=which)[1], f"{which} is the same from the command line and for an agent")
    for at, frames in ((0, 0), (1, 48000), (2, 96000), (0.51, 24800)):
        heard = rgba("--sound", "SOUND", "--at", at, which="blank")[2]
        check(heard is not None and (len(heard) - 44) // 4 == frames, f"until the second {at} there are {frames} moments of sound", heard and (len(heard) - 44) // 4)
    open_one("blank", size="360x360")
    game = mcp.game
    game.order("step 7200"), game.order("act ok"), game.order("step 18")
    heard = json.loads(mcp.listen()[0])
    check(heard["loudest"] > 0.05 and heard["seconds"] == 120 and heard["something_starts_at"] and heard["something_starts_at"][-1] > 119, "after two minutes without listening, what is heard is the last of it, in order", heard)
    check(json.loads(mcp.listen()[0])["seconds"] == 0, "and then it begins again")
    mcp.stop()


def options(t):
    def loud(*do):
        open_one("blank")
        mcp.play([*do, "tap", "wait 0.4"], see=False)
        return json.loads(mcp.listen()[0])["loudest"]

    usual, none, half = loud(), loud("setting fx 0"), loud("setting fx 4")
    check(usual > 0.05 and none < 0.002 and 0.3 < half / usual < 0.8, "the volume of the effects is changed at once", (usual, none, half))
    open_one("music")
    mcp.play(["wait 1"], see=False)
    with_music = json.loads(mcp.listen()[0])["loudest"]
    mcp.play(["setting music 0", "wait 1.5"], see=False)
    mcp.listen()
    mcp.play(["wait 0.5"], see=False)
    check(with_music > 0.05 and json.loads(mcp.listen()[0])["loudest"] < 0.01, "and so is that of the music")

    def sides():
        mcp.play(["wait 1"], see=False)
        mcp.game.order(f"sound {t / 'sides.wav'}")
        s = array.array("h", (t / "sides.wav").read_bytes()[44:])
        return max(abs(a - b) for a, b in zip(s[0::2], s[1::2]))

    open_one("music")
    apart = sides()
    mcp.play(["setting mono 1", "step 2"], see=False)
    mcp.listen()
    check(apart > 100 and sides() <= 1, "and the same in both ears", apart)
    notes = json.loads(mcp.play(["setting nothing 1"], see=False)[0])["notes"]
    check(any("no setting" in n for n in notes) and not list(BUILT.glob("examples/music/music/settings.txt.tmp")), "one that does not exist is said")
    mcp.stop()


def measuring(t):
    open_one("music")
    mcp.measure(0.2)
    first = json.loads(mcp.listen()[0])["seconds"]
    values("step 32")
    mcp.game.order(f"shot {t / 'measured.rgba'}")
    second = json.loads(mcp.listen()[0])["seconds"]
    moment = mcp.game.order("look")["time"]
    open_one("music")
    values("step 64")
    mcp.game.order(f"shot {t / 'played.rgba'}")
    check(round(first, 2) == 0.53 and round(second, 2) == 0.53 and mcp.game.order("look")["time"] == moment, "the music also goes on while it is measured", (first, second, moment))
    check((t / "measured.rgba").read_bytes() == (t / "played.rgba").read_bytes(), "and what is seen after is the same as without measuring")
    mcp.stop()


    class Fake:
        shown, program, size, done = False, "fake", "1280x720", []

        def order(self, *_):  # what one does when the other does not: in each picture, 10 ms
            return {"vertices": 3, "thinks_ms": 5, "draws_ms": 5, "both_ms": 10, "thinks_ms_at_worst": 9, "draws_ms_at_worst": 9, "both_ms_at_worst": 10}

    real, mcp.game, mcp.the_game = mcp.the_game, Fake(), lambda: mcp.game
    said = mcp.measure(1)[0]
    mcp.game.size = "640x360"
    other = mcp.measure(1)[0]
    mcp.the_game, mcp.game = real, None
    check("10.00 ms" in said and "each hundred, 10.00" in said and "18" not in said, "how long a picture takes is not the sum of the slowest of two of them", said)
    check("last time" not in other, "and only the same size is compared")


def the_clock(t):
    def saved():
        open_one("interface")
        mcp.play(["wait 1.5", "press Play", "wait 1"], see=False)
        first = mcp.game.order("look")["buttons"][0]["id"]
        now = json.loads(mcp.play([f"press {first}", "wait 1", "press Play", "wait 1"], see=False)[0])
        mcp.stop()
        return [one["says"] for one in now["texts"]]

    said = saved()
    check(any(one.startswith("1/1/2027  12:00") for one in said), "in a test, a game is saved on a day that is always the same, and not on the one of the computer", said)
    check(said == saved(), "so that the same steps say the same, whatever time it is")


PARTS = [the_clock, which_game, release_or_debug, what_changed, how_it_got_there, waiting, captures, names, orders, nobody_sees, seen_and_heard, options, measuring]
if lost := set(sys.argv[1:]) - {part.__name__ for part in PARTS}:
    sys.exit(f"there is no part called {', '.join(sorted(lost))}")
for part in PARTS:
    if len(sys.argv) < 2 or part.__name__ in sys.argv[1:]:
        print(f"-- {part.__name__}")
        with tempfile.TemporaryDirectory() as t:
            try:
                part(pathlib.Path(t))
            finally:
                if mcp.game and mcp.game.process.poll() is None:
                    mcp.stop()
sys.exit(bool(bad))
