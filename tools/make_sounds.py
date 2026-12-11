#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Generate Keychain Camera's shutter sound: a 2000s pocket digital camera.

Two short focus beeps, then the fake shutter every compact camera played: a sharp click and
a softer clack. Everything is synthesised here (fixed seed), so running the script again
reproduces assets/sounds/shutter.wav exactly.

Usage: python3 tools/make_sounds.py assets/sounds
"""

import math
import random
import struct
import sys
import wave
from pathlib import Path

RATE = 22050
VOLUME = 0.7


def silence(seconds: float) -> list[float]:
    return [0.0] * int(RATE * seconds)


def beep(seconds: float, hz: float) -> list[float]:
    """A soft-edged square-ish tone, like a tiny piezo speaker."""
    count = int(RATE * seconds)
    fade = int(RATE * 0.004)
    out = []
    for i in range(count):
        tone = math.sin(2 * math.pi * hz * i / RATE)
        tone = math.copysign(abs(tone) ** 0.4, tone) * 0.35  # rounder than a pure square
        edge = min(1.0, i / fade, (count - 1 - i) / fade)
        out.append(tone * edge)
    return out


def click(seconds: float, decay: float, thump_hz: float, rng: random.Random) -> list[float]:
    """A burst of filtered noise over a low thump, both dying away quickly."""
    out = []
    smooth = 0.0
    for i in range(int(RATE * seconds)):
        t = i / RATE
        smooth += 0.55 * (rng.uniform(-1.0, 1.0) - smooth)  # take the hiss off the noise
        thump = 0.5 * math.sin(2 * math.pi * thump_hz * t)
        out.append((smooth + thump) * math.exp(-t / decay))
    return out


def shutter() -> list[float]:
    rng = random.Random(2000)
    return (
        beep(0.045, 2700)
        + silence(0.035)
        + beep(0.045, 2700)
        + silence(0.06)
        + click(0.03, 0.004, 900, rng)  # click: the shutter opens
        + silence(0.05)
        + click(0.08, 0.012, 320, rng)  # clack: and closes
        + silence(0.05)
    )


def write_wav(path: Path, samples: list[float]) -> None:
    peak = max(abs(s) for s in samples)
    frames = b"".join(struct.pack("<h", round(32767 * VOLUME * s / peak)) for s in samples)
    with wave.open(str(path), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(frames)


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    write_wav(folder / "shutter.wav", shutter())


if __name__ == "__main__":
    main()
