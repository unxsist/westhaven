"""Turn the clean tour photographs (card-00.png and up) into map-card thumbnails.
usage: TripCards.py <folder with card-NN.png>. Writes Art/Interface/TripNN.png, 480 x 244 with round corners.
Run Tools/BuildIcons.py afterwards to pack them into the play sheet.
"""
from pathlib import Path
from PIL import Image, ImageDraw
import sys

root=Path(__file__).resolve().parents[1]
W,H,K=480,244,4
mask=Image.new('L',(W*K,H*K),0)
ImageDraw.Draw(mask).rounded_rectangle((0,0,W*K-1,H*K-1),22*K,fill=255)
mask=mask.resize((W,H),Image.LANCZOS)
count=0
for source in sorted(Path(sys.argv[1]).glob('card-*.png')):
    number=int(source.stem.split('-')[1])
    photo=Image.open(source).convert('RGB')
    # The cards are wider than the screen: keep the middle band, a little above centre.
    high=round(photo.width*H/W)
    top=max(0,min(photo.height-high,round((photo.height-high)*.42)))
    card=photo.crop((0,top,photo.width,top+high)).resize((W,H),Image.LANCZOS).convert('RGBA')
    card.putalpha(mask)
    (root/'Art/Interface'/f'Trip{number}.png').unlink(missing_ok=True)      # zes has this file too, as a hard link
    card.save(root/'Art/Interface'/f'Trip{number}.png')
    count+=1
print(count,'cards')
