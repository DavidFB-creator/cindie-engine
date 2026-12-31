"""Draws the two typefaces of the engine, pixel by pixel: python art/font.py

It needs fonttools. They are ours, with the same licence as the engine, and have what is needed to write in English, Spanish, Catalan
and other languages of the west of Europe. Each letter is a list of rows, from the top of the capital letters down.
"""
import pathlib

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

ROOT = pathlib.Path(__file__).resolve().parent.parent
PIXEL = 100  # units of the typeface in each pixel; ten pixels are the size of the letter
CAPS = """
A .###. #...# #...# ##### #...# #...# #...#
B ####. #...# #...# ####. #...# #...# ####.
C .###. #...# #.... #.... #.... #...# .###.
D ####. #...# #...# #...# #...# #...# ####.
E ##### #.... #.... ####. #.... #.... #####
F ##### #.... #.... ####. #.... #.... #....
G .###. #...# #.... #.### #...# #...# .###.
H #...# #...# #...# ##### #...# #...# #...#
I ### .#. .#. .#. .#. .#. ###
J ..### ...#. ...#. ...#. ...#. #..#. .##..
K #...# #..#. #.#.. ##... #.#.. #..#. #...#
L #.... #.... #.... #.... #.... #.... #####
M #...# ##.## #.#.# #.#.# #...# #...# #...#
N #...# ##..# ##..# #.#.# #..## #..## #...#
O .###. #...# #...# #...# #...# #...# .###.
P ####. #...# #...# ####. #.... #.... #....
Q .###. #...# #...# #...# #.#.# #..#. .##.#
R ####. #...# #...# ####. #.#.. #..#. #...#
S .#### #.... #.... .###. ....# ....# ####.
T ##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#..
U #...# #...# #...# #...# #...# #...# .###.
V #...# #...# #...# #...# #...# .#.#. ..#..
W #...# #...# #...# #.#.# #.#.# ##.## #...#
X #...# #...# .#.#. ..#.. .#.#. #...# #...#
Y #...# #...# .#.#. ..#.. ..#.. ..#.. ..#..
Z ##### ....# ...#. ..#.. .#... #.... #####
0 .###. #...# #..## #.#.# ##..# #...# .###.
1 .#. ##. .#. .#. .#. .#. ###
2 .###. #...# ....# ...#. ..#.. .#... #####
3 ##### ...#. ..#.. ...#. ....# #...# .###.
4 ...#. ..##. .#.#. #..#. ##### ...#. ...#.
5 ##### #.... ####. ....# ....# #...# .###.
6 ..##. .#... #.... ####. #...# #...# .###.
7 ##### ....# ...#. ..#.. .#... .#... .#...
8 .###. #...# #...# .###. #...# #...# .###.
9 .###. #...# #...# .#### ....# ...#. .##..
! # # # # # . #
? .###. #...# ....# ...#. ..#.. ..... ..#..
. . . . . . . #
: . . # . . # .
; .. .. .# .. .. .# .# #.
, .. .. .. .. .. .# .# #.
' # # . . . . .
" #.# #.# ... ... ... ... ...
( ..# .#. #.. #.. #.. .#. ..#
) #.. .#. ..# ..# ..# .#. #..
[ ### #.. #.. #.. #.. #.. ###
] ### ..# ..# ..# ..# ..# ###
{ ..## .#.. .#.. #... .#.. .#.. ..##
} ##.. ..#. ..#. ...# ..#. ..#. ##..
+ ..... ..#.. ..#.. ##### ..#.. ..#.. .....
- .... .... .... #### .... .... ....
= .... .... #### .... #### .... ....
* ..... #.#.# .###. ##### .###. #.#.# .....
/ ....# ....# ...#. ..#.. .#... #.... #....
\\ #.... #.... .#... ..#.. ...#. ....# ....#
% ##..# ##..# ...#. ..#.. .#... #..## #..##
# .#.#. .#.#. ##### .#.#. ##### .#.#. .#.#.
& .##.. #..#. #.#.. .#... #.#.# #..#. .##.#
@ .###. #...# #.### #.#.# #.### #.... .###.
$ ..#.. .#### #.#.. .###. ..#.# ####. ..#..
< ...# ..#. .#.. #... .#.. ..#. ...#
> #... .#.. ..#. ...# ..#. .#.. #...
^ ..#.. .#.#. #...# ..... ..... ..... .....
_ ..... ..... ..... ..... ..... ..... ..... #####
| # # # # # # # #
~ ..... ..... .##.# #.##. ..... ..... .....
` #. .# .. .. .. .. ..
¡ # . # # # # #
¿ ..#.. ..... ..#.. .#... #.... #...# .###.
° .#. #.# .#. ... ... ... ...
· . . . # . . .
× ..... ..... #...# .#.#. ..#.. .#.#. #...#
… ..... ..... ..... ..... ..... ..... #.#.#
– ..... ..... ..... ##### ..... ..... .....
— ....... ....... ....... ####### ....... ....... .......
‘ .# #. .. .. .. .. ..
’ .# #. .. .. .. .. ..
“ .#.# #.#. .... .... .... .... ....
” .#.# #.#. .... .... .... .... ....
• ... ... ### ### ### ... ...
→ ..... ..#.. ...#. ##### ...#. ..#.. .....
€ ..### .#... ####. .#... ####. .#... ..###
«  ..... ..... .#..# #..#. .#..# ..... .....
»  ..... ..... #..#. .#..# #..#. ..... .....
Æ .###### #..#... #..#... #####.. #..#... #..#... #..####
Ø .##.# #..#. #.#.# #.#.# #.#.# .#..# #.##.
ß .##. #..# #..# #.#. #..# #..# #.#.
"""
SMALL = """
a ..... ..... .###. ....# .#### #...# .####
b #.... #.... ####. #...# #...# #...# ####.
c .... .... .### #... #... #... .###
d ....# ....# .#### #...# #...# #...# .####
e ..... ..... .###. #...# ##### #.... .###.
f ..## .#.. #### .#.. .#.. .#.. .#..
g ..... ..... .#### #...# #...# #...# .#### ....# .###.
h #.... #.... ####. #...# #...# #...# #...#
i # . # # # # #
j ..# ... ..# ..# ..# ..# ..# #.# .#.
k #... #... #..# #.#. ##.. #.#. #..#
l #. #. #. #. #. #. .#
m ..... ..... ####. #.#.# #.#.# #.#.# #.#.#
n ..... ..... ####. #...# #...# #...# #...#
o ..... ..... .###. #...# #...# #...# .###.
p ..... ..... ####. #...# #...# #...# ####. #.... #....
q ..... ..... .#### #...# #...# #...# .#### ....# ....#
r .... .... #.## ##.. #... #... #...
s ..... ..... .#### #.... .###. ....# ####.
t .#.. .#.. #### .#.. .#.. .#.. ..##
u ..... ..... #...# #...# #...# #...# .####
v ..... ..... #...# #...# #...# .#.#. ..#..
w ..... ..... #...# #.#.# #.#.# #.#.# .#.#.
x ..... ..... #...# .#.#. ..#.. .#.#. #...#
y ..... ..... #...# #...# #...# #...# .#### ....# .###.
z ..... ..... ##### ...#. ..#.. .#... #####
æ ....... ....... .##.##. ...#..# .###### #..#... .##.###
ø ..... ..... .##.# #..#. #.#.# .#..# #.##.
ı . . # # # # #
"""
MARKS = {"´": ("..#", ".#."), "`": ("#..", ".#."), "^": (".#.", "#.#"), "¨": ("...", "#.#"), "~": (".#.#", "#.#."), "°": (".#.", "#.#", ".#.")}
WITH = {"´": "áéíóúýÁÉÍÓÚÝ", "`": "àèìòùÀÈÌÒÙ", "^": "âêîôûÂÊÎÔÛ", "¨": "äëïöüÿÄËÏÖÜ", "~": "ãõñÃÕÑ"}
BASE = str.maketrans("áéíóúýàèìòùâêîôûäëïöüÿãõñÁÉÍÓÚÝÀÈÌÒÙÂÊÎÔÛÄËÏÖÜÃÕÑ", "aeıouyaeıouaeıouaeıouyaonAEIOUYAEIOUAEIOUAEIOUAON")


