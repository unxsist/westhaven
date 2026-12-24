"""The ground of the villages out of plan.json: trodden snow, cobbles or a dusty street, with a shovelled bank of snow (or a ragged verge) along its edge.
Runs with tmp/venv (numpy, scipy, shapely): tmp/venv/bin/python Tools/dorp/grond.py [picture]. Writes Art/Dorp/ruw/<place>.npz, which land.py makes a model of.
Coordinates: metres from the middle of the place, y to the south as in the world; land.py turns them into the axes of the models."""
import json, sys
from pathlib import Path
import numpy as np
from scipy.spatial import Delaunay
from scipy.interpolate import RegularGridInterpolator
import shapely
from shapely.geometry import LineString, Polygon, Point, box
from shapely.ops import unary_union
from shapely import affinity
HIER = Path(__file__).resolve().parents[2]
MIDDEN = {"winter": (-1000., -2034., 190., "winter1"), "goud": (2380., -2080., 58., "goud1"), "boer": (-1750., -480., 3., "boer"), "race": (4250., -1430., 3., "baan"), "kart": (-2450., -120., 3., "kart"), "top": (-1190., -2760., 650., "topplein"), "zon": (2350., 2250., 3., "zon")}
AARD = {                                                   # profile of the edge: metres out, height, and how much both vary
    "winter": dict(dik=.035, rand=((0., .0), (.16, .13), (.40, .30), (.75, .38), (1.15, .30), (1.65, .12), (2.2, -.10)), wissel=.45, glad=1.6),
    "top": dict(dik=.035, rand=((0., .0), (.16, .10), (.40, .24), (.75, .30), (1.15, .24), (1.65, .10), (2.2, -.10)), wissel=.45, glad=1.4),
    "goud": dict(dik=.055, rand=((0., .0), (.3, .05), (.8, .07), (1.5, .03), (2.4, -.08)), wissel=.6, glad=1.6),
    "boer": dict(dik=.03, rand=((0., .0), (.10, .05), (.24, .05), (.55, .02), (1.1, -.08)), wissel=.35, glad=1.8),
    "race": dict(dik=.06, rand=((0., .0), (.03, .09), (.24, .09), (.27, .02), (.7, -.08)), wissel=.0, glad=.6),
    "zon": dict(dik=.035, rand=((0., .0), (.22, .03), (.6, .01), (1.2, -.08)), wissel=.3, glad=1.2),
    "kart": dict(dik=.06, rand=((0., .0), (.03, .09), (.24, .09), (.27, .02), (.7, -.08)), wissel=.0, glad=.6),
}


def lees(f):
    b = open(HIER / "tmp" / (f + ".bin"), "rb").read()
    nx, ny = np.frombuffer(b, np.int32, 2)
    x0, y0, s = np.frombuffer(b, np.float64, 3, 8)
    z = np.frombuffer(b, np.float32, nx * ny, 32).reshape(ny, nx)
    return RegularGridInterpolator((y0 + np.arange(ny) * s, x0 + np.arange(nx) * s), z, bounds_error=False, fill_value=None)


def ruis(x, y, seed=0):
    """Smooth noise, about -1..1, waves of 3 to 12 metres."""
    r = np.random.default_rng(seed)
    v = np.zeros_like(x)
    for k in range(7):
        a, l, f = r.uniform(0, 6.28), r.uniform(2.6, 12.), r.uniform(0, 6.28)
        v += np.sin((x * np.cos(a) + y * np.sin(a)) * 6.2832 / l + f + 1.3 * np.sin((y * np.cos(a) - x * np.sin(a)) * 6.2832 / (l * 1.7)))
    return v / 3.2


def huisvak(h, vorm):
    """The outline of a house on the ground, in the coordinates of the place, from its boxes."""
    n, x, y, yaw = h[0], h[1], h[2], np.radians(h[3])
    f = HIER / "Art/Dorp/vorm" / (n + ".json")
    if not f.exists():
        return None
    l = []
    for b in json.loads(f.read_text())["dozen"]:
        if b[4] > 1.2:
            continue
        c = np.array([[b[0], b[2]], [b[1], b[2]], [b[1], b[3]], [b[0], b[3]]])
        l.append(Polygon(np.column_stack([x + c[:, 0] * np.sin(yaw) + c[:, 1] * np.cos(yaw), y - c[:, 0] * np.cos(yaw) + c[:, 1] * np.sin(yaw)])))
    return unary_union(l) if l else None


