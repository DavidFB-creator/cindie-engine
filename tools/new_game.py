"""Starts a new game in its own folder, on top of the engine: python tools/new_game.py FOLDER "NAME"

It copies examples/hello and leaves it ready to build. It never writes over anything.
"""
import json
import os
import pathlib
import re
import shutil
import sys
import unicodedata

ENGINE = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) != 3:
    sys.exit(__doc__)
to, name = pathlib.Path(sys.argv[1]).resolve(), sys.argv[2]
if to.exists() and any(to.iterdir()):
    sys.exit(f"{to} is not empty: nothing has been done")
if '"' in name or "\\" in name:
    sys.exit("the name cannot have quotes or backslashes")
plain = unicodedata.normalize("NFKD", name).encode("ascii", "ignore").decode().lower()
plain = re.sub(r"[^a-z0-9]", "", plain) or "game"

shutil.copytree(ENGINE / "examples/hello", to, dirs_exist_ok=True)
main = to / "main.c"
code = main.read_text(encoding="utf-8")
code = code.replace('"Hello"', f'"{name}"').replace("dev.cindie.hello", f"dev.example.{plain}").replace("HELLO", "GAME")
main.write_text(code, encoding="utf-8", newline="\n")

try:
    engine = pathlib.PurePath(os.path.relpath(ENGINE, to)).as_posix()  # so that both can be moved together
except ValueError:  # another drive
    engine = ENGINE.as_posix()
(to / "CMakeLists.txt").write_text(f"""cmake_minimum_required(VERSION 3.24)
project({plain if plain[0].isalpha() else "game" + plain} VERSION 0.1.0 LANGUAGES C)
set(ENGINE "{engine}" CACHE PATH "Where C-Indie Engine is")
get_filename_component(ENGINE_AT "${{ENGINE}}" ABSOLUTE)
add_subdirectory("${{ENGINE_AT}}" engine)
file(GLOB_RECURSE SRC CONFIGURE_DEPENDS main.c src/*.c)
engine_game(game ASSETS assets SOURCES ${{SRC}})
target_include_directories(game PRIVATE src)
""", encoding="utf-8", newline="\n")
presets = json.loads((ENGINE / "CMakePresets.json").read_text(encoding="utf-8"))
presets.pop("testPresets", None)
(to / "CMakePresets.json").write_text(json.dumps(presets, indent=2) + "\n", encoding="utf-8", newline="\n")
for f in (".gitignore", ".gitattributes", ".clang-format", ".editorconfig"):
    shutil.copy(ENGINE / f, to / f)
skills = "\n".join(f"| {p.parent.name} | `{engine}/skills/{p.parent.name}/SKILL.md` |" for p in sorted((ENGINE / "skills").glob("*/SKILL.md")))
(to / "AGENTS.md").write_text(f"""# {name}

A game made with C-Indie Engine, which is in `{engine}`. The game is in `main.c`, and its files in `assets`.

- How each part of the engine is used: `{engine}/docs/guide.md`. All that there is: the headers in `{engine}/src`.
- Do not change the engine from here. What only this game needs goes in this folder.
- To build it, play it and look at it, there is an MCP server: `{engine}/docs/agents.md`.

Before each part of the work, read its skill:

| For | Read |
|---|---|
{skills}
""", encoding="utf-8", newline="\n")
(to / "CLAUDE.md").write_text("@AGENTS.md\n", encoding="utf-8", newline="\n")
preset = "default" if os.name == "nt" else "linux"
print(f"{name} is in {to}. There: cmake --preset {preset}, and cmake --build --preset {preset}")