def letters():
    out = {" ": (0, ["..."])}  # the first row, counting down from the top of the capitals, and the rows
    for line in filter(None, (CAPS + SMALL).splitlines()):
        letter, *rows = line.split()
        out[letter.replace("\\\\", "\\")] = (0, rows)
    for mark, with_it in WITH.items():
        for letter in with_it:
            _, rows = out[letter.translate(BASE)]
            wide, sign = len(rows[0]), MARKS[mark]
            wider = max(wide, len(sign[0]))
            shift, put = (wider - len(sign[0]) + 1) // 2, (wider - wide) // 2
            sign = ["." * shift + s + "." * (wider - shift - len(s)) for s in sign]
            rows = ["." * put + r + "." * (wider - put - wide) for r in rows]
            if letter.islower():  # its mark goes in the two rows that are free, one pixel higher
                out[letter] = (-1, sign + ["." * wider] + rows[2:])
            else:
                out[letter] = (-3, sign + ["." * wider] + rows)
    for letter, base, hook in (("ç", "c", "....  .#.. ##.."), ("Ç", "C", "..#.. .##..")):
        rows = out[base][1]
        out[letter] = (0, rows + [h[: len(rows[0])].ljust(len(rows[0]), ".") for h in hook.split() if "#" in h])
    return out


