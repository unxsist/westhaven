"""wereld.py <folder with Plan.txt and World.txt of a dump (-IslandTest -IslandDump)> <Tests/World.txt>: the list of walls the tests read. Plan.txt has them all but says of a measured wall only that it
is one (1); World.txt knows how the lens treats it: 1 it passes over, 2 always drawn, the lens stays in front, 3 goes out of the picture as a whole. Copying Plan.txt alone made the camera tests fail."""
import sys
d,out=sys.argv[1:3]; walls=[l.split() for l in open(d+'/World.txt',errors='replace') if l[:2]=='w ']
def same(a,b): return all(abs(float(a[k])-float(b[k]))<.002 for k in(1,2,3,4,5))
at=0; n=[0]*4; lost=0; res=[]
for l in open(d+'/Plan.txt',errors='replace'):
    if l[:2]!='W ': res.append(l); continue
    q=l.split(); k=at
    while k<len(walls) and not same(q,walls[k]): k+=1
    if k==len(walls): lost+=1; res.append(l); continue
    at=k+1; g=int(walls[k][9])
    if len(q)==10: q[9]=str(max(1,g)); n[int(q[9])]+=1; l=' '.join(q)+'\n'
    res.append(l)
open(out,'w').writelines(res); print('measured walls: %d passed over, %d always drawn, %d go out; %d not found'%(n[1],n[2],n[3],lost)); sys.exit(lost>0)
