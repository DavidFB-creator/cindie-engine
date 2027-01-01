"""Tests of what looks at the screens: with some made up, that it finds what is wrong and nothing else; and that our examples can be read."""
import pathlib
import struct
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402
import review  # noqa: E402

bad = 0
WHITE, INK, GREEN = (255, 255, 255), (20, 26, 58), (42, 111, 98)


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


class Screen:
    """A screen of 400 x 200, with letters that are bars."""

    def __init__(self, back):
        self.pixels = [[back] * 400 for _ in range(200)]
        self.said = {"view": [0, 0, 400, 200], "drawn": [], "buttons": []}

    def box(self, x, y, w, h, color):
        for row in self.pixels[max(y, 0) : y + h]:
            for i in range(max(x, 0), min(x + w, 400)):
                row[i] = color

    def text(self, says, x, y, size, color, plain=True):
        wide = len(says) * size // 2
        for i in range(0, wide, size // 2):
            self.box(x + i + 2, y - size // 3, max(size // 8, 2), size * 2 // 3, color)
        self.said["drawn"].append({"says": says, "area": [x, y - size * 0.55, wide, size * 1.1], "size": size, "color": [*color, 255], "plain": plain})
        return wide

    def look(self, before=()):
        with tempfile.TemporaryDirectory() as t:
            file = pathlib.Path(t) / "a.rgba"
            file.write_bytes(struct.pack("<II", 400, 200) + b"".join(bytes((*c, 255)) for row in self.pixels for c in row))
            return review.look(self.said, file, before)


def finds(what, words, *do, back=WHITE):
    screen = Screen(back)
    for name, *args in do:
        getattr(screen, name)(*args)
    said = screen.look()
    check(len(said) == 1 and words in said[0] if words else not said, what + ("" if not said or words else f": {said}") + (f": {said}" if words and (len(said) != 1 or words not in said[0]) else ""))


check(abs(review.contrast(WHITE, (0, 0, 0)) - 21) < 0.01 and abs(review.contrast((119, 119, 119), WHITE) - 4.48) < 0.01, "contrast is that of WCAG")
finds("dark over light is read", "", ("text", "Continue", 40, 100, 30, INK))
finds("and light over dark", "", ("text", "Continue", 40, 100, 20, WHITE), back=GREEN)
finds("white over white is not", "is not seen", ("text", "Continue", 40, 100, 30, WHITE))
finds("nor where there is something of the same colour behind", "part of", ("box", 100, 60, 45, 80, WHITE), ("text", "Continue", 40, 100, 30, WHITE), back=GREEN)
finds("grey over white, badly", "hard to read", ("text", "Continue", 40, 100, 20, (160, 160, 160)))
finds("something that is drawn over a letter", "across", ("text", "Breakfast", 40, 100, 30, INK), ("box", 150, 90, 14, 20, (233, 196, 106)))
finds("and something that covers its lower half", "across", ("text", "Breakfast", 40, 100, 30, INK), ("box", 0, 102, 400, 60, (233, 106, 60)))
finds("what is covered whole is not there", "", ("text", "Continue", 40, 100, 30, INK), ("box", 0, 60, 400, 80, GREEN))
finds("what does not fit in the screen", "cut on the right", ("text", "Continue", 330, 100, 30, INK))
finds("what is wholly out is somewhere else", "", ("text", "Continue", 500, 100, 30, INK))
finds("too small", "too small", ("text", "Continue", 40, 100, 10, INK))
finds("two texts in the same place", "one over the other", ("text", "Continue", 40, 100, 30, INK), ("text", "Options", 60, 104, 30, INK))
finds("a key that is said by its name", "draw it with prompt_text()", ("text", "Press Space to jump", 40, 100, 30, INK))
finds("a button that has been left as letters", "with its brackets", ("text", "{ok} to jump", 40, 100, 30, INK))
finds("but not one that is drawn, nor a name", "", ("text", "Space", 40, 60, 30, INK), ("text", "Space Pirates", 40, 130, 30, INK))
finds("two cards in a hand are not a mistake", "", ("text", "Continue", 40, 100, 30, INK, False), ("text", "Options", 60, 104, 30, INK, False))
screen = Screen(WHITE)
screen.text("Continue", 40, 100, 20, (190, 190, 190))
screen.said["drawn"][0]["color"] = [60, 60, 60, 90]
check(screen.look() == [], "what is half transparent may be coming in")
check("hard to read" in "".join(screen.look(review.faint(screen.said))), "but if it is still the same later, it is like that")
screen = Screen(WHITE)
wide = screen.text("New game", 40, 100, 30, INK)
screen.said["buttons"] = [{"id": 1, "says": "New game", "x": 50, "y": 80, "w": wide - 20, "h": 40}]
check("does not fit" in "".join(screen.look()), "a text that is wider than its button")


def example(job):
    name, before = job
    end = ".exe" if sys.platform == "win32" else ""
    game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/{name}/{name}/{name}{end}", False, "1280x720")
    try:
        with tempfile.TemporaryDirectory() as t:
            for order in before:
                game.order(order)
            first = review.faint(game.order(f"inspect {t}/a.rgba"))
            game.order("step 20")
            return name, " ".join(before), review.look(game.order(f"inspect {t}/a.rgba"), f"{t}/a.rgba", first)
    finally:
        game.close()


jobs = [(p.parent.name, ["step 150"]) for p in sorted((ENGINE / "examples").glob("*/main.c"))]
jobs += [("menus", [f"set menu {i}", "step 150"]) for i in range(1, 6)] + [("tag", ["step 30", "press Open a room", "step 90"])]
with ThreadPoolExecutor(4) as pool:
    for name, before, said in pool.map(example, jobs):
        check(not said, f"{name} can be read, after {before}" + "".join(f"\n     {one}" for one in said))
sys.exit(bool(bad))
