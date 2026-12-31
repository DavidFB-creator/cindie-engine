"""Two copies of examples/tag that play with each other in this computer, as two people would."""
import math
import pathlib
import sys

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "skills/playtest/scripts"))
from bot import Player  # noqa: E402

bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


games = [Player(str(ENGINE), str(ENGINE), "tag") for _ in range(2)]


def go_on(steps):
    for _ in range(steps):
        now = [game.play("step 1") for game in games]
    return now


def until(done, steps=600):
    for _ in range(steps // 10):
        now = go_on(10)
        if done(now):
            return now
    return now


try:
    for game, name in zip(games, ("Ana", "Beñat")):
        game.play("press Your name", "step 2", f"type {name}x", "step 2", "erase", "step 2")
    games[0].play("press Open a room")
    room = lambda now: next((b["says"] for b in now[1]["buttons"] if "Ana's room" in b["says"]), None)
    now = until(room)
    check(room(now) == "Ana's room   1/8", "a name is written, a room is opened, and the other one finds it")
    games[1].play("press " + (room(now) or "nothing"))
    now = until(lambda n: all(g["values"].get("players") == 2 for g in n))
    check([g["values"]["players"] for g in now] == [2, 2], "it goes in, and they see each other")
    check(any("Beñat" in str(t) for t in now[0]["texts"]), "with their name")
    it = int(now[0]["values"]["it"])
    for _ in range(300):
        now = go_on(2)
        here = [(g["values"]["x"], g["values"]["y"]) for g in now]
        if int(now[1 - it]["values"]["it"]) != it:
            break
        far = math.dist(*here) or 1
        games[it].play(f"hold {(here[1 - it][0] - here[it][0]) / far:.2f} {(here[1 - it][1] - here[it][1]) / far:.2f}")
    now = go_on(30)
    check([int(g["values"]["it"]) for g in now] == [1 - it] * 2, "one catches the other, and both agree")
    games[0].play("hold nothing", "back")
    now = until(lambda n: any("closed the room" in str(t) for t in n[1]["texts"]))
    check(any("closed the room" in str(t) for t in now[1]["texts"]), "the host leaves, and the other one is told")
finally:
    for game in games:
        game.close()
sys.exit(bool(bad))
