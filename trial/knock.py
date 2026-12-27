"""Trial sounds for The Knock Machine. Everything is calculated: no recording is used. python knock.py
The ratios are the textbook ones for skins, bars and plates; decays, strengths and pitches are guesses, to be judged by ear."""
import numpy as np, scipy.signal as ss, scipy.special as sp, soundfile as sf, os
sr=48000; here=os.path.dirname(os.path.abspath(__file__))
def pulse(f,touch):
    """How much of a frequency is in the push of a stick that touches for this long, in seconds. Soft things touch for longer."""
    x=np.asarray(f,float)*touch; d=1-4*x*x; d=np.where(np.abs(d)<1e-3,1e-3,d); return np.minimum(1,np.abs(np.cos(np.pi*x)/d))*.9+.1/(1+(2*x)**4)
def ring(modes,touch,secs,glide=0.,settle=.05,seed=0,hard=1.):
    """modes: (c/s, seconds to -60 dB, strength). glide: how far above its pitch a hard blow starts, as a stretched skin does."""
    t=np.arange(int(secs*sr))/sr; y=np.zeros(len(t)); q=np.random.default_rng(seed); bend=t+glide*hard*settle*(1-np.exp(-t/settle)); rise=1-np.exp(-t/max(3e-5,touch*.35))
    for f,d,a in modes:
        if f<sr*.45: y+=a*pulse(f,touch)*np.exp(-6.9078*t/d)*rise*np.sin(2*np.pi*f*bend+q.uniform(-.3,.3))
    return y
def scuff(secs,lo,hi,die,seed=0,late=0.):
    """The touch itself: a breath of noise between two frequencies."""
    n=int(secs*sr); t=np.arange(n)/sr; x=np.random.default_rng(seed).normal(0,1,n); x=ss.sosfilt(ss.butter(2,[lo,min(hi,sr*.45)],'band',fs=sr,output='sos'),x); return x/np.sqrt((x**2).mean())*np.exp(-6.9078*t/die)*(1-np.exp(-t/.0002))*(t>=late)
SKIN=sorted((sp.jn_zeros(m,3)[k]/sp.jn_zeros(0,1)[0],m,k) for m in range(8) for k in range(3))
def skin(f0,place,die,air=.0,fall=1.):
    """A round skin struck at place: 0 middle, 1 edge. air: how far the air it carries pulls its low notes down. The modes with rings round the middle ring on; that with none dies soonest."""
    out=[]
    for r,m,k in SKIN:
        z=r*2.4048; a=abs(sp.jv(m,z*place))/(abs(sp.jv(m+1,z))+.05)*(1 if m==0 else 1.4)/r**.5; f=f0*r*(1-air/(r*r)) /(1-air); out.append((f,die*(.7 if (m==0 and k==0) else 1)/r**fall,a))
    return out
def bar(f0,q,rows=((1,1),(2.756,.55),(5.404,.3),(8.933,.16),(13.34,.08)),power=1.):
    """A wooden bar: q is how many times it swings before it is spent, more or less the same at every pitch."""
    return [(f0*r,2.2*q/(f0*r)**power*(f0**(power-1)),a) for r,a in rows]
def norm(y,peak=.8): return y*peak/np.abs(y).max()
def room(y,wet=.12,secs=.5,dark=5000,seed=5):
    n=int(secs*1.3*sr); t=np.arange(n)/sr; h=np.random.default_rng(seed).normal(0,1,(n,2))*np.exp(-6.9*t/secs)[:,None]; h[:int(.006*sr)]=0; h=ss.sosfilt(ss.butter(1,[150,dark],'band',fs=sr,output='sos'),h,0); h/=np.sqrt((h**2).sum(0))
    y=np.concatenate([y,np.zeros(n)]); w=np.stack([ss.fftconvolve(y,h[:,c])[:len(y)] for c in (0,1)],1); return y[:,None]+wet*w
def line(events,secs):
    y=np.zeros(int(secs*sr))
    for at,s in events: i=int(at*sr); n=min(len(s),len(y)-i); y[i:i+n]+=s[:n]
    return y
