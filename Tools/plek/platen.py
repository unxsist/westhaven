"""The photographed surfaces of the great buildings (CC0, Poly Haven): resized and named for Tools/PlekArt.py. usage: python -I platen.py <folder with downloads>/tex
Writes Art/Plek/Tex/T_Plek<Name>_{D,N,M}.jpg (M: occlusion, roughness, metal)."""
import sys
from pathlib import Path
from PIL import Image
down = Path(sys.argv[1])
out = Path(__file__).resolve().parents[2] / "Art" / "Plek" / "Tex"
out.mkdir(parents=True, exist_ok=True)
NAMES = {"medieval_blocks_05": "Steen", "medieval_blocks_03": "Blok", "cobblestone_floor_08": "Kei", "roof_slates_03": "Lei", "medieval_wood": "Hout",
         "rusty_painted_metal": "Roest", "corrugated_iron_02": "Golf", "stone_wall_04": "Muur"}
for a, b in NAMES.items():
    for k in "DNM":
        im = Image.open(down / a / ("%s.jpg" % k)).convert("RGB")
        if im.size != (2048, 2048):
            im = im.resize((2048, 2048), Image.LANCZOS)
        im.save(out / ("T_Plek%s_%s.jpg" % (b, k)), quality=93)
    print(b, [round(x) for x in Image.open(down / a / "D.jpg").convert("RGB").resize((1, 1), Image.BOX).getpixel((0, 0))])
