"""Make the tiling textures of the house from the CC0 downloads (ambientCG, 2K).
usage: python textures.py <folder with acg_* directories>      writes Art/House/Textures

Colour maps are normalised to a mean of .5 (linear) so that the material can tint them with the
vertex colour: albedo = vertex colour * texture * 2."""
import sys, json
from pathlib import Path
import numpy as np
from PIL import Image

src = Path(sys.argv[1]); out = Path(__file__).resolve().parents[2] / "Art" / "House" / "Textures"
out.mkdir(parents=True, exist_ok=True)
# name: source, pixels, how much of its own hue stays (0..1), contrast
SETS = {
    "Wood": ("Wood058", 2048, .75, 1.15), "Stone": ("Concrete048", 2048, .5, 1.1), "Rock": ("Travertine014", 1024, .7, 1.25),
    "Trav": ("Travertine009", 2048, .8, 1.1), "Marble": ("Marble012", 2048, .6, 1.0), "Plaster": ("Plaster001", 1024, .2, .45),
    "Fabric": ("Fabric061", 1024, .3, 1.1), "Plush": ("Carpet016", 1024, .2, 1.1), "Towel": ("Fabric084", 1024, .0, 1.0),
    "Leather": ("Leather037", 1024, .0, 1.0), "Mosaic": ("Tiles132A", 1024, .0, 1.0), "Tile": ("Tiles133A", 1024, .0, 1.0),
    "Concrete": ("Concrete034", 1024, .4, 1.0), "Granite": ("Granite002A", 1024, .5, 1.0), "Turf": ("Grass005", 1024, .9, 1.0),
}


def load(d, n, kind, px):
    f = d / ("%s_2K-JPG_%s.jpg" % (n, kind))
    return Image.open(f).convert("RGB" if kind in ("Color", "NormalDX") else "L").resize((px, px), Image.LANCZOS) if f.exists() else None


info = {}
for name, (n, px, hue, con) in SETS.items():
    d = src / ("acg_" + n)
    c = np.asarray(load(d, n, "Color", px), np.float32) / 255.
    c = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    mean = c.reshape(-1, 3).mean(0)
    lum = (c @ np.array([.2126, .7152, .0722], np.float32)); lm = float(lum.mean())
    own = c / np.maximum(1e-4, mean)                                   # its hue variation, without the average colour
    g = np.repeat((lum / lm)[..., None], 3, 2)
    v = g + (own - g) * hue
    v = np.clip(1. + (v - 1.) * con, 0., 2.) * .5
    v = np.where(v <= .0031308, v * 12.92, 1.055 * np.power(np.maximum(v, 1e-6), 1 / 2.4) - .055)
    Image.fromarray((np.clip(v, 0, 1) * 255 + .5).astype(np.uint8)).save(out / ("T_%s_C.jpg" % name), quality=93)
    load(d, n, "NormalDX", px).save(out / ("T_%s_N.jpg" % name), quality=95)
    r = load(d, n, "Roughness", px); a = load(d, n, "AmbientOcclusion", px) or Image.new("L", (px, px), 255)
    m = Image.new("L", (px, px), 0)
    Image.merge("RGB", (a, r, m)).save(out / ("T_%s_ORM.jpg" % name), quality=93)
    info[name] = dict(mean=[round(float(x), 3) for x in mean], rough=round(float(np.asarray(r).mean()) / 255, 3))
    print(name, info[name])
