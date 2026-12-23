"""The Christmas music and two sounds, made here from nothing but sums: a music box, a harp, soft strings and sleigh bells.
The four songs are older than anybody's rights: Jingle Bells (J. Pierpont, 1857), O dennenboom (E. Anschütz, 1824, on an old tune),
We wish you a merry Christmas (English, traditional) and Stille nacht (F. X. Gruber, 1818). The arrangement is ours.

    python Tools/kerst/muziek.py        writes Art/Sounds/mu_kerst.wav (stereo, seamless), sleigh_bells.wav (loop) and snow_step.wav
"""
import wave
from pathlib import Path
import numpy as np
RATE=24000; out=Path(__file__).resolve().parents[2]/'Art/Sounds'; out.mkdir(parents=True,exist_ok=True); luck=np.random.default_rng(24)

STEP={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def note(s): return 12*(int(s[-1])+1)+STEP[s[0]]+(1 if '#' in s else -1 if 'b' in s else 0)
def hertz(n): return 440.*2.**((n-69)/12)
def song(text): # 'E5 1, G5 .5': notes and beats; - is a rest
    r=[]
    for t in text.replace('|',' ').split(','):
        t=t.split()
        if t: r.append((None if t[0]=='-' else note(t[0]),float(t[1])))
    return r
CHORD={'C':(0,4,7),'F':(5,9,12),'G':(7,11,14),'G7':(7,11,17),'C7':(0,4,10),'D7':(2,6,12),'Dm':(2,5,9),'Gm':(7,10,14),'Bb':(10,14,17),'A7':(9,13,19),'Am':(9,12,16)}

# name, beats in a bar, beats a minute, tune, chords (one a bar; a+b is half and half), sleigh bells, lift of the strings
SONGS=[
('Jingle',4,172,"""E5 1,E5 1,E5 2,| E5 1,E5 1,E5 2,| E5 1,G5 1,C5 1.5,D5 .5,| E5 4,| F5 1,F5 1,F5 1.5,F5 .5,| F5 1,E5 1,E5 1,E5 .5,E5 .5,| E5 1,D5 1,D5 1,E5 1,| D5 2,G5 2,|
  E5 1,E5 1,E5 2,| E5 1,E5 1,E5 2,| E5 1,G5 1,C5 1.5,D5 .5,| E5 4,| F5 1,F5 1,F5 1.5,F5 .5,| F5 1,E5 1,E5 1,E5 .5,E5 .5,| G5 1,G5 1,F5 1,D5 1,| C5 4,| - 4""",
  'C C C C F C D7 G C C C C F C G7 C C',1.,.5),
('Dennenboom',3,112,"""C5 .5,| F5 .75,F5 .25,F5 1,G5 1,| A5 .75,A5 .25,A5 1.5,A5 .5,| G5 .5,A5 .5,Bb5 1,E5 1,| G5 1,F5 1,- .5,C6 .5,|
  C6 .5,A5 .5,D6 1.5,C6 .5,| C6 .5,Bb5 .5,Bb5 1.5,Bb5 .5,| Bb5 .5,G5 .5,C6 1.5,Bb5 .5,| Bb5 .5,A5 .5,A5 1,- .5,C5 .5,|
  F5 .75,F5 .25,F5 1,G5 1,| A5 .75,A5 .25,A5 1.5,A5 .5,| G5 .5,A5 .5,Bb5 1,E5 1,| G5 1,F5 1.5,- .5""",
  'F F Gm+C7 F F C7 C7 F F F Gm+C7 F',0.,.9),
('Wensen',3,160,"""C5 1,| F5 1,F5 .5,G5 .5,F5 .5,E5 .5,| D5 1,D5 1,D5 1,| G5 1,G5 .5,A5 .5,G5 .5,F5 .5,| E5 1,C5 1,C5 1,| A5 1,A5 .5,Bb5 .5,A5 .5,G5 .5,| F5 1,D5 1,C5 .5,C5 .5,| D5 1,G5 1,E5 1,| F5 2,C5 1,|
  F5 1,F5 1,F5 1,| E5 2,E5 1,| F5 1,E5 1,D5 1,| C5 2,G5 1,| A5 1,G5 1,F5 1,| C6 1,C5 1,C5 .5,C5 .5,| D5 1,G5 1,E5 1,| F5 2,- 1,| - 3""",
  'F Bb G7 C A7 Dm Gm+C7 F F C G7 C F F Gm+C7 F F',.8,.6),
('Stille',3,92,"""G5 1.5,A5 .5,G5 1,| E5 3,| G5 1.5,A5 .5,G5 1,| E5 3,| D6 2,D6 1,| B5 3,| C6 2,C6 1,| G5 3,| A5 2,A5 1,| C6 1.5,B5 .5,A5 1,| G5 1.5,A5 .5,G5 1,| E5 3,|
  A5 2,A5 1,| C6 1.5,B5 .5,A5 1,| G5 1.5,A5 .5,G5 1,| E5 3,| D6 2,D6 1,| F6 1.5,D6 .5,B5 1,| C6 3,| E6 3,| C6 1,G5 1,E5 1,| G5 1.5,F5 .5,D5 1,| C5 3,| - 3""",
  'C C C C G G7 C C F F C C F F C C G G7 C C C G7 C C',0.,1.3)]

length=0.; plan=[]
for name,beats,speed,tune,chords,bells,strings in SONGS:
    tune=song(tune); chords=chords.split(); beat=60./speed; whole=sum(b for _,b in tune); lead=round(whole-len(chords)*beats,3)
    assert abs(lead-(1. if name=='Wensen' else .5 if name=='Dennenboom' else 0.))<1e-6,(name,whole,len(chords)*beats)
    plan.append((name,beats,beat,tune,chords,bells,strings,length,lead)); length+=whole*beat+(.25 if name!='Stille' else .4)
N=int(length*RATE); dry=np.zeros((2,N)); wet=np.zeros((2,N))

def put(buf,at,x,gain,pan): # the end runs on into the beginning: that is what makes the loop seamless
    i=(int(at*RATE)+np.arange(len(x)))%N; a=(pan+1)*np.pi/4
    np.add.at(buf[0],i,x*gain*np.cos(a)); np.add.at(buf[1],i,x*gain*np.sin(a))
def soft(n,k): e=np.ones(n); e[:k]=np.sin(np.linspace(0,np.pi/2,k)); return e
def box(n,loud): # one tooth of a music box
    f=hertz(n); t=np.arange(int(RATE*2.6))/RATE; tail=(330./f)**.35; x=np.zeros_like(t)
    for part,much,fade in ((1,1.,1.15),(1.0022,.45,1.0),(2.001,.20,.5),(3.01,.10,.22),(4.03,.13,.10),(6.27,.06,.045)):
        if f*part<11000: x+=much*np.sin(2*np.pi*f*part*t+luck.uniform(0,6.28))*np.exp(-t/(fade*tail))
    return x*soft(len(t),40)*np.minimum(1,(t[-1]-t)*8)*loud
def harp(n,loud):
    f=hertz(n); t=np.arange(int(RATE*2.2))/RATE; x=np.zeros_like(t)
    for k in range(1,9):
        if f*k<10000: x+=np.sin(2*np.pi*f*k*(1+.0002*k*k)*t)*np.exp(-t*(1.3+.75*k)*(f/200)**.35)/k**1.45*np.sin(np.pi*k*.21)
    return x*soft(len(t),70)*np.minimum(1,(t[-1]-t)*6)*loud
def bow(n,seconds,loud,side): # strings far away: three players who are not quite together
    f=hertz(n); long=seconds+.9; t=np.arange(int(RATE*long))/RATE; x=np.zeros_like(t)
    for d in (-.0021,.0004,.0026):
        turn=2*np.pi*f*(1+d+side*.0007)*t+.012*f/60*np.sin(2*np.pi*(4.6+300*abs(d))*t+luck.uniform(0,6.28))+luck.uniform(0,6.28)
        for k in range(1,7): x+=np.sin(turn*k)/k**1.9
    return x/3*np.clip(t/.55,0,1)**1.3*np.clip((long-t)/.9,0,1)**1.5*loud
def jingle(loud,small=1.): # a handful of little bells, shaken once
    t=np.arange(int(RATE*.42))/RATE; x=np.zeros_like(t)
    for b in range(11):
        at=max(0.,luck.normal(.012,.009)); base=luck.uniform(3300,6800)*small; s=np.clip(t-at,0,None); on=t>=at
        for part,much in ((1,1.),(1.52,.6),(2.03,.35)):
            if base*part<11600: x+=on*much*luck.uniform(.4,1)*np.sin(2*np.pi*base*part*s)*np.exp(-s/luck.uniform(.035,.11))
    return x/11*loud

for name,beats,beat,tune,chords,bells,strings,start,lead in plan:
    at=start; pos=-lead
    for n,b in tune:
        if n is not None:
            strong=1. if abs(pos%beats)<1e-6 else .86 if abs(pos%1)<1e-6 else .74
            when=at+abs(luck.normal(0,.004)); put(wet,when,box(n,strong),.30,-.16+(n-72)*.012); put(wet,when+.004,box(n+12,strong),.055,.30)
            if b>=2: put(wet,when+beat*.5,box(n+7 if (n+7)%12 in (0,2,4,5,7,9,11,10) else n+12,.5),.05,.5)
        at+=b*beat; pos+=b
    first=start+lead*beat
    for k,c in enumerate(chords):
        halves=c.split('+'); share=beats/len(halves); last=k==len(chords)-1
        for h,one in enumerate(halves):
            a=first+(k*beats+h*share)*beat; tones=[48+x for x in CHORD[one]]; low=tones[0] if tones[0]<=55 else tones[0]-12
            put(wet,a,harp(low-12,1.),.20,-.1)
            for side,n in ((-.65,tones[0]+(12 if tones[0]<52 else 0)),(.65,tones[1]+(12 if tones[1]<55 else 0)),(-.25,tones[2]+(12 if tones[2]<57 else 0)),(.3,low)): put(wet,a-.08,bow(n,share*beat,1.,side),.040*strings,side)
            if last: continue
            up=[tones[0]+12,tones[1]+12,tones[2]+12,tones[1]+12]
            if name=='Jingle': hits=[(1,(up[0],up[1],up[2])),(3,(up[0],up[1],up[2]))]
            elif name=='Wensen': hits=[(b,(up[0],up[1],up[2])) for b in range(1,int(share))] if share>1.6 else []
            else: hits=[(b*.5,(up[(b-1)%4],)) for b in range(1,int(share*2))]
            for b,tones2 in hits:
                for j,n in enumerate(tones2): put(wet,a+b*beat+j*.012+abs(luck.normal(0,.004)),harp(n,.8 if len(tones2)>1 else 1.),.105 if len(tones2)>1 else .15,.35)
        if bells and k<len(chords)-1:
            for b in range(beats*2 if name=='Jingle' else beats): # the sleigh trots along
                b2=b*.5 if name=='Jingle' else b; put(wet,first+(k*beats+b2)*beat+luck.normal(0,.004),jingle(1. if b%2==0 else .55),.16*bells,.42)

# A small hall with wooden walls, round the whole piece at once, so that its echo goes through the seam as well.
t=np.arange(int(RATE*1.9))/RATE; hall=np.zeros((2,N))
for s in range(2):
    x=luck.normal(0,1,len(t))*np.exp(-t/.42)*np.clip(t/.012,0,1); X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/RATE); hall[s,:len(t)]=np.fft.irfft(X/(1+(f/3400)**2)*np.clip(f/220,0,1),len(x))
    hall[s]/=np.sqrt((hall[s]**2).sum())
