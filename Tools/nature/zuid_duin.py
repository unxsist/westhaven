"""The slides of sand down the great dunes: a gate of driftwood with flags on the crest, and the sled that waits under it."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP
from zuid_blad import *
RED,YEL,TUR,ORA,ROZ=("hibis","brem","hel","vuurkoraal","orchidee")
@model("duin_vlag")
def poort(p,i):
    """Two crooked poles, a rope between them that sags, bright flags on it, and long ribbons at the tops that show the wind."""
    r=p.rng; tops=[]
    for k,s in enumerate((-1,1)):
        f=np.array([0.,1.50*s,-.9]); t=np.array([-.10+.12*k,1.62*s,4.25+.22*k]); c=bezier(f,(f+t)/2+np.array([.10*s,.09,.0]),t,12); q=np.linspace(0,1,12)
        loft(p,c,.075-.030*q,"bark_dood",12,shape=lambda a,b,k=k:1+.07*np.sin(b*3+a*2.1+k)+.05*np.sin(a*7+b)); tops.append(c)
        p.lathe([(.052,-.03,.5),(.075,.02,.7),(.055,.09,.9),(0,.115,1.)],"brem" if k else "hibis",t,12)
        # rope wound round it where the flags hang, and stones that hold its foot
        for h in (3.55,3.62,3.69,3.76): u=np.linspace(0,6.2832,13); at=c[np.abs(c[:,2]-h).argmin()]; p.tube(np.stack([at[0]+np.cos(u)*.068,at[1]+np.sin(u)*.068,h+.02*np.sin(u)],1),.014,5,"grow",paint="thatch",lo=.4,hi=.8)
        # two ribbons, long and narrow, with a wave in them
        for j,(col,L,w,dz) in enumerate(((TUR,2.5,.085,0.),(YEL,1.9,.07,-.16)) if k==0 else ((ROZ,2.3,.085,0.),(ORA,2.7,.07,-.16))):
            n=17; m=3; u=np.linspace(0,1,n); b=np.linspace(-1,1,m); o=unit(np.array([.35+.2*j,-.85,0.])); S=np.cross(UP,o); mid=t+UP*(-.08+dz)+o*(L*u)[:,None]*.93+S*(.16*np.sin(u*7.5+j*2+k)*u)[:,None]-UP*(.55*u**1.6*L*.42)[:,None]+UP*(.05*np.sin(u*9+j)*u)[:,None]
            V=mid[:,None]+UP[None,None]*(b*w)[None,:,None]*(1-.45*u)[:,None,None]+S[None,None]*(b*w*.35)[None,:,None]
            sheet(p,V,.55+.35*np.cos(u*7.5+j*2+k)[:,None]*np.ones((1,m)),np.zeros((n,m,2))+[.5,1.],1.,.9*u[:,None],col,"foliage")
    a=tops[0][np.abs(tops[0][:,2]-3.66).argmin()]; b_=tops[1][np.abs(tops[1][:,2]-3.72).argmin()]; n=34; u=np.linspace(0,1,n); rope=a+(b_-a)*u[:,None]-UP*(.62*4*u*(1-u))[:,None]; p.tube(rope,.013,5,"grow",paint="thatch",lo=.4,hi=.8)
    for j,col in enumerate((RED,YEL,TUR,ORA,ROZ,YEL,RED,TUR)):
        m=.10+.80*(j+.5)/8; at=lambda x:np.stack([np.interp(x,u,rope[:,d]) for d in range(3)],-1); h=7; q=np.linspace(0,1,h); half=.043; V=np.zeros((h,5,3)); e=np.linspace(-1,1,5); ph=r.uniform(0,6.28)
        for x,k in enumerate(q): c=at(np.clip(m+half*e*(1-k),0,1)); mid=at(m); V[x]=mid+(c-mid)-UP*(.50*k)+np.array([1.,0,0])*((.10*k*np.sin(ph+k*2.6)+.035*k*np.sin(e*3+ph)))[:,None]
        sheet(p,V,.50+.40*np.cos(ph+q*2.6)[:,None]*np.ones((1,5)),np.zeros((h,5,2))+[.5,1.],1.,.55*q[:,None],col,"foliage")
@model("duin_slee_a","duin_slee_b")
def slee(p,i):
    """A sled for sand: a bright board with a curled nose, a stripe over it, and a loop of rope to hold on to. It looks along +x, its belly at zero."""
    col,stripe=((RED,"brem"),(TUR,"schelp"))[i]; n=26; m=15; u=np.linspace(0,1,n); b=np.linspace(-1,1,m)
    x=-.62+1.34*np.minimum(u/.80,1.)+.13*np.sin(np.clip((u-.80)/.20,0,1)*np.pi*.62); z=.006+.05*np.clip((u-.62)/.38,0,1)**1.4+.27*np.clip((u-.76)/.24,0,1)**1.55; w=.27*np.sin(np.pi*np.clip(.5*np.minimum(u/.16,1.),0,1))**.5*(1-.22*np.clip((u-.70)/.30,0,1)**2)
    for side,(lift,flip) in enumerate(((.030,False),(0.,True))):
        V=np.stack([np.broadcast_to(x[:,None],(n,m)),w[:,None]*b[None],z[:,None]+lift+.050*np.abs(b)[None]**3.2*np.ones((n,1))],-1); shade=.62+.16*np.abs(b)[None]**4*np.ones((n,1))
        sheet(p,V,shade if not side else shade*.6,np.zeros((n,m,2))+[.5,1.],1.,0.,col,"koraal" if False else "foliage")
        if not side: k=np.abs(b)<.36; q=V[:,k]+UP*.004; sheet(p,q,.85*np.ones(q.shape[:2]),np.zeros(q.shape[:2]+(2,))+[.5,1.],1.,0.,stripe,"foliage")
    rim=np.concatenate([np.stack([x,w,z+.066],1),np.stack([x,-w,z+.066],1)[::-1]]); p.tube(np.concatenate([rim,rim[:1]]),.017,6,"grow",paint=stripe,lo=.55,hi=.95)
    # a cushion to sit on, a wooden bar for his feet, the rope
    s=np.linspace(0,np.pi,7); p.lathe([(.205*np.sin(v)**.45+.001,.055-.032*np.cos(v),.45+.35*np.sin(v)) for v in s],"brem" if i else "hel",np.array([-.26,0,.0]),22)
    p.tube(np.array([[.33,-.25,.085],[.33,0,.088],[.33,.25,.085]]),.019,7,"grow",paint="thatch",lo=.35,hi=.75)
    c=bezier(np.array([.70,.13,.27]),np.array([.10,.0,.60]),np.array([.70,-.13,.27]),14); p.tube(c,.011,5,"grow",paint="thatch",lo=.5,hi=.9)
