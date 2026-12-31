"""Plays a game of C-Indie Engine from a program: for bots, and for trying a thing a hundred times.

    from bot import Player

    game = Player("/path/to/cindie-engine", "/path/to/my-game")
    now = game.play("press Play", "wait 0.5")        # what is on the screen: now["values"], now["buttons"], now["texts"], now["notes"]
    while now["values"]["lives"] > 0:
        x = now["values"]["hero.x"]
        now = game.play("ok" if x > 600 else "step 1", "step 2")
    game.picture("end.png")
    game.close()

It uses the MCP server of the engine, so it understands the same words as the tool play. Without pictures it plays far faster than a person.
"""
import base64
import json
import pathlib
import subprocess
import sys


class Player:
    def __init__(self, engine, folder, which=None, **start):
        server = pathlib.Path(engine) / "tools" / "mcp.py"
        self.server = subprocess.Popen([sys.executable, str(server)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding="utf-8")
        self.asked = 0
        self.now, _ = self.use("start", folder=str(folder), **({"which": which} if which else {}), **start)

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
            says.setdefault("notes", [])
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
