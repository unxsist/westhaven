"""Pack the Windows playtest photography, UI artwork and display type into one Unreal texture.
Run on the Windows PC with Pillow and numpy. Use --photograph after Photograph.ps1 to refresh vehicles.
"""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageFilter, ImageOps, ImageEnhance
import numpy as np
import argparse, math, hashlib

parser=argparse.ArgumentParser()
parser.add_argument("--photograph",action="store_true")
args=parser.parse_args()

root=Path(__file__).resolve().parents[1]
photos=root/'Builds/Windows/Eiland/Saved/Screenshots'
art=root/'Art'
sources=art/'Interface'
sheets=root/'output/imagegen'
output=art/'Ready/Dashboard'
output.mkdir(exist_ok=True)
transparent=(0,0,0,0)
navy='#102246'
white='#ffffff'
yellow='#ffdc31'
blue='#2782fd'
cyan='#32e6ff'
def blank(w,h):
    return Image.new('RGBA',(w,h),transparent)
def fit(im,w,h):
    return ImageOps.contain(im,(w,h),Image.Resampling.LANCZOS)
def center(im,item,x,y):
    im.alpha_composite(item,(int(x-item.width/2),int(y-item.height/2)))
def outline(im,color,width):
    im=ImageOps.expand(im,width+2)
    a=im.getchannel('A').filter(ImageFilter.MaxFilter(2*width+1))
    edge=Image.new('RGBA',im.size,color)
    edge.putalpha(a)
    return Image.alpha_composite(edge,im)
def subject(index):
    rgba=Image.open(photos/f'Vehicle{index}.png').convert('RGBA')
    raw=np.array(rgba,dtype=np.float32)
    r,g,b=raw[:,:,:3].transpose(2,0,1)
    key=np.clip((g-np.maximum(r,b)-16.)/27.,0.,1.)
    raw[:,:,3]=255*(1.-key)
    raw[:,:,1]=np.minimum(g,np.maximum(r,b)+10.)
    obj=Image.fromarray(raw.astype('uint8'))
    obj=ImageOps.mirror(obj.crop(obj.getbbox()))
    obj=ImageEnhance.Contrast(obj).enhance(1.13)
    obj=ImageEnhance.Color(obj).enhance(1.21)
    return outline(fit(obj,480,295),white,7)

def from_sheet(name,i):
    source=Image.open(sheets/(name+'.png')).convert('RGBA')
    w,h=source.width//3,source.height//2
    x,y=i%3*w,i//3*h
    src=np.array(source.crop((x,y,x+w,y+h)),dtype=np.float32)
    r,g,b=src[:,:,:3].transpose(2,0,1)
    key=np.clip((np.minimum(r,b)-g-38)/116.,0.,1.)
    src[:,:,3]*=(1.-key)
    im=Image.fromarray(src.astype('uint8'))
    # Clear tiny fragments of colour along the outside of a key.
    a=im.getchannel('A').filter(ImageFilter.MedianFilter(3))
    im.putalpha(a)
    return im.crop(a.getbbox())

