"""How each ride stands in the picture of the camera behind him, without the game: rays from the lens (obj/beeld.txt, made by Tests/Beeld.cpp).
blender -b --factory-startup --python Tools/wagens/beeld.py -- obj/beeld.txt Id,Id|alles
Per ride and moment: the share of the picture it fills, how much of the way ahead (the ground from 12 to 60 m, 5 m wide) it hides, and its height in the picture."""
import sys
from pathlib import Path
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
src = open(here / "build.py").read().rsplit("\nmain()", 1)[0]
__file__ = str(here / "build.py")
exec(compile(src, __file__, "exec"))
from mathutils.bvhtree import BVHTree
from mathutils import Vector
rides = all_rides()
told = {}
for line in ([] if "--zoek" in sys.argv else open(sys.argv[-2])):
    w = line.split()
    if w and w[0] == "BEELD":
        told.setdefault(w[1], []).append((w[2], *map(float, w[3:])))
ids = list(rides) if sys.argv[-1] == "alles" else sys.argv[-1].split(",")
if "--zoek" in sys.argv:
    # The nearest place behind each ride from where he sees the way over it (or under its sail): how far, how high, and how high above the ride's floor it looks.
    for id in ids:
        r = model(id, *rides[id])
        V, T, n0 = [], [], 0
        for n, p in r.parts.items():
            i = r.info[n]
            if i["move"] in ("wagon", "grow") or i["clear"] or on_wagon(r, n):
                continue
            for m, l in p.mats.items():
                if m == "glass":
                    continue
                for c in l:
                    V.append(c[0]); T.append(np.asarray(c[1]) + n0); n0 += len(c[0])
        V, T = np.concatenate(V), np.concatenate(T)
        tree = BVHTree.FromPolygons([tuple(map(float, v)) for v in V], [tuple(map(int, t)) for t in T])
        rear = float(np.percentile(V[:, 0], 1))
        got = []
        for D in np.arange(5.2, 24, .4):
            if D + rear < 2.6:
                continue
            for h in np.arange(1.6, 9.2, .2):
                low = math.degrees(math.atan2(h, D + rear))                     # its tail stands this far below the horizon; the picture is 35 degrees high
                pitch = min(12.6, max(8., low + 1.5 - 17.5))                  # the horizon stays at 85% of the height or lower
                if low > pitch + 17.5:
                    continue
                eye = Vector((-D, 0, h)); lost = 0
                for x in np.linspace(12, 60, 13):
                    for y in np.linspace(-2.5, 2.5, 5):
                        for z in (0., 1.2):
                            d = Vector((x, y, z)) - eye
                            lost += tree.ray_cast(eye, d.normalized(), d.length)[2] is not None
                got.append((lost / 130, D, h, pitch))
        for most in (.05, .12, .25):
            fine = sorted((D + .35 * h, D, h, pitch, share) for share, D, h, pitch in got if share <= most)
            if fine:
                _, D, h, pitch, share = fine[0]
                print("LENS %-14s hides at most %2.0f%%: %4.1f behind, %3.1f up, looks at %.2f (%.1f degrees down), hides %.0f%%" % (id, most * 100, D, h, h - D * math.tan(math.radians(pitch)), pitch, share * 100), flush=True)
    sys.exit()
for id in ids:
    r = model(id, *rides[id])
    V, T, n0 = [], [], 0
    for n, p in r.parts.items():
        i = r.info[n]
        if i["move"] in ("wagon", "grow") or on_wagon(r, n):
            continue
        for m, l in p.mats.items():
            for c in l:
                V.append(c[0]); T.append(np.asarray(c[1]) + n0); n0 += len(c[0])
    V, T = np.concatenate(V), np.concatenate(T)
    for when, ex, ey, ez, yaw, pitch, fov, rp, rb, speed in told.get(id, []):
        # The ride stands tilted, the lens is told in its place but level: turn the ride.
        c, s = math.cos(rp), math.sin(rp)
        W = np.column_stack([V[:, 0] * c - V[:, 2] * s, V[:, 1], V[:, 0] * s + V[:, 2] * c])
        tree = BVHTree.FromPolygons([tuple(map(float, v)) for v in W], [tuple(map(int, t)) for t in T])
        eye = Vector((ex, ey, ez))
        f = Vector((math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch)))
        right = Vector((-math.sin(yaw), math.cos(yaw), 0))
        up = Vector((-math.sin(pitch) * math.cos(yaw), -math.sin(pitch) * math.sin(yaw), math.cos(pitch)))
        half = math.tan(math.radians(fov) / 2)
        rows, on = [], 0
        for j in range(24):
            v = (1 - (j + .5) / 12) * half * 1440 / 3440
            line = ""
            for i in range(96):
                u = ((i + .5) / 48 - 1) * half
                h = tree.ray_cast(eye, (f + right * u + up * v).normalized(), 200.)[2] is not None
                on += h; line += "#" if h else "."
            rows.append(line)
        lost = tot = 0
        for x in np.linspace(12, 60, 13):
            for y in np.linspace(-2.5, 2.5, 5):
                d = Vector((x, y, 0.)) - eye
                tot += 1; lost += tree.ray_cast(eye, d.normalized(), d.length)[2] is not None
        full = [k for k, l in enumerate(rows) if "#" in l]
        wide = [l.count("#") for l in rows]
        print("BEELD %-14s %-4s fills %4.1f%%, hides %3.0f%% of the way, from %2.0f%% to %3.0f%% of the height, widest %2.0f%%, lens %.1f m behind %.1f up, fov %.0f, %.0f km/h" % (
            id, when, 100 * on / 2304, 100 * lost / tot, 100 * (full[0] if full else 0) / 24, 100 * ((full[-1] + 1) if full else 0) / 24, 100 * max(wide) / 96, -ex, ez, fov, speed * 3.6), flush=True)
        if "-v" in sys.argv:
            print("\n".join("   " + l for l in rows))
