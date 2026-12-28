"""omleiden.py <old IslandRailCourse.inl> <new.inl> [land.f32]: lays pieces of the railway anew and moves everything that hangs on metres along the line with it.
A detour: from one old corner to another, past vertices with a radius each; the arcs get soft ends. Heights: by place. What lies on the old pieces keeps its place and height."""
import re,sys,numpy as np
old,out=sys.argv[1:3]; t=open(old).read()
def block(name): i=t.index(name+'[]={'); return i,t.index('};',i)
def pairs(name): i,j=block(name); return np.array([tuple(map(float,q)) for q in re.findall(r'\{([-\d.]+),([-\d.]+)\}',t[i:j])])
def curve(C):                                      # exactly as IslandRail.cpp makes it
    n=len(C); f=[]
    for k in range(n):
        a,p,q,d=C[k-1],C[k],C[(k+1)%n],C[(k+2)%n]; m=max(2,int(np.hypot(*(q-p)))); u=(np.arange(m)/m)[:,None]
        f.append(.5*(2*p+(q-a)*u+(2*a-5*p+4*q-d)*u*u+(3*p-a-3*q+d)*u**3))
    f=np.vstack(f); g=np.vstack([f,f[:1]]); run=np.r_[0,np.cumsum(np.hypot(*np.diff(g,axis=0).T))]; count=round(run[-1]/2.); L=count*2.; at=np.arange(count)*2.*run[-1]/L
    return np.c_[np.interp(at,run,g[:,0]),np.interp(at,run,g[:,1])],L
C=pairs('Corners'); K=pairs('Knots'); P,L=curve(C)
near=lambda Q,x,y:int(np.argmin(np.hypot(Q[:,0]-x,Q[:,1]-y)))
# from (kept), to (kept), vertices x y radius
WAYS=[((2273.1,-748.7),(1709.2,-622.9),[(2128,-932,200),(1660,-1022,420),(1395,-905,420),(706,-905,172),(706,-558,172),(1130,-568,420),(1436,-786,400),(1736,-852,158)]),
      ((3190.4,618.1),(4059.4,1948.5),[(3352,650,176),(3512,140,176),(4494,140,172),(4488,560,420),(4083,1836,560)])]
def path(a,b,V,pre,post):                          # lines and arcs, then a running mean over 56 m: soft ends
    p=[np.array(a)]+[np.array(v[:2],float) for v in V]+[np.array(b)]; pts=[p[0]]
    for i,v in enumerate(V):
        u=(p[i+1]-p[i])/np.hypot(*(p[i+1]-p[i])); w=(p[i+2]-p[i+1])/np.hypot(*(p[i+2]-p[i+1])); th=np.arctan2(u[0]*w[1]-u[1]*w[0],u@w); c=v[2]*abs(np.tan(th/2)); r=v[2]
        s=p[i+1]-u*c; nrm=np.array([-u[1],u[0]])*np.sign(th); m=s+nrm*r; n=max(3,int(abs(th)*r/5)); 
        for k in range(n+1): an=th*k/n; d=-nrm*r; pts.append(m+np.array([d[0]*np.cos(an)-d[1]*np.sin(an),d[0]*np.sin(an)+d[1]*np.cos(an)]))
    pts.append(p[-1]); q=np.vstack([pre,pts,post]); run=np.r_[0,np.cumsum(np.hypot(*np.diff(q,axis=0).T))]; keep=np.r_[True,np.diff(run)>1e-6]; q=q[keep]; run=run[keep]
    s=np.arange(0,run[-1],2.); f=np.c_[np.interp(s,run,q[:,0]),np.interp(s,run,q[:,1])]; hard=f
    for _ in range(2): g=np.pad(f,((14,14),(0,0)),'edge'); f=np.stack([np.convolve(g[:,k],np.ones(29)/29,'valid') for k in (0,1)],1)
    i,j=near(hard,*a),near(hard,*b); k=np.arange(len(f)); w=np.clip((np.minimum(k-i,j-k)*2.-6.)/70.,0,1); w=(w*w*(3-2*w))[:,None]; f=(hard+(f-hard)*w)[i:j]      # at both ends exactly where the old line lies
    n=round(len(f)*2/62.); return f[(np.arange(1,n)*len(f)/n).astype(int)]
D=C; lost=[]
for a,b,V in WAYS:
    i=near(D,*a); j=near(D,*b); assert i<j; new=path(D[i],D[j],V,D[i-3:i],D[j+1:j+4]); lost.append((D[i],D[j])); D=np.vstack([D[:i+1],new,D[j:]])
Q,M=curve(D); span=[(near(P,*a)*2.,near(P,*b)*2.,near(Q,*a)*2.,near(Q,*b)*2.) for a,b in lost]
def moved(s):                                      # an old metre on the new line, or None on a piece that went
    shift=0.
    for a,b,c,d in span:
        if s<=a: return s+shift
        if s<b: return None
        shift=d-b
    return s+shift
at=lambda x,y:near(Q,x,y)*2.
# the heights of the new pieces, by place
HIGH=[(2250,-778,8.0),(2196,-850,7.),(2100,-945,5.2),(2020,-958,4.9),(1900,-978,5.6),(1800,-997,7.),(1700,-1010,9.4),(1610,-998,10.6),(1500,-950,10.6),(1390,-912,8.6),(1300,-905,6.),(1240,-905,4.4),(1200,-905,3.75),(920,-905,3.75),(886,-905,4.3),(850,-904,5.6),
      (780,-877,8.5),(722,-800,12.2),(708,-740,14.2),(720,-650,15.4),(800,-585,15.6),(1300,-668,15.),(1440,-770,13.6),(1560,-795,12.2),(1660,-782,11.2),(1715,-690,10.5),
      (3215,627,7.9),(3330,585,9.6),(3400,480,10.4),(3450,320,9.6),(3490,190,7.2),(3560,143,4.7),(3602,140,3.7),(4350,140,3.7),(4380,142,4.3),(4430,162,5.9),(4475,225,8.3),(4490,320,11.6),(4400,850,12.),(4330,1080,11.),(4080,1840,7.8)]
