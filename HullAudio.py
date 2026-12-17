"""Original stereo ship impact Foley. EImpactTone order, 3 takes x 2 seconds."""
from pathlib import Path
import numpy as np
rng=np.random.default_rng(6259)
sr=48000
t=np.arange(sr*2)/sr
f=np.fft.rfftfreq(len(t),1/sr)
def noise(lo,hi):
    y=np.fft.irfft(np.fft.rfft(rng.standard_normal(sr*2))*(1-np.exp(-(f/lo)**2))*np.exp(-(f/hi)**2))
    return y/y.std()
def env(at,attack,decay):
    x=np.maximum(t-at,0)
    return (1-np.exp(-x/attack))*np.exp(-x/decay)
# Bow, side plating, stern, wood, steel deck, bridge.
zones=[
 ([78,137,242,371,526,739,1162],.27,.65,9),
 ([58,95,156,227,421,834,1462],.43,.93,6),
 ([47,86,127,178,283,612],.22,.55,32),
 ([96,171,277,453],.085,.27,50),
 ([142,233,424,691,1102,1657,2438],.34,.83,19),
 ([124,206,496,1210,2130],.15,.42,94)]
bank=[]
for kind,(freqs,tail,ring,count) in enumerate(zones):
 for take in range(3):
    tune=rng.uniform(.942,1.052)
    body=1.28*noise(36,193)*env(.005,.002,.125)+.72*noise(170,1700)*env(.004,.0007,.044)
    body+=noise(800,7200)*env(.003,.0003,.012)*(.72 if kind!=5 else 1.21)
    for i,hz in enumerate(freqs):
        mode=hz*tune
        bandwidth=max(14,mode*.065)
        y=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*np.exp(-((f-mode)/bandwidth)**2))
        body+=ring/(1+i*.36)*env(.006,.002,tail*rng.uniform(.57,.98))*(.33*np.sin(2*np.pi*t*mode)+.62*y/y.std())
    if kind==0:body+=.58*noise(330,3500)*env(.035,.015,.17)
    if kind==1:body+=.64*noise(65,480)*env(.092,.034,.26)
    if kind==2:
        for i in range(5):body+=.56*noise(50,650)*env(.083+i*.078,.001,.04)/(1+.3*i)
    if kind==3:
        for dt in [.029,.048,.118,.165]:body+=noise(370,5900)*env(dt,.0005,.019)*.8
        body+=noise(130,680)*env(.17,.008,.17)*.41
    if kind==4:body+=noise(210,3300)*env(.065,.003,.14)*.38
    if kind==5:body+=noise(1600,9700)*env(.025,.01,.14)*.69
    channels=[]
    for c in range(2):
        a=body.copy()
        for ms in [9,16,24,46,87,143]:
            n=int((ms+rng.uniform(-2,2))*sr/1000)
            a[n:]+=body[:-n]*.21*np.exp(-ms/139)
        for j in range(count):
            start=int(sr*(.018+rng.gamma(2,.172 if kind==5 else .112)))
            u=t[:max(0,min(12100,len(t)-start))]
            if not len(u):continue
            base=[640,410,243,825,930,2120][kind]*rng.uniform(.7,3)
            tau=[.045,.055,.026,.008,.056,.073][kind]
            tone=np.sin(2*np.pi*base*u)+.36*np.sin(2*np.pi*base*1.52*u)
            if kind!=5:
                tone*=.37
                tau*=.62
            grain=rng.normal(size=len(u))*(1.65 if kind==3 else .60)
            a[start:start+len(u)]+=rng.uniform(.08,.51)*np.exp(-u/tau)*(tone+grain)*(1-np.exp(-u*5900))
        channels.append(a)
    out=np.stack(channels,axis=1)
    out[-4800:]*=np.linspace(1,0,4800)[:,None]
    bank.append(out*.94/abs(out).max())
(Path(__file__).parent/'Content'/'FieldAudio'/'HullSounds.pcm').write_bytes((np.concatenate(bank)*32767).astype('<i2').tobytes())