def drawn(idx):
    # Small, high-contrast symbols. Kept in the source tree for offline rebuilding.
    im=blank(240,240)
    d=ImageDraw.Draw(im)
    if idx==0:
        for i,col in enumerate(['#59c777','#38c8ee','#82d961']):
            x=i*68+18
            y=62-i%2*22
            d.polygon([(x,y),(x+68,102-y),(x+68,250-y),(x,y+148)],col,navy,6)
        d.line([(27,143),(85,119),(155,164),(212,132)],white,14,'curve')
        d.ellipse((91,14,191,114),'#ff4a24',navy,6)
        d.polygon([(94,84),(187,84),(141,152)],'#ff4a24')
        d.ellipse((119,43,163,87),white)
    elif idx==1:
        d.line([(44,205),(75,32)],navy,14)
        for i in range(6):
            for j in range(4):
                def pt(k,l):return (74+k*23-l*4,33+26*l+12*math.sin(1.1*k))
                d.polygon([pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1)],navy if (i+j)%2 else white)
    elif idx==2:
        for x in (24,126):
            d.ellipse((x,47,x+87,137),outline='#eb880b',width=15)
        d.rectangle((109,125,133,191),'#eb880b')
        d.rounded_rectangle((62,181,179,210),9,navy)
        d.pieslice((58,-11,181,153),0,180,'#eb880b')
        d.rounded_rectangle((58,32,181,105),10,yellow)
        d.pieslice((58,-21,181,143),0,180,yellow)
        d.polygon([(120+math.sin(i*math.pi/5)*[36,16][i%2],82-math.cos(i*math.pi/5)*[36,16][i%2]) for i in range(10)],'#ef7d0f')
    elif idx==3:
        pts=[(126,21),(62,132),(107,132),(80,218),(190,93),(142,93),(183,21)]
        d.polygon([(x+7,y+6) for x,y in pts],'#ff8a08')
        d.polygon(pts,yellow)
    elif idx==4:
        for x in (30,81):
            d.line([(x,206),(x+46,184),(x+18,158),(x+52,135)],navy,17,'curve')
        d.ellipse((74,22,209,161),navy)
        d.ellipse((113,39,201,146),'#a6c8ed')
        d.ellipse((132,60,182,127),navy)
    else:
        d.ellipse((20,20,220,220),white,navy,7)
        for a,b,r in [(120,120,41)]+[(120+math.sin(t*math.pi*.4)*83,120-math.cos(t*math.pi*.4)*83,19) for t in range(5)]:
            d.polygon([(a+math.sin(i*math.pi*.4)*r,b-math.cos(i*math.pi*.4)*r) for i in range(5)],navy)
            d.line([(120,120),(a,b)],navy,5)
    return outline(im.crop(im.getbbox()),white,7)

