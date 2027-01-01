"""Makes all that is heard in Siesta: python examples/siesta/sounds.py

The effects, the instruments of the band and the two songs are written here, with nothing but Python. In the song of the band each musician is a
part of its own, so that whoever is made quiet stops being heard: see music_part() in audio/audio.h.
"""
import math
import pathlib
import random
import struct
import wave

RATE = 24000
HERE = pathlib.Path(__file__).parent / "assets"
TURN = 2 * math.pi
chance = random.Random(7)


def save(path, sound, loud=0.9):
    most = max(map(abs, sound)) or 1
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, RATE, 0, "NONE", ""))
        out.writeframes(b"".join(struct.pack("<h", round(v / most * loud * 32767)) for v in sound))


def noise(seconds, dull=1.0):
    """Hiss. dull: from 1, all of it, to nearly 0, only what is low."""
    low, out = 0.0, []
    for _ in range(int(seconds * RATE)):
        low += (chance.uniform(-1, 1) - low) * dull
        out.append(low)
    return out


def shaped(sound, rise, fade):
    """It comes in, and then it dies away: seconds until it is at its most, and until it is nearly nothing."""
    return [v * min(i / RATE / rise, 1) * math.exp(-4 * max(i / RATE - rise, 0) / fade) for i, v in enumerate(sound)]


def tone(seconds, pitch, parts, rise=0.005, fade=0.3):
    """pitch: a number, or what it is at each moment from 0 to 1. parts: how much there is of each multiple."""
    at, out, count = 0.0, [], int(seconds * RATE)
    for i in range(count):
        at += (pitch(i / count) if callable(pitch) else pitch) / RATE
        out.append(sum(much * math.sin(TURN * at * k) for k, much in parts.items()))
    return shaped(out, rise, fade)


def together(*sounds):
    """Several at once: each one with the second at which it comes in, and how loud."""
    out = [0.0] * max(int(at * RATE) + len(s) for at, _, s in sounds)
    for at, loud, sound in sounds:
        for i, v in enumerate(sound):
            out[int(at * RATE) + i] += v * loud
    return out


def string(pitch, seconds, soft=0.5):
    """A plucked string: some hiss that goes round and round and gets softer (Karplus and Strong)."""
    line, low = [], 0.0
    for _ in range(round(RATE / pitch)):
        low += (chance.uniform(-1, 1) - low) * soft
        line.append(low)
    out = []
    for i in range(int(seconds * RATE)):
        k = i % len(line)
        out.append(line[k])
        line[k] = (line[k] + line[(k + 1) % len(line)]) * 0.4985
    return shaped(out, 0.002, seconds * 1.6)


# ---------- effects


