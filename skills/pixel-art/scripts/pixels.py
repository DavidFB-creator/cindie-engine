"""Draws pixel art from code, in the style of C-Indie Engine. It needs nothing but Python.

    from pixels import *

    a = Art(16, 16)
    a.shade(ball(10), 3, 4, GREEN)                   # a shape, lit from the top left and with a dark line around it
    a.rows(["#.#", "#.#"], 7, 7, {"#": INK})         # details, pixel by pixel
    sheet([[a, b], [c]], 16).save("assets/art/sheet.png")
    preview([a, b, c]).save("look.png")              # made bigger: look at it before going on
"""
import math
import pathlib
import struct
import zlib

CLEAR = (0, 0, 0, 0)


def colour(text):
    return (int(text[0:2], 16), int(text[2:4], 16), int(text[4:6], 16), 255)


INK = colour("131A3A")
# each one from light to dark
BLUE = [colour(c) for c in ("8FC0FF", "4B8BF5", "2A62D0", "1B3F94")]
RED = [colour(c) for c in ("FFB3A0", "FF5A4D", "C9303F", "8A1C38")]
YELLOW = [colour(c) for c in ("FFF3B0", "FFC93C", "E08A1E", "9A4F16")]
GREEN = [colour(c) for c in ("C8F7A8", "5FD068", "2C9A62", "1C5F52")]
PINK = [colour(c) for c in ("FFC2DA", "FF6F9C", "C93D7E", "7E2261")]
WHITE = [colour(c) for c in ("FFFFFF", "E9EEFA", "B9C3E4", "7A86B8")]
DARK = [colour(c) for c in ("6A74B0", "343F75", "232B57", "161C3F")]
# what is behind: from the top to the floor, all of them quiet, so that what matters can be seen over them. SKY is the one of the examples
PLACES = {
    "forest": [colour(c) for c in ("12312F", "174A3C", "1F6347", "2F7D4E", "4C9A57", "7DB868")],
    "desert": [colour(c) for c in ("5A3A5E", "8A4F63", "B96A5C", "D98C5F", "EBB06F", "F5D08F")],
    "sea": [colour(c) for c in ("0B2447", "103A63", "155480", "1D729B", "3295B3", "63BBC6")],
    "cave": [colour(c) for c in ("15121F", "1E1A2E", "2A243F", "383053", "483E68", "5A4E7F")],
    "snow": [colour(c) for c in ("4C6A92", "6A8BB0", "8BABC9", "AECADD", "CFE2EC", "E9F3F6")],
    "city": [colour(c) for c in ("0F1020", "191B33", "252849", "343A63", "474F80", "5E689E")],
    "candy": [colour(c) for c in ("7A5CA8", "9A74C2", "BC90D6", "DBAEE3", "F0CBE8", "FBE3EF")],
    "fire": [colour(c) for c in ("1C0E14", "33141B", "521B20", "772724", "9E3B2A", "C25A34")],
}
SKY = [colour(c) for c in ("1B1F5A", "2C2F80", "4A3F9F", "7A4FB0", "B45FB0", "E8799C", "FFA27F", "FFC98A")]


