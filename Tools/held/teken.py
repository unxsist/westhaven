#!/usr/bin/env python3
"""Draws the paths that Tests/Held.cpp writes (tmp/pad/<name>.csv): from above on the blocks of the world, and unrolled from the side with the ground under it.
   teken.py <csv> <png> [from seconds] [to seconds]"""
import csv,math,os,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFont
HIER=os.path.dirname(os.path.abspath(__file__)); BOOM=os.path.join(HIER,'..','..')
KLEUR=[(90,90,90),(40,110,220),(210,60,40),(150,60,190),(240,170,0),(0,140,90),(0,150,170),(230,110,30),(200,30,120),(120,70,30)]
NAAM=['loopt','vliegt','muur','plafond','zit','zwaai','zweeft','boog','hangt','knielt','zeilt']
ZEG=['Aan','Uit','Sprong','Draad','Los','Muur','Over','Plof','Zit','Hang','Net','Zeil','Veer','Vang','Cape','Dicht','Klap','Haak','Rand','Op','Stil','Snel','Knie','Stuk','Stap']
def letter(n):
    for f in ('/usr/share/fonts/TTF/DejaVuSans.ttf','/usr/share/fonts/liberation/LiberationSans-Regular.ttf','/usr/share/fonts/noto/NotoSans-Regular.ttf'):
        if os.path.exists(f): return ImageFont.truetype(f,n)
    return ImageFont.load_default()
def muren():
    keep=os.path.join(BOOM,'tmp','muren.npy'); src=os.path.join(BOOM,'Tests','World.txt')
    if os.path.exists(keep) and os.path.getmtime(keep)>os.path.getmtime(src): return np.load(keep)
    r=[]
    for l in open(src):
        if l[0]=='W':
            p=l[1:].split(); r.append([float(v) for v in p[:6]]+[float(p[7]) if len(p)>7 else 0.])
        elif l[0]=='F':
            p=l[1:].split(); k=int(p[0]); h=float(p[4])
            if k in (0,1,6,10,11) and h>2.5: r.append([float(p[1]),float(p[2]),.3,.3,float(p[3])+h,float(p[3]),9.])
    a=np.array(r); np.save(keep,a); return a
