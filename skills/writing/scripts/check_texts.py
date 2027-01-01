"""Looks at the texts of a game in all its languages.

    python check_texts.py /path/to/my-game

It says what is missing in each one, which {} or % are not the same, what has been left in English, and which ones are much longer, to look at
them on the screen. Whether they are well written, only somebody who speaks that language can say.
"""
import pathlib
import re
import sys

LONGER = 2.0  # times as long as in English
FEW_WORDS = 3  # with fewer, being the same in two languages can be right
SIGNS = r"\{[^{}]*\}|%[-+ 0#]*\d*(?:\.\d+)?[a-z]+|%%"


def texts_of(path):
    """Its texts, by their keys."""
    out = {}
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        key, equals, says = line.partition("=")
        if equals and not line.lstrip().startswith("#"):
            out[key.strip()] = says.strip()
    return out


def look(files):
    """What is wrong, and what has to be looked at. files: the texts of each language, by its code."""
    wrong, better = [], []
    base = "en" if "en" in files else min(files)
    for code, texts in files.items():
        if code == base:
            wrong += [f"{code}: {key} is empty" for key, says in texts.items() if not says]
            continue
        wrong += [f"{code}: {key} is missing" for key in files[base] if not texts.get(key)]
        better += [f"{code}: {key} is not in {base}: is it still used?" for key in texts if key not in files[base] and not key.startswith("own.")]
        for key, says in files[base].items():
            other = texts.get(key)
            if not other:
                continue
            if sorted(re.findall(SIGNS, says)) != sorted(re.findall(SIGNS, other)):
                wrong.append(f"{code}: {key} does not have the same signs as in {base}: {says!r}, and {other!r}")
            bare, its = (re.sub(SIGNS, "", t).strip() for t in (says, other))
            if bare == its and len(re.findall(r"\w+", bare)) >= FEW_WORDS:
                better.append(f"{code}: {key} is the same as in {base}: {says!r}")
            elif len(bare) > 2 and len(its) > LONGER * len(bare) and len(its) > 8:
                better.append(f"{code}: {key} is {len(its) / len(bare):.1f} times as long: {other!r}. Look at it on the screen")
    return wrong, better


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = pathlib.Path(sys.argv[1])
    folder = folder / "assets/lang" if (folder / "assets/lang").is_dir() else folder
    files = {p.stem: texts_of(p) for p in sorted(folder.glob("*.txt"))}
    if not files:
        sys.exit(f"there are no texts in {folder}")
    wrong, better = look(files)
    for one in wrong:
        print("FIX  ", one)
    for one in better:
        print("look ", one)
    print(f"{'BAD' if wrong else 'ok '} {len(files)} languages: {', '.join(files)}")
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
