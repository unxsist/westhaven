"""Textures and slot table of the CC0 props. usage: python proptex.py <folder with ph_*>   (needs props_raw.json)"""
import json, sys, re, glob
from pathlib import Path
import numpy as np
from PIL import Image

DL = Path(sys.argv[1]); ART = Path(__file__).resolve().parents[2] / "Art" / "House"; TEX = ART / "Textures"
raw = json.loads((ART / "props_raw.json").read_text())
SMALL = {"bananas", "lemon", "croissant", "food_apple_01", "gamepad", "alarm_clock_01", "wooden_bowl_02", "ceramic_vase_01", "ceramic_vase_02", "ceramic_vase_04", "carved_wooden_elephant", "Drill_01", "Ukulele_01", "horse_statue_01",
         "binoculars", "Camera_01", "tea_set_01", "wicker_basket_01", "rubber_duck_toy", "side_table_01", "wall_clock", "rubber_boots", "old_tyre", "flower_gazania", "modern_ceiling_lamp_01"}
BIG = {"chess_set": 512}
GLASSY = re.compile(r"glass|lens$", re.I)
table, done = {}, {}
for d in sorted(DL.glob("ph_*")):
    n = d.name[3:]; f = d / (n + ".gltf")
    if not f.exists():
        continue
    g = json.loads(f.read_text()); px = 512 if n in SMALL else BIG.get(n, 1024)
    uri = lambda t: d / g["images"][g["textures"][t["index"]]["source"]]["uri"]
    alphas = [Path(p) for p in glob.glob(str(d / "textures" / "*")) if re.search(r"alpha|opacity", p)]
    for m in g["materials"]:
        name = m["name"]; slot = "P_" + re.sub(r"[^A-Za-z0-9]", "_", name if not name.startswith("Material") else n)
        done[(n, name)] = slot
        pb = m.get("pbrMetallicRoughness", {})
        if GLASSY.search(name) and "ceiling" not in name:
            done[(n, name)] = "Clear"; continue
        if "baseColorTexture" not in pb:
            c = pb.get("baseColorFactor", [.8, .8, .8, 1]); Image.new("RGB", (8, 8), tuple(int(255 * v ** (1 / 2.2)) for v in c[:3])).save(TEX / ("T_%s_C.jpg" % slot)); e = dict(kind="prop", c="T_%s_C" % slot, rough=.5); table[slot] = e; continue
        C = Image.open(uri(pb["baseColorTexture"])).convert("RGB").resize((px, px), Image.LANCZOS); e = dict(kind="prop", c="T_%s_C" % slot)
        al = [a for a in alphas if a.name.startswith(name) or a.name.startswith(name.rsplit("_", 1)[0] + "_" + name.rsplit("_", 1)[-1])] if len(alphas) != 1 or "leaves" in alphas[0].name or "sails" in alphas[0].name or "speakers" in alphas[0].name else alphas
        if al and "boombox" not in name and "clock" not in name and "binoc" not in name:
            A = Image.open(al[0]).convert("L").resize((px, px), Image.LANCZOS); C.putalpha(A); C.save(TEX / ("T_%s_C.png" % slot)); e["alpha"] = True
        else:
            C.save(TEX / ("T_%s_C.jpg" % slot), quality=91)
        if "normalTexture" in m:
            N = np.asarray(Image.open(uri(m["normalTexture"])).convert("RGB").resize((px, px), Image.LANCZOS)).copy(); N[..., 1] = 255 - N[..., 1]       # OpenGL to DirectX
            Image.fromarray(N).save(TEX / ("T_%s_N.jpg" % slot), quality=93); e["n"] = "T_%s_N" % slot
        if "metallicRoughnessTexture" in pb:
            u = uri(pb["metallicRoughnessTexture"]); R = Image.open(u).resize((px, px), Image.LANCZOS)
            if "_arm_" not in u.name:
                r = R.convert("L"); R = Image.merge("RGB", (Image.new("L", r.size, 255), r, Image.new("L", r.size, 0)))
            R = R.convert("RGB")
            if not pb.get("metallicFactor", 1.):
                a, b, c = R.split(); R = Image.merge("RGB", (a, b, Image.new("L", R.size, 0)))
            R.save(TEX / ("T_%s_ORM.jpg" % slot), quality=90); e["orm"] = "T_%s_ORM" % slot
        table[slot] = e
props = {}
for p, v in raw.items():
    if p.startswith("toy_"):
        props[p] = dict(slots=v["mats"], size=v["size"])
        continue
    own = max((n for n, _ in done if p.startswith(n)), key=len)
    props[p] = dict(slots=[done[(own, re.sub(r"\.\d+$", "", m))] if (own, re.sub(r"\.\d+$", "", m)) in done else done.get((own, m), "Plain") for m in v["mats"]], size=v["size"])
(ART / "props.json").write_text(json.dumps(dict(materials=table, props=props), indent=1, sort_keys=True), encoding="ascii")
print(len(table), "materials,", len(props), "props"); print([s for s, e in table.items() if e.get("alpha")])
