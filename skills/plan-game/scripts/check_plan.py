"""Looks at the plan of a game: python check_plan.py PLAN.md, or the folder where it is.

It says what is empty, vague or missing, and how much of what was promised has been seen by playing. It does not know if the idea is good.
"""
import json
import pathlib
import re
import sys

PARTS = ("In one line", "Why this one", "The loop", "The biggest doubt", "What there is", "How it grows", "How it looks and sounds", "Screens", "In the code", "Done when")
VAGUE = r"\b(good|nice|fun|great|polished|smooth|satisfying|engaging|intuitive|juicy|responsive|beautiful|works? (?:well|correctly|properly|fine)|as expected|etc)\b"
# numbers and endings, also in Spanish and in Catalan: a plan is written in the language of whoever makes the game
NUMBER = r"\d|\b(one|two|three|four|five|six|seven|eight|nine|ten|una?|uno|dos|dues|tres|cuatro|quatre|cinco|cinc|seis|sis|siete|set|ocho|vuit|nueve|nou|diez|deu)\b"
ENDING = r"\b(again|lose|losing|lost|ends?|over|dies?|dead|win|won|perd\w+|pierd\w+|termin\w+|acab\w+|gan\w+|guany\w+|otra vez|reinici\w+|empezar|un altre cop)\b"
NOT_YET = r"\b(not (yet|played|tried|done)|yet to|todo|to do|tbd|to be (filled|done|seen|tried)|pending|later|a[uú]n no|todav[ií]a no|pendiente|sin probar|encara no)\b"
LONGEST = 150  # lines
PLAYED = "tests/played.jsonl"  # what has been played through the MCP server: a line for each time, with its number
RECEIPT = r"\br(\d+)\b"
# the last things that fail, also to the best agents: what goes around the rules. Each one, with what would show that it is there
AROUND = (
    (r"\bpaus\w*", "pausing at the worst moment"),
    (r"\b(clos(e|es|ed|ing)|reopen\w*|cerr\w+|tanc\w+)\b", "closing it in the middle and opening it again"),
)
WIDE, SLOW = 1280, 90  # the screen, in units, and a speed in units a second under which a hero only makes one wait
# what comes out when nobody thinks twice: the three games that a small model made for us without being given an idea were about these
FIRST = r"\b(stars?|constellations?|moon\w*|lanterns?|lamps?|lighthouse\w*|firefl\w+|shadows?|dark\w*|light|dawn|night|guardians?|keepers?|shepherds?|spirits?|crystals?|last|estrellas?|lunas?|nocturn\w+|crep[uú]scul\w+|farol\w*|linternas?|luci[eé]rnagas?|polillas?|moths?|sombras?|noche|guardi[aá]n\w*|estels?|llunes?|llanternes?|ombres?|nit)\b"


def parts_of(text):
    """Each part, by its title."""
    cut = re.split(r"(?m)^## +(.+?)\s*$", text)
    return {title.lower(): body.strip() for title, body in zip(cut[1::2], cut[2::2])}


def lists_of(body):
    """What there is: its three lists."""
    out, now = {"must": [], "nice": [], "not": []}, None
    for line in body.splitlines():
        low = line.lower()
        if not line.startswith(("-", "*", " ")) and line.strip():
            now = "must" if "must" in low else "nice" if "nice" in low else "not" if "not" in low else now
        elif now and re.match(r"[-*] +\S", line):
            out[now].append(line[2:].strip())
    return out


def played_in(folder):
    """What has been played, or None if nobody has written it down: then what the plan says has to be believed."""
    file = pathlib.Path(folder) / PLAYED
    if not file.exists():
        return None
    return [json.loads(line) for line in file.read_text(encoding="utf-8").splitlines() if line.strip()]


def receipt(says, played, code):
    """Is what is said backed by something that has been played? What is missing, if it is not; and whether the code has changed since."""
    numbers = [f"r{n}" for n in re.findall(RECEIPT, says)]
    there = {one["play"]: one["code"] for one in played}
    if not numbers:
        return "without the number of the play where it was seen, such as r17: play gives one each time", False
    unknown = [n for n in numbers if n not in there]
    if unknown:
        return f"with {unknown[0]}, which has never been played", False
    return None, bool(code) and all(there[n] != code for n in numbers)


def came_out(text):
    """What the plan says that came out of playing the toy, or None if it does not say it yet."""
    came = re.search(r"(?mi)^[-*] *what came out: *(\S.*)$", parts_of(text).get("the biggest doubt", ""))
    return came[1].strip() if came and not re.search(NOT_YET, came[1], re.I) and not came[1].startswith("<") else None


def not_seen(text):
    """What was promised and nobody has seen yet."""
    return re.findall(r"(?m)^[-*] \[ \] +(.+)$", parts_of(text).get("done when", ""))


