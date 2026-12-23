"""Pack the sixteen surfaces of the ground (CC0, 2K) into the two sheets each the material reads:
Art/Ground/NN_A.png = colour and height, NN_B.png = normal x y, roughness, shade. Run on a Linux PC."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
SRC=Path(sys.argv[1]); OUT=Path(sys.argv[2]); OUT.mkdir(parents=True,exist_ok=True)
#            source folder, wanted mean colour (sRGB 0-255) or None, saturation, contrast
LAYERS=[("Grass005",(94,122,44),1.0,1.05),("Grass004",(104,118,52),1.05,1.0),("Ground037",(112,118,62),1.05,1.0),("Moss002",(84,108,38),.95,.95),
        ("forest_ground_04",(112,88,62),1.1,1.0),("leaves_forest_ground",(112,80,46),1.0,.95),("forest_leaves_02",(98,92,50),1.1,1.0),("rocks_ground_09",(142,132,118),1.0,1.0),
        ("Ground055S",(222,198,150),1.15,1.0),("Ground080",(218,192,142),1.1,1.0),("marble_cliff_05",(150,142,130),1.0,1.05),("Rocks011",(148,140,126),1.0,1.0),
        ("Snow010A",(228,234,244),1.0,1.0),("dry_ground_rocks",(196,132,82),1.0,1.0),("Rock061",(186,104,66),1.1,1.0),("dark_rock_02",(66,60,58),1.0,1.0)]
S=2048
def img(d,n,mode): return np.asarray(Image.open(SRC/d/n).convert(mode).resize((S,S),Image.LANCZOS),np.float32)/255.
for i,(name,mean,sat,con) in enumerate(LAYERS):
    c=img(name,"D.jpg","RGB")
    # No large blotches: what is broader than a fifth of the tile is evened out, so that a tile cannot be recognised.
    small=Image.fromarray((c*255).astype(np.uint8)).resize((64,64),Image.BOX)
    a=np.asarray(small,np.float32)/255.; k=np.fft.fft2(a,axes=(0,1)); f=np.fft.fftfreq(64)*64
    r=np.hypot(*np.meshgrid(f,f)); keep=np.exp(-(r/3.2)**2)[...,None]
    low=np.real(np.fft.ifft2(k*keep,axes=(0,1)))
    low=np.asarray(Image.fromarray((np.clip(np.pad(low,((8,8),(8,8),(0,0)),"wrap"),0,1)*255).astype(np.uint8)).resize((S*80//64,S*80//64),Image.BICUBIC),np.float32)/255.
    o=S*8//64; low=low[o:o+S,o:o+S]; m=c.mean((0,1))
    c=np.clip(c*((m+.02)/(low+.02))**.8,0,1)
    m=c.mean((0,1)); g=c@np.array([.3,.59,.11],np.float32)
    c=g[...,None]+(c-g[...,None])*sat
    c=(c-m)*con+m
    if mean: c=c*(np.array(mean,np.float32)/255./c.mean((0,1)))
    h=img(name,"H.jpg","L"); lo,hi=np.percentile(h,1),np.percentile(h,99); h=np.clip((h-lo)/max(1e-3,hi-lo),0,1)
    n=img(name,"N.jpg","RGB"); R=img(name,"R.jpg","L"); O=img(name,"O.jpg","L") if (SRC/name/"O.jpg").exists() else np.ones((S,S),np.float32)
    # An engine picture cannot carry shade in its colour twice; the shade darkens the colour here, for good.
    c=c*(.55+.45*O[...,None])
    A=np.dstack([np.clip(c,0,1),h]); B=np.dstack([n[...,0],n[...,1],R,O])
    Image.fromarray((A*255+.5).astype(np.uint8),"RGBA").save(OUT/("G%02d_A.png"%i),compress_level=3)
    Image.fromarray((B*255+.5).astype(np.uint8),"RGBA").save(OUT/("G%02d_B.png"%i),compress_level=3)
    print(i,name,(c.mean((0,1))*255).round(),R.mean().round(2),flush=True)
