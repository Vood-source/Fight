"""Original stereo water impact effects. Three 2.4 s variations at 48 kHz."""
from pathlib import Path
import numpy as np
rng=np.random.default_rng(41387)
rate=48000
t=np.arange(115200)/rate
f=np.fft.rfftfreq(len(t),1/rate)
def noise(lo,hi):
    y=np.fft.irfft(np.fft.rfft(rng.standard_normal(len(t)))*(1-np.exp(-(f/lo)**2))*np.exp(-(f/hi)**2))
    return y/y.std()
def env(at,attack,decay):
    x=np.maximum(t-at,0)
    return (1-np.exp(-x/attack))*np.exp(-x/decay)
clips=[]
for n in range(3):
    body=noise(42,257)*env(.005,.004,.119)+.52*noise(115,1520)*env(.002,.0008,.042)
    body+=.59*np.sin(2*np.pi*(44*t+2.6*(1-np.exp(-t*34))))*env(.006,.006,.107)
    body+=.34*noise(85,540)*env(.071,.061,.335)
    stereo=[]
    for c in range(2):
        x=body.copy()
        x+=noise(800,7200)*.32*env(.004,.003,.091)
        x+=noise(260,3550)*.42*env(.023,.037,.261)*(1+.29*noise(9,53))
        x+=noise(370,6900)*.245*env(.265+n*.036,.182,.404)*(1+.4*noise(10,55))
        x+=noise(114,712)*.32*env(.397,.093,.332)
        # Scattered drops, small cavities ringing as the plume falls back.
        for j in range(1050):
            start=int(rate*(.041+rng.gamma(2.4,.285)))
            u=t[:max(0,min(2500,len(t)-start))]
            if not len(u):continue
            freq=10**rng.uniform(2.24,3.8)
            decay=rng.uniform(3,10)/freq
            ring=np.sin(2*np.pi*freq*u*(1+u*5))
            w=(1-np.exp(-u*4900))*np.exp(-u/decay)
            x[start:start+len(u)]+=w*rng.uniform(.024,.218)*(ring+.53*rng.normal(size=len(u)))
        stereo.append(x)
    a=np.stack(stereo,axis=1)
    a[-10000:]*=np.linspace(1,0,10000)[:,None]
    clips.append(a*.96/abs(a).max())
(Path(__file__).parent/'Content'/'FieldAudio'/'Splash.pcm').write_bytes((np.concatenate(clips)*32767).astype('<i2').tobytes())
