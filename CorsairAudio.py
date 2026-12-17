"""Original stereo sound design for Steel Tide."""
from pathlib import Path
import numpy as np
rng=np.random.default_rng(1284)
rate=48000
t=np.arange(rate*3)/rate
f=np.fft.rfftfreq(len(t),1/rate)
def noise(low,high):
 y=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*(1-np.exp(-(f/low)**2))*np.exp(-(f/high)**2))
 return y/y.std()
def shift(x,dt):
 n=int(dt*rate)
 return np.pad(x,(n,0))[:len(t)]
for j in range(3):
 k=[1,1.26,.79][j]
 a=t*k
 thump=np.sin(2*np.pi*(44*a+2.6*(1-np.exp(-a*38))))*np.exp(-a*10)
 direct=thump*.67+noise(38,194)*np.exp(-a*7)*.54
 direct+=noise(130,1700)*np.exp(-a*18)*.36+noise(800,8100)*np.exp(-a*64)*.65
 direct+=shift(noise(77,506)*np.exp(-a*19)*.23,.037)
 direct+=(np.sin(1740*a)+np.sin(2495*a))*.038*np.exp(-a*6)
 out=[]
 for c in range(2):
  y=direct+noise(43,465)*.14*np.exp(-a*3.25)+noise(165,3600)*.15*np.exp(-a*14)
  for delay,gain in [(.129,.19),(.32,.11),(.56,.061),(.82,.029)]:
   y+=gain*shift(np.convolve(direct,np.ones(21)/21,'same'),delay+.009*rng.random())
  y+=noise(50,650)*.074*(1-np.exp(-t*11))*np.exp(-a*2.35)
  out.append(np.tanh(y*1.36)*np.minimum(1,t*2800)*np.minimum(1,(3-t)*10))
 np.int16(np.stack(out,axis=1)*31000).tofile(Path(__file__).parent/'Content'/'FieldAudio'/('Corsair%d.pcm'%j))

