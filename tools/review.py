"""Looks at a screen of a game and says what is wrong with it: texts that are cut, that are one over another or that cannot be read.

The engine knows which texts there are, where and in which colour, so nothing has to be guessed: only the pixels around the letters are
looked at. mcp.py does it with each picture that an agent asks for. To look at a game that is built, at its first screen:

    python tools/review.py path/of/the/program [second]
"""
import collections
import json
import math
import pathlib
import re
import struct
import subprocess
import sys
import tempfile

SMALL = 14  # design units: less than this is not read on a television, nor on a small console
BIG = 24  # from here, letters are told apart with less contrast
SOLID = 200  # opacity, from 0 to 255: with less, it may be coming in or going away
CUT = 4  # design units out of the screen that nobody notices
NEAR = 60  # how different two colours can be, from 0 to 441, and still be the same for this
MOST = 60  # texts that are looked at
PLAIN = 0.6  # how much of what is behind a text has to be the same for it to be on a plain place
OTHER = 120  # how far a colour is from being a mix of two others for it to be another one: the halo of what shines is not
ACROSS = 0.06  # how much of a piece can be of a colour that is neither that of the letters nor that of what is behind
EYES = {}
KEYS = re.compile(r"\b(space ?bar|space|enter|esc|escape|wasd|shift|ctrl|arrow keys|arrows|left click|right click|click)\b", re.I)
BUTTON = re.compile(r"\{[a-z_]+\}")
ORDER = re.compile(r"\b(press|hold|tap|hit|push|pulsa|mantén|prem|toca)\b", re.I)


def light(color):
    """Relative luminance, as in WCAG."""
    if color not in EYES:
        r, g, b = (c / 3294.6 if c <= 10 else ((c / 255 + 0.055) / 1.055) ** 2.4 for c in color)
        EYES[color] = 0.2126 * r + 0.7152 * g + 0.0722 * b
    return EYES[color]


def contrast(a, b):
    a, b = light(a), light(b)
    return (max(a, b) + 0.05) / (min(a, b) + 0.05)


