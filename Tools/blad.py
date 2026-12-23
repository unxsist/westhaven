"""blad.py <out.jpg> <columns> <width of one> <pictures...>: pictures side by side with their names."""
from PIL import Image, ImageDraw
import sys
out,cols,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); ims=[(p,Image.open(p).convert('RGB')) for p in sys.argv[4:]]
h=max(round(w*i.height/i.width) for _,i in ims); s=Image.new('RGB',(cols*w,-(-len(ims)//cols)*h))
for n,(p,i) in enumerate(ims):
    s.paste(i.resize((w,round(w*i.height/i.width)),Image.Resampling.LANCZOS),(n%cols*w,n//cols*h)); ImageDraw.Draw(s).text((n%cols*w+6,n//cols*h+4),p.split('/')[-1][:14],fill=(255,255,0),font_size=16,stroke_width=2,stroke_fill=(0,0,0))
s.save(out,quality=88)
