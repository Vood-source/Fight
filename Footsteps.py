"""Original boot Foley bank. Keep surface order in sync with EStepFloor."""
import numpy as np
from pathlib import Path
rng=np.random.default_rng(31241)
sr=48000
t=np.arange(28800)/sr
f=np.fft.rfftfreq(len(t),1/sr)
def noise(lo,hi):
    y=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*(1-np.exp(-(f/lo)**2))*np.exp(-(f/hi)**2))
    return y/y.std()
def env(at,attack,decay):
    u=np.maximum(0,t-at)
    return (1-np.exp(-u/attack))*np.exp(-u/decay)
# Planks, steel, stair treads, enclosed wood, non-slip liner.
materials=[
 ([96,171,283,544,827],.045,.65,.23,.04),
 ([124,253,459,774,1314,2123],.064,.94,.13,.06),
 ([135,223,341,642,1032],.058,.84,.18,.11),
 ([79,152,239,364,653],.046,.46,.14,.26),
 ([70,119,247],.023,.24,.31,.19)]
bank=[]
for kind,(freqs,tail,hard,friction,room) in enumerate(materials):
 for variation in range(6):
    x=np.zeros_like(t)
    pitch=rng.uniform(.925,1.08)
    # Heel landing, transfer of weight to the sole and release.
    for at,g in [(.008,1),(rng.uniform(.074,.131),rng.uniform(.43,.69))]:
        x+=g*(.8*noise(38,185)*env(at,.003,.035)+
              hard*noise(160,1150)*env(at,.0012,.018)+
              .61*hard*noise(800,5600)*env(at,.0005,.008))
        for j,hz in enumerate(freqs):
            u=t-at
            x+=g*(.66 if kind!=4 else .39)/(1+j*.53)*env(at,.002,tail*rng.uniform(.76,1.15))*np.sin(2*np.pi*hz*pitch*u)
    x+=friction*noise(480,4400)*env(.051,.022,.069)*(1+.42*noise(12,65))
    for k in range(14):
        x+=rng.uniform(.02,.18)*noise(1000,6500)*env(rng.uniform(.012,.19),.0004,.004)
    if kind==2:
        x+=.24*noise(440,2200)*env(.037,.001,.024)
    if kind==4:
        x+=.09*np.sin(2*np.pi*(573*t+380*t*t))*env(.09,.009,.031)
    stereo=[]
    for channel in range(2):
        a=x.copy()
        for ms in (7,13,22,32,49,66,92,122,157):
            n=int((ms+rng.uniform(-2,2))*sr/1000)
            a[n:]+=x[:-n]*room*np.exp(-ms/78)*rng.uniform(.6,1.1)
        stereo.append(a)
    out=np.stack(stereo,axis=1)
    out[-1440:]*=np.linspace(1,0,1440)[:,None]
    out*=min(.85/abs(out).max(),.085/out.std())
    bank.append(out)
out=np.concatenate(bank)
(Path(__file__).parent/'Content'/'FieldAudio'/'Steps.pcm').write_bytes((out*32767).astype('<i2').tobytes())
