"""The shoals of the warm reef: six kinds of fish, each to be known by its shape and its colours from ten metres away. They look along +x, their middle is at nought."""
import numpy as np
import grow
from zuid import *
from grow import unit,UP
from zuid_blad import *
from zuid_strand import oval
def smooth(keys,q):
    """A soft line through (where, how much)."""
    a=np.array(keys,float); t=np.linspace(0,1,201); v=np.interp(t,a[:,0],a[:,1]); k=np.exp(-(np.arange(-14,15)/6.)**2); k/=k.sum(); w=np.convolve(np.pad(v,14,mode="edge"),k,"valid"); return np.interp(q,t,w)
def fish(p,L,H,W,tall,wide,bands,shade,arch=0.,sides=16,back=None):
    """The trunk in rings of its own colour, tail first. tall and wide: how high and how thick it is along itself. back: (paint, how far down it reaches: 1 the very top, 0 the middle).
    Gives back z of the back, z of the belly, x."""
    mid=lambda q:arch*H*np.sin(np.pi*q); X=lambda q:(q-.5)*L; half=-.5*np.pi
    for a,b,paint in bands:
        q=np.linspace(a,b,max(3,int(round((b-a)*26)))); h=H/2*smooth(tall,q); w=np.maximum(W/2*smooth(wide,q),.0016)
        def part(u0,u1,k,paint,q=q,h=h,w=w):
            u=np.linspace(u0,u1,k); V=np.stack([np.broadcast_to(X(q)[:,None],(len(q),k)),w[:,None]*np.cos(u)[None]*(1-.12*np.sin(u)[None]),mid(q)[:,None]+h[:,None]*np.sin(u)[None]],-1); skin_part(p,V,shade(q[:,None],np.sin(u)[None]),paint,X(q),mid(q))
        if back:
            e=np.arcsin(back[1]); part(half-0.,e,sides//2+1,paint); part(np.pi-e,np.pi*1.5,sides//2+1,paint); part(e,np.pi-e,7,back[0])
        else: part(half,1.5*np.pi,sides+1,paint)
    return (lambda q:mid(q)+H/2*smooth(tall,q)),(lambda q:mid(q)-H/2*smooth(tall,q)),X
def skin_part(p,V,shade,paint,x,z):
    """One strip of the skin: the same, but open at its sides."""
    n,m=V.shape[:2]; da=np.gradient(V,axis=1); dz=np.gradient(V,axis=0); N=np.cross(da,dz); out=V-np.stack([x,0*x,z],1)[:,None]; l=np.linalg.norm(N,axis=2); N[l<1e-12]=out[l<1e-12]+1e-9; N=unit(N)
    if (N*out).sum()<0: N=-N
    i,j=np.meshgrid(np.arange(n-1),np.arange(m-1),indexing="ij"); q=(i*m+j).ravel(); T=np.concatenate([np.stack([q,q+1,q+m+1],1),np.stack([q,q+m+1,q+m],1)]); P=V.reshape(-1,3); f=np.cross(P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]])
    if (f*N.reshape(-1,3)[T[:,0]]).sum()<0: T=T[:,[0,2,1]]
    p.add("grow",P,T,N.reshape(-1,3),np.stack([np.full(n*m,(grow.COLUMN[paint]+.5)/grow.WIDE),np.clip(np.broadcast_to(shade,(n,m)).ravel(),.01,.99)],1),np.zeros((n*m,2))+[.5,1.],np.ones((n*m,2)))
def tail(p,x,z,root,long,high,fork,paint,lo=.35,hi=.95):
    """fork: how deep it is cut; 0 is a round fan."""
    s=np.linspace(-1,1,11); t=np.linspace(0,1,5)[:,None]; reach=long*(1-fork*(1-np.abs(s)**1.4)) if fork>0 else long*np.sqrt(np.clip(1.12-s**2,.1,1))
    V=np.stack([x+.012*long-t*reach[None],np.zeros((5,11)),z+s[None]*(root*(1-t)+high*t**.8)],-1); sheet(p,V,lo+(hi-lo)*(t*.7+.3*np.abs(np.sin(s*19))[None]),np.zeros((5,11,2))+[.5,1.],1.,0.,paint,"grow")
