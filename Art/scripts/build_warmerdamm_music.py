"""Render the four original, sample-aligned Warmer Damm score stems.

Run with Python 3 and NumPy from any directory. The default destination is
Content/Data/Music. --check reports the levels and seam of existing stems.
"""
from __future__ import annotations

import argparse
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import wave

import numpy as np


RATE = 24_000
BPM = 128
BEAT = RATE * 60 // BPM
BAR = 4 * BEAT
BARS = 16
FRAMES = BARS * BAR
TAU = 2 * np.pi
STEM_PEAKS = {"Ambience": 0.28, "Pulse": 0.26, "Pressure": 0.23, "Boss": 0.29}
OUTPUT = Path(__file__).resolve().parents[2] / "Content" / "Data" / "Music"

# Roots and close voicings deliberately share common tones between sections.
HARMONY = {
    "Dm9": (38, (50, 53, 57, 60, 64)),
    "Bbmaj7": (34, (46, 53, 57, 60, 64)),
    "Gm6": (43, (50, 55, 58, 62, 64)),
    "Asus": (33, (45, 52, 55, 58, 62)),
    "A7": (33, (45, 52, 55, 58, 61)),
    "F6": (41, (48, 53, 57, 60, 62)),
    "Cadd9": (36, (48, 52, 55, 60, 62)),
}
CHORDS = (
    "Dm9", "Dm9", "Bbmaj7", "Bbmaj7", "Gm6", "Gm6", "Asus", "A7",
    "Dm9", "F6", "Bbmaj7", "Gm6", "Dm9", "Cadd9", "Bbmaj7", "A7",
)
GLASS_MOTIF = (
    ((0.75, 74), (2.50, 69), (3.25, 72)),
    ((1.50, 76), (3.00, 74)),
    ((0.75, 77), (2.50, 72), (3.25, 69)),
    ((1.50, 74),),
    ((0.75, 74), (2.50, 70), (3.25, 67)),
    ((1.50, 76), (3.00, 74)),
    ((0.75, 69), (2.50, 70), (3.25, 76)),
    ((1.50, 73),),
    ((0.75, 74), (2.50, 81), (3.25, 77)),
    ((1.50, 79), (2.75, 76)),
    ((0.75, 77), (2.50, 72), (3.25, 74)),
    ((1.50, 70),),
    ((0.75, 74), (2.50, 69), (3.25, 72)),
    ((1.50, 79), (3.00, 76)),
    ((0.75, 77), (2.50, 74), (3.25, 70)),
    ((1.50, 73), (3.25, 69)),
)


def frequency(note: int) -> float:
    return 440.0 * 2 ** ((note - 69) / 12)


@lru_cache(maxsize=32)
def samples(length: int) -> np.ndarray:
    return np.arange(length, dtype=np.float64) / RATE


def fade(signal: np.ndarray, attack: float, release: float) -> np.ndarray:
    """Apply smooth cosine edge ramps in place."""
    for duration, values in ((attack, signal), (release, signal[::-1])):
        count = min(len(values), max(1, round(duration * RATE)))
        ramp = np.sin(np.linspace(0.0, np.pi / 2, count)) ** 2
        if values.ndim == 2:
            ramp = ramp[:, None]
        values[:count] *= ramp
    return signal


def place(track: np.ndarray, frame: int, sound: np.ndarray, gain: float, pan: float = 0.0) -> None:
    """Place mono material in stereo, wrapping decay tails around the loop."""
    position = frame % FRAMES
    first = min(len(sound), FRAMES - position)
    angle = (pan + 1.0) * np.pi / 4
    left, right = gain * np.cos(angle), gain * np.sin(angle)
    track[position:position + first, 0] += sound[:first] * left
    track[position:position + first, 1] += sound[:first] * right
    track[:len(sound) - first, 0] += sound[first:] * left
    track[:len(sound) - first, 1] += sound[first:] * right


def at(bar: int, beat: float = 0.0) -> int:
    return bar * BAR + round(beat * BEAT)


def room(track: np.ndarray, strength: float, space: tuple[float, ...]) -> np.ndarray:
    """Short, dark, tempo-related reflections with a little stereo crossfeed."""
    result = track.copy()
    for i, beats in enumerate(space):
        reflected = track if i % 2 else track[:, ::-1]
        reflection = np.roll(reflected, round(beats * BEAT), axis=0)
        reflection = 0.62 * reflection + 0.26 * np.roll(reflection, 6, axis=0) + 0.12 * np.roll(reflection, 13, axis=0)
        result += strength * 0.62 ** i * reflection
    return result


