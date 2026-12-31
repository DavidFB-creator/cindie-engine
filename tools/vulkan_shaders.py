"""Compiles the shaders for Vulkan and leaves them in shaders/vulkan, which goes in Git: python tools/vulkan_shaders.py

They are used on Linux, and on Windows when Direct3D 12 does not work. Compiling them needs glslang, which is not usual on Windows, so
they are kept already made. CMake runs this by itself when there is glslang. With `check`, it only says whether they are the latest.
"""
import hashlib
import pathlib
import re
import shutil
import subprocess
import sys

SHADERS = pathlib.Path(__file__).resolve().parent.parent / "shaders"
MADE = SHADERS / "vulkan"
WHICH = {"draw_vertex_vulkan": "draw.vert", "draw_pixels_vulkan": "draw.frag", "screen_pixels_vulkan": "screen.frag"}


def mark(source):
    """A number that changes when the source does, or any of the parts that they share."""
    files = [SHADERS / source, *sorted(SHADERS.glob("*.h"))]
    return hashlib.sha256(b"".join(f.read_bytes().replace(b"\r\n", b"\n") for f in files)).hexdigest()[:16]


old = [n for n, s in WHICH.items() if not (MADE / f"{n}.h").exists() or mark(s) not in (MADE / f"{n}.h").read_text(encoding="utf-8")]
if sys.argv[1:] == ["check"]:
    print("FAIL run tools/vulkan_shaders.py on Linux: " + ", ".join(old) if old else "ok   the shaders for Vulkan are the latest")
    sys.exit(bool(old))
tool = shutil.which("glslang") or shutil.which("glslangValidator")
if not tool:
    sys.exit("this needs glslang")
MADE.mkdir(exist_ok=True)
for name in old:
    out = MADE / f"{name}.h"
    subprocess.run([tool, "-V", "--quiet", "--vn", name, "-o", str(out), str(SHADERS / WHICH[name])], check=True)
    text = re.sub(r"^\s*//.*\n", "", out.read_text(encoding="utf-8"), flags=re.M).replace("#pragma once\n", "")
    numbers = re.findall(r"0x[0-9a-fA-F]+", text)
    rows = ["    " + ", ".join(numbers[i : i + 10]) + "," for i in range(0, len(numbers), 10)]
    out.write_text(
        f"// Made by tools/vulkan_shaders.py from shaders/{WHICH[name]}: do not change it by hand. {mark(WHICH[name])}\n"
        f"static const unsigned {name}[] = {{\n" + "\n".join(rows) + "\n};\n",
        encoding="utf-8",
        newline="\n",
    )
    print("made", out.name)