def control(name):
    """Keep the silhouettes distinct when the controller legend is only 54 pixels high."""
    im=blank(256,256)
    d=ImageDraw.Draw(im)
    def line(points,ink,width):
        d.line(points,ink,width,'curve')
        rad=width//2
        for x,y in points:
            d.ellipse((x-rad,y-rad,x+rad,y+rad),ink)
    def arrow(x,y,dx,dy,ink):
        # Unit direction, with the point at (x,y).
        def point(u,v):return x+dx*u-dy*v,y+dy*u+dx*v
        d.polygon([point(0,0),point(-55,53),point(-55,20),point(-126,20),
                   point(-126,-20),point(-55,-20),point(-55,-53)],ink)
    if name=='Gas':
        for x,ink in [(22,'#17ba6e'),(111,'#62ee79')]:
            pts=[(x,49),(x+50,49),(x+111,128),(x+50,207),(x,207),(x+59,128)]
            d.polygon(pts,ink,navy,8)
            d.polygon([(x+14,58),(x+46,58),(x+64,81),(x+31,81)],'#a5ffc2')
    elif name=='Brake':
        red='#ff4933'
        d.ellipse((44,44,212,212),red,navy,8)
        d.arc((20,20,236,236),137,223,red,16)
        d.arc((20,20,236,236),317,403,red,16)
        for x in (93,135):d.rounded_rectangle((x,88,x+28,168),7,white)
    elif name in ('Walk','Sprint','Jump'):
        # Side-view sports pictograms. Different poses read without text.
        pose={
            'Walk':((138,41),[(69,132),(91,90),(127,80),(157,117),(192,122)],
                    [(66,224),(101,187),(119,139),(158,168),(178,224)]),
            'Sprint':((184,48),[(44,91),(94,76),(148,88),(172,126),(219,99)],
                      [(38,172),(85,190),(113,140),(171,150),(147,215)]),
            'Jump':((139,47),[(58,28),(91,76),(132,89),(174,79),(203,24)],
                    [(40,140),(81,176),(124,148),(174,140),(197,184)])}[name]
        head,arms,legs=pose
        if name=='Sprint':
            for x,y in [(19,119),(44,141)]:line([(x,y),(x+40,y)],yellow,11)
        if name=='Jump':
            d.ellipse((69,219,193,234),yellow)
            for x in (100,130,160):line([(x,188),(x,202)],cyan,9)
        line(legs,navy,26)
        line(arms,navy,21)
        line([legs[2],arms[2]],blue,46)
        line([arms[2],arms[1]],blue,26)
        line([arms[2],arms[3]],blue,26)
        line([head],yellow,46)
    elif name=='Exit':
        d.rounded_rectangle((34,30,166,224),16,navy)
        d.polygon([(46,44),(125,62),(125,218),(46,209)],blue)
        d.ellipse((92,126,113,147),white)
        arrow(239,128,1,0,navy)
        arrow(234,120,1,0,yellow)
    elif name=='Reset':
        d.arc((26,24,227,225),-175,129,navy,44)
        d.arc((35,33,218,216),-172,125,'#45e2fa',26)
        d.polygon([(12,83),(108,111),(43,180)],navy)
        d.polygon([(23,95),(93,115),(47,163)],cyan)
        d.ellipse((99,96,155,152),yellow,navy,8)
    elif name=='Look':
        d.polygon([(12,128),(61,75),(104,57),(152,57),(195,75),(244,128),
                   (195,181),(152,199),(104,199),(61,181)],white,navy,9)
        d.ellipse((63,63,193,193),cyan,navy,8)
        d.ellipse((90,90,166,166),navy)
        d.ellipse((131,88,157,114),white)
    elif name=='Land':
        d.polygon([(10,105),(34,117),(40,148),(191,191),(217,182),(203,161),
                   (151,144),(69,61),(44,56),(86,125),(44,112),(28,78),(10,74)],blue,navy,7)
        line([(44,219),(220,219)],navy,16)
        arrow(187,134,0,1,yellow)
    elif name=='Height':
        arrow(77,20,0,-1,'#27dd89')
        arrow(180,236,0,1,yellow)
    elif name=='Tow':
        d.arc((42,68,197,225),-28,207,navy,44)
        d.arc((51,77,188,216),-26,204,yellow,26)
        line([(184,130),(184,99),(125,67)],navy,40)
        line([(184,130),(184,99),(125,67)],yellow,21)
        d.ellipse((86,15,164,93),yellow,navy,9)
        d.ellipse((111,40,139,68),navy)
    elif name=='Horn':
        d.polygon([(16,94),(77,94),(147,35),(147,221),(77,162),(16,162)],yellow,navy,9)
        d.rectangle((19,96,54,159),blue)
        for r in (55,94):d.arc((141-r,128-r,141+r,128+r),-48,48,cyan,16)
    else:
        raise ValueError(name)
    return outline(im.crop(im.getbbox()),white,7)

images={}
for i in range(6):
    original=sources/f'Photo{i}.png'
    if args.photograph:
        subject(i).save(original)
    images['Photo'+str(i)]=Image.open(original).convert('RGBA')
    images['Ride'+str(i)]=fit(from_sheet('Vehicles',i),396,270) if (sheets/'Vehicles.png').exists() else fit(images['Photo'+str(i)],384,244)
    images['Badge'+str(i)]=fit(from_sheet('Actions',i) if (sheets/'Actions.png').exists() else drawn(i),228,228)

for symbol in ('Gas','Brake','Exit','Walk','Sprint','Jump','Reset','Look','Land','Height','Tow','Horn'):
    images[symbol]=fit(control(symbol),220,220)

for i in range(11):
    # Use clean thumbnails. A regular replay already contains the new HUD.
    images['Trip'+str(i)]=Image.open(sources/f'Trip{i}.png').convert('RGBA')

for name,w,h,r in [('Pill',256,96,48),('Cap',132,132,34),('Circle',160,160,80),('Plate',480,200,30),('Card',480,326,35)]:
    im=blank(w,h)
    ImageDraw.Draw(im).rounded_rectangle((0,0,w-1,h-1),r,white)
    images[name]=im