def comb(p,X,edge,a,b,high,paint,up=1.,swept=.35,peak=.7,lo=.35,hi=.95,n=11):
    """A fin along the back or under the belly between a and b of its length. peak: where it is highest."""
    q=np.linspace(a,b,n); u=np.linspace(0,1,n); f=np.where(u<peak,np.clip(np.sin(u/peak*np.pi/2),0,1)**.7,np.clip(np.cos((u-peak)/(1-peak)*np.pi/2),0,1)**.8) if 0<peak<1 else 1-0*u; t=np.linspace(0,1,4)[:,None]; z=edge(q)*.90
    V=np.stack([X(q)[None]-t*swept*high*f[None],np.zeros((4,n)),z[None]+up*t*high*f[None]],-1); sheet(p,V,lo+(hi-lo)*(t*.65+.35*np.abs(np.sin(u*26))[None]),np.zeros((4,n,2))+[.5,1.],1.,0.,paint,"grow")
def hands(p,x,y,z,long,paint,droop=.25):
    for s in (-1,1):
        o=np.linspace(-1,1,7); t=np.linspace(0,1,4)[:,None]; d=unit(np.array([-.72,s*.62,-droop])); up=unit(np.array([-.25,0.,1.])); V=np.array([x,s*y,z])+t[...,None]*long*np.sqrt(np.clip(1.1-o**2*.7,.1,1))[None,:,None]*d+(o[None]*long*(.10+.30*t))[...,None]*up; sheet(p,V,.45+.5*t,np.zeros((4,7,2))+[.5,1.],1.,0.,paint,"grow")
def eyes(p,x,y,z,r,ring="white"):
    for s in (-1,1):
        e=np.array([x,s*y,z]); d=(.18,s,.06); p.lathe([(r,0,.95),(r*.8,r*.42,.95),(0,r*.55,.95)],ring,e,10,d); p.lathe([(r*.62,r*.40,.03),(r*.45,r*.66,.03),(0,r*.74,.05)],"zwart",e,9,d)
SLIM=[(0,.20),(.10,.24),(.35,.72),(.62,1.),(.80,.90),(.93,.52),(1.,.06)]; THICK=[(0,.12),(.12,.24),(.40,.78),(.66,1.),(.84,.92),(.95,.55),(1.,.08)]
DISC=[(0,.13),(.08,.17),(.26,.70),(.50,1.),(.70,.93),(.86,.55),(.94,.26),(1.,.06)]
@model("vis_goud")
def goud(p,i):
    """The gold fish that hang over a coral by the hundred: orange, a purple cheek, a tail like a swallow."""
    L,H,W=.25,.092,.050; a,b,X=fish(p,L,H,W,SLIM,THICK,[(0,.80,"vuurkoraal"),(.80,1,"vuurkoraal")],lambda q,s:np.clip(.62-.30*s+.10*np.sin(q*60)*np.abs(s),.05,.98))
    tail(p,X(0),0,.010,.105,.066,.72,"hersenkoraal"); comb(p,X,a,.20,.78,.036,"heliconia",peak=.8); comb(p,X,b,.18,.46,.030,"heliconia",-1.,.6,.6); hands(p,X(.70),W*.46,-.004,.048,"orchidee"); eyes(p,X(.87),W*.36,.012,.0105,"orchidee")
@model("vis_blauw")
def blauw(p,i):
    """Blue as a bluebell, with a yellow tail."""
    L,H,W=.31,.150,.052; a,b,X=fish(p,L,H,W,DISC,THICK,[(0,.14,"sun"),(.14,1,"strelitzia")],lambda q,s:np.clip(.42-.28*s+.12*np.cos(q*40)*(1-np.abs(s)),.03,.98))
    tail(p,X(0),0,.011,.085,.066,.42,"sun"); comb(p,X,a,.13,.86,.026,"zwart",peak=.25,lo=.05,hi=.5); comb(p,X,b,.13,.60,.024,"zwart",-1.,.35,.3,lo=.05,hi=.5); hands(p,X(.68),W*.47,-.006,.055,"sun"); eyes(p,X(.87),W*.38,.018,.0115)
