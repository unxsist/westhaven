"""The plants of the island of the dinosaurs: tree ferns, cycads, ferns higher than he is, leaves as big as an umbrella, horsetails and monkey-puzzle trees.
Called by build.py, which writes them with everything else that grows."""
import numpy as np
from grow import unit,bezier,UP


def feather(p,c,names,wide,leaf,m,lo=.2,hi=.85,slot="foliage",ao0=.4,sharp=.42,droop=.12,fold=.12,rib=.012,first=.10,flutter=.9,paint="fern"):
    """One frond along the curve c: a rib with leaflets on both sides, longest a little below the middle."""
    r=p.rng; k=len(c); p.tube(c,np.linspace(rib,rib*.2,k),4,slot,paint=paint,lo=.15,hi=.45)
    t=np.linspace(first,1.,m); s=np.linspace(0,1,k); q=np.stack([np.interp(t,s,c[:,j]) for j in range(3)],1); d=unit(np.stack([np.interp(t,s,np.gradient(c[:,j])) for j in range(3)],1))
    x=unit(np.cross(d,UP)); u=np.cross(x,d); w=wide*np.sin(np.clip(t*.84+.14,0,1)*np.pi)**.7+.02
    for sd in (-1,1): p.leaves(q,unit(x*sd+d*sharp-u*droop+r.normal(0,.03,(m,3))),unit(u+x*sd*.2),w*r.uniform(.93,1.06,m),w*leaf+.008,names,np.clip(ao0+(1-ao0)*t,0,1),unit(u+UP*.4),.45,fold,.20,lo,hi,slot=slot,flutter=flutter)


