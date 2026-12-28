#!/usr/bin/env python3
"""The little pictures on the blocks, 16 x 16 each, drawn from numbers: our own design. Reads the order from IslandBlokTegels.inl.
   plaatjes.py [folder]  ->  Art/Blok/T_BlokTegels.png (all of them in a column of 128 x 128, for the engine), Art/Blok/tegels.raw (16 x 16 RGBA, for the tests' own painter), tmp/tegels.png (to look at)
What a block is made of has to be readable from thirty metres: two or three clear tones, a warm light from above left, dark never grey but a deeper colour."""
import re,sys,os
import numpy as np
from PIL import Image
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
names=re.findall(r'TEGEL\((\w+)\)',open(R+'/Source/Eiland/IslandBlokTegels.inl').read())
N=16
def C(h): h=h.lstrip('#'); return np.array([int(h[i:i+2],16) for i in (0,2,4)],float)
def mix(a,b,t): return C(a)*(1-t)+C(b)*t if isinstance(a,str) else a*(1-t)+b*t
class T:
    def __init__(s,name,base):
        s.r=np.random.default_rng(sum((i+3)*ord(c)*7919 for i,c in enumerate(name))%2**32); s.p=np.zeros((N,N,4)); s.p[...,3]=255; s.p[...,:3]=C(base) if isinstance(base,str) else base
    def px(s,x,y,c,a=255): s.p[y%N,x%N,:3]=C(c) if isinstance(c,str) else c; s.p[y%N,x%N,3]=a
    def rect(s,x0,y0,x1,y1,c):
        for y in range(y0,y1+1):
            for x in range(x0,x1+1): s.px(x,y,c)
    def spots(s,n,cols,w=(1,2),h=(1,1)):         # small patches that go on over the edge, so that the picture repeats without a seam
        for _ in range(n):
            x,y=s.r.integers(0,N,2); c=cols[s.r.integers(len(cols))]; bw=s.r.integers(w[0],w[1]+1); bh=s.r.integers(h[0],h[1]+1)
            for j in range(bh):
                for i in range(bw): s.px(x+i,y+j,c)
    def grain(s,amt): s.p[...,:3]=np.clip(s.p[...,:3]+s.r.normal(0,amt,(N,N,1)),0,255)
    def shade(s,f): s.p[...,:3]=np.clip(s.p[...,:3]*f,0,255)
    def edge(s,light=.10,dark=.12):              # the soft rim of a toy block: a little light on top and at the left, a little dark below and at the right
        p=s.p[...,:3]; p[0,:]=np.clip(p[0,:]*(1+light)+6*light*10,0,255); p[1:,0]=np.clip(p[1:,0]*(1+light*.6)+4,0,255); p[N-1,:]*=1-dark; p[:N-1,N-1]*=1-dark*.7
def grasTop():
    t=T('grasTop','#52a249'); t.spots(26,['#499642','#4d9c46'],(1,3)); t.spots(16,['#5dad55','#65b661'],(1,2)); t.spots(6,['#408739'],(1,1),(1,2)); return t
def aarde():
    t=T('aarde','#a5744a'); t.spots(22,['#976740','#9c6b43'],(1,3)); t.spots(12,['#b88558','#c08e60'],(1,2)); t.spots(6,['#80553a'],(1,2)); t.px(4,5,'#d2b48c'); t.px(12,11,'#d2b48c'); return t
def grasZij():
    t=aarde(); d=[4,5,4,3,4,6,5,4,3,4,5,4,3,5,6,4]
    for x in range(N):
        for y in range(d[x]): t.px(x,y,'#5dad55' if y==0 else ['#52a249','#4d9b44','#58a84f'][int(t.r.integers(3))])
        t.px(x,d[x],'#4e913a'); t.px(x,d[x]+1,mix('#a5744a','#5a3a26',.35))
    return t
def steen():
    t=T('steen','#a3a8b2'); t.spots(14,['#979ca7','#9ba0ab'],(2,5)); t.spots(8,['#b4b9c2','#bcc1ca'],(2,4)); t.spots(5,['#858a97'],(2,3)); return t
def cells(name,base,cols,line,n,edge=True):
    """Round stones that fit together, also over the edge of the picture."""
    t=T(name,base); q=t.r.random((n,2))*N
    for _ in range(12):                          # spread them
        g=np.stack(np.meshgrid(np.arange(N*2)/2,np.arange(N*2)/2),-1).reshape(-1,2); d=np.abs(g[:,None]-q[None]); d=np.minimum(d,N-d); w=np.argmin((d**2).sum(-1),1)
        for k in range(n):
            m=g[w==k]
            if len(m): o=m-q[k]; o=(o+N/2)%N-N/2; q[k]=(q[k]+o.mean(0))%N
    for y in range(N):
        for x in range(N):
            o=(np.array([x+.5,y+.5])-q+N/2)%N-N/2; d=np.sqrt((o**2).sum(-1)); i=np.argsort(d); a,b=d[i[0]],d[i[1]]
            if b-a<1.0: t.px(x,y,line)
            else:
                v=o[i[0]]; c=C(cols[int(i[0])%len(cols)]); f=1+.07*np.clip((-v[0]-v[1])/2.5,-1,1); t.px(x,y,np.clip(c*f,0,255))
    return t
