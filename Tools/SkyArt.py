"""Paint the night sky and the lit windows: stars, a moon, and one window-light sheet
per facade. Run with any Python that has numpy and Pillow; the results are committed art."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

ready=Path(__file__).resolve().parents[1]/"Art"/"Ready"
sky=ready/"Sky"
sky.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(90210)

def save(path,data):
    Image.fromarray((np.clip(data,0.,1.)*255.+.5).astype(np.uint8)).save(path)

# Stars: a tile that repeats across the dome. Mostly small, a few big and coloured.
N=2048
stars=np.zeros((N,N,3),np.float32)
yy,xx=np.mgrid[0:N,0:N]
def star(x,y,r,colour,power):
    x0,x1,y0,y1=int(x-r*4),int(x+r*4)+1,int(y-r*4),int(y+r*4)+1
    for oy in (-N,0,N):
        for ox in (-N,0,N):
            a0,a1,b0,b1=max(0,x0+ox),min(N,x1+ox),max(0,y0+oy),min(N,y1+oy)
            if a0>=a1 or b0>=b1: continue
            d2=(xx[b0:b1,a0:a1]-x-ox)**2+(yy[b0:b1,a0:a1]-y-oy)**2
            stars[b0:b1,a0:a1]+=(np.exp(-d2/(r*r))*power)[:,:,None]*np.array(colour,np.float32)
tints=[(1.,1.,1.),(1.,.93,.8),(.8,.88,1.),(1.,.82,.66),(.72,.82,1.)]
for _ in range(2600):
    star(rng.uniform(0,N),rng.uniform(0,N),rng.uniform(.75,1.25),tints[rng.integers(0,3)],rng.uniform(.25,.8))
for _ in range(330):
    star(rng.uniform(0,N),rng.uniform(0,N),rng.uniform(1.4,2.2),tints[rng.integers(0,5)],rng.uniform(.8,1.25))
for _ in range(34):
    x,y,c=rng.uniform(0,N),rng.uniform(0,N),tints[rng.integers(0,5)]
    star(x,y,rng.uniform(2.6,3.6),c,1.5)
    star(x,y,9.,c,.14)
# A faint band of dust so the sky is not evenly sprinkled.
band=np.exp(-((yy-N*.5+np.sin(xx/N*2*np.pi)*N*.09)/(N*.11))**2)
haze=rng.random((N//16,N//16)).astype(np.float32)
haze=np.asarray(Image.fromarray((haze*255).astype(np.uint8)).resize((N,N),Image.BICUBIC).filter(ImageFilter.GaussianBlur(9)),np.float32)/255.
stars+=(band*haze*.085)[:,:,None]*np.array([.62,.7,1.],np.float32)
save(sky/"Stars.png",stars)

# The moon: a friendly full moon, seas and a handful of craters, wrapped on a sphere.
W,H=1024,512
y,x=np.mgrid[0:H,0:W]
moon=np.full((H,W),.86,np.float32)
grain=rng.random((H//4,W//4)).astype(np.float32)
moon+=(np.asarray(Image.fromarray((grain*255).astype(np.uint8)).resize((W,H),Image.BICUBIC),np.float32)/255.-.5)*.07
for _ in range(11):
    cx,cy,r=rng.uniform(0,W),rng.uniform(H*.2,H*.8),rng.uniform(38,96)
    for ox in (-W,0,W):
        d=np.sqrt(((x-cx-ox)*.75)**2+(y-cy)**2)/r
        moon-=np.clip(1.-d,0.,1.)**.7*.2
for _ in range(60):
    cx,cy,r=rng.uniform(0,W),rng.uniform(H*.08,H*.92),rng.uniform(5,22)
    for ox in (-W,0,W):
        d=np.sqrt(((x-cx-ox)*.75)**2+(y-cy)**2)/r
        moon-=np.clip(1.-d,0.,1.)*.13
        moon+=np.clip(1.-abs(d-1.)*5.,0.,1.)*.07
moon=np.clip(moon,.3,1.)
save(sky/"Moon.png",np.stack([moon,moon*.985,moon*.93],-1))

# Lit windows, laid out exactly like the facade sheets of CityArt.py.
M=1024
y,x=np.mgrid[0:M,0:M]
for f in range(6):
    sx,sy=(64,128) if f<2 else (128,128)
    u,v=x%sx,y%sy
    ix,iy=x//sx,y//sy
    a,b,d,e=(2,2,12,22) if f==0 else (3,3,6,9) if f==1 else (18,18,14,24)
    if f==4: a,b,d,e=4,4,8,31
    if f==5: a,b,d,e=9,9,10,19
    win=(u>=a+2)&(u<sx-b-2)&(v>=d+3)&(v<sy-e-3)
    cells=(M//sy,M//sx)
    on=rng.random(cells)<(.5 if f<2 else .42)
    level=rng.uniform(.55,1.,cells)*on
    kind=rng.random(cells)
    warm=np.array([1.,.78,.46],np.float32); cool=np.array([.62,.82,1.],np.float32); soft=np.array([1.,.9,.72],np.float32)
    colour=np.where(kind[:,:,None]<.62,warm,np.where(kind[:,:,None]<.84,soft,cool))
    # Brighter toward the lamp in the upper half, and a curtain's shadow down one side.
    rise=1.-.45*(v-d)/max(1,sy-e-d)
    curtain=np.where((rng.random(cells)[iy,ix]<.4)&(u<a+2+(sx-a-b)*.28),.55,1.)
    lit=(level[iy,ix]*rise*curtain)[:,:,None]*colour[iy,ix]
    lit[~win]=0.
    img=Image.fromarray((np.clip(lit,0.,1.)*255.+.5).astype(np.uint8))
    # A little spill onto the frame keeps the windows from looking cut out.
    glow=np.asarray(img.filter(ImageFilter.GaussianBlur(1.6)),np.float32)/255.
    save(ready/"District"/("Lit%d.png"%f),np.maximum(lit,glow*.6))
print("SKY_ART_READY")
