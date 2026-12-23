"""The pictures of the work on the screen: cuts them out, puts a white edge round them and lays them on one sheet.
usage: signs.py    (after: blender -b --python build.py -- signs). Writes Art/Ready/Dashboard/T_WesthavenWork.png; the order of NAMES is the order in IslandWorkSigns.cpp."""
from pathlib import Path
from PIL import Image, ImageFilter, ImageChops, ImageEnhance
ROOT = Path(__file__).resolve().parents[2]
NAMES = "digger scoop heap tipper pool box crate pipes tower bell boxblue bin garbage plough field bale crane flat cart cow".split()
CELL, PAD = 256, 14
sheet = Image.new("RGBA", (CELL * 6, CELL * 4), (0, 0, 0, 0))
for i, name in enumerate(NAMES):
    im = Image.open(ROOT / "shots" / "signs" / f"{name}.png").convert("RGBA")
    a = im.getchannel("A").point(lambda v: 0 if v < 24 else v)
    im.putalpha(a)
    im = im.crop(a.getbbox())
    k = (CELL - 2 * PAD) / max(im.size)
    im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)
    rgb = ImageEnhance.Color(im.convert("RGB")).enhance(1.25)
    rgb = ImageEnhance.Contrast(rgb).enhance(1.08)
    im = Image.merge("RGBA", (*rgb.split(), im.getchannel("A")))
    card = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    at = ((CELL - im.width) // 2, (CELL - im.height) // 2)
    card.paste(im, at)
    solid = card.getchannel("A").point(lambda v: 255 if v > 90 else 0)
    edge = solid.filter(ImageFilter.MaxFilter(11)).filter(ImageFilter.GaussianBlur(1.6)).point(lambda v: min(255, max(0, (v - 70) * 3)))
    white = Image.new("RGBA", (CELL, CELL), (255, 255, 255, 0)); white.putalpha(edge)
    out = Image.alpha_composite(white, card)
    sheet.paste(out, (i % 6 * CELL, i // 6 * CELL))
out = ROOT / "Art" / "Ready" / "Dashboard"
out.mkdir(parents=True, exist_ok=True)
sheet.save(out / "T_WesthavenWork.png")
sheet.save(ROOT / "shots" / "signs.png")
print("SIGNS", len(NAMES))
