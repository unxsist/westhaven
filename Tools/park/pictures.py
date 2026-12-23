"""The painted panels and posters of the fair on one sheet of 4096 x 2048: Art/Park/T_ParkPictures.jpg.
usage: python3 Tools/park/pictures.py <folder with m01..m06.png and p01..p10.png>   (needs Pillow; before build.py and ImportPark.py)
Above eight upright panels of 512 x 1024 for the drum of the carousel, below three posters of 1365 x 910."""
import sys
from pathlib import Path
from PIL import Image
src, out = Path(sys.argv[1]), Path(__file__).resolve().parents[2] / "Art" / "Park" / "T_ParkPictures.jpg"
W = Image.new("RGB", (4096, 2048), (255, 241, 210))


def fit(name, w, h, mid=.5, low=1.):
    im = Image.open(src / (name + ".png")).convert("RGB")
    im = im.crop((0, 0, im.width, int(im.height * low)))
    k = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    x = int(min(max(0, im.width * mid - w / 2), im.width - w)); y = (im.height - h) // 2
    return im.crop((x, y, x + w, y + h))


for i, (name, mid) in enumerate((("m01", .52), ("m03", .5), ("p04", .46), ("m05", .5), ("m02", .5), ("p05", .62), ("m06", .55), ("m04", .5))):
    W.paste(fit(name, 512, 1024, mid, .8 if name[0] == "p" else 1.), (i * 512, 0))
for i, name in enumerate(("p02", "p07", "p01")):
    W.paste(fit(name, 1365, 910), (i * 1365, 1024))
W.save(out, quality=91)
print(out, W.size)
