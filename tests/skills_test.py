"""Tests of the skills: that agents can find them, that what they name exists, and that their scripts work."""
import pathlib
import re
import subprocess
import sys
import tempfile
import wave

ENGINE = pathlib.Path(__file__).resolve().parent.parent
bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


def runs(*args, cwd=ENGINE):
    done = subprocess.run([sys.executable, *map(str, args)], cwd=cwd, capture_output=True, text=True, encoding="utf-8")
    return done.returncode, done.stdout + done.stderr


skills = sorted((ENGINE / "skills").glob("*/SKILL.md"))
names = {p.parent.name for p in skills}
code = "\n".join(p.read_text(encoding="utf-8") for where in ("src", "modules") for p in (ENGINE / where).rglob("*.h"))
for path in skills:
    pages = sorted(path.parent.glob("references/*.md"))
    text, name = path.read_text(encoding="utf-8"), path.parent.name
    head = re.match(r"---\n(.*?)\n---\n", text, re.S)
    fields = dict(line.split(": ", 1) for line in head[1].splitlines()) if head else {}
    says = fields.get("description", "")
    check(fields.get("name") == name and re.fullmatch(r"[a-z0-9]+(-[a-z0-9]+)*", name) is not None, f"{name}: it is called as its folder")
    check(40 < len(says) <= 1024 and "Use it" in says and "<" not in says and ": " not in says, f"{name}: it says what it does and when to use it")
    check(len(text.splitlines()) < 300, f"{name}: it is short")
    told = text
    text += "".join(p.read_text(encoding="utf-8") for p in pages)
    lost = [f"references/{p.name} in its own list" for p in pages if f"references/{p.name}" not in told]
    lost += [s for s in re.findall(r"`(references/[\w.]+)`", told) if not (path.parent / s).exists()]
    lost += [s for s in re.findall(r"`(?:python )?(scripts/[\w.]+)", text) if not (path.parent / s).exists()]
    lost += [s for s in re.findall(r"`((?:examples|art|docs)/[\w/.]+\.\w+)`", text) if not s.endswith(("draw.py",)) and not (ENGINE / s).exists()]
    called = set(re.findall(r"\b((?:draw|text|image|transform|ui|sound|music|settings|tiles|tile_map|tile_set|camera|sprite|particles|door|chance|confetti|note|motion|come|transition|layout|rect|paths|count|color|input|spring|curve|player_file|prompt|online|smooth|together|phones)_[a-z_]+)\(", text))
    lost += [f + "()" for f in called if not re.search(rf"\b{f}\(", code)]
    lost += [e for e in re.findall(r"\b(?:EFFECT|COLOR|EASE|COME|TRANSITION|TILE)_[A-Z]+", text) if e not in code]
    check(not lost, f"{name}: what it names exists" + "".join(f", but not {s}" for s in lost))
check(all(f"`{n}`" in (ENGINE / "skills/make-game/SKILL.md").read_text(encoding="utf-8") for n in names - {"make-game"}), "make-game speaks of all the others")

sys.path.insert(0, str(ENGINE / "tools"))
import names as engine_names  # noqa: E402

for wrong, right in {"DrawCircleFilled": "draw_circle", "LoadTexture": "image_load", "play_sound": "sound_play", "draw_rectangle": "draw_rect", "draw_string": "text_draw", "camera_update": "camera_follow", "tilemap_draw": "tile_set_draw", "spawn_particles": "particles_throw", "random_range": "random_between", "draw_sprite": "sprite_draw", "online_send_message": "online_send", "together_do_step": "together_step"}.items():
    close = engine_names.like(wrong, 5, "function")
    check(right in close, f"who writes {wrong} is told {right}" + ("" if right in close else f", and not {close}"))
says = " ".join(
    engine_names.help_with(
        """main.c:4:5: error: 'ImageStyle' has no member named 'alpha'
main.c:5:5: error: too few arguments to function 'text_draw'
main.c:6:5: error: 'COLOR_RED' undeclared (first use in this function)
main.c:1:10: fatal error: graphics/camera.h: No such file or directory
main.c:7:5: error: implicit declaration of function 'tiles_move'
main.c:8:5: error: unknown type name 'ParticleType'
main.c:9:13: error: conflicting types for 'draw_hole'; have 'void(float,  float)'"""
    )
)
check(all(w in says for w in ("float opacity", "Font font, float size", "COLOR_ORANGE", "draw/camera.h", 'needs #include "rules/tiles.h"', "ParticleKind", "draw_hole is already the name")), "the mistakes of the compiler are explained")
check(engine_names.like("quantum_flux", 3) == [], "what looks like nothing is not made up")