def effects():
    brass = {1: 1, 2: 0.8, 3: 0.6, 4: 0.4, 5: 0.25}
    bell = {1: 0.5, 2: 1, 2.4: 0.6, 3: 0.5, 4.1: 0.4, 5.4: 0.25}
    yield "throw", shaped([a * math.sin(math.pi * i / 3600) for i, a in enumerate(noise(0.15, 0.35))], 0.05, 0.1)
    yield "slap", together((0, 1, shaped(noise(0.12, 0.7), 0.001, 0.05)), (0, 0.8, tone(0.1, lambda t: 260 - 140 * t, {1: 1}, 0.001, 0.07)))
    yield "pot", together((0, 1, tone(0.5, 740, {1: 1, 2.76: 0.8, 5.4: 0.5, 8.9: 0.3}, 0.001, 0.3)), (0, 0.5, shaped(noise(0.05), 0.001, 0.02)))
    yield "hush", tone(0.13, lambda t: 380 + 620 * t, {1: 1, 2: 0.2}, 0.004, 0.12)
    yield "coin", together((0, 1, tone(0.1, 1319, {1: 1, 3: 0.2}, 0.001, 0.1)), (0.06, 1, tone(0.3, 1760, {1: 1, 3: 0.2}, 0.001, 0.2)))
    yield "splash", shaped(noise(0.32, 0.45), 0.03, 0.2)
    yield "chat", together(*((k * 0.085, 1, tone(0.09, f, {1: 1, 2: 0.6, 3: 0.5, 4: 0.2}, 0.015, 0.08)) for k, f in enumerate((262, 311, 247, 294, 220))))
    yield "meow", tone(0.5, lambda t: 520 + 330 * math.sin(math.pi * min(t * 1.35, 1)), {1: 1, 2: 0.7, 3: 0.45, 4: 0.2}, 0.07, 0.5)
    yield "gust", shaped([a * (0.5 + 0.5 * math.sin(i / 1700)) for i, a in enumerate(noise(0.7, 0.12))], 0.2, 0.45)
    yield "bells", together((0, 1, tone(3.2, 392, bell, 0.002, 2.2)), (0.62, 0.9, tone(2.8, 330, bell, 0.002, 2.2)), (1.24, 1, tone(2.6, 392, bell, 0.002, 2)))
    yield "wake", together((0, 1, tone(0.42, lambda t: 150 - 40 * t + 30 * math.sin(t * 9), {1: 1, 2: 0.9, 3: 0.7, 4: 0.5, 5: 0.35}, 0.03, 0.35)), (0, 0.25, shaped(noise(0.4, 0.2), 0.05, 0.25)))
    yield "horn", together((0, 1, tone(0.28, 349, brass, 0.02, 0.4)), (0.24, 1, tone(0.5, 440, brass, 0.02, 0.5)))
    yield "build", together((0, 1, tone(0.16, lambda t: 190 - 90 * t, {1: 1, 2: 0.3}, 0.001, 0.12)), (0.07, 0.7, tone(0.2, 587, {1: 1, 2: 0.3}, 0.004, 0.16)), (0.14, 0.7, tone(0.25, 880, {1: 1, 2: 0.3}, 0.004, 0.2)))
    yield "no", together((0, 1, tone(0.1, 196, {1: 1, 2: 0.6, 3: 0.4}, 0.003, 0.1)), (0.1, 1, tone(0.16, 147, {1: 1, 2: 0.6, 3: 0.4}, 0.003, 0.14)))
    yield "press", tone(0.07, 700, {1: 1, 2: 0.3}, 0.002, 0.05)
    yield "hover", tone(0.05, 990, {1: 1}, 0.004, 0.04)
    pipes = [587, 659, 740, 880, 988, 1175]
    yield "pipes", together(*((k * 0.055, 1, tone(0.16, f, {1: 1, 2: 0.12}, 0.01, 0.13)) for k, f in enumerate(pipes + pipes[::-1])))
    yield "tiles", together(*((chance.uniform(0, 0.85), chance.uniform(0.3, 1), tone(0.09, chance.uniform(1500, 3400), {1: 1, 2.7: 0.6}, 0.001, 0.04)) for _ in range(34)))
    yield "win", together(*((k * 0.13, 1, tone(0.5, f, brass, 0.012, 0.4)) for k, f in enumerate((523, 659, 784, 1047))))
    yield "lose", together(*((k * 0.24, 1, tone(0.4 + 0.5 * (k == 3), f if k < 3 else lambda t: 262 * (1 + 0.03 * math.sin(t * 40)) * (1 - 0.12 * t), brass, 0.02, 0.5)) for k, f in enumerate((349, 330, 311, 262))))
    count = 2 * RATE  # the cicadas: two seconds, that join with themselves
    buzz = [math.sin(TURN * 4300 * i / RATE) * 0.6 + math.sin(TURN * 5150 * i / RATE) * 0.4 for i in range(count)]
    yield "cicadas", [b * (0.35 + 0.65 * abs(math.sin(TURN * 11 * i / RATE)) ** 3) * (0.75 + 0.25 * math.sin(TURN * i / count)) for i, b in enumerate(buzz)]


# ---------- instruments


def held(note, parts, rise, breath):
    """Something that is blown, which can be held for ever: its end is a loop. What it says to the .sfz."""
    pitch = 440 * 2 ** ((note - 69) / 12)
    round_ = round(RATE / pitch)
    turns = max(1, round(0.12 * RATE / round_))
    start, out = int(0.22 * RATE / round_) * round_, []
    for i in range(start + turns * round_):
        open_ = min(i / (rise * RATE), 1)
        out.append(open_ * sum(much * open_ ** (k * 0.35) * math.sin(TURN * k * i / round_) for k, much in parts.items()))
    for i in range(int(0.05 * RATE)):
        out[i] += chance.uniform(-1, 1) * breath * (1 - i / (0.05 * RATE))
    return out, f"pitch_keycenter={note} tune={round(1200 * math.log2(pitch * round_ / RATE))} loop_mode=loop_continuous loop_start={start} loop_end={start + turns * round_ - 1}"


