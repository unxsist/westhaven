"""Pictures for the town (Pillow, on a Linux PC): shop interiors without their painted frames, posters and murals on one
sheet each, and the ground textures. usage: python platen.py <folder with w01.png p01.png m01.png> <folder with downloads>
Writes Art/Stad/Tex."""
import sys
from pathlib import Path
from PIL import Image
src, down = Path(sys.argv[1]), Path(sys.argv[2])
out = Path(__file__).resolve().parents[2] / "Art" / "Stad" / "Tex"
out.mkdir(parents=True, exist_ok=True)
LAN = Image.LANCZOS
# left, top, right, bottom of what is inside the painted frame, in parts of the picture
CROP = {1: (.025, .03, .975, .885), 2: (.0, .02, 1, .90), 3: (.0, .02, 1, .945), 4: (.035, .035, .965, .925), 5: (.02, .03, .98, .925), 6: (0, .02, 1, .925),
        7: (0, .02, 1, .965), 8: (.012, .03, .988, .90), 9: (0, .02, 1, .965), 10: (.02, .03, .98, .93), 11: (.02, .02, .98, .93), 12: (0, .02, 1, .93),
        13: (.03, .05, .97, .925), 14: (0, .02, 1, .955), 15: (.025, .045, .975, .93), 16: (0, .02, 1, .955)}
for i in range(1, 17):
    im = Image.open(src / ("w%02d.png" % i)).convert("RGB")
    w, h = im.size
    a, b, c, d = CROP[i]
    im.crop((int(a * w), int(b * h), int(c * w), int(d * h))).resize((2048, 1024), LAN).save(out / ("T_StadRuit%02d_D.jpg" % i), quality=93)
sheet = Image.new("RGB", (4096, 4096))
for i in range(10):
    sheet.paste(Image.open(src / ("p%02d.png" % (i + 1))).convert("RGB").resize((2048, 819), LAN), ((i % 2) * 2048, (i // 2) * 819))
sheet.save(out / "T_StadBord_D.jpg", quality=92)
sheet = Image.new("RGB", (4096, 4096))
for i in range(6):
    sheet.paste(Image.open(src / ("m%02d.png" % (i + 1))).convert("RGB").resize((1365, 2048), LAN), ((i % 3) * 1365, (i // 3) * 2048))
sheet.save(out / "T_StadAffiche_D.jpg", quality=92)
names = {"asphalt_04": "Asfalt", "concrete_pavers_02": "Tegel", "herringbone_pavement": "Visgraat", "pavement_03": "Stoep3", "red_brick_pavers": "Klinker",
         "hexagonal_concrete_paving": "Zeshoek", "patterned_paving_02": "Patroon", "pavement_05": "Stoep5", "white_stucco": "Stuc"}
for a, b in names.items():
    for k in "DN":
        im = Image.open(down / ("%s_%s.jpg" % (a, k))).convert("RGB")
        if im.size != (2048, 2048):
            im = im.resize((2048, 2048), LAN)
        im.save(out / ("T_Stad%s_%s.jpg" % (b, k)), quality=94)
    print(b, [round(x) for x in Image.open(down / (a + "_D.jpg")).convert("RGB").resize((1, 1), Image.BOX).getpixel((0, 0))])
