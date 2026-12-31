"""Writes the tune of this example: python examples/music/score.py

A score usually comes from a program for writing music. This one is written with code only so that it can be read and changed here.
"""
import pathlib
import random
import struct

TICKS = 480  # in each beat
BEATS = 4  # in each bar
TEMPO = 84
HARP, BASS, MARIMBA, STRINGS, FLUTE, DRUMS = 0, 1, 2, 3, 4, 9
PROGRAM = {HARP: 46, BASS: 45, MARIMBA: 12, STRINGS: 48, FLUTE: 73}
VOLUME = {HARP: 88, BASS: 108, MARIMBA: 92, STRINGS: 62, FLUTE: 74, DRUMS: 84}
PAN = {HARP: 40, BASS: 64, MARIMBA: 84, STRINGS: 58, FLUTE: 76, DRUMS: 64}
# the bass, and the notes of the harp and of the strings, one chord for each bar
CHORDS = [
    (38, (57, 60, 64, 65, 69, 72), (53, 57, 60, 64)),  # Dm9
    (43, (58, 62, 65, 69, 70, 74), (53, 58, 62, 65)),  # Gm9
    (36, (55, 58, 62, 64, 67, 74), (52, 58, 62, 64)),  # C9
    (41, (57, 60, 64, 67, 69, 76), (52, 57, 60, 67)),  # Fmaj9
    (34, (57, 58, 62, 65, 69, 74), (53, 57, 58, 62)),  # Bbmaj7
    (43, (58, 62, 65, 67, 70, 77), (55, 58, 62, 65)),  # Gm7
    (45, (57, 62, 64, 67, 69, 74), (55, 57, 62, 64)),  # A7sus
    (45, (57, 61, 64, 67, 70, 73), (55, 58, 61, 64)),  # A7b9
]
# (beat, note, length), one line for each bar
MELODY = [
    [(0.5, 69, 0.5), (1, 72, 0.5), (1.75, 74, 0.75), (3, 72, 0.5)],
    [(0, 70, 1), (1.5, 69, 0.5), (2, 67, 1.5)],
    [(0.5, 67, 0.5), (1, 70, 0.5), (1.75, 72, 0.75), (3, 74, 0.75)],
    [(0, 72, 1.5), (2.5, 69, 0.5), (3, 67, 0.5)],
    [(0.5, 65, 0.5), (1, 69, 0.5), (1.75, 74, 1), (3.25, 72, 0.5)],
    [(0, 70, 0.75), (1, 74, 0.75), (2, 77, 1.5)],
    [(0, 76, 1), (1.5, 74, 0.5), (2, 69, 1.5)],
    [(0.5, 73, 0.5), (1.5, 70, 0.5), (2.5, 69, 1)],
]
SONG = [  # what the flute answers, only the second time
    [(0, 77, 3)], [(0, 74, 2), (2.5, 77, 1)], [(0, 76, 3.5)], [(0.5, 72, 3)],
    [(0, 77, 2), (2, 81, 1.5)], [(0, 79, 3)], [(0, 74, 2), (2, 76, 1.5)], [(0, 73, 3)],
]  # fmt: skip
chance = random.Random(4)
notes = []  # channel, beat, length, note, how hard


def play(channel, beat, length, note, hard):
    late = chance.uniform(-0.012, 0.014)  # nobody is a clock
    if beat % 1 == 0.5 or beat % 0.5 == 0.25:
        late += 0.045  # a bit of swing
    notes.append((channel, max(beat + late, 0), length, note, max(1, min(127, round(hard + chance.uniform(-6, 6))))))


for bar in range(16):
    at, again = bar * BEATS, bar >= 8
    bass, harp, strings = CHORDS[bar % 8]
    for k, step in enumerate((0, 1, 2, 3, 4, 5, 3, 2)):
        play(HARP, at + k * 0.5, 0.9, harp[step] + (12 if again and k in (4, 5) else 0), 74 if k == 0 else 58)
    play(BASS, at, 1.4, bass, 98)
    play(BASS, at + 1.75, 0.6, bass + 7, 74)
    play(BASS, at + 2.5, 1.2, bass + 12 if bar % 2 else bass, 84)
    for note in strings:
        play(STRINGS, at, 3.9, note, 60)
    for beat, note, length in MELODY[bar % 8]:
        play(MARIMBA, at + beat, length, note + (12 if again and bar % 4 == 1 else 0), 84)
    if again:
        for beat, note, length in SONG[bar % 8]:
            play(FLUTE, at + beat, length, note, 72)
    for k in range(4):
        play(DRUMS, at + k + 0.5, 0.2, 54, 52)
        if k % 2:
            play(DRUMS, at + k, 0.2, 37, 70)
    play(DRUMS, at, 0.5, 36, 92)
    play(DRUMS, at + 2.5, 0.5, 36, 76)
    play(DRUMS, at + 1.75, 0.3, 62, 50)
    if bar % 4 == 3:
        play(DRUMS, at + 3.25, 0.3, 62, 62)
        play(DRUMS, at + 3.5, 0.3, 62, 74)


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


end = 16 * BEATS * TICKS
tracks = [track([(0, 0, b"\xff\x51\x03" + struct.pack(">I", 60_000_000 // TEMPO)[1:])], end)]
for channel in sorted(VOLUME):
    events = [(0, 0, bytes((0xB0 | channel, 7, VOLUME[channel]))), (0, 1, bytes((0xB0 | channel, 10, PAN[channel])))]
    if channel in PROGRAM:
        events.append((0, 2, bytes((0xC0 | channel, PROGRAM[channel]))))
    for who, beat, length, note, hard in notes:
        if who == channel:
            start, stop = round(beat * TICKS), min(round((beat + length) * TICKS), end - 1)
            events += [(start, 4, bytes((0x90 | channel, note, hard))), (max(stop, start + 1), 3, bytes((0x80 | channel, note, 0)))]
    tracks.append(track(events, end))
out = pathlib.Path(__file__).parent / "assets/music/evening.mid"
out.write_bytes(b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), TICKS) + b"".join(tracks))
print(f"{out.name}: {len(notes)} notes, {out.stat().st_size} bytes")
