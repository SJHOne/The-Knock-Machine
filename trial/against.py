"""The engine against the trials: how loud each octave is, in each thing. python against.py path/to/dsp_tests.exe"""
import sys, os, subprocess, tempfile, numpy as np
import knock as K
made=[lambda:K.big(),lambda:K.hand('bass'),lambda:K.hand('tone'),lambda:K.hand('slap'),lambda:K.talking(((0,0),(1,0))),lambda:K.frame(place=.4),K.claves,K.block,K.temple,K.slit,K.door,K.castanet,K.coconut,K.tin]; names='great,bass,tone,slap,talking,frame,claves,block,temple,slit,door,castanet,coconut,tin'.split(',')
def octaves(y): F=np.abs(np.fft.rfft(y,1<<17))**2; f=np.fft.rfftfreq(1<<17,1/48000); return 10*np.log10(np.array([F[(f>=a)&(f<2*a)].sum() for a in 40*2.**np.arange(9)])/F.sum()+1e-9)
with tempfile.TemporaryDirectory() as d:
    subprocess.run([sys.argv[1],'write',d],check=True)
    for k,m in enumerate(made):
        a=octaves(m()); b=octaves(np.fromfile(os.path.join(d,f'{k}.f32'),np.float32).astype(float)); far=np.where(np.maximum(a,b)>-30,b-a,0); print('%-9s worst octave %5.1f dB   %s'%(names[k],np.abs(far).max(),' '.join('%5.1f'%v for v in far)))
