"""Plays a game and counts its flashes, which can give a seizure if there are more than three in a second.

    python flashes.py /path/to/my-game "press Play" "wait 2" --seconds 5 --hold "hold 1 0"

What comes first is done to get to the worst moment, in the words of the tool play. Then it looks at each picture for some seconds.
A flash is a part of the screen that gets brighter and darker again, or the other way round, by a tenth of all the light that there can be.
It is the rule of the web (WCAG 2.3.1), which looks at pieces of 3 % of the screen: somebody who walks by is not a flash, and a big blow is. It is not a medical test, and promises nothing.
"""
import argparse
import pathlib
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[3] / "tools"))
import mcp  # noqa: E402

ACROSS, DOWN, EACH = 8, 4, 8  # the parts of the screen, and how many points of each one are looked at, each way
CHANGE, DARK, MOST = 0.1, 0.8, 3  # what counts as a change, how dark its darker side has to be, and the flashes in a second
LINEAR = [(v / 255 / 12.92 if v <= 10 else ((v / 255 + 0.055) / 1.055) ** 2.4) for v in range(256)]


def lights(data, width, height):
    """How much light each part of a picture gives, from 0 to 1."""
    out = []
    for j in range(DOWN):
        for i in range(ACROSS):
            total = 0
            for b in range(EACH):
                for a in range(EACH):
                    at = (int((j + (b + 0.5) / EACH) * height / DOWN) * width + int((i + (a + 0.5) / EACH) * width / ACROSS)) * 4
                    total += 0.2126 * LINEAR[data[at]] + 0.7152 * LINEAR[data[at + 1]] + 0.0722 * LINEAR[data[at + 2]]
            out.append(total / EACH**2)
    return out


def changes(values):
    """When one part gets clearly brighter or darker than it was the last time that it turned."""
    out, low, high, way = [], values[0], values[0], 0
    for when, v in enumerate(values):
        low, high = min(low, v), max(high, v)
        if way <= 0 and v - low >= CHANGE and low < DARK:
            way, low, high = 1, v, v
            out.append(when)
        elif way >= 0 and high - v >= CHANGE and v < DARK:
            way, low, high = -1, v, v
            out.append(when)
    return out


def worst(films):
    """Of some parts, each with its light in each step: the most flashes in a second, in which part, and when."""
    best = (0, 0, 0)
    for part, values in enumerate(films):
        turns = changes(values)
        for first in range(len(turns)):
            count = sum(1 for t in turns[first:] if t - turns[first] < 60) // 2  # two changes are one flash
            best = max(best, (count, part, turns[first]))
    return best


def main():
    p = argparse.ArgumentParser(description="Counts the flashes of a game")
    p.add_argument("game")
    p.add_argument("do", nargs="*", help="what to do first")
    p.add_argument("--hold", action="append", default=[], help="what is being done while it looks")
    p.add_argument("--seconds", type=float, default=5)
    p.add_argument("--which", help="which program, if the folder makes several")
    o = p.parse_args()
    try:
        mcp.start(o.game, which=o.which)
        mcp.do_all(o.do + o.hold)
        films = [[] for _ in range(ACROSS * DOWN)]
        with tempfile.TemporaryDirectory() as t:
            file = pathlib.Path(t) / "seen.rgba"
            for _ in range(round(o.seconds * 60)):
                mcp.game.order("step 1")
                mcp.game.order(f"inspect {file}")
                data = file.read_bytes()
                width, height = int.from_bytes(data[:4], "little"), int.from_bytes(data[4:8], "little")
                for film, light in zip(films, lights(memoryview(data)[8:], width, height)):
                    film.append(light)
        mcp.stop()
    except mcp.Wrong as wrong:
        sys.exit(str(wrong))
    count, part, when = worst(films)
    if count > MOST:
        print(f"BAD {count} flashes in a second, {when / 60:.1f} s after beginning to look, around {(part % ACROSS + 0.5) * 1280 / ACROSS:.0f}, {(part // ACROSS + 0.5) * 720 / DOWN:.0f}. {MOST} at most: one each 0.34 s. A screen that shakes a lot over strong contrasts counts too")
    else:
        print(f"ok  {count} flashes in the worst second. Is it the worst moment of the game?")
    return count > MOST


if __name__ == "__main__":
    sys.exit(main())
