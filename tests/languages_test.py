"""Tests of the languages: that a game has those of its files, that the engine speaks them, and that letters it does not have are asked to the system."""
import pathlib
import shutil
import sys
import tempfile

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402
import review  # noqa: E402

bad = 0
END = ".exe" if sys.platform == "win32" else ""
LONG = "これはとても長い文章です。一行には入りません、だから途中で切る必要があります。「かぎ括弧」も正しく扱います。"


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


def drawn(game, folder, text):
    """The pixels of a text, as they are seen."""
    seen = next(t for t in game.order(f"inspect {folder}/seen.rgba")["drawn"] if t["says"] == text and not t["under"])
    data = (folder / "seen.rgba").read_bytes()
    x, y, w, h = map(round, seen["area"])
    return [data[8 + ((y + j) * 1280 + x) * 4 : 8 + ((y + j) * 1280 + x + w) * 4] for j in range(h)]


with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t)
    shutil.copytree(ENGINE / "examples/interface/assets", t / "assets")
    lang = t / "assets/lang"
    for code in ("ja", "ru", "el"):
        shutil.copy(lang / "en.txt", lang / f"{code}.txt")
    (lang / "ja.txt").write_text((lang / "en.txt").read_text(encoding="utf-8").replace("play = ", "play = あ") + f"how = {LONG}\n", encoding="utf-8")
    (lang / "el.txt").write_text("own.options = Επιλογές\n", encoding="utf-8")
    game = mcp.Game(mcp.build_folder(ENGINE, False) / f"examples/interface/interface/interface{END}", False, "1280x720", t / "assets")
    try:
        for order in ("step 60", "press Options", "step 40"):
            game.order(order)
        names, titles = [], []
        for _ in range(7):
            row = next(b for b in game.order("look")["buttons"] if b["id"] == 45)
            texts = [x["says"] for x in game.order("look")["texts"]]
            names.append(next(n for n in texts if n in ("English", "Castellano", "Català", "日本語", "Русский", "Ελληνικά")))
            on_top = [x["says"] for x in game.order(f"inspect {t}/seen.rgba")["drawn"] if not x["under"]]
            titles.append(next(n for n in on_top if n in ("Options", "Opciones", "Opcions", "設定", "Настройки", "Επιλογές")))
            if names[-1] == "日本語":
                lines = [x for x in texts if x and x in LONG and len(x) > 1]
                one, other = drawn(game, t, "音楽"), drawn(game, t, "全画面")
                wrong = review.look(game.order(f"inspect {t}/seen.rgba"), t / "seen.rgba")
            game.order(f"act click={row['x'] + row['w'] - 30}={row['y'] + row['h'] / 2}")
            game.order("step 12")
        check(names[0] == names[6] and len(set(names)) == 6, f"a game has the languages of its files, and no others: {', '.join(names)}")
        check(dict(zip(names, titles)) == {"English": "Options", "Castellano": "Opciones", "Català": "Opcions", "日本語": "設定", "Русский": "Настройки", "Ελληνικά": "Επιλογές"}, "the screens of the engine speak them, or say what the game wants")
        check("".join(lines) == LONG and len(lines) > 2, "what has no spaces is cut where it can be, and nothing is lost")
        check(all(line[0] not in "。、」" and line[-1] != "「" for line in lines), "and never before what closes, nor after what opens")
        letters = [bytes(p) for p in (b"".join(one), b"".join(other))]
        halves = [b"".join(r[: len(r) // 2 // 4 * 4] for r in one), b"".join(r[len(r) // 2 // 4 * 4 :][: len(r) // 2 // 4 * 4] for r in one)]
        if halves[0] == halves[1]:
            print("     this computer has no letters of Japan: there is a question mark in the place of each one")
        else:
            print("     the letters of Japan come from this computer")
        check(len(set(letters)) == 2, "all of it is drawn")
        check(not wrong, f"and can be read {wrong or ''}")
    finally:
        game.close()
sys.exit(bool(bad))
