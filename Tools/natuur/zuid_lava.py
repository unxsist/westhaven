"""Young lava out of numbers: pillows of black crust that pushed against each other, with ropes across them where the skin was dragged along. Our own picture, no source needed.
zuid_lava.py <folder>: writes D N R O H .jpg there (6.5 metres across, fits onto itself); zuid_grond.py packs it as ground 24."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
OUT=Path(sys.argv[1]); OUT.mkdir(parents=True,exist_ok=True); S=2048; r=np.random.default_rng(24); F=np.float32
f=np.fft.fftfreq(S)*S; K=np.hypot(f[:,None],f[None,:]).astype(F)
def noise(lo,hi,slope=1.):       # waves between lo and hi to a tile; -1 to 1 or so
    q=np.fft.fft2(r.normal(0,1,(S,S)).astype(F)); a=np.where((K>=lo)&(K<=hi),1./np.maximum(K,1.)**slope,0.); n=np.real(np.fft.ifft2(q*a)).astype(F); return n/n.std()/2.
def blur(h,px): return np.real(np.fft.ifft2(np.fft.fft2(h)*np.exp(-2.*(np.pi*K*px/S)**2))).astype(F)
v,u=np.meshgrid((np.arange(S)+.5)/S,(np.arange(S)+.5)/S,indexing="ij"); u=u.astype(F); v=v.astype(F); u2=u+.020*noise(2,7); v2=v+.020*noise(2,7)
def cells(x,y,n,jit,seed):       # nearest and second nearest of a grid of points that repeats: distances, which one, and where it lies from here
    q=np.random.default_rng(seed); P=.5+(q.random((n,n,2)).astype(F)-.5)*jit; gx=x*n; gy=y*n; ix=np.floor(gx).astype(int); iy=np.floor(gy).astype(int); A=np.full((S,S),9.,F); B=A.copy(); I=np.zeros((S,S),int); DX=A*0; DY=A*0
    for j in (-1,0,1):
        for i in (-1,0,1):
            cx,cy=(ix+i)%n,(iy+j)%n; dx=gx-(ix+i+P[cy,cx,0]); dy=gy-(iy+j+P[cy,cx,1]); d=np.hypot(dx,dy); near=d<A; B=np.where(near,A,np.minimum(B,d)); A=np.where(near,d,A); I=np.where(near,cy*n+cx,I); DX=np.where(near,dx,DX); DY=np.where(near,dy,DY)
    return A,B,I,DX,DY
# great lobes that flowed over each other (a warped grid, few and of every size), and smaller toes in some of them
u3=u+.075*noise(1,4)+.018*noise(5,14); v3=v+.075*noise(1,4)+.018*noise(5,14)
a,b,who,dx,dy=cells(u3,v3,4,1.,3); q=np.random.default_rng(8); over=q.uniform(0,1,16).astype(F)[who]; edge=np.clip((b-a)/.55,0,1); pillow=np.sqrt(np.clip(1-(1-edge)**2,0,1))
T=q.uniform(-.7,1.5,16).astype(F)[who]; many=q.uniform(5.,9.,16).astype(F)[who]; tone=q.uniform(.90,1.10,16).astype(F)[who]
al=dx*np.cos(T)+dy*np.sin(T); ac=-dx*np.sin(T)+dy*np.cos(T); w=noise(4,16,1.2); w2=noise(10,40,1.); wide=noise(2,6)
# ropes: tongues that bulge ahead in the middle, ever denser toward the front; not everywhere: whole stretches stayed smooth
phase=(al+1.5*ac*ac+.10*w+.022*w2+.10*np.sin(ac*7+3*wide))*many*(1.+.35*al); t=phase-np.floor(phase); lean=np.where(t<.64,t/.64*.5,.5+(t-.64)/.36*.5); k=np.floor(phase); thick=.55+.45*np.sin(k*2.4+who*1.7)
rope=np.sqrt(np.clip(1-(2*lean-1)**2,0,1))*thick; much=np.clip(.25+1.15*noise(2,6,.8)+.35*w,0,1)*np.clip(edge*2.2,0,1); much=much*much*(3-2*much)
fine=noise(70,240,.7); strand=.5+.5*np.cos(phase*2*np.pi*4+3.*w+1.6*fine)
ca,cb,_,_,_=cells(u3+.006*w2,v3+.006*noise(10,40,1.),13,1.,5); shut=np.clip(1-(cb-ca)/.045,0,1)*np.clip(.2+1.6*noise(2,7),0,1)*(1-.7*much); micro=noise(120,700,.6); pits=np.clip(noise(90,260,.4)-.85,0,1); lump=noise(6,30,1.1)
seam=np.exp(-(((b-a)/.045)**2)); H=.50*pillow+.14*over+.15*rope*much+.018*strand*much+.13*noise(2,9,1.2)+.055*lump*(1-.6*much)+.022*noise(20,120,.9)+.011*micro-.075*shut-.06*pits-.10*seam; H=H.astype(F); lo,hi=np.percentile(H,.5),np.percentile(H,99.5)
G=H*.34*S/6.5; gx=(np.roll(G,-1,1)-np.roll(G,1,1))*.5; gy=(np.roll(G,-1,0)-np.roll(G,1,0))*.5; gx,gy=[np.clip(g,-2.2,2.2) for g in (gx,gy)]; L=np.sqrt(gx*gx+gy*gy+1.); Nn=np.stack([-gx/L,-gy/L,1/L],2)*.5+.5
O=np.clip(1.-2.2*np.clip(blur(H,34)-H,0,1)-2.8*np.clip(blur(H,9)-H,0,1),.14,1.); h=np.clip((H-lo)/(hi-lo),0,1)
glass=np.clip(.30+.6*noise(2,9)+.45*(rope*much-.35),0,1); base=(.215+.09*h)*tone*(1+.11*noise(3,20,.9))*(1+.07*noise(30,200,.6))*(1+.05*micro); C=np.stack([base,base*.985,base*1.02],2); C=C*(1-.30*glass[...,None])+glass[...,None]*.32*base[...,None]*np.array([1.22,1.30,1.42],F)
rust=(np.clip(1.6*noise(2,8)-.75+.5*noise(12,60),0,1)*np.clip(1.3-h,0,1))[...,None]*.38; C=C*(1-rust)+rust*base[...,None]*np.array([1.32,1.0,.80],F); C*=(1-.40*shut-.35*pits-.30*seam)[...,None]
R=np.clip(.86-.34*glass*np.clip(h*1.3,0,1)+.04*micro,.3,1.)
s=lambda x:(np.clip(x,0,1)*255+.5).astype(np.uint8)
Image.fromarray(s(C)).save(OUT/"D.jpg",quality=95); Image.fromarray(s(Nn)).save(OUT/"N.jpg",quality=96); Image.fromarray(s(R)).save(OUT/"R.jpg",quality=92); Image.fromarray(s(O)).save(OUT/"O.jpg",quality=92); Image.fromarray(s(h)).save(OUT/"H.jpg",quality=94)
# as it looks with the sun from the side
sun=np.array([-.55,-.45,.70]); sun/=np.linalg.norm(sun); nn=Nn*2-1; lit=np.clip(nn@sun,0,1)[...,None]*1.5+.35; lin=C**2.2; look=np.clip(lin*lit*O[...,None]*2.2,0,1)**(1/2.2); Image.fromarray(s(look)).resize((900,900),Image.LANCZOS).save(OUT/"look.jpg",quality=90); print("lava",C.mean((0,1)).round(3),R.mean().round(2))
