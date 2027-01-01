"""Compiles the shaders for Vulkan and leaves them in shaders/vulkan, which goes in Git: python tools/vulkan_shaders.py

They are used on Linux, and on Windows when Direct3D 12 does not work. Compiling them needs glslang, which is not usual on Windows, so
they are kept already made. CMake runs this by itself when there is glslang. With `check`, it only says whether they are the latest.

The effects of a game are the same, with its own file: python tools/vulkan_shaders.py own FILE. They are left next to it, in FILE.vulkan.h, which also
goes in Git, so that it can be built where there is no glslang.
"""
import hashlib
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

SHADERS = pathlib.Path(__file__).resolve().parent.parent / "shaders"
WHICH = {"draw_vertex_vulkan": "draw.vert", "draw_pixels_vulkan": "draw.frag", "screen_pixels_vulkan": "screen.frag"}
SPACE = "../modules/space/shaders/"  # those of a module are next to it, and what they give too
WHICH |= {"space_vertex_vulkan": SPACE + "space.vert", "space_pixels_vulkan": SPACE + "space.frag", "shade_vertex_vulkan": SPACE + "space.vert", "shade_pixels_vulkan": SPACE + "space.frag"}


def place_of(name):
    """Where the one of this name is left."""
    return (SHADERS / WHICH[name]).resolve().parent / "vulkan" / f"{name}.h"


OWN = pathlib.Path(sys.argv[2]).resolve() if sys.argv[1:2] == ["own"] else None  # the file of effects of a game


def mark(source):
    """A number that changes when the source does, or any of the parts that they share."""
    own = [] if "/" not in source else sorted((SHADERS / source).resolve().parent.glob("*.h"))
    files = [SHADERS / source, *sorted(SHADERS.glob("*.h")), *own, *([OWN] if OWN else [])]
    return hashlib.sha256(b"".join(f.read_bytes().replace(b"\r\n", b"\n") for f in files)).hexdigest()[:16]


def compile(name, source, out, made_from, *more):
    """Compiles one of them, and leaves it as a list of numbers in C."""
    subprocess.run([tool, "-V", "--quiet", *more, "--vn", name, "-o", str(out), str(SHADERS / source)], check=True)
    text = re.sub(r"^\s*//.*\n", "", out.read_text(encoding="utf-8"), flags=re.M).replace("#pragma once\n", "")
    numbers = re.findall(r"0x[0-9a-fA-F]+", text)
    rows = ["    " + ", ".join(numbers[i : i + 10]) + "," for i in range(0, len(numbers), 10)]
    out.write_text(
        f"// Made by tools/vulkan_shaders.py from {made_from}: do not change it by hand. {mark(source)}\n"
        f"static const unsigned {name}[] = {{\n" + "\n".join(rows) + "\n};\n",
        encoding="utf-8",
        newline="\n",
    )
    print("made", out.name)


tool = shutil.which("glslang") or shutil.which("glslangValidator")
if OWN:
    made = OWN.with_name(OWN.name + ".vulkan.h")
    if made.exists() and mark("draw.frag") in made.read_text(encoding="utf-8"):
        sys.exit()
    if not tool:
        old = "of before: what has changed is not seen" if made.exists() else "missing, and its effects are not seen"
        if not made.exists():
            made.write_text("// Nothing yet: this needs glslang\nstatic const unsigned own_vulkan[] = {0};\n", encoding="utf-8", newline="\n")
        print(f"note: without glslang, {made.name} is {old} with Vulkan, such as on Linux. With Direct3D, all is well")
        sys.exit()
    with tempfile.TemporaryDirectory() as folder:  # under the name that shaders/draw.h looks for
        shutil.copy(OWN, pathlib.Path(folder) / "own_effects.h")
        try:
            compile("own_vulkan", "draw.frag", made, OWN.name, "-DOWN", f"-I{folder}")
        except subprocess.CalledProcessError:
            made.unlink(missing_ok=True)
            sys.exit(f"{OWN.name} has a mistake")
    sys.exit()

old = [n for n, s in WHICH.items() if not place_of(n).exists() or mark(s) not in place_of(n).read_text(encoding="utf-8")]
if sys.argv[1:] == ["check"]:
    print("FAIL run tools/vulkan_shaders.py on Linux: " + ", ".join(old) if old else "ok   the shaders for Vulkan are the latest")
    sys.exit(bool(old))
if not tool:
    sys.exit("this needs glslang")
for name in old:
    place_of(name).parent.mkdir(exist_ok=True)
    compile(name, WHICH[name], place_of(name), f"shaders/{WHICH[name]}".replace("shaders/../", ""), *(["-DSHADE"] if name.startswith("shade") else []))
