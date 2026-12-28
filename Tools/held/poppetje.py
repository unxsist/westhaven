"""Draws him in his suit from what Tools/held/pose.cpp wrote, with his real body and clothes, in seconds and without a card.
   poppetje.py <in.bin> <out.jpg> <t0> <t1> <n> [views: s side, b behind, f front, q quarter, o above] [outfit] [head] [hat]
   poppetje.py film <in.bin> <out.mp4> <view> [outfit] [head] [hat]"""
import math,os,struct,subprocess,sys
import numpy as np
from PIL import Image,ImageDraw
H=os.path.dirname(os.path.abspath(__file__)); BOOM=os.path.join(H,'..','..'); os.environ['HERO']=os.path.join(BOOM,'Tools','hero'); sys.path.insert(0,'work/vijf/leven/zien')
import zien as Z
if os.path.isdir(os.path.join(BOOM,'Art','Hero')): Z.HERE=os.path.join(BOOM,'Tools')           # my own models first (Art/Hero of this work folder)
_glb=Z.glb
def glb(name,lod='_lod1',tints=None,**k):
    """The parts of the three suits: no lower levels, and no glass in front of his eyes. hoofd~3: his hair under a hood (as the material does it)."""
    name,_,hide=name.partition('~')
    if not name.startswith('pak_') and not hide: return _glb(name,lod,tints=tints)
    key=(name,hide,str(tints))
    if key not in Z._m:
        out=_glb(name,'' if name.startswith('pak_') else lod,tints=tints)
        if name.startswith('pak_'): out=[p for p in out if not (np.ptp(p[5])<1e-6 and abs(p[5].flat[0]-.55)<1e-6)]
        if hide: out=[(kruip(V),N,b,w,t,c) if c.max()<9 and k==0 else (V,N,b,w,t,c) for k,(V,N,b,w,t,c) in enumerate(out)]
        Z._m[key]=out
    return Z._m[key]
def kruip(V):
    q=V-[0,.010,.915]; c=np.array([0.,-.028,.250]); d=q-c; r=np.linalg.norm(d/[.1145,.1390,.1390],axis=1); return np.where((q[:,2]>.10)[:,None],c+d/np.maximum(r,1.)[:,None],q)+[0,.010,.915]
Z.glb=glb
import re
REST=np.array(re.findall(r'FVector3f\(([-\d.]+)f,([-\d.]+)f,([-\d.]+)f\)',open(os.path.join(BOOM,'Source','Eiland','IslandPoses.inl')).read().split('Rest[Bones]=')[1].split('};')[0]),float)
DOET=['loopt','vliegt','muur','plafond','zit','zwaai','zweeft','boog','hangt','knielt','zeilt']
def lees(f):
    b=open(f,'rb').read(); n,k=struct.unpack('<ii',b[:8]); a=np.frombuffer(b,np.float32,offset=8).reshape(n,14+7*k+11); return a[:,:14],a[:,14:14+4*k].reshape(n,k,4),a[:,14+4*k:14+7*k].reshape(n,k,3),a[:,14+7*k:]
def mat(q):
    x,y,z,w=[q[...,i] for i in range(4)]
    return np.stack([np.stack([1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],-1),np.stack([2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],-1),np.stack([2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)],-1)],-2)
def buis(a,b,r,kleur):
    d=b-a; l=np.linalg.norm(d); d=d/max(l,1e-6); u=np.cross(d,[.3,.5,.8]); u/=np.linalg.norm(u); v=np.cross(d,u); V=[];T=[]
    for i in range(6): p=math.pi*i/3; q=(u*math.cos(p)+v*math.sin(p))*r; V+=[a+q,b+q]
    for i in range(6): j=(i+1)%6; T+=[[2*i,2*j,2*i+1],[2*i+1,2*j,2*j+1]]
    V=np.array(V); return V,np.tile([0.,0.,1.],(len(V),1)),np.array(T),np.tile(kleur,(len(V),1))
def beeld(L,G,P,E,view,size,parts,span=2.3,note=''):
    F=np.diag([1.,-1.,1.]); R=mat(G); T=P-np.einsum('bij,bj->bi',R,REST); M=np.zeros((len(G),3,4)); M[...,:3]=F@R@F; M[...,3]=(T*[1,-1,1])/100
    W=F@mat(L[4:8])@F; off=E[:3]*[1,-1,1]/100; A=np.zeros_like(M); A[...,:3]=W@M[...,:3]; A[...,3]=M[...,3]@W.T+off
    a=math.degrees(math.atan2(math.cos(L[10]),math.sin(L[10]))); ang={'s':90,'f':0,'b':180,'q':215,'r':-90,'o':180}[view]+a; extra=[]
    grond=L[12]/100
    if grond>-2.2:
        V=np.array([[-1.5,-1.5,grond],[1.5,-1.5,grond],[1.5,1.5,grond],[-1.5,1.5,grond]]); extra.append((V,np.tile([0.,0.,1.],(4,1)),np.array([[0,1,2],[0,2,3]]),np.tile([.36,.48,.32],(4,1))))
    if L[11]>.5: h=E[3:6]*[1,-1,1]/100; k=E[8:11]*[1,-1,1]/100; d=k-h; extra.append(buis(h,h+d*min(1,6/max(np.linalg.norm(d),.1)),.008,[.95,.95,.98]))
    im=Z.draw(parts,A,float(ang),size,(0,0,.85),size[1]/span,tilt=78 if view=='o' else 20 if view in 'bq' else 5,extra=extra,floor=False); ImageDraw.Draw(im).text((4,2),note,fill=(20,20,60),font=Z.FT); return im
def main():
    a=sys.argv[1:]; film=a[0]=='film'
    if film: f,uit,view=a[1:4]; rest=a[4:]
    else: f,uit=a[:2]; t0,t1,n=float(a[2]),float(a[3]),int(a[4]); views=a[5] if len(a)>5 else 's'; rest=a[6:]
    parts=[(rest[1] if len(rest)>1 else 'head_short',None)]+[(x,None) for x in (rest[0] if rest else 'outfit_hoodie').split('+')]+([(rest[2],None)] if len(rest)>2 else [])
    L,G,P,E=lees(f)
    if film:
        s=(560,620); p=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','%dx%d'%s,'-r','30','-i','-','-pix_fmt','yuv420p',uit],stdin=subprocess.PIPE)
        for i in range(0,len(L),2): p.stdin.write(np.asarray(beeld(L[i],G[i],P[i],E[i],view,s,parts,note='%.2f %s'%(L[i][0],DOET[int(L[i][9])]))).tobytes())
        p.stdin.close(); p.wait(); return
    s=(230,270); tiles=[]
    for v in views:
        for t in np.linspace(t0,t1,n): i=int(np.argmin(abs(L[:,0]-t))); tiles.append(beeld(L[i],G[i],P[i],E[i],v,s,parts,note='%.2f %s'%(L[i][0],DOET[int(L[i][9])])))
    k=min(n,8); r=math.ceil(len(tiles)/k); vel=Image.new('RGB',(k*s[0],r*s[1]))
    for i,im in enumerate(tiles): vel.paste(im,(i%k*s[0],i//k*s[1]))
    vel.save(uit,quality=88); print(uit,vel.size)
if __name__=='__main__': main()
