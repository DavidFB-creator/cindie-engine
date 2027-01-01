"""Tests of the documents: that they speak of all there is, that what they link to exists, and that they do not name what is gone."""
import pathlib
import re
import sys

ENGINE = pathlib.Path(__file__).resolve().parent.parent
bad = 0


def check(lost, what):
    global bad
    bad += bool(lost)
    print(("FAIL " if lost else "ok   ") + what + "".join(f"\n     {one}" for one in lost))


def read(path):
    return (ENGINE / path).read_text(encoding="utf-8")


documents = [p for p in ENGINE.rglob("*.md") if not {"third_party", "build", ".git", "ISSUE_TEMPLATE"} & set(p.relative_to(ENGINE).parts)]
readme, guide, agents, rules, changes = map(read, ("README.md", "docs/guide.md", "docs/agents.md", "AGENTS.md", "CHANGELOG.md"))
examples = sorted(p.parent.name for p in (ENGINE / "examples").glob("*/main.c"))
skills = sorted(p.parent.name for p in (ENGINE / "skills").glob("*/SKILL.md"))
workflow = read(".github/workflows/build.yml")

# what a game does not use: it does not have to be in the guide
sys.path.insert(0, str(ENGINE / "tools"))
import names  # noqa: E402

headers = sorted(h for h in (p.relative_to(ENGINE / where).as_posix() for where in ("src", "modules") for p in (ENGINE / where).rglob("*.h") if "shaders" not in p.parts) if h not in names.ONLY_ENGINE)
spoken = {"base/random.h", "base/touch_rules.h", "platform/asset.h", "draw/confetti.h", "online/udp.h"}  # helpers that explain themselves

check([e for e in examples if f"examples/{e})" not in readme], "the README shows all the examples")
check([e for e in examples if not re.search(rf"for e in [\w ]*\b{e}\b", workflow)], "and GitHub looks at all of them")
check([s for s in skills if f"skills/{s}/SKILL.md)" not in agents], "docs/agents.md has all the skills")
server = read("tools/mcp.py")
told, shown = re.search(r'HOW = """(.*?)"""', server, re.S), re.search(r'"read_docs": \(read_docs, "(.*?)", \{', server)
check([s for s in skills if not told or s not in told[1] or s not in shown[1]], "the server tells agents about all the skills")
check([h for h in headers if h not in guide and h not in spoken], "the guide speaks of all the headers that a game uses")
check([t for t in re.findall(r'^    "(\w+)": \(\w+, ', read("tools/mcp.py"), re.M) if f"`{t}`" not in agents], "docs/agents.md has all the tools of the server")
check([o for o in set(re.findall(r'strcmp\(name, "(--\w+)"\)', read("src/run/engine.c"))) if o not in guide], "the guide has all the options of a game")

lost = []
for path in documents:
    text = path.read_text(encoding="utf-8")
    for link in re.findall(r"\]\(([^)#\s]+)(?:#[\w-]*)?\)|src=\"([^\"]+)\"", text):
        to = link[0] or link[1]
        if not re.match(r"https?:|mailto:|\.\./\.\./", to) and not (path.parent / to).exists():
            lost.append(f"{path.relative_to(ENGINE).as_posix()} links to {to}")
    marks = {re.sub(r"[^\w\- ]", "", h.lower()).strip().replace(" ", "-") for h in re.findall(r"^#+ (.+)$", text, re.M)}
    lost += [f"{path.relative_to(ENGINE).as_posix()} links to its part #{m}" for m in re.findall(r"\]\(#([\w-]+)\)", text) if m not in marks]
check(lost, "all the links go somewhere")

lost = []
for path in documents:
    lines = path.read_text(encoding="utf-8").splitlines()
    starts = [i for i, l in enumerate(lines) if l.startswith("|") and (not i or not lines[i - 1].startswith("|"))]
    lost += [f"{path.relative_to(ENGINE).as_posix()}:{i + 1}" for i in starts if i + 1 == len(lines) or not re.fullmatch(r"[|:\- ]+", lines[i + 1])]
check(lost, "no table is cut in two by an empty line")

known = names.names()[0]
lost = []
for path in documents:
    if path.name == "CHANGELOG.md":  # it also tells what is gone
        continue
    text = path.read_text(encoding="utf-8")
    for one in set(re.findall(r"`(\w+_\w+)\(\)`", text)):
        if one not in known and one not in rules + read("CMakeLists.txt") and not re.search(rf"\b{one}\(", "".join(p.read_text(encoding="utf-8") for p in (ENGINE / "examples").glob("*/main.c"))):
            lost.append(f"{path.relative_to(ENGINE).as_posix()} speaks of {one}()")
    lost += [f"{path.relative_to(ENGINE).as_posix()} speaks of {f}" for f in set(re.findall(r"`((?:src|tests|tools|art|shaders)/[\w/]+\.\w+)`", text)) if not (ENGINE / f).exists() and f != "art/draw.py"]  # that one is of the game
check(lost, "what they name exists")

count = {"eleven": 11, "ten": 10, "twelve": 12, "nine": 9, "eight": 8, "thirteen": 13}
kinds = len(list((ENGINE / "skills/genres/references").glob("*.md")))
check([f"{path.name}: {word} kinds, and there are {kinds}" for path in documents if path.name != "CHANGELOG.md" for word in re.findall(r"(\w+) kinds of games", path.read_text(encoding="utf-8")) if count.get(word.lower(), kinds) != kinds], "the numbers are right")
check([] if "## " in changes and len(changes.split("## ")[1]) > 40 else ["it is empty"], "the changelog says what is new")
sys.exit(bool(bad))
