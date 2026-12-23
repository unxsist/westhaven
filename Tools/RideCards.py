"""The pictures of the rides in the garage. Needs Pillow and numpy.
The game takes them itself: start it once with  -IslandTest -IslandPortraits  (any size, offscreen is fine). It leaves
<id>-look.png and <id>-mask.png for every ride in Saved/Portraits. Then:

    python Tools/RideCards.py [--from Saved/Portraits]

cuts them out, gives them the white rim of all other pictures and writes Art/Ready/Dashboard/T_WesthavenRides_<hash>.png
with Source/Eiland/Rides.inl. Import with Surfaces.py and compile. A ride without a picture shows the sign of its family.
"""
import argparse, hashlib, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
root=Path(__file__).resolve().parents[1]
ask=argparse.ArgumentParser(); ask.add_argument('--from',dest='src',default=str(root/'Saved/Portraits')); src=Path(ask.parse_args().src)
WIDE,HIGH,GAP,RIM=4096,4096,6,5                                    # twice as high since round six: a hundred and fifteen rides

def cut(look):
    im=np.asarray(Image.open(look).convert('RGB')).astype(np.float32)/255
    there=np.asarray(Image.open(look.with_name(look.name.replace('-look','-mask'))).convert('L')).astype(np.float32)/255
    # Glass writes no depth. Where something can be seen in front of the black it counts as well, and small holes are closed.
    seen=np.clip((im.max(2)-.035)*14,0,1); alpha=np.maximum(there,seen)
    solid=Image.fromarray((alpha*255).astype(np.uint8))
    shut=solid.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MinFilter(9))
    # What the black cannot reach from the outside is inside: a window he looks through gets the blue of the sky.
    flood=shut.point(lambda v:255 if v>40 else 0); w,h=flood.size; edge=Image.new('L',(w+2,h+2),0); edge.paste(flood,(1,1)); ImageDraw.floodfill(edge,(0,0),128)
    # But the gap under the arm of a digger or a crane is no window: whatever is that big stays open.
    tiny=edge.resize((w//8,h//8),Image.NEAREST); box=tiny.point(lambda v:0 if v==128 else 255).getbbox() or (0,0,1,1)
    for y in range(tiny.height):
        for x in range(tiny.width):
            if tiny.getpixel((x,y))!=0: continue
            ImageDraw.floodfill(tiny,(x,y),64)
            if (np.asarray(tiny)==64).sum()>.03*(box[2]-box[0])*(box[3]-box[1]): ImageDraw.floodfill(edge,(int((x+.5)*edge.width/tiny.width),int((y+.5)*edge.height/tiny.height)),128)
            tiny=tiny.point(lambda v:200 if v==64 else v)
    inside=np.asarray(edge.crop((1,1,w+1,h+1)))!=128
    full=np.where(inside,1.,alpha); sky=np.array([.62,.80,.93],np.float32)
    im=im*alpha[...,None]+sky*(full-alpha)[...,None]
    # A little more light and colour than on the stage: they are small, and lie on dark blue.
    grey=im.mean(2,keepdims=True); im=np.clip(grey+(im-grey)*1.12,0,None); im=im/np.maximum(full,1e-3)[...,None]
    bright=np.percentile(im[full>.9].max(1),97) if (full>.9).any() else 1
    im=np.clip(im*min(1.6,.97/max(bright,.05)),0,1)**.90
    # Dark glass and tyres keep a little blue of the evening in them, so that they are not holes.
    im=1-(1-im)*(1-np.array([.055,.075,.12],np.float32))
    whole=Image.fromarray((np.dstack([im,full])*255).astype(np.uint8),'RGBA'); box=whole.getchannel('A').point(lambda v:255 if v>30 else 0).getbbox()
    return whole.crop(box) if box else None

def small(im,scale):
    a=np.asarray(im).astype(np.float32); a[...,:3]*=a[...,3:]/255
    size=(max(1,round(im.width*scale)),max(1,round(im.height*scale)))
    chan=[Image.fromarray(a[...,k]).resize(size,Image.LANCZOS) for k in range(4)]
    out=np.dstack([np.asarray(c) for c in chan]); al=np.clip(out[...,3:],1e-3,255); out[...,:3]=out[...,:3]/al*255
    return Image.fromarray(np.clip(out,0,255).astype(np.uint8),'RGBA')

def sticker(im):
    pad=RIM+3; big=Image.new('RGBA',(im.width+2*pad,im.height+2*pad)); big.paste(im,(pad,pad))
    a=big.getchannel('A'); rim=a.point(lambda v:255 if v>110 else 0).filter(ImageFilter.MaxFilter(2*RIM+1)).filter(ImageFilter.GaussianBlur(1.3))
    out=Image.new('RGBA',big.size,(255,255,255,0)); out.putalpha(rim); return Image.alpha_composite(out,big)

looks=sorted(src.glob('*-look.png'))
if not looks: sys.exit(f'No portraits in {src}: run the game with -IslandTest -IslandPortraits first')
cuts=[(p.name[:-9],cut(p)) for p in looks]; empty=[n for n,c in cuts if c is None]; cuts=[(n,c) for n,c in cuts if c is not None]
for wide,high in [(470,300),(430,270),(390,250),(350,225),(310,200),(270,180),(230,150)]:
    done=[(n,sticker(small(c,min(wide/c.width,high/c.height)))) for n,c in cuts]; done.sort(key=lambda p:-p[1].height)
    sheet=Image.new('RGBA',(WIDE,HIGH),(255,255,255,0)); x=y=row=0; where={}
    for n,c in done:
        if x+c.width+GAP>WIDE: x=0; y+=row+GAP; row=0
        if y+c.height>HIGH: break
        sheet.paste(c,(x,y)); where[n]=(x,y,c.width,c.height); x+=c.width+GAP; row=max(row,c.height)
    if len(where)==len(done): break
else: sys.exit('They do not fit')
out=root/'Art/Ready/Dashboard'; out.mkdir(parents=True,exist_ok=True)
for old in out.glob('T_WesthavenRides_*.png'): old.unlink()
stem='T_WesthavenRides_'+hashlib.md5(sheet.tobytes()).hexdigest()[:10]; sheet.save(out/(stem+'.png'))
body=','.join('{"%s",{%d,%d,%d,%d}}'%((n,)+where[n]) for n in sorted(where))
(root/'Source/Eiland/Rides.inl').write_text(f'''// Generated by Tools/RideCards.py from the pictures the game takes of its own rides (-IslandPortraits).
namespace Dash {{ namespace Rides {{
constexpr auto Asset=TEXT("/Game/Island/Scenery/{stem}.{stem}");
constexpr float Wide={WIDE}.f,High={HIGH}.f;
struct Shot {{ const char* Id; Part Where; }};
constexpr int Count={len(where)};
constexpr Shot All[]={{{body}}};
}} }}
''')
print(stem,len(where),'rides at most',wide,'x',high,'; nothing to see of',empty)
