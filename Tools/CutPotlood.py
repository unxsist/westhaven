"""The pencil cut loose from its flat magenta ground, in the way of CutStickers.py: python Tools/CutPotlood.py <drawing.png> -> Art/Pen/Textures/T_Pen_Potlood.png (256 x 256). Needs Pillow and numpy."""
import sys
from pathlib import Path
from PIL import Image
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from CutStickers import key

colour, a = key(Image.open(sys.argv[1]))
im = Image.fromarray(np.dstack([colour, a * 255]).round().astype(np.uint8), "RGBA")
im = im.crop(im.getchannel("A").point(lambda v: 255 * (v > 20)).getbbox())
# Premultiplied while it shrinks, so that no pink of the ground comes back into the edge.
p = np.asarray(im).astype(np.float32); p[..., :3] *= p[..., 3:] / 255
k = 244 / max(im.size); size = (round(im.width * k), round(im.height * k))
small = np.dstack([np.asarray(Image.fromarray(p[..., i]).resize(size, Image.Resampling.LANCZOS)) for i in range(4)]).clip(0, 255)
small[..., :3] = (small[..., :3] * 255 / np.maximum(small[..., 3:], 1)).clip(0, 255)
out = Image.new("RGBA", (256, 256), (255, 255, 255, 0)); done = Image.fromarray(small.round().astype(np.uint8), "RGBA")
out.paste(done, ((256 - size[0]) // 2, (256 - size[1]) // 2))
to = Path(__file__).resolve().parents[1] / "Art/Pen/Textures/T_Pen_Potlood.png"; to.parent.mkdir(parents=True, exist_ok=True); out.save(to); print("POTLOOD", to, size)