def kei(): return cells('kei','#8b909b',['#9ca1ac','#8e94a0','#a9aeb8','#959aa6'],'#636876',9)
def zand():
    t=T('zand','#f3dc98'); t.spots(18,['#ecd18a','#efd691'],(1,4)); t.spots(10,['#f9e8ae'],(1,3)); t.spots(4,['#dfc07a'],(1,1)); return t
def sneeuw():
    t=T('sneeuw','#f6faff'); t.spots(12,['#eaf2fd','#edf4fe'],(2,4)); t.spots(8,['#ffffff'],(1,3)); t.spots(3,['#d9e7fa'],(1,2)); return t
def sneeuwZij():
    t=steen(); d=[7,8,7,6,7,9,8,7,6,6,8,9,8,7,6,7]
    for x in range(N):
        for y in range(d[x]): t.px(x,y,'#f6faff' if (x*7+y*3)%11 else '#eaf2fd')
        t.px(x,d[x],'#cfe0f6')
    return t
def ijs():
    t=T('ijs','#a9defb'); 
    for x,y,l in ((2,3,5),(9,1,4),(5,9,6),(12,7,3),(1,13,4)):
        for i in range(l): t.px(x+i,y+l-1-i,'#d9f3ff'); t.px(x+i+1,y+l-1-i,'#c3e9fd')
    t.spots(8,['#93d0f4'],(1,3)); t.edge(.12,.06); return t
def pad():
    t=T('pad','#dcbd84'); t.spots(20,['#d1b078','#d6b67d'],(1,3)); t.spots(12,['#e8cd98'],(1,2)); t.spots(7,['#b99561','#c29f6b'],(1,2)); return t
def padZij():
    t=aarde()
    for x in range(N):
        for y in range(3): t.px(x,y,['#dcbd84','#d1b078','#e8cd98'][int(t.r.integers(3))])
        t.px(x,3,'#a77f50')
    return t
def klei(name,a,b,c):
    t=T(name,a)
    for y in range(N):
        s=[0,1,0,2,0,0,1,1,0,2,0,1,0,0,2,1][y]
        for x in range(N): t.px(x,y,[a,b,c][s] if (x+y*5)%13 else a)
    t.grain(2.5); return t
def zandsteenTop():
    t=T('zst','#ecd293'); t.spots(14,['#e4c886','#e8cd8c'],(2,4)); t.spots(6,['#f4dfa8'],(1,3)); t.edge(.08,.10); return t
def zandsteenZij():
    t=T('zsz','#e9cd8b')
    for x in range(N):
        for y,c in ((0,'#f6e3b0'),(1,'#f0d899'),(6,'#dcbb75'),(7,'#f0d899'),(12,'#dcbb75'),(13,'#f0d899'),(15,'#cfa962')): t.px(x,y,c)
    for y0,x0 in ((2,5),(8,11),(8,2)): 
        for y in range(y0,y0+4): t.px(x0,y,'#d3b06a')
    t.spots(5,['#dfc07c'],(1,3)); return t
def plank(name,a,b,line,hi):
    t=T(name,a)
    for r in range(4):
        y=r*4; c=[a,b,a,mix(a,b,.5)][r]
        for x in range(N):
            for q in range(3): t.px(x,y+q,c)
            t.px(x,y,mix(c,hi,.55) if isinstance(c,str) else c*.45+C(hi)*.55); t.px(x,y+3,line)
        s=[5,13,9,2][r]
        for q in range(3): t.px(s,y+q,line)
        for q in (s-2,s+2): t.px(q,y+1,mix(line,a,.35))
        for _ in range(2): x=int(t.r.integers(N)); t.px(x,y+2,mix(c,line,.25) if isinstance(c,str) else c*.75+C(line)*.25)
    return t
def stamZij(name,a,b,c):
    t=T(name,a)
    for x in range(N):
        s=[0,1,2,1,0,0,1,2,0,1,1,0,2,1,0,1][x]
        for y in range(N): t.px(x,y,[a,b,c][s])
    t.spots(9,[b,c],(1,1),(2,4)); t.spots(5,[a],(1,1),(2,3)); return t
