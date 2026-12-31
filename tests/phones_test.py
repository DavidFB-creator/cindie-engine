"""Tests of the phones: some that are made up open the page of examples/floe and play, and others try what they should not."""
import base64
import hashlib
import json
import math
import os
import pathlib
import random
import re
import socket
import struct
import sys

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


end = ".exe" if sys.platform == "win32" else ""
game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/floe/floe/floe{end}", False, "1280x720")
notes = game.order("look")["notes"]
host, secret = re.fullmatch(r"http://(127\.0\.0\.1:\d+)/(\w{5})", notes[0]).groups()
PORT = int(host.split(":")[1])


def go_on(steps=2):
    return game.order(f"step {steps}")


def ask(text, wait=6):
    """A question to the server, as it is written, and what it answers."""
    line = socket.create_connection(("127.0.0.1", PORT), 2)
    line.settimeout(0.02)
    line.sendall(text.encode() if isinstance(text, str) else text)
    said = b""
    for _ in range(wait):
        go_on()
        try:
            while part := line.recv(65536):
                said += part
            break
        except TimeoutError:
            continue
        except OSError:
            break
    line.close()
    return said


def question(path, **more):
    lines = {"Host": host, **{k.replace("_", "-"): v for k, v in more.items()}}
    return f"GET {path} HTTP/1.1\r\n" + "".join(f"{k}: {v}\r\n" for k, v in lines.items() if v) + "\r\n"


class Phone:
    def __init__(self, name, who=None):
        self.line = socket.create_connection(("127.0.0.1", PORT), 2)
        self.line.settimeout(0.02)
        self.rest, self.sees, self.me, self.gone = b"", {}, {}, False
        key = base64.b64encode(os.urandom(16)).decode()
        self.line.sendall(question(f"/{secret}/talk", Origin=f"http://{host}", Upgrade="websocket", Connection="Upgrade", Sec_WebSocket_Key=key, Sec_WebSocket_Version="13").encode())
        while b"\r\n\r\n" not in self.rest:
            go_on()
            self.read()
        head, self.rest = self.rest.split(b"\r\n\r\n", 1)
        self.accepted = base64.b64encode(hashlib.sha1((key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()) in head
        self.who = who or "".join(random.choices("abcdefghijklmnopqrstuvwxyz", k=16))
        self.say(f"i {self.who} {name}")

    def read(self):
        try:
            part = self.line.recv(65536)
            self.rest += part
            self.gone = not part
        except TimeoutError:
            pass
        except OSError:
            self.gone = True

    def say(self, text, what=0x81, mask=True):
        data, key = text.encode(), os.urandom(4)
        size = bytes([len(data) | 128 * mask]) if len(data) < 126 else bytes([126 | 128 * mask]) + struct.pack(">H", len(data))
        self.line.sendall(bytes([what]) + size + (key + bytes(b ^ key[i % 4] for i, b in enumerate(data)) if mask else data))

    def hear(self):
        self.read()
        while len(self.rest) >= 2:
            size, at = self.rest[1], 2
            if size == 126:
                size, at = struct.unpack(">H", self.rest[2:4])[0], 4
            if len(self.rest) < at + size:
                break
            what, text, self.rest = self.rest[0] & 15, self.rest[at : at + size], self.rest[at + size :]
            if what == 1:
                said = json.loads(text)
                (self.me if "title" in said else self.sees).update(said)
        return self.sees


try:
    page = ask(question(f"/{secret}"))
    check(page.startswith(b"HTTP/1.1 200") and page.rstrip().endswith(b"</html>") and page == ask(question(f"/{secret}/")), "whoever has the address gets the page")
    check(b"200" not in ask(question("/ABCDE"))[:15] and b"200" not in ask(question("/"))[:15], "without the secret, nothing")
    check(b"200" not in ask(question(f"/{secret}", Host="evil.example.com"))[:15], "nor if it is asked for with the name of another place")
    check(b"403" in ask(question(f"/{secret}/talk", Origin="http://evil.example.com", Sec_WebSocket_Key="x" * 22 + "=="))[:15], "a page from somewhere else cannot talk with the game")
    check(b"200" not in ask("POST /x HTTP/1.1\r\n\r\n")[:15] and ask(b"\x00\xff" * 3000) is not None, "what makes no sense gets nothing")

    ana, ben = Phone("Ana"), Phone('Be"ñ\\at')
    now = game.order("step 4") and game.order("look")
    check(ana.accepted and now["values"]["players"] == 2 and any("Be" in t["says"] and "ñ" in t["says"] for t in now["texts"]), "two phones come in, with their names")
    ana.hear(), ben.hear()
    check(ana.me["name"] == "Ana" and ben.me["name"] == 'Be"ñ\\at' and ana.me["color"] != ben.me["color"], "each one is told who they are, and gets their colour")
    check(ana.sees["choices"] and not ana.sees["stick"], "before playing, they only see how to start")
    ana.say("c 0")
    go_on(10)
    check(ana.hear()["stick"] and ana.sees["buttons"] == ["Dash"], "one starts, and there is a stick and a button")

    go_on(60)
    was = game.order("look")["values"]
    ana.say("s 100 0")
    go_on(20)
    now = game.order("look")["values"]
    check(now["first.x"] > was["first.x"] + 5, "the stick moves whoever has it")
    ana.say("s 0 0")
    ana.say("s 99999 -5 7 x")
    ana.say("s nonsense")
    ana.say("d 99")
    ana.say("u -4")
    ana.say("c 55")
    ana.say("z")
    ana.say("")
    go_on(4)
    check(all(math.isfinite(v) for v in game.order("look")["values"].values()), "what cannot be is not believed")

    ana.line.close()
    now = go_on(30) and game.order("look")
    check(now["values"]["players"] == 2, "a phone that is lost keeps its place")
    ana = Phone("Ana", ana.who)
    go_on(4)
    ana.hear()
    check(ana.me["number"] == 0 and ana.sees.get("stick"), "and when it comes back, it is the same one and sees the same")
    again = Phone("Ana", ana.who)
    go_on(4)
    check(game.order("look")["values"]["players"] == 2 and again.hear() is not None and again.me["number"] == 0, "the same page twice is only one player")

    for what, how in {"a message without its mask": lambda p: p.say("p", mask=False), "one that is enormous": lambda p: p.say("w " + "x" * 3000), "and one in pieces": lambda p: p.say("p", what=0x01)}.items():
        other = Phone("Eve")
        go_on(4)
        how(other)
        go_on(4)
        other.read()
        other.read()
        check(other.gone, what + " is not taken")
    crowd = [Phone(f"P{i}") for i in range(9)]
    go_on(4)
    check(any(p.hear().get("full") for p in crowd) and game.order("look")["values"]["players"] == 8, "when it is full, it is said")
    line = []
    for _ in range(60):
        line.append(socket.create_connection(("127.0.0.1", PORT), 2))
        line[-1].sendall(os.urandom(200))
        go_on()
    go_on(400)
    check(game.order("look")["values"]["players"] >= 1, "sixty that come in to do harm do not close it")
    for one in line:
        one.close()
finally:
    game.close()
sys.exit(bool(bad))