report=[]
def save(name,y,wet=.12,secs=.5):
    y=norm(room(y,wet,secs)); n=int(.05*sr); y[-n:]*=np.linspace(1,0,n)[:,None]; sf.write(os.path.join(here,name+'.wav'),y,sr,subtype='PCM_24'); report.append((name,len(y)/sr))

# Every thing takes: how hard (0 to 1), and a number so that no two blows are quite alike.
def vary(i,much=.012): return 1+much*np.random.default_rng(900+i).normal()
def big(h=1,i=0):          # a log drum's great skin, struck with a padded stick
    return h*(ring(skin(62*vary(i,.004),.28+.05*vary(i,.4),1.5,.12,1.25),.0045/(.6+.4*h),2.2,.22,.07,i,h)+.05*h*scuff(2.2,120,1400,.09,i))
def hand(kind,h=1,i=0):    # a goblet drum: the middle, the edge, and the slap
    if kind=='bass': return h*(1.2*ring(skin(78,.05,.5,.1,1.5),.007,1.2,.12,.04,i,h)+.9*ring([(74,.42,1)],.006,1.2)+.05*scuff(1.2,150,1500,.05,i))
    if kind=='tone': return h*(ring(skin(205*vary(i,.004),.72,.34,.1,.9),.0022,.9,.06,.03,i,h)+.05*scuff(.9,400,4000,.03,i))
    return h*(.8*ring([(f*1.55,d*.62,a*(.35 if f<400 else 1.3)) for f,d,a in skin(235*vary(i,.004),.86,.4,.05,.6)],.00045,.9,.05,.02,i,h)+.22*scuff(.9,1500,9000,.045,i))
def talking(bend,h=1,i=0): # squeezed while it sounds, so its pitch follows
    n=int(.75*sr); t=np.arange(n)/sr; f=165*2**(np.interp(t,*zip(*bend))/12); ph=2*np.pi*np.cumsum(f)/sr; y=np.zeros(n)
    for r,d,a in ((1,.55,1),(1.59,.3,.45),(2.14,.22,.35),(2.65,.16,.2),(3.5,.1,.12)): y+=a*pulse(165*r,.0018)*np.exp(-6.9*t/d)*np.sin(r*ph)
    return h*(y*(1-np.exp(-t/.0006))+.05*scuff(.75,500,5000,.025,i))
def frame(h=1,i=0,place=.55): return h*(ring(skin(98*vary(i,.004),place,1.1,.22,1.05),.0035,1.6,.08,.05,i,h)+.05*scuff(1.6,300,3000,.05,i))
def claves(h=1,i=0,f=2480): return h*(ring([(f*vary(i,.0015),.115,1),(f*1.022,.075,.45),(f*2.71,.035,.3),(f*5.1,.014,.15),(1080,.03,.12)],.00012/(.5+.5*h),.4,0,.05,i)+.03*scuff(.4,3000,14000,.006,i))
def block(f=880,h=1,i=0):  # a slotted block: the hollow, and the thin lip over it
    return h*(ring([(f*vary(i,.002),.085,1),(f*1.47,.055,.55),(f*2.39,.035,.5),(f*3.6,.022,.3),(f*5.2,.013,.2)],.00025/(.5+.5*h),.4,.01,.01,i)+.05*scuff(.4,1500,9000,.008,i))
def temple(f=420,h=1,i=0): return h*(ring([(f*vary(i,.002),.17,1),(f*2.02,.06,.16),(f*2.9,.045,.22),(f*4.6,.025,.1)],.0008/(.5+.5*h),.6,.015,.02,i)+.03*scuff(.6,600,4000,.012,i))
def slit(f=138,h=1,i=0):   # a hollowed log with a long slot, and two tongues
    return h*(ring([(f*vary(i,.002),.6,1),(f*2.35,.22,.35),(f*3.9,.12,.25),(f*6.3,.07,.18),(f*9.1,.04,.1)],.0016/(.5+.5*h),1,.01,.03,i)+.04*scuff(1,300,3500,.02,i))
