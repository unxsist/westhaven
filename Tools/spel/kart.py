"""The paint of the go-kart: what was bright green in its picture becomes white with a mask in the alpha, so that every kart can have a colour of its own
(M_ModPaintMap of Tools/ImportMods.py: the alpha says what takes the colour). Reads the picture of the model, writes Art/Spel/T_SpelKartLak.png.
    python3 Tools/spel/kart.py <folder of the model Kart>"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

src = Path(sys.argv[1]); out = Path(__file__).resolve().parents[2] / "Art" / "Spel"
im = Image.open(src / "body_msh_albedo.png").convert("RGB"); a = np.asarray(im).astype(np.float32) / 255
r, g, b = a[..., 0], a[..., 1], a[..., 2]
# How green: as much as the green stands above the other two. The edges of the numbers and flames stay soft that way.
green = np.clip((g - np.maximum(r, b)) / .92, 0, 1)
# What was under the green: take the green out, and what is left over is the light on it.
rest = np.stack([r, np.minimum(g, np.maximum(r, b) + (1 - green) * np.maximum(0, g - np.maximum(r, b))), b], -1)
c = rest * (1 - green[..., None]) / np.maximum(1e-3, 1 - green[..., None]); c = np.where(green[..., None] > .98, 1., np.clip(rest + green[..., None], 0, 1))
rgba = np.concatenate([c, green[..., None]], -1)
pic = Image.fromarray((rgba * 255 + .5).astype(np.uint8), "RGBA")
# The oil company makes room for a star.
w, h = pic.size; box = [int(v * w / 1932) for v in (1690, 1690, 1800, 1790)]; d = ImageDraw.Draw(pic); d.rectangle(box, fill=(255, 255, 255, 255))
cx, cy, q = (box[0] + box[2]) / 2, (box[1] + box[3]) / 2, (box[3] - box[1]) * .46
star = [(cx + q * (1 if k % 2 == 0 else .45) * np.cos(-np.pi / 2 + k * np.pi / 5), cy + q * (1 if k % 2 == 0 else .45) * np.sin(-np.pi / 2 + k * np.pi / 5)) for k in range(10)]
d.polygon(star, fill=(255, 205, 40, 0))
pic.save(out / "T_SpelKartLak.png"); print(pic.size, "masked", round(float(green.mean()), 3))
