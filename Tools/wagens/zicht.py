"""What he sees from his seat, without a picture: rays from his eye. blender -b --factory-startup --python Tools/wagens/zicht.py -- Id,Id (or alles)
Prints per ride how much of the way ahead is blocked (20 degrees to both sides, from 9 below to 7 above the horizon), and by what."""
import sys
from collections import Counter
from pathlib import Path
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
src = open(here / "build.py").read().rsplit("\nmain()", 1)[0]
__file__ = str(here / "build.py")
exec(compile(src, __file__, "exec"))
from mathutils.bvhtree import BVHTree
from mathutils import Vector
CLEAR = {"glass"}
rides = all_rides()
ids = list(rides) if sys.argv[-1] == "alles" else sys.argv[-1].split(",")
for id in ids:
    r = model(id, *rides[id])
    x, y, z, back, wheel, stands, side = r.places["seat"]
    eye = np.array([x + .06, y, z + (1.22 if stands else .72)])
    V, T, who, n0 = [], [], [], 0
    for n, p in r.parts.items():
        i = r.info[n]
        if i["move"] == "wheel" or i["move"] == "wagon" or i["clear"] or on_wagon(r, n) or i["move"] == "grow":
            continue
        for m, l in p.mats.items():
            if m in CLEAR:
                continue
            for c in l:
                V.append(c[0]); T.append(np.asarray(c[1]) + n0); n0 += len(c[0])
                col = np.asarray(c[3 if len(c) > 3 else 2]) if False else None
                who += [(n, m)] * len(c[1])
    V, T = np.concatenate(V), np.concatenate(T)
    tree = BVHTree.FromPolygons([tuple(map(float, v)) for v in V], [tuple(map(int, t)) for t in T])
    hit, spots, tot = Counter(), {}, 0
    rows = []
    for b in range(16, -31, -2):
        line = ""
        for a in range(-44, 45, 2):
            A, B = math.radians(a), math.radians(b)
            d = Vector((math.cos(B) * math.cos(A), math.cos(B) * math.sin(A), math.sin(B)))
            at, _, k, far = tree.ray_cast(Vector(tuple(map(float, eye))) + d * .10, d, 60.)
            inn = -20 <= a <= 20 and -9 <= b <= 7
            tot += inn
            if k is None:
                line += "."; continue
            line += "#"
            if inn:
                hit[who[k]] += 1; spots.setdefault(who[k], np.array(at))
        rows.append(line)
    share = 100. * sum(hit.values()) / tot
    print("ZICHT %-14s %5.1f%% blocked  %s" % (id, share, "  ".join("%s/%s %.0f%% at %s" % (*k, 100. * v / tot, np.round(spots[k], 2)) for k, v in hit.most_common(3))), flush=True)
    if share > 25 or "-v" in sys.argv:
        print("\n".join("   " + l for l in rows))