@lru_cache(maxsize=80)
def pad(note: int, length: int, voice: int) -> np.ndarray:
    t = samples(length)
    hz = frequency(note)
    phase = TAU * hz * t
    drift = np.sin(TAU * (0.18 + voice * 0.013) * t + voice)
    tone = np.sin(phase + 0.22 * drift)
    tone += 0.24 * np.sin(1.004 * phase + np.pi / 4 + 0.16 * drift)
    tone += 0.105 * np.sin(2.001 * phase - 0.35 * drift)
    tone += 0.034 * np.sin(3.008 * phase + 1.05)
    tone *= 0.87 + 0.13 * np.sin(TAU * (0.25 + 0.021 * voice) * t + 0.9)
    return fade(tone, 0.33, 0.71)


@lru_cache(maxsize=136)
def glass(note: int, tuning: int = 0, dark: bool = False) -> np.ndarray:
    t = samples(round((0.79 if dark else 1.05) * RATE))
    phase = TAU * frequency(note) * (1.0 + tuning * 0.0007) * t
    body = 0.76 * np.sin(phase) * np.exp(-3.7 * t)
    body += 0.19 * np.sin(2.008 * phase + 0.2) * np.exp(-6.9 * t)
    body += (0.038 if dark else 0.090) * np.sin(2.768 * phase + 0.35) * np.exp(-16.5 * t)
    body += 0.027 * np.sin(4.09 * phase) * np.exp(-25 * t)
    return fade(body, 0.009 if dark else 0.004, 0.082)


@lru_cache(maxsize=90)
def bass(note: int, length: int, edged: bool) -> np.ndarray:
    t = samples(length)
    phase = TAU * frequency(note) * t
    fundamental = np.sin(phase + 0.075 * np.sin(0.503 * phase))
    harmonics = 0.28 * np.sin(2 * phase) + 0.10 * np.sin(3 * phase) + 0.045 * np.sin(5 * phase)
    body = np.tanh((fundamental + (0.77 if edged else 0.50) * harmonics) * 1.30)
    body *= 0.67 + 0.33 * np.exp(-9 * t)
    return fade(body, 0.022 if edged else 0.017, 0.104)


