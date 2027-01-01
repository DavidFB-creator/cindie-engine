"""Plays with the prices of a game, without the game: how many runs each thing takes, who is left without money, and if it can be made from nothing.

    python economy.py economy.txt
    python economy.py economy.txt --runs 60

The file has a line for each thing. A run is whatever the player does again and again: a level, a night, ten minutes.

    income loot 60 90          # what a run gives, to who plays badly and to who plays well
    income quest 60 every 2    # only in one of each two
    cost repair 40             # what is paid whether they want it or not
    buy sword 150              # what they want, in the order in which they want it
    buy armour 350
    again potion 50 1.2        # what can always be bought, and how much dearer it gets each time
    turn 1 sword 2 shard       # what becomes something else: taking it apart, making it, selling it
    turn 6 shard 1 edge        # money is called money
"""
import argparse
import math
import pathlib
import sys

WHO = ("who plays badly", "the usual", "who plays well")
SLOW_START, LONG_WAIT, JUMP = 3, 12, 2.5  # runs for the first thing, runs for any, and how many times longer than the one before


def stop(text):
    sys.exit(f"FAIL {text}")


def read(path):
    """What the file says, or why it cannot be understood."""
    money, costs, buys, again, turns = [], [], [], [], []
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        words = line.split("#")[0].split()
        if not words:
            continue
        try:
            kind, rest = words[0], words[1:]
            every = 1
            if "every" in rest:
                every = int(rest[rest.index("every") + 1])
                rest = rest[: rest.index("every")]
            if kind == "income":
                low, high = float(rest[1]), float(rest[2] if len(rest) > 2 else rest[1])
                money.append((rest[0], low, high, every))
            elif kind == "cost":
                costs.append((rest[0], float(rest[1]), every))
            elif kind == "buy":
                buys.append((rest[0], float(rest[1])))
            elif kind == "again":
                again.append((rest[0], float(rest[1]), float(rest[2]) if len(rest) > 2 else 1.0))
            elif kind == "turn":
                turns.append((float(rest[0]), rest[1], float(rest[2]), rest[3]))
            else:
                raise ValueError
            numbers = [n for group in (money[-1:], costs[-1:], buys[-1:], again[-1:], turns[-1:]) for one in group for n in one if not isinstance(n, str)]
            if every < 1 or any(n < 0 or not math.isfinite(n) for n in numbers):
                raise ValueError
        except (ValueError, IndexError):
            stop(f"line {number} is not understood: {line.strip()}")
    if not money:
        stop("nothing gives money: a line such as income loot 60 90")
    return money, costs, buys, again, turns


def play(who, money, costs, buys, runs):
    """In which run each thing is bought, and how much there is after each of them."""
    have, left, when, after = 0.0, list(buys), [], []
    for run in range(1, runs + 1):
        have += sum(low + (high - low) * who / 2 for _, low, high, every in money if run % every == 0)
        have -= sum(much for _, much, every in costs if run % every == 0)
        while left and have >= left[0][1]:
            have -= left[0][1]
            when.append(run)
            left.pop(0)
        after.append(have)
    return when, after


def makes_money(turns):
    """A way round that ends with more than what it began with, or None."""
    names = sorted({n for _, a, _, b in turns for n in (a, b)})
    for start in names:
        best, way = {start: 1.0}, {start: [start]}
        for _ in names:
            for give, a, take, b in turns:
                if a not in best or not give:
                    continue
                much = best[a] * take / give
                if b == start and much > 1 + 1e-9:
                    return way[a] + [b], much
                if b not in way[a] and much > best.get(b, 0):
                    best[b], way[b] = much, way[a] + [b]
    return None


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("file", type=pathlib.Path)
    ask.add_argument("--runs", type=int, default=100, help="how many are played; 100 if it is not said")
    asked = ask.parse_args()
    if not asked.file.is_file():
        stop(f"there is no {asked.file}")
    money, costs, buys, again, turns = read(asked.file)
    played = [play(who, money, costs, buys, max(asked.runs, 1)) for who in range(3)]
    wide = max([len(n) for n, _ in buys] + [8])
    wrong = []

    print(f"{'bought in run':{wide + 9}}" + "".join(f"{w:>18}" for w in WHO))
    for i, (name, price) in enumerate(buys):
        print(f"{name:{wide}} {price:7g} " + "".join(f"{when[i] if i < len(when) else 'never':>18}" for when, _ in played))
    print(f"{'left at the end':{wide + 9}}" + "".join(f"{after[-1]:18g}" for _, after in played))
    print()

    for who, (when, after) in enumerate(played):
        if min(after) < 0:
            wrong.append(f"{WHO[who]} runs out of money in run {next(i for i, a in enumerate(after) if a < 0) + 1}: what cannot be avoided costs more than what comes in, and nobody gets out of that alone")
        elif len(when) < len(buys):
            wrong.append(f"{WHO[who]} never gets to {buys[len(when)][0]} in {asked.runs} runs")
    usual = played[1][0]
    waits = [b - a for a, b in zip([0, *usual], usual)]
    if waits and waits[0] > SLOW_START:
        wrong.append(f"the first thing, {buys[0][0]}, takes {waits[0]} runs: until then money means nothing. Up to {SLOW_START}")
    for i, wait in enumerate(waits[1:], 1):
        if wait > LONG_WAIT:
            wrong.append(f"{wait} runs without buying anything before {buys[i][0]}: put something in the middle, or make it cheaper")
        elif wait > 3 and wait > waits[i - 1] * JUMP and waits[i - 1]:
            wrong.append(f"{buys[i][0]} takes {wait} runs, and the one before, {waits[i - 1]}: it is felt as a wall")
    if buys and len(usual) == len(buys) and not again and usual[-1] < asked.runs:
        wrong.append(f"from run {usual[-1]} there is nothing to spend on: a line again, or money stops being worth anything")
    for name, price, grows in again:
        if grows <= 1:
            wrong.append(f"{name} always costs the same: who has a lot buys it without thinking. Dearer each time, such as 1.15")
    if found := makes_money(turns):
        way, much = found
        wrong.append(f"{' → '.join(way)} gives {much:.2f} for each one: it can be done for ever, and it is money from nothing")
    print("\n".join(f"FAIL {w}" for w in wrong) or "ok   nobody gets stuck, each thing comes in its time, and nothing makes money from nothing")
    sys.exit(bool(wrong))


if __name__ == "__main__":
    main()
