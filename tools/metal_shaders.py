"""Leaves a shader for Metal as a list of bytes in C, with all that it includes: python metal_shaders.py FILE.metal NAME OUT.h [own_effects.h]

There is nothing to compile: a Mac does it when the game is opened. With the file of effects of a game, they go inside.
"""
import pathlib
import re
import sys

SHADERS = pathlib.Path(__file__).resolve().parent.parent / "shaders"


def whole(path, own):
    """The text of a file, with the text of what it includes in its place."""

    def inside(match):
        name = match[1]
        if name == "own_effects.h":
            return whole(own, own) if own else ""
        return whole((path.parent / name).resolve(), own)

    return re.sub(r'(?m)^#include "([^"]+)"$', inside, path.read_text(encoding="utf-8"))


source, name, out = sys.argv[1:4]
own = pathlib.Path(sys.argv[4]) if len(sys.argv) > 4 else None
text = ("#define OWN\n" if own else "") + whole(SHADERS / source, own)  # one of a module comes with all its path
data = [str(b) for b in text.encode()] + ["0"]
rows = [", ".join(data[i : i + 32]) + "," for i in range(0, len(data), 32)]
pathlib.Path(out).write_text(f"static const unsigned char {name}[] = {{\n" + "\n".join(rows) + "\n};\n", encoding="utf-8")
