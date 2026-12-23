"""Paint the big moon and the puff sheets, and cut the Milky Way out of a CC0 photograph of the night sky.
Any Python with numpy and Pillow: python3 Tools/HeavenArt.py [milky_way.npy]. The results are committed art.
milky_way.npy is NightSkyHDRI008 (4K, ambientcg.com, CC0) as rows of linear RGB; without it that picture stays as it is."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter,ImageDraw

SKY=Path(__file__).resolve().parents[1]/"Art"/"Ready"/"Sky"; SKY.mkdir(parents=True,exist_ok=True)
def srgb(x):
    x=np.clip(x,0,1); return (np.where(x<=.0031308,x*12.92,1.055*np.power(np.maximum(x,1e-9),1/2.4)-.055)*255+.5).astype(np.uint8)
def blurred(x,r):
    m=float(x.max()) or 1.; return np.asarray(Image.fromarray((x/m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)),np.float32)/255.*m

def galaxy(source):
    a=np.load(source).astype(np.float32); H,W,_=a.shape
    small=a.reshape(H//4,4,W//4,4,3).min((1,3)); base=np.percentile(small,24,axis=1)
    base=np.stack([np.convolve(np.pad(base[:,c],40,'edge'),np.ones(81)/81,'valid') for c in range(3)],-1)
    d=np.clip(a-np.repeat(base,4,0)[:,None,:]*1.08,0,None)
    low=np.stack([np.asarray(Image.fromarray((np.clip(d[:,:,c]*3,0,1)*255).astype(np.uint8)).resize((W//2,H//2),Image.BOX).filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.GaussianBlur(1.6)).resize((W,H),Image.BICUBIC),np.float32)/765. for c in range(3)],-1)
    stars=np.clip(d-low*1.15,0,None); grey=low.mean(-1,keepdims=True)
    # Away from the band the noise of the camera makes blotches: only what belongs to the band stays.
    broad=blurred(grey[:,:,0],60)[:,:,None]; keep=np.clip((broad-.0035)/.02,0,1)
    dust=np.clip(grey+(low-grey)*1.55,0,None)*np.array([1.02,1.,1.2])*keep
    dust=np.clip(dust-.0025,0,None)
    # The trails of two aeroplanes and a meteor go: the game has its own.
    hide=Image.new('L',(W,H),255); pen=ImageDraw.Draw(hide); s=W/1920.
    for line in (((1625,412),(1690,290),(1765,185)),((398,472),(460,532)),((742,265),(762,222))): pen.line([(x*s,y*s) for x,y in line],fill=0,width=int(34*s))
    free=np.asarray(hide.filter(ImageFilter.GaussianBlur(5)),np.float32)[:,:,None]/255.
    spots=np.minimum(stars*1.9,1.); out=dust*3.1+spots*free+np.roll(spots,-260,1)*(1-free)
    out=out[:H//2]
    v=(np.arange(H//2)+.5)/(H//2); out*=np.clip((.995-v)/.05,0,1)[:,None,None]
    Image.fromarray(srgb(out)).save(SKY/"Galaxy.png",optimize=True)

def moon(N=1024):
    rng=np.random.default_rng(1207)
    y,x=np.mgrid[0:N,0:N]; x=(x+.5)/N*2-1; y=(y+.5)/N*2-1; r2=x*x+y*y; z=np.sqrt(np.clip(1-r2,0,1)); P=np.stack([x,-y,z],-1)
    def noise(freq,seed):
        # Value noise on the ball: no seam, no stretching.
        g=np.random.default_rng(seed).random((freq*2+3,)*3).astype(np.float32); q=(P+1)*freq*.999; i=q.astype(int); f=q-i; f=f*f*(3-2*f); o=0
        for a in (0,1):
            for b in (0,1):
                for c in (0,1): o=o+g[i[...,0]+a,i[...,1]+b,i[...,2]+c]*(f[...,0] if a else 1-f[...,0])*(f[...,1] if b else 1-f[...,1])*(f[...,2] if c else 1-f[...,2])
        return o
    fbm=lambda f,s,n=5: sum(noise(f*2**k,s+k)*.5**(k+1) for k in range(n))/(1-.5**n)
    way=lambda a,b: np.array([np.sin(a)*np.cos(b),np.sin(b),np.cos(a)*np.cos(b)])
    height=(fbm(5,3,6)-.5)*.02; tone=.80+.16*(fbm(4,50,6)-.5)*2
    # The seas: big soft dark plains, mostly on one side, as on the real one but rounder and friendlier.
    sea=np.zeros((N,N))
    for a,b,s in ((-.55,.45,.36),(-.2,.62,.24),(.18,.42,.3),(.42,.22,.27),(.62,-.02,.2),(-.72,.1,.33),(-.42,-.12,.26),(-.1,.12,.15),(.86,.35,.16),(-.25,-.42,.16)):
        d=np.arccos(np.clip(P@way(a,b),-1,1))+.17*(fbm(6,90,4)-.5)*2; sea=np.maximum(sea,np.clip((s-d)/.07,0,1))
    sea=sea*sea*(3-2*sea); tone*=1-.36*sea*(.85+.3*fbm(9,120,4)); height*=1-.75*sea
    # Craters: a bowl, a rim, and rays round the young ones.
    for n in range(540):
        v=rng.normal(size=3); v/=np.linalg.norm(v); v[2]=abs(v[2])
        R=.0065*(1/ max(.012,rng.random()))**.62 if n>14 else rng.uniform(.045,.095)
        R=min(R,.1); d=np.arccos(np.clip(P@v,-1,1))/R; hit=d<2.4
        if not hit.any(): continue
        w=1-.6*sea[hit]; e=d[hit]
        height[hit]+=R*w*(np.where(e<1,-.34*(1-e*e),0)+.16*np.exp(-((e-1.02)/.2)**2))
        tone[hit]*=1+w*(.10*np.exp(-((e-1.05)/.28)**2)-.07*np.clip(1-e,0,1))
    for a,b,R,reach in ((.12,-.78,.05,1.15),(-.33,.14,.035,.5),(-.72,.36,.03,.38),(.55,-.4,.026,.3)):
        v=way(a,b); d=np.arccos(np.clip(P@v,-1,1)); side=np.cross(v,[0,1,.2]); side/=np.linalg.norm(side); up=np.cross(v,side)
        t=np.arctan2(P@side,P@up); ray=sum(np.abs(np.cos(t*k*.5+p))**(26) for k,p in ((5,.3),(7,1.1),(11,2.),(13,.7)))
        tone+=np.clip(1-d/reach,0,1)**1.6*np.clip(ray,0,1)*.2*(d>R)+.22*np.exp(-(d/(R*1.6))**2)
        height+=R*np.where(d<R,-.3*(1-(d/R)**2),0)
    gy,gx=np.gradient(height*N/2); n=np.stack([x-gx*.95,-y+gy*.95,z],-1); n/=np.linalg.norm(n,axis=-1,keepdims=True)
    sun=np.array([-.42,.5,.76]); sun/=np.linalg.norm(sun)
    lit=np.clip(n@sun,0,1); flat=np.clip(P@sun,0,1); shade=.62+.38*np.clip(z,0,1)**.45       # a full moon is nearly flat to the rim
    c=tone*shade*(1+(lit-flat)*1.7); c=np.clip(c,0,1.1)
    rgb=np.stack([c*1.0,c*.975,c*.915],-1); rgb+=(sea[...,None]*np.array([-.012,.0,.03]))
    edge=np.clip((1-np.sqrt(r2))*N/2.4,0,1)
    out=np.concatenate([srgb(np.clip(rgb*.95,0,1)),(edge*255).astype(np.uint8)[...,None]],-1)
    Image.fromarray(out,'RGBA').save(SKY/"MoonFace.png",optimize=True)

# ---- What clouds are made of: a block of 128 x 128 x 128 that repeats, cut in slices (16 across, 8 down).
# Red: billows (the shape), green: smaller curls, blue: the finest. And a map of a sky seen from above:
# red where it is cloudy, green how high they grow, blue feathers of ice, alpha the little sheep.
def cells(freq,rng,N,dims):
    """Distance to the nearest of one point in every cell, 1 at a point and 0 far away. Repeats."""
    pts=rng.random((freq,)*dims+(dims,)).astype(np.float32)
    axis=(np.arange(N,dtype=np.float32)+.5)/N*freq; grid=np.meshgrid(*(axis,)*dims,indexing='ij'); base=[np.floor(g).astype(np.int16) for g in grid]; frac=[g-b for g,b in zip(grid,base)]
    best=np.full((N,)*dims,9.,np.float32)
    for step in np.ndindex(*(3,)*dims):
        o=[k-1 for k in step]; at=pts[tuple((b+k)%freq for b,k in zip(base,o))]
        best=np.minimum(best,sum((at[...,i]+o[i]-frac[i])**2 for i in range(dims)))
    return 1-np.clip(np.sqrt(best),0,1)
def swirl(freq,rng,N,dims):
    """Perlin noise that repeats, about -1 to 1."""
    g=rng.normal(size=(freq,)*dims+(dims,)).astype(np.float32); g/=np.linalg.norm(g,axis=-1,keepdims=True)
    axis=(np.arange(N,dtype=np.float32)+.5)/N*freq; grid=np.meshgrid(*(axis,)*dims,indexing='ij'); base=[np.floor(q).astype(np.int16) for q in grid]; f=[q-b for q,b in zip(grid,base)]; w=[q*q*q*(q*(q*6-15)+10) for q in f]
    out=0
    for c in np.ndindex(*(2,)*dims):
        at=g[tuple((b+k)%freq for b,k in zip(base,c))]; dot=sum(at[...,i]*(f[i]-c[i]) for i in range(dims)); k=1
        for i in range(dims): k=k*(w[i] if c[i] else 1-w[i])
        out=out+dot*k
    return out*1.5
def stretch(x,lo,hi): return np.clip((x-lo)/(hi-lo),0,1)
def even(x,a=.5,b=99.5):
    lo,hi=np.percentile(x[::3] if x.ndim>2 else x,(a,b)); return stretch(x,lo,hi)
def clouds(N=128):
    rng=np.random.default_rng(4711)
    w={f:cells(f,rng,N,3) for f in (4,8,16,32)}
    per=sum(swirl(f,rng,N,3)*a for f,a in ((4,.55),(8,.28),(16,.17)))
    bill=w[4]*.62+w[8]*.26+w[16]*.12; per=even(per)
    red=even(stretch(per,-(1-bill)*.0+0,1)*.42+bill*.58)
    green=even(w[8]*.6+w[16]*.28+w[32]*.12); blue=even(w[16]*.62+w[32]*.38)
    block=np.stack([red,green,blue],-1); sheet=np.zeros((8*N,16*N,3),np.uint8)
    for z in range(N): sheet[z//16*N:(z//16+1)*N,z%16*N:(z%16+1)*N]=(block[:,:,z]*255+.5).astype(np.uint8)
    Image.fromarray(sheet).save(SKY/"Billow.png",optimize=True)
    M=1024
    c={f:cells(f,rng,M,2) for f in (6,12,24,48)}; s=lambda *fa: even(sum(swirl(f,rng,M,2)*a for f,a in fa))
    broad=s((2,.6),(4,.4),(8,.2)); patch=even(c[6]*.5+c[12]*.32+c[24]*.18)
    cover=even(broad*.42+patch*.58); tall=s((3,.6),(6,.4),(12,.2))
    # Feathers: noise pulled out along one way, bent by a slower one.
    yy,xx=np.mgrid[0:M,0:M]; bend=(s((2,.7),(4,.3))-.5)*170; bend2=(s((3,.7),(6,.3))-.5)*90
    fine=sum(np.asarray(Image.fromarray((even(swirl(f,rng,M,2))*255).astype(np.uint8)),np.float32)/255*a for f,a in ((16,.35),(32,.3),(64,.2),(128,.15)))
    line=np.zeros((M,M),np.float32); I=lambda q:np.mod(q.astype(int),M)
    for k in range(-40,41,2): line+=fine[I(yy+bend+k*.35*(1+.5*np.sin(xx/M*6.2832))),I(xx+bend2+k*2.4)]
    line=even(line,2,99.7); veil=s((3,.6),(5,.4),(9,.3)); feather=np.clip(line*1.25-.2,0,1)*stretch(veil,.38,.85)
    sheep=even(c[48]*.55+c[24]*.45)*stretch(s((3,.6),(6,.4)),.42,.8)
    out=np.stack([cover,tall,feather,sheep],-1); Image.fromarray((np.clip(out,0,1)*255+.5).astype(np.uint8),'RGBA').save(SKY/"SkyPlan.png",optimize=True)

if __name__=="__main__":
    if len(sys.argv)>1: galaxy(sys.argv[1])
    moon(); clouds()
    print("HEAVEN_ART_READY")
