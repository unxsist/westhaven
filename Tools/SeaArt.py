"""Foam, dancing light and drops, all repeating: Art/Ready/Water/Lace.png (red: the lace of old foam,
green: fresh bubbles, blue: sunlight broken by waves) and Rings.png (red, green: the slope of rings where
drops fall, blue: when each ring starts, alpha: runnels). Run on a Linux PC; only numpy and Pillow."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HeavenArt import swirl,even,stretch,cells
OUT=Path(__file__).resolve().parents[1]/"Art"/"Ready"/"Water"; OUT.mkdir(parents=True,exist_ok=True)
def two(freq,rng,N,warp=None):
    """Distances to the nearest and the next point, one point per cell. Repeats."""
    pts=rng.random((freq,freq,2)).astype(np.float32)*.86+.07
    a=(np.arange(N,dtype=np.float32)+.5)/N*freq; y,x=np.meshgrid(a,a,indexing='ij')
    if warp is not None: y=y+warp[0]*freq; x=x+warp[1]*freq
    by,bx=np.floor(y).astype(int),np.floor(x).astype(int); fy,fx=y-by,x-bx
    f1=np.full((N,N),9.,np.float32); f2=f1.copy()
    for j in range(-2,3):
        for i in range(-2,3):
            p=pts[(by+j)%freq,(bx+i)%freq]; d=np.sqrt((p[...,0]+j-fy)**2+(p[...,1]+i-fx)**2)
            f2=np.where(d<f1,f1,np.minimum(f2,d)); f1=np.minimum(f1,d)
    return f1,f2
def lace(N=1024):
    rng=np.random.default_rng(77)
    w=lambda f,a:(swirl(f,rng,N,2)*a,swirl(f,rng,N,2)*a)
    out=np.zeros((N,N),np.float32); thick=even(swirl(3,rng,N,2)*.6+swirl(7,rng,N,2)*.4)
    for f,a,k in ((9,.028,1.),(21,.012,.72),(47,.006,.5)):
        f1,f2=two(f,rng,N,w(5,a)); out=np.maximum(out,k*np.clip(1-(f2-f1)/(.05+.3*thick),0,1)**1.4)
    out=np.clip(out*(.35+.9*thick),0,1)
    bub=np.zeros((N,N),np.float32)
    for f,k in ((60,.8),(110,.65)):
        f1,f2=two(f,rng,N); bub=np.maximum(bub,k*np.clip(1-abs(f1-.32)/.1,0,1)); bub=np.maximum(bub,k*.7*np.clip(1-(f2-f1)/.16,0,1))
    bub=bub*(.4+.6*even(swirl(6,rng,N,2)*.5+swirl(17,rng,N,2)*.5))
    # Light through waves: soft nets on top of each other.
    net=0
    for f,k in ((7,.6),(11,.4)):
        f1,f2=two(f,rng,N,w(4,.05)); net=net+k*np.clip(1-(f2-f1)/.42,0,1)**3.2
    Image.fromarray((np.stack([out,bub,even(net,5,99.8)],-1)*255+.5).astype(np.uint8)).save(OUT/"Lace.png",optimize=True)
def rings(N=512):
    rng=np.random.default_rng(5); y,x=np.mgrid[0:N,0:N].astype(np.float32); sx=np.zeros((N,N),np.float32); sy=sx.copy(); when=sx.copy(); far=np.full((N,N),0.,np.float32)
    # Each drop owns a disc: distance to its middle and the direction away from it. The shader makes the ring move.
    put=[]
    for r in (46,34,26,20):
        for _ in range(900):
            cx,cy=rng.random(2)*N
            if all(min(abs(cx-a),N-abs(cx-a))**2+min(abs(cy-b),N-abs(cy-b))**2>(r+c+1)**2 for a,b,c in put): put.append((cx,cy,r))
            if len(put)>170: break
    for cx,cy,r in put:
        dx=(x-cx+N/2)%N-N/2; dy=(y-cy+N/2)%N-N/2; d=np.sqrt(dx*dx+dy*dy); m=d<r
        sx[m]=(dx/np.maximum(d,1e-3))[m]; sy[m]=(dy/np.maximum(d,1e-3))[m]; far[m]=(1-d/r)[m]; when[m]=.02+.96*rng.random()
    Image.fromarray((np.clip(np.stack([sx*.5+.5,sy*.5+.5,when,far],-1),0,1)*255+.5).astype(np.uint8),'RGBA').save(OUT/"Rings.png",optimize=True); print(len(put),"drops")
if __name__=="__main__": lace(); rings()
