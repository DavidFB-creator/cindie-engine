"""Tests of what changes with the game open: its drawings, its texts, its sounds and its maps, also when they are badly saved."""
import pathlib
import shutil
import struct
import sys
import tempfile
import time
import wave
import zlib

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

bad = 0
END = ".exe" if sys.platform == "win32" else ""


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


def png(path, width, height, color):
    def part(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    row = b"\0" + bytes(color) * width
    data = b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) + part(b"IDAT", zlib.compress(row * height)) + part(b"IEND", b"")
    path.write_bytes(data)


def settle(game):
    """Time for it to be noticed: it has to be seen twice the same."""
    time.sleep(0.05)
    return game.order("step 50")


def pink_seen(game, folder):
    """How many pixels of the picture are nearly of that pink, which nothing else has. Only one of each seven is looked at."""
    game.order(f"shot {folder}/seen.rgba")
    data = (folder / "seen.rgba").read_bytes()
    return sum(data[i] > 190 and data[i + 1] < 60 and data[i + 2] > 190 for i in range(8, len(data), 4 * 7))


with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t)
    assets = t / "José Ñ" / "hello"  # Windows gives these letters in another way
    shutil.copytree(ENGINE / "examples/hello/assets", assets)
    shutil.copy(assets / "art/cloud.png", t / "later.png")
    (assets / "art/cloud.png").write_bytes(b"\x89PNG half written")
    game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/hello/hello/hello{END}", False, "1280x720", assets)
    try:
        said = game.order("step 120")["notes"]
        check(any("No image art/cloud.png" in note for note in said), "a drawing that cannot be read when a game opens is said")
        png(assets / "art/cloud.png", 90, 50, (255, 0, 255, 255))
        settle(game)
        check(pink_seen(game, t) > 100, "and it is seen as soon as it is put right")
    finally:
        game.close()
    (t / "later.png").replace(assets / "art/cloud.png")
    game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/hello/hello/hello{END}", False, "1280x720", assets)
    try:
        game.order("step 120")
        pink = (255, 0, 255, 255)
        game.order(f"shot {assets.parent}/seen.png")
        check((assets.parent / "seen.png").stat().st_size > 1000, "a picture is saved in a folder with any letters")
        check(pink_seen(game, t) == 0, "at first, there is nothing of that colour")
        png(assets / "art/cloud.png", 32, 16, pink)
        said = settle(game)["notes"]
        first = pink_seen(game, t)
        check(first > 100 and "art/cloud.png has changed" in said, "a drawing changes with the game open, and it is said")
        png(assets / "art/cloud.png", 90, 50, pink)
        settle(game)
        check(pink_seen(game, t) > 100, "also if it is of another size")
        (assets / "art/cloud.png").write_bytes(b"\x89PNG half written")
        settle(game)
        check(pink_seen(game, t) > 100, "if what is saved is not good, the one that there was goes on")
        (assets / "art/cloud.png").unlink()
        settle(game)
        check(pink_seen(game, t) > 100, "and if it goes away, too")
        text = assets / "lang/en.txt"
        text.write_text(text.read_text(encoding="utf-8").replace("press = ", "press = Hey! "), encoding="utf-8")
        settle(game)
        check(any("Hey!" in one["says"] for one in game.order("look")["texts"] + game.order("look")["buttons"]), "a text changes")

        good = text.read_text(encoding="utf-8")
        for broken in ("", "# nothing yet\n", "press Hey\n"):
            text.write_text(broken, encoding="utf-8")
            settle(game)
            check(any("Hey!" in one["says"] for one in game.order("look")["texts"]), f"a file of texts that has none leaves the ones of before: {broken!r}")
        (assets / "lang/es.txt").write_text("press = Solo esto\n", encoding="utf-8-sig")  # with the mark that some editors put
        game.order("act language=es"), game.order("step 2")
        settle(game)
        said = [one["says"] for one in game.order("look")["texts"]]
        check("Solo esto" in said and "Hello!" in said, "and what a language does not have comes from the last good English")
        game.order("act language=en"), game.order("step 2")
        text.write_text(good.replace("Hey!", "Ho!"), encoding="utf-8")
        settle(game)
        check(any("Ho!" in one["says"] for one in game.order("look")["texts"]), "and a good one is put as soon as there is one")

        def loudest():
            game.order(f"sound {t}/before.wav")
            game.order("act move=332=376")
            game.order("act click=332=376")
            game.order("step 30")
            game.order(f"sound {t}/heard.wav")
            with wave.open(str(t / "heard.wav")) as w:
                return max(map(abs, memoryview(w.readframes(w.getnframes())).cast("h")))

        was = loudest()
        for one in (assets / "sfx").glob("*.wav"):
            with wave.open(str(one), "wb") as w:
                w.setparams((1, 2, 48000, 0, "NONE", ""))
                w.writeframes(b"\0\0" * 4800)
        for one in (assets / "music").glob("*.ogg"):
            one.touch()
        settle(game)
        settle(game)
        check(loudest() != was, "a sound changes")
    finally:
        game.close()

    assets = t / "caves"
    shutil.copytree(ENGINE / "examples/caves/assets", assets)
    game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/caves/caves/caves{END}", False, "1280x720", assets)
    try:
        game.order("step 60")
        was = game.order("look")["values"]["slimes"]
        cave = assets / "maps/cave.txt"
        cave.write_text(cave.read_text(encoding="utf-8").replace("s", " ").replace("S", " "), encoding="utf-8")
        settle(game)
        now = game.order("look")["values"]
        good = cave.read_text(encoding="utf-8")
        game.order("act stick0=1=0"), game.order("step 90"), game.order("act stick0=0=0"), game.order("step 120")

        def state():
            now = game.order("look")
            return now["values"]["coins"], now["values"]["lives"], round(now["values"]["hero.x"]), [one["says"] for one in now["texts"]]

        before = state()
        for broken in ("", "\n\n\n"):
            cave.write_text(broken, encoding="utf-8")
            settle(game)
            check(state() == before, f"a map that is empty while it is being saved changes nothing of the game: {broken!r}" + ("" if state() == before else f", {before} {state()}"))
        game.order("do begin"), game.order("step 30")
        check(any("0/24" in one or "24" in one for one in state()[3]) and game.order("look")["values"]["hero.on_floor"], "and one can begin again with the last one that was good")
        cave.write_text(good.replace("o", " ", 3), encoding="utf-8")
        settle(game)
        check(any("21" in one for one in state()[3]), "until there is a good one again")
        check(was > 0 and now["slimes"] == 0, "of a map the game is told, and it puts the new one")
        for _ in range(30):  # many times in a row, as somebody who saves without stopping
            png(assets / "art/tiles.png", 64, 64, (1, 2, 3, 255))
            cave.write_text(cave.read_text(encoding="utf-8") + "\n", encoding="utf-8")
            game.order("step 21")
        check(game.order("look")["ok"], "saving without stopping does not break it")
    finally:
        game.close()
sys.exit(bool(bad))
