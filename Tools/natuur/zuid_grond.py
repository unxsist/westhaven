"""The ground pictures 22..27 of the warm half, packed like Tools/GroundArt.py packs the first sixteen: NN_A = colour and height, NN_B = normal x y, roughness, shade.
Also the barks. zuid_grond.py <downloads> <Art> [numbers]. 24 (touwlava) is our own: zuid_lava.py <downloads>/touwlava"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
SRC=Path(sys.argv[1]); ART=Path(sys.argv[2]); OUT=ART/"Ground"; BARK=ART/"Land"/"Bark"; OUT.mkdir(parents=True,exist_ok=True); BARK.mkdir(parents=True,exist_ok=True); S=2048
#        nr  source                          mean colour      sat  con  even out  turned inside out (cracks become ridges)
# 23: the dry grass of the savanna. Its colour is that of straw divided by the tint of its row in ZuidSoils (that tint also dyes the green blades that travel with him)
LAYERS=[(22,"mud_cracked_dry_riverbed_002",(236,232,226),.25,.75,.9,True),(23,"withered_grass",(150,147,108),1.1,1.05,.85,False),(24,"touwlava",(60,57,59),1.0,1.05,.2,False),
        (25,"dry_decay_leaves",(98,74,44),.85,1.05,.9,False),(26,"mud_cracked_dry_03",(188,112,74),1.0,1.0,.9,False),(27,"cliff_side",(184,100,62),1.0,1.05,.25,False)]
def img(d,n,mode): return np.asarray(Image.open(SRC/d/n).convert(mode).resize((S,S),Image.LANCZOS),np.float32)/255.
def even(c,much):
    a=np.asarray(Image.fromarray((np.clip(c,0,1)*255).astype(np.uint8)).resize((64,64),Image.BOX),np.float32)/255.
    f=np.fft.fftfreq(64)*64; keep=np.exp(-(np.hypot(*np.meshgrid(f,f))/3.2)**2)[...,None]; low=np.real(np.fft.ifft2(np.fft.fft2(a,axes=(0,1))*keep,axes=(0,1)))
    low=np.asarray(Image.fromarray((np.clip(np.pad(low,((8,8),(8,8),(0,0)),"wrap"),0,1)*255).astype(np.uint8)).resize((S*80//64,S*80//64),Image.BICUBIC),np.float32)/255.
    o=S*8//64; return np.clip(c*((c.mean((0,1))+.02)/(low[o:o+S,o:o+S]+.02))**much,0,1)
for nr,name,mean,sat,con,much,turn in LAYERS:
    if len(sys.argv)>3 and str(nr) not in sys.argv[3:]: continue
    c=img(name,"D.jpg","RGB"); h=img(name,"H.jpg","L"); lo,hi=np.percentile(h,1),np.percentile(h,99); h=np.clip((h-lo)/max(1e-3,hi-lo),0,1)
    n=img(name,"N.jpg","RGB").copy(); R=img(name,"R.jpg","L"); O=img(name,"O.jpg","L") if (SRC/name/"O.jpg").exists() else .55+.45*h
    c=even(c,much)
    if turn:            # salt: what was a crack is a white rim
        g=c.mean(2,keepdims=True); c=g.mean()*(1.12-.35*np.clip((g-.15)/.5,0,1)*.35)+0*c+(.03*(1-h))[...,None]; h=1-h; n[...,:2]=1-n[...,:2]; O=np.clip(.80+.2*h,0,1)
    m=c.mean((0,1)); g=(c@np.array([.3,.59,.11],np.float32))[...,None]; c=g+(c-g)*sat; c=(c-m)*con+m; c=np.clip(c,0,1); c=c*(np.array(mean,np.float32)/255./c.mean((0,1))); c=c*(.55+.45*O[...,None])
    A=np.dstack([np.clip(c,0,1),h]); B=np.dstack([n[...,0],n[...,1],R,O])
    # B is 1024 like all the others in the array (one size for the whole pile); a new file each time: Art/ is hard-linked into zes/, writing over it would change theirs too
    for part,pic in (("A",Image.fromarray((A*255+.5).astype(np.uint8),"RGBA")),("B",Image.fromarray((B*255+.5).astype(np.uint8),"RGBA").resize((1024,1024),Image.BOX))):
        f=OUT/("G%02d_%s.png"%(nr,part)); f.unlink(missing_ok=True); pic.save(f,compress_level=3)
    print(nr,name,(c.mean((0,1))*255).round(),R.mean().round(2),flush=True)
for key,name in () if len(sys.argv)>3 else (("palm","palm_tree_bark"),("rings","palm_bark"),("fever","fever_tree_bark"),("camphor","japanese_camphor_bark"),("cedar","chinese_cedar_bark")):
    for k in "DN": Image.open(SRC/name/(k+".jpg")).convert("RGB").resize((1024,1024),Image.LANCZOS).save(BARK/("T_bark_%s_%s.jpg"%(key,k)),quality=92)
sheet=Image.new("RGB",(6*300,300))
for i,l in enumerate(LAYERS): sheet.paste(Image.open(OUT/("G%02d_A.png"%l[0])).convert("RGB").resize((300,300)),(i*300,0))
sheet.save(OUT.parent/"ground-zuid.jpg")
