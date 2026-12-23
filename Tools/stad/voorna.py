"""Before and after beside each other: voorna.py <before> <after> <out> [pairs on a sheet]"""
import sys, pathlib
from PIL import Image, ImageDraw, ImageFont
a, b, out = map(pathlib.Path, sys.argv[1:4]); per = int(sys.argv[4]) if len(sys.argv) > 4 else 4
out.mkdir(parents=True, exist_ok=True)
names = [p.name for p in sorted(a.glob("*.jpg")) if not p.name.startswith("sheet") and (b / p.name).exists()]
W, H = 960, 540
font = ImageFont.load_default(28)
for n in range(0, len(names), per):
    part = names[n:n + per]
    sheet = Image.new("RGB", (2 * W + 8, len(part) * (H + 8)))
    d = ImageDraw.Draw(sheet)
    for i, name in enumerate(part):
        for k, folder in enumerate((a, b)):
            x, y = k * (W + 8), i * (H + 8)
            sheet.paste(Image.open(folder / name).convert("RGB").resize((W, H), Image.LANCZOS), (x, y))
            text = "%s %s" % (name[:-4], "NA" if k else "VOOR")
            box = d.textbbox((x + 10, y + 8), text, font=font)
            d.rectangle((box[0] - 6, box[1] - 4, box[2] + 6, box[3] + 4), fill=(0, 0, 0)); d.text((x + 10, y + 8), text, font=font, fill=(255, 225, 60))
    sheet.save(out / ("voorna%d.jpg" % (n // per + 1)), quality=86)
print(len(names), "pairs")
