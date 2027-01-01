"""Plays a game of C-Indie Engine from a program: for bots, and for trying a thing a hundred times.

    from bot import Player

    game = Player("/path/to/cindie-engine", "/path/to/my-game")
    now = game.play("press Play", "wait 0.5")        # what is on the screen: now["values"], now["buttons"], now["texts"], now["notes"]
    while now["values"]["lives"] > 0:
        x = now["values"]["hero.x"]
        now = game.play("ok" if x > 600 else "step 1", "step 2")
    game.picture("end.png")
    game.close()

Without a game yet, it can also make it and build it:

    game = Player("/path/to/cindie-engine")
    game.use("new_game", folder="/path/to/my-game", name="My game", letters="smooth")
    game.build("/path/to/my-game")                   # what is wrong comes as a RuntimeError
    game.start("/path/to/my-game")

A perfect bot says if a thing can be done. To know how hard it is for people, give it their mistakes:

    somebody = Person()                              # or Person(good=False), who has just begun
    seen = somebody.sees(now)                        # what they know now: what was on the screen 0.29 s ago
    steps = somebody.presses_in(12)                  # they want to press in 12 steps, and they press in 10, or in 14

It uses the MCP server of the engine, so it understands the same words as the tool play. Without pictures it plays far faster than a person.
"""
import base64
import json
import pathlib
import random
import subprocess
import sys


class Person:
    """The mistakes of a person. How late they see and how badly they aim at a moment were measured with people who played Flappy Bird:
    http://www.fdg2015.org/papers/fdg2015_paper_02.pdf"""

    SEES_LATE_S = 0.288
    MISSES_S = {True: 0.036, False: 0.061}  # who plays well, and who has just begun

    def __init__(self, good=True, seed=1):
        self.misses, self.chance, self.before = self.MISSES_S[good], random.Random(seed), []

    def sees(self, now):
        """What was on the screen a moment ago. Give it every answer of the game, in order."""
        if self.before and now["time"] < self.before[-1]["time"]:
            self.before = []  # another game
        self.before.append(now)
        while len(self.before) > 1 and self.before[1]["time"] <= now["time"] - self.SEES_LATE_S:
            self.before.pop(0)
        return self.before[0]

    def presses_in(self, steps):
        """In how many steps they press, if they wanted to do it in these. What is seen coming is missed by little; 0 at least."""
        return max(round(steps + self.chance.gauss(0, self.misses) * 60), 0)


class Player:
    def __init__(self, engine, folder=None, which=None, **start):
        server = pathlib.Path(engine) / "tools" / "mcp.py"
        self.server = subprocess.Popen([sys.executable, str(server)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding="utf-8")
        self.asked, self.now = 0, None
        if folder:
            self.start(folder, which, **start)

    def start(self, folder, which=None, **more):
        """Opens a game that is built. Again, to start from the beginning."""
        self.now, _ = self.use("start", folder=str(folder), **({"which": which} if which else {}), **more)
        return self.now

    def build(self, folder, **more):
        """Builds it, and waits until it ends, however long it takes."""
        while "still being built" in (says := self.use("build", folder=str(folder), **more)[0]):
            pass
        return says

    def use(self, tool, **args):
        """Any tool of the server: what it says, and its pictures. If it goes wrong, RuntimeError."""
        self.asked += 1
        ask = {"jsonrpc": "2.0", "id": self.asked, "method": "tools/call", "params": {"name": tool, "arguments": args}}
        self.server.stdin.write(json.dumps(ask) + "\n")
        self.server.stdin.flush()
        content = json.loads(self.server.stdout.readline())["result"]
        says = next(c["text"] for c in content["content"] if c["type"] == "text")
        if content.get("isError"):
            raise RuntimeError(says)
        pictures = [base64.b64decode(c["data"]) for c in content["content"] if c["type"] == "image"]
        try:
            says = json.loads(says)
            for kind, nothing in (("notes", []), ("buttons", []), ("texts", []), ("values", {})):  # what there is none of is not said
                says.setdefault(kind, nothing)
        except (ValueError, AttributeError):
            pass
        return says, pictures

    def play(self, *do):
        self.now, _ = self.use("play", do=list(do), see=False)
        return self.now

    def change(self, **values):
        """Changes what the game shows. For names with a dot: change(**{"hero.x": 100})."""
        self.now, _ = self.use("change", values=values, see=False)
        return self.now

    def picture(self, path):
        pathlib.Path(path).write_bytes(self.use("play", do=[])[1][-1])

    def close(self):
        self.server.stdin.close()
        self.server.wait(10)
