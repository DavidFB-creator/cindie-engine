"""Can the colours that matter be told apart, also by who does not see red, green or blue?

    python colors.py player=4B8BF5 good=FFC93C bad=E2453C --behind 1E1A2E 8A6F9E

Each one is compared with all the others, as it is seen by each kind of eyes, and with what can be behind it: give the lightest and the darkest.
How each one sees is calculated with the matrices of Machado, Oliveira and Fernandes, 2009. It finds mistakes; only people can say that it is well.
"""
import itertools
import sys

EYES = {
    "everybody": ((1, 0, 0), (0, 1, 0), (0, 0, 1)),
    "without red": ((0.152286, 1.052583, -0.204868), (0.114503, 0.786281, 0.099216), (-0.003882, -0.048116, 1.051998)),
    "without green": ((0.367322, 0.860646, -0.227968), (0.280085, 0.672501, 0.047413), (-0.011820, 0.042940, 0.968881)),
    "without blue": ((1.255528, -0.076749, -0.178779), (-0.078411, 0.930809, 0.147602), (0.004733, 0.691367, 0.303900)),
}
APART = 20  # how far two colours have to be, in Lab: ours, to start with
SEEN = 3  # the least contrast with what is behind


def linear(text):
    parts = (int(text.lstrip("#").removeprefix("0x")[i : i + 2], 16) / 255 for i in (0, 2, 4))
    return [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in parts]


def seen_by(eyes, color):
    return [min(max(sum(m * c for m, c in zip(row, color)), 0), 1) for row in EYES[eyes]]


def lab(color):
    r, g, b = color
    x, y, z = (0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.9505, 0.2126 * r + 0.7152 * g + 0.0722 * b, (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.089
    x, y, z = (v ** (1 / 3) if v > 0.008856 else 7.787 * v + 16 / 116 for v in (x, y, z))
    return 116 * y - 16, 500 * (x - y), 200 * (y - z)


def far(a, b, eyes="everybody"):
    """How different two colours are for some eyes."""
    return sum((p - q) ** 2 for p, q in zip(lab(seen_by(eyes, linear(a))), lab(seen_by(eyes, linear(b))))) ** 0.5


def contrast(a, b):
    a, b = (0.2126 * r + 0.7152 * g + 0.0722 * b for r, g, b in (linear(a), linear(b)))
    return (max(a, b) + 0.05) / (min(a, b) + 0.05)


def main(args):
    cut = args.index("--behind") if "--behind" in args else len(args)
    try:
        colors, behind = dict(one.split("=") for one in args[:cut]), args[cut + 1 :]
        [linear(c) for c in (*colors.values(), *behind)]
    except (ValueError, IndexError):
        sys.exit(__doc__)
    if len(colors) < 2:
        sys.exit(__doc__)
    bad = 0
    for a, b in itertools.combinations(colors, 2):
        for eyes in EYES:
            if (apart := far(colors[a], colors[b], eyes)) < APART:
                bad += 1
                print(f"BAD {a} and {b} are nearly the same {'for' if eyes == 'everybody' else 'for who sees'} {eyes}: {apart:.0f}, and {APART} is the least. Make one of them lighter or darker, or give it another shape")
    for name, back in itertools.product(colors, behind):
        if (much := contrast(colors[name], back)) < SEEN:
            bad += 1
            print(f"BAD {name} is lost over {back}: {much:.1f}, and {SEEN} is the least. A dark or a light line around it is enough")
    print(f"{'BAD' if bad else 'ok '} {bad} problems")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
