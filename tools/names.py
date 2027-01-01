"""What the engine has, by name: for whoever does not remember how something is called, or has made it up.

It reads the headers of src and of modules, so it never says anything that is not there. mcp.py uses it; to try it: python tools/names.py DrawCircleFilled
"""
import difflib
import functools
import pathlib
import re
import sys

SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
MODULES = SRC.parent / "modules"
# these are not for games
ONLY_ENGINE = {"audio/inside.h", "graphics/inside.h", "run/inside.h", "run/input.h", "audio/score.h", "platform/pack.h", "platform/single_copy.h", "run/live.h", "platform/arguments.h", "platform/system_fonts.h", "graphics/borrowed.h", "graphics/order.h", "graphics/writing.h", "online/link.h", "online/meet.h", "online/secret.h", "phones/web.h", "net.h", "space/inside.h"}
# how other engines call what is here in another way
SAME = {"rectangle": "rect", "sprite": "image", "texture": "image", "picture": "image", "load": "load", "colour": "color", "print": "text", "string": "text", "write": "text", "sfx": "sound", "volume": "volume", "tilemap": "tile", "map": "tile", "emit": "throw", "spawn": "throw", "emitter": "particles", "particle": "particles", "translate": "move", "outline": "ring", "key": "input", "keyboard": "input", "joystick": "stick", "axis": "stick", "rand": "chance", "random": "chance", "centre": "center"}


def words(name):
    """DrawCircleFilled and draw_circle_filled are the same words."""
    found = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", name).lower().split("_")
    return [SAME.get(w, w) for w in found if w]


@functools.cache
def names():
    """Every name of the headers: where it is, and what is written there about it."""
    out, members = {}, {}
    for path in sorted(SRC.rglob("*.h")) + sorted(p for p in MODULES.rglob("*.h") if "shaders" not in p.parts):
        where = path.relative_to(SRC if SRC in path.parents else MODULES).as_posix()  # as it is written in an #include
        if where in ONLY_ENGINE:
            continue
        lines = path.read_text(encoding="utf-8").splitlines()
        i = 0
        while i < len(lines):
            line, start = lines[i], i
            made = re.match(r"(?:static inline |extern )?(?:const )?[A-Za-z_][\w ]*[ *]+(\w+)\(", line)
            macro = re.match(r"#define (\w+)", line)
            if hidden := re.match(r"typedef struct \w+ (\w+);", line):  # what it has is not for games
                out[hidden[1]] = (where, line)
            elif re.match(r"typedef (struct|enum)", line):
                while i < len(lines) and not (lines[i].startswith("}") or (i == start and "}" in line)):
                    i += 1
                if kind := re.search(r"\} (\w+);", lines[min(i, len(lines) - 1)]):
                    body = lines[start : i + 1]
                    out[kind[1]] = (where, "\n".join(body))
                    if line.startswith("typedef struct"):
                        members[kind[1]] = [m for b in body[1:-1] if (m := b.strip()) and not m.startswith(("/", "*"))]
                    else:
                        for value in re.findall(r"\b[A-Z][A-Z0-9_]+\b", re.sub(r"///<.*|/\*.*?\*/", "", "\n".join(body))):
                            out.setdefault(value, (where, next(b.strip() for b in body if re.search(rf"\b{value}\b", b))))
            elif made and not line.startswith(("return", "typedef", "#")):
                while i < len(lines) - 1 and not re.search(r"[;{]", lines[i]):
                    i += 1
                said = start
                if "///<" not in "".join(lines[start : i + 1]) and start and lines[start - 1].rstrip().endswith("*/"):
                    said = start - 1
                    while said > 0 and not lines[said].lstrip().startswith("/**"):
                        said -= 1
                out[made[1]] = (where, "\n".join(lines[said : i + 1]).rstrip(" {"))
            elif macro:
                out[macro[1]] = (where, (lines[i - 1] + "\n" if i and lines[i - 1].startswith("/**") else "") + line)
            i += 1
    return out, members


