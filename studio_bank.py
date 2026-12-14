"""Build Dub Pocket's four original studio palettes from oscillators and seeded noise."""

from math import exp, pi, sin, tanh
from random import Random


RATE = 32728
TAU = 2 * pi
DURATIONS = (
    (.46, .25, .80, 1.42),   # House
    (.37, .20, .91, .97),   # Garage
    (.61, .42, 1.20, 2.85), # Vapor
    (.70, .52, 1.78, 3.72), # Slush
)


def partials(phase, weights):
    return sum(gain * sin((i + 1) * phase) for i, gain in enumerate(weights))


def instrument(bank, lane):
    duration = DURATIONS[bank][lane]
    rng = Random(97531 + 401 * bank + lane)
    phase = slow_noise = previous = shell = 0.
    samples = []
    for i in range(round(RATE * duration)):
        t = i / RATE
        noise = rng.uniform(-1., 1.)
        slow_noise += .16 * (noise - slow_noise)
        high = noise - previous
        previous = noise
        if lane == 0:
            # Independent transient, pitched skin, and sub with a controlled end.
            freq = (48, 54, 46, 42)[bank]
            sweep = (147, 183, 105, 76)[bank] * exp(-t * (57, 78, 48, 32)[bank])
            phase += TAU * (freq + sweep + 440 * exp(-420*t)) / RATE
            bright = (.90, .65, .32, .18)[bank] * high * exp(-t*430)
            skin = .22 * sin(phase*2+.28) * exp(-t*36)
            body = tanh((1.6, 1.85, 1.35, 1.28)[bank] * (sin(phase)+skin))
            left = body * exp(-t*(8.2, 11.3, 6.8, 6.1)[bank]) + bright
            right = left
        elif lane == 1:
            shell += .055 * (slow_noise - shell)
            mid = slow_noise - shell
            if bank == 0:
                bursts = sum(exp(-(t-hit)*190) for hit in (0, .011, .023) if t >= hit)
                left = mid * (4.4*bursts + 2.2*exp(-t*22))
            elif bank == 1:
                left = (.58*sin(TAU*402*t + .6*sin(TAU*213*t)) + .38*sin(TAU*718*t))*exp(-42*t)
                left += 1.35*mid*exp(-21*t) + .18*high*exp(-145*t)
            elif bank == 2:
                left = .58*sin(TAU*185*t + 2.8*(1-exp(-55*t)))*exp(-18*t)
                gate = min(1., max(0., (.225-t)/.057))
                left += 2.8*mid*exp(-t*8)*gate + .17*high*exp(-t*52)
            else:
                strikes = sum(exp(-(t-hit)*46)*amp for hit,amp in ((0,1),(.073,.45),(.146,.20)) if t>=hit)
                left = strikes*(sin(TAU*1243*t+1.5*sin(TAU*2117*t))*.35 + 1.7*mid)
            right = left
        elif lane == 2:
            a = TAU * 65.40639 * t
            if bank == 0:
                left = sin(a) + .42*sin(2*a)*exp(-7*t) + .21*sin(4*a)*exp(-15*t)
                left = tanh(1.25*left)*exp(-3.8*t)
            elif bank == 1:
                sub = .64*sin(a)
                reed = sum(sin(a*(2*h+1)) * sin(.24 + TAU*1.45*t*(h+1)) / (2*h+1) for h in range(1,7))
                left = (sub+.94*reed)*exp(-2.6*t)
            elif bank == 2:
                left = (.86*sin(a+.31*sin(.4*TAU*t))+.27*sin(2*a)*exp(-3*t)+.2*sin(4*a+sin(a))*exp(-13*t))*exp(-2.9*t)
            else:
                left = (.82*sin(a) + .21*sin(a*2.005) + .11*sin(a*2.997))*exp(-1.7*t)
            right = left
        else:
            # A pitched C4 root. The live engine supplies the chord intervals.
            a = TAU * 261.625565 * t
            pair = []
            for side in (-1, 1):
                if bank == 0:
                    note = .7*sin(a) + .29*sin(2*a) + .21*sin(3*a+side*.12) + .12*sin(4*a)
                    key = .15*sin(a*6.01)*exp(-t*26)
                    v = (note + key)*exp(-t*3.7)
                elif bank == 1:
                    transient = (2.65*exp(-8*t)+.12)*sin(2*a+side*.09)
                    v = (.76*sin(a+transient) + .22*sin(3.002*a+side*.15)*exp(-2.5*t))*exp(-3.5*t)
                elif bank == 2:
                    drift = .12*sin(TAU*.69*t+side*.65) + .024*sin(TAU*5.4*t+side*.2)
                    tine = a*(1+side*.0009)+drift
                    v = (.68*sin(tine + 1.4*exp(-7*t)*sin(2*tine)) + .26*sin(2*tine+.15))*exp(-1.35*t)
                else:
                    drift = .23*sin(TAU*.54*t+side*.42) + .08*sin(TAU*2.7*t+side*.31)
                    reed = a*(1+side*.00185)+drift
                    v = (.60*sin(a) + .45*partials(reed, (1,.37,.23,.10,.04)))*exp(-t*.80)
                pair.append(v)
            left,right = pair
        attack = ((.00045,.0005,.007,.009),(.0004,.0006,.012,.004),
                  (.001,.001,.012,.025),(.003,.004,.055,.165))[bank][lane]
        envelope = min(1.,t/attack)*min(1.,(duration-t)/(.028 if lane<2 else .075))
        for v in ((left,right) if lane==3 else (left,)):
            samples.append(tanh(v*1.12)*envelope)
    peak = max(map(abs,samples)) or 1.
    target = (29200,26100,27500,23800)[lane]
    return [round(v*target/peak) for v in samples]


def write_studio_bank(out):
    for bank in range(4):
        for lane in range(4):
            data = instrument(bank, lane)
            out.write(f'static const int16_t studio{bank}{lane}[]={{\n')
            for i in range(0,len(data),32):
                out.write(','.join(map(str,data[i:i+32]))+',\n')
            out.write('};\n')
    out.write('static const Sample studioBank[4][4]={\n')
    for bank in range(4):
        row=[]
        for lane in range(4):
            name=f'studio{bank}{lane}'
            channels=2 if lane==3 else 1
            row.append(f'{{{name},sizeof({name})/(2*{channels}),SR,{channels},0,0,0}}')
        out.write('{'+','.join(row)+'},\n')
    out.write('};\n')
