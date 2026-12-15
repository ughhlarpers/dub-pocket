"""Generate the original Dub Pocket voices. No external recordings or packages."""
from math import sin, exp, pi, tanh
from random import Random
from pathlib import Path
from tempfile import NamedTemporaryFile
from studio_bank import write_studio_bank
from drums15 import write_drums15

rate = 32728
tau = 2*pi
def voice(kit, lane):
    rng = Random(72+kit)
    phase = 0.0
    low = last = 0.0
    duration = [[.49,.19,.55,.72],[.38,.24,.41,.43],[.53,.28,.63,1.05]][kit][lane]
    for i in range(int(rate*duration)):
        t = i/rate
        if lane == 0:
            phase += tau/rate*([48,53,46][kit]+[87,138,63][kit]*exp(-t*44))
            v = tanh((1.3+kit%2)*sin(phase))*exp(-t*[9,12,8][kit])
            v += .15*rng.uniform(-1,1)*exp(-t*700)
        elif lane == 1:
            n = rng.uniform(-1,1)
            v = (n-last)*.34*exp(-t*[43,65,33][kit])
            f = [410,756,290][kit]
            v += .38*sin(tau*f*t+3*sin(tau*f*1.43*t)*exp(-t*47))*exp(-t*32)
            last=n
        elif lane == 2:
            a=tau*65.40639*t
            v=(.79*sin(a)+.17*sin(2*a)+.16*sin(3*a+kit%2*sin(4*a)))*exp(-t*[5,8,4][kit])
        else:
            a=tau*261.62557*t
            if kit == 1: v=sin(a+2.6*exp(-t*9)*sin(a*2))
            else: v=sum(sin(a*h)*exp(-t*h*2.4)/h for h in range(1,9))*.65+.17*sin(a*1.006)
            v *= exp(-t*[5,8,2.8][kit])
        attack = [.002,.001,.005,[.009,.004,.055][kit]][lane]
        v *= min(1,t/attack)*min(1,(duration-t)/.017)
        yield int(28000*max(-1,min(1,v)))

def club_voice(kit, lane):
    """Render three original layered kits. All oscillators run at build time."""
    k = kit - 3
    duration = ((.43,.24,.57,.86),(.35,.29,.48,.66),(.58,.13,.69,1.06))[k][lane]
    rng = Random(5100+kit*16+lane)
    phase = low = prev = 0
    for i in range(int(rate*duration)):
        t = i/rate
        n = rng.uniform(-1,1)
        low += .23*(n-low)
        bright = n-low
        if lane == 0:
            hz = (48,55,43)[k] + (150,190,112)[k]*exp(-t*48) + 520*exp(-t*380)
            phase += tau*hz/rate
            body = sin(phase) + (.20,.32,.14)[k]*sin(2*phase)*exp(-t*16)
            body *= exp(-t*(10,15,8)[k])
            hit = .36*bright*exp(-t*340) + .28*sin(tau*1300*t)*exp(-t*520)
            v = tanh((1.7,2.2,1.5)[k]*body + hit)
        elif lane == 1:
            if k==0:
                # Snare shell and a short wire burst.
                v=.70*sin(tau*186*t+.9*(1-exp(-t*95)))*exp(-t*23)+.69*bright*exp(-t*18)
            elif k==1:
                burst=sum(exp(-(t-on)*220) for on in (0,.009,.019) if t>=on)
                mid=low-prev
                v=3.1*mid*(.72*burst+.49*exp(-t*17))
            else:
                metal=sum(sin(tau*f*t+1.7*sin(tau*f*.71*t)) for f in (2210,3463,4781))/3
                v=(.49*metal+.67*bright)*exp(-t*39)
            prev+=.06*(low-prev)
        elif lane == 2:
            a=tau*65.40639*t
            body=sin(a)+(.33,.53,.20)[k]*sin(2*a+1.3*exp(-t*14)*sin(a))
            v=tanh(1.2*body)*exp(-t*(5.3,7,3.8)[k])
        else:
            a=tau*261.62557*t
            if k==0: v=.68*sin(a)+.26*sin(a*1.003)+.24*sin(2*a)*exp(-t*8)
            elif k==1: v=.80*sin(a+2.3*sin(3*a)*exp(-t*13))+.12*sin(2*a)
            else: v=.44*sin(a*.996)+.42*sin(a*1.004)+.21*sin(2*a)*exp(-t*4)
            v*=exp(-t*(4.8,6.2,2.7)[k])
        attack=(.00045,.00065,.004,(.005,.003,.036)[k])[lane]
        v*=min(1,t/attack)*min(1,(duration-t)/.018)
        yield round(28000*max(-1,min(1,v)))