def add(model,crown,umbrella):
    @model("tree_varen_a","tree_varen_b")
    def varen(p,i):
        """A tree fern: a shaggy trunk and a parasol of fronds three metres long, new ones curled up in the middle."""
        r=p.rng; H=(3.7,5.6)[i]; n=16; t=np.linspace(-.03,1,n); path=np.stack([H*(.10,.16)[i]*np.maximum(t,0)**1.6,H*.03*np.sin(t*4),H*t],1); rad=.15+.13*np.exp(-np.maximum(t,0)*7.)+.05*t
        ph=r.uniform(0,6.28); p.tube(path,rad,13,"bark_palm",flare=lambda run,ang:1+.10*np.abs(((run*6.5)%1.)-.5)*2+.05*np.sin(ang*6+run*9+ph)); top=path[-1]; m=(20,22)[i]
        for k in range(m):
            a=k*2.39996; o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; L=(2.7,3.2)[i]*r.uniform(.9,1.08)*(1-.25*(u<.2)); el=1.15-1.05*u
            c=bezier(top+o*.08,top+o*L*.50+UP*L*(.60*np.sin(el)+.12),top+o*L*(.80+.16*u)+UP*L*(.26*np.sin(el)-.30-.26*u),13)
            feather(p,c,["fern","fern","palm"],L*.255,.23,34,lo=.18+.12*(1-u),hi=.90-.12*u,rib=.020,ao0=.35)
        for k in range(7):      # old ones hang down along the trunk
            a=k*.92+.3; o=np.array([np.cos(a),np.sin(a),0]); L=1.5*r.uniform(.7,1.1); c=bezier(top+o*.16-UP*.05,top+o*.55-UP*.05*L,top+o*.42-UP*L,8); feather(p,c,["thatch","leaf_brown"],.20,.20,16,.2,.7,ao0=.5,rib=.012,paint="cocoa",flutter=.5)
        for k in range(4):      # croziers
            a=k*1.7+.5; o=np.array([np.cos(a),np.sin(a),0]); h=.55+.18*k; s=np.linspace(0,1,22); w=np.clip((s-.45)/.55,0,1)*4.6*np.pi; R=.13*(1-np.clip((s-.45)/.55,0,1)*.82)
            c=top+UP*(np.minimum(s/.45,1)*h)[:,None]+o*(.06+.10*s)[:,None]; c=c+np.where((s>.45)[:,None],o*((.13-R*np.cos(w)))[:,None]+UP*(R*np.sin(w))[:,None],0); p.tube(c,np.linspace(.030,.014,22),6,"foliage",paint="lime",lo=.35,hi=.85)

    @model("cycad_a","cycad_b")
    def cycad(p,i):
        """A cycad: a short fat trunk like a pineapple, stiff shiny feathers and a cone in the middle."""
        r=p.rng; H=(.75,1.35)[i]; z=np.linspace(-.05,H,9); path=np.stack([0*z,0*z,z],1); p.tube(path,.24+.05*np.sin(np.linspace(.4,2.8,9)),14,"bark_palm",flare=lambda run,ang:1+.16*np.abs(np.sin(ang*5+run*16))*np.abs(np.sin(run*16)))
        top=np.array([0,0,H]); m=30
        for k in range(m):
            a=k*2.39996; o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; L=1.55*r.uniform(.88,1.08); el=1.25-1.2*u; d=o*np.cos(el)+UP*np.sin(el)
            c=bezier(top+o*.10,top+d*L*.55+UP*.05,top+d*L-UP*L*(.10+.22*u),9); feather(p,c,["holly","palm","bush"],.21,.10,26,.25,.92,slot="grow",ao0=.4,sharp=.75,droop=-.05,fold=.25,rib=.013,flutter=.35,paint="palm")
        p.lathe([(.02,-.05,.3),(.10,.02,.45),(.125,.16,.6),(.10,.32,.8),(.03,.43,.95),(0,.45,1.)],"tulip_orange",top,14,slot="grow",wob=.05)

    @model("fern_reus_a","fern_reus_b")
    def reus(p,i):
        """A fern he can hide under."""
        r=p.rng; m=(15,12)[i]; R=(1.75,2.15)[i]
        for k in range(m):
            a=k*2.39996+r.uniform(-.15,.15); o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; L=R*r.uniform(.82,1.1); c=bezier(o*.05-UP*.04,o*L*(.25+.25*u)+UP*L*(1.05-.35*u),o*L*(.75+.3*u)+UP*L*(.62-.45*u),12)
            feather(p,c,["fern","fern","bush"],L*.27,.24,26,.2,.9,slot="grow",ao0=.30,rib=.014,first=.16)

    @model("blad_a","blad_b")
    def blad(p,i):
        """Elephant's ears: leaves of a metre on long stalks."""
        r=p.rng; m=(11,9)[i]; one=np.ones(1)
        for k in range(m):
            a=k*2.39996+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; h=(1.65-1.05*u)*r.uniform(.9,1.1)*(1.,1.15)[i]; out=.25+.75*u
            e=o*out+UP*h; p.tube(bezier(o*.05-UP*.05,o*out*.35+UP*h*.8,e,9),np.linspace(.022,.012,9),6,"grow",paint=("stem","cocoa")[i],lo=.3,hi=.7,sway=.25)
            L=(1.02,.86)[i]*r.uniform(.85,1.1)*(1-.2*u); D=unit(o*.9-UP*(.35+.25*u)+r.normal(0,.08,3))
            # A leaf like this needs more than one fold: a fan of strips from the stalk to the edge.
            x=unit(np.cross(D,UP)); U=np.cross(x,D); nu,nv=9,7; s=np.linspace(0,1,nu); V=[];N=[];A=[]
            w=L*.44*np.sin(np.clip(s*.93+.07,0,1)**.62*np.pi)**.85; w[0]=L*.24; back=-.22*L
            for a_,(ss,ww) in enumerate(zip(s,w)):
                for v_ in np.linspace(-1,1,nv):
                    q=e+D*(L*ss+(back*abs(v_)**1.5*(1-ss)**2))+x*ww*v_+U*(L*(.10*abs(v_)**1.6-.26*ss**2.2)+.012*np.cos(v_*17)*(ss<.95)); V.append(q); N.append(unit(U+x*v_*-.35+D*ss*.5)); A.append(.45+.5*ss+.1*abs(v_))
            g=np.arange(nu*nv).reshape(nu,nv); T=np.concatenate([np.stack([g[:-1,:-1].ravel(),g[1:,:-1].ravel(),g[1:,1:].ravel()],1),np.stack([g[:-1,:-1].ravel(),g[1:,1:].ravel(),g[:-1,1:].ravel()],1)])
            col,_=p.paint(("bush","pad")[i],1); vv=np.tile(np.linspace(-1,1,nv),nu); sh=np.clip(.50+.20*np.repeat(s,nv)+.26*np.exp(-(vv/.10)**2)+.10*np.cos(vv*17)-.10*np.abs(vv)+r.uniform(-.08,.08),.02,.98)
            p.add("grow",np.array(V),T,np.array(N),np.stack([np.full(nu*nv,col[0]),sh],1),np.stack([.5+.5*vv,1-np.repeat(s,nv)],1),np.stack([np.clip(A,0,1),1-.45*np.repeat(s,nv)],1))

    @model("paardestaart_a")
    def staart(p,i):
        """Horsetails, as they stood along the water in their time: straight stalks with a skirt at every joint."""
        r=p.rng
        for k in range(10):
            b=np.append(r.uniform(-.75,.75,2),-.1); H=r.uniform(1.9,3.5); le=r.normal(0,.05,3)*[1,1,0]; n=15; t=np.linspace(0,1,n); c=b+UP*H*t[:,None]+le*H*(t**2)[:,None]
            p.tube(c,np.linspace(.034,.010,n),7,"grow",paint="reed",lo=.25,hi=.75,sway=.5)
            for j in range(2,n-1):
                a=np.linspace(0,6.283,13)[:12]+j; o=np.stack([np.cos(a),np.sin(a),0*a],1); L=.42*np.sin(np.clip(t[j]*1.05,0,1)*np.pi)**.6*(1.15-.55*t[j])+.04
                p.leaves(c[j]+o*.012,unit(o+UP*.62),UP+0*o,L*r.uniform(.85,1.1,12),.020,["reed","fern","stem"],.45+.5*t[j],unit(o+UP),.5,.1,.35,.3,.9,flutter=.8)
            p.lathe([(.005,-.02,.4),(.030,.03,.6),(.028,.10,.8),(0,.16,.95)],"cattail",c[-1],7)

    @model("tree_apen_a","tree_apen_b")
    def apen(p,i):
        """A monkey-puzzle tree: a bare trunk and high up an umbrella of long arms like green ropes, that sag and turn up at the end.
        The long-necks are the only ones that can reach it."""
        r=p.rng; H=(24.,18.5)[i]; R=(7.4,5.9)[i]; n=16; t=np.linspace(-.012,1,n); path=np.stack([H*(.030,-.045)[i]*np.sin(np.clip(t,0,1)*2.6),H*.018*np.sin(t*5+i),H*t],1); rad=(.40,.33)[i]*(1-np.clip(t,0,1)*.80)
        ph=r.uniform(0,6.28); p.tube(path,rad,14,"bark_pine",flare=lambda run,ang:1+.6*np.exp(-run/.55)*(1+.4*np.sin(ang*5+ph))+.045*np.abs(np.sin(run*2.4))); at=lambda h:np.array([np.interp(h,path[:,2],path[:,k]) for k in range(3)])
        def rope(c,thick,m,ao):
            """An arm covered all round with stiff pointed scales."""
            k=len(c); p.tube(c,np.linspace(thick,thick*.45,k),6,"foliage",paint="pine",lo=.10,hi=.40)
            s=np.linspace(.10,1.,m); v=np.linspace(0,1,k); q=np.stack([np.interp(s,v,c[:,j]) for j in range(3)],1); d=unit(np.stack([np.interp(s,v,np.gradient(c[:,j])) for j in range(3)],1)); x=unit(np.cross(d,UP)); u=np.cross(x,d)
            for j in range(4):
                a=np.arange(m)*.9+j*1.5708; o=x*np.cos(a)[:,None]+u*np.sin(a)[:,None]
                p.leaves(q+o*thick*.6,unit(d*.80+o),unit(o-d*.4),.36*r.uniform(.85,1.12,m)*(1-.25*s),.155,["spruce","pine","holly"],np.clip(ao+.35*s+.22*o[:,2],.12,1),unit(o+UP*.5),.5,.30,.10,.25,.86,flutter=.35)
        tiers=(7,6)[i]
        for k in range(tiers):
            u=k/(tiers-1); h=H*(.70+.29*u); arms=(12,11)[i]-int(4*u); L=R*(1.-.62*u**1.5)*r.uniform(.94,1.05)
            for j in range(arms):
                a=2*np.pi*(j+.5*(k%2)+r.uniform(-.12,.12))/arms; o=np.array([np.cos(a),np.sin(a),0]); l=L*r.uniform(.84,1.08); b=at(h)
                rise=.10+.62*u; c=bezier(b,b+o*l*.55+UP*l*(rise-.20),b+o*l+UP*l*(rise+.10),10); rope(c,.085,int(l*4.6),.30+.35*u)
                for sd in (-1,1):           # two side arms, each at its own place
                    f=r.uniform(.42,.62); q=c[int(f*9)]; w=unit(o+np.array([-o[1],o[0],0])*sd*r.uniform(.75,1.0)); m=l*(.46-.10*u); rope(bezier(q,q+w*m*.5-UP*m*.10,q+w*m+UP*m*.22,7),.065,int(m*4.8),.38+.35*u)
        rope(np.stack([at(H*.985),at(H)+UP*.45,at(H)+UP*1.1]),.09,7,.8)