names_and_words = sum(len(p.parent.name) + len(re.search(r"(?m)^description: (.+)$", p.read_text(encoding="utf-8"))[1]) for p in (ENGINE / "skills").glob("*/SKILL.md"))
check(names_and_words < 8000, f"the list of all of them is short enough for an agent to read it whole: {names_and_words} letters")

repeats = ENGINE / "skills/clean-code/scripts/repeats.py"
foe = """static void NAME_step(Foe *foe, float dt) {
    foe->timer -= dt;
    if (foe->mode == WARNS && foe->timer <= 0) {
        foe->mode = ATTACKS;
        foe->timer = SECONDS;
        sound_play(S_HIT, .5f, 1);
    } else if (foe->mode == ATTACKS) {
        foe->at.x += foe->way.x * SPEED * dt;
        foe->at.y += foe->way.y * SPEED * dt;
        foe->mode = foe->timer <= 0 ? RESTS : ATTACKS;
    }
}
"""
bat, rat = foe.replace("NAME", "bat").replace("SECONDS", "1.5f").replace("SPEED", "90"), foe.replace("NAME", "rat").replace("SECONDS", ".4f").replace("SPEED", "RAT_SPEED").replace("foe->", "r->")
with tempfile.TemporaryDirectory() as t:
    game = pathlib.Path(t) / "game"
    (game / "src").mkdir(parents=True)
    (game / "main.c").write_text("#include <math.h>\n\n" + bat, encoding="utf-8")
    (game / "src/rat.c").write_text(rat, encoding="utf-8")
    wrong, says = runs(repeats, game)
    check(wrong == 1 and "src/rat.c:1-" in says and "main.c:3-" in says, "two enemies that are the same with other names and numbers are found, with their lines")
    (game / "src/rat.c").write_text("// apart: the rat will have steps of its own\n" + rat, encoding="utf-8")
    check(runs(repeats, game)[0] == 0, "unless somebody says why they are apart")
    (game / "src/rat.c").write_text("static const int RATS[][3] = {" + "{1, 2, 3}, " * 60 + "};\nvoid rats(void) {\n" + "    draw_circle(1, 2, 3, RED);\n" * 30 + "}\n", encoding="utf-8")
    check(runs(repeats, game)[0] == 0, "a table, and many circles in a row, are not repeats")
for part in ["src", *(f"modules/{p.name}" for p in (ENGINE / "modules").iterdir() if p.is_dir())]:
    wrong, says = runs(repeats, ENGINE / part)
    check(wrong == 0, f"in {part} nothing is written twice" + (f": {says}" if wrong else ""))

