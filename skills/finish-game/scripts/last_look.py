"""The last look at a game, before saying that it is done: it does what nobody does the last day, because they think that they already have.

    python scripts/last_look.py path/of/the/game            # some minutes
    python scripts/last_look.py path/of/the/game --quick    # one, while it is still being made

It builds it, plays its tests, opens it at the sizes of other screens and in all its languages, presses each button of the first screen, and
plays it with somebody who presses anything. Then it says what is wrong, and what only a person can tell. It changes nothing in the game.
"""
import json
import pathlib
import random
import re
import sys

ENGINE = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

SIZES = ("1280x800", "1000x700", "2560x1080")
TALL = "540x960"
ENOUGH_MS = 8  # half of the time that there is for a picture: the computer of whoever plays can be slower than this one
LOUD, QUIET = 0.98, 0.002
WAYS = ("hold right", "hold left", "hold up", "hold down", "hold nothing")
wrong = []


def told(ok, what, more=""):
    print(("ok    " if ok else "LOOK  ") + what + (f": {more}" if more else ""), flush=True)
    if not ok:
        wrong.append(what)
    return ok


def texts_of(answer):
    """What is said apart from the picture: the values, and what cannot be read."""
    said = [a for a in answer if isinstance(a, str)]
    now = json.loads(said[0])
    return now, [line[2:] for a in said[1:] if a.startswith("Look at this") for line in a.splitlines()[1:]]


def opens(folder, size="1280x720", *do):
    mcp.start(str(folder), size=size)
    return texts_of(mcp.play([*do, "wait 1.5"]))


def says_of(now):
    return [b["says"] or str(b["id"]) for b in now.get("buttons", [])]


def built(folder):
    try:
        while "still being built" in (says := mcp.build(str(folder))[0]):
            pass
    except mcp.Wrong as e:
        told(False, "it is not built", str(e)[:600])
        return False
    told("But look at this" not in says, "it is built without warnings")
    told("the same code is written again" not in says, "nothing is written twice")
    told("It still looks like" not in says, "it does not look like an example")
    return True


def planned(folder):
    plan = folder / "PLAN.md"
    if not plan.exists():
        return
    text = plan.read_text(encoding="utf-8", errors="replace")
    lacks, _, (done, asked) = mcp.check_plan.look(text, mcp.check_plan.played_in(folder) or [], mcp.code_of(folder))
    left = mcp.check_plan.not_seen(text)
    told(not lacks and not left, f"of PLAN.md, {done} of {asked} things have been seen", "; ".join([*lacks, *left][:3]))


def tested(folder):
    if not list((folder / "tests").glob("*.json")):
        told(False, "it has no tests", "save_test keeps what works")
        return
    try:
        mcp.run_tests(str(folder))
        told(True, "its tests are still right")
    except mcp.Wrong as e:
        told(False, "some tests are not right any more", str(e)[:400])


def on_other_screens(folder, quick):
    languages = sorted(p.stem for p in (folder / "assets/lang").glob("*.txt")) or ["en"]
    tall = any("tall = true" in f.read_text(encoding="utf-8", errors="replace") for f in mcp.repeats.files_of(folder))
    bad = {}
    for size in ("1280x720", *(() if quick else SIZES), *((TALL,) if tall else ())):
        for language in languages:
            for one in opens(folder, size, f"language {language}")[1]:
                bad.setdefault(one, f"{size}, {language}")
    told(not bad, f"the first screen is read at {'one size' if quick else 'any size'} and in {len(languages)} languages", "".join(f"\n        {where}: {one}" for one, where in list(bad.items())[:6]))


def each_button(folder):
    """Each button of the first screen does something, what comes out is read, and one can come back."""
    first, _ = opens(folder)
    names, dead, lost, unread = says_of(first), [], [], []
    told(bool(names) or bool(first.get("texts")), "the first screen says something")
    for name in dict.fromkeys(names):
        before, _ = opens(folder)
        if name not in says_of(before):
            continue
        try:
            now, bad = texts_of(mcp.play([f"press {name}", "wait 1.2"]))
        except mcp.Wrong as e:
            if "code 0" not in str(e):
                told(False, f"{name} closes the game", str(e)[:200])
            continue  # it was the button to leave
        unread += [f"{name}: {one}" for one in bad]
        if (now.get("buttons"), now.get("texts"), now.get("values")) == (before.get("buttons"), before.get("texts"), before.get("values")):
            dead.append(name)
        elif now.get("buttons"):  # a screen with buttons: going back has to take one out of it
            try:
                back, _ = texts_of(mcp.play(["back", "wait 1.2"], see=False))
                if says_of(back) == says_of(now) != says_of(before):
                    lost.append(name)
            except mcp.Wrong:
                lost.append(f"{name}, where going back closes the game")
    told(not dead, "all its buttons do something", ", ".join(dead))
    told(not lost, "going back takes one out of each screen", ", ".join(lost))
    told(not unread, "what comes after each button is read", "".join(f"\n        {one}" for one in unread[:6]))


