"""What has changed in a game, and what has not: some moments of it before a change and after it, one beside the other.

    python scripts/before_after.py path/of/the/game before moments.txt     # build it as it was, and then this
    python scripts/before_after.py path/of/the/game after                  # build it with the change, and then this

moments.txt has one moment in each line, with its name and how to get there, in the words of the tool play:

    title: wait 2
    first hole: press Play; wait 1; hold right; wait 1.4; ok; step 12
    boss: do go_to_boss; wait 2

It says which values, texts and buttons are others, and how much of the picture. Where something has changed, it leaves in
build/before_after a picture with the one of before, the one of now and, in red, where they differ. What you wanted has to be there, and
nothing else.
"""
import json
import pathlib
import struct
import sys
import zlib

ENGINE = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402

SEEN = 24  # from 0 to 765: how different a pixel has to be for somebody to see it
SMALL = 2  # the pictures are kept at a half, which is enough to look at them


def write_png(path, wide, high, rows):
    """A picture, from its rows of red, green and blue."""
    part = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    lines = b"".join(b"\0" + bytes(row) for row in rows)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", wide, high, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(lines, 6)) + part(b"IEND", b""))


def moments_of(text):
    """The name of each moment, and what is done to get there."""
    out = []
    for line in text.splitlines():
        name, colon, do = line.partition(":")
        if line.strip() and not line.startswith("#"):
            if not colon:
                sys.exit(f"this line has no name: {line}")
            out.append((name.strip(), [one.strip() for one in do.split(";") if one.strip()]))
    return out


def look(folder, do, file):
    """Plays up to a moment, and keeps what there is in it."""
    mcp.start(str(folder))
    mcp.do_all(do)
    mcp.game.order(f"shot {file}")
    return mcp.what_is_left()


def rows_of(file):
    """Its rows, at a half of its size."""
    data = zlib.decompress(file.read_bytes()) if file.suffix == ".z" else file.read_bytes()
    wide, high = struct.unpack("<II", data[:8])
    rows = []
    for y in range(0, high - high % SMALL, SMALL):
        row = data[8 + y * wide * 4 : 8 + (y + 1) * wide * 4]
        small = bytearray(wide // SMALL * 3)
        for c in range(3):
            small[c::3] = row[c :: 4 * SMALL][: wide // SMALL]
        rows.append(small)
    return rows


def compare(before, now):
    """The part of the picture that is another one, from 0 to 100, and its rows painted in red."""
    other, marked = 0, []
    for a, b in zip(before, now):
        line = bytearray(v // 3 for v in b)
        if a != b:
            for x in range(0, len(a), 3):
                if abs(a[x] - b[x]) + abs(a[x + 1] - b[x + 1]) + abs(a[x + 2] - b[x + 2]) > SEEN:
                    line[x : x + 3] = b"\xff\x30\x30"
                    other += 1
        marked.append(line)
    return 100 * other / max(len(before) * len(before[0]) / 3, 1), marked


def told(was, now):
    """What is not the same, apart from the picture."""
    out = [f"{k} were {was[k]}, and are {now[k]}" for k in ("texts", "buttons") if was[k] != now[k]]
    for name in sorted({*was["values"], *now["values"]}):
        a, b = was["values"].get(name), now["values"].get(name)
        if a != b:
            out.append(f"{name}: {a} -> {b}")
    return out


def before(folder, to, text):
    to.mkdir(parents=True, exist_ok=True)
    kept = []
    for i, (name, do) in enumerate(moments_of(text)):
        file = to / f"{i}.rgba"
        kept.append({"name": name, "do": do, "then": look(folder, do, file)})
        (to / f"{i}.rgba.z").write_bytes(zlib.compress(file.read_bytes(), 1))
        file.unlink()
        print(f"kept: {name}")
    (to / "moments.json").write_text(json.dumps(kept, ensure_ascii=False), encoding="utf-8")
    print("Now make the change, build it, and run this again with after.")


def after(folder, to):
    if not (to / "moments.json").exists():
        sys.exit("there is nothing to compare with: first, before the change, run it with before")
    changed = 0
    for i, one in enumerate(json.loads((to / "moments.json").read_text(encoding="utf-8"))):
        file, picture = to / "now.rgba", to / f"{i}.png"
        picture.unlink(missing_ok=True)
        try:
            others = told(one["then"], look(folder, one["do"], file))
        except mcp.Wrong as e:
            print(f"GONE     {one['name']}: one cannot get there any more: {str(e)[:200]}")
            changed += 1
            continue
        was, now = rows_of(to / f"{i}.rgba.z"), rows_of(file)
        file.unlink()
        much, marked = compare(was, now)
        if not others and not much:
            print(f"the same {one['name']}")
            continue
        changed += 1
        if much:
            write_png(picture, len(now[0]), len(now), [a + b + c for a, b, c in zip(was, now, marked)])
        print(f"CHANGED  {one['name']}: {much:.1f} % of the picture" + (f", see {picture}" if much else "") + "".join(f"\n         {o}" for o in others[:12]))
    print("\nIs each one of these what you wanted? What is not, is broken." if changed else "\nNothing has changed in these moments.")


def main():
    sys.stdout.reconfigure(encoding="utf-8")  # a game can speak any language
    if len(sys.argv) < 3 or sys.argv[2] not in ("before", "after") or (sys.argv[2] == "before") != (len(sys.argv) == 4):
        sys.exit(__doc__)
    folder = pathlib.Path(sys.argv[1]).resolve()
    to = folder / "build/before_after"
    try:
        before(folder, to, pathlib.Path(sys.argv[3]).read_text(encoding="utf-8")) if sys.argv[2] == "before" else after(folder, to)
    except mcp.Wrong as e:
        sys.exit(str(e))
    finally:
        if mcp.game and mcp.game.process.poll() is None:
            mcp.stop()


if __name__ == "__main__":
    main()