def look(text, played=None, code=None):
    """What is wrong with a plan, what could be better, and how much of it is done. With what has been played, what it says is checked."""
    wrong, better, parts, old = [], [], parts_of(text), []
    for title in PARTS:
        body = parts.get(title.lower())
        if not body:
            wrong.append(f'"{title}" is missing')
        elif re.search(r"<[^>\n]*>", body):
            wrong.append(f'"{title}" still has gaps of the template, between < and >')
    line = parts.get("in one line", "")
    if len(line.split()) > 40:
        wrong.append(f'"In one line" has {len(line.split())} words: with more than 40 it is not one line')
    common = sorted({w.lower() for w in re.findall(FIRST, (text.splitlines() or [""])[0] + " " + line, re.I)})
    if len(common) > 1:
        better.append(f"{', '.join(common)}: this is the first idea that comes out to any agent. Another place and another verb would be told apart: see references/ideas.md")
    left = re.search(r"(?mi)^[-*] *left out: *(.+)$", parts.get("why this one", ""))
    if parts.get("why this one") and not re.search(r"(?mi)^[-*] *the first idea[^:]*: *\S", parts["why this one"]):
        wrong.append('"Why this one" does not say which was the first idea that came out, before thinking: write it, so as not to make it without noticing')
    if parts.get("why this one") and not left:
        wrong.append('"Why this one" does not say which other two ideas were left out, and why')
    doubt = parts.get("the biggest doubt", "")
    if doubt and not came_out(text):
        wrong.append('"The biggest doubt" does not say what came out: make the toy, and play it')
    elif doubt and played is not None and (missing := receipt(came_out(text), played, None)[0]):
        wrong.append(f'"The biggest doubt" says what came out {missing}')
    there = lists_of(parts.get("what there is", ""))
    if parts.get("what there is"):
        if not there["must"]:
            wrong.append('"What there is" needs a list under "Must have:"')
        if not there["not"]:
            wrong.append('"What there is" needs a list under "Will not have:": what is left out is what lets it be finished')
        if len(there["must"]) > 12:
            wrong.append(f'there are {len(there["must"])} things that it must have: with more than 12, some of them would be nice')
        better += [f'how many? "{one}"' for one in there["must"] if not re.search(NUMBER, one, re.I)]
    asked = re.findall(r"(?m)^[-*] \[( |x|X|\?)\] +(.+)$", parts.get("done when", ""))
    if parts.get("done when") and len(asked) < 5:
        wrong.append(f'"Done when" has {len(asked)} things: with fewer than 5, too much is left without checking')
    for mark, says in asked:
        promise, _, seen = says.partition("->")
        if re.search(VAGUE, promise, re.I) and not re.search(r"\d", promise):
            better.append(f'this cannot be checked by playing: "{promise.strip()}"')
        if mark != " " and not seen.strip():
            wrong.append(f'marked without saying what has been seen, after "->": "{promise.strip()}"')
        elif mark in "xX" and played is not None:
            missing, changed = receipt(seen, played, code)
            if missing:
                wrong.append(f'marked {missing}: "{promise.strip()}"')
            elif changed:
                old.append(promise.strip())
    if old:
        better.append(f'{len(old)} things were seen before the code changed for the last time: look at them again at the end. The first one: "{old[0]}"')
    if asked and not any(re.search(ENDING, says, re.I) for _, says in asked):
        better.append('nothing in "Done when" is about losing, ending or starting again: it is where games are left half made')
    elif asked:
        better += [f'nothing in "Done when" is about {what}' for how, what in AROUND if not any(re.search(how, says, re.I) for _, says in asked)]
    if re.search(r"\b(boss\w*|jefes?)\b", " ".join(there["must"]), re.I) and not any(re.search(r"\b(boss\w*|jefes?)\b", says, re.I) and re.search(r"\b(back|again|door|returns?|vuel\w+|volv\w+|otra vez|puerta|torn\w+|porta)\b", says, re.I) for _, says in asked):
        better.append('there is a boss, and nothing in "Done when" says where one goes back to after losing against it: to its door, and not to the start')
    for thing in there["must"]:  # a hero of 40 units a second came out of wanting a game of five minutes
        fast = [float(n) for n in re.findall(r"(\d+(?:\.\d+)?) *(?:units?)? *(?:/|an?|per) *s(?:ec(?:ond)?)?\b", thing, re.I)]
        if fast and re.search(r"\b(player|hero|you|jugador\w*|h[eé]roe)\b", thing, re.I) and max(fast) < SLOW:
            better.append(f"at {max(fast):g} a second, crossing the screen takes {WIDE / max(fast):.0f} s. A game is not longer for being slow: give it more to do, and let them move")
    if len(text.splitlines()) > LONGEST:
        better.append(f"it has {len(text.splitlines())} lines: what does not fit in {LONGEST} is better decided by playing")
    return wrong, better, (sum(mark in "xX" for mark, _ in asked), len(asked))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    path = pathlib.Path(sys.argv[1])
    path = path / "PLAN.md" if path.is_dir() else path
    if not path.exists():
        sys.exit(f"there is no {path}: copy references/template.md there")
    text = path.read_text(encoding="utf-8")
    wrong, better, (done, asked) = look(text, played_in(path.parent))
    unseen = len(re.findall(r"(?m)^[-*] \[\?\] ", parts_of(text).get("done when", "")))
    for one in wrong:
        print("FIX   ", one)
    for one in better:
        print("think ", one)
    print(f"{done} of {asked} things have been seen by playing" + (f", and {unseen} cannot be seen from here" if unseen else "") + ("" if wrong or done + unseen < asked else ": it is finished"))
    print("the plan is not ready" if wrong else "the plan is ready")
    sys.exit(bool(wrong))


if __name__ == "__main__":
    main()