@model("vis_geel")
def geel(p,i):
    """A yellow disc with a small mouth."""
    L,H,W=.30,.205,.046; a,b,X=fish(p,L,H,W,DISC,THICK,[(0,.12,"white"),(.12,1,"sun")],lambda q,s:np.clip(.74-.24*s+.08*np.sin(q*46+s*3),.05,.98))
    tail(p,X(0),0,.013,.070,.055,.12,"sun",.6,1.); comb(p,X,a,.10,.84,.048,"sun",peak=.30,lo=.5,hi=1.); comb(p,X,b,.10,.62,.044,"sun",-1.,.35,.28,lo=.5,hi=1.); hands(p,X(.66),W*.47,-.010,.052,"hersenkoraal"); eyes(p,X(.865),W*.38,.024,.0115)
@model("vis_zilver")
def zilver(p,i):
    """Long and silver: hundreds of them turn as one ring."""
    L,H,W=.42,.108,.052; a,b,X=fish(p,L,H,W,SLIM,THICK,[(0,1,"white")],lambda q,s:np.where(s>.42,.62-.5*s,.72-.34*s),back=("salie",.42))
    tail(p,X(0),0,.010,.105,.078,.80,"salie",.15,.7); comb(p,X,a,.42,.66,.040,"salie",swept=.9,peak=.75,lo=.1,hi=.6); comb(p,X,b,.12,.40,.022,"salie",-1.,.6,.8,lo=.3,hi=.8); hands(p,X(.72),W*.46,-.004,.060,"salie"); eyes(p,X(.89),W*.36,.012,.0135)
@model("vis_streep")
def streep(p,i):
    """Black and white bars, a yellow tail and a pennant that trails behind it: it comes to look at him."""
    L,H,W=.30,.215,.050; a,b,X=fish(p,L,H,W,DISC,THICK,[(0,.12,"sun"),(.12,.27,"zwart"),(.27,.50,"white"),(.50,.68,"zwart"),(.68,.80,"white"),(.80,.88,"zwart"),(.88,1,"white")],lambda q,s:np.clip(.62-.22*s,.05,.98))
    tail(p,X(0),0,.013,.062,.052,.10,"sun",.5,1.); comb(p,X,a,.12,.62,.055,"sun",peak=.35,lo=.4,hi=1.); comb(p,X,b,.12,.52,.055,"zwart",-1.,.4,.35,lo=.05,hi=.5); hands(p,X(.64),W*.47,-.012,.050,"sun"); eyes(p,X(.845),W*.40,.020,.0115)
    t=np.linspace(0,1,12); c=np.stack([X(.60)-.02*t-.30*t**1.5,0*t,a(.60)-.012+.150*np.sin(t*2.0)-.05*t**2],1); w=.013*(1-t)**.6+.0015; V=np.stack([c-np.stack([.3*w,0*w,w],1),c+np.stack([.3*w,0*w,w],1)]); sheet(p,V,.8,np.zeros((2,12,2))+[.5,1.],1.,0.,"white","grow")
@model("vis_papegaai")
def papegaai(p,i):
    """The parrot fish: as long as his arm, sea green and pink, with a beak that he can hear nibble."""
    L,H,W=.74,.270,.135; a,b,X=fish(p,L,H,W,[(0,.34),(.10,.38),(.35,.82),(.62,1.),(.82,.88),(.94,.60),(1.,.18)],[(0,.24),(.12,.34),(.40,.84),(.66,1.),(.86,.90),(.96,.62),(1.,.20)],[(0,.10,"roze_koraal"),(.10,.72,"hel"),(.72,.78,"roze_koraal"),(.78,.955,"hel"),(.955,1,"schelp")],lambda q,s:np.clip(.52-.26*s+.20*np.sin(q*74)*np.cos(s*7),.03,.98),sides=20)
    tail(p,X(0),0,.046,.150,.120,.30,"roze_koraal"); comb(p,X,a,.12,.80,.052,"roze_koraal",peak=.5); comb(p,X,b,.12,.48,.046,"roze_koraal",-1.,.4,.5); hands(p,X(.70),W*.47,-.01,.150,"roze_koraal"); eyes(p,X(.865),W*.43,.050,.019,"sun")
