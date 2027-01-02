"""Tests of the MCP server, talking to it as an agent does. It needs the examples built: python tests/mcp_test.py"""
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time

ENGINE = pathlib.Path(__file__).resolve().parent.parent
server = subprocess.Popen([sys.executable, str(ENGINE / "tools/mcp.py")], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding="utf-8")
asked = bad = 0


def ask(method, **params):
    global asked
    asked += 1
    server.stdin.write(json.dumps({"jsonrpc": "2.0", "id": asked, "method": method, "params": params}) + "\n")
    server.stdin.flush()
    answer = json.loads(server.stdout.readline())
    assert answer["id"] == asked
    return answer.get("result")


def use(tool, **args):
    result = ask("tools/call", name=tool, arguments=args)
    texts = [c["text"] for c in result["content"] if c["type"] == "text"]
    return result.get("isError", False), texts[0], [c["type"] for c in result["content"]]


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


hello = ask("initialize", protocolVersion="2025-06-18", capabilities={}, clientInfo={"name": "test", "version": "1"})
check("instructions" in hello and hello["serverInfo"]["name"] == "cindie-engine", "it introduces itself, and says how to work")
names = {t["name"] for t in ask("tools/list")["tools"]}
check({"new_game", "build", "start", "play", "change", "listen", "save_test", "run_tests", "read_docs"} <= names, "it says what it can do")
check("draw_rect" in use("read_docs", about="gfx")[1] and "EFFECT_HOLO" in use("read_docs", about="hologram")[1] + use("read_docs", about="HOLO")[1], "the documentation can be read, and searched")
check("Spelunky" in use("read_docs", about="level-design")[1] and "scripts" in use("read_docs", about="skill pixel-art")[1] and "deck" in use("read_docs", about="genres/deckbuilder")[1], "and so can the skills, and their pages")
check("mesh_hills" in use("read_docs", about="space/space.h")[1] and "physics/physics.h" in use("read_docs", about="physics")[1], "and the headers of the modules, by their name")
check(use("play", do=["ok"])[0], "nothing can be played before opening it")
wrong, says, kinds = use("start", folder=str(ENGINE), which="hello")
check(not wrong and kinds.count("text") == 2 and "image" in kinds and "Press me" not in says, "a game opens, and what has not come in yet is not said to be there")
wrong, says, kinds = use("play", do=["step 40"])
check(not wrong and "image" in kinds and "Press me" in says, "a bit later it is seen, as text and as a picture")
wrong, says, _ = use("play", do=["wait 1", "press Press me", "wait 0.5"], see=False)
check(not wrong and json.loads(says)["values"] == {"count": 1}, "a button is pressed by what it says")
wrong, says, _ = use("change", values={"count": 41}, see=False)
wrong, says, _ = use("play", do=["press 1", "until count >= 42 5", "until count == 42 1", "step 1"], see=False)
check(not wrong and "Presses: 42" in says, "a value is changed, and the game goes on from there")
wrong, says, _ = use("change", count=7, see=False)
check(not wrong and json.loads(says)["values"]["count"] == 7 and use("change")[0], "also if it is not put inside of values, which small models forget")
wrong, says, _ = use("change", values={"count": True}, see=False)
check(not wrong and json.loads(says)["values"]["count"] == 1, "and true is 1")
check("input_move(void)" in (says := use("read_docs", about="input")[1]) and "mouse_down" in says, "what has to do with input comes together, though it is in two headers")
check(use("play", do=["until count > 99 1"])[0], "until gives up when time is over")
check(len(use("play", do=["wait 0.4"], film=4)[2]) == 5, "a film has several pictures")
wrong, says, _ = use("measure", seconds=0.5)
check(not wrong and "to think" in says and "last time" not in says and "last time" in use("measure", seconds=0.5)[1], "how long each picture takes is measured, and compared with the time before")
check("Púlsame" in use("play", do=["language es", "step 2"], see=False)[1] and "not in that language" in use("play", do=["language ja", "language en", "step 2"], see=False)[1], "it is seen in another language, if there is one")
check("no setting" in use("play", do=["setting kalm 1", "step 1"], see=False)[1] and "no setting" not in use("play", do=["setting calm 1", "step 1", "setting calm 0"], see=False)[1], "and with other options")
wrong, says, kinds = use("listen")
check(not wrong and not json.loads(says)["silent"] and "audio" in kinds, "and it is heard")
check(use("play", do=["fly away"])[0] and use("play", do=["press Nothing"])[0], "what cannot be done is said, and nothing breaks")
check(not use("play", do=["step"], see=False)[0] and use("play", do=[7])[0] and use("play", do=["press"])[0], "nor with something half written")
before = time.monotonic()
wrong, says, _ = use("play", do=["press Quit"], see=False)
check(wrong and "code 0" in says, "a game that closes does not take the server with it")
check(time.monotonic() - before < 5, "and it closes at once")

sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

with tempfile.TemporaryDirectory() as t:
    made = pathlib.Path(t) / "one"
    subprocess.run([sys.executable, str(ENGINE / "tools/new_game.py"), str(made), "One"], check=True, stdout=subprocess.DEVNULL)
    check((made / "PLAN.md").read_text(encoding="utf-8").startswith("# One\n") and "is not ready" in mcp.plan_of(made), "a new game has its plan, and who builds it is told that it is empty")
    (made / "PLAN.md").write_text((ENGINE / "skills/plan-game/references/example.md").read_text(encoding="utf-8"), encoding="utf-8")
    check("without the number of the play" in mcp.plan_of(made), "what came out of the toy needs the number of the play where it was seen")
    (made / "tests").mkdir(exist_ok=True)
    log, good = made / "tests/played.jsonl", (made / "PLAN.md").read_text(encoding="utf-8").replace("What came out: with", "What came out: r1: with")
    log.write_text(json.dumps({"play": "r1", "code": mcp.code_of(made), "do": ["wait 1"]}) + "\n", encoding="utf-8")
    (made / "PLAN.md").write_text(good, encoding="utf-8")
    check("0 of 10" in mcp.plan_of(made) and "The next one" in mcp.plan_of(made), "and once it is filled in, what has not been seen yet")
    check("Of the 5 colours of PLAN.md, 0 are in the code" in mcp.plan_of(made), "who draws with colours that are not those of the plan is told so")
    foam = "- [ ] The foam is seen 2 s before each wave, and the wave gets exactly to it"
    (made / "PLAN.md").write_text(good.replace(foam, foam.replace("[ ]", "[x]") + " -> seen, and it is fine"), encoding="utf-8")
    check("without the number of the play" in mcp.plan_of(made), "what is marked needs it too")
    (made / "PLAN.md").write_text(good.replace(foam, foam.replace("[ ]", "[x]") + " -> r9: 2 s"), encoding="utf-8")
    check("r9, which has never been played" in mcp.plan_of(made), "and it has to be true")
    (made / "PLAN.md").write_text(good.replace(foam, foam.replace("[ ]", "[x]") + " -> r1: 2 s"), encoding="utf-8")
    check("1 of 10" in mcp.plan_of(made), "then it counts")
    log.unlink()
    (made / "PLAN.md").unlink()
    check(mcp.plan_of(made) == "", "a game without a plan is left alone")
    check(mcp.repeated_in(made) == "", "in a new game nothing is written twice")
    check(mcp.taken_from(made) == "", "nor does it look like any example")
    shutil.copy(ENGINE / "examples/neon/main.c", made / "taken.c")
    check("examples/neon" in mcp.taken_from(made), "who begins from the code of an example is told that it still looks like it")
    (made / "taken.c").unlink()
    once = "void ONE(Foe *foe, float dt) {\n" + "".join(f"    foe->{w} -= dt * {i};\n    if (foe->{w} < {i}) {{\n        foe->{w} = {i} + foe->base;\n        {w}_now(foe);\n    }}\n" for i, w in enumerate(("warn", "hit", "rest", "turn", "look"))) + "}\n"
    (made / "foes.c").write_text(once + once.replace("ONE", "two"), encoding="utf-8")
    check("foes.c:28-" in mcp.repeated_in(made) and "// apart:" in mcp.repeated_in(made), "and who writes the same again is told where")


check("the other way" in mcp.goes_wrong(1, ("hero", 637), ("hero", 293), 1), "a hero that goes left when right is held is told")
check("on its own" in mcp.goes_wrong(0, ("hero", 300), ("hero", 40), 2), "and so is one that moves with nothing held")
check(not mcp.goes_wrong(1, ("hero", 300), ("hero", 500), 1) and not mcp.goes_wrong(1, ("hero", 300), ("hero", 300), 1) and not mcp.goes_wrong(0, ("hero", 300), ("hero", 310), 2), "but not one that goes where it has to, nor one in front of a wall")
check("COLOR_OF_YOURS_1" in mcp.read_docs("neon")[0] and "0x" not in mcp.read_docs("neon")[0] and "here go yours" in mcp.read_docs("neon")[0], "the code of an example comes without its look")
check(mcp.read_docs("neon whole")[0] == (ENGINE / "examples/neon/main.c").read_text(encoding="utf-8") and mcp.read_docs("caves")[0], "unless it is asked for, and by any of its names")


