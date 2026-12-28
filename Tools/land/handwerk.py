"""handwerk.py <baked before> <the grid as it lay in the tree then> <newly baked> <out.inl>: the biomes somebody changed by hand in the baked grid go along into a new one (28 December)."""
import re,sys,numpy as np
def arr(t,name):
    i=t.index('const unsigned long long '+name+'[]={'); j=t.index('};',i); v=np.array([int(q,16) for q in re.findall(r'0x([0-9a-fA-F]+)ULL',t[i:j])],dtype='<u8'); return i,j,v
o,z,n=[open(k).read() for k in sys.argv[1:4]]
for name in re.findall(r'const unsigned long long (\w+)\[\]',z):
    a,b,(i,j,c)=arr(o,name)[2],arr(z,name)[2],arr(n,name)
    if (a==b).all(): continue
    x,y,w=a.view('<u1'),b.view('<u1'),c.view('<u1').copy()
    for m in(15,240): d=((x&m)!=(y&m))&((w&m)==(x&m)); w[d]=(w[d]&(255-m))|(y[d]&m); print(name,d.sum(),'kept')
    c=w.view('<u8'); n=n[:i]+'const unsigned long long '+name+'[]={\n'+''.join(','.join('0x%xULL'%v for v in c[k:k+12])+',\n' for k in range(0,len(c),12))+n[j:]
open(sys.argv[4],'w').write(n)
