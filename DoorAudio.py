"""Original sliding wheelhouse door Foley. Render stereo at 48 kHz."""
from pathlib import Path
import numpy as np
rng=np.random.default_rng(814)
sr=48000
t=np.arange(sr)/sr
f=np.fft.rfftfreq(sr,1/sr)
def noise(lo,hi):
    x=np.fft.irfft(np.fft.rfft(rng.standard_normal(sr))*(1-np.exp(-(f/lo)**2))*np.exp(-(f/hi)**2))
    return x/x.std()
def knock(time,pitch,weight,ring):
    u=np.maximum(0,t-time)
    env=(1-np.exp(-u*3900))
    y=noise(250,6200)*.49*np.exp(-u*280)+noise(55,660)*.64*np.exp(-u*49)
    for partial,amp,decay in [(1,.81,32),(1.57,.45,41),(3.64,.29,63),(7.13,.14,71),(12.48,.085,60),(19.36,.06,72)]:
        y+=amp*np.sin(2*np.pi*partial*pitch*u)*np.exp(-u*decay/ring)
    return y*env*weight
def write(name,x,peak):
    stereo=[]
    for side in (-1,1):
        a=x.copy()
        for k,g in [(5,.19),(12,.12),(23,.08),(41,.043),(59,.025)]:
            n=int((k+side*rng.uniform(.1,1.3))*sr/1000)
            a[n:]+=x[:-n]*g
        stereo.append(a)
    out=np.stack(stereo,axis=1)
    out*=peak/np.max(np.abs(out))
    out=(out*32767).astype('<i2')
    (Path(__file__).parent/'Content'/'FieldAudio'/(name+'.pcm')).write_bytes(out.tobytes())
write('Latch',knock(.002,347,.47,.85)+knock(.026,208,.72,.69)+knock(.061,492,.19,.61),.38)
write('DoorStop',knock(.002,111,1,.95)+knock(.016,142,.52,.85)+knock(.041,365,.14,.83),.36)
write('DoorSeal',knock(.001,82,1,.96)+knock(.013,156,.72,1.1)+knock(.052,328,.64,.73)+knock(.087,515,.39,.73),.58)
# Cyclic texture with two staggered sets of bearings. Playback follows travel.
tau=np.pi*2
roller=noise(60,540)*.66+noise(430,2400)*.22+noise(1300,5200)*.056
roller*=.87+.13*np.sin(17*tau*t)+.09*np.sin(29*tau*t)+.17*noise(7,38)
for n in [0,1]:
    p=(t*(11+n)+n*.37+.033*np.sin(4*tau*t))%1
    roller+=np.exp(-p*16)*noise(100,1480)*.7
roller+=.075*np.sin(918*tau*t+3*np.sin(9*tau*t))*(.5+.5*np.cos(3*tau*t))**6
write('DoorTrack',roller,.24)