def draw(name, weight, bold):
    glyphs, metrics, cmap = {}, {}, {}
    names = [".notdef"]
    pen = TTGlyphPen(None)
    glyphs[".notdef"], metrics[".notdef"] = pen.glyph(), (400, 0)
    for letter, (first, rows) in letters().items():
        if bold and letter != " ":  # each pixel is one and a half wide, so there is still air inside
            step, wide = PIXEL * 1.2, PIXEL * 1.65
        else:
            step = wide = PIXEL
        pen = TTGlyphPen(None)
        for k, row in enumerate(rows):
            low = (7 - first - k - 1) * PIXEL
            x = 0
            while x < len(row):
                if row[x] == "#":
                    end = x
                    while end < len(row) and row[end] == "#":
                        end += 1
                    a, b = round(x * step), round((end - 1) * step + wide)
                    pen.moveTo((a, low)), pen.lineTo((a, low + PIXEL)), pen.lineTo((b, low + PIXEL)), pen.lineTo((b, low)), pen.closePath()
                    x = end
                x += 1
        glyph = f"u{ord(letter):04X}"
        names.append(glyph)
        glyphs[glyph], cmap[ord(letter)] = pen.glyph(), glyph
        metrics[glyph] = (round((len(rows[0]) - 1) * step + wide + PIXEL), 0)
    font = FontBuilder(1000, isTTF=True)
    font.setupGlyphOrder(names)
    font.setupCharacterMap(cmap)
    font.setupGlyf(glyphs)
    font.setupHorizontalMetrics({n: (w, font.font["glyf"][n].xMin if hasattr(font.font["glyf"][n], "xMin") else 0) for n, (w, _) in metrics.items()})
    font.setupHorizontalHeader(ascent=1000, descent=-200)
    font.setupNameTable({"familyName": "Cindie Pixel", "styleName": weight, "copyright": "The C-Indie Engine authors", "licenseDescription": "MIT"})
    font.setupOS2(sTypoAscender=1000, sTypoDescender=-200, usWinAscent=1000, usWinDescent=200, usWeightClass=700 if bold else 400)
    font.setupPost()
    font.font["head"].created = font.font["head"].modified = 0  # the same letters give the same file
    for folder in ("hello", "effects", "music", "ghost", "caves"):
        out = ROOT / "examples" / folder / "assets/fonts" / f"{name}.ttf"
        out.parent.mkdir(parents=True, exist_ok=True)
        font.save(out)
    font.save(ROOT / "art/fonts" / f"{name}.ttf")
    print(name, len(names) - 1, "letters,", out.stat().st_size, "bytes")


draw("CindiePixel-Regular", "Regular", False)
draw("CindiePixel-Bold", "Bold", True)
