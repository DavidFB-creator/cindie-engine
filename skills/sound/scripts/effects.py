"""Makes the effects of an old game console, as WAV files, with nothing but Python.

    python effects.py assets/sfx                      # one of each kind
    python effects.py assets/sfx jump coin --seed 5   # only those, and others: each seed is another sound
    python effects.py --list

They are written with a wave, how its pitch moves and how it dies away. To make your own, call effect() from your script.
"""
import argparse
import math
import pathlib
import random
import struct
import wave

RATE = 48000


def effect(notes, shape="square", slide=1.0, hold=0.02, fade=0.15, wobble=0.0, noise=0.0, duty=0.5, soft=1.0, chance=None):
    """A sound, as numbers from -1 to 1.

    notes: (Hz, seconds) one after the other. slide: how much its pitch has changed at the end; 2 is an octave up. hold and fade: seconds
    before it dies away, and that it takes. noise: from 0, only the wave, to 1, only noise. soft: from 0, very dull, to 1, very bright.
    """
    chance = chance or random.Random(1)
    total = max(sum(s for _, s in notes), hold + fade)
    out, phase, crack, since, low = [], 0.0, 0.0, 0.0, 0.0
    for i in range(int(total * RATE)):
        t = i / RATE
        at, pitch = 0.0, notes[-1][0]
        for hz, seconds in notes:
            if t < at + seconds:
                pitch = hz
                break
            at += seconds
        pitch *= slide ** (t / total) * (1 + wobble * math.sin(t * 2 * math.pi * 14))
        phase = (phase + pitch / RATE) % 1
        since += pitch * 8 / RATE
        if since >= 1:
            since, crack = 0.0, chance.uniform(-1, 1)
        tone = {"square": 1.0 if phase < duty else -1.0, "triangle": 4 * abs(phase - 0.5) - 1, "saw": 2 * phase - 1, "sine": math.sin(2 * math.pi * phase)}[shape]
        loud = 1.0 if t < hold else max(0.0, 1 - (t - hold) / fade) ** 1.6
        loud *= min(1.0, t / 0.002)  # without this, it starts with a click
        value = (tone * (1 - noise) + crack * noise) * loud
        low += (value - low) * (0.08 + 0.92 * soft)
        out.append(low)
    return out


def kinds(chance):
    """One of each kind, a bit different for each seed."""
    up = chance.uniform(0.9, 1.12)
    c = chance
    return {
        "jump": lambda: effect([(260 * up, 0.18)], "square", slide=c.uniform(1.8, 2.4), hold=0.04, fade=0.14, duty=0.25, soft=0.5),
        "land": lambda: effect([(110 * up, 0.08)], "triangle", slide=0.5, hold=0.0, fade=0.08, noise=0.35, soft=0.3),
        "coin": lambda: effect([(988 * up, 0.07), (1319 * up, 0.25)], "square", hold=0.09, fade=0.23, duty=0.5, soft=0.45),
        "power": lambda: effect([(h * up, 0.07) for h in (392, 523, 659, 784, 1047)], "square", hold=0.3, fade=0.2, duty=0.25, soft=0.5),
        "shoot": lambda: effect([(880 * up, 0.16)], "saw", slide=c.uniform(0.15, 0.3), hold=0.01, fade=0.15, soft=0.6),
        "hit": lambda: effect([(320 * up, 0.12)], "square", slide=0.4, hold=0.02, fade=0.1, noise=0.5, soft=0.55),
        "hurt": lambda: effect([(220 * up, 0.3)], "saw", slide=0.45, hold=0.05, fade=0.25, wobble=0.12, noise=0.15, soft=0.45),
        "boom": lambda: effect([(90 * up, 0.7)], "triangle", slide=0.35, hold=0.05, fade=0.65, noise=0.75, soft=0.16),
        "press": lambda: effect([(520 * up, 0.05)], "square", slide=1.2, hold=0.01, fade=0.05, duty=0.5, soft=0.35),
        "hover": lambda: effect([(700 * up, 0.03)], "triangle", hold=0.0, fade=0.03, soft=0.5),
        "cheer": lambda: effect([(h * up, 0.11) for h in (523, 659, 784, 659, 784, 1047)] + [(1319 * up, 0.35)], "square", hold=0.75, fade=0.3, duty=0.25, soft=0.45),
        "lose": lambda: effect([(h * up, 0.16) for h in (392, 370, 349)] + [(262 * up, 0.4)], "triangle", slide=0.92, hold=0.55, fade=0.35, wobble=0.02, soft=0.6),
    }


LOUD = {"hover": 0.25, "press": 0.4, "land": 0.45, "jump": 0.5, "boom": 0.85}  # the highest it gets; the others, 0.6


def save(path, sound, loud=0.6):
    path = pathlib.Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    most = max(map(abs, sound)) or 1
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
        w.writeframes(struct.pack(f"<{len(sound)}h", *(int(v / most * loud * 32767) for v in sound)))


def main():
    names = list(kinds(random.Random(1)))
    p = argparse.ArgumentParser(description="Makes the effects of an old game console.")
    p.add_argument("folder", nargs="?", help="where to leave them, such as assets/sfx")
    p.add_argument("which", nargs="*", help="which ones; all of them if it is not said")
    p.add_argument("--seed", type=int, default=1, help="another number, other sounds")
    p.add_argument("--list", action="store_true", help="says which ones there are")
    o = p.parse_args()
    if o.list or not o.folder:
        print("there is:", ", ".join(names))
        return
    if lost := set(o.which) - set(names):
        p.error(f"there is no {', '.join(lost)}. There is: {', '.join(names)}")
    for name in o.which or names:
        save(pathlib.Path(o.folder) / f"{name}.wav", kinds(random.Random(o.seed * 100 + names.index(name)))[name](), LOUD.get(name, 0.6))
        print(f"{o.folder}/{name}.wav")


if __name__ == "__main__":
    main()