def main_one(colors):
    """The colour that there is most of or, if no one stands out, as in a photo, the one in the middle of all."""
    alike = collections.defaultdict(list)
    for c in colors:
        alike[c[0] >> 4, c[1] >> 4, c[2] >> 4].append(c)
    most = max(alike.values(), key=len)
    if len(most) * 3 < len(colors):
        most = colors
    return tuple(sorted(c[i] for c in most)[len(most) // 2] for i in range(3))


class Picture:
    def __init__(self, path, view):
        data = pathlib.Path(path).read_bytes()
        self.w, self.h = struct.unpack("<II", data[:8])
        self.data, self.view, self.unit = data, view, self.w / view[2]

    def at(self, x, y):
        i = 8 + (y * self.w + x) * 4
        return self.data[i], self.data[i + 1], self.data[i + 2]

    def pixels_of(self, area):
        """The corners of an area of the design, in pixels, and only what is seen of it."""
        x, y = (area[0] - self.view[0]) * self.unit, (area[1] - self.view[1]) * self.unit
        return max(0, int(x)), max(0, int(y)), min(self.w, math.ceil(x + area[2] * self.unit)), min(self.h, math.ceil(y + area[3] * self.unit))


def between(c, ink, back):
    """How far a colour is from being a mix of the letters and of what is behind, which is what the soft edges are."""
    way = [b - a for a, b in zip(ink, back)]
    long = sum(w * w for w in way) or 1
    part = min(1, max(0, sum((v - a) * w for v, a, w in zip(c, ink, way)) / long))
    return sum(abs(v - a - w * part) for v, a, w in zip(c, ink, way))


def how_it_reads(picture, text):
    """How a text is seen, in pieces: how many of them, how many have no letters that can be told apart, the worst contrast of one with what
    is right beside its letters, and how many have something else across them."""
    x0, y0, x1, y1 = picture.pixels_of(tight(text["area"]))
    ink = tuple(text["color"][:3])
    if text["color"][3] < SOLID:  # it is seen mixed with what is behind
        back, part = main_one([picture.at(x, y) for y in range(y0, y1, 2) for x in range(x0, x1, 2)] or [ink]), text["color"][3] / 255
        ink = tuple(round(b + (a - b) * part) for a, b in zip(ink, back))
    many = max(1, round((x1 - x0) / max((y1 - y0) * 0.9, 8)))  # as wide as high, more or less, and none left over at the end
    edges = [x0 + (x1 - x0) * i // many for i in range(many + 1)]
    lost, pieces, worst, everything, kept = 0, 0, None, [], []
    for left, right in zip(edges, edges[1:]):
        beside, inks, others = [], 0, []
        for y in range(y0, y1, max(1, (y1 - y0) // 14)):
            row = [picture.at(x, y) for x in range(left, right)]
            near = [abs(c[0] - ink[0]) + abs(c[1] - ink[1]) + abs(c[2] - ink[2]) < NEAR for c in row]
            inks += sum(near)
            others += [c for c, is_ink in zip(row, near) if not is_ink]
            for i, c in enumerate(row):  # what is three or four pixels away from a letter: closer than that, it is its soft edge
                if not near[i] and not any(near[max(i - 2, 0) : i + 3]) and any(near[k] for k in (i - 4, i - 3, i + 3, i + 4) if 0 <= k < len(row)):
                    beside.append(c)
        if any(ord(c) >= 0x2E80 for c in text["says"]):  # in the letters of the East all is edge: what is behind is what is around them
            beside = [picture.at(x, y) for x in range(left, right) for y in (max(y0 - 3, 0), min(y1 + 2, picture.h - 1))]
        count = inks + len(others)
        if not count:
            continue
        pieces += 1
        if inks > 0.72 * count:  # no letter fills that much of its place: what is behind has its same colour
            lost += 1
        elif inks > 0.02 * count and beside:
            back = main_one(beside)
            now = contrast(ink, back)
            worst = now if worst is None else min(worst, now)
            everything += beside
            kept.append((others, count))
    crossed = 0
    if everything:
        back = main_one(everything)
        if sum(sum(abs(a - b) for a, b in zip(c, back)) < NEAR for c in everything) > PLAIN * len(everything):
            # on a plain place all of it reads the same, and what is of another colour does not belong there
            worst = contrast(ink, back)
            over = [([c for c in others if between(c, ink, back) > OTHER], count) for others, count in kept]
            every = [c for some, _ in over for c in some]
            thing = main_one(every) if every else back
            alike = sum(sum(abs(a - b) for a, b in zip(c, thing)) < NEAR for c in every)
            if alike > 0.4 * len(every) and sum(abs(a - b) for a, b in zip(thing, back)) > 200:  # a thing has a colour, and a glow has all of them; a dim line behind bothers nobody
                crossed = sum(len(some) > ACROSS * count for some, count in over)
    return pieces, lost, worst, crossed


def shared(a, b):
    """How much of the smaller one is over the other."""
    w = min(a[0] + a[2], b[0] + b[2]) - max(a[0], b[0])
    h = min(a[1] + a[3], b[1] + b[3]) - max(a[1], b[1])
    return w * h / max(1, min(a[2] * a[3], b[2] * b[3])) if w > 0 and h > 0 else 0


def tight(area):
    """Only the letters, without the air above and below."""
    return [area[0], area[1] + area[3] * 0.18, area[2], area[3] * 0.64]


def short(says):
    says = says.replace("\n", " ")
    return f'"{says[:40]}…"' if len(says) > 41 else f'"{says}"'


def faint(screen):
    """The texts that are half transparent. If the next time they are the same, they are not coming in: they are like that."""
    return {(t["says"], t["color"][3]) for t in screen["drawn"] if 60 < t["color"][3] < SOLID}


def names_keys(says):
    """Does a text say which key has to be pressed? With a gamepad in the hands it would be a lie. A word alone is a key that is drawn, and one among
    others can be a name, such as that of a place in space."""
    found = KEYS.findall(says)
    return len(says.split()) > 1 and (len(found) > 1 or (len(found) == 1 and ORDER.search(says) is not None))


def look(screen, path, before=()):
    """What is wrong with a screen, from the most to the least important. screen is what the door answers to inspect, and before, what was
    faint() the last time."""
    view, bad = screen["view"], []
    picture = Picture(path, view)
    texts = [t for t in screen["drawn"] if (t["color"][3] >= SOLID or (t["says"], t["color"][3]) in before) and t["says"].strip() and not t.get("under")][:MOST]  # what is coming in or going away is not looked at
    seen = []
    for text in texts:
        area, name = text["area"], short(text["says"])
        out = {
            "on the left": view[0] - area[0], "on the right": area[0] + area[2] - view[0] - view[2],
            "at the top": view[1] - tight(area)[1], "at the bottom": tight(area)[1] + tight(area)[3] - view[1] - view[3],
        }  # fmt: skip
        if out["on the left"] >= area[2] or out["on the right"] >= area[2] or max(out["at the top"], out["at the bottom"]) >= area[3] * 0.64:
            continue  # all of it is out: it is somewhere else in the world
        for side, much in out.items():
            if much > (CUT if text["plain"] else 0.15 * text["size"]):  # around what is turned there are corners with nothing in them
                bad.append((0, f"{name} is cut {side}: {much:.0f} units of it are out of the screen"))
        if text["plain"]:
            pieces, lost, worst, across = how_it_reads(picture, text)
            if worst is None and not lost:
                continue  # there is something over it: it is not there now
            enough = 3 if text["size"] >= BIG else 4.5
            if lost > 0.4 * pieces or worst is None:
                bad.append((0, f"{name} is not seen: it has the same colour as what is behind"))
            elif lost:
                bad.append((0, f"part of {name} is not seen: there, what is behind has the same colour"))
            elif across:
                bad.append((1, f"something is drawn across {name}: leave a gap between them"))
            elif worst < enough - 0.2:  # the edges of small letters are soft, and it is never exact
                bad.append((1 if worst < 3 else 3, f"{name} is hard to read: its contrast with what is behind is {worst:.1f}, and {enough} is the least"))
        if text["plain"] and BUTTON.search(text["says"]):
            bad.append((1, f"{name} is seen with its brackets, and not as a button: draw it with prompt_text()"))
        if names_keys(text["says"]):
            bad.append((2, f"{name} says a key by its name: draw it with prompt_text() and {{ok}}, {{move}}..., and it is right with any gamepad"))
        if text["size"] < SMALL - 0.5:
            bad.append((2, f"{name} is too small: {text['size']:.0f}, and {SMALL} is the least"))
        seen.append(text)
    for i, one in enumerate(seen):  # those that are turned are nearly always things on top of others, such as cards in a hand
        for other in seen[i + 1 :]:
            if one["plain"] and other["plain"] and one["says"] != other["says"] and shared(tight(one["area"]), tight(other["area"])) > 0.1:
                bad.append((0, f"{short(one['says'])} and {short(other['says'])} are one over the other"))
    for button in screen["buttons"]:
        x, y, w, h = (button[k] for k in "xywh")
        for text in seen:
            a = text["area"]
            inside = x <= a[0] + a[2] / 2 <= x + w and y <= a[1] + a[3] / 2 <= y + h
            if inside and text["says"] == button["says"] and a[2] > w - 6:
                bad.append((1, f"{short(text['says'])} does not fit in its button: it is {a[2]:.0f} wide, and the button {w:.0f}"))
    out = []
    for _, says in sorted(bad, key=lambda b: b[0]):
        if says not in out:
            out.append(says)
    return out


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    program = pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as t:
        file = pathlib.Path(t) / "seen.rgba"
        steps = int(float(sys.argv[2]) * 60) if len(sys.argv) > 2 else 90
        said = subprocess.run([str(program), "--door", "hidden"], cwd=program.parent, input=f"step {steps}\ninspect {file}\nstep 20\ninspect {file}\nquit\n", capture_output=True, text=True, encoding="utf-8").stdout
        first, screen = (j for j in map(json.loads, said.splitlines()) if "drawn" in j)
        bad = look(screen, file, faint(first))
    print("\n".join(bad) or "nothing wrong has been found")
    sys.exit(bool(bad))


if __name__ == "__main__":
    main()