def omtrek(naam, p):
    """The paved ground of a place without its verge: every path and every square in one, with round corners."""
    delen = [LineString(q).buffer(w / 2, 24) for w, q in p["paden"]]
    delen += [affinity.scale(Point(q[0], q[1]).buffer(1., 48), q[2], q[3]) for q in p["pleinen"]]
    delen += [Polygon(q) for q in p.get("vlakken", ())]
    if not delen:
        return None
    r = AARD[naam]["glad"]
    vlak = unary_union(delen).buffer(r, 16).buffer(-2 * r, 16).buffer(r, 16)
    vlak = unary_union([vlak, unary_union(delen)]).buffer(.7, 16).buffer(-.7, 16)
    return vlak


def plek(naam, p):
    mx, my, mz, kaart = MIDDEN[naam]
    A, hoog = AARD[naam], lees(kaart)
    H = lambda x, y: hoog(np.column_stack([np.asarray(y) + my, np.asarray(x) + mx])) - mz
    vlak = omtrek(naam, p)
    if vlak is None:
        return
    huizen = [h for h in (huisvak(h, naam) for h in p["huizen"]) if h is not None]
    huizen += [box(x - a, y - b, x + a, y + b) for x, y, a, b in p.get("vast", ())]
    huizen = unary_union(huizen) if huizen else Point(1e6, 1e6).buffer(1)
    P, T, C, Zn = [], [], [], 0
    prat = shapely.prepared.prep(vlak)
    steen = unary_union([affinity.scale(Point(q[0], q[1]).buffer(1., 48), q[2] - 1.6, q[3] - 1.6) for q in p["pleinen"] if q[2] > 8] + [LineString(q).buffer(w * .30, 12) for w, q in p["paden"] if w > 4] + [Polygon(q).buffer(-2.2) for q in p.get("vlakken", ())]) if p["pleinen"] or p.get("vlakken") else Point(1e6, 0).buffer(1)

    def kleur(x, y, d):
        """How the ground looks at a place that is d metres inside the edge: rgb and, in the fourth, how much the stones show."""
        n, n2 = ruis(x, y, 3), ruis(x * 2.3, y * 2.3, 5)
        s = np.clip(-shapely.distance(shapely.points(x, y), steen) * .7 + .75 + .45 * n + .2 * n2, 0, 1) * np.clip(d / 1.2, 0, 1)
        t = .97 + .03 * n2 - .07 * np.clip(d / .8, 0, 1)
        if naam == "goud":                                  # a dusty street: only here and there the hard clay comes through
            s = s * np.clip(.30 + .55 * ruis(x * .7, y * .7, 12), .10, .62)
        return np.column_stack([t, t * 1.0, np.minimum(1., t * 1.015), s])

    for g in (vlak.geoms if hasattr(vlak, "geoms") else [vlak]):
        if g.area < 3:
            continue
        ringen = []
        for nr, ring in enumerate([g.exterior, *g.interiors]):
            n = max(12, int(ring.length / .62))
            q = np.array([ring.interpolate(k / n, normalized=True).coords[0] for k in range(n)])
            if Polygon(q).exterior.is_ccw != (nr == 0):      # inside always on the left hand
                q = q[::-1]
            ringen.append(q)
        rand = np.concatenate(ringen)
        x0, y0, x1, y1 = g.bounds
        X, Y = np.meshgrid(np.arange(x0, x1, 1.15), np.arange(y0, y1, 1.0))
        X[1::2] += .57
        rng = np.random.default_rng(7)
        bin_ = np.column_stack([X.ravel(), Y.ravel()]) + rng.uniform(-.16, .16, (X.size, 2))
        pt = shapely.points(bin_)
        bin_ = bin_[shapely.contains(g, pt) & (shapely.distance(pt, g.boundary) > .55)]
        Q = np.concatenate([rand, bin_])
        tri = Delaunay(Q).simplices
        m = Q[tri].mean(1)
        tri = tri[shapely.contains(g, shapely.points(m))]
        a, b, c = Q[tri[:, 0]], Q[tri[:, 1]], Q[tri[:, 2]]
        k = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
        tri = tri[np.abs(k) > 1e-4]
        k = k[np.abs(k) > 1e-4]
        tri[k > 0] = tri[k > 0][:, [0, 2, 1]]                   # y runs south: seen from above the order turns round
        d = shapely.distance(shapely.points(Q), g.boundary)
        z = H(Q[:, 0], Q[:, 1]) + A["dik"] + np.clip(d / 1.5, 0, 1) * .022 * ruis(Q[:, 0], Q[:, 1], 9)
        P.append(np.column_stack([Q, z])); T.append(tri + Zn); C.append(kleur(Q[:, 0], Q[:, 1], d)); Zn += len(Q)
        # the edge: along every outline a strip of seven points
        for q in ringen:
            n = len(q)
            t = np.roll(q, -1, 0) - np.roll(q, 1, 0)
            t /= np.linalg.norm(t, axis=1)[:, None]
            uit = np.column_stack([t[:, 1], -t[:, 0]])
            for _ in range(3):
                uit = uit + .5 * (np.roll(uit, 1, 0) + np.roll(uit, -1, 0))
                uit /= np.linalg.norm(uit, axis=1)[:, None]
            v = 1 + A["wissel"] * ruis(q[:, 0], q[:, 1], 21)
            bij = shapely.distance(shapely.points(q + uit * .9), huizen)
            v = np.clip(v, .3, 1.6) * np.clip((bij - .35) / 1.3, 0, 1)
            # where another path or square lies close behind it, there is no room for a bank
            vrij = np.array([min((w for w in (.5, 1., 1.5, 2., 2.6) if vlak.contains(Point(*(q[i] + uit[i] * w)))), default=3.2) for i in range(n)])
            for _ in range(4):
                vrij = np.minimum(vrij, .5 * (np.roll(vrij, 1) + np.roll(vrij, -1)) + .12)
            smal = np.clip(vrij / 2 / 2.2, .2, 1.)
            rij = []
            for u, h in A["rand"]:
                w = q + uit * (u * smal * (.75 + .25 * np.clip(v, 0, 1.4)))[:, None]
                zz = H(w[:, 0], w[:, 1]) + (A["dik"] if h == 0 else 0) + (h * v * np.sqrt(smal) * (1 + .22 * ruis(w[:, 0] * 3.1, w[:, 1] * 3.1, 33)) if h > 0 else h)
                rij.append(np.column_stack([w, zz]))
            for j, w in enumerate(rij):
                P.append(w)
                cc = np.column_stack([np.ones((n, 3)), np.zeros(n)])
                if j == 0:
                    cc[:, :3] = .97
                C.append(cc)
                if j:
                    i = np.arange(n)
                    a0, a1, b0, b1 = Zn + (j - 1) * n + i, Zn + (j - 1) * n + (i + 1) % n, Zn + j * n + i, Zn + j * n + (i + 1) % n
                    T.append(np.concatenate([np.column_stack([a0, b0, a1]), np.column_stack([a1, b0, b1])]))
            Zn += n * len(rij)
    P, T, C = np.concatenate(P), np.concatenate(T), np.concatenate(C)
    # every triangle looks up
    a, b, c = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]
    nz = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
    T[nz < 0] = T[nz < 0][:, [0, 2, 1]]
    np.savez_compressed(HIER / "Art/Dorp/ruw" / (naam + ".npz"), P=P.astype(np.float32), T=T.astype(np.int32), C=C.astype(np.float32))
    print(naam, len(P), "points", len(T), "triangles, down:", int((nz < 0).sum()), "area", round(vlak.area), "m2")
    if len(sys.argv) > 1:
        beeld(naam, P, T, C, huizen, p, sys.argv[1])