def anything(seed, now):
    """What somebody who does not look would do."""
    can = ["tap", "tap", "ok", "let go", "back", "pause", *WAYS, *(f"tap {c}" for c in now.get("controls", []))]
    can += [f"press {name}" for name in says_of(now)]
    return [seed.choice(can), f"step {seed.randint(1, 40)}"]


def breaks(folder, seeds, seconds):
    """Somebody presses anything. It does not have to be played well: it has to go on working."""
    fell, broken, done = [], set(), []
    for number in range(seeds):
        seed, now = random.Random(number), opens(folder)[0]
        gone, done = 0, []
        while gone < seconds:
            do = anything(seed, now)
            done += do
            gone += int(do[1].split()[1]) / 60
            try:
                now = texts_of(mcp.play(do, see=False))[0]
            except mcp.Wrong as e:
                if "code 0" in str(e):  # it has pressed the button to leave, and that is right
                    now = opens(folder)[0]
                    done = []
                elif "closed on its own" in str(e) or "did not answer" in str(e):
                    fell.append(f"{str(e)[:90]}. The last that was done: {', '.join(done[-12:])}")
                    break
                continue  # the button was not there any more
            broken |= {name for name, value in now.get("values", {}).items() if value is None}
        if fell:
            break
    told(not fell, f"pressing anything for {seeds * seconds} s does not break it", fell[0] if fell else "")
    told(not broken, "no number of the game gets lost", f"{', '.join(sorted(broken))} ends up being no number at all" if broken else "")
    if fell:
        return
    heard = json.loads(mcp.listen()[0])
    told(QUIET < heard["loudest"] < LOUD, "it is heard, and it is not too loud", "" if QUIET < heard["loudest"] < LOUD else f"the loudest is {heard['loudest']}")
    ms = [float(n) for n in re.findall(r"takes ([\d.]+) ms|each hundred, ([\d.]+)\.", mcp.measure(1)[0]) for n in n if n]
    told(ms[0] < ENOUGH_MS, f"each picture takes {ms[0]:.1f} ms here", "" if ms[0] < ENOUGH_MS else "read_docs with performance")


def files(folder):
    code = "\n".join(f.read_text(encoding="utf-8", errors="replace") for f in mcp.repeats.files_of(folder))
    unused = [f"{p.parent.name}/{p.name}" for where in ("art", "sfx", "music", "maps") for p in (folder / "assets" / where).glob("*.*") if not re.search(rf'["/]{re.escape(re.sub(r"[-_]?[0-9]+$", "", p.stem))}', code)]
    told(not unused, "all its files are used", ", ".join(unused[:8]))
    icon = folder / "assets/art/icon.png"
    told(not icon.exists() or icon.read_bytes() != (ENGINE / "examples/blank/assets/art/icon.png").read_bytes(), "it has an icon of its own", "")
    told(".id = \"dev.cindie." not in code, "its .id is its own", "")
    credits = folder / "assets/open/CREDITS.md"
    told(credits.exists(), "it says where what is not its own comes from", "" if credits.exists() else "assets/open/CREDITS.md is missing")


def main():
    sys.stdout.reconfigure(encoding="utf-8")  # a game can speak any language
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 1 or not pathlib.Path(args[0], "CMakeLists.txt").exists():
        sys.exit(__doc__)
    folder, quick = pathlib.Path(args[0]).resolve(), "--quick" in sys.argv
    log = folder / mcp.check_plan.PLAYED
    kept = log.read_bytes() if log.exists() else None  # what is played here is not of whoever makes the game
    try:
        if built(folder):
            planned(folder)
            tested(folder)
            on_other_screens(folder, quick)
            each_button(folder)
            breaks(folder, 1 if quick else 3, 30 if quick else 60)
            files(folder)
    except mcp.Wrong as e:
        told(False, "it could not go on", str(e)[:400])
    finally:
        if mcp.game and mcp.game.process.poll() is None:
            mcp.stop()
        if kept is not None:
            log.write_bytes(kept)
        elif log.exists():
            log.unlink()
    print(f"\n{len(wrong)} things to look at." if wrong else "\nNothing is wrong of what a program can see.")
    print("Only a person can tell: whether it is fun, whether it is understood without help, how it feels in the hands, and how it sounds.")
    sys.exit(bool(wrong))


if __name__ == "__main__":
    main()