@lru_cache(maxsize=18)
def band_noise(length: int, low: float, high: float, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    bins = np.fft.rfftfreq(length, 1 / RATE)
    raw = np.fft.rfft(rng.standard_normal(length))
    rise = 1.0 - np.exp(-np.power(bins / low, 4))
    fall = np.exp(-np.power(bins / high, 4))
    sound = np.fft.irfft(raw * rise * fall, n=length)
    return sound / max(0.001, np.max(np.abs(sound)))


@lru_cache(maxsize=12)
def drum(name: str, variation: int) -> np.ndarray:
    if name == "kick":
        t = samples(round(0.255 * RATE))
        phase = TAU * (48.5 * t + 3.2 * (1.0 - np.exp(-32 * t)))
        sound = np.sin(phase) * np.exp(-18 * t)
        sound += 0.09 * band_noise(len(t), 250, 1950, 7 + variation) * np.exp(-79 * t)
        return fade(sound, 0.003, 0.040)
    if name == "brush":
        t = samples(round(0.145 * RATE))
        noise = band_noise(len(t), 680, 4900, 31 + variation)
        sound = noise * (np.exp(-25 * t) + 0.37 * np.exp(-((t - 0.023) * 86) ** 2))
        sound += 0.065 * np.sin(TAU * 174 * t) * np.exp(-40 * t)
        return fade(sound, 0.005, 0.040)
    if name == "hat":
        t = samples(round(0.079 * RATE))
        noise = band_noise(len(t), 2850, 8150, 44 + variation)
        return fade(noise * np.exp(-44 * t), 0.003, 0.021)
    if name == "impact":
        t = samples(round(0.573 * RATE))
        thump = np.sin(TAU * (51 * t + 1.8 * (1.0 - np.exp(-28 * t)))) * np.exp(-8 * t)
        ring = 0.15 * np.sin(TAU * 153 * t) * np.exp(-11 * t)
        ring += 0.095 * np.sin(TAU * (346 + 17 * variation) * t) * np.exp(-13 * t)
        noise = 0.27 * band_noise(len(t), 165, 2300, 92 + variation) * np.exp(-10 * t)
        return fade(thump + ring + noise, 0.009, 0.092)
    raise ValueError(f"Unknown percussion type: {name}")


def ambience() -> np.ndarray:
    track = np.zeros((FRAMES, 2))
    for bar, chord in enumerate(CHORDS):
        # Let identical adjacent chords ring as a phrase.
        if bar == 0 or chord != CHORDS[bar - 1]:
            held_bars = 2 if bar + 1 < BARS and chord == CHORDS[bar + 1] else 1
            for i, note in enumerate(HARMONY[chord][1]):
                delay = round(i * 0.023 * BEAT)
                gain = 0.19 if i < 3 else 0.145
                pan = (-0.55, 0.44, -0.25, 0.32, 0.0)[i]
                place(track, at(bar) + delay, pad(note, held_bars * BAR + round(0.88 * RATE), i), gain, pan)
        for i, (beat, note) in enumerate(GLASS_MOTIF[bar]):
            pan = -0.45 if (bar + i) % 2 else 0.42
            place(track, at(bar, beat), glass(note, i - 1), 0.26 if i == 0 else 0.19, pan)
            if note in (74, 77, 81) and i == 0:
                place(track, at(bar, beat + 0.015), glass(note - 12, 1, True), 0.10, -pan * 0.7)
    return room(track, 0.18, (0.216, 0.36, 0.619, 0.88, 1.285))


def pulse() -> np.ndarray:
    track = np.zeros((FRAMES, 2))
    for bar, chord in enumerate(CHORDS):
        root = HARMONY[chord][0]
        kick_beats = (0, 1.5, 2.5) if bar % 2 == 0 else (0, 2, 3.5)
        for i, beat in enumerate(kick_beats):
            place(track, at(bar, beat), drum("kick", (bar + i) % 3), 0.74 if i == 0 else 0.48)
        bass_beats = ((0.05, 0.92, 0), (1.23, 0.51, 0), (2.12, 0.67, 12), (3.0, 0.63, 0))
        for i, (beat, length, interval) in enumerate(bass_beats):
            if bar % 4 == 3 and i == 3:
                interval = 0 if chord in ("Asus", "A7") else 7
            place(track, at(bar, beat), bass(root + interval, round(length * BEAT), False), 0.38 if i == 0 else 0.29)
        for i, beat in enumerate((1.0, 3.0)):
            place(track, at(bar, beat + 0.014), drum("brush", (bar + i) % 3), 0.71, 0.62 if i else -0.69)
        for i, beat in enumerate((0.53, 1.54, 2.53, 3.55)):
            place(track, at(bar, beat), drum("hat", (bar + i) % 3), 0.28 if i % 2 else 0.35,
                  (-0.71, 0.64, -0.40, 0.73)[i])
    return room(track, 0.052, (0.14, 0.274, 0.43))


def pressure() -> np.ndarray:
    track = np.zeros((FRAMES, 2))
    for bar, chord in enumerate(CHORDS):
        root, notes = HARMONY[chord]
        order = (1, 3, 2, 4, 3, 2) if bar % 2 == 0 else (2, 4, 1, 3, 2, 4)
        for i, beat in enumerate((0.26, 0.75, 1.75, 2.26, 2.75, 3.52)):
            note = notes[order[i]] + (12 if i in (0, 3) else 0)
            gain = (0.47, 0.27, 0.38, 0.40, 0.29, 0.27)[i]
            place(track, at(bar, beat), glass(note, (bar % 3) - 1, True), gain, -0.52 if i % 2 else 0.52)
        for i, beat in enumerate((0.88, 1.88, 2.88, 3.88)):
            place(track, at(bar, beat), drum("hat", (i + bar) % 3), 0.11, 0.5 if i % 2 else -0.45)
        for beat, length in ((1.65, 0.36), (3.26, 0.47)):
            place(track, at(bar, beat), bass(root + 12, round(length * BEAT), True), 0.29)
        if bar % 4 == 3:
            for i, beat in enumerate((3.0, 3.26, 3.77)):
                place(track, at(bar, beat), drum("brush", i), 0.14 + 0.07 * i, -0.54 + 0.54 * i)
    return room(track, 0.15, (0.374, 0.743, 1.12, 1.53))


def boss() -> np.ndarray:
    track = np.zeros((FRAMES, 2))
    for bar, chord in enumerate(CHORDS):
        root, notes = HARMONY[chord]
        accents = (0.0, 2.76) if bar % 2 == 0 else (0.78, 3.25)
        for i, beat in enumerate(accents):
            place(track, at(bar, beat), drum("impact", (bar + i) % 3),
                  0.62 if i == 0 and bar % 4 == 0 else 0.38, -0.22 if i else 0.20)
        held = pad(root + 12, BAR + round(0.53 * RATE), 4)
        place(track, at(bar, 0.13), held, 0.31, 0.15 if bar % 2 else -0.15)
        notes_to_play = ((0.26, notes[0]), (1.0, notes[2]), (2.26, notes[3]))
        if bar % 2:
            notes_to_play = ((1.74, notes[3]), (2.5, notes[1]), (3.24, notes[2]))
        for i, (beat, note) in enumerate(notes_to_play):
            place(track, at(bar, beat), glass(note, 1 - i, True), (0.38, 0.24, 0.34)[i], (0.28, -0.48, 0.45)[i])
        if bar in (3, 7, 11, 15):
            for i, beat in enumerate((2.5, 3.0, 3.5)):
                place(track, at(bar, beat), drum("impact", i), 0.18 + i * 0.075, (0.42, -0.32, 0.0)[i])
    return room(track, 0.12, (0.178, 0.53, 0.91, 1.375, 1.90))


def pcm(track: np.ndarray, peak: float, seed: int) -> np.ndarray:
    track -= track.mean(axis=0)
    track *= peak / np.max(np.abs(track))
    rng = np.random.default_rng(seed)
    dither = rng.random(track.shape) - rng.random(track.shape)
    return np.rint(track * 32767 + dither).astype("<i2")


def write(directory: Path) -> None:
    directory.mkdir(parents=True, exist_ok=True)
    for i, make in enumerate((ambience, pulse, pressure, boss)):
        name = make.__name__.title()
        data = pcm(make(), STEM_PEAKS[name], 3208 + i)
        with wave.open(str(directory / f"WarmerDamm_{name}.wav"), "wb") as stream:
            stream.setparams((2, 2, RATE, FRAMES, "NONE", "not compressed"))
            stream.writeframes(data.tobytes())


def db(level: float) -> float:
    return round(float(20 * np.log10(max(1e-8, level))), 2)


def check(directory: Path) -> dict:
    report = {"sample_rate": RATE, "bpm": BPM, "bars": BARS, "frames": FRAMES, "stems": {}}
    combined = np.zeros((FRAMES, 2))
    for name in STEM_PEAKS:
        path = directory / f"WarmerDamm_{name}.wav"
        with wave.open(str(path), "rb") as stream:
            assert stream.getparams()[:5] == (2, 2, RATE, FRAMES, "NONE"), path
            data = np.frombuffer(stream.readframes(FRAMES), dtype="<i2").reshape(-1, 2) / 32768
        combined += data
        jump = float(np.max(np.abs(data[0] - data[-1])))
        p99_jump = float(np.percentile(np.abs(np.diff(data, axis=0)), 99))
        bar_rms = [float(np.sqrt(np.mean(data[i * BAR:(i + 1) * BAR] ** 2))) for i in range(BARS)]
        side_mid = float(np.sqrt(np.mean(np.diff(data, axis=1) ** 2) / np.mean(np.sum(data, axis=1) ** 2)))
        assert jump < 0.009 and jump <= p99_jump, (name, jump, p99_jump)
        assert np.max(np.abs(np.mean(data, axis=0))) < 0.00005, name
        assert min(bar_rms) > 0.012, (name, bar_rms)
        assert 0.07 < side_mid < 0.8, (name, side_mid)
        report["stems"][name] = {
            "peak_dbfs": db(float(np.max(np.abs(data)))),
            "rms_dbfs": db(float(np.sqrt(np.mean(data ** 2)))),
            "per_bar_rms_dbfs": [db(level) for level in bar_rms],
            "side_mid_ratio": round(side_mid, 3),
            "loop_seam_jump": round(jump, 6),
            "diff_p99": round(p99_jump, 6),
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        }
    combined_peak = float(np.max(np.abs(combined)))
    assert combined_peak < 10 ** (-4 / 20), combined_peak
    report["unity_sum_peak_dbfs"] = db(combined_peak)
    report["unity_sum_rms_dbfs"] = db(float(np.sqrt(np.mean(combined ** 2))))
    report["duration_seconds"] = FRAMES / RATE
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=OUTPUT)
    parser.add_argument("--check", action="store_true", help="Verify existing stems without overwriting them.")
    args = parser.parse_args()
    if not args.check:
        write(args.output_dir)
    print(json.dumps(check(args.output_dir), indent=2))


if __name__ == "__main__":
    main()
