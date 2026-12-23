"""The outline of every ride of round six seen from above, for the collisions: what looks solid is solid, and nothing more than that.
    blender -b --factory-startup --disable-autoexec --python Tools/wagens/omtrek.py
Writes Source/Eiland/IslandWagensOutline.inl, in the shape of Tools/Outline.py: up to three convex shapes a ride (body, wings, tail) with the
heights between which they lie. What grows, hangs behind it or turns round above his head does not count."""
import re
import sys
from pathlib import Path
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
src = open(here / "build.py").read().rsplit("\nmain()", 1)[0]
__file__ = str(here / "build.py")
exec(compile(src, __file__, "exec"))
other = open(here.parent / "Outline.py").read()                  # the same sums as for the imported ones
exec(other[other.index("def hull("):other.index("\nrows = []")].replace("def hull(", "def around(").replace("return half(", "return half("))
kinds = dict(re.findall(r'\{"(\w+)","[^"]*","Wagen",K::(\w+)', (ROOT_ / "Source/Eiland/IslandWagens.inl").read_text()))
rows = []
for id, (fn, paint) in all_rides().items():
    r, kind = model(id, fn, paint), kinds[id]
    P = []
    for n, p in r.parts.items():
        i = r.info[n]
        if i["move"] in ("wagon", "grow", "wind", "bellows") or on_wagon(r, n) or (i["move"] == "spin" and kind == "Heli") or n.startswith(("Peddel", "Riem", "Oren")):          # an oar gives way, and so do the mirrors of the bus
            continue
        spots = [h for h in i["hubs"] if h] if i["move"] == "wheel" else [(0., 0., 0.)] + [tuple(m[:3]) for m in i["more"]]
        for l in p.mats.values():
            for c in l:
                v, t = np.asarray(c[0], float), np.asarray(c[1], int)
                e = np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])                 # long edges cross a height without a corner in it
                a, b = v[e[:, 0]], v[e[:, 1]]
                long = np.abs(a[:, 2] - b[:, 2]) > .12
                more = [a[long] + (b[long] - a[long]) * k for k in (.2, .4, .6, .8)]
                for h in spots:
                    q = np.concatenate([v] + more)
                    if i["move"] == "wheel" and h[1] < 0:
                        q = q * [1, -1, 1]
                    P.append(q + np.array(h, float))
    P = np.concatenate(P)
    lo, hi = P.min(0), P.max(0)
    parts = []

    def part(sel, wing=False):
        q = P[sel]
        if len(q) < 3:
            return
        ring, off = fewer(around([(float(a), float(b)) for a, b in q[:, :2]]))
        under = q[np.abs(q[:, 1]) > .25 * wide] if wing else q
        parts.append((-.4 if kind == "Boat" else max(0., float((under if len(under) else q)[:, 2].min())), float(q[:, 2].max()), ring, off))
    long, wide = hi[0] - lo[0], hi[1] - lo[1]
    y = np.abs(P[:, 1])
    if kind == "Plane" and wide > .6 * long and wide > 5.:
        body, rear = .085 * wide, lo[0] + .24 * long
        part(y <= body); part((y > body) & (P[:, 0] > rear), True); part((y > body) & (P[:, 0] <= rear))
    elif kind == "Boat":
        part((P[:, 2] > -.3) & (P[:, 2] < 1.7))
    else:
        low = .2 if hi[2] > .5 else 0.
        part((P[:, 2] > low) & (P[:, 2] < 2.3))
        if kind == "Heli" and hi[2] > 3.2:                       # the airship: its balloon passes over a hedge, and not through a house
            part(P[:, 2] >= 2.3)
    print("OMTREK %-14s %-5s %5.2f x %5.2f  " % (id, kind, long, wide) + "  ".join("[%d: %.2f..%.2f  x %.2f..%.2f  y %.2f..%.2f]" % (len(g), a, b, min(p[0] for p in g), max(p[0] for p in g), min(p[1] for p in g), max(p[1] for p in g)) for a, b, g, _ in parts), flush=True)
    rows.append('    {"%s",{%s}},' % (id, ",".join("{%.2f,%.2f,{%s}}" % (a, b, ",".join("{%.3f,%.3f}" % p for p in g)) for a, b, g, _ in parts)))
(ROOT_ / "Source" / "Eiland" / "IslandWagensOutline.inl").write_text("// Written by Tools/wagens/omtrek.py out of the models of round six: the outline of each ride seen from above. Do not edit.\n" + "\n".join(rows) + "\n")
print("GESCHREVEN", len(rows))
