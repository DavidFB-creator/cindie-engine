"""Draws all the art of the engine and of its examples, pixel by pixel: python art/sprites.py

Shapes are written as rows of text, or worked out, and shade() lights them from the top left and puts a dark line around them: that is
what makes all of them look as if they were from the same place. It needs nothing but Python.
"""
import math
import pathlib
import struct
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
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
        for path in where:
            (ROOT / path).parent.mkdir(parents=True, exist_ok=True)
            (ROOT / path).write_bytes(self.png())


def ball(size):
    middle = (size - 1) / 2
    return ["".join("#" if (x - middle) ** 2 + (y - middle) ** 2 <= (size / 2) ** 2 - 0.2 else "." for x in range(size)) for y in range(size)]


def plate(width, height, cut):
    """A rectangle without its corners."""

    def out(x, y):
        a, b = min(x, width - 1 - x), min(y, height - 1 - y)
        return a + b < cut

    return ["".join("." if out(x, y) else "#" for x in range(width)) for y in range(height)]


BIG_C = "..#########.. .###########. ############# #####...##### ####.....#### ####......... ####......... ####......... ####.....#### #####...##### ############# .###########. ..#########..".split()
SMALL_C = ".####. ###### ##..## ##.... ##.... ##..## ###### .####.".split()


def logo():
    a = Art(15, 15)
    a.shade(BIG_C, 1, 1, BLUE)
    for x, y in ((4, 2), (5, 2), (3, 3)):
        a.put(x, y, WHITE[0])
    return a


def joystick():
    a = Art(22, 24)
    a.shade(plate(20, 11, 2), 1, 12, BLUE)
    a.shade(plate(8, 3, 1), 7, 10, DARK)
    a.shade(["###"] * 4, 9, 8, WHITE)
    a.shade(ball(8), 7, 1, RED)
    a.rows(["##", "#."], 9, 2, {"#": WHITE[0]})
    a.rows(SMALL_C, 8, 14, {"#": WHITE[0]})
    a.shade(ball(3), 16, 14, YELLOW, False)
    a.shade(ball(3), 16, 18, GREEN, False)
    return a


def gamepad():
    shape = "...######......######... ..########....########.. .######################. .######################. ######################## ######################## ######################## ######################## ######################## ######################## ########........######## #######..........####### ######............###### .####..............####.".split()
    a = Art(26, 16)
    a.shade(shape, 1, 1, BLUE)
    a.rows([".##.", ".##.", "####", "####", ".##.", ".##."], 4, 4, {"#": INK})
    a.rows(SMALL_C, 10, 3, {"#": WHITE[0]})
    a.shade(ball(3), 18, 3, RED, False)
    a.shade(ball(3), 20, 7, YELLOW, False)
    return a


GHOST = "....####.... ..########.. .##########. .##########. ############ ############ ############ ############ ############ ############ ############ ############ ###.####.### .#...##...#.".split()


def ghost(step=0):
    a = Art(14, 16)
    rows = GHOST[:12] + (["###.####.###", ".#...##...#."] if step == 0 else ["##.####.####", "#...##...##."])
    a.shade(rows, 1, 1, WHITE)
    a.rows(["#..#", "#..#", "#..#"], 5, 5, {"#": INK})
    a.rows(["#....#"], 4, 9, {"#": PINK[1]})
    a.rows(["##"], 6, 9, {"#": INK})
    return a


