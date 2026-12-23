"""The six ground pictures of the north (CC0, 2K), packed like GroundArt.py does it: Art/Ground/G16..G21. python GroundNoord.py <downloads> <out> [numbers]
16 blue ice, 17 heath floor, 18 mud flat, 19 scree, 20 tundra with red moss, 21 deep moss."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
SRC=Path(sys.argv[1]); OUT=Path(sys.argv[2]); ONLY=set(int(x) for x in sys.argv[3:]); S=2048
#         source, mean colour (sRGB), saturation, contrast
LAYERS={16:("Ice003",(150,196,214),.9,.80),17:("Ground048",(98,74,70),1.0,1.05),18:("brown_mud_02",(124,116,102),.75,.80),19:("Ground108",(138,132,122),.55,1.0),20:("Moss001",(122,86,58),1.25,1.05),21:("Moss004",(70,100,30),.85,.95)}
def img(d,n,mode): return np.asarray(Image.open(SRC/d/n).convert(mode).resize((S,S),Image.LANCZOS),np.float32)/255.
def even(c,k=.8):
    small=np.asarray(Image.fromarray((c*255).astype(np.uint8)).resize((64,64),Image.BOX),np.float32)/255.; f=np.fft.fftfreq(64)*64; keep=np.exp(-(np.hypot(*np.meshgrid(f,f))/3.2)**2)[...,None]
    low=np.real(np.fft.ifft2(np.fft.fft2(small,axes=(0,1))*keep,axes=(0,1))); low=np.asarray(Image.fromarray((np.clip(np.pad(low,((8,8),(8,8),(0,0)),"wrap"),0,1)*255).astype(np.uint8)).resize((S*80//64,)*2,Image.BICUBIC),np.float32)/255.
    o=S*8//64; low=low[o:o+S,o:o+S]; m=c.mean((0,1)); return np.clip(c*((m+.02)/(low+.02))**k,0,1)
rng=np.random.default_rng(4)
def cloud(size):
    """Smooth noise that tiles: 0..1."""
    f=np.fft.fftfreq(256)*256; r=np.hypot(*np.meshgrid(f,f)); a=np.real(np.fft.ifft2(np.fft.fft2(rng.standard_normal((256,256)))*np.exp(-((r-256/size)/(256/size*.6))**2))); a=(a-a.min())/np.ptp(a); a=np.pad(a,8,"wrap"); b=np.asarray(Image.fromarray((a*255).astype(np.uint8)).resize((S*272//256,)*2,Image.BICUBIC),np.float32)/255.; o=S*8//256; return b[o:o+S,o:o+S]
for i,(name,mean,sat,con) in LAYERS.items():
    if ONLY and i not in ONLY: continue
    c=even(img(name,"D.jpg","RGB")); m=c.mean((0,1)); g=c@np.array([.3,.59,.11],np.float32); c=g[...,None]+(c-g[...,None])*sat; c=(c-m)*con+m; c=np.clip(c*(np.array(mean,np.float32)/255./c.mean((0,1))),0,1)
    h=img(name,"H.jpg","L"); lo,hi=np.percentile(h,1),np.percentile(h,99); h=np.clip((h-lo)/max(1e-3,hi-lo),0,1); n=img(name,"N.jpg","RGB"); R=img(name,"R.jpg","L"); O=img(name,"O.jpg","L") if (SRC/name/"O.jpg").exists() else np.ones((S,S),np.float32)
    if i==17:       # dark peat with grey-green lichen and old violet bells between the plants
        k=np.clip((cloud(22)-.52)*5,0,1)[...,None]*(.5+.5*h[...,None]); c=c*(1-k)+c.mean((0,1)).mean()*np.array([1.05,.72,1.18])*(.6+h[...,None]*.9)*k; k=np.clip((cloud(34)-.60)*6,0,1)[...,None]; c=c*(1-k*.7)+np.array([.56,.60,.50])*(.55+.6*h[...,None])*k*.7
    if i==18:       # wet mud: worm ripples on it, nearly smooth, with a shine in the hollows
        R=np.clip(.22+.45*h,0,1); n=n.copy(); n[...,:2]=.5+(n[...,:2]-.5)*.55
    if i==20:       # tundra: red moss, ochre grass, pale lichen
        k=np.clip((cloud(16)-.47)*5,0,1)[...,None]; c=c*(1-k)+np.array([.46,.15,.09])*(.45+.9*h[...,None])*k; k=np.clip((cloud(27)-.60)*6,0,1)[...,None]; c=c*(1-k*.85)+np.array([.72,.72,.60])*(.55+.55*h[...,None])*k*.85
    c=np.clip(c*(.55+.45*O[...,None]),0,1); A=np.dstack([c,h]); B=np.dstack([n[...,0],n[...,1],R,O])
    for k,v in (("A",A),("B",B)): Image.fromarray((v*255+.5).astype(np.uint8),"RGBA").save(OUT/("G%02d_%s.png"%(i,k)),compress_level=3)
    print(i,name,(c.mean((0,1))*255).round(),R.mean().round(2),flush=True)