def bass_patch(index):
    duration=(.61,.87,.56,.92,.92)[index]
    for i in range(int(duration*rate)):
        t=i/rate
        a=tau*65.40639*t
        if index==0:
            # Sweeping formant over a stable fundamental.
            center=2+8*exp(-t*12)
            v=.63*sin(a)+sum(.33*exp(-((h-center)/2.3)**2)*sin(a*h)/h**.45 for h in range(2,16))
        elif index==1:
            v=.59*sin(a)+sum(.20*(sin(h*a*.994)+sin(h*a*1.006))/h for h in (2,3,4,5,6))
        elif index>=3:
            # Band-limited oscillators leave room for high scale degrees and resonance.
            harmonics=range(1,33,1 if index==3 else 2)
            v=.70*sum(sin(h*a)/h for h in harmonics)
        else:
            v=.72*sin(a+2.25*exp(-t*12)*sin(2*a))+.20*sin(2*a)*exp(-t*7)
        env=min(1,t/.003)*exp(-t*(5,3,6,3.1,3.1)[index])*min(1,(duration-t)/.02)
        yield round(28000*tanh(1.35*v)*env)

def guiro(rng, up):
    # Three wires catch the same ridges slightly apart as the wrist accelerates.
    seconds=.082 if up else .173
    n=int(seconds*rate)
    energy=[0.]*n;click=[0.]*n
    for wire in range(3):
        pos=wire*.0014
        while pos<seconds:
            x=pos/seconds
            power=(.24+.76*sin(pi*x)**.55)*rng.uniform(.48,1)
            start=int(pos*rate)
            for j in range(min(n-start,110)):
                # Damped shell and stick contact, with slightly different impact points.
                click[start+j]+=power*exp(-j/17)*(.36*sin(tau*3700*j/rate)+.24*sin(tau*6120*j/rate))
            for j in range(min(n-start,230)):
                energy[start+j]+=power*exp(-j/34)
            pos+=rng.uniform(.012,.017)*(1.38-.57*sin(pi*x))*(.87 if up else 1)
    out=[];a=b=last=0.
    for i,level in enumerate(energy):
        x=level**.81*rng.uniform(-1,1)
        a+=.49*(x-a)
        b+=.48*(a-b)
        y=a-b
        out.append((y+.12*last+.65*click[i])*min(1,(n-i)/570,i/115))
        last=y
    return out

def write_hands(f):
    # Two strikes per instrument. Excite short resonances with a fresh
    # noise burst at each ridge, seed or membrane contact.
    table=[]
    for k in range(12):
        kind=k//2
        rng=Random(200+k)
        length=[.13,.245,.17,.34,.25,.22][kind]
        hz=[(3950,6500),(1470,3120),(326,540),(190,305),(257,437),(860,1720)][kind]
        out=[];state=[[0.,0.],[0.,0.]]
        u=1+.013*(k%2);nextHit=0;force=0;dust=0
        if kind==1:out=guiro(rng,k%2)
        for i in range(0 if kind==1 else int(length*rate)):
            t=i/rate
            if i>=nextHit:
                force=rng.uniform(.45,1)
                nextHit+=int(rate*(rng.uniform(.0004,.003) if not kind else 1))
            force*=.98 if kind<2 else .994
            x=force*rng.uniform(-1,1)
            total=(x-dust)*.45;dust=x
            for j,h in enumerate(hz):
                a,b=state[j]
                r=.92 if not kind else .992
                z=x+2*r*sin(pi/2+tau*h*u/rate)*a-r*r*b
                state[j]=[z,a]
                total+=z*(.13 if kind<2 else .025 if kind<5 else .09)
            if kind<2:
                total*=min(1,t*150)*exp(-t*15)
            elif kind<5:
                h=hz[0]*u
                total=total*.37+6*sin(tau*h*(t+.0018*(1-exp(-80*t))))*exp(-t*12)+2*sin(tau*h*1.59*t)*exp(-t*27)
            out.append(total*min(1,(length-t)*65,t*1300))
        peak=max(map(abs,out))
        f.write(f'static const int16_t hand{k}[]={{\n')
        for i in range(0,len(out),24):f.write(','.join(str(int(v*29600/peak)) for v in out[i:i+24])+',\n')
        f.write('};\n')
        table.append(f'{{hand{k},sizeof(hand{k})/2,SR,1,0,0,0,{{0}},0}}')
    f.write('const Sample hands[12]={'+','.join(table)+'};\n')

