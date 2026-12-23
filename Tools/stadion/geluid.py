#!/usr/bin/env python3
"""The sounds of the stadium, calculated: nothing recorded, nothing of anybody else, nothing bought.
    python3 Tools/stadion/geluid.py [name ...]      -> Art/Sounds/stadion_*.wav (mono, 24 kHz, 16 bit); prints length and loudness (loudest .4 s)
The band plays 16 bars at 112 beats a minute in eight pieces of two bars, each with its own tail: the game starts every piece on the beat, so he can
drum to it for as long as he likes. A song of the stand is 8 bars at 104 and goes round without a seam."""
import sys,wave
from pathlib import Path
import numpy as np
SR=48000; OUT=Path(__file__).resolve().parents[2]/'Art/Sounds'; TAU=2*np.pi
rng=np.random.default_rng(7)
def T(sec): return np.arange(int(sec*SR))/SR
def tone(f): return 440.*2**((f-69)/12.)
def key(name): return {'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}[name[0]]+12*(int(name[-1])+1)
def put(y,x,at,g=1.):
    i=int(round(at*SR)); j=0
    if i<0: j=-i; i=0
    n=min(len(y)-i,len(x)-j)
    if n>0: y[i:i+n]+=g*x[j:j+n]
def fit(x,n): return np.pad(x,(0,max(0,n-len(x))))[:n]
def shape(x,curve):                                      # a filter by its curve over the frequencies
    n=len(x); m=1<<int(np.ceil(np.log2(n+2400))); f=np.fft.rfftfreq(m,1/SR); return np.fft.irfft(np.fft.rfft(x,m)*curve(np.maximum(f,1.)),m)[:n]
def low(fc,o=2): return lambda f:1/np.sqrt(1+(f/fc)**(2*o))
def high(fc,o=2): return lambda f:1/np.sqrt(1+(fc/f)**(2*o))
def bump(fc,q,g): return lambda f:1+(g-1)*np.exp(-.5*(np.log2(f/fc)*q)**2)
def both(*c):
    def k(f):
        r=1.
        for a in c: r=r*a(f)
        return r
    return k
def noise(sec): return rng.standard_normal(int(sec*SR))
def hall(x,sec=1.1,wet=.25,pre=.018,dark=3500.,tail=None):
    x=x.copy(); k=min(int(.06*SR),len(x)//4); x[-k:]*=.5+.5*np.cos(np.pi*np.arange(k)/k)             # nothing ends with a tick
    n=int(sec*1.3*SR); t=np.arange(n)/SR; r=rng.standard_normal(n)*np.exp(-6.9*t/sec); r[:int(.004*SR)]*=.2
    r=shape(r,both(low(dark,1),high(140,1))); r/=np.sqrt(np.sum(r*r)); L=len(x)+int((sec if tail is None else tail)*SR)+int(pre*SR)
    m=1<<int(np.ceil(np.log2(len(x)+n+1))); w=np.fft.irfft(np.fft.rfft(x,m)*np.fft.rfft(r,m),m); y=np.zeros(L); y[:len(x)]=x; put(y,w,pre,wet); return y
def fade(x,a=.002,b=.02):
    x=x.copy(); n=int(a*SR); m=int(b*SR); x[:n]*=np.linspace(0,1,n); x[-m:]*=np.linspace(1,0,m)**2; return x
def drive(x,g): return np.tanh(x*g)/np.tanh(g)
def loud(x):                                             # K weighting, loudest .4 s
    y=shape(x,both(high(60,2),lambda f:1+.58*1/(1+(1500/f)**4))); w=int(.4*SR); p=np.concatenate([[0],np.cumsum(y*y)]); h=int(.05*SR)
    e=max((p[min(i+w,len(y))]-p[i])/w for i in range(0,max(1,len(y)-w+1),h)); return -.691+10*np.log10(max(e,1e-12))
def save(name,x,lufs,round_=False):
    if not round_: x=fade(x)
    x=x*10**((lufs-loud(x))/20)
    top=np.max(np.abs(x))
    if top>.93: x=np.where(np.abs(x)>.55,np.sign(x)*(.55+.38*np.tanh((np.abs(x)-.55)/.38)),x)           # a round top instead of a crack
    m=len(x)
    if round_: X=np.fft.rfft(x); n=round(m/2); y=np.fft.irfft(X[:n//2+1],n)*n/m
    else: y=shape(x,low(10800,8))[::2]
    with wave.open(str(OUT/f'.{name}.new'),'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(24000); w.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes())
    (OUT/f'.{name}.new').replace(OUT/f'{name}.wav')
    print(f'{name:22} {len(y)/24000:6.2f} s  {loud(x):6.1f} LUFS  top {np.max(np.abs(y)):.2f}',flush=True)

# ---- strings, organ, lead
def string(f,sec,pick=.13,decay=2.2,bright=1.,n=26):
    t=T(sec); y=np.zeros(len(t))
    for h in range(1,n+1):
        if f*h>15000: break
        y+=np.sin(np.pi*h*pick)/h**(1.15/bright)*np.sin(TAU*f*h*(1+.00004*h*h)*t+h)*np.exp(-t*decay*(.6+.22*h))
    return y
def guitar(notes,sec,muted=False,gain=7.):
    y=sum(string(tone(k)*(1+rng.normal(0,.0008)),sec+.12,decay=9. if muted else 1.1,bright=1.1) for k in notes)
    t=T(sec+.12); y=y+.3*shape(noise(sec+.12),both(high(900),low(4500)))*np.exp(-t*220); env=np.minimum(1,np.maximum(0,(sec-t)/.03+1)); y=drive(shape(y,both(high(120),bump(800,1.5,1.6)))*env,gain)
    return shape(y*env**.5,both(high(95,2),low(4300,3),bump(2300,1.6,1.7),bump(420,1.8,.75)))
def bass(k,sec):
    t=T(sec+.05); env=np.minimum(1,np.maximum(0,(sec-t)/.02+1)); y=string(tone(k),sec+.05,pick=.2,decay=1.6,n=14)+.6*np.sin(TAU*tone(k)*t)*np.exp(-t*1.2)
    return shape(drive(y*env,1.6),both(low(1500,2),bump(700,2.,1.5)))+.05*shape(noise(sec+.05),both(high(1500),low(5000)))*np.exp(-t*160)
def organ(notes,sec):
    t=T(sec+.06); env=np.minimum(1,t/.012)*np.minimum(1,np.maximum(0,(sec-t)/.05+1)); y=np.zeros(len(t)); turn=np.sin(TAU*6.4*t)
    for k in notes:
        for h,a in((.5,.5),(1,1.),(1.5,.35),(2,.7),(3,.35),(4,.28),(6,.12),(8,.1)): y+=a*np.sin(TAU*tone(k)*h*t+.0011*TAU*tone(k)*h/6.4*turn*.9+h*k)
    return drive(y*env*(1+.16*np.sin(TAU*6.4*t+1.1))*.16,1.8)
def lead(line,beat):                                       # (note, eighths) one after the other, gliding, as if somebody plays it
    total=sum(l for _,l in line)*beat/2; t=T(total+.35); f=np.zeros(len(t)); env=np.zeros(len(t)); at=0.; last=None
    for k,l in line:
        s=l*beat/2; i,j=int(at*SR),int((at+s)*SR); u=np.arange(len(t)-i)/SR
        if k is not None:
            goal=tone(key(k)); f[i:]=goal if last is None else goal+(last-goal)*np.exp(-u/.012); last=goal
            hold=s*.93; e=np.minimum(1,u/.006)*np.where(u<hold,.72+.28*np.exp(-u*5),(.72+.28*np.exp(-hold*5))*np.exp(-(u-hold)/.03)); env[i:]=e
        at+=s
    f[f==0]=440.; vib=1+.006*np.sin(TAU*5.6*t)*np.clip(env,0,1); ph=np.cumsum(f*vib)/SR; y=np.zeros(len(t))
    for h in range(1,22): y+=(np.sin(np.pi*h*.27)/h**.95)*np.sin(TAU*h*ph)+.55*np.sin(np.pi*h*.27)/h**.95*np.sin(TAU*h*ph*1.0035)
    return shape(drive(y*env,2.4),both(high(250),low(5200,2),bump(1700,1.4,1.5)))
BAND='stadion_band'
def band(which=None):
    beat=60/112.; long=8*beat
    A=[[('E5',2),('G5',2),('E5',1),('D5',1),('C5',2),('D5',2),('E5',2),('G5',4)],[('A5',2),('G5',2),('E5',1),('D5',1),('C5',2),('D5',1),('E5',1),('D5',1),('C5',1),('A4',4)],
       [('C5',2),('F5',2),('A5',2),('G5',2),('F5',2),('E5',1),('F5',1),('C5',4)],[('D5',2),('G5',2),('B5',2),('A5',2),('G5',1),('A5',1),('G5',1),('E5',1),('D5',4)],
       [('G5',3),('E5',1),('C5',2),('E5',2),('G5',3),('A5',1),('G5',4)],[('A5',3),('C6',1),('A5',2),('G5',2),('E5',3),('G5',1),('A5',4)],
       [('A5',1),('A5',1),('G5',1),('F5',1),('A5',2),('C6',2),('A5',3),('G5',1),('F5',4)],[('B5',1),('B5',1),('A5',1),('G5',1),('B5',2),('D6',2),('C6',1),('B5',1),('A5',1),('G5',1),('D5',2),('G5',2)]]
    root=[36,33,29,31]; tri=[[60,64,67],[60,64,69],[60,65,69],[59,62,67]]
    for p in range(8):
        name=BAND+('' if p==0 else '_'+'abcdefgh'[p])
        if which and name not in which: continue
        r=root[p%4]; y=np.zeros(int((long+1.3)*SR)); g=np.zeros_like(y); o=np.zeros_like(y)
        walk=[0,0,7,0,12,0,7,5 if p%4==0 else 4 if p%4 in(2,3) else 3]
        for i in range(16):
            k=r+walk[i%8]; k=k if i<15 else {0:35,1:31,2:33,3:35}[p%4]
            put(y,bass(k+(0 if k>=31 else 12) if False else k,beat/2*.92),i*beat/2+rng.normal(0,.002),.95 if i%2==0 else .75)
        if p<4:                                            # the first time round: three and three and two, with air in between
            for b in range(2):
                for at,l in((0,3),(3,3),(6,2)): put(g,guitar([r+12,r+19,r+24],l*beat/2*.8),(b*8+at)*beat/2+rng.normal(0,.003),1.)
        else:                                              # the second time it drives on
            for i in range(16):
                strong=i in(0,6,8,14); put(g,guitar([r+12,r+19]+([r+24] if strong else []),beat/2*(1.6 if strong else .8),muted=not strong),i*beat/2+rng.normal(0,.003),1. if strong else .7)
        if p<4: put(o,organ(tri[p%4],long*.97),0,.8)
        else:
            for b in range(4): put(o,organ(tri[p%4],beat*.6),(b*2+1)*beat,1.); put(o,organ([k+12 for k in tri[p%4]],beat*.3),(b*2+1.5)*beat,.8)
        l=lead(A[p],beat); mix=y*.62; mix+=.30*g; mix[:len(o)]+=.34*o; put(mix,l,0,.26); put(mix,l,beat*.75,.05); mix=hall(mix,1.0,.13,tail=0.)
        save(name,mix[:int((long+1.05)*SR)],-17.5)

# ---- his drums
def kit(n):
    for v in range(3):
        s='' if v==0 else f'_{v+1}'; j=lambda a:1+rng.normal(0,a)
        if n in('stadion_d_bas','all'):
            t=T(.55); f=47*j(.01)+105*np.exp(-t/.022); y=np.sin(TAU*np.cumsum(f)/SR)*np.exp(-t/.13)+.35*shape(noise(.55),both(high(1800),low(6500)))*np.exp(-t/.004)*j(.1); y=drive(y,2.2); save('stadion_d_bas'+s,hall(y,.9,.10,dark=1400.,tail=.35),-13.)
        if n in('stadion_d_snaar','all'):
            t=T(.42); y=.8*np.sin(TAU*np.cumsum(188*j(.01)+70*np.exp(-t/.012))/SR)*np.exp(-t/.06)+.45*np.sin(TAU*331*j(.01)*t)*np.exp(-t/.045)
            y+=.85*shape(noise(.42),both(high(1300),low(9000),bump(4200,1.,1.5)))*(.65*np.exp(-t/.075)+.35*np.exp(-t/.018)); save('stadion_d_snaar'+s,hall(drive(y,1.7),.8,.17,dark=5000.,tail=.5),-13.5)
        if n in('stadion_d_hihat','all'):
            t=T(.16); y=sum(np.sign(np.sin(TAU*f*j(.004)*t+f)) for f in(2060,3070,3690,4120,5410,6200,8230)); y=shape(y+2.5*noise(.16),both(high(6800,4),low(13500,3)))*(np.exp(-t/.028)+.2*np.exp(-t/.07)); save('stadion_d_hihat'+s,hall(y,.5,.06,dark=9000.,tail=.15),-20.)
        for name,f0,d in(('stadion_d_tom1',147,.2),('stadion_d_tom2',92,.27)):
            if n in(name,'all'):
                t=T(.8); f=f0*j(.01)*(1+.5*np.exp(-t/.03)); ph=np.cumsum(f)/SR; y=np.sin(TAU*ph)*np.exp(-t/d)+.35*np.sin(TAU*1.59*ph)*np.exp(-t/(d*.5))+.16*np.sin(TAU*2.14*ph)*np.exp(-t/(d*.35))+.3*shape(noise(.8),both(high(700),low(5000)))*np.exp(-t/.009)
                save(name+s,hall(drive(y,1.6),1.,.16,dark=2500.,tail=.4),-14.)
        if n in('stadion_d_bekken','all'):
            t=T(2.4); fs=np.exp(rng.uniform(np.log(320),np.log(11500),150)); y=np.zeros(len(t))
            for f in fs: y+=np.sin(TAU*f*t+f)*np.exp(-t/(.25+900/(f+700)*rng.uniform(.6,1.3)))*(f/3000)**.25
            y=y/8+1.6*shape(noise(2.4),both(high(3500),low(12500)))*(np.exp(-t/.35)*.8+np.exp(-t/.03)); y=shape(y,high(420,2)); save('stadion_d_bekken'+s,hall(y,1.2,.1,dark=8000.,tail=.2),-17.)

# ---- the stand
def clap(v=0):
    y=np.zeros(int(.75*SR))
    for i in range(520):
        n=int(rng.uniform(.006,.016)*SR); t=np.arange(n*3)/SR; f=rng.uniform(700,2300); c=np.sin(TAU*f*t+rng.uniform(0,6))*np.exp(-t/(n/SR*.5))*.6+rng.standard_normal(n*3)*np.exp(-t/(n/SR*.33)); far=rng.uniform(0,1)**1.5
        put(y,c,.03+abs(rng.normal(0,.013))+far*.05,(1-.75*far)*rng.uniform(.4,1.))
    return hall(shape(y,both(high(420),low(5200,1),bump(1500,1.2,1.5))),1.3,.32,dark=3000.,tail=.35)
def drum(v=0):
    t=T(.9); f=(58+3*v)*(1+.5*np.exp(-t/.03)); ph=np.cumsum(f)/SR; y=np.sin(TAU*ph)*np.exp(-t/.24)+.55*np.sin(TAU*1.52*ph)*np.exp(-t/.15)+.3*np.sin(TAU*2.3*ph)*np.exp(-t/.08)+.35*shape(noise(.9),both(high(250),low(2600)))*np.exp(-t/.018)
    return hall(drive(y,1.9),1.5,.24,dark=1500.,tail=.4)
VOW={'a':((820,1.),(1280,.62),(2750,.25),(3700,.12)),'l':((350,.75),(1200,.13),(2700,.07),(3500,.04)),'oe':((340,1.),(820,.42),(2350,.06),(3300,.03)),'o':((520,1.),(930,.55),(2500,.08),(3400,.04))}
def gain(vowel,f,size): return sum(a/(1+((f/size-c)/(75+.055*c))**2) for c,a in VOW[vowel])+.012
def voices(notes,total,people,jit,spread,shout=False,wrap=False):
    """notes: (start, seconds, note, vowel). Everybody with a throat, a moment and an ear of their own."""
    n=int(total*SR); y=np.zeros(n+int(2.*SR))
    for p in range(people):
        child=rng.random()<.5; woman=not child and rng.random()<.5; octave=0 if child or woman else -12; size=1.22 if child else 1.1 if woman else .95; own=rng.normal(0,spread); far=rng.random(); late=rng.normal(0,jit); g=(1-.7*far)*rng.uniform(.6,1.)
        rough=rng.uniform(.0,.014); vibf=rng.uniform(4.6,6.2)
        for at,sec,k,vow in notes:
            s=sec+rng.normal(0,.02); t=T(max(.1,s)+.09); base=tone(k+octave)*2**((own+rng.normal(0,spread*.5))/1200)
            bend=(2**((rng.uniform(1.,3.)*np.exp(-t/.09)-(7.*np.clip((t-.32)/.5,0,1)**1.4))/12) if shout else 2**((-.9*np.exp(-t/.05))/12))
            f=base*bend*(1+.004*np.sin(TAU*vibf*t+p)+rough*np.interp(t,np.arange(0,t[-1]+.03,.02),rng.standard_normal(len(np.arange(0,t[-1]+.03,.02)))) ); ph=np.cumsum(f)/SR
            env=np.minimum(1,t/(.03 if shout else .05))*np.clip((s-t)/.09+1,0,1)*(np.exp(-t/.5) if shout else 1-.18*np.clip(t/s,0,1)); w=np.clip((t-.045)/.05,0,1); x=np.zeros(len(t))
            for h in range(1,int(min(34,7600/base))+1):
                a1=gain(vow,h*base,size)/h**.55; a0=gain('l',h*base,size)/h**.55 if not shout else a1
                x+=(a0*(1-w)+a1*w)*np.sin(TAU*h*ph+h*p)
            x=x*env+.05*shape(rng.standard_normal(len(t)),both(high(900),low(5000)))*env*(np.exp(-t/.05)*3+.4)
            put(y,x,max(0.,at+late+rng.normal(0,jit*.4)+.045*far),g)
    if wrap:
        r=hall(y,1.7,.42,dark=2600.,tail=0.); r=r[:len(y)]; z=r[:n].copy(); z[:len(r)-n]+=r[n:]; return z
    return hall(y,1.6,.40,dark=2600.,tail=.3)
def song():
    b=60/104.; L=[('E4',1),('G4',1),('G4',2),('A4',1),('G4',1),('E4',2),('E4',1),('G4',1),('A4',1),('B4',1),('C5',3),(None,1),('C5',1),('B4',1),('A4',2),('A4',1),('G4',1),('E4',2),('F4',1),('A4',1),('G4',1),('D4',1),('C4',3),(None,1)]
    at=0.; notes=[]
    for k,l in L:
        if k: notes.append((at*b,l*b*.9,key(k),'a'))
        at+=l
    assert at==32; return voices(notes,32*b,64,.035,16,wrap=True)

# ---- things
def ring(fs,sec,d,seed=0): t=T(sec); return sum(a*np.sin(TAU*f*t+f)*np.exp(-t/(d*(fs[0][0]/f)**.4)) for f,a in fs)
def clank(f,d=.12,sec=.6): return ring([(f,1.),(f*1.51,.7),(f*2.32,.6),(f*2.98,.4),(f*4.17,.35),(f*5.43,.2)],sec,d)+.6*shape(noise(sec),both(high(800),low(7000)))*np.exp(-T(sec)/.007)
def thud(f,d=.09,sec=.5): t=T(sec); return np.sin(TAU*np.cumsum(f*(1+.8*np.exp(-t/.015)))/SR)*np.exp(-t/d)
def crumple(sec,rate,d,lo=900,hi=6500):
    y=np.zeros(int((sec+.2)*SR)); at=0.
    while at<sec: at+=rng.exponential(1/rate); f=np.exp(rng.uniform(np.log(lo),np.log(hi))); u=rng.uniform(.004,.02); put(y,np.sin(TAU*f*T(u*5))*np.exp(-T(u*5)/u)+.7*rng.standard_normal(int(u*5*SR))*np.exp(-T(u*5)/(u*.4))[:int(u*5*SR)],at,np.exp(-at/d)*rng.uniform(.2,1.)**2)
    return y
def thing(n):
    if n=='stadion_schot':
        for v in range(3):
            t=T(.32); y=1.1*thud(78+6*v,.05,.32)+.55*thud(190+15*v,.022,.32)+.5*shape(noise(.32),both(high(500),low(3800),bump(1400,1.5,1.6)))*np.exp(-t/.009); save(n+('' if v==0 else f'_{v+1}'),hall(drive(y,2.),.7,.09,dark=2500.,tail=.15),-14.)
    if n=='stadion_net':
        for v in range(3):
            t=T(.75); y=shape(noise(.75),both(high(1700),low(8500)))*np.interp(t,[0,.03,.12,.3,.75],[0,1.,.45,.15,0])*(1+.6*np.sin(TAU*(26-14*t)*t+v)); y+=.35*fit(crumple(.45,60,.2,2500,7500),len(t)); save(n+('' if v==0 else f'_{v+1}'),y,-21.)
    if n=='stadion_hendel':
        y=np.zeros(int(2.*SR)); put(y,clank(310,.07),.0,.35); put(y,clank(176,.16,.9),.34,.9); put(y,thud(70,.12),.34,1.2); t=T(1.6); f=38+74*np.clip(t/1.2,0,1)**.7; ph=np.cumsum(f)/SR; hum=sum(np.sin(TAU*h*ph)/h**1.1 for h in(1,2,3,4,6,8))*np.interp(t,[0,.25,1.,1.6],[0,.35,.5,0]); put(y,hum,.4,.55); save(n,hall(drive(y,1.2),1.2,.2,tail=.3),-17.)
    if n=='stadion_licht':
        y=np.zeros(int(2.1*SR))
        for i,at in enumerate((0.,.46,.92,1.32)):
            put(y,thud(62+4*i,.1),at,1.); put(y,clank(420+37*i,.05,.4),at,.4); t=T(.7); put(y,(np.sin(TAU*100*t)+.6*np.sin(TAU*200*t)+.35*np.sin(TAU*300*t+1)+.2*np.sin(TAU*600*t))*np.interp(t,[0,.02,.2,.7],[0,.6,.25,0]),at+.015,.32)
        save(n,hall(drive(y,1.3),2.2,.36,dark=2500.,tail=.8),-16.)
    if n=='stadion_kaarten':
        for v in range(2):
            t=T(2.); e=np.interp(t,[0,.25,.6,1.2,2.],[0,.8,1.,.35,0]); y=shape(noise(2.),both(high(650),low(6000,1)))*e*.5; c=crumple(1.5,700,.8,900,5200); put(y,c,.12,.5); save(n+('' if v==0 else f'_{v+1}'),hall(y,1.2,.22,tail=.2),-20.)
    if n=='stadion_rollen':
        t=T(1.8); y=np.zeros(len(t))
        for i in range(9): a=rng.uniform(0,.45); u=np.clip(t-a,0,None); c=900+1700*np.exp(-u*1.6); y+=shape(noise(1.8),both(high(700),low(4200)))*np.interp(u,[0,.06,.4,1.2],[0,1.,.4,0])*(1+.85*np.sign(np.sin(TAU*np.cumsum(np.interp(u,[0,1.2],[34,13])+i)/SR))*np.exp(-u))
        save(n,hall(y,1.,.15,tail=.2),-20.)
    if n=='stadion_poortje':
        y=np.zeros(int(1.1*SR)); put(y,clank(640,.03,.3),0.,.6); put(y,thud(120,.03),0.,.5); put(y,clank(520,.045,.3),.15,.8); put(y,thud(95,.04),.15,.7); t=T(.8)
        put(y,(np.sin(TAU*1318.5*t)+.35*np.sin(TAU*2637*t))*np.exp(-t/.16)*np.minimum(1,t/.003),.24,.4); put(y,(np.sin(TAU*1760*t)+.35*np.sin(TAU*3520*t))*np.exp(-t/.2)*np.minimum(1,t/.003),.34,.4); save(n,hall(y,.6,.1,tail=.1),-21.)
    if n=='stadion_toeter':
        def blow(sec):
            t=T(sec+.35); e=np.minimum(1,t/.05)*np.clip((sec-t)/.12+1,0,1)*(1-.12*np.exp(-t/.09)); y=np.zeros(len(t))
            for f,a in((116.5,1.),(174.6,.8),(233.1,.75),(293.7,.45)):
                for d in(-.004,0,.0045): ph=TAU*f*(1+d)*(1-.03*np.exp(-t/.04)).cumsum()/SR; y+=a*sum(np.sin(h*ph)/h**.9 for h in range(1,17))
            return shape(drive(y*.14,2.)*e,both(high(80),low(3000,2),bump(900,1.2,1.6)))
        y=np.zeros(int(2.7*SR)); put(y,blow(.62),0.); put(y,blow(1.25),.86); save(n,hall(y,2.,.3,dark=2600.,tail=.7),-14.)
    if n=='stadion_plet':
        for v in range(3):
            y=np.zeros(int(1.5*SR)); put(y,thud(52+5*v,.16,.8),0.,1.4); c=crumple(.9,170,.28,350,5200); put(y,c,.01,1.2)
            for i in range(7): put(y,clank(rng.uniform(190,760),rng.uniform(.03,.1),.5),abs(rng.normal(0,.14)),rng.uniform(.15,.5))
            t=T(.5); put(y,np.sin(TAU*np.cumsum(420-500*t+60*np.sin(TAU*17*t))/SR)*np.exp(-t/.12)*np.minimum(1,t/.02),.3+.05*v,.28); save(n+('' if v==0 else f'_{v+1}'),hall(drive(y,1.5),1.1,.16,tail=.2),-13.5)
    if n=='stadion_schaats':
        for v in range(4):
            t=T(.55); s=(1200,1500,1050,1650)[v]; y=shape(noise(.55),both(high(s),low(9500),bump(s*2.4,2.2,2.6)))*np.interp(t,[0,.05,.2,.55],[0,.8,1.,0])*(1+.25*np.sin(TAU*61*t))+.25*fit(crumple(.3,120,.2,3000,8000),len(t)); save(n+('' if v==0 else f'_{v+1}'),y,-24.)
    if n=='stadion_slee':
        m=4*SR; X=np.fft.rfft(rng.standard_normal(m)); f=np.maximum(np.fft.rfftfreq(m,1/SR),1.); y=np.fft.irfft(X*both(high(60),low(900,1))(f),m); z=np.fft.irfft(np.fft.rfft(rng.standard_normal(m))*both(high(1500),low(6000))(f),m); t=np.arange(m)/SR
        y=y/np.std(y)*(1+.25*np.sin(TAU*3.25*t)+.18*np.sin(TAU*7.5*t+1))+.35*z/np.std(z)*(1+.4*np.sin(TAU*5.25*t)); save(n,y*.2,-19.,True)
if __name__=='__main__':
    OUT.mkdir(parents=True,exist_ok=True); want=sys.argv[1:]
    things=['stadion_schot','stadion_net','stadion_hendel','stadion_licht','stadion_kaarten','stadion_rollen','stadion_poortje','stadion_toeter','stadion_plet','stadion_schaats','stadion_slee']
    kits=['stadion_d_bas','stadion_d_snaar','stadion_d_hihat','stadion_d_tom1','stadion_d_tom2','stadion_d_bekken']
    on=lambda n:not want or n in want or any(n.startswith(w) for w in want)
    import zlib
    def fresh(n):                                          # every sound its own dice, so that one of them can be made again without the others
        global rng; rng=np.random.default_rng(zlib.crc32(n.encode()))
    for n in things:
        if on(n): fresh(n); thing(n)
    for n in kits:
        if on(n): fresh(n); kit(n)
    if on('stadion_klap'):
        for v in range(3): fresh(f'klap{v}'); save('stadion_klap'+('' if v==0 else f'_{v+1}'),clap(v),-15.)
    if on('stadion_trom'):
        for v in range(2): fresh(f'trom{v}'); save('stadion_trom'+('' if v==0 else f'_{v+1}'),drum(v),-13.)
    if on('stadion_hoe'):
        for v in range(2): fresh(f'hoe{v}'); save('stadion_hoe'+('' if v==0 else f'_{v+1}'),voices([(.03,.5,64,'oe' if v==0 else 'o')],1.1,130,.03,220,shout=True)[:int(1.9*SR)],-14.)
    if on('stadion_zang'): fresh('zang'); save('stadion_zang',song(),-17.,True)
    if on(BAND) or any(w.startswith(BAND) for w in want): fresh('band'); band([w for w in want if w.startswith(BAND+'_')] or None)
