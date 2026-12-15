"""drums15 -- original punchy kicks and metallic hats/shakers, pure stdlib.

Drop-in companion to studio_bank.py: same RATE, same mono int16 list format,
comparable peak targets and durations.

    drum15(lane, variant) -> list[int]
        lane 0 = bass drum, lane 1 = hat / shaker / ride
        variant 0..3

Kicks: 0 house punch, 1 techno rumble, 2 trance snap, 3 garage sub
Perc:  0 closed hat, 1 open hat, 2 shaker, 3 ride ping

No samples, no dependencies. Seeded noise makes every render deterministic.
All voices use phase-continuous sweeps, soft saturation, faded attack/release
and a gentle DC blocker, so transients stay natural and clicks/DC stay out.
"""

from math import exp, pi, sin, tanh
from random import Random

RATE = 32728          # matches studio_bank.RATE
TAU = 2 * pi
TARGET = (30000, 26800)            # peak targets, in range of studio_bank
KICK_DUR = (.50, .62, .40, .70)    # house, techno, trance, garage
PERC_DUR = (.18, .34, .26, .30)    # closed, open, shaker, ride


def _dc_block(samples, r=.997):
    """One-pole DC blocker (~16 Hz corner): kills offset, keeps sub weight."""
    out = []
    px = py = 0.
    for x in samples:
        y = x - px + r * py
        px, py = x, y
        out.append(y)
    return out


def _env(t, dur, attack, release):
    return min(1., t / attack) * min(1., (dur - t) / release)


def _kick(variant):
    dur = KICK_DUR[variant]
    rng = Random(15150 + 101 * variant)
    # f0, sweep amp/rate, snap amp/rate, drive, body decay, skin amp/decay,
    # click amp/decay, tick freq/amp/decay
    p = (
        (50, 165, 62, 480, 430, 1.70, 8.6, .18, 30, .50, 380, 1620, .20, 520),
        (44, 120, 48, 380, 380, 2.40, 6.4, .22, 24, .34, 300, 1150, .10, 420),
        (55, 200, 95, 620, 520, 1.35, 11.5, .12, 45, .42, 600, 2100, .16, 700),
        (41, 95, 38, 300, 330, 1.50, 5.6, .15, 22, .16, 260, 0, 0., 1),
    )[variant]
    (f0, sw, sr, snap, snapr, drive, decay,
     skin_a, skin_d, click_a, click_d, tick_f, tick_a, tick_d) = p
    attack = (.0004, .00045, .0003, .0005)[variant]
    phase = lp = slap_lo = slap_hi = rumble = 0.
    out = []
    for i in range(round(RATE * dur)):
        t = i / RATE
        n = rng.uniform(-1., 1.)
        lp += .45 * (n - lp)          # ~3.3 kHz lowpass
        click = n - lp                # band-limited beater, no raw fizz
        phase += TAU * (f0 + sw * exp(-sr * t) + snap * exp(-snapr * t)) / RATE
        skin = skin_a * sin(2 * phase + .3) * exp(-skin_d * t)
        body = tanh(drive * (sin(phase) + skin))
        v = body * exp(-decay * t)
        v += click_a * click * exp(-click_d * t)
        if tick_a:
            v += tick_a * sin(TAU * tick_f * t) * exp(-tick_d * t)
        if variant == 1:              # techno: low rumble tail under the sub
            rumble += .05 * (n - rumble)
            v += .11 * rumble * exp(-6.5 * t)
        if variant == 3:              # garage: soft mid slap + rounded thump
            slap_hi += .18 * (n - slap_hi)
            slap_lo += .03 * (slap_hi - slap_lo)
            v += .55 * (slap_hi - slap_lo) * exp(-95 * t)
            v += .22 * sin(TAU * 240 * t) * exp(-42 * t)
        out.append(tanh(1.06 * v) * _env(t, dur, attack, .030))
    return out