def stamTop(name,bark,a,b):
    t=T(name,a)
    for y in range(N):
        for x in range(N):
            d=max(abs(x-7.5),abs(y-7.5))+.25*(((x-7.5)**2+(y-7.5)**2)**.5)
            t.px(x,y,bark if max(abs(x-7.5),abs(y-7.5))>7 else [a,b][int(d/1.35)%2])
    return t
def berkZij():
    t=T('berk','#f4f1e8'); t.spots(12,['#e6e1d4','#ebe7dc'],(1,3),(1,2)); 
    for x,y,l in ((1,2,3),(9,4,4),(4,8,2),(12,10,3),(6,13,4),(14,1,1)):
        for i in range(l): t.px(x+i,y,'#4c4844')
        t.px(x+1,y+1,'#8a857c')
    return t
def blad(name,a,b,c,d,extra=()):
    t=T(name,a); t.spots(34,[b],(1,2),(1,2)); t.spots(24,[c],(1,2)); t.spots(9,[d],(1,1),(1,2))
    for col,n in extra: t.spots(n,[col],(1,1))
    return t
def glas():
    t=T('glas','#e4f7ff'); t.p[...,3]=0
    for i in range(N):
        for x,y in ((i,0),(i,15),(0,i),(15,i)): t.px(x,y,'#e9f9ff')
    for i in range(N): t.px(i,15,'#b9dcec'); t.px(15,i,'#b9dcec')
    for x,y in ((3,6),(4,5),(5,4),(6,3),(4,7),(5,6),(6,5),(7,4),(10,12),(11,11),(12,10)): t.px(x,y,'#ffffff')
    return t
def baksteen():
    t=T('baksteen','#e8d7c4')
    for r in range(4):
        for k in range(-1,3):
            x0=k*8+(4 if r%2 else 0); c=['#cf6148','#c4563f','#d86d52','#bf4f3a'][(r*3+k*5)%4]
            for x in range(x0,x0+7):
                if 0<=x<N or True:
                    for q in range(3): t.px(x,r*4+q,c if q else mix(c,'#ffffff',.14))
    return t
def steenGlad():
    t=T('sg','#ccd1d9'); t.spots(10,['#c4c9d2','#d3d8df'],(2,5)); t.edge(.10,.16); return t
def wol(name,a):
    t=T(name,a); a=C(a)
    for y in range(N):
        for x in range(N):
            k=(x//2+y//2)%2; w=((x%4)+(y%4))
            f=1.035 if k else .975
            if (x%4==0 and y%4==1) or (x%4==2 and y%4==3): f+=.055
            if (x%4==3 and y%4==3) or (x%4==1 and y%4==1): f-=.055
            t.px(x,y,np.clip(a*f+(4 if f>1 else 0),0,255))
    t.edge(.05,.08); return t
def kristal(name,a,b,c,d):
    t=T(name,a)
    pts=[((0,0),(7,6)),((15,2),(7,6)),((7,6),(4,15)),((7,6),(13,12)),((13,12),(15,15)),((4,15),(0,10)),((13,12),(9,15))]
    for y in range(N):
        for x in range(N):
            r=(x*2+y*3)//9%3; t.px(x,y,[a,b,c][r])
    for (x0,y0),(x1,y1) in pts:
        n=max(abs(x1-x0),abs(y1-y0))
        for i in range(n+1): t.px(round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n),d)
    t.px(4,3,'#ffffff'); t.px(5,3,'#ffffff'); t.px(11,8,'#ffffff'); t.px(10,13,'#ffffff'); return t
def lamp():
    t=T('lamp','#ffe9a6')
    for y in range(N):
        for x in range(N):
            m=max(abs(x-7.5),abs(y-7.5)); t.px(x,y,'#a8682e' if m>7 else '#d49545' if m>6 and (x+y)%2 else '#ffd873' if m>5 else '#ffe9a6' if m>3 else '#fff8dc')
    for i in range(N): t.px(i,7,'#eebf62'); t.px(7,i,'#eebf62')
    return t
def goud():
    t=T('goud','#ffd23c'); t.spots(8,['#ffdc5c','#ffe57e'],(2,4)); t.spots(5,['#f3bb26'],(2,4)); 
    for i in range(4): t.px(4+i,6-i,'#fff6c8'); t.px(9+i,12-i,'#fff6c8')
    t.edge(.14,.22); return t
def water():
    t=T('water','#49a9ec'); t.spots(10,['#3f9ce2'],(3,6)); t.spots(8,['#6cc0f5'],(2,5)); t.spots(4,['#a6defc'],(1,3)); return t
def lava():
    t=T('lava','#ff8a1e'); t.spots(16,['#ff7012','#fb5f0c'],(2,5),(1,2)); t.spots(12,['#ffb23c'],(2,4)); t.spots(6,['#ffe27a'],(1,3)); return t
