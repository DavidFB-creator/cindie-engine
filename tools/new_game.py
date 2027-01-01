"""Starts a new game in its own folder, on top of the engine: python tools/new_game.py FOLDER "NAME" [smooth|pixel]

It copies examples/blank, with a smooth typeface or one in pixels, and leaves it ready to build. It never writes over anything.
"""
import json
import os
import pathlib
import re
import shutil
import sys
import unicodedata

ENGINE = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) not in (3, 4) or sys.argv[3:] not in ([], ["smooth"], ["pixel"]):
    sys.exit(__doc__)
to, name = pathlib.Path(sys.argv[1]).resolve(), sys.argv[2]
if to.exists() and any(to.iterdir()):
    sys.exit(f"{to} is not empty: nothing has been done")
if '"' in name or "\\" in name:
    sys.exit("the name cannot have quotes or backslashes")
plain = unicodedata.normalize("NFKD", name).encode("ascii", "ignore").decode().lower()
plain = re.sub(r"[^a-z0-9]", "", plain) or "game"

shutil.copytree(ENGINE / "examples/blank", to, dirs_exist_ok=True)
main = to / "main.c"
code = main.read_text(encoding="utf-8")
code = code.replace('"Blank"', f'"{name}"').replace("dev.cindie.blank", f"dev.example.{plain}").replace("BLANK", "GAME")
if sys.argv[3:] == ["pixel"]:
    code = code.replace("Archivo-SemiBold", "CindiePixel-Regular").replace("Archivo-ExtraBold", "CindiePixel-Bold")
    for old, new in (("Archivo-SemiBold", "CindiePixel-Regular"), ("Archivo-ExtraBold", "CindiePixel-Bold")):
        (to / f"assets/fonts/{old}.ttf").unlink()
        shutil.copy(ENGINE / f"art/fonts/{new}.ttf", to / "assets/fonts")
    (to / "assets/open/OFL.txt").unlink()
    credits = to / "assets/open/CREDITS.md"
    credits.write_text("".join(l for l in credits.read_text(encoding="utf-8").splitlines(True) if "**Letters**" not in l), encoding="utf-8", newline="\n")
for texts in (to / "assets/lang").glob("*.txt"):
    texts.write_text(re.sub(r"(?m)^title = .*", f"title = {name}", texts.read_text(encoding="utf-8")), encoding="utf-8", newline="\n")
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
def when(skill):
    """When a skill has to be read, as its own description says it."""
    says = re.search(r"(?m)^description: .*?Use it (.+?)\.(?: [A-Z]|$)", skill.read_text(encoding="utf-8"))
    return says[1][0].upper() + says[1][1:]


skills = "\n".join(f"| {when(p)} | `{engine}/skills/{p.parent.name}/SKILL.md` |" for p in sorted((ENGINE / "skills").glob("*/SKILL.md")))
(to / "AGENTS.md").write_text(f"""# {name}

A game made with C-Indie Engine, which is in `{engine}`. The game is in `main.c`, and its files in `assets`.

- How each part of the engine is used: `{engine}/docs/guide.md`. All that there is: the headers in `{engine}/src`.
- What it is going to be, and what has to be true when it is finished: `PLAN.md`. It is filled in before the code, and marked by playing.
- Do not change the engine from here. What only this game needs goes in this folder.
- To build it, play it and look at it, there is an MCP server: `{engine}/docs/agents.md`.

Look at the game first, and then read the skill of what comes next. One or two at a time, and not all of them:

| | Read |
|---|---|
{skills}
""", encoding="utf-8", newline="\n")
plan = (ENGINE / "skills/plan-game/references/template.md").read_text(encoding="utf-8")
(to / "PLAN.md").write_text(plan.replace("The name of the game", name, 1), encoding="utf-8", newline="\n")
(to / "CLAUDE.md").write_text("@AGENTS.md\n", encoding="utf-8", newline="\n")
preset = "default" if os.name == "nt" else "mac" if sys.platform == "darwin" else "linux"
print(f"{name} is in {to}. What it is going to be goes in PLAN.md. There: cmake --preset {preset}, and cmake --build --preset {preset}")