def write_bank(f):
    write_hands(f)
    for k in range(6):
        for l in range(4):
            data=list((voice if k<3 else club_voice)(k,l))
            f.write(f'static const int16_t pcm{k}{l}[]={{\n')
            for i in range(0,len(data),24): f.write(','.join(map(str,data[i:i+24]))+',\n')
            f.write('};\n')
    for k in range(5):
        data=list(bass_patch(k))
        f.write(f'static const int16_t bass{k}[]={{\n')
        for i in range(0,len(data),24): f.write(','.join(map(str,data[i:i+24]))+',\n')
        f.write('};\n')
    f.write('static const Sample extraBass[5]={'+','.join(f'{{bass{k},sizeof(bass{k})/2,SR,1,0,0,0,{{0}},0}}' for k in range(5))+'};\n')
    # Bake vertical gestures so pitch changes leave timing and echo spacing intact.
    for index in range(18):
        k=index%6
        direction=(0,1,-1)[index//6]
        samples=[];phase=0
        duration=[1.35,1.55,1.7,.86,.69,1.13][k]
        for i in range(int(rate*duration)):
            t=i/rate
            if k>=3:
                if k==3:
                    hz=1174.66 if int(t*20)%2==0 else 880
                    env=min(1,t*170)*exp(-max(0,t-.32)*6)
                elif k==4:
                    leg=t%.23
                    hz=315+1320*exp(-leg*19)
                    env=exp(-leg*9)*min(1,leg*180)*(1-.6*t)
                else:
                    hz=420+310*(1+sin(tau*(3*t+1.6*t*t)-pi/2))
                    env=min(1,t*60)*exp(-max(0,t-.67)*6)
                if direction:
                    bend=min(1,t/(duration*.70))
                    hz*=2**(direction*(bend-.5)*1.22)
                phase+=tau*hz/rate
                samples.append(int(14700*min(1,(duration-t)*45)*env*tanh(2.6*sin(phase))))
                continue
            hz=[290+760*t/duration,890*exp(-1.4*t)+120,390+265*(.5+.5*sin(2*tau*t))][k]
            if direction:
                u=t/duration if direction>0 else 1-t/duration
                if k==0: hz=290+760*u
                elif k==1: hz=890*exp(-1.4*duration*(1-u))+120
                else: hz*=2**((u-.5)*1.55)
            phase+=tau*hz/rate
            env=min(1,t/.025)*min(1,(duration-t)/.21)
            samples.append(int(21000*env*(.79*sin(phase)+.14*sin(2*phase)+.07*sin(3*phase))))
        f.write(f'static const int16_t siren{index}[]={{\n')
        for i in range(0,len(samples),24):f.write(','.join(map(str,samples[i:i+24]))+',\n')
        f.write('};\n')
    f.write('static const Sample sirens[18]={'+','.join(f'{{siren{k},sizeof(siren{k})/2,SR,1,0,0,0,{{0}},0}}' for k in range(18))+'};\n')
    f.write('const Sample factory[6][4]={\n')
    for k in range(6):
        f.write('{'+','.join(f'{{pcm{k}{l},sizeof(pcm{k}{l})/2,SR,1,0,0,0,{{0}},0}}' for l in range(4))+'},\n')
    f.write('};\n')
    write_studio_bank(f)
    write_drums15(f)

if __name__ == '__main__':
    out = Path(__file__).with_name('bank.inc')
    # Native, host, and emulator builds can generate concurrently in one checkout.
    # Publish only after the last sample and table have been written.
    temp = NamedTemporaryFile(mode='w', encoding='ascii', newline='\n',
                              dir=out.parent, prefix='bank-', suffix='.tmp', delete=False)
    path = Path(temp.name)
    try:
        with temp:
            write_bank(temp)
        path.replace(out)
    finally:
        path.unlink(missing_ok=True)
