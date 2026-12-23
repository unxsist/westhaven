"""What only the big map has: the sea monster in the corner (its head, its back and its tail, so that they can go up and down by
themselves), the rose of the winds and a cloud seen from above. All of it drawn here, nothing fetched. Needs Pillow and numpy.
Writes Art/Ready/Dashboard/T_WesthavenKaart_<hash>.png (Surfaces.py brings it into the game) and Source/Eiland/ChartArt.inl.
usage: BuildKaart.py [--proof picture.png]"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import hashlib, sys
import numpy as np
root=Path(__file__).resolve().parents[1]; output=root/'Art/Ready/Dashboard'
K=3
def rgb(h): return np.array([int(h[i:i+2],16) for i in(1,3,5)],float)/255
navy,white,skin,belly,fin,coral=map(rgb,('#102246','#ffffff','#2fb894','#dcf6b8','#ffb52e','#ff5031'))
def grid(w,h): return np.meshgrid((np.arange(w*K)+.5)/K,(np.arange(h*K)+.5)/K)
def cover(d,soft=.8): return np.clip(.5-d/soft,0,1)
def bezier(p,n=90):
    p=np.array(p,float); t=np.linspace(0,1,n)[:,None]; m=len(p)-1; q=np.zeros((n,2))
    from math import comb
    for i in range(m+1): q+=comb(m,i)*t**i*(1-t)**(m-i)*p[i]
    return q
def tube(X,Y,line,radii):
    "How far every point lies outside a tube along a line; and how far across it (-1 on the left, 1 on the right) and along it."
    best=np.full(X.shape,1e9); side=np.zeros(X.shape); along=np.zeros(X.shape); n=len(line)
    way=np.gradient(line,axis=0); way/=np.linalg.norm(way,axis=1)[:,None]
    r=np.interp(np.linspace(0,1,n),np.linspace(0,1,len(radii)),radii)
    for i in range(n):
        dx,dy=X-line[i,0],Y-line[i,1]; d=np.hypot(dx,dy)-r[i]; m=d<best
        best[m]=d[m]; side[m]=((dx*-way[i,1]+dy*way[i,0])/r[i])[m]; along[m]=i/(n-1)
    return best,side,along
def poly(size,points):
    im=Image.new('L',(size[0]*K,size[1]*K),0); ImageDraw.Draw(im).polygon([(x*K,y*K) for x,y in points],255); return np.asarray(im,float)/255
class Sheet:
    def __init__(s,w,h): s.c=np.zeros((h*K,w*K,3)); s.a=np.zeros((h*K,w*K)); s.X,s.Y=grid(w,h); s.size=(w,h)
    def put(s,mask,colour):
        colour=np.broadcast_to(colour,s.c.shape); m=mask[...,None]; a=s.a[...,None]; out=m+a*(1-m)
        s.c=np.where(out>1e-6,(colour*m+s.c*a*(1-m))/np.maximum(out,1e-6),0); s.a=out[...,0]
    def picture(s,sticker=6):
        "With a dark line and a white rim round it, like every other picture of the game."
        im=Image.fromarray((np.dstack([s.c,s.a])*255).round().astype(np.uint8),'RGBA')
        if sticker:
            a=im.getchannel('A'); grow=lambda r:a.filter(ImageFilter.GaussianBlur(r*.55)).point(lambda v:min(255,int(max(0,v-20)*4)))
            back=Image.new('RGBA',im.size,(255,255,255,0)); rim=Image.new('RGBA',im.size,(255,255,255,255)); rim.putalpha(grow(sticker*K)); back.alpha_composite(rim)
            line=Image.new('RGBA',im.size,(16,34,70,255)); line.putalpha(grow(2.6*K)); back.alpha_composite(line); back.alpha_composite(im); im=back
        return im.resize(s.size,Image.Resampling.LANCZOS)
def body(s,line,radii,spikes,flip=1):
    d,side,along=tube(s.X,s.Y,line,radii); n=len(line); way=np.gradient(line,axis=0); way/=np.linalg.norm(way,axis=1)[:,None]
    r=np.interp(np.linspace(0,1,n),np.linspace(0,1,len(radii)),radii)
    for t in spikes:                                     # the little sails on its back
        i=int(t*(n-1)); p,w=line[i],way[i]; o=np.array([w[1],-w[0]])*flip; q=r[i]
        s.put(poly(s.size,[p+o*q*.7-w*q*.55,p+o*q*1.62-w*q*.1,p+o*q*.7+w*q*.55]),fin)
    light=np.clip(.96-.22*side*-flip,0,1.12)[...,None]
    s.put(cover(d),np.clip(skin*light,0,1))
    s.put(cover(d+2)*np.clip((side*flip-.30)*7,0,1),belly*np.clip(1.02-.10*side[...,None]*flip,0,1))
    for t in np.linspace(.08,.94,9):                     # scales: rows of lighter spots
        i=int(t*(n-1)); p,w=line[i],way[i]; o=np.array([w[1],-w[0]])*flip; c=p+o*r[i]*.28
        s.put(cover(np.hypot(s.X-c[0],s.Y-c[1])-r[i]*.13)*(d<0)*.8,np.clip(skin*1.25,0,1))
    return d
def foam(s,x0,x1,y):
    "Where it comes out of the water."
    for i,x in enumerate(np.linspace(x0,x1,7)): s.put(cover(np.hypot((s.X-x)/1.25,s.Y-y-(i%2)*2)-9),white)
    s.a*=np.clip((y+9-s.Y)/3,0,1)

def monster():
    s=Sheet(250,280)
    d=body(s,bezier([(70,300),(20,170),(70,70),(120,72),(150,74)]),[36,32,27,25,30],(.30,.42,.54,.66,.78))
    # The head: round, a nose, a wide smile, a big eye.
    X,Y=s.X,s.Y
    head=np.minimum(np.hypot((X-150)/1.12,(Y-70))-37,np.hypot((X-196)/1.15,(Y-84))-25)
    k=np.clip((Y-70)/60+.5,0,1)[...,None]; s.put(cover(head),np.clip(skin*(1.12-.26*k),0,1))
    s.put(cover(np.hypot((X-190)/1.55,(Y-103)/.8)-19)*cover(head+2),belly)
    smile=np.abs(np.hypot(X-178,(Y-72)*1.0)-32)-2.4; s.put(cover(smile)*np.clip((Y-88)/3,0,1)*np.clip((X-158)/3,0,1)*cover(head+4),navy)
    for x,y in((208,74),(196,71)): s.put(cover(np.hypot(X-x,Y-y)-2.8),navy)
    s.put(cover(np.hypot(X-158,Y-55)-17),white); s.put(cover(np.hypot(X-163,Y-55)-10),navy); s.put(cover(np.hypot(X-167,Y-59)-3.6),white)
    s.put(cover(np.hypot((X-172)/1.3,Y-88)-6)*.55,coral)
    # Two little horns and an ear like a fin.
    for x,y,a in((134,38,-.5),(154,33,-.1)):
        s.put(cover(np.hypot(X-x-a*16,Y-y+16)-6.5),fin)
        t=poly(s.size,[(x-5,y+4),(x+5,y+3),(x+a*16+3,y-16),(x+a*16-3,y-16)]); s.put(t,skin*.86)
    s.put(poly(s.size,[(124,66),(92,46),(98,72),(88,92),(122,88)]),fin)
    foam(s,30,108,262)
    return s.picture()
def hump(w,h,r):
    s=Sheet(w,h); top=((1.72*r+10)-.25*(h+30))/.75; body(s,bezier([(r+8,h+30),(r+6,top),(w-r-6,top),(w-r-8,h+30)]),[r*.95,r,r*.95],(.30,.42,.54,.66)); foam(s,12,w-12,h-18); return s.picture()
def tail():
    s=Sheet(150,170); body(s,bezier([(40,190),(20,90),(70,70),(92,54)]),[22,17,9],(.35,.55)); 
    s.put(poly(s.size,[(84,64),(74,20),(104,38),(138,24),(126,58),(100,68)]),fin); foam(s,14,72,152); return s.picture()
def rose():
    s=Sheet(280,280); c=140.; X,Y=s.X-c,s.Y-c; R=np.hypot(X,Y)
    s.put(cover(R-128),rgb('#fff6dc')); s.put(cover(np.abs(R-118)-2.2),navy); s.put(cover(np.abs(R-106)-1.1),navy)
    for i in range(32):
        a=i*np.pi/16; s.put(poly(s.size,[(c+np.cos(a+q)*l,c+np.sin(a+q)*l) for q,l in((-.02,107),(.02,107),(.02,117),(-.02,117))]),navy)
    for turn,long,wide,one,two in((np.pi/4,86,20,rgb('#2fb0e8'),rgb('#bfe8fb')),(0,112,25,navy,white)):
        for i in range(4):
            a=turn+i*np.pi/2-np.pi/2; tip=(c+np.cos(a)*long,c+np.sin(a)*long)
            red=long>100 and i==0
            for side,colour in((-1,coral if red else one),(1,rgb('#ffb9a6') if red else two)):
                b=a+side*np.pi/4; pts=[(c,c),tip,(c+np.cos(b)*wide,c+np.sin(b)*wide)]
                m=poly(s.size,pts); grown=np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2*K+1)),float)/255
                s.put(grown,navy); s.put(m,colour)
    s.put(cover(R-13),navy); s.put(cover(R-9),rgb('#ffd92e'))
    return s.picture(4)
def cloud(seed):
    s=Sheet(300,200); rng=np.random.default_rng(seed); d=np.full(s.X.shape,1e9); lit=np.zeros(s.X.shape)
    for i in range(11):
        x=62+i*17.6; y=104+rng.uniform(-20,20); r=(30+22*np.sin(np.pi*i/10))*rng.uniform(.8,1.12)
        q=np.hypot(s.X-x,s.Y-y)-r; k=np.clip(-q/r,0,1); m=q<d; d[m]=q[m]; lit[m]=(1-((s.X-x)+(s.Y-y)*1.3)/(2.4*r))[m]
    lit=np.asarray(Image.fromarray(np.clip(lit*200,0,255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(6*K)),float)/200
    s.put(cover(d,7.),(rgb('#cfe2fa')+(white-rgb('#cfe2fa'))*np.clip(lit-.15,0,1)[...,None]))
    return s.picture(0)
# Who lives in which water: each a round, friendly figure on a sticker, looking to the right.
def egg(s,x,y,rx,ry,turn=0.):
    c,q=np.cos(turn),np.sin(turn); dx,dy=s.X-x,s.Y-y; u,v=dx*c+dy*q,dy*c-dx*q; return (np.hypot(u/rx,v/ry)-1)*min(rx,ry)
def shade(s,colour,x,y,r): return np.clip(colour*np.clip(1.10-.17*((s.X-x)+(s.Y-y)*1.4)/r,.72,1.22)[...,None],0,1)
def eye(s,x,y,r=8.):
    s.put(cover(egg(s,x,y,r,r*1.08)),navy); s.put(cover(egg(s,x+r*.3,y-r*.34,r*.36,r*.36)),white)
def cheek(s,x,y,r=7.): s.put(cover(egg(s,x,y,r*1.2,r),3.)*.55,rgb('#ff8f86'))
def penguin():
    s=Sheet(130,156); dark,yellow=rgb('#2c4372'),rgb('#ffb52e')
    for x in(50,82): s.put(cover(egg(s,x,143,15,7)),yellow)
    for x,a in((20,.45),(110,-.45)): s.put(cover(egg(s,x,92,11,30,a)),dark*.86)
    s.put(cover(egg(s,65,92,42,50)),shade(s,dark,65,92,50)); s.put(cover(egg(s,65,50,34,34)),shade(s,dark,65,50,34))
    s.put(cover(egg(s,66,102,30,38)),white)
    for x in(54,82): s.put(cover(egg(s,x,54,15,17)),white)
    eye(s,57,51); eye(s,82,51); s.put(cover(egg(s,71,65,11,7)),yellow); s.put(cover(egg(s,71,68,8,2.4)),yellow*.72); cheek(s,46,66); cheek(s,92,66)
    return s.picture()
def turtle():
    s=Sheet(176,128); green,shell=rgb('#7fd06a'),rgb('#c98a3c')
    for x,y,a,l in((118,98,.7,28),(52,100,2.3,22),(110,40,-.8,20),(40,48,-2.4,16)): s.put(cover(egg(s,x+np.cos(a)*6,y+np.sin(a)*4,l,11,a)),shade(s,green*.9,x,y,l))
    s.put(cover(egg(s,14,76,13,6,.1)),green*.86); s.put(cover(egg(s,143,58,25,23)),shade(s,green,143,58,25))
    d=egg(s,78,72,56,42); s.put(cover(d),shade(s,shell,78,70,54)); s.put(cover(np.abs(d+5)-1.4)*cover(d),shell*.62)
    for x,y,r in((78,66,17),(46,62,12),(110,62,12),(60,92,12),(96,92,12),(64,40,9),(94,40,9)): s.put(cover(egg(s,x,y,r,r*.86))*cover(d+7),shade(s,rgb('#e8b765'),x,y,r*1.4))
    eye(s,150,52,8.); cheek(s,140,67,6.); smile=np.abs(np.hypot(s.X-152,s.Y-60)-11)-1.3; s.put(cover(smile)*np.clip((s.Y-65)/2,0,1),navy)
    return s.picture()
def seal():
    s=Sheet(170,140); grey=rgb('#8ea6c4')
    for a in(-.5,.35): s.put(cover(egg(s,20,88+a*18,20,8,a)),grey*.84)
    d,_,_=tube(s.X,s.Y,bezier([(26,94),(70,114),(104,102),(112,56)]),[12,25,30,29]); s.put(cover(d),shade(s,grey,80,86,62))
    s.put(cover(egg(s,118,52,33,31)),shade(s,grey,118,52,33)); s.put(cover(egg(s,104,102,17,26,-.3))*cover(d+4),grey*1.24)
    s.put(cover(egg(s,82,116,24,9,.25)),grey*.8); s.put(cover(egg(s,130,64,17,12)),np.clip(grey*1.32,0,1)); s.put(cover(egg(s,136,56,7,5)),navy)
    s.put(cover(np.abs(np.hypot(s.X-131,s.Y-62)-9)-1.2)*np.clip((s.Y-66)/2,0,1),navy)
    eye(s,112,44,8.5); eye(s,136,43,7.); cheek(s,108,62,6.)
    return s.picture()
def whale():
    s=Sheet(210,160); blue=rgb('#3f7fd8')
    for x,a in((20,-.75),(44,.55)): s.put(cover(egg(s,x+4,40,21,10,-a)),shade(s,blue*.92,x,40,20))
    d,_,_=tube(s.X,s.Y,bezier([(33,46),(38,112),(96,112),(146,98)]),[9,26,42,46]); s.put(cover(d),shade(s,blue,116,88,72))
    low=cover(d+3)*np.clip((s.Y-108-(s.X-120)*.05)/2,0,1); s.put(low,rgb('#e4f1ff'))
    for i in range(5): s.put(cover(np.abs(s.X-104-i*15-(s.Y-120)*.25)-1.)*low*.8,blue*.8)
    s.put(cover(egg(s,104,124,11,25,.7)),shade(s,blue*.86,104,124,24)); eye(s,164,90,8.5); cheek(s,152,104,7.)
    for x,a,l in((136,-.55,22),(152,0.,28),(168,.55,22)):                # what it blows out
        q=bezier([(152,52),(152+a*10,34),(152+a*46,52-l*1.5)]); e,_,_=tube(s.X,s.Y,q,[4,5,8]); s.put(cover(e),rgb('#c9efff'))
    return s.picture()
def flamingo():
    s=Sheet(136,176); pink,deep=rgb('#ff8fb4'),rgb('#f0628f')
    for line in([(66,112),(68,140),(66,168)],[(82,110),(98,132),(74,140)]): e,_,_=tube(s.X,s.Y,bezier(line),[3.4,3,3]); s.put(cover(e),deep)
    s.put(cover(egg(s,68,100,40,25,-.12)),shade(s,pink,68,96,38)); s.put(cover(egg(s,30,92,20,9,.5)),deep); s.put(cover(egg(s,60,97,24,13,-.1)),deep)
    e,_,_=tube(s.X,s.Y,bezier([(98,92),(136,66),(56,56),(92,30)]),[10,8.5,8,9]); s.put(cover(e),shade(s,pink,96,60,50)); s.put(cover(egg(s,96,28,16,14)),shade(s,pink,96,28,15))
    s.put(cover(egg(s,115,34,11,6,.5)),rgb('#fff2e4')); s.put(cover(egg(s,121,40,6.5,5,.9)),navy); eye(s,99,25,5.5)
    return s.picture()
# ---- The places of the archipelago: each a small picture of what is there, for their coins on the map and for the rim of the round map.
def sky(s,shape,colour,x,y,r): s.put(cover(shape),shade(s,rgb(colour) if isinstance(colour,str) else colour,x,y,r))
def trunk(s,points,radii,colour): e,_,_=tube(s.X,s.Y,bezier(points),radii); s.put(cover(e),shade(s,rgb(colour),points[0][0],points[0][1]-20,60)); return e
def water(s,x0,x1,y,colour='#39b7e6'):
    "A piece of sea with a wave on top and a round underside."
    w=(x1-x0)/2; m=(x0+x1)/2; top=y+3*np.sin((s.X-x0)/w*9); e=np.maximum(top-s.Y,np.hypot((s.X-m)/w,(s.Y-y)/34.)*34-34); s.put(cover(e),rgb(colour)); s.put(cover(np.abs(s.Y-top-3)-2.2)*cover(e+1),rgb('#d9f7ff')); return e
def palm(s,x,y,h,lean,size=34):
    trunk(s,[(x,y),(x+lean*.2,y-h*.5),(x+lean,y-h)],[6,5,4],'#b5793f'); tx,ty=x+lean,y-h
    for a in(-2.75,-2.15,-1.35,-.65,-.15,.45,2.7+.45): e,_,_=tube(s.X,s.Y,bezier([(tx,ty),(tx+np.cos(a)*size*.7,ty+np.sin(a)*size*.7-8),(tx+np.cos(a)*size*1.15,ty+np.sin(a)*size*.55+14)]),[5,8,2]); s.put(cover(e),shade(s,rgb('#3fb25a')*(1.08 if a<-1 else .92),tx,ty,size))
    for q in(-5,5): s.put(cover(egg(s,tx+q,ty+7,5.5,5.5)),rgb('#8a5426'))
def glacier():
    s=Sheet(150,140); ice=[(14,118),(26,64),(44,74),(62,20),(82,52),(98,38),(116,80),(136,118)]
    s.put(poly(s.size,ice),rgb('#bfe9ff')); s.put(poly(s.size,[(62,20),(82,52),(76,118),(50,118),(48,72)]),rgb('#ffffff')); s.put(poly(s.size,[(98,38),(116,80),(136,118),(104,118),(94,74)]),rgb('#7fc4ef'))
    s.put(poly(s.size,[(26,64),(44,74),(42,118),(14,118)]),rgb('#e4f7ff')); s.put(poly(s.size,[(82,52),(94,74),(98,118),(84,118)]),rgb('#5aa8df'))
    water(s,8,142,108); return s.picture()
def puffin():
    s=Sheet(130,156); dark=rgb('#2b2f3d'); orange=rgb('#ff7a2e')
    for x in(50,82): s.put(cover(egg(s,x,143,15,7)),orange)
    for x,a in((20,.45),(110,-.45)): s.put(cover(egg(s,x,92,11,30,a)),dark)
    s.put(cover(egg(s,65,92,42,50)),shade(s,dark*1.25,65,92,50)); s.put(cover(egg(s,65,48,34,34)),shade(s,dark*1.25,65,48,34)); s.put(cover(egg(s,67,102,30,38)),white)
    s.put(cover(egg(s,70,50,27,23)),white); eye(s,60,46,8.); eye(s,86,46,7.)
    s.put(cover(egg(s,78,66,17,12,.12)),orange); s.put(cover(egg(s,70,65,7,11,.12))*cover(egg(s,78,66,17,12,.12)),rgb('#ffd34d')); s.put(cover(np.abs(s.Y-67-(s.X-78)*.12)-1.1)*cover(egg(s,78,66,17,12,.12)),orange*.62); cheek(s,47,62,6.); return s.picture()
def flower():
    s=Sheet(150,146); trunk(s,[(75,88),(70,116),(76,140)],[4,4,4],'#3f9d4a'); s.put(cover(egg(s,54,122,18,8,.5)),rgb('#54b85c')); s.put(cover(egg(s,97,118,18,8,-.5)),rgb('#54b85c'))
    for i in range(8): a=i*np.pi/4+.2; s.put(cover(egg(s,75+np.cos(a)*32,56+np.sin(a)*32,21,14,a)),shade(s,rgb('#ff7fb8') if i%2 else rgb('#ff9fcb'),75,50,46))
    s.put(cover(egg(s,75,56,20,20)),shade(s,rgb('#ffcf3a'),75,54,22)); eye(s,69,54,4.6); eye(s,82,54,4.6); s.put(cover(np.abs(np.hypot(s.X-75.5,s.Y-59)-7)-1.2)*np.clip((s.Y-62)/2,0,1),navy)
    for x,y,c in((24,112,'#ffffff'),(128,104,'#b794ff')):
        for i in range(5): a=i*1.2566; s.put(cover(egg(s,x+np.cos(a)*8,y+np.sin(a)*8,7,7)),rgb(c))
        s.put(cover(egg(s,x,y,5,5)),rgb('#ffcf3a'))
    return s.picture()
def pillars():
    s=Sheet(150,146)
    for x,w,top,c in((40,15,44,'#b9ada0'),(110,16,34,'#a99c90'),(74,20,14,'#cbbfb1')):
        e=np.maximum(np.maximum(np.abs(s.X-x+2.5*np.sin(s.Y/9.))-w*(.82+.18*np.sin(s.Y/13.+x)),top-s.Y),s.Y-126); s.put(cover(e),shade(s,rgb(c),x,70,56))
        for y in range(top+20,122,19): s.put(cover(np.abs(s.Y-y-2*np.sin(s.X/6))-1.)*cover(e+1)*.6,rgb(c)*.66)
        s.put(cover(egg(s,x,top+3,w*1.15,9)),shade(s,rgb('#5cb85a'),x,top,14))
    s.put(cover(egg(s,75,126,64,13)),shade(s,rgb('#6dc062'),75,120,60)); return s.picture()
def karst():
    s=Sheet(160,140)
    for x,y,rx,ry,c in((40,88,22,44,'#46a65c'),(122,84,24,50,'#3f9d56'),(82,66,28,66,'#56b868')):
        d=egg(s,x,y,rx,ry); s.put(cover(d),shade(s,rgb(c),x,y,ry)); s.put(cover(egg(s,x+rx*.25,y+ry*.42,rx*.5,ry*.36))*cover(d+3),shade(s,rgb('#d9d2c2'),x,y,ry))
    water(s,8,152,104,'#33c3d6'); return s.picture()
def atoll():
    s=Sheet(170,126); s.put(cover(egg(s,85,82,76,38)),rgb('#2f9fd8')); d=egg(s,85,80,64,29); s.put(cover(d),shade(s,rgb('#ffe3a0'),85,74,60)); s.put(cover(egg(s,88,79,43,16)),rgb('#6ff0e2')); s.put(cover(egg(s,92,81,28,8)),rgb('#a6fbef')); s.put(cover(egg(s,132,104,17,9,-.5)),rgb('#6ff0e2'))
    palm(s,38,78,48,10,27); return s.picture()
def palms():
    s=Sheet(160,150); s.put(cover(egg(s,80,130,70,15)),rgb('#2f9fd8')); s.put(cover(egg(s,80,124,54,14)),shade(s,rgb('#ffe3a0'),80,120,50)); palm(s,60,122,78,-14,34); palm(s,94,122,62,22,30); s.put(cover(egg(s,78,123,8,7)),rgb('#8a5426')); return s.picture()
def salt():
    s=Sheet(150,130); s.put(cover(egg(s,75,104,66,18)),shade(s,rgb('#f7eef0'),75,98,60))
    for x,y,w,h,c in((46,98,13,40,'#ffd6df'),(106,98,14,46,'#ffc6d4'),(76,102,18,74,'#ffffff')):
        s.put(poly(s.size,[(x-w,y-h*.62),(x,y-h),(x,y+4),(x-w,y)]),rgb(c)); s.put(poly(s.size,[(x+w,y-h*.55),(x,y-h),(x,y+4),(x+w,y)]),rgb(c)*.86)
    for x,y in((30,60),(124,44),(98,22)):
        for a in(0,np.pi/2): s.put(cover(egg(s,x,y,9,2.2,a)),rgb('#ffe36a'))
    return s.picture()
def crab():
    s=Sheet(170,130); red=rgb('#ff6a3d')
    for q in(-1,1):
        for i in range(3): e,_,_=tube(s.X,s.Y,bezier([(85+q*34,88+i*7),(85+q*(58-i*4),82+i*13),(85+q*(62-i*8),106+i*8)]),[4.5,4,2.6]); s.put(cover(e),red*.82)
        e,_,_=tube(s.X,s.Y,bezier([(85+q*36,74),(85+q*64,70),(85+q*60,44)]),[6,6,6]); s.put(cover(e),red*.9); d=egg(s,85+q*60,34,17,20,q*.35); s.put(cover(d)*(1-cover(egg(s,85+q*56,18,5,14,q*.2))),shade(s,red,85+q*60,34,20))
        e,_,_=tube(s.X,s.Y,np.array([(85+q*13,64),(85+q*14,46)],float).repeat(2,0)+np.random.default_rng(1).normal(0,.01,(4,2)),[3.4,3.4]); s.put(cover(e),red*.86)
    s.put(cover(egg(s,85,84,46,29)),shade(s,red,85,80,42))
    for q in(-1,1): s.put(cover(egg(s,85+q*14,42,11,11)),white); eye(s,85+q*13,43,7.); cheek(s,85+q*27,86,7.)
    s.put(cover(np.abs(np.hypot((s.X-85)/1.3,s.Y-80)-12)-1.7)*np.clip((s.Y-85)/2,0,1),navy); return s.picture()
def croc():
    s=Sheet(190,116); green=rgb('#58b556')
    trunk(s,[(60,72),(28,76),(8,50)],[18,10,3],'#58b556'); s.put(cover(egg(s,82,72,46,24)),shade(s,green,82,66,44)); s.put(cover(egg(s,86,86,36,11)),rgb('#e6f3b0'))
    for i in range(6): s.put(poly(s.size,[(44+i*13,54-6*np.sin(i*.6)),(51+i*13,40-6*np.sin(i*.6)),(58+i*13,54-6*np.sin(i*.6))]),green*.78)
    for x in(58,104): s.put(cover(egg(s,x,96,11,9)),green*.86)
    s.put(cover(egg(s,146,76,36,14)),shade(s,green,146,72,34)); s.put(cover(egg(s,124,62,18,17)),shade(s,green,124,60,18)); s.put(cover(np.abs(s.Y-80-3*np.sin((s.X-120)/9))-1.4)*cover(egg(s,146,76,33,12)),navy)
    for x in(134,148,162): s.put(poly(s.size,[(x-4,80),(x+4,80),(x,88)]),white)
    s.put(cover(egg(s,122,52,11,11)),white); eye(s,125,52,7.); s.put(cover(egg(s,174,70,2.6,2.2)),navy); cheek(s,121,73,6.); return s.picture()
def oldfire():
    s=Sheet(170,136); s.put(cover(egg(s,85,112,78,22)),rgb('#63e6dc')); s.put(cover(egg(s,85,110,60,15)),rgb('#ffe3a0'))
    m=poly(s.size,[(26,112),(58,52),(70,38),(82,46),(100,38),(112,54),(146,112)]); s.put(m,shade(s,rgb('#4fae60'),84,76,52))
    for x in(52,74,96,118): s.put(cover(egg(s,x,92,4,24,(x-85)*-.008))*m,rgb('#3a8f4e'))
    s.put(cover(egg(s,86,46,19,8))*np.clip((60-s.Y)/3,0,1),rgb('#7b6a5c')); 
    for x,y,r in((88,28,9),(100,18,12),(116,14,8)): s.put(cover(egg(s,x,y,r,r*.8)),rgb('#eef4fb'))
    return s.picture()
def giant():
    s=Sheet(140,164); trunk(s,[(70,150),(70,110),(70,60)],[21,15,12],'#a4552f')
    for x in(62,70,79): s.put(cover(np.abs(s.X-x-1.5*np.sin(s.Y/8.))-1.)*np.clip((s.Y-84)/3,0,1)*np.clip((146-s.Y)/3,0,1),rgb('#7d3c20'))
    s.put(cover(egg(s,70,136,8.5,13)),rgb('#4a2413'))
    for y,r in((92,46),(66,40),(42,31),(22,19)): s.put(cover(egg(s,70,y,r,17)),shade(s,rgb('#2f8f54'),70,y-6,r))
    s.put(cover(egg(s,34,150,16,8)),rgb('#5cb85a')); s.put(cover(egg(s,108,151,18,8)),rgb('#5cb85a')); return s.picture()
def canyon():
    s=Sheet(170,130); red,light=rgb('#d9683c'),rgb('#f39a5c')
    m=np.maximum(egg(s,85,92,66,68),s.Y-116); hole=np.maximum(egg(s,88,104,34,44),s.Y-130); e=np.maximum(m,-hole); s.put(cover(e),shade(s,red,85,70,60))
    for y in(44,60,78,98): s.put(cover(np.abs(s.Y-y-2.5*np.sin(s.X/14.+y))-3.)*cover(e+1.5),light)
    s.put(cover(egg(s,85,118,76,9)),rgb('#e8b36a')); s.put(cover(egg(s,130,100,5,17)),rgb('#4fa75a')); s.put(cover(egg(s,139,98,4,8)),rgb('#4fa75a')); return s.picture()
# One picture is made anew only when this file or the one with the places changed there: the rest comes out of obj/kaartart.
import inspect
sys.path.insert(0,str(Path(__file__).parent)); import kaart_plekken; kaart_plekken.use({k:v for k,v in globals().items() if not k.startswith('__')})
todo={'Monster':lambda:monster(),'Hump':lambda:hump(190,150,30),'Bump':lambda:hump(150,112,23),'Tail':lambda:tail(),'Rose':lambda:rose(),'Cloud0':lambda:cloud(5),'Cloud1':lambda:cloud(12),'Penguin':lambda:penguin(),'Turtle':lambda:turtle(),'Seal':lambda:seal(),'Whale':lambda:whale(),'Flamingo':lambda:flamingo(),'Glacier':lambda:glacier(),'Puffin':lambda:puffin(),'Flower':lambda:flower(),'Pillars':lambda:pillars(),'Karst':lambda:karst(),'Atoll':lambda:atoll(),'Palms':lambda:palms(),'Salt':lambda:salt(),'Crab':lambda:crab(),'Croc':lambda:croc(),'OldFire':lambda:oldfire(),'Giant':lambda:giant(),'Canyon':lambda:canyon()}
todo.update(kaart_plekken.names); store=root/'obj/kaartart'; store.mkdir(parents=True,exist_ok=True)
tools=hashlib.sha256(''.join(inspect.getsource(f) for f in(tube,Sheet,cover,poly,egg,shade,trunk,water,palm,body,foam,eye,cheek)).encode()).hexdigest()
places=''.join(inspect.getsource(getattr(kaart_plekken,f)) for f in('flat','ball','box','line','ground','window','door'))
def made(name):
    f=todo[name]; own=name in kaart_plekken.names; code=inspect.getsource(f) if own else ''.join(inspect.getsource(globals()[n]) for n in f.__code__.co_names if n in globals())+repr(f.__code__.co_consts)
    p=store/(name+'-'+hashlib.sha256((tools+code+(places if own else '')).encode()).hexdigest()[:12]+'.png')
    if not p.exists():
        for old in store.glob(name+'-*.png'): old.unlink()
        t=p.with_suffix('.tmp%d'%__import__('os').getpid()); f().save(t,'PNG'); t.replace(p)
    return Image.open(p).convert('RGBA')
if __name__=='__main__':
    import multiprocessing
    with multiprocessing.get_context('fork').Pool(3) as pool: images=dict(zip(todo,pool.map(made,todo,chunksize=1)))
wide,high=2048,1024; atlas=Image.new('RGBA',(wide,high),(0,0,0,0)); x=y=6; row=0; pos={}
# Each picture as high up as it fits, what is low under what is low; of many orders the one that takes the least room (always the same one: the dice are fixed).
def pack(order):
    top=np.full(wide,6); out={}
    for name in order:
        w,h=images[name].size; tops=np.lib.stride_tricks.sliding_window_view(top[6:wide],w+8).max(1); x=int(np.argmin(tops)); out[name]=(6+x,int(tops[x]),w,h); top[6+x:14+x+w]=tops[x]+h+8
    return int(top.max())-8,out
dice=np.random.default_rng(6); high_=np.array([images[n].height for n in images],float)
def order(k): return [n for _,n in sorted(zip(-high_*(1+dice.normal(0,.03+.12*(k%5)/4,len(high_))*(k>0)),images))]
y,pos=min((pack(order(k)) for k in range(400)),key=lambda q:q[0]); row=0
for name in images: atlas.alpha_composite(images[name],pos[name][:2])
if y>high: raise SystemExit('the sheet is full: %d of %d'%(y,high))
# The colour under what is transparent is that of the edge: no dark hem when it is drawn small.
a=np.asarray(atlas).astype(float); al=a[...,3:]/255; soft=np.asarray(Image.fromarray((a[...,:3]*al).astype(np.uint8)).filter(ImageFilter.GaussianBlur(6)),float); w=np.asarray(Image.fromarray((al[...,0]*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(6)),float)[...,None]/255
a[...,:3]=np.where(al>.01,a[...,:3],np.where(w>.004,np.clip(soft/np.maximum(w,.004),0,255),255)); atlas=Image.fromarray(a.astype(np.uint8),'RGBA')
stem='T_WesthavenKaart_'+hashlib.sha256(atlas.tobytes()).hexdigest()[:10]; output.mkdir(parents=True,exist_ok=True)
for old in output.glob('T_WesthavenKaart_*.png'):
    if old.stem!=stem: old.unlink()
(output/(stem+'.png')).unlink(missing_ok=True); atlas.save(output/(stem+'.png'))
with (root/'Source/Eiland/ChartArt.inl').open('w',encoding='utf8',newline='\n') as f:
    f.write('// Generated by Tools/BuildKaart.py.\nnamespace Dash { namespace Kaart {\nconstexpr auto Asset=TEXT("/Game/Island/Scenery/%s.%s");\nconstexpr float Wide=%d.f,High=%d.f;\n'%(stem,stem,wide,high))
    for name in images: f.write('constexpr Part %s={%d,%d,%d,%d};\n'%((name,)+pos[name]))
    f.write('} }\n')
print(stem)
if '--proof' in sys.argv:
    back=Image.new('RGBA',atlas.size,(48,170,230,255)); back.alpha_composite(atlas); back.crop((0,0,wide,y+row+8)).convert('RGB').save(sys.argv[sys.argv.index('--proof')+1])
