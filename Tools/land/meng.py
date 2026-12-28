"""meng.py <old> <new> <regions.txt> <out>: takes the new land only where the regions say so and the old land everywhere else, so that no coast, river or road far away moves by a hand.
regions.txt: one region a line: name, over how many metres old goes over into new (inwards), then the corners x y x y ...; # is a comment. droog x y r: a river that has its mouth
in this circle is left out, and one that comes into it higher up ends there. hoog x y rx ry z: in this ellipse no meadow lies lower than z (under 2.9 m
the ground turns to sand), but for the banks of rivers and of the sea.
Both lands are 1281 x 981 samples of 10 m from (-6400,-4900): .f32 .flow .open .regen (blended), .biome .zee (chosen), .rivers (by where a river runs); .berg goes along from the old one."""
import sys,shutil,numpy as np
old,new,reg,out=sys.argv[1:5]; NX,NY=1281,981; X=-6400+10.*np.arange(NX); Y=-4900+10.*np.arange(NY); gx,gy=np.meshgrid(X,Y)
def inside(p,x,y):                                            # metres inside a polygon, below zero outside
    best=np.full(x.shape,1e9); odd=np.zeros(x.shape,bool); n=len(p)
    for i in range(n):
        ax,ay=p[i-1]; bx,by=p[i]; dx,dy=bx-ax,by-ay; t=np.clip(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0,1); best=np.minimum(best,np.hypot(x-ax-t*dx,y-ay-t*dy))
        if ay!=by: odd^=((ay>y)!=(by>y))&(x<ax+(y-ay)/(by-ay)*dx)
    return np.where(odd,best,-best)
R=[]; dry=[]; up=[]
for l in open(reg):
    a=l.split('#')[0].split()
    if a and a[0]=='droog': dry.append(tuple(map(float,a[1:4])))
    elif a and a[0]=='hoog': up.append(tuple(map(float,a[1:6])))
    elif a: v=list(map(float,a[1:])); R.append((a[0],v[0],[tuple(v[i:i+2]) for i in range(1,len(v),2)]))
W=np.zeros((NY,NX))
for name,soft,p in R: d=np.clip(inside(p,gx,gy)/soft,0,1); W=np.maximum(W,d*d*(3-2*d))
f=lambda n,e,t: np.fromfile(n+e,t).reshape(NY,NX)
h0,h1=f(old,'.f32','<f4'),f(new,'.f32','<f4'); h=h0+(h1-h0)*W; h=np.where(W<=0,h0,h)
# halfway between land and sea the mean is a shoal: there the nearer of the two decides
mix=(W>0)&(W<1)&((h0>0)!=(h1>0)); h=np.where(mix,np.where(W<.5,h0,h1),h)
for e in('.flow','.open','.regen'): a,b=f(old,e,'<f4'),f(new,e,'<f4'); np.where(W<=0,a,a+(b-a)*W).astype('<f4').tofile(out+e)
for e in('.biome','.zee'): np.where(W<.5,f(old,e,'<u1'),f(new,e,'<u1')).tofile(out+e)
at=lambda x,y: W[min(NY-1,max(0,int(round((y+4900)/10)))),min(NX-1,max(0,int(round((x+6400)/10))))]
def rivers(n,mine):
    r=[]
    for l in open(n+'.rivers'):
        a=l.split(); v=list(map(float,a[2:])); p=[v[i:i+4] for i in range(0,len(v),4)]; w=np.array([at(q[0],q[1])>=.5 for q in p])
        # of the old rivers the part outside the new land, of the new ones the part inside; from the mouth up, and it stops where the land changes hands
        good=w if mine else ~w; wet=np.array([all(np.hypot(q[0]-x,q[1]-y)>c for x,y,c in dry) for q in p])
        if not wet[0]: continue
        good=good&wet
        if not good[0]:
            if mine or a[0]=='mouth': continue
        k=len(p) if good.all() else int(np.argmin(good)); 
        if k>=14: r.append(' '.join([a[0],str(k)]+['%g'%z for q in p[:k] for z in q]))
    return r
a,b=rivers(old,False),rivers(new,True); open(out+'.rivers','w').write('\n'.join(a+b)+'\n')
smooth=lambda d: np.clip(d,0,1)**2*(3-2*np.clip(d,0,1))
for x,y,rx,ry,z in up:
    j0,j1=int((y-ry+4900)//10)-12,int((y+ry+4900)//10)+13; i0,i1=int((x-rx+6400)//10)-12,int((x+rx+6400)//10)+13; s=(slice(j0,j1),slice(i0,i1)); H=h[s]; gX,gY=gx[s],gy[s]; far=np.full(H.shape,200.)
    for q in zip(gX[H<=0],gY[H<=0]): far=np.minimum(far,np.hypot(gX-q[0],gY-q[1]))
    bank=np.full(H.shape,200.)
    for l in a+b:
        v=list(map(float,l.split()[2:]))
        for k in range(0,len(v),4):
            if x-rx-60<v[k]<x+rx+60 and y-ry-60<v[k+1]<y+ry+60: bank=np.minimum(bank,np.hypot(gX-v[k],gY-v[k+1]))
    w=smooth((1-np.hypot((gX-x)/rx,(gY-y)/ry))/.3)*smooth((far-15)/60)*smooth((bank-12)/40); zz=z+.5*(np.sin(gX/83+gY/140)*np.cos(gY/61-gX/190)+.6); h[s]=H+w*.35*np.log1p(np.exp((zz-H)/.35)); print('hoog',x,y,'lifted at most %.2f m'%(h[s]-H).max())
h.astype('<f4').tofile(out+'.f32')
for e in('.berg','.maat','.berg.txt'):
    try: shutil.copy(old+e,out+e)
    except FileNotFoundError: pass
print('new land in %d samples; rivers: %d old, %d new; land %.2f -> %.2f km2'%((W>0).sum(),len(a),len(b),(h0>0).sum()*1e-4,(h>0).sum()*1e-4))