def kist(top):
    t=plank('kist','#cf9345','#c48739','#8f5a24','#e8b86c')
    for i in range(N):
        for x,y in ((i,0),(0,i),(15,i),(i,15)): t.px(x,y,'#7a4a1f')
    for x in (3,12):
        for y in range(N): t.px(x,y,'#f5cc4a'); t.px(x+(1 if x<8 else -1),y,'#d8a52c')
    if not top:
        for x in range(N): t.px(x,6,'#6b3f1a')
        t.rect(6,4,9,9,'#ffd84e'); t.rect(6,9,9,9,'#c9951f'); t.px(7,6,'#5a3514'); t.px(8,6,'#5a3514'); t.px(7,7,'#5a3514'); t.px(8,7,'#5a3514')
    return t
def bodem(): return cells('bodem','#4d5262',['#565b6b','#4a4f5e','#616677'],'#393d4a',8)
def steenDonker():
    t=T('sd','#565468'); t.spots(14,['#4c4a5d','#504e62'],(2,5)); t.spots(8,['#64627a','#6b6982'],(2,4)); t.spots(4,['#403e50'],(2,3)); return t
def erts(name,cols,hi):
    t=steen(); t.r=np.random.default_rng(len(name)*77+ord(name[0]))
    for x,y in ((3,3),(10,2),(6,8),(12,10),(3,12)):
        for dx,dy,c in ((0,0,cols[0]),(1,0,cols[0]),(0,1,cols[1]),(1,1,cols[1]),(-1,1,cols[1]),(1,-1,cols[0]),(0,0,hi)): t.px(x+dx,y+dy,c)
        t.px(x+2,y+1,'#7d8290'); t.px(x,y+2,'#7d8290')
    return t
def hoed(name,a,b,dots):
    t=T(name,a); t.spots(12,[b],(1,3)); 
    for x,y,r in ((4,4,2.3),(12,10,2.6),(3,13,1.6),(12,2,1.5)):
        for j in range(-3,4):
            for i in range(-3,4):
                if (i*i+j*j)**.5<r: t.px(x+i,y+j,dots)
    return t
def hoedOnder():
    t=T('ho','#f3e6cc')
    for x in range(N):
        for y in range(N): t.px(x,y,'#f6ecd6' if x%3 else '#dfcca6')
    return t
def steel():
    t=T('steel','#f5ebd6'); t.spots(10,['#ebdcc0'],(1,1),(3,6)); t.spots(6,['#fdf7ea'],(1,1),(2,5)); return t
def cactusZij():
    t=T('cz','#55b45c')
    for x in range(N):
        for y in range(N): t.px(x,y,['#3f9a4c','#55b45c','#62c268','#55b45c'][x%4])
    for x,y in ((1,2),(5,6),(9,1),(13,5),(1,10),(5,13),(9,9),(13,12)): t.px(x,y,'#fff6d0'); t.px(x+1,y+1,'#2f7f3e')
    return t
def cactusTop():
    t=T('ct','#62c268'); 
    for i in range(N): 
        for x,y in ((i,0),(0,i),(15,i),(i,15)): t.px(x,y,'#3f9a4c')
    for i in range(3,13): t.px(i,i,'#7fd67f'); t.px(i,15-i,'#7fd67f')
    return t
def bloem(name,a,b,hart):
    t=T(name,a); t.p[...,3]=0
    for y in range(7,16): t.px(7,y,'#4f9f3a'); t.px(8,y,'#3f8a30')
    for x,y in ((5,12),(4,11),(6,13),(10,11),(11,10),(9,12),(3,10),(12,9)): t.px(x,y,'#5fb544')
    for y in range(1,9):
        for x in range(3,13):
            d=((x-7.5)**2+(y-4.5)**2)**.5; k=abs(((np.arctan2(y-4.5,x-7.5)*5/(2*np.pi))%1)-.5)
            if d<4.3-1.5*(k<.18): t.px(x,y,a if (x+y)%3 else b)
    for x,y in ((7,4),(8,4),(7,5),(8,5)): t.px(x,y,hart)
    return t
