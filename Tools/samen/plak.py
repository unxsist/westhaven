"""Lays the pictures of the two halves beside each other, as father and child see them on the one screen.
plak.py <folder with Saved_1 and Saved_2> [every n-th] : writes samen_000123.jpg in <folder>/samen, and a sheet of them."""
import sys, pathlib
from PIL import Image
d=pathlib.Path(sys.argv[1]); step=int(sys.argv[2]) if len(sys.argv)>2 else 1
a,b=({p.stem.split('_')[1]:p for p in (d/f'Saved_{i}'/'Screenshots').rglob('avond_*.jpg') if p.stem.split('_')[1].isdigit()} for i in (1,2))
out=d/'samen'; out.mkdir(exist_ok=True); both=sorted(set(a)&set(b))[::step]; small=[]
for k in both:
    l,r=Image.open(a[k]).convert('RGB'),Image.open(b[k]).convert('RGB'); p=Image.new('RGB',(l.width+r.width,l.height)); p.paste(l,(0,0)); p.paste(r,(l.width,0)); p.save(out/f'samen_{k}.jpg',quality=88)
    small.append(p.resize((960,int(960*p.height/p.width)),Image.LANCZOS))
for n in range(0,len(small),12):
    part=small[n:n+12]; w,h=part[0].size; s=Image.new('RGB',(2*w+4,((len(part)+1)//2)*(h+4)),'#111')
    for i,p in enumerate(part): s.paste(p,((i%2)*(w+4),(i//2)*(h+4)))
    s.save(out/f'blad{n//12+1:02d}.jpg',quality=86)
print(len(both),'pictures of both halves, only one half:',len(set(a)^set(b)))
