"""What the engine promises, checked: each folder only uses what is under it, every function of a header is explained there, and there are
no web addresses inside, because those belong to a game."""
import pathlib
import re
import sys

SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
MODULES = SRC.parent / "modules"
ALONE = {"udp", "link", "meet", "monocypher", "net", "secret", "smooth", "together", "web"}  # the server of online and the tests use them without the engine
CAN = {
    "rules": {"rules"},
    "platform": {"platform"},
    "graphics": {"platform", "graphics"},
    "audio": {"platform", "audio"},
    "base": {"platform", "graphics", "audio", "base"},
    "draw": {"rules", "platform", "graphics", "audio", "base", "draw"},
    "run": {"rules", "platform", "graphics", "audio", "base", "draw", "run"},
}
bad = []
for path in sorted(SRC.rglob("*.[ch]")) + sorted(p for p in MODULES.rglob("*.[ch]") if "shaders" not in p.parts):
    module = MODULES in path.parents
    name, text = path.relative_to(MODULES if module else SRC).as_posix(), path.read_text(encoding="utf-8")
    for other in re.findall(r'^#include "([^"]+)"', text, re.M):
        if module:
            if path.stem in ALONE and pathlib.Path(other).stem not in ALONE:
                bad.append(f"{name} uses {other}, and has to be able to go alone")
        elif other.split("/")[0] in {m.name for m in MODULES.iterdir()}:
            bad.append(f"{name} uses {other}: the engine does not know its modules")
        elif (SRC / other).exists() and other.split("/")[0] not in CAN[name.split("/")[0]]:
            bad.append(f"{name} uses {other}")
    for owner in re.findall(r'"(\w+)/inside\.h"', text):
        if not name.startswith(owner + "/"):
            bad.append(f"{name} uses {owner}/inside.h, which is only for that folder")
    if re.search(r"https?://(?!%|192\.168\.)", text):  # that of the computer where it is played is of nobody
        bad.append(f"{name} has a web address")
    if name.endswith(".h"):
        lines = text.splitlines()
        for i, line in enumerate(lines):
            starts = re.match(r"(?:static inline |extern )?[A-Za-z_][\w ]*[ *](\w+)\(", line)
            if not starts:
                continue
            end = next(j for j in range(i, len(lines)) if re.search(r"[;{]", lines[j]))
            if not any("///<" in l for l in lines[i : end + 1]) and not (i and lines[i - 1].rstrip().endswith("*/")):
                bad.append(f"{name}:{i + 1} does not say what {starts[1]}() does")
print("\n".join(bad) or "ok   the folders, the comments of the headers and no addresses")
sys.exit(bool(bad))
