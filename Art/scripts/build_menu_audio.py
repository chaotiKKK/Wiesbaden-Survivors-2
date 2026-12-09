"""Render the original Wiesbaden Survivors 2 interface audio at 32 kHz."""

import json
import math
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

RATE = 32_000
BEAT = 60.0 / 112
TAU = 2 * math.pi
OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd() / "Build" / "menu-audio"
CHORDS = (
    (38, (50, 57, 64, 65)), (34, (50, 57, 60, 65)),
    (41, (53, 57, 60, 67)), (36, (48, 55, 62, 65)),
    (38, (50, 57, 60, 65)), (34, (46, 53, 60, 64)),
    (31, (50, 57, 58, 65)), (33, (49, 55, 58, 64)),
)
MOTIF = (
    ((0.5, 74, .6), (1.25, 77, .35), (2, 81, .95), (3.25, 79, .35)),
    ((0, 76, .7), (1, 74, .45), (2.5, 72, .9)),
    ((0.5, 69, .6), (1.25, 72, .35), (2, 77, 1.45)),
    ((0.5, 76, .75), (2, 74, 1.25)),
    ((0.5, 74, .6), (1.25, 77, .35), (2, 81, .95), (3.25, 84, .35)),
    ((0, 82, .7), (1, 81, .45), (2.5, 77, .9)),
    ((0.5, 79, .65), (1.25, 77, .4), (2.5, 74, .9)),
    ((0.5, 76, .75), (2, 73, .55), (3, 69, .55)),
)


def time(seconds):
    return np.arange(round(seconds * RATE), dtype=np.float64) / RATE


def tone(note, seconds, voice):
    t = time(seconds)
    phase = TAU * 440 * 2 ** ((note - 69) / 12) * t
    if voice == "pad":
        sound = (.54 * np.sin(.998 * phase) + .36 * np.sin(1.002 * phase)
                 + .14 * np.sin(2 * phase) + .07 * np.sin(3 * phase))
        envelope = np.minimum(t / .23, 1) * np.minimum((seconds - t) / .37, 1)
    elif voice == "glass":
        sound = (np.sin(phase + .36 * np.sin(phase * 2.013) * np.exp(-t * 6))
                 + .16 * np.sin(phase * 3.005) * np.exp(-t * 8))
        envelope = np.minimum(t / .014, 1) * np.exp(-t * 3.6)
    elif voice == "lead":
        vibrato = .11 * np.sin(TAU * 5.2 * t) * (1 - np.exp(-t * 5))
        sound = np.sin(phase + vibrato) + .24 * np.sin(2 * phase) + .09 * np.sin(3 * phase)
        envelope = np.minimum(t / .028, 1) * np.exp(-t * 1.15)
    else:
        sound = np.sin(phase) + .27 * np.sin(2 * phase) + .13 * np.sin(3 * phase)
        envelope = np.minimum(t / .009, 1) * np.exp(-t * 4.5)
    return sound * envelope * np.minimum((seconds - t) / .042, 1)


def drum(kind, rng):
    seconds = {"kick": .29, "brush": .17, "hat": .085}[kind]
    t = time(seconds)
    if kind == "kick":
        phase = TAU * (45 * t + 47 / 52 * (1 - np.exp(-52 * t)))
        body = np.sin(phase) * np.exp(-t * 16)
        sound = body + rng.normal(0, .13, t.size) * np.exp(-t * 175)
    else:
        edges = (900, 5200) if kind == "brush" else (4300, 11_000)
        band = signal.butter(2, edges, btype="bandpass", fs=RATE, output="sos")
        sound = signal.sosfilt(band, rng.normal(0, .55, t.size))
        sound *= np.exp(-t * (28 if kind == "brush" else 64))
        if kind == "brush":
            sound += .27 * np.sin(TAU * 158 * t) * np.exp(-t * 47)
    return sound * np.minimum(t / .004, 1) * np.minimum((seconds - t) / .018, 1)


def place(bus, sound, start, gain, pan=0.0):
    index = round(start * RATE)
    left = gain * math.sqrt((1 - pan) / 2)
    right = gain * math.sqrt((1 + pan) / 2)
    head = min(len(sound), len(bus) - index)
    bus[index:index + head, 0] += sound[:head] * left
    bus[index:index + head, 1] += sound[:head] * right
    if head < len(sound):
        bus[:len(sound) - head, 0] += sound[head:] * left
        bus[:len(sound) - head, 1] += sound[head:] * right


def write(name, samples, peak_db):
    samples = np.tanh(samples * 1.15)
    samples *= 10 ** (peak_db / 20) / np.max(np.abs(samples))
    wavfile.write(OUT / (name + ".wav"), RATE, np.round(samples * 32767).astype("<i2"))
    boundary = samples[0] - samples[-1]
    return {"seconds": round(len(samples) / RATE, 3), "peak_dBFS": peak_db,
            "boundary_delta": float(np.max(np.abs(boundary)))}


