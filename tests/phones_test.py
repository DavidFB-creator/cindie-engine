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
import subprocess
import sys
import time
import tempfile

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


def read_code(picture, w, area):
    """What the code that is in an area of a picture says, as a camera would read it, but without mending what is badly seen."""
    x0, y0, x1, y1 = area
    dark = lambda x, y: not any(picture[8 + (y * w + x) * 4 + i] for i in range(3))
    ys = [y for y in range(y0, y1) if any(dark(x, y) for x in range(x0, x1))]
    xs = [x for x in range(x0, x1) if any(dark(x, y) for y in range(ys[0], ys[-1]))]
    run = next(i for i in range(1, 200) if not dark(xs[0] + i, ys[0]))  # the corner is seven squares wide
    n, side = round((xs[-1] - xs[0] + 1) * 7 / run), run / 7
    at = lambda row, col: dark(int(xs[0] + (col + 0.5) * side), int(ys[0] + (row + 0.5) * side))
    if (n - 17) % 4 or not 1 <= (n - 17) // 4 <= 3:  # an address does not need a bigger one
        return f"{n} squares"
    form = sum(at(8, c) << (14 - i) for i, c in enumerate((0, 1, 2, 3, 4, 5, 7, 8))) ^ 0x5412
    mask = (lambda r, c: (r + c) % 2, lambda r, c: r % 2, lambda r, c: c % 3, lambda r, c: (r + c) % 3, lambda r, c: (r // 2 + c // 3) % 2,
            lambda r, c: r * c % 2 + r * c % 3, lambda r, c: (r * c % 2 + r * c % 3) % 2, lambda r, c: ((r + c) % 2 + r * c % 3) % 2)[form >> 10 & 7]  # fmt: skip
    taken = lambda r, c: (r < 9 and (c < 9 or c > n - 9)) or (r > n - 9 and c < 9) or r == 6 or c == 6 or (n > 21 and n - 9 <= r <= n - 5 and n - 9 <= c <= n - 5)
    bits, up, col = [], True, n - 1
    while col > 0:
        col -= col == 6
        for row in range(n - 1, -1, -1) if up else range(n):
            bits += [at(row, c) ^ (not mask(row, c)) for c in (col, col - 1) if not taken(row, c)]
        up, col = not up, col - 2
    if half := {3: 17, 2: 13}.get(form >> 13) if n == 29 else None:  # with more against mistakes, it comes in two parts, a piece of each in turns
        pieces = [bits[i : i + 8] for i in range(0, 16 * half, 8)]
        bits = sum(pieces[::2] + pieces[1::2], [])
    number = lambda i, size: sum(b << (size - 1 - k) for k, b in enumerate(bits[i : i + size]))
    return bytes(number(12 + 8 * i, 8) for i in range(number(4, 8))).decode() if number(0, 4) == 4 else f"kind {number(0, 4)}"


class Phone:
    def __init__(self, name, who=None):
        self.line = socket.create_connection(("127.0.0.1", PORT), 2)
        self.line.settimeout(0.02)
        self.line.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)  # as browsers do: or the second message waits for the first one
        self.rest, self.sees, self.me, self.gone = b"", {}, {}, False
        key = base64.b64encode(os.urandom(16)).decode()
        self.line.sendall(question(f"/{secret}/talk", Origin=f"http://{host}", Upgrade="websocket", Connection="Upgrade", Sec_WebSocket_Key=key, Sec_WebSocket_Version="13").encode())
        while b"\r\n\r\n" not in self.rest:
            go_on()
            self.read()
        head, self.rest = self.rest.split(b"\r\n\r\n", 1)
        self.accepted = base64.b64encode(hashlib.sha1((key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()) in head
        self.who = who or "".join(random.choices("abcdefghijklmnopqrstuvwxyz", k=16))
        self.say(f"i {self.who} ".encode() + (name if isinstance(name, bytes) else name.encode()))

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
        data, key = text if isinstance(text, bytes) else text.encode(), os.urandom(4)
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
    with tempfile.TemporaryDirectory() as t:
        go_on(30)
        game.order(f"inspect {t}/a.rgba")
        picture = pathlib.Path(f"{t}/a.rgba").read_bytes()
        said = read_code(picture, struct.unpack("<I", picture[:4])[0], (480, 170, 800, 490))
    check(said == notes[0], f"a camera reads the address in the code: {said}")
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
    ana.say(f"c 0 {ana.sees['n'] - 1}")
    go_on(10)
    check(ana.hear()["choices"], "what was touched in a screen that is not there any more does nothing")
    ana.say(f"c 0 {ana.sees['n']}")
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
    check(game.order("look")["values"]["players"] == 2 and again.hear() is not None and again.me["number"] == 0 and ana.hear().get("moved"), "the same page twice is only one player, and the first one is told")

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


class Host:
    """tests/phones_host.c, which shows on the phones whatever it is told."""

    def __init__(self, title):
        program = next(p for p in mcp.build_folder(ENGINE, False).glob(f"phones_host{end}"))
        self.process = subprocess.Popen([str(program)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding="utf-8")
        self.process.stdin.write(title + "\n")
        self.process.stdin.flush()
        self.address = self.process.stdout.readline().strip()

    def order(self, text):  # as if it were the door of a game, of which the phones only use "step N"
        return self.go(int(text.split()[1]))

    def go(self, steps, **screen):
        for name, value in screen.items():
            self.process.stdin.write(f"{name} {value}\n")
        self.process.stdin.write(f"go {steps}\n")
        self.process.stdin.flush()
        names = ("here", "away", "stick", "down", "pressed", "chosen", "wrote", "name")
        return [dict(zip(names, p.split("|"))) for p in self.process.stdout.readline().rstrip("\n").split("\t")[:-1]]

    def close(self):
        self.process.stdin.close()
        self.process.wait(5)


game = Host("Маленький пингвин и его приключения в море")  # so long that it has to be cut
host, secret = re.fullmatch(r"http://(127\.0\.0\.1:\d+)/(\w{5})", game.address).groups()
PORT = int(host.split(":")[1])
try:
    ana = Phone("Ana")
    game.go(4)
    ana.hear(), ana.hear()
    check(ana.me.get("title", "").startswith("Маленький") and not ana.gone, "a title that does not fit is cut between two letters")
    eve = Phone(b"B\xff\xfe\xe2\x82")
    named = game.go(4)[1]["name"]
    eve.hear()
    check(named.startswith("B") and "\ufffd" in named and eve.me["name"] == named, "a name with broken letters does not break those who read it")
    game.go(4, says='He said "\\" ' + "ñ" * 1400)
    for _ in range(4):
        ana.hear()
    check(ana.sees["says"].startswith('He said "\\" ñ') and set(ana.sees["says"][12:]) == {"ñ"}, "nor is a sentence, however long it is")

    game.go(4, says="Points 1", stick=1, buttons="Jump")
    ana.hear(), ana.hear()
    screen = ana.sees["n"]
    ana.say("s 90 0")
    ana.say(f"d 0 {screen}")
    game.go(4)
    now = game.go(4, says="Points 2")[0]
    ana.hear()
    check(ana.sees["says"] == "Points 2" and ana.sees["n"] == screen and now["stick"] == "0.90" and now["down"] == "1", "if only the sentence changes, what is held is still held")
    now = game.go(4, buttons="Hit")[0]
    ana.hear()
    check(ana.sees["n"] != screen and now["stick"] == "0.90" and now["down"] == "0", "if the buttons change, they are let go, but not the stick")
    now = game.go(4, stick=0)[0]
    check(now["stick"] == "0.00", "and the stick, when it goes away")

    game.go(4, says="Is it blue?", buttons="", choices="Yes,No", question=1)
    ana.hear(), ana.hear()
    first = ana.sees["n"]
    game.go(4, says="Is it red?", question=2)
    ana.say(f"c 1 {first}")
    late = game.go(4)[0]["chosen"]
    ana.hear(), ana.hear()
    ana.say(f"c 1 {ana.sees['n']}")
    check(late == "-1" and game.go(4)[0]["chosen"] == "1", "an answer that comes late is not for the next question")
    game.go(2)
    n = ana.sees["n"]
    for what in (f"c 7 {n}", f"d 3 {n}", f"w {n} hello"):  # only Yes and No can be touched
        ana.say(what)
    now = game.go(4)[0]
    check(now["chosen"] == "-1" and now["pressed"] == "0" and now["wrote"] == "", f"what is not on the screen cannot be touched, whatever a page says: {now}")
    game.go(4, choices="", writes=0, stick=1, buttons="Jump")
    ana.hear(), ana.hear()
    ana.say("s 100 0")
    ana.say(f"d 0 {ana.sees['n']}")
    held = game.go(4)[0]
    back = Phone("Ana", ana.who)  # its line has been lost without a word, and the page comes back with nothing held
    now = game.go(4)[0]
    check(held["down"] == "1" and now["down"] == "0" and now["stick"] == "0.00", "who comes back holds nothing of before")
    ana = back
    game.go(4), ana.hear(), ana.hear()
    ana.say(f"d 0 {ana.sees['n']}")
    ana.say("s 100 0")
    for _ in range(600):  # while the game is stopped, more than what it can keep
        ana.say("s 50 0")
    ana.say("s 0 0")
    ana.say(f"u 0 {ana.sees['n']}")
    time.sleep(0.3)
    now = game.go(30)[0]
    check(now["stick"] == "0.00" and now["down"] == "0", f"what is said while the game is stopped is not lost: {now}")
    game.go(4, choices="", writes=1, stick=0, buttons="")
    ana.hear(), ana.hear()
    ana.say(f"w {ana.sees['n']} two words")
    check(game.go(4)[0]["wrote"] == "two words", "what is written comes whole")
finally:
    game.close()
sys.exit(bool(bad))
