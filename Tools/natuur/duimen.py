"""A sheet of thumbnails: duimen.py <folder with images> <out.jpg> [columns]. Reads untrusted pictures only."""
import sys
from pathlib import Path
from PIL import Image,ImageDraw
src=sorted(p for p in Path(sys.argv[1]).iterdir() if p.suffix.lower() in(".png",".jpg",".webp")); n=int(sys.argv[3]) if len(sys.argv)>3 else 8; S=230
out=Image.new("RGB",(n*S,((len(src)-1)//n+1)*(S+16)),"white"); d=ImageDraw.Draw(out)
for i,p in enumerate(src):
    im=Image.open(p).convert("RGBA"); im.thumbnail((S-4,S-4)); bg=Image.new("RGB",im.size,(120,120,120)); bg.paste(im,mask=im.split()[3]); x,y=(i%n)*S,(i//n)*(S+16); out.paste(bg,(x,y+14)); d.text((x+3,y),p.stem,fill="black")
out.save(sys.argv[2],quality=85)