def beeld(naam, P, T, C, huizen, p, map_):
    from PIL import Image, ImageDraw
    x0, x1, y0, y1 = P[:, 0].min() - 25, P[:, 0].max() + 25, P[:, 1].min() - 25, P[:, 1].max() + 25
    s = 1500 / max(x1 - x0, y1 - y0)
    im = Image.new("RGB", (int((x1 - x0) * s), int((y1 - y0) * s)), (190, 205, 225))
    d = ImageDraw.Draw(im)
    f = lambda q: [((float(a) - x0) * s, (float(b) - y0) * s) for a, b in q]
    a, b, c = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]
    n = np.cross(b - a, c - a)
    n /= np.linalg.norm(n, axis=1)[:, None] + 1e-9
    n[n[:, 2] < 0] *= -1
    l = np.clip(.25 + .75 * (n @ (np.array([-.6, -.5, .62]) / 1.0)), 0, 1)
    k = C[T].mean(1)
    for t, li, cc in zip(T, l, k):
        g = li * 255 * (1 - .45 * cc[3])
        d.polygon(f(P[t, :2]), fill=(int(g), int(g * (1 - .06 * cc[3])), int(g * (1 - .12 * cc[3]))))
    for g in (huizen.geoms if hasattr(huizen, "geoms") else [huizen]):
        d.polygon(f(g.exterior.coords), outline=(180, 40, 40))
    for h in p["huizen"]:
        x, y, w = h[1], h[2], np.radians(h[3])
        d.line(f([(x, y), (x + 5 * np.cos(w), y + 5 * np.sin(w))]), fill=(20, 90, 200), width=3)
        d.text(f([(x, y)])[0], h[0], fill=(0, 0, 0))
    im.save(Path(map_) / ("grond_%s.png" % naam))


