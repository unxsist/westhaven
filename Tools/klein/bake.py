"""Bakes the map on mouse height:  python Tools/klein/bake.py [--keep] [--huis]
--huis: only the house, without anything of mine, to tmp/kaart_huis.inl (baan.py and spul.py look there where there is room).
house triangles (dump.py -> tmp/huis.npz, --keep: the ones that are there) + my own things (tmp/klein.npz, from spul.py) -> tmp/huis.bin -> tmp/bak -> Source/Eiland/IslandKleinKaart.inl"""
import subprocess, sys, json
from pathlib import Path
import numpy as np
ROOT = Path(__file__).resolve().parents[2]; TMP = ROOT / "tmp"
if "--huis" in sys.argv and (TMP / "klein.npz").exists():      # both of them: first the one the game reads
    subprocess.run([sys.executable, __file__, "--keep"], cwd=ROOT, check=True)
if "--keep" not in sys.argv:
    subprocess.run(["blender", "-b", "-P", str(ROOT / "Tools/klein/dump.py"), "--", str(TMP / "huis.npz")], check=True)
BOX = (-34., -34., 46., 46.)                # metres round the middle of his house: the rooms, the terraces, the garden
SOFT = {"Leaf", "Water", "Spray", "Stars"}  # what one walks through
SKIP = set()                                # whole meshes that do not stand there all the time
d = np.load(TMP / "huis.npz"); names = json.loads((TMP / "huis.json").read_text())["names"]
PLANT = ("leaves", "fern", "flower", "grass", "shrub", "ivy", "petal", "moss", "dandelion", "calathea", "periwinkle", "anthurium")      # nor do leaves stop him: half of the map was the crown of one tree
soft = lambda n: n.split("|")[1] in SOFT or n.split("|")[1].startswith("P_") and any(p in n.lower() for p in PLANT)
ok = np.array([not soft(n) and n.split("|")[0] not in SKIP for n in names])
# The water of the bath is a flat disc in the model: here it is water, he falls in. (The foam round it carries him.)
def disc(v, m): c = v.mean(1); return np.array([n.endswith("|Satin") for n in names])[m] & (np.hypot(c[:, 0] + 3.35, c[:, 1] - 10.95) < 1.2) & (np.abs(v[:, :, 2] - 5.575).max(1) < 1e-3)
v = d["v"][ok[d["m"]] & ~disc(d["v"], d["m"])]
mine = TMP / "klein.npz"; bare = "--huis" in sys.argv; out = "tmp/kaart_huis.inl" if bare else "Source/Eiland/IslandKleinKaart.inl"
if mine.exists() and not bare:
    v = np.concatenate([v, np.load(mine)["v"]])
lo, hi = v.min(1), v.max(1)
v = v[(hi[:, 0] > BOX[0]) & (lo[:, 0] < BOX[2]) & (hi[:, 1] > BOX[1]) & (lo[:, 1] < BOX[3])]
seeds = np.array([(20., 40., 30.), (-20., -30., 30.), (8., 14., 6.5), (0., 0., 1.6), (4., -14., 1.6)], np.float32)
with open(TMP / "huis.bin", "wb") as f:
    np.array([len(v), len(seeds), 0, 0], np.int32).tofile(f); np.array(BOX, np.float32).tofile(f); v.astype(np.float32).tofile(f); seeds.tofile(f)
print("triangles", len(v))
subprocess.run(["g++", "-O2", "-std=c++20", "-ISource/Eiland", "Tools/klein/bak.cpp", "-o", "tmp/bak"], cwd=ROOT, check=True)
subprocess.run(["tmp/bak", "tmp/huis.bin", "tmp/kaart.nieuw" + ("_huis" if bare else "")], cwd=ROOT, check=True); (TMP / ("kaart.nieuw" + ("_huis" if bare else ""))).replace(ROOT / out)      # all at once: somebody may be reading it
