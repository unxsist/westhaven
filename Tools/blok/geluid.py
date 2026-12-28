#!/usr/bin/env python3
"""The sounds of the island of blocks, made from numbers: every kind of stuff its own for taking away and for putting down, a few of each. geluid.py -> Art/Sounds/blok_*.wav (32 kHz, one channel).
Taking away: it lets go, breaks and crumbles. Putting down: one short, soft and full thud of the same stuff, a little lower. Nothing sharp: a child does this a thousand times."""
import os,wave
import numpy as np
SR=32000; UIT=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))+'/Art/Sounds'; os.makedirs(UIT,exist_ok=True)
def band(x,lo,hi):
    X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); X*=1/(1+(lo/np.maximum(f,1))**4)*1/(1+(f/hi)**4); return np.fft.irfft(X,len(x))
def env(n,aan,uit): t=np.arange(n)/SR; return np.minimum(1,t/max(aan,1e-4))*np.exp(-t/uit)
class Maker:
    def __init__(s,zaad): s.r=np.random.default_rng(zaad); s.x=np.zeros(int(SR*1.6))
    def bij(s,y,t=0.,hard=1.): a=int(t*SR); n=min(len(y),len(s.x)-a); s.x[a:a+n]+=y[:n]*hard; return s
    def ruis(s,t,duur,lo,hi,hard=1.,aan=.001): n=int(SR*min(1.2,duur*7)); y=band(s.r.standard_normal(n),lo,hi); y/=np.abs(y).max()+1e-9; return s.bij(y*env(n,aan,duur),t,hard)
    def toon(s,t,f,duur,hard=1.,naar=None,aan=.0008):
        n=int(SR*min(1.5,duur*7)); q=np.arange(n)/SR; fr=f if naar is None else f+(naar-f)*(1-np.exp(-q/duur*1.6)); return s.bij(np.sin(2*np.pi*np.cumsum(np.broadcast_to(fr,n))/SR+s.r.random()*6)*env(n,aan,duur),t,hard)
    def korrels(s,t,n,over,duur,lo,hi,hard=1.):      # many small crackles that thin out
        for _ in range(n): u=s.r.random()**1.8*over; s.ruis(t+u,duur*s.r.uniform(.5,1.6),lo*s.r.uniform(.8,1.3),hi*s.r.uniform(.7,1.2),hard*s.r.uniform(.3,1.)*(1-.6*u/over))
        return s
    def klaar(s,naam,piek=.55):
        x=band(s.x,45,13500); x=np.tanh(x/np.abs(x).max()*1.25)/np.tanh(1.25)*piek; stil=np.nonzero(np.abs(x)>.0016)[0]; x=x[:min(len(x),stil[-1]+400)]; x[-300:]*=np.linspace(1,0,300)
        with wave.open(f'{UIT}/{naam}.wav','wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes())
def plop(m,f=230,hard=.6): m.toon(0,f,.035,hard,f*.5)
def weg(k,m):
    if k=='gras': plop(m,210,.5); m.korrels(0,14,.16,.012,900,5200,.5); m.ruis(0,.045,500,2600,.5)
    if k=='aarde': plop(m,170,.7); m.korrels(0,16,.17,.014,300,2200,.6); m.ruis(0,.05,180,1100,.6)
    if k=='steen': plop(m,190,.55); [m.toon(0,f*m.r.uniform(.96,1.04),.022,.22) for f in(640,1130,1720,2480)]; m.korrels(.01,13,.19,.007,1200,5600,.55); m.ruis(0,.02,500,3600,.6)
    if k=='zand': m.ruis(0,.085,900,6200,.55,.006); m.korrels(0,22,.2,.010,1500,7000,.3); plop(m,150,.4)
    if k=='sneeuw': m.korrels(0,26,.15,.009,700,3300,.55); m.ruis(0,.05,400,1900,.5,.004); plop(m,160,.35)
    if k=='hout': [m.toon(0,f*m.r.uniform(.96,1.04),d,h) for f,d,h in((185,.06,.7),(395,.05,.5),(720,.035,.32),(1240,.02,.2))]; m.korrels(.02,8,.12,.008,900,4200,.4); m.ruis(0,.012,800,4500,.5)
    if k=='glas': [m.toon(m.r.random()*.05,f*m.r.uniform(.9,1.1),d,h) for f,d,h in((1850,.09,.3),(2700,.10,.32),(3650,.12,.26),(4900,.09,.18),(6100,.07,.12))]; m.korrels(.01,14,.24,.006,3000,9000,.30); plop(m,260,.35)
    if k=='kristal':
        g=[1046.5,1318.5,1568,2093,2637]; i=int(m.r.integers(3)); [m.toon(.028*n,g[i+n],.26,.30/(1+.25*n)) for n in range(3)]; [m.toon(.028*n,g[i+n]*2.76,.09,.08) for n in range(3)]; m.korrels(.01,8,.2,.006,3500,9000,.16); plop(m,300,.3)
    if k=='blad': m.korrels(0,24,.19,.013,1700,7500,.42); m.ruis(0,.06,1500,6000,.38,.008); plop(m,240,.25)
    if k=='zacht': plop(m,200,.8); m.ruis(0,.05,150,900,.7,.003); m.toon(0,320,.03,.3,170)
    if k=='water': [m.toon(.04*n+m.r.random()*.02,m.r.uniform(420,760),.035,.45,m.r.uniform(900,1500)) for n in range(4)]; m.ruis(0,.08,500,2600,.25,.01)
def zet(k,m):
    f={'gras':150,'aarde':125,'steen':165,'zand':120,'sneeuw':135,'hout':210,'glas':330,'kristal':420,'blad':170,'zacht':130,'water':280}[k]*m.r.uniform(.96,1.04); m.toon(0,f*1.5,.045,.9,f)
    if k=='gras': m.korrels(0,5,.05,.010,900,4200,.35)
    if k=='aarde': m.ruis(0,.03,180,1200,.6)
    if k=='steen': [m.toon(0,q*m.r.uniform(.96,1.04),.018,.2) for q in(580,1010,1590)]; m.ruis(0,.012,500,3000,.55)
    if k=='zand': m.ruis(0,.045,900,5200,.4,.003)
    if k=='sneeuw': m.korrels(0,9,.06,.009,700,3000,.5)
    if k=='hout': [m.toon(0,q*m.r.uniform(.97,1.03),d,h) for q,d,h in((420,.045,.5),(760,.03,.3))]; m.ruis(0,.008,900,4200,.4)
    if k=='glas': [m.toon(0,q*m.r.uniform(.97,1.03),.05,.22) for q in(1500,2350,3300)]
    if k=='kristal': g=[784,1046.5,1174.7][int(m.r.integers(3))]; m.toon(0,g,.22,.5); m.toon(0,g*2.76,.07,.12); m.toon(.02,g*1.5,.18,.25)
    if k=='blad': m.korrels(0,8,.07,.011,1700,6500,.4)
    if k=='zacht': m.ruis(0,.04,120,700,.7,.004)
    if k=='water': m.toon(.02,520,.05,.6,1100)
K=['gras','aarde','steen','zand','sneeuw','hout','glas','kristal','blad','zacht','water']; tel=0
for i,k in enumerate(K):
    for n in range(4):
        for j,(w,f) in enumerate((('weg',weg),('zet',zet))): m=Maker(1000*i+10*n+j); f(k,m); m.klaar(f'blok_{k}_{w}'+(f'_{n+1}' if n else ''),{'glas':.42,'kristal':.42,'steen':.5}.get(k,.55)); tel+=1
m=Maker(1); [m.toon(.09*n,g,.42,.4) or m.toon(.09*n,g*2,.2,.12) for n,g in enumerate((523.3,659.3,784,1046.5,1318.5))]; [m.toon(0,q,.05,.5) for q in(180,390,700)]; m.korrels(.3,18,.6,.006,4000,9500,.10); m.klaar('blok_kist',.6)
m=Maker(2); m.toon(0,190,.05,.7,150); m.toon(.075,165,.05,.6,130); m.klaar('blok_kan',.4)
m=Maker(3); m.ruis(0,.24,1800,9000,.7,.02); m.korrels(0,26,.4,.010,900,5000,.3); m.toon(0,300,.12,.5,620); m.klaar('blok_sis',.5)
m=Maker(4); t=np.arange(int(SR*.5))/SR; m.bij(np.sin(2*np.pi*np.cumsum(170+330*np.minimum(1,t/.16)+38*np.sin(2*np.pi*17*t)*np.exp(-t/.14))/SR)*env(len(t),.003,.12),0,.8); m.klaar('blok_veer',.5)
m=Maker(5); t=np.arange(int(SR*1.25))/SR; g=np.sin(np.pi*np.minimum(1,t/1.2))**1.5
for n,f in enumerate((261.6,392,523.3,784,1046.5)): m.bij(np.sin(2*np.pi*np.cumsum(f*(1+.35*np.minimum(1,t/1.0)+.012*np.sin(2*np.pi*(5+n)*t)))/SR)*g,0,.24/(1+.35*n))
m.bij(band(m.r.standard_normal(len(t)),900,6000)*g*.22,0,1.); m.korrels(.5,20,.6,.006,4000,9500,.12); m.klaar('blok_poort',.5)
m=Maker(6); m.toon(0,880,.018,.5,760); m.ruis(0,.004,1500,6000,.35); m.klaar('blok_tik',.35)
# ---- The block car and the block robot: motors that hum, plates that click, feet of a few tonnes that never hurt an ear.
def lang(zaad,duur): m=Maker(zaad); m.x=np.zeros(int(SR*duur)); return m
def motor(m,t,duur,f0,f1,hard=.2,hoog=2600):          # a little motor that runs up or down
    n=int(SR*duur); q=np.arange(n)/SR; f=f0+(f1-f0)*(q/duur)**1.2; ph=2*np.pi*np.cumsum(f*(1+.02*np.sin(2*np.pi*23*q)))/SR; y=sum(np.sin(k*ph)/k for k in(1,2,3,5,7)); y=band(y,140,hoog)*np.minimum(1,q/.03)*np.minimum(1,(duur-q)/.05); return m.bij(y/np.abs(y).max(),t,hard)
def klik(m,t,f=1.,hard=.6): [m.toon(t,q*f*m.r.uniform(.97,1.03),d,h*hard) for q,d,h in((150,.05,.9),(430,.035,.5),(980,.02,.28),(1730,.012,.16))]; m.ruis(t,.010,600,3800,.35*hard); return m
def bons(m,t,f=70,hard=1.,duur=.10): m.toon(t,f*1.7,duur,hard,f); m.ruis(t,.03,90,700,.5*hard); m.toon(t,f*3.1,.03,.25*hard,f*2.2); return m
m=lang(11,2.4); [motor(m,.05+.45*n,.42,95+38*n,150+55*n,.20) for n in range(4)]; [klik(m,t,1.+.09*n,.62) for n,t in enumerate((.10,.33,.55,.78,1.02,1.26,1.48))]; bons(m,1.80,82,.8,.08); [m.toon(1.84+.05*n,g,.24,.28) for n,g in enumerate((523.3,659.3,784,1046.5))]; m.klaar('robot_vouw',.55)
m=lang(12,2.4); [motor(m,.05+.45*n,.42,330-55*n,250-45*n,.20) for n in range(4)]; [klik(m,t,1.6-.09*n,.62) for n,t in enumerate((.12,.36,.60,.86,1.10,1.36,1.58))]; bons(m,1.82,95,.8,.07); [m.toon(1.86+.05*n,g,.20,.26) for n,g in enumerate((784,659.3,523.3))]; m.klaar('robot_auto',.55)
for n in range(3): m=Maker(20+n); bons(m,.045,66*m.r.uniform(.95,1.06),1.,.075); motor(m,0,.13,170+18*n,120,.10); klik(m,.05,.8,.16); m.klaar('robot_stap'+(f'_{n+1}' if n else ''),.50)
m=lang(30,1.6); bons(m,0,48,1.,.17); [klik(m,.02+.05*n,.8+.1*n,.3/(1+n)) for n in range(4)]; m.korrels(.02,14,.3,.014,300,1900,.25); m.klaar('robot_neer',.62)
m=Maker(31); motor(m,0,.20,120,420,.30,3400); m.ruis(.03,.14,350,3000,.35,.05); m.toon(.02,150,.10,.5,360); m.klaar('robot_spring',.50)
m=Maker(32); m.ruis(0,.05,500,2600,.3,.05); bons(m,.10,74,1.,.09); klik(m,.10,.9,.45); m.klaar('robot_stomp',.55)
def piep(m,t,f,naar,duur=.13,hard=.6): n=int(SR*duur); q=np.arange(n)/SR; ph=2*np.pi*np.cumsum(f+(naar-f)*q/duur+5*np.sin(2*np.pi*28*q))/SR; y=(np.sin(ph)+.35*np.sin(2*ph)+.12*np.sin(3*ph))*np.minimum(1,q/.012)*np.minimum(1,(duur-q)/.03); m.bij(y,t,hard)
m=Maker(33); piep(m,0,370,345); piep(m,.20,290,262,.20); motor(m,0,.42,130,110,.06); m.klaar('robot_nee',.42)
m=Maker(34); piep(m,0,523,560,.09); piep(m,.12,659,690,.09); piep(m,.24,784,900,.17); m.klaar('robot_hoi',.42)
m=Maker(35); motor(m,0,.24,210,320,.22); klik(m,.24,1.2,.5); m.klaar('robot_pak',.45)
m=Maker(36); m.ruis(0,.11,400,2800,.6,.07); motor(m,0,.14,240,420,.14); m.klaar('robot_gooi',.45)
SLAG=1/2.05; m=lang(37,8*SLAG)                       # eight beats, and round again
for n in range(16):
    t=n*SLAG/2
    if n%4==0 or n==14: bons(m,t,58,.85,.075)
    if n%4==2: m.ruis(t,.045,900,5200,.42); klik(m,t,1.5,.18)
    m.ruis(t,.014 if n%2 else .022,5000,9500,.10 if n%2 else .06)
    b=(98,0,98,130.8,0,146.8,130.8,0,98,0,116.5,130.8,0,87.3,98,0)[n]
    if b: motor(m,t,SLAG*.42,b,b,.20,900)
    g=(0,784,0,0,1046.5,0,932.3,784,0,0,698.5,784,0,587.3,0,0)[n]
    if g: piep(m,t,g,g*1.01,.11,.20)
x=np.tanh(m.x/np.abs(m.x).max()*1.3)/np.tanh(1.3)*.46; x[-200:]*=np.linspace(1,0,200)
with wave.open(f'{UIT}/robot_dans.wav','wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes())
for n in range(2): m=Maker(40+n); m.toon(0,523.3,.11,.7); m.toon(0,523.3*3.93,.03,.16); m.toon(0,180,.03,.4,130); m.ruis(0,.006,900,4000,.2); m.x=m.x[:int(SR*.6)]; m.klaar('weg_leg'+(f'_{n+1}' if n else ''),.36)
# He becomes a figure of blocks: a run of small wooden knocks upwards, and a soft spring at the end.
m=Maker(50); L=[392,440,523.3,587.3,659.3,784]; [(m.toon(.042*n,g,.05,.55),m.toon(.042*n,g*2.9,.018,.16),m.ruis(.042*n,.006,900,4200,.22)) for n,g in enumerate(L)]; t=np.arange(int(SR*.3))/SR; m.bij(np.sin(2*np.pi*np.cumsum(330+260*np.minimum(1,t/.1)+26*np.sin(2*np.pi*15*t)*np.exp(-t/.12))/SR)*env(len(t),.004,.09),.24,.45); m.klaar('blok_mens',.46)
# Bouwbot: a small voice, higher and rounder than that of the large robot.
m=Maker(51); piep(m,0,784,1046,.09,.5); piep(m,.13,880,830,.07,.4); piep(m,.22,988,1319,.15,.55); m.klaar('bot_hoi',.36)
m=Maker(52); piep(m,0,880,988,.07,.5); piep(m,.10,1175,1319,.12,.55); m.klaar('bot_ja',.36)
m=Maker(53); piep(m,0,622,587,.10,.5); piep(m,.15,523,466,.17,.5); m.klaar('bot_nee',.34)
m=Maker(54); [(m.toon(q,g,.22,.42),m.toon(q,g*2,.10,.14),m.toon(q,g*3.9,.03,.06)) for q,g in((0,523.3),(.11,659.3),(.22,784),(.36,1046.5),(.36,784),(.36,659.3))]; piep(m,.52,1046,1568,.16,.22); m.korrels(.36,16,.5,.006,4000,9500,.10); m.klaar('bot_klaar',.52)
m=Maker(55); [(m.toon(.10*n,g,.30,.40),m.toon(.10*n,g*2.76,.07,.05)) for n,g in enumerate((659.3,784,988,1319))]; m.korrels(.1,14,.5,.006,4500,9500,.07); m.klaar('bot_bloem',.42)
# The people of the village: no words, a friendly hum with an open mouth. A buzzing voice through the hollows of a throat.
def stem(m,t,tonen,duur,klinker,hard):
    n=int(SR*duur); u=np.arange(n)/SR; x=np.interp(u,np.linspace(0,duur,len(tonen)),tonen)*(1+.012*np.sin(2*np.pi*5.5*u)); f=np.cumsum(x)/SR; b=sum(np.sin(2*np.pi*k*f)/k**1.15 for k in range(1,22)); X=np.fft.rfft(b); q=np.fft.rfftfreq(n,1/SR); g=sum(h*np.exp(-((q-c)/w)**2) for c,w,h in klinker)+.02; y=np.fft.irfft(X*g,n); y/=abs(y).max()+1e-9; m.bij(y*np.minimum(1,u/.03)*np.minimum(1,(duur-u)/.07),t,hard)
OO=((430,130,1.),(900,160,.5),(2400,300,.10)); II=((330,110,1.),(2150,260,.45),(2900,300,.2)); AA=((760,170,1.),(1250,200,.6),(2600,300,.14)); MM=((260,90,1.),(1100,200,.06))
m=Maker(56); stem(m,0,[196,248],.17,AA,.55); stem(m,.15,[262,214],.24,II,.5); m.klaar('blok_hoi',.40)
m=Maker(57); stem(m,0,[180,196],.13,MM,.5); stem(m,.17,[232,190,176],.27,AA,.5); m.klaar('blok_ja',.38)
for a,(b,c) in enumerate(((0,.17),(.21,.15))):
    pass
m=Maker(58); u=np.arange(int(SR*.42))/SR; r=band(m.r.normal(0,1,len(u)),160,1500); g=(np.maximum(0,np.sin(2*np.pi*(38-9*u)*u))**3)*(np.exp(-((u-.10)/.065)**2)+.8*np.exp(-((u-.29)/.06)**2)); m.bij(r*g,0,.9); m.bij(np.sin(2*np.pi*np.cumsum(150+40*np.sin(2*np.pi*3*u))/SR)*g,0,.45); m.klaar('blok_knor',.42)
# The block that goes boom: it shivers quicker and quicker, and then a soft thick thump, a paper horn and paper snow.
m=Maker(59); t=0.; n=0
while t<1.55: m.toon(t,330*2**(t*.62),.045,.42); m.toon(t,990*2**(t*.62),.02,.12); t+=.20-.095*t; n+=1
m.klaar('blok_tril',.40)
m=Maker(60); u=np.arange(int(SR*.9))/SR; m.bij(np.sin(2*np.pi*np.cumsum(46+96*np.exp(-u/.055))/SR)*env(len(u),.003,.19),0,1.); m.bij(band(m.r.normal(0,1,len(u)),60,1100)*env(len(u),.002,.10),0,.55); h=np.arange(int(SR*.46))/SR; f=np.cumsum(430+190*np.minimum(1,h/.16)-60*np.maximum(0,(h-.3)/.16))/SR; m.bij(sum(np.sin(2*np.pi*k*f)/k for k in range(1,9))*np.minimum(1,h/.02)*np.minimum(1,(.46-h)/.09)*(.75+.25*np.sin(2*np.pi*31*h)),.10,.17); m.korrels(.05,46,1.1,.006,3500,9500,.10); m.klaar('blok_boem',.72)
# The mine cart: its wheels over a joint in the rails (twice, for two axles), its bell, and the buffer.
m=Maker(61)
for t,h in ((0,.6),(.075,.5)): m.toon(t,176,.05,h); m.toon(t,1240,.018,.20*h); m.toon(t,2130,.012,.14*h); m.ruis(t,.02,300,2600,.28*h)
u=np.arange(int(SR*.24))/SR; m.bij(band(m.r.normal(0,1,len(u)),180,900)*np.sin(np.pi*u/.24)**2,0,.12); m.klaar('kar_rol',.34)
m=Maker(62); [(m.toon(t,1568,.34,.40),m.toon(t,1568*2.76,.10,.10),m.toon(t,1568*1.5,.2,.07)) for t in (0,.16)]; m.klaar('kar_bel',.36)
m=Maker(63); m.toon(0,120,.11,.8,.5*120); m.ruis(0,.05,200,1800,.4); m.toon(.01,860,.09,.16); m.toon(.015,1330,.06,.10); m.klaar('kar_stoot',.44)
print(tel+6+15+6+5+3,'sounds in',UIT)