def coin(turn):
    a, wide = Art(12, 12), (10, 8, 4, 8)[turn]
    shape = ["".join(r[round(i * 10 / wide)] if round(i * 10 / wide) < 10 else "." for i in range(wide)) for r in ball(10)]
    a.shade(shape, 1 + (10 - wide) // 2, 1, YELLOW)
    if wide > 4:
        a.box(5, 3, 2, 6, YELLOW[2])
        a.box(5, 3, 1, 6, YELLOW[0])
    return a


def bomb():
    a = Art(14, 16)
    a.shade(ball(11), 1, 4, DARK)
    a.rows(["##", "#."], 4, 6, {"#": WHITE[0]})
    a.shade(["###"], 7, 3, WHITE)
    a.rows([".#.", "#.#"], 9, 0, {"#": YELLOW[2]})
    a.rows(["#"], 12, 1, {"#": RED[1]})
    a.put(12, 0, YELLOW[0])
    return a


def heart():
    a = Art(11, 10)
    a.shade([".##...##.", "####.####", "#########", "#########", ".#######.", "..#####..", "...###...", "....#...."], 1, 1, RED)
    a.put(3, 2, WHITE[0])
    return a


def cloud():
    a = Art(34, 13)
    a.rows(["...........######.............", "........############..####.....", ".....#####################....", "...#########################..", ".#############################", "##############################", "##############################", ".############################."], 1, 2, {"#": (255, 255, 255, 255)})
    a.rows([".############################."], 1, 9, {"#": WHITE[2]})
    return a


def face(tones):
    a = Art(18, 18)
    a.shade(ball(16), 1, 1, tones)
    a.rows(["##.....##", "##.....##", "##.....##"], 4, 5, {"#": INK})
    a.rows(["#.......#", ".#.....#.", "..#####.."], 4, 10, {"#": INK})
    a.rows(["##"], 4, 3, {"#": WHITE[0]})
    return a


def dusk(a, x0, y0, width, height, bands=8):
    """The sky when the sun goes down: its colours mix in chess squares."""
    for y in range(height):
        at = y / height * bands
        k = min(int(at), bands - 1)
        for x in range(width):
            next_one = at - k > 0.72 and (x + y) % 2 == 0
            a.put(x0 + x, y0 + y, SKY[min(k + next_one, bands - 1)])


def stamp():
    """A picture of an evening by the sea, with its white edge."""
    a = Art(50, 62)
    a.rows(plate(50, 62, 2), 0, 0, {"#": WHITE[0]})
    dusk(a, 3, 3, 44, 37)
    for y, row in enumerate(ball(17)):
        for x, c in enumerate(row):
            if c == "#" and 9 + y < 40:
                a.put(26 + x, 12 + y, YELLOW[0] if y < 6 else YELLOW[1])
    for x in range(3, 47):
        first, second = abs(x - 14) * 1.15, abs(x - 39) * 0.75
        top, low = round(19 + first), round(27 + second)
        for y in range(top, 40):
            a.put(x, y, WHITE[1] if y < 24 + (x % 3) else DARK[0] if x > 14 else colour("8A5FC0"))
        for y in range(low, 40):
            a.put(x, y, DARK[2] if x > 39 else DARK[1])
    for y in range(40, 59):
        for x in range(3, 47):
            a.put(x, y, BLUE[2] if (y - 40) % 5 or (x + y) % 7 < 3 else BLUE[1])
    for k in range(6):
        wide = 15 - k * 2
        a.box(34 - wide // 2 + (k % 2) * 2 - 1, 42 + k * 3, wide, 1, YELLOW[0])
    for y in range(11):
        a.box(12, 36 + y, 1 + y * 7 // 10, 1, WHITE[0])
    a.box(11, 35, 1, 13, INK)
    a.box(7, 48, 14, 1, PINK[0]), a.box(8, 49, 12, 2, PINK[1]), a.box(9, 51, 10, 1, PINK[2])
    return a


def hero(pose):
    """Whoever explores the caves, looking to the right: a blue one with a light on its head."""
    a = Art(16, 16)
    # how high the body is, and where each foot is: from the left, and up
    up, left, right = {"idle0": (0, (4, 0), (9, 0)), "idle1": (1, (4, 0), (9, 0)), "run0": (0, (2, 1), (11, 0)), "run1": (1, (5, 0), (8, 2)), "run2": (0, (10, 0), (3, 1)), "run3": (1, (8, 0), (5, 2)), "jump": (1, (3, 1), (10, 2)), "fall": (1, (2, 2), (11, 1))}[pose]
    for x, high in (left, right):
        a.shade(["###"], x, 14 - high, RED)
    a.shade(plate(10, 9, 2), 3, 5 - up, BLUE)
    a.rows(["#.#", "#.#", "#.#"], 8, 7 - up, {"#": INK})
    a.rows(["#...#"], 7, 10 - up, {"#": PINK[1]})
    a.shade(["###", "###"], 6, 2 - up, YELLOW)
    a.put(6, 2 - up, WHITE[0])
    return a


def slime(step):
    a = Art(16, 16)
    a.shade(["...######...", ".##########.", "############", "############", "############", "############"] if step else ["....####....", "..########..", ".##########.", ".##########.", "############", "############", "############"], 2, 9 if step else 8, GREEN)
    a.rows(["#...#", "#...#"], 5, 11, {"#": INK})
    return a


def flag(step):
    a = Art(16, 16)
    a.box(3, 1, 2, 15, INK), a.box(3, 1, 1, 14, WHITE[1])
    a.shade(["######...", "#########", "#########", "#########", "...######"] if step else ["...######", "#########", "#########", "#########", "######..."], 6, 2, RED)
    return a


def ground(across, down):
    """Earth with grass over it. The first number says at which sides it ends: 0 at both, 1 on the left, 2 at none, 3 on the right."""
    a = Art(16, 16)
    left, right, top, bottom = across in (0, 1), across in (0, 3), down in (0, 1), down in (0, 3)
    a.box(0, 0, 16, 16, DARK[2])
    for x, y, w in ((3, 6, 3), (10, 4, 2), (12, 10, 3), (6, 12, 2), (2, 11, 1), (8, 8, 1)):
        a.box(x, y, w, 1, DARK[1]), a.box(x, y + 1, w, 1, DARK[3])
    if bottom:
        a.box(0, 13, 16, 2, DARK[3]), a.box(0, 15, 16, 1, INK)
    if left:
        a.box(1, 0, 1, 16, DARK[1]), a.box(0, 0, 1, 16, INK)
    if right:
        a.box(14, 0, 1, 16, DARK[3]), a.box(15, 0, 1, 16, INK)
    if top:
        for x in range(16):
            deep = (4, 5, 5, 4, 3, 4, 6, 5, 4, 3, 4, 5, 4, 3, 3, 4)[x]
            a.box(x, 1, 1, deep, GREEN[1]), a.box(x, deep, 1, 2, GREEN[2])
        a.box(0, 1, 16, 1, GREEN[0]), a.box(0, 0, 16, 1, INK)
    for x, y, ends in ((0, 0, left and top), (15, 0, right and top), (0, 15, left and bottom), (15, 15, right and bottom)):
        if ends:
            a.pixels[y * 16 + x] = CLEAR
    return a


def plank():
    a = Art(16, 16)
    a.box(0, 0, 16, 7, INK), a.box(0, 1, 16, 5, YELLOW[2]), a.box(0, 1, 16, 1, YELLOW[1]), a.box(0, 5, 16, 1, YELLOW[3])
    a.box(7, 2, 1, 4, YELLOW[3]), a.put(3, 3, INK), a.put(12, 3, INK)
    return a


def spikes():
    a = Art(16, 16)
    for x in (1, 6, 11):
        a.shade([".#.", ".#.", "###", "###", "###"], x, 9, WHITE)
        a.box(x, 14, 3, 2, WHITE[3])
    return a


def grass():
    a = Art(16, 16)
    a.rows(["....#.......#...", ".#..#..#...#..#.", ".##.#.#..#.#.#..", "..#####..####..."], 0, 12, {"#": GREEN[1]})
    return a


def flower():
    a = Art(16, 16)
    a.box(8, 10, 1, 6, GREEN[2]), a.box(6, 13, 2, 1, GREEN[1])
    a.shade([".#.", "###", ".#."], 7, 7, PINK)
    a.put(8, 8, YELLOW[0])
    return a


def beside(pictures):
    """Rows of drawings of 16 x 16, in a sheet."""
    out = Art(16 * max(map(len, pictures)), 16 * len(pictures))
    for y, row in enumerate(pictures):
        for x, one in enumerate(row):
            out.paste(one.on(16, 16), x * 16, y * 16)
    return out


LETTERS = {
    "I": "### ### .#. .#. .#. ### ###".split(),
    "N": "#...# ##..# ###.# ##### #.### #..## #...#".split(),
    "D": "####. ##### #...# #...# #...# ##### ####.".split(),
    "E": "##### ##### #.... ####. #.... ##### #####".split(),
    "G": ".#### ##### #.... #.### #...# ##### .####".split(),
    "-": "... ... ... ### ### ... ...".split(),
}


def word(a, text, x, y, tones, times):
    """A word in thick letters. Where it ends."""
    for letter in text:
        rows = ["".join(c * times for c in row) for row in LETTERS[letter] for _ in range(times)]
        a.shade(rows, x, y, tones)
        x += len(rows[0]) + times + 1
    return x


def banner(width, height, left, top):
    """The picture at the top of the README."""
    a = Art(width, height)
    dusk(a, 0, 0, width, height - 14)
    for k, (x, y) in enumerate(((9, 7), (47, 4), (88, 9), (121, 3), (150, 14), (171, 5), (229, 8), (30, 20), (107, 22), (205, 4))):
        a.put(x % width, y, WHITE[0] if k % 3 else WHITE[2])
    sun = ball(34)
    for y, row in enumerate(sun):
        for x, c in enumerate(row):
            if c == "#" and not (y > 18 and y % 4 == 0):
                a.put(width - 74 + x, height - 62 + y, YELLOW[0] if y < 12 else YELLOW[1])
    a.paste(cloud(), width - 122, 12), a.paste(cloud(), width - 40, 20)
    for k, (tone, base) in enumerate(((SKY[2], 24), (SKY[1], 16), (SKY[0], 8))):
        for x in range(width):
            high = base + 5 * math.sin(x * 0.05 + k * 2) + 3 * math.sin(x * 0.11 + k)
            a.box(x, height - round(high), 1, height, tone)
    a.paste(logo().bigger(2), left, top - 5)
    word(a, "-INDIE", left + 31, top, WHITE, 3)
    word(a, "ENGINE", left + 2, top + 28, (YELLOW[1], YELLOW[1], YELLOW[1], YELLOW[2]), 1)
    floor = height - 4
    a.box(0, floor, width, 1, GREEN[1]), a.box(0, floor + 1, width, 3, GREEN[2])
    a.paste(joystick(), width - 34, floor - 24)
    a.paste(gamepad(), width - 66, floor - 16)
    a.paste(ghost(), width - 88, floor - 17)
    for k in range(3):
        a.paste(coin(k), width - 88 + k * 14, floor - 38 - (k % 2) * 4)
    a.paste(heart(), width - 24, floor - 40)
    return a


def icon():
    """The icon for Windows, with the sizes that it asks for: always whole pixels."""
    pictures = [(size, logo().bigger(size // 15).on(size, size).png()) for size in (16, 32, 48, 64, 128, 256)]
    out, at = struct.pack("<HHH", 0, 1, len(pictures)), 6 + 16 * len(pictures)
    for size, png in pictures:
        out += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(png), at)
        at += len(png)
    return out + b"".join(png for _, png in pictures)


banner(240, 80, 12, 22).bigger(8).save("docs/banner.png")
banner(160, 80, 6, 14).bigger(8).save("docs/social.png")  # for when somebody shares the address
logo().bigger(32).on(512, 512).save("docs/logo.png")
logo().save("art/logo.png")
(ROOT / "art/icon.ico").write_bytes(icon())
logo().on(16, 16).save(*(f"examples/{e}/assets/art/icon.png" for e in ("hello", "effects", "music", "ghost", "caves")))
joystick().save("art/joystick.png"), gamepad().save("art/gamepad.png")
stamp().save("examples/effects/assets/art/stamp.png")
ghost().save("examples/effects/assets/art/ghost.png")
for name, tones in (("harp", YELLOW), ("bass", RED), ("marimba", PINK), ("strings", WHITE), ("flute", BLUE), ("drums", GREEN)):
    face(tones).save(f"examples/music/assets/art/{name}.png")
cloud().save("examples/hello/assets/art/cloud.png", "examples/ghost/assets/art/cloud.png", "examples/caves/assets/art/cloud.png")
sheet = Art(64, 32)  # what moves in the game of the ghost
sheet.paste(ghost(0), 1, 0), sheet.paste(ghost(1), 17, 0), sheet.paste(bomb(), 33, 0), sheet.paste(heart(), 50, 3)
for k in range(4):
    sheet.paste(coin(k), 2 + 16 * k, 18)
sheet.save("examples/ghost/assets/art/sheet.png")
beside(
    [
        [hero(p) for p in ("idle0", "idle1", "run0", "run1", "run2", "run3", "jump", "fall")],
        [slime(0), slime(1), coin(0), coin(1), coin(2), coin(3), flag(0), flag(1)],
    ]
).save("examples/caves/assets/art/sheet.png")
rows = [[ground(x, y) for x in range(4)] for y in range(4)]
rows[0] += [plank(), spikes()]
rows[1] += [grass(), flower()]
beside(rows).save("examples/caves/assets/art/tiles.png")
heart().save("examples/caves/assets/art/heart.png")
print("drawn")
