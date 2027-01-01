"""Looks for what is written more than once in the code of a game: python repeats.py the/folder/of/the/game

It finds pieces that are the same, also if the names and the numbers in them are others. It does not find two functions that do the same in a
different way. Nor does it know whether two pieces are alike only by chance: if they are, a comment in one of them that begins with
"// apart:" and says why leaves them out.
"""
import pathlib
import re
import sys

LEAST = 90  # words and signs that have to be the same: about ten lines
STATEMENTS = 4  # different ones that there have to be: a table of numbers, or ten circles in a row, is not a repeat
NOT_OURS = {"build", "third_party", "dist", "assets", "tests", "cindie-engine"}
WORD = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\.?\d[\w.]*|[^\s\w]')
KEPT = set("if else for while do return switch case default break continue static const struct enum union typedef void int float bool char true false NULL sizeof".split())


def words_of(text):
    """Each word with its line, and how it is compared: names, numbers and texts are all the same, except the name of a function that is called."""
    blank = lambda m: re.sub(r"[^\n]", " ", m[0])  # so that the lines go on being the same ones
    text = re.sub(r"(?m)^[ \t]*#.*(?:\\\n.*)*", blank, re.sub(r"/\*.*?\*/", blank, text, flags=re.S))
    text = re.sub(r"//[^\n]*", "", text)
    out, deep = [], 0
    found = [(m[0], m.start()) for m in WORD.finditer(text)]
    line, last = 1, 0
    for i, (word, at) in enumerate(found):
        line, last = line + text.count("\n", last, at), at
        deep += (word == "{") - (word == "}")
        if word[0] in "\"'" or word[0].isdigit() or (word[0] == "." and len(word) > 1):
            like = "name"  # a number and a name for it are the same thing
        elif not (word[0].isalpha() or word[0] == "_") or word in KEPT:
            like = word
        else:
            called = deep and i + 1 < len(found) and found[i + 1][0] == "("
            like = word if called else "name"
        out.append((like, line))
    return out


def statements(words):
    """How many different ones there are in a piece."""
    return len({one for one in " ".join(words).split(";")[1:-1]})


def apart(file, first, last):
    """Has somebody said that this piece is alike only by chance? Inside it, or in the line before."""
    return any(re.search(r"// apart: *\S", line) for line in file.read_text(encoding="utf-8", errors="replace").split("\n")[max(first - 2, 0) : last])


def look(files):
    """The pieces that are written again, the longest first: (file, its first line, its last one, the other file, its first line, its last one)."""
    seen, out = {}, []
    for file in files:
        words = words_of(file.read_text(encoding="utf-8", errors="replace"))
        likes = [like for like, _ in words]
        i = 0
        waiting = []  # a piece is not compared with itself one word later
        while i + LEAST <= len(words):
            key = tuple(likes[i : i + LEAST])
            while waiting and waiting[0][1] + LEAST <= i:
                old, where = waiting.pop(0)
                seen.setdefault(old, (file, words, likes, where))
            if key in seen:
                other, its_words, its_likes, at = seen[key]
                long = LEAST
                most = (i - at) if other == file else len(its_likes)
                while long < most and i + long < len(likes) and at + long < len(its_likes) and likes[i + long] == its_likes[at + long]:
                    long += 1
                if statements(likes[i : i + long]) >= STATEMENTS:
                    out.append((long, file, words[i][1], words[i + long - 1][1], other, its_words[at][1], its_words[at + long - 1][1]))
                    i += long
                    continue
            waiting.append((key, i))
            i += 1
        for old, where in waiting:
            seen.setdefault(old, (file, words, likes, where))
    return [found[1:] for found in sorted(out, key=lambda found: -found[0]) if not (apart(*found[1:4]) or apart(*found[4:]))]


def files_of(folder):
    """The code that is of the game, and not of the engine nor made by a program."""
    folder = pathlib.Path(folder)
    return [p for p in sorted(folder.rglob("*.[ch]")) if not NOT_OURS & set(p.relative_to(folder).parts[:-1]) and not p.name.endswith(".vulkan.h")]


def told(folder, found):
    """One of them, in words."""
    file, first, last, other, its_first, its_last = found
    return f"{file.relative_to(folder).as_posix()}:{first}-{last} is like {other.relative_to(folder).as_posix()}:{its_first}-{its_last}"


def main():
    if len(sys.argv) != 2 or not pathlib.Path(sys.argv[1]).is_dir():
        sys.exit(__doc__)
    folder = pathlib.Path(sys.argv[1])
    found = look(files_of(folder))
    for one in found:
        print(told(folder, one))
    print(f"{len(found)} pieces are written more than once" if found else "nothing is written twice")
    sys.exit(bool(found))


if __name__ == "__main__":
    main()