def main():
    rijen=list(csv.DictReader(open(sys.argv[1]))); van=float(sys.argv[3]) if len(sys.argv)>3 else 0.; tot=float(sys.argv[4]) if len(sys.argv)>4 else 1e9
    rijen=[r for r in rijen if van<=float(r['t'])<=tot]
    G=lambda k:np.array([float(r[k]) for r in rijen]); t,x,y,z,gr=G('t'),G('x'),G('y'),G('z'),np.maximum(G('grond'),0); doet=G('doet').astype(int); hx,hy,hz=G('hx'),G('hy'),G('hz'); ox,oy,oz=G('ox'),G('oy'),G('oz')
    s=np.concatenate([[0],np.cumsum(np.hypot(np.diff(x),np.diff(y)))]); W=1800
    # from above
    x0,x1,y0,y1=x.min()-25,x.max()+25,y.min()-25,y.max()+25; m=max((x1-x0)/W,(y1-y0)/900); Ht=int((y1-y0)/m)+1; hoog=max(z.max(),20)
    lang=max(s[-1],20.); zl,zh=min(gr.min(),z.min(),oz.min())-3,max(z.max(),hz.max(),oz.max())+4; schaal=min(W/lang,620/(zh-zl)); rij=W/schaal; stroken=int(math.ceil(lang/rij)); Hs=int((zh-zl)*schaal)+24
    if stroken==1: rij=lang
    im=Image.new('RGB',(W,Ht+stroken*Hs+40),(250,250,248)); d=ImageDraw.Draw(im); f=letter(13)
    A=muren(); k=(A[:,0]+A[:,2]>x0)&(A[:,0]-A[:,2]<x1)&(A[:,1]+A[:,3]>y0)&(A[:,1]-A[:,3]<y1); A=A[k]; A=A[np.argsort(A[:,4])]
    P=lambda a,b:((a-x0)/m,(b-y0)/m)
    grond=float(np.median(gr))
    for b in A:
        h=b[4]-grond
        if h<1.2: continue
        v=int(235-150*min(1.,h/60.))
        if b[6]==9.: q=P(b[0],b[1]); d.ellipse([q[0]-1.5,q[1]-1.5,q[0]+1.5,q[1]+1.5],fill=(150,190,140)); continue
        c,sn=math.cos(b[6]),math.sin(b[6]); d.polygon([P(b[0]+u*c-w*sn,b[1]+u*sn+w*c) for u,w in ((-b[2],-b[3]),(b[2],-b[3]),(b[2],b[3]),(-b[2],b[3]))],fill=(v,v,min(255,v+8)))
    for i in range(1,len(x)):
        d.line([P(x[i-1],y[i-1]),P(x[i],y[i])],fill=KLEUR[doet[i]],width=3)
    laatst=None
    for i in range(len(x)):
        if (hx[i],hy[i],hz[i])!=(0,0,0) and (hx[i],hy[i],hz[i])!=laatst: laatst=(hx[i],hy[i],hz[i]); d.line([P(x[i],y[i]),P(hx[i],hy[i])],fill=(0,0,0),width=1); q=P(hx[i],hy[i]); d.ellipse([q[0]-3,q[1]-3,q[0]+3,q[1]+3],fill=(220,0,0))
    for sec in range(int(t[0])+1,int(t[-1])+1,5): i=int(np.searchsorted(t,sec)); q=P(x[i],y[i]); d.text((q[0]+4,q[1]-14),str(sec),fill=(0,0,0),font=f)
    # from the side
    for n in range(stroken):
        a=n*rij; top=Ht+20+n*Hs; S=lambda ss,zz:((ss-a)*schaal,top+(zh-zz)*schaal); idx=np.where((s>=a-1)&(s<=a+rij+1))[0]
        if len(idx)<2: continue
        for zz in range(int(math.ceil(zl/10)*10),int(zh)+1,10): q=S(a,zz); d.line([(0,q[1]),(W,q[1])],fill=(226,226,226)); d.text((2,q[1]-14),f'{zz} m',fill=(150,150,150),font=f)
        d.polygon([S(s[idx[0]],zl)]+[S(s[i],gr[i]) for i in idx]+[S(s[idx[-1]],zl)],fill=(214,206,190))
        for i in idx[1:]: d.line([S(s[i-1],oz[i-1]),S(s[i],oz[i])],fill=(190,190,210),width=1)
        laatst=None
        for i in idx:
            h=(hx[i],hy[i],hz[i])
            if h!=(0,0,0) and (h!=laatst or i%12==0):
                laatst=h; dd=math.hypot(hx[i]-x[i],hy[i]-y[i]); ga=1 if i+1<len(x) and (hx[i]-x[i])*(x[min(i+1,len(x)-1)]-x[i-1])+(hy[i]-y[i])*(y[min(i+1,len(x)-1)]-y[i-1])>0 else -1
                d.line([S(s[i],z[i]+1.4),S(s[i]+ga*dd,hz[i])],fill=(170,170,170),width=1)
        for i in idx[1:]: d.line([S(s[i-1],z[i-1]),S(s[i],z[i])],fill=KLEUR[doet[i]],width=3)
        for i in idx:
            if rijen[i]['zeg']:
                for w in rijen[i]['zeg'].split(';'):
                    if w and int(w) not in (3,4,12): q=S(s[i],z[i]); d.text((q[0]-8,q[1]-30),ZEG[int(w)],fill=(120,0,0),font=f)
            if int(t[i]*60+.5)%60==0: q=S(s[i],z[i]); d.ellipse([q[0]-3,q[1]-3,q[0]+3,q[1]+3],fill=(0,0,0)); d.text((q[0]+4,q[1]+4),f'{t[i]:.0f}',fill=(0,0,0),font=f)
    for i,n in enumerate(NAAM): d.rectangle([10+i*95,im.height-16,24+i*95,im.height-4],fill=KLEUR[i]); d.text((28+i*95,im.height-18),n,fill=(0,0,0),font=f)
    im.save(sys.argv[2]); v=np.hypot(np.diff(x),np.diff(y))*60; vz=np.diff(z)*60; hv=np.sqrt(v*v+vz*vz)
    print(f'{os.path.basename(sys.argv[1]):18s} {t[-1]-t[0]:5.1f} s {s[-1]:6.0f} m  speed mean {hv.mean():4.1f} most {hv.max():4.1f}  height {z.min():.1f}..{z.max():.1f}  '+' '.join(f'{NAAM[k]} {np.mean(doet==k)*100:.0f}%' for k in range(10) if np.any(doet==k)))
main()
