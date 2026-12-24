"""Put all the symbols, faces and small portraits of the interface in one sheet, and the photographs of the places in another.
Needs Pillow. Writes Art/Ready/Dashboard/T_WesthavenPlay_<hash>.png, T_WesthavenPlaces_<hash>.png and Source/Eiland/Icons.inl.
The symbols come from Art/Interface/sticker/<Name>.png (Tools/CutStickers.py): a new one there gets its name in the code by itself.
usage: BuildIcons.py [--art <the Art folder where the faces and the photographs lie, when that is another one>]
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageOps
import hashlib, sys

root=Path(__file__).resolve().parents[1]
output=root/'Art/Ready/Dashboard'
store=[root/'Art/Interface']+([Path(sys.argv[sys.argv.index('--art')+1])/'Interface'] if '--art' in sys.argv else [])
def find(name): return next((p/name for p in store if (p/name).exists()),root/'none')
navy='#102246'; white='#ffffff'; yellow='#ffdc31'; coral='#ff5031'; steel='#b9cbe6'
K,Big=4,288

def sticker(im,edge=7):
    "As large as it fits, with a white rim round it."
    im=im.convert('RGBA'); im.thumbnail((Big-2*edge-4,Big-2*edge-4),Image.Resampling.LANCZOS)
    im=ImageOps.expand(im,edge+2)
    a=im.getchannel('A').filter(ImageFilter.MaxFilter(2*edge+1)).filter(ImageFilter.GaussianBlur(.9))
    rim=Image.new('RGBA',im.size,white); rim.putalpha(a)
    return Image.alpha_composite(rim,im)

def mouse(which=''):
    "The mouse seen from above, with the button that is meant in red."
    size=(256*K,256*K); im=Image.new('RGBA',size,(0,0,0,0)); d=ImageDraw.Draw(im)
    b=lambda *v:[x*K for x in v]
    d.rounded_rectangle(b(44,8,212,248),84*K,navy); d.rounded_rectangle(b(56,20,200,236),72*K,white)
    shape=Image.new('L',size,0); ImageDraw.Draw(shape).rounded_rectangle(b(56,20,200,236),72*K,255)
    lit=Image.new('RGBA',size,(0,0,0,0)); g=ImageDraw.Draw(lit)
    for y in range(20,237): g.rectangle(b(56,y,200,y+1),(16,60,140,int(70*max(0,(y-70)/166))))
    if which in('left','right'): g.rectangle(b(*((56,20,126,116) if which=='left' else (130,20,200,116))),coral)
    im.alpha_composite(Image.composite(lit,Image.new('RGBA',size,(0,0,0,0)),shape)); d=ImageDraw.Draw(im)
    d.line(b(128,24,128,116),navy,9*K); d.line(b(58,118,198,118),navy,9*K)
    d.rounded_rectangle(b(110,46,146,102),18*K,yellow if which=='wheel' else steel,navy,8*K)
    if which=='wheel':
        for s in(-1,1): d.polygon(b(128,74+s*62,108,74+s*40,148,74+s*40),yellow,navy,5*K)
    return sticker(im.resize((256,256),Image.Resampling.LANCZOS).crop((40,4,216,252)))

glued=next((p/'sticker' for p in store if (p/'sticker/Pot.png').exists()),root/'none')
images={f.stem:sticker(Image.open(f)) for f in sorted(glued.glob('*.png')) if f.stem not in('Paint','Pot')}
images.update(Mouse=mouse(),MouseLeft=mouse('left'),MouseRight=mouse('right'),MouseWheel=mouse('wheel'))
# A pot of paint, and the paint by itself in grey: the game gives it its colour. Both have the same frame.
pot,paint=[Image.open(glued/n) for n in('Pot.png','Paint.png')]
images['Pot']=sticker(pot); images['Paint']=ImageOps.expand(paint.resize((images['Pot'].width-18,images['Pot'].height-18),Image.Resampling.LANCZOS),9)

def portrait(source,size,keep=1.):
    "The figure fills the square; `keep` cuts it off below, so clothes show larger."
    im=Image.open(source).convert('RGBA'); x0,y0,x1,y1=im.getchannel('A').point(lambda a:255*(a>24)).getbbox()
    y1=y0+int((y1-y0)*keep); side=int(max(x1-x0,y1-y0)*1.04); mid=(x0+x1)//2
    out=Image.new('RGBA',(side,side),(0,0,0,0)); cut=im.crop((x0,y0,x1,y1))
    out.paste(cut,((side-cut.width)//2,side-cut.height if keep<1. or y1>=im.height-2 else (side-cut.height)//2))
    return out.resize((size,size),Image.Resampling.LANCZOS)
def spare(name,size): return ImageOps.pad(images[name],(size,size))
# The faces of the people in the story, photographed from the figures themselves (Tools/hero).
faces=[]
for i,who in enumerate(('kees','noor','pim','fenna','pluis','rikkie','sanne','flip')):
    source=find(f'story/face_{who}.png')
    images['Face%d'%i]=portrait(source,256) if source.exists() else spare('Dolphin' if who=='flip' else 'Smile',256)
    faces.append('Face%d'%i)
# Small portraits of everything in the dressing room, in the order of IslandHero.inl.
parts={}
for kind,count,other in (('Head',9,'Smile'),('Outfit',9,'Shirt'),('Hat',11,'Helmet')):
    parts[kind]=[]
    for i in range(count):
        source=find(f'story/{kind.lower()}_{i}.png')
        images[f'{kind}{i}']=portrait(source,200,.74 if kind=='Outfit' else 1.) if source.exists() else spare(other,200)
        parts[kind].append(f'{kind}{i}'); faces.append(f'{kind}{i}')
# Photographs of all the places for the map: Art/Interface/Trip0.png and up (Tools/TripCards.py).
places={}
for i in range(120):
    source=find(f'Trip{i}.png')
    if not source.exists(): break
    im=Image.open(source).convert('RGBA'); clear=Image.new('RGBA',im.size,(20,60,140,255)); clear.alpha_composite(im); places[i]=clear.crop((3,3,im.width-3,im.height-3))

# And of every place that has no trip: Art/Interface/plek/<its number>.png (Tools/PlekFoto.py).
trips=len(places); own=[]
for source in sorted((root/'Art/Interface/plek').glob('*.png'),key=lambda p:int(p.stem)): own.append(int(source.stem)); places[trips+len(own)-1]=Image.open(source).convert('RGBA')

def pack(name,todo,wide,high,gap=8):
    atlas=Image.new('RGBA',(wide,high),(0,0,0,0)); x=y=6; row=0; pos={}
    for key,im in sorted(todo.items(),key=lambda item:-item[1].height):
        if x+im.width+6>wide: x=6; y+=row+gap; row=0
        assert y+im.height<high-4,(name,key)
        atlas.alpha_composite(im,(x,y)); pos[key]=(x,y,*im.size); row=max(row,im.height); x+=im.width+gap
    stem=name+'_'+hashlib.sha256(atlas.tobytes()).hexdigest()[:10]
    output.mkdir(parents=True,exist_ok=True)
    for old in output.glob(name+'_*.png'):
        if old.stem!=stem: old.unlink()
    (output/(stem+'.png')).unlink(missing_ok=True); atlas.save(output/(stem+'.png')); print(stem,'height',y+row); return stem,pos,atlas
play,pos,atlas=pack('T_WesthavenPlay',images,4096,4096)
# The photographs of the places: half a sheet (8 MB on the card, all the time) as long as each can be shown sharp on it, otherwise a whole one (16 MB).
def fits(sizes,high):
    x=y=6; row=0
    for w,h in sorted(sizes,key=lambda s:-s[1]):
        if x+w+6>4096: x=6; y+=row+8; row=0
        if y+h>=high-4: return False
        row=max(row,h); x+=w+8
    return True
for high,size in ((2048,(400,232)),(2048,(384,223)),(2048,(366,212)),(2048,(350,203)),(4096,(400,232)),(4096,(350,203)),(4096,(304,176))):
    if fits([im.size for i,im in places.items() if i<trips]+[size]*len(own),high): break
places={i:im if i<trips else im.resize(size,Image.Resampling.LANCZOS) for i,im in places.items()}; print(len(own),'own photographs of',size,'on',high)
photo,spot,_=pack('T_WesthavenPlaces',places,4096,high)
cell=lambda p:'{%d,%d,%d,%d}'%p
with (root/'Source/Eiland/Icons.inl').open('w',encoding='utf8',newline='\n') as f:
    f.write('// Generated by Tools/BuildIcons.py.\nnamespace Dash { namespace Play {\n')
    f.write('constexpr auto Asset=TEXT("/Game/Island/Scenery/%s.%s");\nconstexpr float Size=4096.f;\n'%(play,play))
    for name in images:
        if name not in faces: f.write('constexpr Part %s=%s;\n'%(name,cell(pos[name])))
    f.write('constexpr Part Face[]={'+','.join(cell(pos[name]) for name in faces[:8])+'};\n')
    for kind,names in parts.items(): f.write('constexpr Part %s[]={'%kind+','.join(cell(pos[name]) for name in names)+'};\n')
    f.write('// The photographs of the places, in the order of the trips, on a sheet of their own.\nconstexpr auto Photos=TEXT("/Game/Island/Scenery/%s.%s");\n'%(photo,photo))
    f.write('constexpr float PhotoWide=4096.f,PhotoHigh=%d.f;\nconstexpr int Places=%d;\n'%(high,len(places)))
    f.write('constexpr Part Place[]={'+(','.join(cell(spot[i]) for i in places) or '{0,0,1,1}')+'};\n')
    f.write('// Which place of the map each photograph after those of the trips belongs to (Spot::mark).\nconstexpr int Trips=%d;\nconstexpr int Marks[]={%s};\n} }\n'%(trips,','.join(map(str,own)) or '-1'))
if '--proof' in sys.argv:
    back=Image.new('RGBA',atlas.size,(60,120,70,255)); back.alpha_composite(atlas); back.convert('RGB').resize((2048,2048)).save(sys.argv[sys.argv.index('--proof')+1])