im=blank(468,468)
d=ImageDraw.Draw(im)
d.ellipse((17,23,451,457),(2,12,44,138))
d.ellipse((14,14,454,454),(8,23,53,232),white,9)
d.ellipse((30,30,438,438),(9,27,64),outline=(46,76,121),width=4)
for i in range(44):
    a=140+i*6
    d.arc((43,43,425,425),a,a+4,'#40537a',21)
    if i%4==0:d.arc((71,71,397,397),a,a+1.6,'#a4bddf',11)
images['Dial']=im
im=blank(468,468)
ImageDraw.Draw(im).arc((43,43,425,425),140,144,white,21)
images['Tick']=im
im=blank(128,128)
ImageDraw.Draw(im).line([(43,16),(88,64),(43,112)],white,24,'curve')
images['Next']=im
im=blank(224,128)
d=ImageDraw.Draw(im)
for i in range(7):
    for j in range(4):
        if (i+j)%2==0:
            x,y=i*28+(3-j)*7,j*31
            d.polygon([(x,y),(x+28,y),(x+21,y+31),(x-7,y+31)],white)
images['Checks']=im

# Atlas glyphs use their own bearings. HUD text remains live and keeps Dutch key prompts sharp.
metrics={}
for style,file in enumerate(['Barlow-ExtraBold.ttf','BarlowCondensed-BlackItalic.ttf']):
    font=ImageFont.truetype(str(art/'Fonts'/file),98)
    height=-font.getbbox('H',anchor='ls')[1]
    for code in range(32,127):
        char=chr(code)
        a,b,c,e=font.getbbox(char,anchor='ls')
        im=blank(c-a+6,e-b+6)
        ImageDraw.Draw(im).text((3-a,3-b),char,white,font=font,anchor='ls')
        key='Letter%d_%03d'%(style,code)
        images[key]=im
        metrics[key]=(a-3,b-3,font.getlength(char),height)

atlas=blank(4096,4096)
x=y=6
row=0
pos={}
for k,im in sorted(images.items(),key=lambda item:-item[1].height):
    if x+im.width+6>4096:
        x=6
        y+=row+9
        row=0
    assert y+im.height<4090
    atlas.alpha_composite(im,(x,y))
    pos[k]=(x,y,*im.size)
    row=max(row,im.height)
    x+=im.width+9
stem='T_Westhaven_'+hashlib.sha256(atlas.tobytes()).hexdigest()[:10]
for old in output.glob('T_Westhaven_*.png'):
    if old.stem!=stem: old.unlink()
atlas.save(output/(stem+'.png'))
with (root/'Source/Eiland/Dashboard.inl').open('w',encoding='utf8',newline='\n') as f:
    f.write('// Generated by Tools/BuildUI.py from the UI atlas.\nnamespace Dash {\n')
    f.write('constexpr auto Asset=TEXT("/Game/Island/Scenery/'+stem+'.'+stem+'");\n')
    f.write('struct Part { int X,Y,W,H; };\nstruct Glyph { Part UV; double X,Y,Advance,Height; };\n')
    def item(name):return '{%d,%d,%d,%d}'%pos[name]
    for k in images:
        if k not in metrics and not k[-1].isdigit():
            f.write('constexpr Part '+k+'='+item(k)+';\n')
    for kind,n in [('Photo',6),('Ride',6),('Badge',6),('Trip',11)]:
        f.write('constexpr Part '+kind+'[]={'+','.join(item(kind+str(i)) for i in range(n))+'};\n')
    f.write('constexpr Glyph Type[2][95]={\n')
    for style in range(2):
        f.write('{\n')
        for code in range(32,127):
            k='Letter%d_%03d'%(style,code)
            f.write('{'+item(k)+',%d,%d,%.5f,%d},\n'%metrics[k])
        f.write('},\n')
    f.write('};\n}\n')
print(stem,'height',y+row)
atlas.thumbnail((1024,1024))
atlas.save(root/'DashboardProof.png')