planner, pages = ENGINE / "skills/plan-game/scripts/check_plan.py", ENGINE / "skills/plan-game/references"
check(runs(planner, pages / "example.md")[0] == 0, "the plan of the example is ready")
wrong, says = runs(planner, pages / "template.md")
check(wrong == 1 and "gaps of the template" in says, "the one that is not filled in is not")
with tempfile.TemporaryDirectory() as t:
    plan, good = pathlib.Path(t) / "PLAN.md", (pages / "example.md").read_text(encoding="utf-8")
    plan.write_text(good.replace("- [ ] The foam is seen", "- [x] The foam is seen", 1), encoding="utf-8")
    check("without saying what has been seen" in runs(planner, t)[1], "nothing is marked without saying what has been seen")
    plan.write_text(re.sub(r"What came out: .+", "What came out: Not played yet; the first build is the toy.", good), encoding="utf-8")
    check("make the toy" in runs(planner, t)[1], "not having tried it is not an answer")
    plan.write_text(re.sub(r"What came out: .+", "What came out: *to be filled after playing the toy.*", good), encoding="utf-8")
    check("make the toy" in runs(planner, t)[1], "nor is saying that it will be")
    done = re.sub(r"(?m)^- \[ \] (.+)$", r"- [x] \1 -> played", good)
    plan.write_text(done, encoding="utf-8")
    check("10 of 10" in (says := runs(planner, t)[1]) and "it is finished" in says, "with all of it seen, it is finished")
    plan.write_text(re.sub(r"(?m)^- \[ \] (A pause|Closing).+\n", "", good), encoding="utf-8")
    says = runs(planner, t)[1]
    check("pausing at the worst moment" in says and "opening it again" in says and "pausing" not in runs(planner, pages / "example.md")[1], "what goes around the rules is asked for")
    plan.write_text(good.replace("Must have:\n", "Must have:\n- One player: 18 units wide, 40 units/second, 30 units/second while creeping.\n"), encoding="utf-8")
    check("crossing the screen takes 32 s" in runs(planner, t)[1], "a hero that is slow so that the game lasts is told so")
    plan.write_text((boss := good.replace("Must have:\n", "Must have:\n- 1 boss, with 3 attacks.\n")), encoding="utf-8")
    told = "where one goes back to" in runs(planner, t)[1]
    plan.write_text(boss.replace("- [ ] The simple bot", "- [ ] Losing against the boss goes back to its door\n- [ ] The simple bot"), encoding="utf-8")
    check(told and "where one goes back to" not in runs(planner, t)[1], "and so is a boss that sends one back to the start")
    plan.write_text(good.replace("A crab moves house on a beach", "A keeper gathers the last stars before the shadows"), encoding="utf-8")
    check("the first idea" in runs(planner, t)[1], "an idea that any agent has is told so")
    plan.write_text(re.sub(r"(?s)Will not have:.*?(?=\n## )", "", good).replace("What came out: with", "What came: with"), encoding="utf-8")
    wrong, says = runs(planner, t)
    check(wrong == 1 and "Will not have" in says and "make the toy" in says, "without the toy, or without leaving anything out, it is not ready")

sys.path[:0] = [str(ENGINE / "skills/accessibility/scripts"), str(ENGINE / "skills/writing/scripts")]
import check_texts  # noqa: E402
import colors  # noqa: E402
import flashes  # noqa: E402