def door(h=1,i=0):         # knuckles on a panelled door
    q=np.random.default_rng(77); m=[(f,.16*(100/f)**.35*q.uniform(.7,1.2),q.uniform(.4,1)*(110/f)**.35) for f in 88*np.array([1,1.42,1.9,2.6,3.1,3.9,4.8,5.9,7.3,9,11.2,14,17.5,22])]
    return h*(ring([(f*vary(i,.004),d,a*vary(i*31+int(f),.15)) for f,d,a in m],.0011/(.5+.5*h),.6,0,.05,i)+.05*scuff(.6,700,5000,.012,i))
def castanet(h=1,i=0): return h*(ring([(1180*vary(i,.01),.035,.5),(2150,.03,1),(3320,.022,.7),(4900,.014,.5)],.00015,.2,0,.05,i)+.06*scuff(.2,2500,12000,.007,i))
def coconut(f=640,h=1,i=0): return h*(ring([(f*vary(i,.01),.07,1),(f*1.83,.04,.4),(f*3.1,.022,.35),(f*4.7,.014,.2)],.0006,.35,.05,.012,i)+.09*scuff(.35,700,5000,.018,i))
def tin(h=1,i=0,f=560):    # an empty tin, struck with a stick
    q=np.random.default_rng(12); return h*(ring([(f*r*vary(i,.002),d*q.uniform(.7,1.2),a) for r,d,a in ((1,.16,1),(1.52,.2,.7),(2.12,.18,.8),(2.71,.15,.6),(3.46,.13,.6),(4.4,.1,.45),(5.9,.08,.35),(7.7,.06,.25),(10.1,.04,.2))],.0003,.6,.01,.01,i)+.03*scuff(.6,2000,12000,.01,i))

def gong(h=1,secs=16,seed=4,f=66):
    """For the Lampshade Oscillator. A hundred and more close modes; a hard blow feeds the high ones slowly, so the sound blooms after it is struck."""
    t=np.arange(int(secs*sr))/sr; q=np.random.default_rng(seed); y=np.zeros(len(t)); bend=t+.012*h*1.2*(1-np.exp(-t/1.2)); r=1.
    lows=[(1,1,15,0),(1.52,.8,13,.01),(2.03,.9,12,.02),(2.71,.6,10,.03),(3.32,.6,9,.05)]; dense=[]
    while len(dense)<150: r=(3.6 if not dense else dense[-1]/f)*(1+q.uniform(.008,.042)); dense.append(f*r)
    modes=[(f*r,a,d,w) for r,a,d,w in lows]+[(x,.55*q.uniform(.3,1)*(230/x)**(.75-.35*h),max(.9,9*(230/x)**.62)*q.uniform(.7,1.2),.03+.32*(x/3000)**.45) for x in dense if x<11000]
    for x,a,d,w in modes:
        for s in (1-.0011,1+.0011): y+=a*q.uniform(.5,1)*np.exp(-6.9*t/d)*(1-np.exp(-t/w) if w else 1-np.exp(-t/.004))*np.sin(2*np.pi*x*s*bend*(1 if x<900 else 1)+q.uniform(0,6.28))
    return h*(y+.5*ring([(f,1.2,1)],.008,secs))

