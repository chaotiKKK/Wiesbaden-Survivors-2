"""Render the optional WS2 dance-mode loop.

128 BPM, 16 bars, 24 kHz stereo. The loop is intentionally simple to keep the
asset small and the seam clean: four-on-the-floor kick, clap, offbeat hats,
a rolling bass, chord stabs and a short lead motif.
"""
from __future__ import annotations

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
OUTPUT = Path(__file__).resolve().parents[2] / "Content" / "Data" / "Music" / "WS2_DanceMode.wav"


def hz(note: int) -> float:
    return 440.0 * 2 ** ((note - 69) / 12)


def envelope(length: int, attack: float, decay: float) -> np.ndarray:
    t = np.arange(length, dtype=np.float64) / RATE
    a = np.clip(t / max(attack, 1e-4), 0.0, 1.0)
    d = np.exp(-t / max(decay, 1e-4))
    return a * d


def kick() -> np.ndarray:
    length = int(0.22 * RATE)
    t = np.arange(length) / RATE
    sweep = 46.0 + 95.0 * np.exp(-t * 28.0)
    phase = TAU * np.cumsum(sweep) / RATE
    body = np.sin(phase) * np.exp(-t * 13.0)
    click = np.random.default_rng(7).normal(0.0, 0.22, length) * np.exp(-t * 90.0)
    return np.tanh((body + click) * 1.35)


def clap() -> np.ndarray:
    length = int(0.16 * RATE)
    t = np.arange(length) / RATE
    noise = np.random.default_rng(11).normal(0.0, 1.0, length)
    # Three short bursts read as a hand clap rather than a snare.
    env = np.zeros(length)
    for offset in (0.0, 0.012, 0.026):
        start = int(offset * RATE)
        env[start:] += np.exp(-(t[:length - start]) * 42.0)
    return noise * env * 0.34


def hat(open_hat: bool = False) -> np.ndarray:
    length = int((0.11 if open_hat else 0.045) * RATE)
    t = np.arange(length) / RATE
    noise = np.random.default_rng(17).normal(0.0, 1.0, length)
    # Cheap high-pass: difference of neighbouring noise samples.
    bright = np.diff(noise, prepend=noise[0])
    return bright * np.exp(-t * (28.0 if open_hat else 75.0)) * 0.18


def bass(note: int, length: int) -> np.ndarray:
    t = np.arange(length) / RATE
    f = hz(note)
    tone = np.sin(TAU * f * t) + 0.32 * np.sin(TAU * 2 * f * t) + 0.14 * np.sin(TAU * 3 * f * t)
    return tone * envelope(length, 0.006, 0.16) * 0.30


def chord(notes: tuple[int, ...], length: int) -> np.ndarray:
    t = np.arange(length) / RATE
    tone = np.zeros(length)
    for index, note in enumerate(notes):
        f = hz(note)
        detune = 1.0 + (index - len(notes) * 0.5) * 0.0018
        tone += np.sin(TAU * f * detune * t) + 0.22 * np.sin(TAU * 2 * f * detune * t)
    return tone * envelope(length, 0.008, 0.22) * 0.12


def lead(note: int, length: int) -> np.ndarray:
    t = np.arange(length) / RATE
    f = hz(note)
    tone = np.sign(np.sin(TAU * f * t)) * 0.5 + np.sin(TAU * f * t) * 0.5
    return tone * envelope(length, 0.004, 0.13) * 0.10


def place(track: np.ndarray, frame: int, sound: np.ndarray, gain: float, pan: float = 0.0) -> None:
    position = frame % FRAMES
    first = min(len(sound), FRAMES - position)
    angle = (pan + 1.0) * np.pi / 4
    left, right = gain * np.cos(angle), gain * np.sin(angle)
    track[position:position + first, 0] += sound[:first] * left
    track[position:position + first, 1] += sound[:first] * right
    track[:len(sound) - first, 0] += sound[first:] * left
    track[:len(sound) - first, 1] += sound[first:] * right


def main() -> None:
    track = np.zeros((FRAMES, 2), dtype=np.float64)
    roots = (38, 38, 34, 34, 43, 43, 33, 33, 38, 41, 34, 43, 38, 36, 34, 33)
    chords = (
        (50, 53, 57, 60), (50, 53, 57, 60), (46, 53, 57, 60), (46, 53, 57, 60),
        (50, 55, 58, 62), (50, 55, 58, 62), (45, 52, 55, 58), (45, 52, 55, 58),
        (50, 53, 57, 60), (48, 53, 57, 60), (46, 53, 57, 60), (50, 55, 58, 62),
        (50, 53, 57, 60), (48, 52, 55, 60), (46, 53, 57, 60), (45, 52, 55, 58),
    )
    motif = (74, 69, 72, 76, 74, 77, 72, 69, 74, 81, 77, 72, 74, 79, 76, 70)

    kick_sound = kick()
    clap_sound = clap()
    hat_sound = hat(False)
    open_hat_sound = hat(True)
    for bar in range(BARS):
        bar_frame = bar * BAR
        for beat in range(4):
            place(track, bar_frame + beat * BEAT, kick_sound, 0.92)
            if beat in (1, 3):
                place(track, bar_frame + beat * BEAT, clap_sound, 0.55, 0.08)
            place(track, bar_frame + beat * BEAT + BEAT // 2, open_hat_sound, 0.42, -0.18)
            for eighth in range(2):
                place(track, bar_frame + beat * BEAT + eighth * (BEAT // 2), hat_sound, 0.22, 0.22)
        # Rolling eighth-note bass with a short offbeat lift.
        for step in range(8):
            note = roots[bar] + (12 if step in (3, 7) else 0)
            place(track, bar_frame + step * (BEAT // 2), bass(note, int(0.20 * RATE)), 0.90, -0.05)
        # Chord stabs on the offbeats.
        for step in (1, 3, 5, 7):
            place(track, bar_frame + step * (BEAT // 2), chord(chords[bar], int(0.18 * RATE)), 0.72, 0.12)
        # Lead motif in the second half, with a simple echo.
        if bar >= 8:
            note = motif[bar - 8]
            place(track, bar_frame + BEAT // 2, lead(note, int(0.24 * RATE)), 0.75, 0.28)
            place(track, bar_frame + BEAT + BEAT // 2, lead(note + 7, int(0.20 * RATE)), 0.48, -0.26)

    # Soft limiter and seam fade.
    track = np.tanh(track * 1.25)
    fade = int(0.006 * RATE)
    ramp = np.linspace(0.0, 1.0, fade)[:, None]
    track[:fade] *= ramp
    track[-fade:] *= ramp[::-1]
    peak = np.max(np.abs(track))
    if peak > 0:
        track *= 0.92 / peak
    pcm = np.clip(track * 32767.0, -32768, 32767).astype(np.int16)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUTPUT), "wb") as out:
        out.setnchannels(2)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(pcm.tobytes())
    print(f"wrote {OUTPUT} frames={FRAMES} seconds={FRAMES / RATE:.3f} peak={peak:.3f}")


if __name__ == "__main__":
    main()