Z=[(moved(s),z) for s,z in K if moved(s) is not None and not any(a-6<s<b+6 for a,b,_,_ in span)]+[(at(x,y),z) for x,y,z in HIGH]; Z.sort()
SPANS=[("Kustbrug",(1740,-1006),(1318,-905)),("Straatbrug",(858,-905),(1386,-712)),("Sportbrug",(3268,602),(3548,146)),("Zeebrug",(4366,140),(4059.4,1948.5))]
i,j=block('Spans'); rows=[]
for m in re.finditer(r'\{([\d.]+),([\d.]+),Footing::(\w+),"([^"]*)"\}(,?)( *//[^\n]*)?',t[i:j]):
    a,b=float(m[1]),float(m[2]); na,nb=moved(a),moved(b)
    for p,q,c,d in span:                           # one that lay over the edge of a piece is cut there
        if na is None and p<a<q and b>q: na=d+4
        if nb is None and p<b<q and a<p: nb=c-4
        if a<=p and b>q: na is not None and c-4-na>8 and rows.append((na,c-4,m[3],m[4])); na=d+4
    if na is None or nb is None: print('gone:',m[0][:60]); continue
    rows.append((na,nb,m[3],m[4]))
rows+=[(at(*a),at(*b),'Bridge',n+'*') for n,a,b in SPANS]; rows.sort()
u=[]
for r in rows:                                     # two bridges that touch are one
    if u and r[0]-u[-1][1]<22 and r[2]==u[-1][2]=='Bridge' and '*' in r[3]+u[-1][3]: u[-1]=(u[-1][0],max(r[1],u[-1][1]),'Bridge',max(u[-1][3],r[3],key=lambda n:n[-1]=='*'))
    else: u.append(r)
g=lambda v:('%.1f'%v).rstrip('0').rstrip('.')
w=t; i,j=block('Corners'); w=t[:i]+'Corners[]={\n'+',\n'.join(', '.join('{%s,%s}'%(g(x),g(y)) for x,y in D[k:k+8]) for k in range(0,len(D),8))+t[j:]
i=w.index('Knots[]={'); j=w.index('};',i); w=w[:i]+'Knots[]={\n'+',\n'.join(','.join('{%s,%s}'%(g(s),('%.2f'%z).rstrip('0').rstrip('.')) for s,z in Z[k:k+12]) for k in range(0,len(Z),12))+w[j:]
i=w.index('Spans[]={'); j=w.index('};',i); w=w[:i]+'Spans[]={\n'+',\n'.join('    {%s.,%s.,Footing::%s,"%s"}'%(round(a),round(b),f,n.rstrip('*')) for a,b,f,n in u)+w[j:]
open(out,'w').write(w)
s=np.arange(0,M,2.); k=np.array(Z); zz=np.interp(s,np.r_[k[:,0],M+k[0,0]],np.r_[k[:,1],k[0,1]]); zz=np.convolve(np.r_[zz[-7:],zz,zz[:7]],np.ones(15)/15,'valid')
dx=np.roll(Q,-4,0)-np.roll(Q,4,0); yaw=np.unwrap(np.arctan2(dx[:,1],dx[:,0])); bend=np.abs(np.gradient(yaw,2.)); grade=np.abs(np.gradient(zz,2.))
print('length %g -> %g'%(L,M))
for a,b,c,d in span:
    m=(s>=c-60)&(s<=d+60); print('piece %.0f..%.0f: tightest %.0f m at %s, steepest %.3f at %s'%(c,d,1/bend[m].max(),Q[np.where(m)[0][np.argmax(bend[m])]].round(),grade[m].max(),Q[np.where(m)[0][np.argmax(grade[m])]].round()))
if len(sys.argv)>3:
    h=np.fromfile(sys.argv[3],'<f4').reshape(981,1281)
    for a,b,c,d in span:
        q=np.arange(int(c/2),int(d/2),20); print('  s x y rail land'); print(' | '.join('%d (%d,%d) %.1f/%.1f'%(i*2,Q[i,0],Q[i,1],zz[i],h[int(round((Q[i,1]+4900)/10)),int(round((Q[i,0]+6400)/10))]) for i in q))
# The two new stations and the crossings of the road round the stadium: once, at the end of their lists.
w=open(out).read()
if '"vliegveld"' not in w: w=w.replace('"Goudstad",2204.34,-1898.64,1,4,false,false}};','"Goudstad",2204.34,-1898.64,1,4,false,false},\n    {"vliegveld","Vliegveld","Vliegveld",1000.,-905.,1,1,false,false},\n    {"stadion","Stadion","Stadion",3930.,140.,-1,2,false,false}};')
if '3631.,140.' not in w: w=w.replace('{2364.6,1989.6,1.87,7}};           //','{2364.6,1989.6,1.87,7},{3631.,140.,2.0,5.75},{4317.,140.,1.156,5.75}};           // the last two: the road round the stadium;')
w=w.replace("glad.cpp made a railway of it); do not edit by hand.","glad.cpp made a railway of it); since 27 December with a loop past the airfield\n// and one through the island of the stadium (Tools/spoor/omleiden.py, which moves everything along that hangs on metres). Do not edit by hand.")
open(out,'w').write(w)