if __name__=='__main__':
    sw=lambda s,n,gap=.6,hs=(1,.55,.8,.35):line([(k*gap,s(hs[k%4],k)) for k in range(n)],n*gap+1)
    save('1 Great drum',line([(0,big(1,0)),(1.6,big(.5,1)),(2.4,big(.7,2)),(3.2,big(1,3))],5.4),.16,.9)
    save('2 Hand drum - bass, tone, slap',line([(0,hand('bass',1,0)),(.9,hand('tone',.9,1)),(1.8,hand('slap',.9,2))]+[(2.9+.18*k,hand(s,v,k+3)) for k,(s,v) in enumerate(zip(['bass','tone','tone','slap','tone','bass','tone','slap'],[1,.5,.7,1,.5,.9,.7,1]))],5.4))
    save('3 Talking drum',line([(0,talking(((0,0),(.3,0)),1,0)),(.7,talking(((0,0),(.12,1),(.35,7)),1,1)),(1.4,talking(((0,8),(.1,7),(.4,-2)),1,2)),(2.1,talking(((0,2),(.15,6),(.4,1)),.8,3)),(2.5,talking(((0,-3),(.3,-4)),1,4))],3.6))
    save('4 Frame drum',line([(0,frame(1,0,.4)),(.9,frame(.6,1,.8)),(1.35,frame(.6,2,.8)),(1.8,frame(1,3,.4))],3.8),.16,.8)
    save('5 Claves',sw(claves,6,.5)); save('6 Wood blocks, five sizes',line([(k*.3,block(f,.9,k)) for k,f in enumerate((1320,1080,880,720,590))]+[(1.8+.15*k,block(f,.8,k+9)) for k,f in enumerate((590,880,720,1080,880,1320))],3.2))
    save('7 Temple blocks',line([(k*.32,temple(f,.9,k)) for k,f in enumerate((640,540,455,400,320))],2.2)); save('8 Slit drum',line([(at,slit(f,h,k)) for k,(at,f,h) in enumerate(((0,138,1),(.4,184,.7),(.6,184,.6),(.8,138,1),(1.2,184,.9),(1.4,138,.6),(1.6,184,.9)))],3))
    save('9 Knuckles on a door',line([(at,door(h,k)) for k,(at,h) in enumerate(((0,1),(.23,.8),(.46,1),(1.5,1),(1.62,.7),(1.86,1)))],2.8),.2,.6)
    save('10 Castanets, coconuts and a tin',line([(k*.09,castanet(.5+.06*k,k)) for k in range(8)]+[(1.2+a,coconut(f,.9,k)) for k,(a,f) in enumerate(((0,640),(.16,760),(.42,640),(.58,760),(.84,640),(1.0,760)))]+[(2.9,tin(1,0)),(3.3,tin(.6,1)),(3.5,tin(.9,2))],4.4))
    # A pattern of our own, twelve beats to the round, and everybody in.
    b=.158; ev=[]
    for r in range(5):
        o=r*12*b
        for k,h in ((0,1),(5,.55),(7,.8)): ev.append((o+k*b,1.1*norm(big(1,r*9+k))*h))
        for k in (0,2,4,5,7,9,11): r>0 and ev.append((o+k*b,.33*norm(claves(1,r*20+k))*(1 if k in (0,5) else .7)))
        for k,s in ((2,'tone'),(3,'tone'),(5,'slap'),(8,'tone'),(9,'tone'),(11,'slap'),(6,'bass')): r>1 and ev.append((o+k*b,.55*norm(hand(s,1,r*30+k))*(.8 if k%2 else 1)))
        for k,f in ((1,138),(4,184),(6,138),(10,184)): r>2 and ev.append((o+k*b,.4*norm(slit(f,1,r*40+k))))
        for k,f in ((3,880),(8,1080)): r>2 and ev.append((o+k*b,.25*norm(block(f,1,r*50+k))))
    ev.append((60*b,1.2*norm(big(1,99)))); save('11 All together',line(ev,60*b+2.5),.16,.9)
    save('12 Gong, for the Lampshade Oscillator',line([(0,.35*norm(gong(.35,9))),(7,norm(gong(1,16)))],22),.1,1.5)
    for n,s in report:
        y,_=sf.read(os.path.join(here,n+'.wav')); m=y.mean(1); F=np.abs(np.fft.rfft(m*np.hanning(len(m)))); fr=np.fft.rfftfreq(len(m),1/sr); print('%-42s %5.1f s  peak %.2f  strongest %6.0f c/s  middle of the spectrum %6.0f'%(n,s,np.abs(y).max(),fr[F.argmax()],(fr*F**2).sum()/(F**2).sum()))
    for n,f in (('great drum',lambda:big()),('hand bass',lambda:hand('bass')),('hand tone',lambda:hand('tone')),('hand slap',lambda:hand('slap')),('frame drum',lambda:frame()),('claves',lambda:claves()),('wood block',lambda:block()),('temple block',lambda:temple()),('slit drum',lambda:slit()),('door',lambda:door()),('castanet',lambda:castanet()),('coconut',lambda:coconut()),('tin',lambda:tin())):
        y=f(); e=np.cumsum(y[::-1]**2)[::-1]; e=10*np.log10(e/e[0]+1e-12); print('%-13s silent (-40 dB) after %4.0f ms, starts at %.4f of its peak'%(n,1000*np.argmax(e<-40)/sr,abs(y[0])/np.abs(y).max()))
