"""Finds how strong the door's tones must be for its octaves to balance as a real door's do, as knocks.py measured them. Prints the lines for dsp/Things.h."""
import numpy as np, scipy.signal as ss
from knock import pulse, scuff, sr
from knocks import edges, say
want=np.array([-10.5,-11.5,-11.5,-13,-9.5,-5,-9,-11.5,-18.5,-30,-38,-44]); want-=10*np.log10((10**(want/10)).sum())
f=np.array([92,126,177,227,300,402,447,522,561,640,765,950,1180,1330,1640,2150,3000.]); die=.17*(92/f)**.34*np.array([1,.9,1,.9,.8,.9,.8,1,.9,.9,.8,.8,.7,.7,.7,.6,.6]); touch=.0006; n=int(.4*sr); t=np.arange(n)/sr
rise=1-np.exp(-t/(touch*.35)); late=.0043; again=.5; turn=np.random.default_rng(3).uniform(-.3,.3,len(f)); a=np.ones(len(f))
def one(a):
    y=np.zeros(n); k=int(late*sr)
    for i in range(len(f)): m=a[i]*pulse(f[i],touch)*np.exp(-6.9078*t/die[i])*rise*np.sin(2*np.pi*f[i]*t+turn[i]); y+=m; y[k:]+=again*m[:n-k]
    s=.10*scuff(.4,400,2200,.022,1)*np.sqrt((a**2).sum()); return y+s
for _ in range(60):
    y=one(a); F=np.abs(np.fft.rfft(y[:7440],1<<16))**2; q=np.fft.rfftfreq(1<<16,1/sr); b=np.array([F[(q>=u)&(q<v)].sum() for u,v in zip(edges[:-1],edges[1:])]); b=10*np.log10(b/F.sum()); which=np.clip(np.searchsorted(edges,f)-1,0,11); a=np.clip(a*10**((want-b)[which]*.4/20),1e-3,None); a/=a.max()
print('wanted',' '.join('%4.0f'%v for v in want)); say('fitted',np.concatenate([np.zeros(240),y[:7440]])); print(', '.join('{ %.3g, %.3g, %.2g }'%(v/88,d,s) for v,d,s in zip(f,die,a)),'| noise',.10*np.sqrt((a**2).sum()))
