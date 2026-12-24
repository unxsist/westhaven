"""The floor of the mud flats, G18 (natuur-noord): what the ebb leaves behind. Made by arithmetic, from nobody's photograph: ripples a hand wide that fork and run dead, water standing in some of the
troughs, smooth silt in between, worm holes, crumbs of shell. Repeats without a seam, because every wave in it fits the tile. python3 slib.py outfolder [size]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
OUT=Path(sys.argv[1]); S=int(sys.argv[2]) if len(sys.argv)>2 else 2048; r=np.random.default_rng(1818)
f=np.fft.fftfreq(S)*S; FY,FX=np.meshgrid(f.astype(np.float32),f[:S//2+1].copy().astype(np.float32),indexing="ij"); FX=np.abs(FX); K=np.hypot(FX,FY)
def field(weight,seed,half=False):
    """Noise that only holds the waves asked for; the size of the tile is one wave."""
    q=np.random.default_rng(seed); n=160 if weight(np.array(160.),np.array(160.)) < 1e-3 else S//2; w=np.zeros((S,S//2+1),np.complex64); at=np.r_[0:n,S-n:S]; c=q.normal(size=(2*n,n))+1j*q.normal(size=(2*n,n)); w[np.ix_(at,np.arange(n))]=c*weight(np.hypot(FX[np.ix_(at,np.arange(n))],FY[np.ix_(at,np.arange(n))]),np.arctan2(FY[np.ix_(at,np.arange(n))],FX[np.ix_(at,np.arange(n))])); v=np.fft.irfft2(w,s=(S,S)).astype(np.float32); return v/v.std()
soft=lambda k0:(lambda k,a:np.exp(-(k/k0)**2)*(k>.5))
step=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
# Ripples: forty waves in 4.6 metres, all about one way, wandering a little. Shifted a quarter wave gives how steep and where the crest is; so they stay sharp where two run together.
ring=lambda k,a:np.exp(-((k-40)/6.5)**2-((a-.35)/.30)**2)
def pair(weight,seed):
    q=np.random.default_rng(seed); n=160; at=np.r_[0:n,S-n:S]; ix=np.ix_(at,np.arange(n)); c=(q.normal(size=(2*n,n))+1j*q.normal(size=(2*n,n)))*weight(np.hypot(FX[ix],FY[ix]),np.arctan2(FY[ix],FX[ix])); out=[]
    for turn in (1.,-1j): w=np.zeros((S,S//2+1),np.complex64); w[ix]=c*turn; out.append(np.fft.irfft2(w,s=(S,S)).astype(np.float32))
    return out
a,b=pair(ring,7); size=np.hypot(a,b); phase=np.arctan2(b,a); size=np.clip(size/np.median(size),0,1.5)
wave=.5+.5*np.cos(phase+.45*np.sin(phase)); wave=wave**.62*np.minimum(1.,size*1.25)          # a long back, a short lee
patch=field(lambda k,a:np.exp(-(k/5.)**2)*(k>1.5),11); rip=step(-1.3,.35,patch); broad=field(lambda k,a:np.exp(-(k/7.)**2)*(k>1.5),12); fine=field(lambda k,a:np.exp(-(k/110)**2)*(k>12),13); grain=r.normal(size=(S,S)).astype(np.float32); grain=(grain+np.roll(grain,1,0)+np.roll(grain,1,1)+np.roll(grain,(1,1),(0,1)))*.5
base=.42+.32*(wave-.55)*(.22+.78*rip)+.070*broad; h=base+.014*fine
# Water stays where it is low: flat, dark and smooth.
wet=step(.315,.275,base+.003*fine)*.9; h=.285*wet+h*(1-wet)
B0=np.array([134,124,108],np.float32)/255; B1=np.array([92,85,75],np.float32)/255; lit=np.clip(.5+.75*(wave-.5)*(.3+.7*rip)+.12*broad+.10*fine+.05*grain,0,1)[...,None]
c=B1+(B0-B1)*lit; film=step(.6,1.8,field(soft(9.),14))[...,None]*.35; c=c*(1-film)+c*np.array([1.02,1.0,.80],np.float32)*film; c=c*(1-.34*wet[...,None])
sheen=1-.45*wet-.10*rip*(1-wave)
# Holes of worms with a rim of what they threw out, and crumbs of shell.
def dots(n,seed,big,do):
    q=np.random.default_rng(seed)
    for x,y,s in zip(q.integers(0,S,n),q.integers(0,S,n),q.uniform(*big,n)):
        s=s*S/2048; m=int(s*3)+2; ix=np.ix_(np.arange(y-m,y+m)%S,np.arange(x-m,x+m)%S); yy,xx=np.mgrid[-m:m,-m:m]; t=q.uniform(0,3.14); u=xx*np.cos(t)+yy*np.sin(t); v=-xx*np.sin(t)+yy*np.cos(t); do(ix,u/s,v/s,q)
def hole(ix,u,v,q):
    d=np.hypot(u,v); k=np.exp(-d**2*1.6); h[ix]+=-.16*k+.05*np.exp(-((d-1.7)/.5)**2); c[ix]*=(1-.62*k)[...,None]
def crumb(ix,u,v,q):
    k=(np.hypot(u,v*q.uniform(1.4,2.6))<1.).astype(np.float32); col=np.array([[214,206,190],[176,160,142],[120,112,112]][int(q.integers(3))],np.float32)/255; c[ix]=c[ix]*(1-k[...,None]*.85)+col*k[...,None]*.85*(.8+.2*np.clip(1-v,0,1))[...,None]; h[ix]+=.05*k
dots(230,21,(2.2,4.2),hole); dots(520,22,(1.6,5.),crumb)
gx=(np.roll(h,-1,1)-np.roll(h,1,1))*S/2048; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*S/2048; N=np.dstack([-gx*17,-gy*17,np.ones_like(h)]); N/=np.linalg.norm(N,axis=2,keepdims=True); shade=np.clip(.80+.9*(h-.42)+.10*wet,.45,1.)
A=np.dstack([np.clip(c*(.86+.14*shade[...,None]),0,1),np.clip(h,0,1)]); B=np.dstack([N[...,0]*.5+.5,N[...,1]*.5+.5,np.clip(.80*sheen,.22,1.),shade]); OUT.mkdir(parents=True,exist_ok=True)
for part,m in (("A",A),("B",B)):
    im=Image.fromarray((np.clip(m,0,1)*255+.5).astype(np.uint8),"RGBA"); im=im.resize((S//2,S//2),Image.BOX) if part=="B" else im; new=OUT/("G18_%s.new.png"%part); im.save(new,compress_level=3); new.replace(OUT/("G18_%s.png"%part))
print("mean colour",(A[...,:3].mean((0,1))*255).round(),"rough",B[...,2].mean().round(2),"height",np.percentile(h,(1,50,99)).round(2))
