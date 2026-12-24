"""The outline of every imported ride, seen from above, for the collisions (Source/Eiland/IslandOutline.inl).
    blender -b --factory-startup --python Tools/Outline.py -- <folder Art/Mods> <out.inl>
Reads the simple version of each model (SM_*_Low.fbx) and the places of its wheels, and writes up to three convex shapes per ride with
the heights between which they lie: the body, and of an aircraft also the wings and the tail. Metres, in the size the game shows it in,
from the point on the ground that is its place. Run it again when a ride is added; a ride that is not in the table counts as a box."""
import bpy, json, math, sys
from pathlib import Path

mods, out = Path(sys.argv[-2]), Path(sys.argv[-1])
sizes = json.loads(next(f for f in (mods / "ModScales.json", Path(__file__).resolve().parent / "ModScales.json") if f.exists()).read_text())


def hull(points):
    points = sorted(set((round(x, 4), round(y, 4)) for x, y in points))
    if len(points) < 3:
        return points
    def half(ps):
        chain = []
        for p in ps:
            while len(chain) > 1 and (chain[-1][0] - chain[-2][0]) * (p[1] - chain[-2][1]) - (chain[-1][1] - chain[-2][1]) * (p[0] - chain[-2][0]) <= 0:
                chain.pop()
            chain.append(p)
        return chain[:-1]
    return half(points) + half(points[::-1])


def fewer(ring, most=16):
    """Leaves out the corner that matters least until few are left: whatever is lost lies within a few centimetres."""
    ring = list(ring)
    worst = 0.
    while len(ring) > 4:
        best = None
        for i in range(len(ring)):
            a, b, c = ring[i - 1], ring[i], ring[(i + 1) % len(ring)]
            long = math.hypot(c[0] - a[0], c[1] - a[1]) or 1e-9
            off = abs((c[0] - a[0]) * (b[1] - a[1]) - (c[1] - a[1]) * (b[0] - a[0])) / long
            if best is None or off < best[0]:
                best = (off, i)
        if len(ring) <= most and best[0] > .012:
            break
        worst = max(worst, best[0])
        ring.pop(best[1])
    return ring, worst


rows = []
for folder in sorted(p for p in mods.iterdir() if (p / "manifest.json").exists()):
    info = json.loads((folder / "manifest.json").read_text())
    name = info["id"]
    low = folder / info["files"].get("low", "?")
    if not low.exists():
        print("NO LOW", name); continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(low))
    points = []
    for o in bpy.context.scene.objects:
        if o.type != "MESH":
            continue
        at = [o.matrix_world @ v.co for v in o.data.vertices]
        points += [tuple(p) for p in at]
        for e in o.data.edges:                       # long edges cross a height without a corner in it
            a, b = at[e.vertices[0]], at[e.vertices[1]]
            n = int(abs(b.z - a.z) / .12)
            points += [tuple(a.lerp(b, k / (n + 1))) for k in range(1, min(n, 60) + 1)]
    if not points:
        print("EMPTY", name); continue
    lo, hi = info["bounds_min"], info["bounds_max"]
    have = [min(p[i] for p in points) for i in range(3)], [max(p[i] for p in points) for i in range(3)]
    grow = (hi[0] - lo[0]) / max(1e-9, have[1][0] - have[0][0])
    if abs(grow - round(grow, 0)) > .06 and abs(grow - 1) > .06:
        print("ODD SIZE", name, grow)
    unit = 1. if .8 < grow < 1.25 else grow
    size = sizes.get(name, 1.) * unit
    points = [(x * size, y * size, z * size) for x, y, z in points]
    kind = info["class"]
    long, wide = (hi[0] - lo[0]) * sizes.get(name, 1.), (hi[1] - lo[1]) * sizes.get(name, 1.)
    tall = max(p[2] for p in points)
    x0, x1 = min(p[0] for p in points), max(p[0] for p in points)
    sort = "boat" if "waterline" in info.get("frame", {}).get("origin", "") else "air" if not info["wheels"] else "car"
    parts = []
    def part(chosen, wing=False):
        if len(chosen) < 3:
            return
        ring, off = fewer(hull([(p[0], p[1]) for p in chosen]))
        # A wing is as low as its outer half: engines and wheels hang under the inner one.
        under = [p for p in chosen if abs(p[1]) > .25 * wide] if wing else chosen
        parts.append((max(0., min(p[2] for p in under or chosen)) if sort != "boat" else -.4, max(p[2] for p in chosen), ring, off))
    winged = sort == "air" and wide > .6 * long and wide > 6. and name != "Luchtballon"
    if winged:
        body = .085 * wide if long > 12. else .11 * wide
        rear = x0 + .24 * long
        part([p for p in points if abs(p[1]) <= body])
        part([p for p in points if abs(p[1]) > body and p[0] > rear], True)
        part([p for p in points if abs(p[1]) > body and p[0] <= rear])
    elif name == "Luchtballon":
        part([p for p in points if p[2] < 2.2 * size])
    elif sort == "boat":
        part([p for p in points if -.3 < p[2] < 1.7])
    else:
        near = [p for p in points if .2 < p[2] < 2.3]
        for w in info["wheels"]:
            r = w[2] * sizes.get(name, 1.)
            for sx in (-r, r):
                for sy in (-.1, .1):
                    near.append((w[0] * sizes.get(name, 1.) + sx, w[1] * sizes.get(name, 1.) + sy, r))
        part(near)
    print("%-14s %-4s %5.2f x %5.2f  grow %.3f  %s" % (name, sort, long, wide, grow, "  ".join("[%d: %.2f..%.2f x %.2f..%.2f y %.2f..%.2f lost %.3f]" % (len(r), a, b, min(p[0] for p in r), max(p[0] for p in r), min(p[1] for p in r), max(p[1] for p in r), off) for a, b, r, off in parts)))
    rows.append('    {"%s",{%s}},' % (name, ",".join("{%.2f,%.2f,{%s}}" % (a, b, ",".join("{%.3f,%.3f}" % p for p in r)) for a, b, r, off in parts)))
out.write_text("// Generated by Tools/Outline.py from Art/Mods: the outline of each ride seen from above. Do not edit.\n" + "\n".join(rows) + "\n")
print("WROTE", len(rows))
