"""Original drum synthesis for kit 17. Pure stdlib, no external assets.

drum17(rate, kit, lane) renders one voice and returns a list of floats in
[-1, 1]. kit 0: driving warehouse techno, 1: deep rounded 808, 2: snappy
house 909, 3: UK garage. lane 0: kick, lane 1: percussion. Each transient
enters through a sub-millisecond ramp so the voices cut hard without clicks.
"""
from math import sin, exp, pi, tanh
from random import Random

tau = 2*pi

_DUR = ((.28,.13),(.62,.30),(.34,.20),(.22,.16))

def _voice(rate, kit, lane):
    rng = Random(1700+kit*9+lane)
    phase = low = prev = 0.0
    duration = _DUR[kit][lane]
    for i in range(int(rate*duration)):
        t = i/rate
        n = rng.uniform(-1,1)
        low += .22*(n-low)
        prev += .07*(low-prev)
        bright = n-low
        band = low-prev
        if lane == 0:
            if kit == 0:
                # Warehouse: hard-driving knock with mid grit.
                phase += tau*(52+175*exp(-t*88)+640*exp(-t*560))/rate
                v = tanh(2.4*sin(phase)+.20*sin(2*phase)*exp(-t*26))*exp(-t*10.5)
                v += .30*low*exp(-t*760)
            elif kit == 1:
                # 808: slow rounded drop, long clean tail.
                phase += tau*(45+118*exp(-t*36))/rate
                v = (.74+.26*exp(-t*9))*sin(phase)*exp(-t*2.7)
                v += .09*sin(2*phase)*exp(-t*30)
            elif kit == 2:
                # 909: tight punch with a bright beater click.
                phase += tau*(55+255*exp(-t*72)+820*exp(-t*640))/rate
                v = tanh(2.1*sin(phase)+.16*sin(2*phase)*exp(-t*38))*exp(-t*8.4)
                v += .40*band*exp(-t*2100)+.16*sin(tau*2800*t)*exp(-t*520)
            else:
                # Garage: short snapped kick for shuffled patterns.
                phase += tau*(60+235*exp(-t*115)+850*exp(-t*760))/rate
                v = tanh(2.5*sin(phase)+.22*sin(2*phase)*exp(-t*58))*exp(-t*12)
                v += .26*low*exp(-t*1150)
            attack = (.0006,.0025,.0005,.0004)[kit]
        else:
            if kit == 0:
                # Industrial clank: inharmonic metal over a low knock.
                metal = sum(sin(tau*f*t+1.7*sin(tau*f*.71*t)) for f in (1780,2570,3940))/3
                v = tanh(1.7*(.55*metal+.52*bright))*exp(-t*34)
                v += .26*sin(tau*172*t)*exp(-t*130)
            elif kit == 1:
                # 808 clap: dark band noise, rounded bursts, slow tail.
                burst = sum(exp(-(t-on)*160) for on in (0,.012,.024) if t>=on)
                v = tanh(2.7*band*(.62*burst+.55*exp(-t*9.5)))
            elif kit == 2:
                # 909 clap: bright fast bursts with a glassy tail.
                burst = sum(exp(-(t-on)*380) for on in (0,.008,.016,.024) if t>=on)
                v = tanh(2.4*bright*(.64*burst+.48*exp(-t*16)))
                v += .09*sin(tau*2730*t)*exp(-t*42)
            else:
                # Garage snare: pitched body plus a dry two-step crack.
                body = .64*sin(tau*187*t+.8*(1-exp(-t*130)))*exp(-t*27)
                crack = .62*bright*exp(-t*30)+.30*bright*exp(-t*300)
                v = tanh(1.9*(body+crack))
            attack = (.0004,.0008,.0003,.0004)[kit]
        v *= min(1,t/attack)*min(1,(duration-t)/.016)
        yield .98*max(-1,min(1,v))

def drum17(rate, kit, lane):
    """Render one drum voice to a list of floats. kit 0..3, lane 0..1."""
    if not 0 <= kit <= 3:
        raise ValueError('kit must be 0..3')
    if lane not in (0,1):
        raise ValueError('lane must be 0 or 1')
    return list(_voice(rate, kit, lane))