def caves(*do):
    wrong, says, _ = use("play", do=list(do), see=False)
    return {} if wrong else json.loads(says)["values"]


use("start", folder=str(ENGINE), which="caves")
was = caves("wait 0.5")
check(was["hero.on_floor"] and was["lives"] == 3, "in the caves, the hero stands on the map")
now = caves("hold right", "wait 0.3", "ok", "wait 0.8", "hold nothing")
check(now["hero.x"] > was["hero.x"] + 200 and now["coins"] > 0, "runs, jumps and takes coins")
def talks(says):
    """What the orders of a game answer, if the game itself also writes things."""
    sys.path.insert(0, str(ENGINE / "tools"))
    import mcp

    with tempfile.TemporaryDirectory() as t:
        fake = pathlib.Path(t) / "fake.py"
        fake.write_text("import sys\nprint('{\"ok\":true}', flush=True)\nfor n, _ in enumerate(sys.stdin):\n    " + says + "\n    print('{\"ok\":true,\"n\":%d}' % n, flush=True)\n", encoding="utf-8")
        real = subprocess.Popen
        mcp.subprocess.Popen = lambda args, **how: real([sys.executable, str(fake)], **how)
        try:
            game = mcp.Game(fake, False, "1280x720")
        finally:
            mcp.subprocess.Popen = real
        said = [game.order("look")["n"] for _ in range(4)]
        game.process.kill()
        game.process.wait()
        return said


def highest(*do):
    use("play", do=["let go", "do begin", "wait 0.5", *do], see=False)  # what the one before held is let go
    top = 1e9
    for _ in range(12):
        top = min(top, caves("step 3")["hero.y"])
    return top


check(talks("[print('x = 3.') for _ in range(5000)]") == [0, 1, 2, 3], "a game that writes a lot does not mix up its answers")
check(talks("[print(i, [i], {}) or print(i) or print('{}') for i in range(9)]") == [0, 1, 2, 3], "nor one that writes numbers")
check(highest("ok", "step 3", "let go") > highest("ok") + 60, "a short touch is a short jump")
check(abs(highest("tap", "step 2") - highest("ok", "step 1", "let go")) < 12 and abs(highest("tap jump", "step 2") - highest("tap", "step 2")) < 2, "and tap does both things")
check(abs(highest("control jump") - highest("ok")) < 2, "a control is used by its name")
use("play", do=["do begin", "wait 0.5"], see=False)
use("change", values={"hero.x": 1200, "hero.y": 500}, see=False)
now = caves("step 1")
use("change", values={"hero.x": now["hero.x"] + 27 + now["slime_ahead"], "hero.y": 480}, see=False)
now = caves("wait 0.5")
check(now["slimes"] == was["slimes"] - 1 and now["lives"] == 3, "steps on a slime")
use("change", values={"hero.x": 720, "hero.y": 700}, see=False)
now = caves("wait 0.3")
check(now["lives"] == 2 and abs(now["hero.x"] - was["hero.x"]) < 1, "and the spikes send them back to the start")
use("change", values={"lives": 1, "hero.x": 720, "hero.y": 700}, see=False)
caves("wait 1.2")
now = caves("press Again", "wait 0.2")
check(now.get("lives") == 3 and now["slimes"] == was["slimes"] and now["coins"] == 0, "when all is lost, it starts again")
use("start", folder=str(ENGINE), which="hello")
use("play", do=["wait 1"])
mcp.game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/hello/hello/hello{'.exe' if sys.platform == 'win32' else ''}", False, "1280x720")
mcp.review.look, look = lambda screen, file, before: ["it is crooked"], mcp.review.look
check("crooked" in mcp.wrong_on_screen() and mcp.wrong_on_screen() == "", "what is wrong on the screen is said with the picture, and only once")
mcp.review.look = look
mcp.game.close()

with tempfile.TemporaryDirectory() as t:
    end = ".exe" if sys.platform == "win32" else ""
    hello = mcp.build_folder(ENGINE, False) / f"examples/hello/hello/hello{end}"
    for k in "ab":  # many times in a row, which is when it depended on how fast the computer was
        subprocess.run([str(hello), "--sound", f"{t}/{k}.wav", "--at", "2", "--keys", ",".join(f"{0.6 + i / 10:.1f}:ok" for i in range(10))], check=True, cwd=hello.parent)
    a, b = ((pathlib.Path(t) / f"{k}.wav").read_bytes() for k in "ab")
    check(len(a) > 100000 and a == b, "the same steps are heard exactly the same")
check(ask("ping") == {}, "the server is still there")
server.stdin.close()
check(server.wait(10) == 0, "and it leaves when it is told")
sys.exit(bool(bad))