def arrangement(scene, bars):
    rng = np.random.default_rng(20261209)
    buses = np.zeros((round(bars * 4 * BEAT * RATE), 2), dtype=np.float32)
    drum_gain = {"title": 1, "shop": .36, "pause": 0}[scene]
    lead_gain = {"title": .22, "shop": .13, "pause": .08}[scene]
    for bar in range(bars):
        chord_index = bar % len(CHORDS)
        root, chord = CHORDS[chord_index]
        at = bar * 4 * BEAT
        for index, note in enumerate(chord):
            pad = tone(note, 4.8 * BEAT, "pad")
            place(buses, pad, at, .091 if scene == "pause" else .061, (index - 1.5) * .28)
        for beat, note in ((0, root + 12), (1.5, root + 12), (2.5, root + 19), (3.5, root + 24)):
            if scene != "pause" or beat == 0:
                place(buses, tone(note, .66 * BEAT, "bass"), at + BEAT * beat, .27 if scene == "title" else .15)
        for index in range(8 if scene == "title" else 4):
            offset = (index + (bar % 2) * .05) * (0.5 if scene == "title" else 1)
            note = chord[(index + bar) % 4] + (12 if index % 3 == 2 else 0)
            place(buses, tone(note, .92 * BEAT, "glass"), at + offset * BEAT,
                  (.085 if scene != "pause" else .049) * (1.18 if index % 2 == 0 else .84),
                  -.31 if index % 2 == 0 else .31)
        if scene == "title" or (scene == "shop" and bar % 2 == 0) or (scene == "pause" and bar % 4 == 0):
            for beat, note, length in MOTIF[chord_index]:
                voice = "lead" if scene == "title" else "glass"
                phrase = tone(note if scene != "pause" else note - 12, length * BEAT, voice)
                place(buses, phrase, at + beat * BEAT, lead_gain)
                place(buses, phrase, at + (beat + .75) * BEAT, lead_gain * .22, .58)
        if drum_gain:
            for beat in ((0, 1.5, 2.75) if bar % 2 else (0, 2, 3.5)):
                place(buses, drum("kick", rng), at + beat * BEAT, .54 * drum_gain)
            for beat in (1, 3):
                place(buses, drum("brush", rng), at + beat * BEAT, .31 * drum_gain, -.15)
            for beat in (.5, 1.5, 2.5, 3.5):
                place(buses, drum("hat", rng), at + beat * BEAT, .19 * drum_gain, .39)
    return buses


def intro():
    output = np.zeros((round(3.5 * RATE), 2), dtype=np.float32)
    rng = np.random.default_rng(9710)
    swell_t = time(1.6)
    rise_filter = signal.butter(2, (280, 2800), btype="bandpass", fs=RATE, output="sos")
    swell = signal.sosfilt(rise_filter, rng.normal(0, 1, swell_t.size))
    swell *= np.sin(np.pi * swell_t / 1.6) ** 2
    place(output, swell, 0.06, .23, -.28)
    for at, note in ((.34, 62), (.63, 65), (.94, 69), (1.36, 74), (1.95, 76)):
        place(output, tone(note, 1.32, "glass"), at, .36, .18)
    place(output, drum("kick", rng), 1.65, .49)
    place(output, tone(38, 1.02, "bass"), 1.65, .34)
    for note in (50, 57, 64, 65):
        place(output, tone(note, 1.64, "pad"), 1.7, .093, -.23)
    return output


def click(notes, seconds, noise_gain):
    t = time(seconds)
    rng = np.random.default_rng(45)
    low = signal.butter(2, 2200, fs=RATE, output="sos")
    sound = signal.sosfilt(low, rng.normal(0, 1, t.size)) * noise_gain * np.exp(-t * 93)
    for index, note in enumerate(notes):
        delay = .032 * index
        onset = round(delay * RATE)
        sound[onset:] += tone(note, (len(t) - onset) / RATE, "glass")[:len(t) - onset] * (.57 / (index + 1))
    return sound * np.minimum(t / .006, 1) * np.minimum((seconds - t) / .033, 1)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    report = {"bpm": 112, "sample_rate": RATE, "tracks": {}}
    tracks = report["tracks"]
    tracks["Intro_Studiologo"] = write("Intro_Studiologo", intro(), -5.0)
    for scene, name, bars, peak in (
        ("title", "Hauptmenue_Abend_ueber_Wiesbaden", 24, -4.5),
        ("shop", "Shop_Durchatmen", 16, -8.0),
        ("pause", "Pause_Echo_ueber_dem_Damm", 16, -9.5),
    ):
        loop = arrangement(scene, bars)
        # Match the first PCM sample to the tail without shifting the downbeat.
        seam = round(.004 * RATE)
        blend = np.cos(np.linspace(0, math.pi / 2, seam)) ** 2
        loop[:seam] += (loop[-1] - loop[0]) * blend[:, None]
        tracks[name] = write(name, loop, peak)
    for name, notes, seconds, texture, peak in (
        ("UI_Auswahl", (72,), .083, .46, -16),
        ("UI_Bestaetigen", (69, 74), .126, .34, -12),
        ("UI_Zurueck", (69, 62), .139, .33, -14),
        ("UI_Nicht_verfuegbar", (61, 58), .185, .54, -13),
        ("UI_Shop_Kauf", (69, 74, 77), .238, .28, -10),
        ("UI_Belohnung", (74, 77, 81), .328, .18, -10),
    ):
        tracks[name] = write(name, click(notes, seconds, texture), peak)
    (OUT / "audio_checks.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
