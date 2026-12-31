"""Tests of the MCP server, talking to it as an agent does. It needs the examples built: python tests/mcp_test.py"""
import json
import pathlib
import subprocess
import sys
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
check(use("play", do=["ok"])[0], "nothing can be played before opening it")
wrong, says, kinds = use("start", folder=str(ENGINE), which="hello")
check(not wrong and "image" in kinds and "Press me" in says, "a game opens, and is seen as text and as a picture")
wrong, says, _ = use("play", do=["wait 1", "press Press me", "wait 0.5"], see=False)
check(not wrong and json.loads(says)["values"] == {"count": 1}, "a button is pressed by what it says")
wrong, says, _ = use("change", values={"count": 41}, see=False)
wrong, says, _ = use("play", do=["press 1", "until count >= 42 5", "step 1"], see=False)
check(not wrong and "Presses: 42" in says, "a value is changed, and the game goes on from there")
check(use("play", do=["until count > 99 1"])[0], "until gives up when time is over")
check(len(use("play", do=["wait 0.4"], film=4)[2]) == 5, "a film has several pictures")
wrong, says, kinds = use("listen")
check(not wrong and not json.loads(says)["silent"] and "audio" in kinds, "and it is heard")
check(use("play", do=["fly away"])[0] and use("play", do=["press Nothing"])[0], "what cannot be done is said, and nothing breaks")
check(not use("play", do=["step"], see=False)[0] and use("play", do=[7])[0] and use("play", do=["press"])[0], "nor with something half written")
before = time.monotonic()
wrong, says, _ = use("play", do=["press Quit"], see=False)
check(wrong and "code 0" in says, "a game that closes does not take the server with it")
check(time.monotonic() - before < 5, "and it closes at once")
check(ask("ping") == {}, "the server is still there")
server.stdin.close()
check(server.wait(10) == 0, "and it leaves when it is told")
sys.exit(bool(bad))
