"""Measures single knocks in recordings of real doors, which are kept outside the project, against the engine's. python knocks.py folder_of_recordings [more .f32 files at 48000]"""
import sys, glob, os, numpy as np, soundfile as sf, scipy.signal as ss
sr=48000; edges=np.array([60,120,180,250,350,500,700,1000,1400,2000,2800,4000,8000])
def blows(x):
    e=np.sqrt(ss.lfilter(np.ones(240)/240,1,x**2)); p,_=ss.find_peaks(e,height=.25*e.max(),distance=int(.09*sr)); return p
def say(name,k):
    """k: one knock, from 5 ms before it."""
    F=np.abs(np.fft.rfft(k,1<<16))**2; f=np.fft.rfftfreq(1<<16,1/sr); b=np.array([F[(f>=a)&(f<c)].sum() for a,c in zip(edges[:-1],edges[1:])]); b=10*np.log10(b/F.sum()+1e-9); c=(F*f)[(f>60)&(f<12000)].sum()/F[(f>60)&(f<12000)].sum()
    q=np.cumsum(k[::-1]**2)[::-1]; q/=q[0]; t=[np.argmax(q<10**(-d/10))/48 for d in (10,20)]; z=F*((f>70)&(f<4000)); w=ss.savgol_filter(z,15,2); top,_=ss.find_peaks(w,distance=int(25/(f[1])),height=w.max()*10**-1.5); top=sorted(top[np.argsort(-w[top])][:9]); env=np.sqrt(ss.lfilter(np.ones(48)/48,1,k**2)); env=20*np.log10(env/env.max()+1e-6)
    print('%-12s centre %5.0f c/s  -10 dB %4.0f ms  -20 dB %4.0f ms | '%(name,c,*t)+' '.join('%4.0f'%v for v in b)); print('     peaks  '+' '.join('%d(%.0f)'%(f[i],10*np.log10(w[i]/w.max())) for i in top)); print('     ms 0..  '+' '.join('%.0f'%env[int((5+m)*48)] for m in (0,1,2,3,4,6,8,10,14,20,30,45,60,80) if (5+m)*48<len(env)))
    return b
if __name__=='__main__':
    print('bands from',*edges)
    for p in sorted(glob.glob(os.path.join(sys.argv[1],'*.*'))):
        x,r=sf.read(p); x=x.mean(1) if x.ndim>1 else x; x=ss.resample_poly(x,sr,r) if r!=sr else x; at=blows(x); print(os.path.basename(p),r,'c/s',len(at),'knocks at',np.round(at/sr,2)); all_=[]
        for i,a in enumerate(at):
            s=max(0,a-480); w=x[s:a+240]; on=s+np.argmax(np.abs(w)>.12*np.abs(w).max()); k=x[max(0,on-240):on+int(min(.16,(at[i+1]-a)/sr-.02 if i+1<len(at) else .16)*sr)]
            if len(k)>3000: all_.append(k)
        for i,k in enumerate(sorted(all_,key=lambda k:-np.abs(k).max())[:3]): say('  knock',k)
    for p in sys.argv[2:]: y=np.fromfile(p,np.float32).astype(float); say(os.path.basename(p),np.concatenate([np.zeros(240),y[:7680]]))
