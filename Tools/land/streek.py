"""streek.py <grid.inl> <x0> <y0> <x1> <y1> <from,from..> <to> [<to where the ground is higher than> <h>]: gives a corner of the baked land another biome (numbers of enum Biome), so that a hill is not a patchwork of leftovers."""
import re,sys,numpy as np
f=sys.argv[1]; x0,y0,x1,y1=map(float,sys.argv[2:6]); weg=[int(v) for v in sys.argv[6].split(',')]; naar=int(sys.argv[7]); hoog=(int(sys.argv[8]),float(sys.argv[9])) if len(sys.argv)>9 else None
t=open(f).read()
def words(n): i=t.index('long long %s[]={'%n); i=t.index('{',i)+1; j=t.index('}',i); return i,j,np.array([int(v[:-3],16) for v in t[i:j].replace('\n','').split(',') if v],'<u8')
m=re.search(r'GridW=(\d+),GridH=(\d+); constexpr double GridX=([-\d.]+),GridY=([-\d.]+),GridStep=([\d.]+)',t); W,H=int(m[1]),int(m[2]); X,Y,S=map(float,m.groups()[2:])
h=words('Grid')[2].view('<i2')[:W*H].reshape(H,W)/32.
m=re.search(r'BiomeW=(\d+),BiomeH=(\d+); constexpr double BiomeStep=([\d.]+)',t); BW,BH,BS=int(m[1]),int(m[2]),float(m[3]); i,j,w=words('BiomeGrid'); b=w.view('<u1').copy(); n=0
for gy in range(BH):
    for gx in range(BW):
        x,y=X+gx*BS,Y+gy*BS
        if not(x0<=x<=x1 and y0<=y<=y1): continue
        k=gy*BW+gx; s=4*(k&1); v=(b[k>>1]>>s)&15
        if v in weg: q=hoog[0] if hoog and h[int(gy*BS/S),int(gx*BS/S)]>hoog[1] else naar; b[k>>1]=(b[k>>1]&(240>>s))|(q<<s); n+=1
c=b.view('<u8'); t=t[:i]+'\n'+''.join(','.join('0x%xULL'%v for v in c[a:a+12])+',\n' for a in range(0,len(c),12))+t[j:]
open(f,'w').write(t); print(n,'samples changed')