def instrument(name, notes, make, how):
    regions = [f"// {name}: made by sounds.py", f"<global> {how}"]
    for i, note in enumerate(notes):
        sound, says = make(note)
        save(HERE / "instruments" / name / f"{note}.wav", sound)
        low = 0 if i == 0 else (notes[i - 1] + note) // 2 + 1
        high = 127 if i + 1 == len(notes) else (note + notes[i + 1]) // 2
        regions.append(f"<region> sample={name}/{note}.wav lokey={low} hikey={high} {says}")
    (HERE / "instruments" / f"{name}.sfz").write_text("\n".join(regions) + "\n", encoding="utf-8", newline="\n")


def instruments():
    trumpet = {1: 0.7, 2: 1, 3: 0.95, 4: 0.75, 5: 0.5, 6: 0.33, 7: 0.2, 8: 0.12}
    clarinet = {1: 1, 2: 0.06, 3: 0.72, 4: 0.05, 5: 0.42, 7: 0.25, 9: 0.12}
    tuba = {1: 1, 2: 0.75, 3: 0.42, 4: 0.22, 5: 0.1}
    instrument("trumpet", (64, 71, 78), lambda n: held(n, trumpet, 0.05, 0.25), "ampeg_attack=0.005 ampeg_release=0.07")
    instrument("clarinet", (67, 75, 83), lambda n: held(n, clarinet, 0.04, 0.12), "ampeg_attack=0.005 ampeg_release=0.08")
    instrument("tuba", (34, 41, 48), lambda n: held(n, tuba, 0.035, 0.2), "ampeg_attack=0.004 ampeg_release=0.06")
    instrument("guitar", (45, 54, 63, 72), lambda n: (string(440 * 2 ** ((n - 69) / 12), 1.5), f"pitch_keycenter={n} loop_mode=one_shot"), "ampeg_release=0.3")
    crash = {k: 1 / (1 + k * 0.05) for k in (1, 1.34, 1.79, 2.21, 2.68, 3.33, 3.97, 4.71, 5.43)}
    cymbals = together((0, 1, shaped(noise(1.1), 0.002, 0.7)), (0, 0.25, tone(1.1, 1900, crash, 0.002, 0.8)))
    instrument("cymbals", (60,), lambda n: (cymbals, f"pitch_keycenter={n} loop_mode=one_shot"), "ampeg_release=0.2")
    drums = {
        36: together((0, 1, tone(0.5, lambda t: 92 - 34 * t, {1: 1, 1.6: 0.3}, 0.002, 0.3)), (0, 0.25, shaped(noise(0.05, 0.3), 0.001, 0.02))),
        38: together((0, 1, shaped(noise(0.22), 0.001, 0.12)), (0, 0.6, tone(0.14, 210, {1: 1, 1.5: 0.5}, 0.001, 0.09))),
        39: together(*((k * 0.009, 1 - k * 0.2, shaped(noise(0.09, 0.8), 0.001, 0.035)) for k in range(3))),
    }
    lines = ["// drums: made by sounds.py", "<global> loop_mode=one_shot"]
    for key, sound in drums.items():
        save(HERE / f"instruments/drums/{key}.wav", sound)
        lines.append(f"<region> sample=drums/{key}.wav key={key}")
    (HERE / "instruments/drums.sfz").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


# ---------- songs

TICKS = 480  # in each beat
GUITAR, TRUMPET, CLARINET, TUBA, CYMBALS, DRUMS = 0, 1, 2, 3, 4, 9
PROGRAM = {GUITAR: 24, TRUMPET: 56, CLARINET: 71, TUBA: 58, CYMBALS: 120}
PAN = {GUITAR: 58, TRUMPET: 80, CLARINET: 46, TUBA: 64, CYMBALS: 92, DRUMS: 64}


def length_of(n):
    out = [n & 127]
    while n := n >> 7:
        out.insert(0, n & 127 | 128)
    return bytes(out)


