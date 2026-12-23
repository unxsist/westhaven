"""Pastes pictures of one size into a sheet: plak.py <folder> <out.jpg>"""
import sys,math
from pathlib import Path
from PIL import Image,ImageDraw
f=sorted(Path(sys.argv[1]).glob("*.png")); im=[Image.open(p).convert("RGB") for p in f]; w,h=im[0].size; c=min(len(im),max(2,math.ceil(math.sqrt(len(im)*1.5)))); r=math.ceil(len(im)/c); out=Image.new("RGB",(c*w,r*h)); d=ImageDraw.Draw(out)
for k,(p,i) in enumerate(zip(f,im)): out.paste(i,(k%c*w,k//c*h)); d.text((k%c*w+6,k//c*h+4),p.stem[4:],fill="black")
out.save(sys.argv[2],quality=88); print(sys.argv[2],out.size)
