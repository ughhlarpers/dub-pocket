"""Original mono electric piano and analog bass for mid-80s Chicago house.

    chicago(rate, lane) -> normalized mono float list in [-1, 1]

Lane 2: rounded analog bass, rooted at MIDI 36, 1.15 seconds.
Lane 3: warm tine electric piano, rooted at MIDI 60, 3.2 seconds.

Pure standard library; deterministic offline synthesis, no samples or I/O.
"""

from math import exp, pi, sin, tanh

_TAU = 2 * pi
_DURATION = {2: 1.15, 3: 3.2}
_PEAK = .96


def _bass(rate):
    duration = _DURATION[2]
    count = round(rate * duration)
    frequency = 440.0 * 2.0 ** ((36 - 69) / 12)
    phase = phase2 = 0.0
    out = []
    for i in range(count):
        t = i / rate
        phase += _TAU * frequency / rate
        phase2 += _TAU * (frequency * 1.003) / rate

        # Soft twin-oscillator body, with a restrained second harmonic.
        body = .77 * sin(phase) + .18 * sin(phase2) + .09 * sin(2 * phase + .12)
        transient = .035 * sin(_TAU * 118 * t) * exp(-t * 24)
        envelope = (1 - exp(-t * 115)) * exp(-t * .48)
        envelope *= min(1.0, (duration - t) / .075)
        out.append(tanh(1.22 * (body * envelope + transient * envelope)))
    return out


def _keys(rate):
    duration = _DURATION[3]
    count = round(rate * duration)
    frequency = 440.0 * 2.0 ** ((60 - 69) / 12)
    phase = 0.0
    out = []
    for i in range(count):
        t = i / rate
        phase += _TAU * frequency / rate

        # Tine partials soften over time; upper partials add velocity-like attack detail.
        fundamental = sin(phase) * exp(-t * .34)
        second = .34 * sin(2.006 * phase + .08) * exp(-t * 1.25)
        third = .105 * sin(3.014 * phase + .21) * exp(-t * 2.8)
        fourth = .026 * sin(4.025 * phase + .35) * exp(-t * 5.4)
        hammer = .035 * sin(_TAU * 1260 * t) * exp(-t * 42)
        tremolo = 1.0 + .012 * sin(_TAU * 4.7 * t)

        attack = 1 - exp(-t * 180)
        release = min(1.0, (duration - t) / .48)
        tone = (fundamental + second + third + fourth) * tremolo
        out.append(tanh(1.12 * (tone + hammer) * attack * release))
    return out


def chicago(rate, lane):
    """Render lane 2 (MIDI 36 bass) or lane 3 (MIDI 60 electric piano)."""
    if lane not in (2, 3):
        raise ValueError("lane must be 2 (bass) or 3 (keys)")
    if rate <= 0:
        raise ValueError("rate must be positive")

    samples = _bass(rate) if lane == 2 else _keys(rate)
    peak = max(map(abs, samples), default=0.0)
    if peak == 0.0:
        return samples
    scale = _PEAK / peak
    return [max(-1.0, min(1.0, sample * scale)) for sample in samples]