def kind(name):
    """CONSTANT, Type or function: each one is only confused with those of its kind."""
    return "constant" if name.isupper() else "type" if name[0].isupper() and "(" not in names()[0].get(name, ("", "("))[1].split("{")[0] else "function"


def like(name, most=3, only=None):
    """The names that look the most like one that does not exist. Empty if none of them does."""
    mine, scores = words(name), []
    for other in names()[0]:
        if only and kind(other) != only:
            continue
        its = words(other)
        shared = len(set(mine) & set(its)) / max(len(set(mine) | set(its)), 1)
        score = 0.65 * shared + 0.35 * difflib.SequenceMatcher(None, "_".join(mine), "_".join(its)).ratio()
        scores.append((score + (0.12 if mine and its and mine[0] == its[0] else 0), other))  # camera_update: any of camera_
    return [other for score, other in sorted(scores, reverse=True)[:most] if score > 0.42]


def about(name):
    """All that is said about a name, or None."""
    found = names()[0].get(name)
    return f'#include "{found[0]}"\n{found[1]}' if found else None


def short(name):
    """The same in one line, with how it is called."""
    where, text = names()[0][name]
    code = re.sub(r"/\*.*?\*/", "", re.sub(r"///<.*", "", text), flags=re.S)
    return f"{' '.join(code.split())[:260]}   ({where})"


def help_with(says):
    """What the headers say about the mistakes that the compiler has found, once for each name."""
    out = {}
    for line in says.splitlines():
        if m := re.search(r"has no member named '(\w+)'", line):
            owner = re.search(r"'(?:const )?(\w+)'(?: \{aka [^}]*\})? has no member", line)
            fields = names()[1].get(owner[1]) if owner else None
            if fields:
                out[owner[1]] = f"{owner[1]} has: " + "; ".join(re.sub(r"\s*///<.*|;.*", "", f) for f in fields if not f.startswith("}"))
        elif m := re.search(r"(?:implicit declaration of function|unknown type name|undefined reference to|use of undeclared identifier) [`'](\w+)'|'(\w+)' undeclared", line):
            name = m[1] or m[2]
            if name in names()[0]:
                out[name] = f'{name} exists: it needs #include "{names()[0][name][0]}"'
            elif close := like(name, 12 if name.isupper() else 5, "constant" if name.isupper() else "type" if "type name" in line else "function"):
                if name.isupper():
                    out[name] = f"{name} does not exist in the engine. There is: {', '.join(close)}"
                    continue
                out[name] = f"{name} does not exist in the engine. There is: " + "\n      ".join(short(c) for c in close)
        elif m := re.search(r"(?:too (?:few|many) arguments to function|incompatible type for argument \d+ of|makes \w+ from \w+ .*|passing argument \d+ of) '(\w+)'", line):
            if m[1] in names()[0]:
                out[m[1]] = f"it is called like this: {short(m[1])}"
        elif (m := re.search(r"(?:conflicting types for|redefinition of|static declaration of|redeclared) '(\w+)'|'(\w+)' redeclared", line)) and (m[1] or m[2]) in names()[0]:
            name = m[1] or m[2]
            out[name] = f"{name} is already the name of something of the engine, in {names()[0][name][0]}: give yours another one"
        elif m := re.search(r"fatal error: ([\w/.]+\.h): No such file", line):
            wanted = pathlib.PurePosixPath(m[1]).stem
            headers = [p.relative_to(SRC).as_posix() for p in sorted(SRC.rglob("*.h")) if p.relative_to(SRC).as_posix() not in ONLY_ENGINE]
            close = [h for h in headers if pathlib.PurePosixPath(h).stem in difflib.get_close_matches(wanted, [pathlib.PurePosixPath(h).stem for h in headers], 3, 0.6)]
            out[m[1]] = f"there is no {m[1]}. There is: {', '.join(close or headers)}"
    return list(out.values())[:12]


if __name__ == "__main__":
    print("\n\n".join(about(n) or f"{n}: " + ("\n  ".join(["it does not exist. There is:", *map(short, like(n))]) if like(n) else "there is nothing like it") for n in sys.argv[1:]))