plan = json.loads((Path(__file__).with_name("plan.json")).read_text())
import os
for naam in MIDDEN:                                          # ALLEEN="goud winter": only these
    if naam in plan and naam in os.environ.get("ALLEEN", naam).split():
        plek(naam, plan[naam])


def proef():
    """Tests/DorpGrond.inl: points of every paving with the land it was made for. When somebody changes the land under it, `Dorp land` says so."""
    uit = ["// Made by Tools/dorp/grond.py: a paving, a point on it (world) and the height of the land it was laid on.", "struct Tegel { const char* plek; float x, y, land; };", "constexpr Tegel Tegels[]={"]
    for naam, (mx, my, mz, kaart) in MIDDEN.items():
        f = HIER / "Art/Dorp/ruw" / (naam + ".npz")
        if naam not in plan or not f.exists():
            continue
        P = np.load(f)["P"].astype(float)
        vak = {}
        for x, y in P[:, :2]:
            vak.setdefault((int(x // 6), int(y // 6)), (x, y))
        q = np.array(list(vak.values()))
        z = lees(kaart)(np.column_stack([q[:, 1] + my, q[:, 0] + mx]))
        uit.append(" ".join('{"%s",%.1ff,%.1ff,%.2ff},' % (naam, x + mx, y + my, h) for (x, y), h in zip(q, z)))
    (HIER / "Tests/DorpGrond.inl").write_text("\n".join(uit) + "\n};\n")


def vloer():
    """tmp/vloer.txt: at every whole metre of the world on a paving how high its top lies. Tools/dorp/vloer.cpp makes Source/Eiland/IslandDorpVloer.inl of it, so that his shoes stand on the tiles."""
    uit = []
    def zet(naam, vlak, mx, my, z):
        x0, y0, x1, y1 = vlak.bounds
        X, Y = np.meshgrid(np.arange(np.ceil(x0 + mx), x1 + mx), np.arange(np.ceil(y0 + my), y1 + my))
        x, y = X.ravel(), Y.ravel()
        m = shapely.contains(vlak, shapely.points(x - mx, y - my))
        uit.extend("%s %d %d %.3f" % (naam, a, b, c) for a, b, c in zip(x[m], y[m], np.broadcast_to(z(x[m], y[m]), m.sum())))
    for naam, (mx, my, mz, kaart) in MIDDEN.items():
        if naam in plan and (vlak := omtrek(naam, plan[naam])) is not None:
            hoog = lees(kaart)
            zet(naam, vlak, mx, my, lambda x, y: hoog(np.column_stack([y, x])) + AARD[naam]["dik"] + .022 * ruis(x - mx, y - my, 9))
    zet("plein", Point(0, 0).buffer(26.2, 64), *MIDDEN["zon"][:2], lambda x, y: MIDDEN["zon"][2] + .055)      # PLEIN in zon.py
    zee = json.loads((HIER / "Art/Dorp/ruw/boulevard.json").read_text())["midden"]
    zet("zee", unary_union([LineString(zee).buffer(4.15), Point(65., 47.).buffer(13.)]), 2995., 850., lambda x, y: 3. + .06)      # BeachX, BeachY; PLEIN and PH in kust.py
    (HIER / "tmp/vloer.txt").write_text("\n".join(uit) + "\n")
    print("floor:", len(uit), "points")


proef()
vloer()