def sprieten(name,cols,top=None):
    t=T(name,cols[0]); t.p[...,3]=0
    for x0,h,l in ((2,9,-1),(4,12,0),(6,8,1),(8,13,0),(10,10,-1),(12,12,1),(14,8,0)):
        for q in range(h):
            x=x0+(l if q>h*.6 else 0); c=cols[(x0+q//3)%len(cols)]; t.px(x,15-q,c)
            if q<h*.5: t.px(x+1,15-q,cols[(x0+1)%len(cols)])
        if top:
            for q in range(5): t.px(x0+l+(q%2),15-h-q+3,top[q%len(top)])
    return t
def varen():
    t=T('varen','#3f9a48'); t.p[...,3]=0
    for k,(dx,h) in enumerate(((-1,9),(1,10),(0,13),(-1.6,6),(1.6,6))):
        for q in range(h):
            x=7.5+dx*q*.55; y=15-q*(1-.02*q*abs(dx)); t.px(int(x),int(y),'#2f8440')
            if q>2:
                for s in (1,2): 
                    if s<3-q/h*2: t.px(int(x)-s,int(y)+(s>1),['#4fb057','#3f9a48'][q%2]); t.px(int(x)+s,int(y)+(s>1),['#4fb057','#3f9a48'][q%2])
    return t
def pompoenZij(lach=False):
    t=T('pz','#f28c2c')
    for x in range(N):
        for y in range(N): t.px(x,y,['#dd7420','#f28c2c','#fb9e42','#f28c2c','#e67e24'][x%5])
    t.shade(1.0); 
    for x in range(N): t.px(x,0,'#fbb060'); t.px(x,15,'#c9651a')
    if lach:
        L='#fff0a0'; D='#ffcf4a'
        for x0 in (3,10):
            for y in range(4,8):
                for x in range(3): t.px(x0+x,y,L if y<7 else D)
        for x in range(3,13): t.px(x,10,L)
        for x in range(4,12): t.px(x,11,L); 
        for x in range(5,11): t.px(x,12,D)
        for x in (6,9): t.px(x,10,'#f28c2c')
    return t
def pompoenTop():
    t=pompoenZij(); t.rect(6,6,9,9,'#5d8f35'); t.rect(7,7,8,8,'#86bf4b'); return t
def stuiter():
    t=T('st','#7cf06a'); 
    for y in range(N):
        for x in range(N):
            m=max(abs(x-7.5),abs(y-7.5)); t.px(x,y,'#4fc94a' if m>7 else '#a4fb8e' if m>5.5 else '#66dd5c' if m>4 else '#7cf06a')
    for x,y in ((5,5),(6,5),(5,6),(10,9)): t.px(x,y,'#e8ffe0')
    for x,y in ((6,10),(7,11),(8,11),(9,10)): t.px(x,y,'#2f9a3a')
    t.px(6,8,'#2f9a3a'); t.px(9,8,'#2f9a3a'); return t
def glim(name,a):
    t=T(name,a); a=C(a); w=np.full(3,255.)
    for y in range(N):
        for x in range(N):
            m=max(abs(x-7.5),abs(y-7.5)); t.px(x,y,a*.86 if m>7 else a*(1-.16)+w*.16 if m>5.5 else a*(1-.3)+w*.3 if (x+y)%6<1 else a)
    return t
def spoor():
    t=T('spoor','#8a5630'); t.p[...,3]=0
    for y in (1,5,9,13):
        for q in range(2): 
            for x in range(1,15): t.px(x,y+q,'#9a6438' if q==0 else '#7a4a26')
    for y in range(N):
        for x,c in ((3,'#d5dae2'),(4,'#9aa1ae'),(11,'#d5dae2'),(12,'#9aa1ae')): t.px(x,y,c)
    return t
def spoorBocht():                                # from the lower edge to the right one, round the corner at the lower right
    t=T('spoor','#8a5630'); t.p[...,3]=0
    for y in range(N):
        for x in range(N):
            u,v=16-(x+.5),16-(y+.5); d=(u*u+v*v)**.5; a=np.degrees(np.arctan2(v,u))
            if 1.6<d<14.6 and abs((a%30)-15)*np.pi/180*d<1.05: t.px(x,y,'#9a6438' if (a%30)<15 else '#7a4a26')
            if 11.5<=d<13.5: t.px(x,y,'#d5dae2' if d>=12.5 else '#9aa1ae')
            if 3.5<=d<5.5: t.px(x,y,'#d5dae2' if d>=4.5 else '#9aa1ae')
    return t
def hooi(top):
    t=T('hooi','#e8c24c')
    for y in range(N):
        for x in range(N): t.px(x,y,['#e8c24c','#f2d36a','#d9ae3a','#edca58'][int(t.r.integers(4))] if not top else ['#f2d36a','#e8c24c'][(max(abs(x-7),abs(y-7))//2)%2])
    if not top:
        for x in range(N):
            for y in (4,11): t.px(x,y,'#c0503a'); t.px(x,y+1,'#9c3d2c')
    return t
def mos():
    t=kei(); t.r=np.random.default_rng(5)
    for x,y,r in ((3,3,3),(11,5,2.6),(6,11,3.2),(14,13,2.4)):
        for j in range(-3,4):
            for i in range(-3,4):
                if (i*i+j*j)**.5<r-t.r.random()*.8: t.px(x+i,y+j,['#6fa040','#5f8f38','#83b54c'][int(t.r.integers(3))])
    return t
def akker():
    t=T('ak','#7f5434')
    for y in range(N):
        for x in range(N): t.px(x,y,['#6a4429','#7f5434','#91633f','#7f5434'][y%4] if (x*5+y)%9 else '#5b3a22')
    return t
def lantaarn():
    t=T('la','#ffe08a'); 
    for y in range(N):
        for x in range(N):
            k='#4a4f5e' if y<3 or y>12 or x in (4,11) else '#fff3c4' if 6<=x<=9 else '#ffd76a'
            t.px(x,y,k)
    return t
def hek():
    t=plank('hek','#a56d3e','#9a6438','#6d4322','#c48a55'); return t
def paddoKlein():
    t=T('pk','#4ff0d0'); t.p[...,3]=0
    for cx,top,r in ((5,6,3),(11,9,2)):
        for y in range(top+2,16): t.px(cx,y,'#f0fff8'); t.px(cx+1,y,'#c9efe2')
        for y in range(top-1,top+3):
            w=r-(1 if y<top else 0)
            for x in range(cx-w+1,cx+w+1): t.px(x,y,'#8dffe8' if y<top+1 else '#4ff0d0' if y<top+2 else '#28c4b0')
        t.px(cx,top,'#ffffff')
    return t
def huid(name,a):
    t=T(name,a); a=C(a); t.spots(9,[np.clip(a*.985,0,255),np.clip(a*1.02+2,0,255)],(2,5),(1,2)); return t
def boem(top):                                   # stripes like a party cracker; on top a red button that asks to be pushed, on the sides a burst with a star in it
    t=T('boem','#ff9436')
    for y in range(N):
        for x in range(N): t.px(x,y,'#ffb04a' if (x+y)//2%4==0 else '#fff3d6' if (x+y)//2%4<3 and (x+y)//2%4>1 else '#ff8a2e')
    if top:
        for y in range(N):
            for x in range(N):
                d=((x-7.5)**2+(y-7.5)**2)**.5
                if d<5.6: t.px(x,y,'#8a2f4a' if d>4.7 else '#f0405a' if d>3.4 else '#ff6a7c')
        t.px(6,5,'#ffd9de'); t.px(7,5,'#ffd9de'); t.px(5,6,'#ffd9de')
    else:
        r=[6.8,3.9]
        for y in range(N):
            for x in range(N):
                u,v=x-7.5,y-7.5; d=(u*u+v*v)**.5; a=np.arctan2(v,u)/(2*np.pi)*8%1; g=r[1]+(r[0]-r[1])*abs(a-.5)*2
                if d<g: t.px(x,y,'#c23a86' if d>g-1.1 else '#ff62b0')
        for x,y0,y1 in ((5,7,7),(6,6,8),(7,4,10),(8,4,10),(9,6,8),(10,7,7)): t.rect(x,y0,x,y1,'#fff07a')
        for x,y in ((4,7),(11,7),(6,9),(9,9)): t.px(x,y,'#fff07a')
    t.edge(.06,.12); return t
make={'grasTop':grasTop,'grasZij':grasZij,'aarde':aarde,'steen':steen,'kei':kei,'zand':zand,'sneeuw':sneeuw,'sneeuwZij':sneeuwZij,'ijs':ijs,'pad':pad,'padZij':padZij,
'kleiRood':lambda:klei('kr','#cf5f3f','#c2543a','#db7050'),'kleiOranje':lambda:klei('ko','#ea9145','#e08339','#f2a25a'),'kleiGeel':lambda:klei('kg','#f3c565','#eab852','#f9d47e'),
'zandsteenTop':zandsteenTop,'zandsteenZij':zandsteenZij,'plankLicht':lambda:plank('pl','#e0ae69','#d8a45e','#a9743a','#f3cd92'),'plankDonker':lambda:plank('pd','#965f37','#8b5630','#5f381d','#b57a4c'),
'stamZij':lambda:stamZij('sz','#94663a','#7f552f','#a5764a'),'stamTop':lambda:stamTop('stt','#7f552f','#d9b27c','#c39a63'),'berkZij':berkZij,'berkTop':lambda:stamTop('bt','#f0ece0','#ecd3a4','#dbbd88'),
'oerwoudZij':lambda:stamZij('oz','#85633f','#6d4f31','#977249'),'oerwoudTop':lambda:stamTop('ot','#6d4f31','#d2a06c','#ba8752'),
'bladGroen':lambda:blad('bg','#58ab3a','#4c9a33','#6fc24a','#3a7f2b'),'bladLicht':lambda:blad('bl','#a5d444','#93c43a','#bfe45e','#7bab30'),'bladOerwoud':lambda:blad('bo','#33933f','#2a8238','#48ab4c','#1f6a30'),
'bladRoze':lambda:blad('br','#fba3c8','#f48bb8','#ffc3dc','#e673a6',(('#fff2f7',9),)),'bladDen':lambda:blad('bd','#418c5c','#377b4e','#57a673','#2b6844'),'glas':glas,'baksteen':baksteen,'steenGlad':steenGlad,
'kristalBlauw':lambda:kristal('kb','#5cc6fb','#7ad6ff','#46b2f0','#c8f2ff'),'kristalRoze':lambda:kristal('krz','#ff83dc','#ff9fe6','#f56bcd','#ffe0f8'),'kristalGroen':lambda:kristal('kgr','#5df0a0','#80fab6','#44dd8c','#dcffe9'),
'lamp':lamp,'goud':goud,'water':water,'lava':lava,'kistTop':lambda:kist(True),'kistZij':lambda:kist(False),'bodem':bodem,'steenDonker':steenDonker,
'steenGoud':lambda:erts('goud',['#ffd84e','#e8ac28'],'#fff3b8'),'steenKristal':lambda:erts('kristal',['#7fd8ff','#4ab4ec'],'#e6faff'),
'hoedRood':lambda:hoed('hr','#ea4a3c','#dd3d32','#fff6ea'),'hoedOnder':hoedOnder,'steel':steel,'hoedGloei':lambda:hoed('hg','#3fe0c6','#33cdb8','#c9fff2'),'cactusZij':cactusZij,'cactusTop':cactusTop,
'bloemRood':lambda:bloem('b1','#f4504c','#ff7a6c','#ffe066'),'bloemGeel':lambda:bloem('b2','#ffdb4d','#ffe985','#f08a2c'),'bloemBlauw':lambda:bloem('b3','#6f92ff','#96b2ff','#fff3a8'),
'hoogGras':lambda:sprieten('hg2',['#66b140','#559f38','#7dc24e']),'varen':varen,'koren':lambda:sprieten('ko2',['#e0b84a','#cfa53a','#eccb66'],['#fbe08a','#f0c552']),
'pompoenZij':pompoenZij,'pompoenTop':pompoenTop,'pompoenLach':lambda:pompoenZij(True),'stuiter':stuiter,
'spoor':spoor,'hooi':lambda:hooi(False),'hooiTop':lambda:hooi(True),'mos':mos,'akker':akker,'lantaarn':lantaarn,'hek':hek,'paddoKlein':paddoKlein,'huidLicht':lambda:huid('h1','#f9cda6'),'huidMidden':lambda:huid('h2','#cf9466'),'huidDonker':lambda:huid('h3','#8a5a3c'),'spoorBocht':spoorBocht,'boemTop':lambda:boem(True),'boemZij':lambda:boem(False)}
for n,c in dict(wolWit='#f7f5ef',wolGrijs='#a3a9b3',wolZwart='#3a3d47',wolRood='#e6443b',wolOranje='#f8912f',wolGeel='#ffd43c',wolLimoen='#9adb40',wolGroen='#35a352',wolHemel='#66caf4',wolBlauw='#4169dd',wolPaars='#9a58d6',wolRoze='#f98cbf').items(): make[n]=lambda n=n,c=c: wol(n,c)
for n,c in dict(glimRood='#ff5148',glimOranje='#ff9a38',glimGeel='#ffe148',glimGroen='#58df5e',glimBlauw='#46b4ff',glimIndigo='#5a63f2',glimPaars='#b35cf2').items(): make[n]=lambda n=n,c=c: glim(n,c)
miss=[n for n in names if n not in make]
if miss: sys.exit('no picture for '+' '.join(miss))
all_=[]
rim={'steen','kei','baksteen','steenDonker','mos','bodem','hoedRood','hoedGloei','zandsteenZij','kleiRood','kleiOranje','kleiGeel','steenGoud','steenKristal'}
for n in names:
    t=make[n]()
    if n in rim: t.edge(.05,.09)
    all_.append(np.clip(np.round(t.p),0,255).astype(np.uint8))
out=np.stack(all_); os.makedirs(R+'/Art/Blok',exist_ok=True); os.makedirs(R+'/tmp',exist_ok=True)
out.tofile(R+'/Art/Blok/tegels.raw')
# For the engine: every pixel eight by eight, so that it stays a crisp little square and still has mips. Under what is see-through lies the colour of its neighbour, or a dark rim shows from afar.
big=[]
for a in out:
    b=a.copy()
    if (b[...,3]<128).any(): m=b[...,3]>=128; b[~m,:3]=b[m][:,:3].mean(0)
    big.append(np.kron(b,np.ones((8,8,1),np.uint8)))
Image.fromarray(np.concatenate(big,0)).save(R+'/Art/Blok/T_BlokTegels.png',optimize=True)
# One by one, 16 x 16, for the pile the engine makes of them (Tools/BlokArt.py); the colour under what is see-through as above.
os.makedirs(R+'/Art/Blok/tegel',exist_ok=True)
for i,b in enumerate(big): Image.fromarray(b[::8,::8]).save(R+'/Art/Blok/tegel/T%03d.png'%i)
# And every kind as a little block in his hand, for the row at the bottom and the wall with all of them: ten in a row, 128 each, seen from above the corner.
kinds=re.findall(r'^SOORT\((\w+),\s*(\w+),\s*0x\w+,\s*(\w+),\s*(\w+),\s*(\w+)',open(R+'/Source/Eiland/IslandBlokSoorten.inl').read(),re.M)
def blokje(vorm,boven,zij):
    Q=256; pic=np.zeros((Q,Q,4)); a=out[names.index(boven)].astype(float); b=out[names.index(zij)].astype(float); yy,xx=np.mgrid[0:Q,0:Q]+.5
    if vorm in('Kruis','Plat','Leeg'):
        k=np.clip(((xx-24)/13).astype(int),0,15),np.clip(((yy-24)/13).astype(int),0,15); inn=(xx>=24)&(xx<232)&(yy>=24)&(yy<232); pic[inn]=a[k[1][inn],k[0][inn]] if vorm=='Plat' else b[k[1][inn],k[0][inn]]
        return Image.fromarray(np.clip(pic,0,255).astype(np.uint8)).resize((128,128),Image.LANCZOS)
    hoog=.5 if vorm=='Half' else 1.; half=.30 if vorm=='Paal' else 1.; cx,E=128.,104.; top=16.+(1-hoog)*112; h=112.*hoog; c30=E; s30=E*.5
    def vlak(o,u,v,tex,f,rij=1.):                      # a side: its corner and its two edges on the picture
        det=u[0]*v[1]-u[1]*v[0]; px,py=xx-o[0],yy-o[1]; p=(px*v[1]-py*v[0])/det; q=(py*u[0]-px*u[1])/det; inn=(p>=0)&(p<1)&(q>=0)&(q<1)
        i=np.clip((p[inn]*16).astype(int),0,15); j=np.clip((q[inn]*16*rij+16*(1-rij)).astype(int),0,15); t=tex[j,i].copy(); t[:,:3]=np.clip(t[:,:3]*f,0,255); m=t[:,3:4]/255.; old=pic[inn]; new=t*m+old*(1-m); new[:,3]=np.maximum(t[:,3],old[:,3]); pic[inn]=new
    r=half; g=(1-r)*.5; m=lambda x,y,z:(cx+(x-y)*c30,top+(x+y)*s30+z*h)
    if vorm in('Ruit','Paal') or a[...,3].min()<255 or b[...,3].min()<255:         # what is behind shows through it
        vlak(m(g,g,0),np.subtract(m(g+r,g,0),m(g,g,0)),(0,h),b,.55,hoog); vlak(m(g,g+r,0),np.subtract(m(g,g,0),m(g,g+r,0)),(0,h),b,.65,hoog)
    vlak(m(g,g,0),np.subtract(m(g+r,g,0),m(g,g,0)),np.subtract(m(g,g+r,0),m(g,g,0)),a,1.06)
    vlak(m(g,g+r,0),np.subtract(m(g+r,g+r,0),m(g,g+r,0)),(0,h),b,.88,hoog); vlak(m(g+r,g+r,0),np.subtract(m(g+r,g,0),m(g+r,g+r,0)),(0,h),b,.70,hoog)
    return Image.fromarray(np.clip(pic,0,255).astype(np.uint8)).resize((128,128),Image.LANCZOS)
kaart=Image.new('RGBA',(1280,128*((len(kinds)+9)//10)))
for i,(n,vorm,boven,zij,onder) in enumerate(kinds):
    if i: kaart.paste(blokje(vorm,boven,zij),(i%10*128,i//10*128))
kaart.save(R+'/Art/Blok/T_BlokKaart.png',optimize=True); print(len(kinds),'kinds',kaart.size)
W=11; H=(len(names)+W-1)//W; s=Image.new('RGB',(W*104,H*104),(70,90,110))
for i,a in enumerate(out): im=Image.fromarray(a).resize((96,96),0); s.paste(im,(4+i%W*104,4+i//W*104),im)
s.save(R+'/tmp/tegels.png'); print(len(names),'pictures')
