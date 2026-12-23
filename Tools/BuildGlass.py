"""The glass of the interface: letters, plates, rims of light, soft shadows, rings and sparkles in one sheet.
Everything is white, or grey where it is shaded, so that the game can give it any colour.
Needs Pillow and numpy. Writes Art/Ready/Dashboard/T_WesthavenGlass_<hash>.png and Source/Eiland/Dashboard.inl.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import hashlib, math, sys
import numpy as np

root=Path(__file__).resolve().parents[1]
output=root/'Art/Ready/Dashboard'
fonts=next(p for p in (root/'Art/Fonts',Path(__file__).resolve().parents[4]/'Art/Fonts') if p.exists())
Wide,High=4096,2048

def sheet(w,h):
    y,x=np.mgrid[0:h,0:w].astype(np.float32); return x+.5,y+.5
def picture(alpha,light=1.):
    a=np.clip(alpha,0,1); g=np.clip(np.broadcast_to(np.asarray(light,np.float32),a.shape),0,1)
    return Image.fromarray(np.dstack([g*255]*3+[a*255]).round().astype(np.uint8),'RGBA')
def box(w,h,r,inset=0.):
    "Distance to the edge of a plate with round corners, negative inside."
    x,y=sheet(w,h); a=np.abs(x-w/2)-(w/2-inset-r); b=np.abs(y-h/2)-(h/2-inset-r)
    return np.hypot(np.maximum(a,0),np.maximum(b,0))+np.minimum(np.maximum(a,b),0)-r
def edge(d,soft=1.): return np.clip(.5-d/soft,0,1)
def ease(t): t=np.clip(t,0,1); return t*t*(3-2*t)
def blur(alpha,s): return np.asarray(Image.fromarray((np.clip(alpha,0,1)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(s))).astype(np.float32)/255

images={}
def plate(name,w,h,r,low=.8):
    x,y=sheet(w,h); images[name]=picture(edge(box(w,h,r)),1-(1-low)*ease(y/h))
# Plates that are cut in nine: the corners take 64 pixels.
plate('Body',192,192,64)
d=box(192,192,64); x,y=sheet(192,192)
images['Rim']=picture(edge(d)*(1-edge(d+5.)),1.); a=np.asarray(images['Rim']).copy(); a[...,3]=(a[...,3]*(1-.78*ease(y/150))).astype(np.uint8); images['Rim']=Image.fromarray(a,'RGBA')
images['Edge']=picture(edge(d)*(1-edge(d+9.)),1.)
images['Gloss']=picture(edge(box(192,192,56,8))*(1-ease((y-8)/70))*.55)
images['Soft']=picture(blur(edge(box(256,256,64,48)),17))
# A key of the keyboard: the face, and below it the front that lies in the shade.
face=edge(box(160,144,34)); front=edge(box(160,160,38)); x,y=sheet(160,160)
light=np.full((160,160),.60,np.float32); top=np.zeros((160,160),np.float32); top[:144]=face
light=light*(1-top)+top*(1-.07*ease(y/144)); images['Cap']=picture(front,light)
# Round things.
n=320; x,y=sheet(n,n); r=np.hypot(x-n/2,y-n/2)
images['Circle']=picture(edge(r-n/2+1),1-.2*ease(y/n))
images['Halo']=picture(edge(r-n/2+1)*edge(-(r-n/2+9))*(1-.78*ease(y/(n*.8))))
shine=edge((np.hypot((x-n/2)/1.18,y-n*.30)-n*.33)/2.)*edge(r-n/2+16)
images['Glint']=picture(shine*(1-ease((y-10)/(n*.44)))*.62)
images['Blur']=picture(blur(edge(np.hypot(*(np.array(sheet(384,384))-192))-140),18))
def ring(name,n,outer,thick):
    x,y=sheet(n,n); r=np.hypot(x-n/2,y-n/2); images[name]=picture(edge(r-outer)*edge(outer-thick-r))
ring('Ring',512,251,40); ring('Thin',512,251,13)
n=512; x,y=sheet(n,n); r=np.hypot(x-n/2,y-n/2); a=np.degrees(np.arctan2(y-n/2,x-n/2))%360
ticks=np.zeros((n,n),np.float32)
for i in range(28):                       # from half past seven to half past four, as on every speedometer
    if i>27: continue
    at=135+i*10.; off=(a-at+180)%360-180; big=i%3==0
    ticks=np.maximum(ticks,edge(np.abs(off)*np.pi/180*r-(3.6 if big else 2.))*edge(r-197)*edge((171 if big else 183)-r)*(1. if big else .6))
images['Ticks']=picture(ticks)
n=256; x,y=sheet(n,n); r=np.hypot(x-n/2,y-n/2)/(n/2); images['Glow']=picture(np.clip(1-r,0,1)**2.2)
n=384; x,y=sheet(n,n); r=np.hypot(x-n/2,y-n/2)/(n/2); a=np.arctan2(y-n/2,x-n/2)
images['Rays']=picture(ease((np.cos(a*12)+.15)*3.)*np.clip(1-r,0,1)**1.1*ease(r*5))
n=160; x,y=sheet(n,n); u,v=np.abs(x-n/2)/(n/2),np.abs(y-n/2)/(n/2); images['Spark']=picture(np.clip((1-(np.sqrt(u)+np.sqrt(v)))*4.,0,1)+np.clip(1-np.hypot(u,v)*2.6,0,1)**2)
images['Flat']=picture(np.ones((24,24)))
images['Fade']=picture(ease(sheet(24,256)[1]/256))          # nothing above, everything below
def drawn(name,w,h,draw,shade=1.):
    k=4; im=Image.new('L',(w*k,h*k),0); draw(ImageDraw.Draw(im),k); a=np.asarray(im.resize((w,h),Image.Resampling.LANCZOS)).astype(np.float32)/255; images[name]=picture(a,shade)
def path(pts,wide):
    def go(d,k):
        d.line([(x*k,y*k) for x,y in pts],255,int(wide*k),'curve')
        for x,y in pts: d.ellipse(((x-wide/2)*k,(y-wide/2)*k,(x+wide/2)*k,(y+wide/2)*k),255)
    return go
drawn('Next',160,160,path([(56,26),(108,80),(56,134)],30))
drawn('Tick',160,160,path([(28,86),(66,124),(134,42)],30))
drawn('Cross',160,160,lambda d,k:(path([(36,36),(124,124)],30)(d,k),path([(124,36),(36,124)],30)(d,k)))
drawn('Plus',160,160,lambda d,k:(path([(80,28),(80,132)],32)(d,k),path([(28,80),(132,80)],32)(d,k)))
# The arrow of the compass, and the tail of a balloon.
def nav(d,k):
    pts=[(80,10),(142,142),(80,112),(18,142)]; d.polygon([(x*k,y*k) for x,y in pts],255); path(pts+[pts[0]],12)(d,k)
drawn('Nav',160,160,nav)
drawn('Tail',128,96,lambda d,k:d.polygon([(8*k,0),(104*k,0),(24*k,92*k)],255))
def star(d,k):
    pts=[(80+math.sin(i*math.pi/5)*(66 if i%2==0 else 33),86-math.cos(i*math.pi/5)*(66 if i%2==0 else 33)) for i in range(10)]
    d.polygon([(x*k,y*k) for x,y in pts],255); path(pts+[pts[0]],14)(d,k)
drawn('Outline',160,160,star)              # the shape of a star, for one he still has to win
def checks(d,k):
    for i in range(8):
        for j in range(4):
            if (i+j)%2==0: x,y=i*30+(3-j)*7,j*32; d.polygon([(q*k,w*k) for q,w in ((x,y),(x+30,y),(x+23,y+32),(x-7,y+32))],255)
drawn('Checks',260,128,checks)
plate('Pill',256,96,48); plate('Plate',480,200,44); plate('Card',480,326,44)

# The letters: Barlow for what is said, the wide slanted one for what is shouted, and a third time that one with a thick
# edge to lie under it. All with their own bearings, so the words stay alive.
Extra='ÀÁÂÄÇÈÉÊËÌÍÎÏÑÒÓÔÖÙÚÛÜàáâäçèéêëìíîïñòóôöùúûü’‘“”…–×•°€'
Signs=[chr(c) for c in range(32,127)]+list(Extra)
metrics={}
for style,(file,size,fat) in enumerate([('Barlow-ExtraBold.ttf',88,0),('BarlowCondensed-BlackItalic.ttf',150,0),('BarlowCondensed-BlackItalic.ttf',150,13)]):
    font=ImageFont.truetype(str(fonts/file),size); height=-font.getbbox('H',anchor='ls')[1]; edge_=3+fat
    for i,char in enumerate(Signs):
        a,b,c,e=font.getbbox(char,anchor='ls'); im=Image.new('RGBA',(max(1,c-a)+2*edge_,max(1,e-b)+2*edge_),(255,255,255,0))
        ImageDraw.Draw(im).text((edge_-a,edge_-b),char,'#ffffff',font=font,anchor='ls',stroke_width=fat,stroke_fill='#ffffff')
        key='Letter%d_%03d'%(style,i); images[key]=im; metrics[key]=(a-edge_,b-edge_,font.getlength(char),height)

atlas=Image.new('RGBA',(Wide,High),(255,255,255,0)); x=y=6; row=0; pos={}
for k,im in sorted(images.items(),key=lambda item:-item[1].height):
    if x+im.width+6>Wide: x=6; y+=row+8; row=0
    assert y+im.height<High-4,k
    atlas.paste(im,(x,y)); pos[k]=(x,y,*im.size); row=max(row,im.height); x+=im.width+8
stem='T_WesthavenGlass_'+hashlib.sha256(atlas.tobytes()).hexdigest()[:10]
output.mkdir(parents=True,exist_ok=True)
for old in output.glob('T_WesthavenGlass_*.png'):
    if old.stem!=stem: old.unlink()
atlas.save(output/(stem+'.png'))
cell=lambda n:'{%d,%d,%d,%d}'%pos[n]
with (root/'Source/Eiland/Dashboard.inl').open('w',encoding='utf8',newline='\n') as f:
    f.write('// Generated by Tools/BuildGlass.py from the sheet it draws.\nnamespace Dash {\n')
    f.write('constexpr auto Asset=TEXT("/Game/Island/Scenery/%s.%s");\nconstexpr float Wide=%d.f,High=%d.f;\n'%(stem,stem,Wide,High))
    f.write('struct Part { int X,Y,W,H; };\nstruct Glyph { Part UV; double X,Y,Advance,Height; };\n')
    for k in images:
        if k not in metrics: f.write('constexpr Part %s=%s;\n'%(k,cell(k)))
    f.write('constexpr int Letters=%d;\n// The signs after the first 95, in their order in the table.\nconstexpr uint16 Extra[]={%s};\n'%(len(Signs),','.join('0x%x'%ord(c) for c in Extra)))
    f.write('constexpr int At(int Code)\n{\n    if(Code>=32 && Code<127) return Code-32;\n    for(int i=0;i<Letters-95;i++) if(Extra[i]==Code) return 95+i;\n    return 0;\n}\n')
    f.write('constexpr Glyph Type[3][%d]={\n'%len(Signs))
    for style in range(3):
        f.write('{\n')
        for i in range(len(Signs)):
            k='Letter%d_%03d'%(style,i); f.write('{'+cell(k)+',%d,%d,%.5f,%d},\n'%metrics[k])
        f.write('},\n')
    f.write('};\n}\n')
print(stem,'height',y+row)
if len(sys.argv)>1:
    back=Image.new('RGBA',(Wide,High),(40,70,130,255)); back.alpha_composite(atlas); back.convert('RGB').save(sys.argv[1])