fast, slow, soft = ([[float(i // 3 % 2) for i in range(120)]], [[float(i % 21 < 4) for i in range(120)]], [[0.5 + 0.04 * (i % 2) for i in range(120)]])
check(flashes.worst(fast)[0] > flashes.MOST >= flashes.worst(slow)[0] > 0 == flashes.worst(soft)[0], "flashes are counted: many are bad, three in a second are not, and trembling a bit is nothing")
white = bytes((255, 255, 255, 255)) * (160 * 90)
check(all(abs(v - 1) < 1e-6 for v in flashes.lights(white, 160, 90)) and max(flashes.lights(bytes(len(white)), 160, 90)) == 0, "white is all the light, and black none")
walks = []
for at in range(100):  # somebody dark of 50 units, who crosses a light screen
    seen = bytearray(white)
    for y in range(20, 27):
        seen[(y * 160 + at) * 4 : (y * 160 + at + 6) * 4] = bytes((0, 0, 0, 255)) * 6
    walks.append(flashes.lights(seen, 160, 90))
check(flashes.worst(list(zip(*walks)))[0] == 0, "somebody who walks by is not a flash")
check(colors.far("E2453C", "4CAF50") > 60 and colors.far("E2453C", "4CAF50", "without green") < colors.APART, "a red and a green are the same for who does not see green")
check(all(colors.far("F28C28", "2F6FDE", eyes) > 60 for eyes in colors.EYES), "an orange and a blue are not")
wrong, better = check_texts.look({"en": {"a": "{ok} go on", "b": "Lives: %d", "c": "You have lost again", "d": "Play"}, "es": {"a": "seguir", "b": "Vidas: %d", "c": "You have lost again"}})
check(len(wrong) == 2 and "signs" in wrong[0] + wrong[1] and "d is missing" in wrong[0] + wrong[1] and len(better) == 1 and "the same as" in better[0], "what is missing in a language, or is still in another, is found")
bad_texts = [p.parent.parent.parent.name for p in (ENGINE / "examples").glob("*/assets/lang/en.txt") if check_texts.look({q.stem: check_texts.texts_of(q) for q in p.parent.glob("*.txt")})[0]]
check(not bad_texts, "the texts of the examples are in all their languages" + "".join(f", but not in {n}" for n in bad_texts))

FOR_SEVERAL = {"turn-battles", "rpg-pieces", "fair-play"}  # pages that are not a kind of game
parts = ("**The loop:**", "**What it promises:**", "## What the best ones do", "## Made with", "## First numbers", "## How it grows", "## What goes wrong nearly always", "## The smallest one that is already fun", "## To check it", "From: ")
pages = [p for p in sorted((ENGINE / "skills/genres/references").glob("*.md")) if p.stem not in FOR_SEVERAL]
lost = [f"{p.stem}: {w}" for p in pages for w in parts if p.read_text(encoding="utf-8").count(w) != 1 and not (w == "From: " and w in p.read_text(encoding="utf-8"))]
lost += [f"{p.stem} is long" for p in pages if len(p.read_text(encoding="utf-8").split()) > 900]
others = {p.stem for p in pages} | names | FOR_SEVERAL
for p in pages:  # each `name` on its own is another page or another skill
    ends = re.search(r"(?m)^Also: (.+)$", p.read_text(encoding="utf-8"))
    lost += [f"{p.stem} sends to {w}" for w in re.findall(r"`([a-z-]+)`", ends[1] if ends else "") if w not in others] + ([] if ends else [f"{p.stem} sends nowhere"])
check(not lost, "all the kinds of games have the same parts" + "".join(f", but not {w}" for w in lost))

index = (ENGINE / "skills/genres/SKILL.md").read_text(encoding="utf-8").lower()
lost = [n for n in ("tower defense", "roguelike", "platformer", "tycoon", "visual novel", "idle", "match-3", "shmup", "beat 'em up", "party game", "walking simulator", "rts", "city builder", "survivors-like", "clicker", "persona-like", "jrpg", "endless runner", "point and click") if n not in index]
check(not lost, "a kind of game is found by the name that people give it" + "".join(f", but not {n}" for n in lost))

sys.path.insert(0, str(ENGINE / "skills/playtest/scripts"))
from bot import Person  # noqa: E402

somebody = Person()
late = [somebody.sees({"time": i / 60})["time"] for i in range(120)]
check(all(0.27 < i / 60 - late[i] < 0.31 for i in range(20, 120)) and late[0] == 0, "a bot that is like a person knows what was there a moment ago")
tries = [Person(seed=i).presses_in(30) for i in range(2000)]
wide = [sum((t - 30) ** 2 for t in [Person(good, i).presses_in(30) for i in range(2000)]) ** 0.5 / 2000**0.5 / 60 for good in (True, False)]
check(abs(sum(tries) / 2000 - 30) < 0.2 and 0.03 < wide[0] < 0.042 and 0.054 < wide[1] < 0.068 and min(Person(seed=i).presses_in(0) for i in range(50)) == 0, "and misses the moment as people do")

prices, said = ENGINE / "skills/economy/scripts/economy.py", (ENGINE / "skills/economy/SKILL.md").read_text(encoding="utf-8")
with tempfile.TemporaryDirectory() as t:
    one = pathlib.Path(t) / "economy.txt"

    def priced(text):
        one.write_text(text, encoding="utf-8")
        return runs(prices, one)

    example = re.search(r"```\n(income.*?)```", said, re.S)[1]
    check(priced(example)[0] == 0, "the prices of the example of economy are good")
    check("money from nothing" in priced(example.replace("2 shard", "8 shard"))[1], "what makes money from nothing is found")
    check("from nothing" in priced("income a 50\nbuy b 50\nagain c 9 1.2\nturn 10 money 1 apple\nturn 1 apple 12 money\n")[1], "also buying and selling")
    wrong, says = priced("income a 10 90\ncost rent 40\nbuy hat 60\nagain c 9 1.2\n")
    check(wrong == 1 and "who plays badly runs out of money in run 1" in says and "never" in says, "and so is who gets stuck")
    check("nothing to spend on" in priced("income a 50\nbuy b 50\n")[1], "and when there is nothing left to want")
    check(all("is not understood" in priced(bad)[1] and "Traceback" not in priced(bad)[1] for bad in ("income a", "buy x nan", "income a 1 every 0", "gives a 3")), "a line that is wrong is said, with its number")

sys.path[:0] = [str(ENGINE / "skills/change-game/scripts"), str(ENGINE / "skills/finish-game/scripts")]
import before_after  # noqa: E402
import last_look  # noqa: E402

plain, other = [bytearray(b"\x40" * 30) for _ in range(10)], [bytearray(b"\x40" * 30) for _ in range(10)]
other[2][6:9] = b"\xff\xff\xff"
other[3][0] += 4  # nobody would see it
much, marked = before_after.compare(plain, other)
check(before_after.compare(plain, plain)[0] == 0 and abs(much - 1) < 0.01 and marked[2][6:9] == b"\xff\x30\x30", "what has changed in a picture is found, and only that")
was, now = {"texts": ["a"], "buttons": [], "values": {"lives": 3, "x": 1}}, {"texts": ["a"], "buttons": [], "values": {"lives": 2, "x": 1, "new": 0}}
check(before_after.told(was, was) == [] and before_after.told(was, now) == ["lives: 3 -> 2", "new: None -> 0"], "and in the values")
check(before_after.moments_of("# mine\ntitle: wait 2\nhole: press Play; hold right\n") == [("title", ["wait 2"]), ("hole", ["press Play", "hold right"])], "the moments are read as they are written in the skill")
somebody = last_look.random.Random(1)
done = {last_look.anything(somebody, {"buttons": [{"says": "Play", "id": 4}, {"says": "", "id": 9}], "controls": ["run"]})[0] for _ in range(400)}
check({"press Play", "press 9", "tap run", "back", "pause", "hold right"} <= done, "who presses anything presses all that there is")

checker, cave = ENGINE / "skills/level-design/scripts/check_map.py", ENGINE / "examples/caves/assets/maps/cave.txt"
check(runs(checker, cave)[0] == 0, "the map of the caves can be finished")
with tempfile.TemporaryDirectory() as t:
    broken = pathlib.Path(t) / "broken.txt"
    broken.write_text(cave.read_text(encoding="utf-8").replace("===", "   "), encoding="utf-8")
    wrong, says = runs(checker, broken)
    check(wrong == 1 and "nobody can reach the F" in says, "without its ledges it cannot, and it says so")
    hole = pathlib.Path(t) / "hole.txt"
    hole.write_text("#            #\n# P         F#\n#####  #######\n#####  #######\n#####  #######\n#####  #######\n#####  #######\n##############\n", encoding="utf-8")
    wrong, says = runs(checker, hole)
    check(wrong == 1 and "cannot be reached any more" in says, "a hole from which nobody gets out is told, though the goal can be reached")
    arena = pathlib.Path(t) / "arena.txt"
    arena.write_text("#        #\n# P  o   #\n##########\n", encoding="utf-8")
    check(runs(checker, arena)[0] == 0, "a map without a goal is not a mistake")
    maker = ENGINE / "skills/sound/scripts/effects.py"
    wrong, says = runs(maker, t)
    made = sorted(pathlib.Path(t).glob("*.wav"))
    good = len(made) == 12
    for one in made:
        with wave.open(str(one)) as w:
            data = memoryview(w.readframes(w.getnframes())).cast("h")
            good = good and w.getframerate() == 48000 and 0.2 < max(map(abs, data)) / 32768 < 0.9 and abs(data[-1]) < 600 and 0.02 < len(data) / 48000 < 1.6
    check(not wrong and good, "the effects are made: none is silent, too loud or cut")
    draw = pathlib.Path(t) / "draw.py"
    block = re.search(r"```python\n(from pixels.*?)```", (ENGINE / "skills/pixel-art/SKILL.md").read_text(encoding="utf-8"), re.S)[1]
    tiles = re.findall(r"```python\n(.*?)```", (ENGINE / "skills/pixel-art/SKILL.md").read_text(encoding="utf-8"), re.S)[1]
    (pathlib.Path(t) / "pixels.py").write_bytes((ENGINE / "skills/pixel-art/scripts/pixels.py").read_bytes())
    draw.write_text(block + tiles, encoding="utf-8")
    wrong, says = runs(draw, cwd=t)
    made = [pathlib.Path(t) / f for f in ("look.png", "assets/art/sheet.png", "assets/art/tiles.png")]
    check(not wrong and all(f.exists() and f.read_bytes().startswith(b"\x89PNG") for f in made), "the examples of pixel-art draw what they say" + ("" if not wrong else says[-300:]))
sys.exit(bool(bad))
