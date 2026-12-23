"""Who lives on the warm beach: a crab with eyes on stalks, and the sea turtle (her young are the same, small)."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP
from zuid_blad import *
from zuid_klein import col
def oval(top,low): return lambda run,a:1/np.sqrt(np.cos(a)**2+(np.sin(a)/np.where(np.sin(a)>0,top,low))**2)
@model("dier_krab")
def krab(p,i):
    """Looks along +x and walks along y. Its claws are raised: it waves."""
    c="vuurkoraal"; q=np.linspace(0,1,13); x=-.085+.17*q; loft(p,np.stack([x,0*x,.075+.012*np.sin(q*3.1)],1),.135*np.sin(np.pi*np.clip(q*.92+.04,0,1))**.45,"grow",22,oval(.40,.26),paint=c,light=lambda run,a,S:np.clip(.62+.22*np.sin(a)+.06*np.sin(a*9)*np.sin(run*70),.1,.98))
    for s in (-1,1):
        for k in range(4):
            u=(k-1.4)*.036; a=np.array([u*.9,s*.10,.070]); b=a+np.array([u*1.1,s*(.095+.01*(k%2)),.050]); e=a+np.array([u*2.0,s*(.165+.012*(1-abs(k-1.5))),-.070]); p.tube(np.stack([a,(a+b)/2+UP*.012,b,(b+e)/2+np.array([0,s*.014,.006]),e]),[.016,.015,.013,.009,.003],6,"grow",paint=c,lo=.35,hi=.75)
        big=1.25 if s>0 else .85; a=np.array([.055,s*.085,.080]); el=a+np.array([.055,s*.055,.030]); h=el+np.array([.035,-s*.012,.070])*big; p.tube(np.stack([a,(a+el)/2+UP*.01,el,h]),[.017,.018,.017,.020],7,"grow",paint=c,lo=.4,hi=.8)
        for k,(w,l) in enumerate(((.030,.105),(.017,.085))):
            o=np.array([.25,(-s if k==0 else s)*.42,1.]); g=bezier(h-UP*.01,h+unit(o)*l*.62*big,h+unit(np.array([.25,(s if k==0 else -s)*.05,1.]))*l*big,8); p.tube(g,np.array([.75,1.,.98,.86,.70,.50,.28,.05])*w*big,8,"grow",paint=c if k==0 else "schelp",lo=.5,hi=.95)
        st=np.array([.078,s*.036,.100]); ey=st+np.array([.012,s*.008,.062]); p.tube(np.stack([st,ey]),[.0085,.007],6,"grow",paint=c,lo=.5,hi=.7); z=np.linspace(0,np.pi,9); p.lathe([(max(np.sin(v)*.021,.0004),-np.cos(v)*.021,.97) for v in z],"white",ey+UP*.012,10); p.lathe([(.0125,0,.02),(.010,.006,.05),(0,.008,.10)],"cocoa",ey+np.array([.0165,s*.004,.016]),9,(1,s*.2,.12))
    m=np.linspace(-.8,.8,9); p.tube(np.stack([.088-.010*m*m,m*.045,.062+.016*m*m],1),.0042,5,"grow",paint="cocoa",lo=.1,hi=.2)
SHELL=lambda run,a,S:np.clip(.80-.42*np.maximum(np.exp(-((run*5.2+(np.abs(np.sin(a))>.80)*.5)%1-.5)**2/.004),np.maximum(np.exp(-((np.abs(a-np.pi/2)-.55)/.05)**2),np.exp(-((np.abs(a-np.pi/2)-1.22)/.05)**2)))+.10*np.sin(run*31+a*7)*np.sin(a*11),.08,.98)
@model("dier_schildpad_lijf")
def schildpad(p,i):
    q=np.linspace(0,1,22); x=-.52+1.02*q; loft(p,np.stack([x,0*x,.16+.02*np.sin(q*3.1)],1),.43*np.sin(np.pi*np.clip(q*.93+.03,0,1))**.52*(1-.10*(1-q)),"grow",40,oval(.62,.16),paint="mangrove",light=SHELL)
    loft(p,np.stack([x*1.02,0*x,.135+0*x],1),.455*np.sin(np.pi*np.clip(q*.93+.03,0,1))**.50*(1-.10*(1-q)),"grow",36,oval(.12,.20),paint="goudgras",light=lambda run,a,S:np.clip(.62+.25*np.sin(run*32),.2,.95))
    n=bezier(np.array([.40,0,.15]),np.array([.55,0,.17]),np.array([.66,0,.23]),7); loft(p,n,np.linspace(.105,.075,7),"grow",16,oval(.9,.9),paint="salie",light=lambda run,a,S:np.clip(.6+.2*np.sin(run*60+a*3),.2,.95))
    t=np.linspace(0,1,13); loft(p,np.stack([.60+.24*t,0*t,.245-.03*t],1),.105*np.sin(np.pi*np.clip(t*.86+.12,0,1))**.62,"grow",20,oval(.95,.80),paint="salie",light=lambda run,a,S:np.clip(.70-.28*(np.sin(run*46+np.cos(a*5)*1.5)>.72),.2,.95))
    for s in (-1,1):
        e=np.array([.755,s*.078,.262]); z=np.linspace(0,np.pi,9); p.lathe([(max(np.sin(v)*.030,.0004),-np.cos(v)*.030,.06) for v in z],"cocoa",e,12); p.lathe([(.0085,0,1.),(0,.002,1.)],"white",e+np.array([.012,s*.026,.014]),7,(.35,s,.5))
        g=bezier(np.array([-.36,s*.22,.12]),np.array([-.52,s*.36,.09]),np.array([-.66,s*.36,.03]),8); loft(p,g,np.array([.06,.075,.085,.09,.085,.07,.05,.01]),"grow",12,lambda run,a:1/np.sqrt(np.cos(a)**2+(np.sin(a)/.26)**2),paint="salie",light=lambda run,a,S:np.clip(.66+.2*np.sin(run*70+a*4),.2,.95))
    p.tube(np.stack([np.linspace(.80,.832,5),np.linspace(-.05,.05,5),.205+.010*np.abs(np.linspace(-1,1,5))],1),.0035,5,"grow",paint="cocoa",lo=.1,hi=.2); p.tube(np.array([[-.50,0,.12],[-.60,0,.08]]),[.03,.006],7,"grow",paint="salie")
def flipper(p,s):
    """Hangs on its own shoulder: the game turns it there."""
    g=bezier(np.array([0,0,0.]),np.array([.16,s*.36,.01]),np.array([-.12,s*.68,-.03]),14); t=np.linspace(0,1,14); loft(p,g,np.interp(t,[0,.2,.5,.8,1],[.055,.085,.105,.070,.006]),"grow",14,lambda run,a:1/np.sqrt(np.cos(a)**2+(np.sin(a)/.20)**2),paint="salie",light=lambda run,a,S:np.clip(.66-.26*(np.sin(run*44+a*3)>.55)+.1*np.sin(run*20),.15,.95))
@model("dier_schildpad_links")
def sl(p,i): flipper(p,1)
@model("dier_schildpad_rechts")
def sr(p,i): flipper(p,-1)
# A butterfly of twelve centimetres (a big one: he must see it): orange with black veins and a white-dotted edge. Wings hinge on x.
@model("vlinder_lijf")
def vl(p,i):
    p.tube(np.array([[-.030,0,-.002],[-.012,0,0],[.006,0,.002],[.018,0,.003],[.026,0,.004]]),[.0018,.0034,.0046,.0042,.0030],7,"grow",paint="cocoa",lo=.1,hi=.35)
    for s in (-1,1): p.tube(bezier(np.array([.026,s*.002,.005]),np.array([.040,s*.008,.016]),np.array([.050,s*.014,.016]),6),np.array([.0006]*5+[.0014]),4,"grow",paint="cocoa",lo=.05,hi=.1)
def wing_(p,s):
    for paint,k,z,lo,hi in (("cocoa",1.,0.,.05,.12),("heliconia",.80,.0007,.62,.98)):
        for tip,back,w in ((np.array([.040,s*.074,0]),0,.054),(np.array([-.030,s*.056,0]),1,.056)):
            root=np.array([.006 if not back else -.004,s*.003,0]); d=tip-root; L=np.linalg.norm(d); mid=root+d*(1-k)*.55
            for sg in (z,-z-.0002): p.leaves(np.array([mid+UP*sg]),unit(d)[None],(UP if sg>=0 else -UP)[None],L*k,w*k,paint,1.,None,0,.02,0,lo,hi,.62,0.,slot="grow",detail=True,tone=.06)
    for q in range(7): e=np.array([.048-.012*q,s*(.066-.0035*abs(q-1.5)),.0016]); p.lathe([(.0022,0,1.),(0,.0004,1.)],"white",e,6)
@model("vlinder_links")
def v1(p,i): wing_(p,1)
@model("vlinder_rechts")
def v2(p,i): wing_(p,-1)
@model("dier_vliegvis")
def vliegvis(p,i):
    """A flying fish, half an arm long: blue back, silver belly, four wings of glass."""
    q=np.linspace(0,1,15); x=-.20+.40*q; loft(p,np.stack([x,0*x,.004*np.sin(q*3.1)],1),.036*np.sin(np.pi*np.clip(q*.90+.07,0,1))**.8,"grow",14,oval(1.15,1.25),paint="corn_blue",light=lambda run,a,S:np.clip(.30+.55*(np.sin(a)<-.1)+.1*np.sin(run*80),.05,.98))
    for s in (-1,1):
        e=np.array([.155,s*.020,.012]); p.lathe([(.011,0,1.),(.008,.005,.9),(0,.006,.9)],"white",e,9,(.2,s,.1)); p.lathe([(.006,.004,.02),(0,.0075,.05)],"cocoa",e,7,(.2,s,.1))
        for root,tip,w in ((np.array([.09,s*.022,.012]),np.array([-.09,s*.215,.040]),.085),(np.array([-.07,s*.014,.0]),np.array([-.16,s*.085,.006]),.045)):
            d=tip-root; p.leaves(root[None],unit(d)[None],UP[None],np.linalg.norm(d),w,"puff",1.,None,0,.05,.05,.4,.95,.66,0.,slot="grow",detail=True)
    for z,l in ((1,.075),(-1,.105)): p.leaves(np.array([[-.195,0,0]]),unit(np.array([[-.75,0,z*.7]])),np.array([[0,1.,0]]),l,.024,"corn_blue",1.,None,0,.02,.05,.2,.8,.4,0.,slot="grow",detail=True)
