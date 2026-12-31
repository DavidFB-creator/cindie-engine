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


def sheet(pictures, size=16):
    """Rows of drawings, each one in the middle of a square: what Sprite and TileSet read."""
    out = Art(size * max(map(len, pictures)), size * len(pictures))
    for y, row in enumerate(pictures):
        for x, one in enumerate(row):
            out.paste(one.on(size, size), x * size, y * size)
    return out


def preview(pictures, times=12, back=SKY[3]):
    """Some drawings, one beside the other and made bigger, to look at them."""
    out = Art(sum(p.width + 2 for p in pictures) + 2, max(p.height for p in pictures) + 4)
    out.pixels = [back] * (out.width * out.height)
    x = 2
    for p in pictures:
        out.paste(p, x, 2)
        x += p.width + 2
    return out.bigger(times)
