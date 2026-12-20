"""Generate periodic material samples and the original mono Foley bank."""
from pathlib import Path
import wave
import numpy as np
from scipy.ndimage import zoom, gaussian_filter
from scipy.signal import butter, sosfilt
from PIL import Image

root=Path(__file__).resolve().parents[1]/'Content'/'Field'
rng=np.random.default_rng(665)
n=1024
def octave(x,y=None):
    y=y or x
    return zoom(rng.normal(size=(y,x)),(n/y,n/x),mode='grid-wrap',grid_mode=True)
def pack(x):
    return np.clip(128+35*x,0,255).astype(np.uint8)
y,x=np.indices((n,n))/n
cloud=sum(octave(4*2**i)*.68**i for i in range(9))
grain=octave(10,240)*.65+octave(4,80)+.42*octave(32,510)
wood=np.sin(y*300*np.pi+octave(6)*12+grain*1.4)+grain*.68+.23*octave(n)
stone=sum(octave(8*2**i)*.83**i for i in range(8))
fine=octave(512)*.55+octave(128)*.57+octave(n)*.7
Image.fromarray(np.stack([pack(d) for d in [wood,stone,fine,cloud]],2)).save(root/'grain.png')

rate=24000
def effect(name,seconds,score):
    t=np.arange(int(rate*seconds))/rate
    def noise(lo,hi):
        a=sosfilt(butter(3,[lo,hi],btype='bandpass',fs=rate,output='sos'),rng.normal(size=t.shape))
        return a/a.std()
    def sine(hz):return np.sin(2*np.pi*t*hz)
    data=score(t,sine,noise)
    data*=np.clip(t*500,0,1)*np.clip((seconds-t)*35,0,1)
    with wave.open(str(root/(name+'.wav')),'wb') as out:
        out.setparams((1,2,rate,0,'NONE',''))
        out.writeframes((data/np.max(np.abs(data))*29100).astype('<i2').tobytes())
dec=lambda t,k:np.exp(-k*t)
effect('rain',14,lambda t,s,n: n(80,400)*(.8+.23*s(2/14))+.6*n(1600,9800)+.31*n(400,2000)+.16*n(43,90)+n(1900,8500)*np.maximum(0,n(1,35)-1.5))
effect('step',.5,lambda t,s,n: (n(54,223)+.19*n(720,3300)+.54*s(92))*dec(t,17)+n(170,700)*np.exp(-((t-.112)*32)**2)*.34)
effect('timber',1,lambda t,s,n: n(80,290)*.39*dec(t,4)+s(187+10*s(3))*.13*dec(t,2)*n(2,17)+n(80,240)*np.exp(-((t-.69)*29)**2))
effect('chime',2,lambda t,s,n: (s(880)+s(1318)+.34*s(1774))*dec(t,3)+n(950,4800)*dec(t,34))
effect('knock',.65,lambda t,s,n: (n(80,450)+s(145))*(dec(t,27)+.7*np.exp(-np.abs(t-.17)*29)))
effect('trip',.73,lambda t,s,n: (n(110,760)+s(220-91*t)+s(143))*dec(t,5)+n(800,5200)*dec(t,18))
effect('power',3.2,lambda t,s,n: n(50,200)*dec(t,1.3)+sum(s((55-24*dec(t,2))*k)/k for k in range(1,8))*dec(t,.7))
effect('horn',6,lambda t,s,n: (s(98)+s(146.6)+.5*s(196)+.25*s(294)+.18*n(47,245))*np.minimum(t*6,1)*dec(np.maximum(t-2,0),1.25))
effect('click',.34,lambda t,s,n: (s(340)+n(100,1650))*dec(t,32))
effect('thunder',6.5,lambda t,s,n: (n(33,145)*1.5+n(164,450)*dec(t,1.5))*(1+.3*s(1.3))*dec(t,.6))
effect('bell',5,lambda t,s,n: sum(s(k)*dec(t,1.1+k/940) for k in [330,334,640,831,1230,1680])+(.38*s(115)+.18*s(171))*np.exp(-((t-3)*1.6)**2))
# Three individually pitched cast bells, plus the sluice and pump.
for name,pitch in [('low',220),('mid',277.18),('high',329.63)]:
    effect(name,2.4,lambda t,s,n:sum(s(pitch*f)*dec(t,1.7+f*.44)/f for f in [1,1.51,2.01,2.68,4.12])+n(2100,3900)*dec(t,57)*.12)
effect('pump',3.7,lambda t,s,n:(.55*n(45,275)+.12*n(1700,4100)+.53*s(89-22*dec(t,2)))*np.sin(t*np.pi/3.7))
