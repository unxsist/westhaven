#!/usr/bin/env python3
"""vel.py <out.jpg> <columns> <width of one> <picture> ...: puts pictures side by side on one sheet."""
import sys
from PIL import Image
o,c,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); ims=[Image.open(x).convert('RGB') for x in sys.argv[4:]]; ims=[i.resize((w,i.height*w//i.width)) for i in ims]; h=max(i.height for i in ims)
S=Image.new('RGB',(w*c,h*-(-len(ims)//c))); [S.paste(i,((k%c)*w,(k//c)*h)) for k,i in enumerate(ims)]; S.save(o,quality=88); print(o,S.size)
