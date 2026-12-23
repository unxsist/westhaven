"""The eight shapes every puff, drop, flame and scrap of paper is made of: Art/Ready/Water/Puffs.png, four
across and two down, 512 points each. Red and green: which way the surface leans (so the sun can light it),
blue: detail that eats the shape away as it fades, alpha: how thick it is. Only numpy and Pillow."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HeavenArt import swirl,even,stretch
from SeaArt import two
OUT=Path(__file__).resolve().parents[1]/"Art"/"Ready"/"Water"
N=512; rng=np.random.default_rng(912)
y,x=np.mgrid[-1:1:complex(0,N),-1:1:complex(0,N)].astype(np.float32); r=np.sqrt(x*x+y*y)
clamp=lambda v:np.clip(v,0,1)
def soft(a,s):
    m=max(float(abs(a).max()),1e-6); lo=a.min(); q=((a-lo)/max(a.max()-lo,1e-6)*255).astype(np.uint8)
    return np.asarray(Image.fromarray(q).filter(ImageFilter.GaussianBlur(s)),np.float32)/255*(a.max()-lo)+lo
def fbm(start=3,n=5): return even(sum(swirl(start*2**k,rng,N,2)*.55**k for k in range(n)),.5,99.5)
def lean(h,k):
    gy,gx=np.gradient(h); gx,gy=-gx*k,-gy*k; l=np.sqrt(gx*gx+gy*gy+1); return gx/l,gy/l
def pack(h,a,detail,k=60.):
    nx,ny=lean(h,k); return np.stack([nx*.5+.5,ny*.5+.5,detail,clamp(a)],-1)
def puff():
    """A cauliflower of smoke: many balls, the big ones in the middle, thin and torn at the rim."""
    h=np.zeros((N,N),np.float32); w1=(fbm(3,4)-.5)*.3; w2=(fbm(3,4)-.5)*.3
    for i in range(64):
        t=rng.random()**.7; a=rng.random()*6.283; R=(.34*(1-t)+.15)*rng.uniform(.75,1.2); cx,cy=np.cos(a)*t*.58,np.sin(a)*t*.58
        d=(x+w1-cx)**2+(y+w2-cy)**2; h=np.maximum(h,np.sqrt(np.clip(R*R-d,0,None))+(.42*(1-t))*np.clip(1-d/(R*R),0,1)**.35)
    fine=fbm(6,5); h2=soft(h,2.4)*.6+soft(h,7)*.4
    a=clamp(1-np.exp(-3.4*np.clip(soft(h,6)-.03,0,None)))*clamp(1.12-r*r*1.2)*clamp((.98-r)*3.2); a=clamp(a*1.25-(1-a)*(1-fine)*.75)
    return pack(h2+(fine-.5)*.02,a,even(fine*.55+soft(h,12)*.5),80)
def trail():
    n=fbm(3); n2=fbm(6); e=clamp((.94-np.abs(y)+.42*(n-.5))*1.9); return pack(soft(e*.3+n*.08,2),e*e*(.6+.55*n2),n2,70)
def drop():
    h=np.sqrt(np.clip(1-(r/.8)**2,0,None)); return pack(h*.8,clamp((.8-r)*14)*(.55+.45*clamp(r/.8)**3),np.ones_like(r),150)
def halo():
    a=clamp(1-r*r)**2*(.78/(1+(r/.15)**2)**1.5+.22*np.exp(-6.5*r*r)); return pack(r*0,a,np.ones_like(r))
def paper():
    m=np.maximum(abs(x),abs(y)*1.35); fold=.12*np.cos(x*2.4+y*.8); return pack(fold,clamp((.84-m)*26),np.ones_like(r),50)
def foam():
    f1,f2=two(9,rng,N,((fbm(4)-.5)*.05,(fbm(4)-.5)*.05)); g1,g2=two(22,rng,N)
    web=soft(np.maximum(clamp(1-(f2-f1)/.5)**1.5,.9*clamp(1-(g2-g1)/.55)**1.3),2.2); blob=fbm(4); web=clamp(web*(.55+.9*fbm(3))); a=clamp((1-r)*2.2-.1+(blob-.5)*1.5)*clamp((.97-r)*7)
    return pack(soft(web*.05+blob*.08,2.),a*(.28+.8*web),even(web*.5+blob*.5),70)
def core():
    n=fbm(3); a=np.exp(-7.*(y+.12*(n-.5))**2-2.6*(x+.2*(n-.5))**2)*clamp(6*(1-r))*(.7+.5*n); return pack(r*0,a,n)
def spray():
    a=np.zeros((N,N),np.float32); h=a.copy()
    for _ in range(620):
        t=abs(rng.normal(0,.36)); t=min(t,.9); q=rng.random()*6.283; px,py=np.cos(q)*t,np.sin(q)*t; s=rng.uniform(.004,.03)*(1.15-t); s2=s*rng.uniform(1.2,3.4)
        i0,i1=max(0,int((px-.12+1)/2*N)),min(N,int((px+.12+1)/2*N)); j0,j1=max(0,int((py-.12+1)/2*N)),min(N,int((py+.12+1)/2*N)); X,Y=x[j0:j1,i0:i1]-px,y[j0:j1,i0:i1]-py
        if X.size==0: continue
        u=X*np.cos(q)+Y*np.sin(q); v=-X*np.sin(q)+Y*np.cos(q); d=clamp(1.3-1.3*np.sqrt((u/s2)**2+(v/s)**2))
        a[j0:j1,i0:i1]=np.maximum(a[j0:j1,i0:i1],d*rng.uniform(.5,1.))
    mist=clamp(.95-r)**1.6*fbm(5)*.42; return pack(soft(a*.1+mist*.1,1.2),clamp(np.maximum(a,mist)*clamp((1-r)*5)),fbm(6),60)
if __name__=="__main__":
    row=[puff,trail,drop,halo],[paper,foam,core,spray]
    sheet=np.concatenate([np.concatenate([f() for f in q],1) for q in row],0)
    Image.fromarray((clamp(sheet)*255+.5).astype(np.uint8),'RGBA').save(OUT/"Puffs.png",optimize=True)