def track(events, end):
    out, before = b"", 0
    for tick, _, data in sorted(events, key=lambda e: e[:2]):
        out += length_of(tick - before) + data
        before = tick
    out += length_of(end - before) + b"\xff\x2f\0"
    return b"MTrk" + struct.pack(">I", len(out)) + out


def song(name, tempo, beats, volume, notes):
    """notes: channel, beat, length, note, how hard."""
    end, tracks = beats * TICKS, []
    tracks.append(track([(0, 0, b"\xff\x51\x03" + struct.pack(">I", 60_000_000 // tempo)[1:])], end))
    for channel in sorted(volume):
        events = [(0, 0, bytes((0xB0 | channel, 7, volume[channel]))), (0, 1, bytes((0xB0 | channel, 10, PAN[channel])))]
        if channel in PROGRAM:
            events.append((0, 2, bytes((0xC0 | channel, PROGRAM[channel]))))
        for who, beat, length, note, hard in notes:
            if who == channel:
                start = max(round((beat + chance.uniform(-0.008, 0.012)) * TICKS), 0)
                stop = min(max(round((beat + length) * TICKS), start + 1), end - 1)
                events += [(start, 4, bytes((0x90 | channel, note, max(1, min(127, round(hard + chance.uniform(-6, 6))))))), (stop, 3, bytes((0x80 | channel, note, 0)))]
        tracks.append(track(events, end))
    path = HERE / f"music/{name}.mid"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), TICKS) + b"".join(tracks))


# la menor, sol, fa, mi: what all the south goes down by
CHORDS = {"Am": (45, (57, 60, 64, 69, 72)), "G": (43, (55, 59, 62, 67, 71)), "F": (41, (53, 57, 60, 65, 69)), "E": (40, (52, 56, 59, 64, 68)), "Dm": (38, (57, 62, 65, 69, 74)), "C": (48, (55, 60, 64, 67, 72))}


def quiet_song():
    """While he sleeps: a guitar that somebody plays in the shade. The claps come in when there is trouble."""
    notes, way = [], ("Am", "Am", "G", "G", "F", "F", "E", "E", "Dm", "Am", "F", "E", "Am", "G", "F", "E")
    sings = {1: ((0, 76, 1), (1, 74, 0.5), (1.5, 72, 1.5)), 3: ((0, 74, 1), (1, 72, 0.5), (1.5, 71, 1.5)), 5: ((0, 72, 1), (1, 71, 0.5), (1.5, 69, 1.5)), 7: ((0, 68, 1), (1.5, 71, 0.5), (2, 76, 2)),
             8: ((1, 77, 1), (2, 76, 0.5), (2.5, 74, 1)), 9: ((1, 76, 1), (2, 74, 0.5), (2.5, 72, 1)), 10: ((1, 74, 0.5), (1.5, 72, 0.5), (2, 69, 1.5)), 11: ((0.5, 68, 0.5), (1, 71, 0.5), (1.5, 74, 0.5), (2, 72, 0.5), (2.5, 71, 1.5)),
             15: ((0, 76, 0.5), (0.5, 74, 0.5), (1, 72, 0.5), (1.5, 71, 0.5), (2, 68, 2))}  # fmt: skip
    for bar, name in enumerate(way):
        bass, high = CHORDS[name]
        at = bar * 4
        notes.append((GUITAR, at, 2, bass, 92))
        notes.append((GUITAR, at + 2, 2, bass + 7 if name != "E" else bass + 12, 74))
        for k, step in enumerate((1, 2, 3, 2, 4, 2, 3)):
            notes.append((GUITAR, at + 0.5 + k * 0.5, 0.9, high[step] - (12 if high[step] > 64 else 0), 50 + 8 * (k % 2)))
        notes += [(GUITAR, at + beat, length, note - 12, 104) for beat, note, length in sings.get(bar, ())]
        for beat, hard in ((0, 88), (0.5, 50), (1, 66), (1.5, 88), (2.5, 74), (3, 88), (3.5, 54)):
            notes.append((DRUMS, at + beat, 0.2, 39, hard))
        notes += [(DRUMS, at, 0.3, 36, 84), (DRUMS, at + 2, 0.3, 36, 72)]
    song("siesta", 88, 64, {GUITAR: 100, DRUMS: 62}, notes)


def band_song():
    """The band: a march of the fiestas, with all of them out of breath."""
    notes, way = [], ("Am", "Am", "E", "Am", "Dm", "Am", "E", "Am", "C", "G", "C", "E", "Am", "G", "F", "E")
    tune = [((0, 69, 0.5), (0.5, 69, 0.25), (0.75, 69, 0.25), (1, 72, 0.5), (1.5, 76, 0.5), (2, 76, 1), (3, 74, 0.5), (3.5, 72, 0.5)), ((0, 71, 0.75), (0.75, 72, 0.25), (1, 74, 1), (2, 72, 1.5), (3.5, 71, 0.5)),
            ((0, 68, 0.5), (0.5, 71, 0.5), (1, 74, 0.5), (1.5, 76, 0.5), (2, 77, 1), (3, 76, 0.5), (3.5, 74, 0.5)), ((0, 76, 0.5), (0.5, 72, 0.5), (1, 69, 2), (3.5, 76, 0.5)),
            ((0, 77, 0.75), (0.75, 76, 0.25), (1, 74, 1), (2, 77, 0.75), (2.75, 76, 0.25), (3, 74, 1)), ((0, 76, 0.75), (0.75, 74, 0.25), (1, 72, 1), (2, 76, 1.5), (3.5, 74, 0.5)),
            ((0, 74, 0.5), (0.5, 72, 0.5), (1, 71, 0.5), (1.5, 74, 0.5), (2, 72, 0.5), (2.5, 71, 0.5), (3, 68, 0.5), (3.5, 71, 0.5)), ((0, 69, 1), (1, 76, 0.5), (1.5, 72, 0.5), (2, 69, 1.5)),
            ((0, 79, 1.5), (1.5, 76, 0.5), (2, 72, 1), (3, 76, 1)), ((0, 74, 1.5), (1.5, 71, 0.5), (2, 67, 1), (3, 71, 1)), ((0, 72, 0.5), (0.5, 76, 0.5), (1, 79, 1), (2, 77, 0.5), (2.5, 76, 0.5), (3, 74, 1)), ((0, 76, 2), (2, 68, 0.5), (2.5, 71, 0.5), (3, 74, 1)),
            ((0, 72, 0.5), (0.5, 76, 0.5), (1, 81, 1.5), (2.5, 79, 0.5), (3, 76, 1)), ((0, 71, 0.5), (0.5, 74, 0.5), (1, 79, 1.5), (2.5, 77, 0.5), (3, 74, 1)), ((0, 69, 0.5), (0.5, 72, 0.5), (1, 77, 1), (2, 76, 0.5), (2.5, 74, 0.5), (3, 72, 1)), ((0, 71, 0.5), (0.5, 68, 0.5), (1, 71, 0.5), (1.5, 74, 0.5), (2, 76, 2))]  # fmt: skip
    for bar, name in enumerate(way):
        bass, high = CHORDS[name]
        at = bar * 4
        for beat, note, length in tune[bar]:
            notes.append((TRUMPET, at + beat, length * 0.85, note, 98))
        for beat in range(4):
            notes.append((TUBA, at + beat, 0.45, (bass - (12 if bass > 46 else 0)) + (7 if beat % 2 else 0) - (12 if beat % 2 and bass > 43 else 0), 104))
            notes.append((DRUMS, at + beat, 0.2, 36, 100 if beat % 2 == 0 else 78))
            notes.append((DRUMS, at + beat + 0.5, 0.2, 38, 70))
            for k in range(2):  # the clarinet runs up and down
                notes.append((CLARINET, at + beat + k * 0.5, 0.42, high[(beat * 2 + k + bar) % 5] + 12, 74))
        notes += [(DRUMS, at + 3.5, 0.1, 38, 86), (DRUMS, at + 3.75, 0.1, 38, 92)]
        notes.append((CYMBALS, at, 1, 60, 100))
        notes.append((CYMBALS, at + 2, 1, 60, 62))
    song("band", 124, 64, {TRUMPET: 64, CLARINET: 52, TUBA: 74, CYMBALS: 42, DRUMS: 70}, notes)


if __name__ == "__main__":
    for name, sound in effects():
        save(HERE / f"sfx/{name}.wav", sound)
    instruments()
    quiet_song()
    band_song()
    print("made in", HERE)