def _perc(variant):
    dur = PERC_DUR[variant]
    rng = Random(15250 + 101 * variant)
    attack = (.0002, .0003, .0005, .0003)[variant]
    release = (.012, .025, .020, .030)[variant]
    lp = lp2 = 0.
    out = []
    for i in range(round(RATE * dur)):
        t = i / RATE
        n = rng.uniform(-1., 1.)
        if variant == 0:              # closed hat: tight metallic comb + air
            lp += .30 * (n - lp)
            metal = sum(sin(TAU * f * t + 1.9 * sin(TAU * .61 * f * t))
                        for f in (2930, 3760, 4610, 5890, 6940, 8310)) / 6
            v = (1.05 * (n - lp) + .70 * metal) * (.62 * exp(-85 * t) + .50 * exp(-260 * t))
        elif variant == 1:            # open hat: partials ring out at own rates
            lp += .32 * (n - lp)
            metal = sum(sin(TAU * f * 1.02 * t + 1.7 * sin(TAU * .57 * f * t))
                        * exp(-t * (11 + 4.5 * h))
                        for h, f in enumerate((2930, 3760, 4610, 5890, 6940, 8310))) / 6
            v = (.90 * (n - lp) + .85 * metal) * (.50 * exp(-95 * t) + .62 * exp(-13.5 * t))
        elif variant == 2:            # shaker: two sand strokes, forward/back
            lp += .28 * (n - lp)
            lp2 += .62 * ((n - lp) - lp2)
            strokes = 0.
            for t0, amp, att, dec in ((0., 1., .0016, .030), (.052, .62, .0022, .042)):
                if t >= t0:
                    strokes += amp * min(1., (t - t0) / att) * exp(-(t - t0) / dec)
            v = 2.4 * lp2 * strokes
        else:                         # ride ping: inharmonic bell + stick tick
            lp += .40 * (n - lp)
            bell = sum(amp * sin(TAU * 540 * r * t + .4 * sin(TAU * 270 * r * t))
                       * exp(-d * t)
                       for r, amp, d in ((1., 1., 9), (1.483, .62, 13), (2.112, .45, 17),
                                         (2.764, .30, 22), (3.941, .20, 28), (5.123, .12, 34))) / 2.5
            v = .9 * bell + .5 * (n - lp) * exp(-340 * t)
            v += .18 * sin(TAU * 3350 * t) * exp(-430 * t)
        out.append(tanh(1.08 * v) * _env(t, dur, attack, release))
    return out


def drum15(lane, variant):
    """Render one voice as mono int16 PCM at RATE, peak-normalized like studio_bank."""
    if lane not in (0, 1) or variant not in (0, 1, 2, 3):
        raise ValueError("lane must be 0 (kick) or 1 (perc), variant 0..3")
    raw = _dc_block(_kick(variant) if lane == 0 else _perc(variant))
    peak = max(map(abs, raw)) or 1.
    return [round(v * TARGET[lane] / peak) for v in raw]


def write_drums15(out):
    """Emit C arrays in the same shape as studio_bank.write_studio_bank."""
    for lane in range(2):
        for variant in range(8):
            if variant<4:
                data = drum15(lane, variant)
            else:
                from drum17 import drum17
                raw = drum17(32728,variant-4,lane)
                peak = max(map(abs,raw)) or 1
                data = [round(v * TARGET[lane] / peak) for v in raw]
            out.write(f'static const int16_t drum15_{lane}{variant}[]={{\n')
            for i in range(0, len(data), 32):
                out.write(','.join(map(str, data[i:i + 32])) + ',\n')
            out.write('};\n')
    out.write('static const Sample drum15Bank[2][8]={\n')
    for lane in range(2):
        row = []
        for variant in range(8):
            name = f'drum15_{lane}{variant}'
            row.append(f'{{{name},sizeof({name})/2,SR,1,0,0,0,{{0}},0}}')
        out.write('{' + ','.join(row) + '},\n')
    out.write('};\n')