class Art:
    """A drawing: a grid of pixels."""

    def __init__(self, width, height):
        self.width, self.height, self.pixels = width, height, [CLEAR] * (width * height)

    def get(self, x, y):
        return self.pixels[y * self.width + x] if 0 <= x < self.width and 0 <= y < self.height else CLEAR

    def put(self, x, y, c):
        if 0 <= x < self.width and 0 <= y < self.height and c[3]:
            self.pixels[y * self.width + x] = c

    def box(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w):
                self.put(x + i, y + j, c)

    def shade(self, shape, x0, y0, tones, line=True):
        """A shape, lit from the top left, with a dark line around it."""

        def on(x, y):
            return 0 <= y < len(shape) and 0 <= x < len(shape[y]) and shape[y][x] != "."

        for y in range(-1, len(shape) + 1):
            for x in range(-1, max(map(len, shape)) + 1):
                if on(x, y):
                    top, left, low, right = on(x, y - 1), on(x - 1, y), on(x, y + 1), on(x + 1, y)
                    lit = not top or (not left and y < len(shape) * 0.6)
                    self.put(x0 + x, y0 + y, tones[0 if lit else 3 if not low else 2 if not right or not on(x, y + 2) else 1])
                elif line and (on(x + 1, y) or on(x - 1, y) or on(x, y + 1) or on(x, y - 1)):
                    self.put(x0 + x, y0 + y, INK)

    def rows(self, rows, x0, y0, colours):
        """Rows of text, with a colour for each letter."""
        for y, row in enumerate(rows):
            for x, c in enumerate(row):
                if c in colours:
                    self.put(x0 + x, y0 + y, colours[c])

    def paste(self, other, x0, y0):
        for y in range(other.height):
            for x in range(other.width):
                self.put(x0 + x, y0 + y, other.get(x, y))

    def bigger(self, times):
        out = Art(self.width * times, self.height * times)
        for y in range(out.height):
            for x in range(out.width):
                out.pixels[y * out.width + x] = self.pixels[y // times * self.width + x // times]
        return out

    def on(self, width, height, back=CLEAR):
        """The same, in the middle of something bigger."""
        out = Art(width, height)
        out.pixels = [back] * (width * height)
        out.paste(self, (width - self.width) // 2, (height - self.height) // 2)
        return out

    def png(self):
        raw = b"".join(b"\0" + bytes(v for p in self.pixels[y * self.width : (y + 1) * self.width] for v in p) for y in range(self.height))

        def piece(kind, data):
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

        size = struct.pack(">IIBBBBB", self.width, self.height, 8, 6, 0, 0, 0)
        return b"\x89PNG\r\n\x1a\n" + piece(b"IHDR", size) + piece(b"IDAT", zlib.compress(raw, 9)) + piece(b"IEND", b"")

    def save(self, *where):
        for path in map(pathlib.Path, where):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(self.png())


def ball(size):
    middle = (size - 1) / 2
    return ["".join("#" if (x - middle) ** 2 + (y - middle) ** 2 <= (size / 2) ** 2 - 0.2 else "." for x in range(size)) for y in range(size)]


def plate(width, height, cut):
    """A rectangle without its corners."""

    def out(x, y):
        a, b = min(x, width - 1 - x), min(y, height - 1 - y)
        return a + b < cut

    return ["".join("." if out(x, y) else "#" for x in range(width)) for y in range(height)]


def mirror(half, middle=True):
    """A shape from its left half: what is alive is nearly always the same on both sides. With middle, the last column is not repeated."""
    return [row + row[-2 if middle else -1 :: -1] for row in half]


def sheet(pictures, size=16):
    """Rows of drawings, each one in the middle of a square: what Sprite and TileSet read."""
    out = Art(size * max(map(len, pictures)), size * len(pictures))
    for y, row in enumerate(pictures):
        for x, one in enumerate(row):
            out.paste(one.on(size, size), x * size, y * size)
    return out


def preview(pictures, times=12, back=(SKY[3], SKY[0])):
    """Some drawings made bigger, over a light and a dark place. Under them, at the size of the game: as they will be seen, turned round, and without colours."""
    wide, high = sum(p.width + 2 for p in pictures) + 2, max(p.height for p in pictures) + 4
    out = Art(wide * times, high * times * len(back) + (high * 3 + 12))
    for k, c in enumerate(back):
        row = Art(wide, high)
        row.pixels = [c] * (wide * high)
        x = 2
        for p in pictures:
            row.paste(p, x, high - 2 - p.height)
            x += p.width + 2
        out.paste(row.bigger(times), 0, k * high * times)
    small = Art(wide, high)
    small.pixels = [back[0]] * (wide * high)
    x = 2
    for p in pictures:
        small.paste(p, x, high - 2 - p.height)
        x += p.width + 2
    turned, gray = Art(wide, high), Art(wide, high)
    turned.pixels = [small.get(wide - 1 - i % wide, i // wide) for i in range(wide * high)]
    gray.pixels = [(round(r * 0.3 + g * 0.59 + b * 0.11),) * 3 + (a,) for r, g, b, a in small.pixels]
    for k, row in enumerate((small, turned, gray)):
        out.paste(row.bigger(3), k * (wide * 3 + 6), len(back) * high * times + 6)
    return out