mix=np.stack([wet[s]+.30*np.fft.irfft(np.fft.rfft(wet[s]*.75+wet[1-s]*.25)*np.fft.rfft(hall[s]),N) for s in range(2)])
def loud(x): return np.sqrt((x**2).mean())
def write(name,x,ways=1):
    x=np.clip(x,-1,1); d=(x.T if ways==2 else x); d=(d*32767).astype('<i2')
    with wave.open(str(out/name),'wb') as w: w.setnchannels(ways); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(d.tobytes())
    print(f'{name:18s} {len(d)/RATE:6.1f} s  rms {20*np.log10(loud(x)):6.1f} dB  top {20*np.log10(abs(x).max()):5.1f} dB')
mix*=10**(-22.5/20)/loud(mix); mix=np.tanh(mix*1.05)/1.05                      # as loud as the other pieces
write('mu_kerst.wav',mix,2)

# Five reindeer at a trot: four seconds that close.
M=4*RATE; x=np.zeros(M)
for k in range(16):
    for r in range(3): j=jingle((1. if k%2==0 else .7)*luck.uniform(.7,1),.92+.1*r); i=(int((k*.25+luck.normal(.0,.010)+r*.028)*RATE)+np.arange(len(j)))%M; np.add.at(x,i,j)
write('sleigh_bells.wav',np.tanh(x/loud(x)*10**(-22/20)))
# One boot in dry snow: a crowd of tiny cracks, thick at first and then again when the weight comes over the toe.
n=int(.34*RATE); x=np.zeros(n); t=np.arange(n)/RATE
for g in range(150):
    at=luck.beta(1.6,3.2)*.17 if g%3 else .15+luck.beta(2,3)*.12
    m=int(luck.uniform(.002,.007)*RATE); i=int(at*RATE); m=min(m,n-i); f=luck.uniform(700,4200); s=np.arange(m)/RATE
    x[i:i+m]+=luck.uniform(.2,1)*np.sin(2*np.pi*f*s+luck.uniform(0,6))*np.hanning(m)+luck.normal(0,.35,m)*np.hanning(m)
x+=1.1*np.sin(2*np.pi*95*t)*np.exp(-t/.035)
x*=np.minimum(1,(t[-1]-t)*30); write('snow_step.wav',x/abs(x).max()*.6)
