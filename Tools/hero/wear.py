"""Tailoring: the pieces clothes are made of, cut to a Rig. Everything is a part of one distance field, so a pocket, a hem or a zip is real
relief; folds are ridges laid where cloth bunches (elbow, knee, above a cuff, under an arm)."""
import math

import numpy as np

import geo
from geo import NOISE, capsule, length, ramp, rot, rx, ry, rz, sm, smax, smin, unit
from paint import Mat, dab, lin
from rig import BI, CROTCH, NB, SIDES


# ---------------------------------------------------------------- folds
LOUD = 1.75          # how much deeper than life the folds are: they must be seen from behind him, five metres away


def folds(a, b, items, front=(0, -1.0, 0), loud=None):
    """Ridges around a limb from a to b. items: (place along 0..1, height, width, tilt, where around (degrees, 0 = front, 90 = outwards/left), how far round 0..1)."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = np.linalg.norm(b - a)
    d = (b - a) / L
    f = np.asarray(front, float)
    f = unit(f - (f @ d) * d)
    s = np.cross(d, f)
    a, d, f, s = (x.astype(np.float32) for x in (a, d, f, s))
    loud = LOUD if loud is None else loud

    def fn(P):
        q = P - a
        t = q @ d
        ph = np.arctan2(q @ s, q @ f)
        out = np.zeros(len(P), np.float32)
        if not len(P):
            return out
        # cloth never folds along a ruled line: the ridges wander, fork and die out
        n1, n2 = NOISE.fbm(P * np.float32(19) + 1.7, 2), NOISE(P * np.float32(31) + 8.3)
        for k, (at, h, w, tilt, where, far) in enumerate(items):
            g = ph - math.radians(where)
            c = np.cos(g)
            x = t - at * L - tilt * np.sin(g) - 0.10 * tilt * np.cos(2 * g) + w * (1.5 * n1 * (1 if k % 2 else -1) + 0.45 * n2)
            h = h * loud * (0.92 + 0.55 * (n2 if k % 3 else -n2))
            win = np.clip((c + 2 * far - 1) / max(2 * far, 1e-3), 0, 1) if far < 1 else 1.0
            win = win * win * (3 - 2 * win) if far < 1 else 1.0
            out += h * win * (np.exp(-(np.abs(x) / w) ** 1.6) - 0.62 * np.exp(-((x - 1.65 * w) / (1.0 * w)) ** 2) - 0.25 * np.exp(-((x + 1.6 * w) / (1.0 * w)) ** 2))
        return out
    return fn


def drape(amp, freq, seed=0, stretch=(1, 1, 0.45)):
    """Soft unevenness of hanging cloth."""
    st = (np.asarray(stretch) * freq).astype(np.float32)

    def fn(P):
        Q = P * st + 3.7 * seed
        a = NOISE.fbm(Q, 2)
        r = 1 - np.abs(NOISE(Q * 0.9 + 0.6 * a[:, None] + 21.0)) * 2.6        # soft creases between the bulges
        return amp * (1.15 * a + 0.75 * np.clip(r, 0, 1) ** 2 - 0.25) * 1.35
    return fn


def plus(*fns):
    fns = [f for f in fns if f]
    return lambda P: sum(f(P) for f in fns)


def ribs(a, b, pitch=0.0066, h=0.0013):
    """The ribs of a knitted cuff: lines along the limb."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = unit(b - a)
    f = unit(np.cross(d, (0.3, 1.0, 0.2)))
    s = np.cross(d, f)

    def fn(P):
        q = P - a
        x, y = q @ f, q @ s
        r = np.sqrt(x * x + y * y)
        n = np.maximum(np.round(2 * np.pi * np.median(r) / pitch), 8) if len(r) else 8
        return h * np.sin(np.arctan2(y, x) * n).astype(np.float32)
    return fn


def weave(pitch=0.0036, h=0.00010):
    w = 2 * np.pi / pitch

    def fn(P):
        return (h * (np.sin(P[:, 0] * w + P[:, 1] * w) * np.sin(P[:, 2] * w))).astype(np.float32)
    return fn


# ---------------------------------------------------------------- cloth and other stuff
def cotton(rgb=(1, 1, 1), region=None, rough=0.88, **kw):
    """Knitted cotton: threads of slightly different colours, worn a little lighter where it sticks out."""
    m = Mat(rgb, rough, 0.0, region, grain=kw.pop("grain", 0.07), bump=kw.pop("bump", weave()), wash=kw.pop("wash", 1.35), **kw)
    m.fibre = 0.13
    return m


def denim(region="B", rgb=(1, 1, 1), fade=None, seam=None):
    def detail(P, N, o):
        tw = np.sin((P[:, 2] * 0.9 + (P[:, 0] + P[:, 1]) * 1.1) * 2 * np.pi / 0.0048)
        o["rgb"] *= (0.90 + 0.11 * tw + 0.16 * NOISE.fbm(P * np.float32((150, 150, 34)), 2) + 0.12 * NOISE.fbm(P * np.float32(24), 2))[:, None]
        if fade is not None:
            o["rgb"] *= (1 + fade(P))[:, None]
        if seam is not None:
            seam(P, N, o)
    m = Mat(rgb, 0.9, 0.0, region, detail=detail, grain=0.05, wash=1.45, bump=lambda P: (0.00016 * np.sin((P[:, 2] * 0.9 + (P[:, 0] + P[:, 1]) * 1.1) * 2 * np.pi / 0.0048)).astype(np.float32))
    m.fibre = 0.10
    return m


THREAD = (0.80, 0.50, 0.20)


def stitch(o, dist, along, rgb=THREAD, width=0.0013, pitch=0.0085, duty=0.66, k=0.95):
    """A stitched line where `dist` is near 0."""
    on = (np.abs(dist) < width) & ((along / pitch) % 1.0 < duty)
    if on.any():
        dab(o, on, rgb, region=None, k=k)


def line(o, dist, width, rgb=None, region=False, soft=0.0006, k=1.0, rough=None):
    a = np.clip((width - np.abs(dist)) / soft, 0, 1) * k
    i = a > 0
    if i.any():
        dab(o, i, rgb, region=region, k=a[i], rough=rough)


WHITE = (0.93, 0.93, 0.91)
RUBBER = Mat((0.93, 0.92, 0.89), 0.62, grain=0.02, wash=0.9)
DARK = Mat((0.055, 0.055, 0.06), 0.6, grain=0.02)
STEEL = Mat((0.72, 0.73, 0.75), 0.32, 1.0, grain=0.02)
BRASS = Mat((0.83, 0.64, 0.30), 0.32, 1.0, grain=0.02)
SKIN_IN = Mat((0.1, 0.08, 0.07), 0.9)


# ---------------------------------------------------------------- lettering and signs
_glyph = {}


def text(s, bold=0.02):
    """A word as a picture: returns (array rows x cols 0..1, width / height)."""
    key = (s, bold)
    if key in _glyph:
        return _glyph[key]
    import bpy
    from paint import raster
    c = bpy.data.curves.new("_f", "FONT")
    c.body = s
    c.offset = bold
    c.fill_mode = "FRONT" if hasattr(c, "fill_mode") else c.fill_mode
    ob = bpy.data.objects.new("_f", c)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    V = np.array([v.co[:2] for v in me.vertices])
    me.calc_loop_triangles()
    T = np.array([t.vertices[:] for t in me.loop_triangles])
    lo, hi = V.min(0), V.max(0)
    sz = hi - lo
    n = 256
    k = 0.96 / max(sz)
    uv = ((V - lo - sz / 2) * k + 0.5)[T]
    r, c_, t, b = raster(uv, n)
    img = np.zeros((n, n), np.float32)
    img[r, c_] = 1
    for _ in range(1):
        img = (img + np.roll(img, 1, 0) + np.roll(img, -1, 0) + np.roll(img, 1, 1) + np.roll(img, -1, 1)) / 5
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.curves.remove(c)
    bpy.data.meshes.remove(me)
    _glyph[key] = (img, float(max(sz) / sz[1]) / 0.96 / 1.0, sz / max(sz))
    return _glyph[key]


def decal(u, v, img):
    """Samples a square picture at u, v in -0.5 .. 0.5 (v up)."""
    a = img[0] if isinstance(img, tuple) else img
    n = a.shape[0]
    x = np.clip((u + 0.5) * n - 0.5, 0, n - 1.001)
    y = np.clip((0.5 - v) * n - 0.5, 0, n - 1.001)
    i, j = x.astype(int), y.astype(int)
    fx, fy = x - i, y - j
    r = (a[j, i] * (1 - fx) + a[j, i + 1] * fx) * (1 - fy) + (a[j + 1, i] * (1 - fx) + a[j + 1, i + 1] * fx) * fy
    return r * ((np.abs(u) < 0.5) & (np.abs(v) < 0.5))


def star(u, v, points=5, inner=0.45, rnd=0.0):
    """Signed distance-ish of a star with radius 1 (negative inside)."""
    a = np.arctan2(u, v)
    r = np.hypot(u, v)
    w = np.pi / points
    b = np.abs(((a + w) % (2 * w)) - w)
    x, y = r * np.cos(b), r * np.sin(b)
    p0, p1 = np.array([1.0, 0.0]), np.array([inner * math.cos(w), inner * math.sin(w)])
    e = p1 - p0
    n = np.array([-e[1], e[0]]) / np.linalg.norm(e)
    return -((x - p0[0]) * n[0] + (y - p0[1]) * n[1]) * np.sign(n[0] + 1e-9) * -1 * -1 - rnd


def poly(u, v, pts):
    """Signed distance to a polygon (negative inside)."""
    pts = np.asarray(pts, float)
    d = np.full(len(u), 1e9)
    ins = np.zeros(len(u), bool)
    n = len(pts)
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        e = b - a
        w0, w1 = u - a[0], v - a[1]
        h = np.clip((w0 * e[0] + w1 * e[1]) / (e @ e), 0, 1)
        d = np.minimum(d, np.hypot(w0 - e[0] * h, w1 - e[1] * h))
        c = ((a[1] <= v) & (b[1] > v)) | ((b[1] <= v) & (a[1] > v))
        if abs(e[1]) > 1e-12:
            ins ^= c & (u < a[0] + (v - a[1]) / e[1] * e[0])
    return np.where(ins, -d, d)


STAR5 = [(math.sin(math.pi * i / 5) * (1.0 if i % 2 == 0 else 0.47), math.cos(math.pi * i / 5) * (1.0 if i % 2 == 0 else 0.47)) for i in range(10)]
BOLT = [(0.10, 1.0), (-0.55, -0.12), (-0.08, -0.06), (-0.28, -1.0), (0.55, 0.22), (0.06, 0.16), (0.42, 1.0)]


def badge(o, d, width=0.004, fill=None, edge=None, region_fill=False, soft=0.0007, rough=None):
    """Fills a sign (d: distance in metres, negative inside) with a border."""
    a = np.clip(0.5 - d / soft, 0, 1)
    i = a > 0
    if edge is not None and i.any():
        dab(o, i, edge, region=None, k=a[i], rough=rough)
    if fill is not None or region_fill:
        a = np.clip(0.5 - (d + width) / soft, 0, 1)
        i = a > 0
        if i.any():
            dab(o, i, fill if fill is not None else (1, 1, 1), region=region_fill or None, k=a[i], rough=rough)


# ---------------------------------------------------------------- the tailor



class Tailor:
    TRUNK = {        # height (share of the way hip 0 .. neck 1), half width, half depth, centre y; metres on a child / man / woman of standard height
        "child": [(-0.10, .112, .088, .010), (0.02, .115, .092, .012), (0.12, .110, .088, .010), (0.32, .099, .082, .004), (0.55, .101, .083, .002), (0.78, .107, .082, .006), (0.90, .098, .070, .012),
                  (1.0, .060, .056, .016)],
        "man": [(-0.10, .140, .108, .012), (0.02, .146, .116, .012), (0.12, .144, .114, .006), (0.30, .140, .112, .000), (0.55, .152, .118, .000), (0.76, .164, .118, .006), (0.89, .148, .098, .014),
                (1.0, .078, .070, .018)],
        "woman": [(-0.10, .140, .110, .012), (0.02, .146, .118, .014), (0.12, .136, .108, .008), (0.30, .108, .088, .000), (0.55, .122, .098, -.002), (0.76, .134, .104, .000), (0.89, .118, .080, .012),
                  (1.0, .056, .054, .016)]}

    def __init__(self, rig, belly=0.0):
        self.R = rig
        self.k = rig.k
        self.J = rig.J
        self.F = geo.Field()
        self.upper = {}            # the shape of each shoe, for straps and caps
        t = np.array(self.TRUNK[rig.kind])
        z0, z1 = rig.J["hip_l"][2], rig.J["neck"][2]
        u = np.linspace(-0.10, 1.0, 45)
        tab = [np.interp(u, t[:, 0], t[:, i]) for i in (1, 2, 3)]
        for _ in range(6):
            for a in tab:
                a[1:-1] = 0.25 * a[:-2] + 0.5 * a[1:-1] + 0.25 * a[2:]
        tab[0], tab[1], tab[2] = tab[0] * rig.k, tab[1] * rig.k, tab[2] * rig.k
        if belly:
            b = np.exp(-((u - 0.28) / 0.20) ** 2) * belly
            tab[1] = tab[1] + b
            tab[2] = tab[2] - b * 0.8
            tab[0] = tab[0] + b * 0.6
        self.tz, self.tab = z0 + u * (z1 - z0), tab
        self.zh, self.zn = z0, z1

    def field(self):
        """Starts a new piece; the one so far is returned."""
        f, self.F = self.F, geo.Field()
        return f

    # ---- measuring
    def at(self, z):
        return [np.interp(z, self.tz, a) for a in self.tab]

    def trunk(self, P, grow=0.0, flare=None):
        """Distance to the trunk (without arms), grown by `grow` (a number or a function of height)."""
        z = P[:, 2]
        rx_, ry_, cy = (a.astype(np.float32) for a in self.at(z))
        g = grow(z) if callable(grow) else grow
        rx_, ry_ = rx_ + g, ry_ + g
        q = np.sqrt((P[:, 0] / rx_) ** 2 + ((P[:, 1] - cy) / ry_) ** 2)
        k1 = np.sqrt((P[:, 0] / rx_ ** 2) ** 2 + ((P[:, 1] - cy) / ry_ ** 2) ** 2)
        return (q * (q - 1) / np.maximum(k1, 1e-6)).astype(np.float32)

    def shoulders(self, P, d, grow, k=0.045):
        J, r = self.J, self.R.r["uarm"]
        for e, s in SIDES:
            a = np.array([s * 0.010 * self.k, 0.010 * self.k, self.zn - 0.024 * self.k])
            d = smin(d, capsule(P, a, J["shoulder_" + e] + [0, 0, 0.002], r * 0.95 + grow * 0.6, r * 1.02 + grow), k * self.k)
        return d

    def front(self, z, grow=0.0):
        """The y of the chest (or back, side=+1) at a height."""
        a = self.at(z)
        return a[2] - (a[1] + grow)

    def backy(self, z, grow=0.0):
        a = self.at(z)
        return a[2] + a[1] + grow

    # ---- garments
    def top(self, mat, grow=0.014, hem=None, neck=None, sleeve="long", cuff=None, sgrow=None, disp=None, sdisp=None, hemr=0.006, k=0.035, neckr=0.040, zipped=False, sleeve_end=0.0, neckfwd=0.0,
            blouse=0.0, smat=None, hemcut=True, flare=None, W=None, wall=0.0045):
        """A shirt, jumper or jacket body with its sleeves. hem: height it ends; neck: height of the neckline. Returns a dict of useful numbers."""
        K, J, F, r = self.k, self.J, self.F, self.R.r
        hem = self.zh + 0.005 * K if hem is None else hem
        neck = self.zn - 0.004 * K if neck is None else neck
        sg = grow if sgrow is None else sgrow
        gz = flare if flare is not None else grow if not blouse else (lambda z: grow + blouse * np.exp(-((z - hem - 0.030 * K) / (0.032 * K)) ** 2))

        def body(P):
            d = self.trunk(P, gz)
            d = self.shoulders(P, d, grow)
            if disp is not None:
                d = d - disp(P)
            d = smax(d, hem - P[:, 2], 0.010 * K)
            return smax(d, P[:, 2] + neckfwd * P[:, 1] - neck, 0.010 * K)
        w = 0.30 * K
        F.add(body, (-w, -0.22 * K, hem - 0.01), (w, 0.22 * K, neck + 0.05 * K), mat, tag="body", W=W)
        ends = {}
        for e, s in SIDES:
            sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
            sd = sdisp(e) if sdisp else None
            if sleeve == "long":
                ra, rb, rc = r["uarm"] + sg, r["elbow"] + sg * 0.95, r["wrist"] + sg * 0.85 + 0.003 * K
                d2 = unit(wr - el)
                wr2 = wr - d2 * (sleeve_end + rc * 0.5)

                def arm(P, sh=sh, el=el, wr2=wr2, ra=ra, rb=rb, rc=rc, sd=sd, d2=d2):
                    d = smin(capsule(P, sh, el, ra, rb), capsule(P, el, wr2, rb, rc), 0.016 * K)
                    d = d - sd(P) if sd else d
                    return smax(d, (P - wr2) @ d2 - rc * 0.30, 0.006 * K)
                lo = np.min([sh, el, wr], 0) - ra - 0.01
                F.add(arm, lo, np.max([sh, el, wr], 0) + ra + 0.01, smat or mat, k=k * K, tag="sleeve")
                ends[e] = (wr2 + d2 * rc * 0.30, d2, rc)
            elif sleeve == "short":
                d1 = unit(el - sh)
                end = sh + d1 * (0.090 * K if not isinstance(sleeve_end, float) or not sleeve_end else sleeve_end)
                ra, rb = r["uarm"] + sg, r["uarm"] + sg + 0.004 * K

                def arm(P, sh=sh, end=end, d1=d1, ra=ra, rb=rb, sd=sd):
                    d = capsule(P, sh, end + d1 * 0.03, ra, rb)
                    d = d - sd(P) if sd else d
                    return smax(d, (P - end) @ d1, 0.005 * K)
                F.add(arm, np.minimum(sh, end) - 0.08 * K, np.maximum(sh, end) + 0.08 * K, smat or mat, k=k * K, tag="sleeve")
                # hollow: the arm comes out of a sleeve, not out of a lid
                F.cap(end - d1 * 0.020 * K, end + d1 * 0.03, rb - wall * K, rb - (wall - 0.001) * K, k=0.002, cut=True)
                ends[e] = (end, d1, rb)
        return dict(hem=hem, neck=neck, ends=ends, grow=gz)

    def cuffs(self, ends, mat, length_=0.024, shrink=0.006, r=None, plain=False):
        """Knitted ribs at the end of the sleeves."""
        for e, (c, d, rr) in ends.items():
            R_ = (rr - shrink * self.k) if r is None else r
            a, b = c - d * 0.004 * self.k, c + d * length_ * self.k
            self.F.add(lambda P, a=a, b=b, R_=R_, d=d: smax(capsule(P, a - d * 0.05, b + d * 0.05, R_), np.abs((P - (a + b) / 2) @ d) - np.linalg.norm(b - a) / 2, 0.006 * self.k),
                       np.minimum(a, b) - R_ - 0.01, np.maximum(a, b) + R_ + 0.01, mat if plain else mat.but(bump=ribs(a, b)), k=0.004 * self.k, tag="cuff")
            self.F.cap(b - d * 0.010 * self.k, b + d * 0.02, R_ - 0.0045 * self.k, R_ - 0.004 * self.k, cut=True, k=0.0015)

    def band(self, z0, z1, mat, grow=0.010, rib=False, k=0.004, rnd=0.006, **kw):
        """A belt, a waistband, a knitted hem."""
        zm, h = (z0 + z1) / 2, (z1 - z0) / 2
        bump = None
        if rib:
            bump = lambda P: 0.0014 * np.sin(np.arctan2(P[:, 0], -P[:, 1]) * 96).astype(np.float32)  # noqa: E731
        w = 0.30 * self.k
        return self.F.add(lambda P: smax(self.trunk(P, grow), np.abs(P[:, 2] - zm) - h, rnd * self.k), (-w, -0.24 * self.k, z0 - 0.004), (w, 0.24 * self.k, z1 + 0.004), mat, k=k, bump=bump, **kw)

    def legs(self, mat, grow=0.012, end="long", grow_end=0.012, disp=None, top=None, seat=0.010, hollow=0.0, k=0.030, endz=None, knee=None, flat_end=True, under=True, wall=0.006):
        """Trousers or shorts. end: "long" (to the ankle) or "short"."""
        K, J, F, r = self.k, self.J, self.F, self.R.r
        top = self.zh + 0.10 * K if top is None else top

        def inside(P):
            """The trunk as wide as the seat, narrower towards the waist, where a shirt falls over it."""
            return self.trunk(P, seat) + (0.0085 * K * ramp(P[:, 2], hem_ + 0.004 * K, hem_ + 0.045 * K) if under else 0.0)
        hem_ = self.zh

        def seat_fn(P):
            d = inside(P)
            d = smax(d, P[:, 2] - top, 0.008 * K)
            return smax(d, (self.zh - 0.045 * K) - P[:, 2], 0.05 * K)
        F.add(seat_fn, (-0.22 * K, -0.20 * K, self.zh - 0.09 * K), (0.22 * K, 0.20 * K, top + 0.005), mat, tag="seat")
        out = {}
        for e, s in SIDES:
            h, kn, an = J["hip_" + e], J["knee_" + e], J["ankle_" + e]
            rh, rk, rc, ra = r["thigh"] + grow, r["knee"] + grow, r["calf"] + grow * 0.9, r["ankle"] + grow_end
            zz = endz if endz is not None else (an[2] - 0.012 * K if end == "long" else kn[2] + 0.045 * K)
            fd = disp(e) if disp else None
            h2 = h + [s * 0.004 * K, 0.004 * K, 0.004 * K]
            # the calf lies a little back of the line from knee to ankle
            cf = kn + (an - kn) * 0.30 + [0, 0.006 * K, 0]

            def leg(P, h2=h2, kn=kn, an=an, cf=cf, fd=fd, zz=zz, s=s):
                d = capsule(P, h2, kn, rh, rk)
                if end == "long":
                    d = smin(d, smin(capsule(P, kn, cf, rk, rc), capsule(P, cf, an - [0, 0, 0.03 * K], rc, ra), 0.02 * K), 0.02 * K)
                else:
                    t = np.clip((h2[2] - P[:, 2]) / (h2[2] - zz), 0, 1.1)
                    d = d - 0.010 * K * t * t          # shorts stand off the leg
                if fd:
                    d = d - fd(P)
                # above the crotch the hips are as wide as the trunk, so a jumper falls over them
                d = smax(d, inside(P) - 0.25 * ramp(self.zh - 0.012 * K - P[:, 2], 0.0, 0.11 * K), 0.012 * K)
                return smax(d, zz - P[:, 2], 0.005 * K) if flat_end else d
            F.add(leg, np.minimum(h2, an) - [0.10 * K, 0.13 * K, 0.06 * K], np.maximum(h2, an) + [0.10 * K, 0.13 * K, 0.10 * K], mat, k=k * K, tag="leg")
            t = (h2[2] - zz) / max(h2[2] - (kn[2] if end != "long" else an[2]), 1e-6)
            c = (h2 + (kn - h2) * min((h2[2] - zz) / (h2[2] - kn[2]), 1.0)) if zz > kn[2] else cf + (an - cf) * min(max((cf[2] - zz) / (cf[2] - an[2]), 0), 1)
            rr = ra if end == "long" else rh + (rk - rh) * min(t, 1) + 0.010 * K
            if hollow:
                up = unit(h2 - kn) if end != "long" else np.array([0, 0, 1.0])
                F.cap(np.array([c[0], c[1], zz]) + up * hollow, np.array([c[0], c[1], zz]) - up * 0.03, rr - wall * K, rr - (wall - 0.001) * K, cut=True, k=0.002)
            out[e] = (np.array([c[0], c[1], zz]), rr)
        # two legs, not a skirt: a slit from the crotch down keeps the cloth of one leg off the other
        zc = self.zh + CROTCH * K

        def slit(P):
            return np.abs(P[:, 0]) - np.interp(zc - P[:, 2], [0.0, 0.016 * K, 0.05 * K], [-0.004 * K, 0.0032 * K, 0.0046 * K]).astype(np.float32)
        F.add(slit, (-0.03 * K, -0.2 * K, (zz if end != "long" else 0.0) - 0.02 * K), (0.03 * K, 0.2 * K, zc + 0.002), cut=True, k=0.006 * K, tag="slit")
        return out

    # ---- shoes
    def footline(self, P, s, inset=0.0):
        """Distance in the ground plane to the outline of a shoe."""
        K, J = self.k, self.J
        e = "l" if s > 0 else "r"
        an = J["ankle_" + e]
        heel, ball, tip = self.R.foot
        w = {"child": 1.0}.get(self.R.kind, 1.02)
        a = np.array([an[0] - s * 0.001 * K, an[1] + heel - 0.028 * K])
        b = np.array([an[0] + s * 0.007 * K, an[1] - ball + 0.004 * K])
        c = np.array([an[0] + s * 0.004 * K, an[1] - tip + 0.030 * K])
        Q = P[:, :2]

        def cone(p0, p1, r0, r1):
            ba = p1 - p0
            h = np.clip((Q - p0) @ ba / (ba @ ba), 0, 1)
            return np.hypot(*(Q - p0 - h[:, None] * ba).T) - (r0 + (r1 - r0) * h)
        return smin(cone(a, b, 0.0295 * K * w, 0.0385 * K * w), cone(b, c, 0.0385 * K * w, 0.0320 * K * w), 0.012 * K).astype(np.float32) + inset

    def shoes(self, upper, sole=RUBBER, kind="sneaker", grow=0.0, shaft=0.0, cap=None, lace=None, trim=None, sole_h=0.020, wide=0.0, chunk=0.0, lift=0.0):
        """Shoes or boots. shaft: how far above the ankle the boot goes (metres for a child)."""
        K, J, F, r = self.k, self.J, self.F, self.R.r
        for e, s in SIDES:
            an, ball, tip = J["ankle_" + e], J["ball_" + e], J["tip_" + e]
            heel = an[1] + self.R.foot[0]
            g = grow * K
            lo = np.array([an[0] - 0.075 * K, tip[1] - 0.02 * K, -0.002])
            hi = np.array([an[0] + 0.075 * K, heel + 0.03 * K, an[2] + (0.06 + shaft) * K])
            sh = sole_h * K

            def spring(P):                                       # the toe of a sole curls up a little
                return 0.010 * K * ramp(-(P[:, 1] - ball[1]), 0.0, 0.07 * K) ** 1.5

            def sole_fn(P, s=s):
                z = P[:, 2] - spring(P)
                d = self.footline(P, s) - 0.0035 * K - g - (0.35 * chunk * ramp(z, sh, 0.0) if chunk else 0.0)
                d = d + 0.0016 * K * ramp(np.abs(z - sh * 0.52), 0.0015 * K, 0.0) * (kind == "sneaker")
                top = sh + 0.004 * K * ramp(-(P[:, 1] - ball[1]), -0.01 * K, 0.03 * K) + 0.005 * K * ramp(P[:, 1] - heel, -0.035 * K, 0.0)
                return smax(d, np.maximum(z - top, -z), 0.006 * K)

            def up_fn(P, s=s, an=an, ball=ball):
                q = P.copy()
                q[:, 2] -= spring(P) + chunk * ramp(an[2] + 0.004 * K - q[:, 2], -0.004 * K, 0.030 * K)
                toe = geo.ellipsoid(q, (ball[0] - s * 0.002 * K, ball[1] - 0.016 * K, 0.020 * K), (0.0375 * K + g, 0.047 * K + g, 0.033 * K + 0.6 * g + lift * K))
                mid = capsule(q, (an[0], an[1] - 0.012 * K, an[2] - 0.004 * K), (ball[0], ball[1] + 0.012 * K, 0.026 * K), 0.0315 * K + g, 0.028 * K + g)
                hl = capsule(q, (an[0], an[1] + 0.016 * K, 0.026 * K), (an[0], an[1] + 0.006 * K, an[2] + 0.010 * K), 0.0315 * K + g, 0.0315 * K + g)
                d = smin(smin(toe, mid, 0.030 * K), hl, 0.030 * K)
                if shaft:
                    rr = r["calf"] + (0.010 + wide) * K + g
                    d = smin(d, capsule(q, (an[0], an[1] + 0.004 * K, an[2]), (an[0] - s * 0.002 * K, an[1] + 0.000 * K, an[2] + shaft * K + 0.06), r["ankle"] + (0.008 + wide * 0.6) * K + g, rr), 0.020 * K)
                d = smax(d, self.footline(P, s) + 0.0005 - g, 0.010 * K) if not shaft else smax(d, np.where(P[:, 2] < an[2] - 0.01 * K, self.footline(P, s) - g, -1), 0.010 * K)
                return smax(d, np.maximum(P[:, 2] - (an[2] + (0.020 + shaft) * K + (0.10 * (P[:, 1] - an[1]) if not shaft else 0)), 0.008 * K - P[:, 2]), 0.004 * K)
            self.upper[e] = up_fn
            F.add(up_fn, lo, hi, upper, tag="shoe", W=None)
            F.add(sole_fn, lo, [hi[0], hi[1], sh + 0.03 * K], sole, tag="sole")
            if kind == "sneaker":
                # tongue, padded collar, toe cap, laces
                F.add(lambda P, s=s, an=an: geo.torus(P, (an[0], an[1] + 0.004 * K, an[2] + 0.014 * K), 0.0290 * K + g, 0.0062 * K, rx(8), 1.0, 1.10), lo, hi, trim or upper, k=0.004 * K, tag="collar")
                F.cap((an[0], an[1] + 0.004 * K, an[2] + 0.004 * K), (an[0], an[1] + 0.002 * K, an[2] + 0.06 * K), r["ankle"] - 0.002 * K, cut=True, k=0.002)
                a0 = np.array([an[0], an[1] - 0.034 * K, an[2] + 0.004 * K])
                b0 = np.array([ball[0], ball[1] + 0.004 * K, 0.0545 * K + 0.85 * chunk])
                F.ribbon([a0 + [0, 0.006 * K, 0.018 * K], a0 + [0, -0.002 * K, 0.004 * K], (a0 + b0) / 2 + [0, 0, 0.0035 * K], b0], [0.0175 * K, 0.017 * K, 0.014 * K, 0.010 * K], 0.0035 * K, (0, -0.65, 0.75),
                         trim or upper, k=0.003 * K, tag="tongue")
                if cap is not None:
                    F.add(lambda P, s=s, ball=ball: smax(up_fn(P, s, an=J["ankle_" + ("l" if s > 0 else "r")], ball=ball) - 0.0022 * K, np.maximum(P[:, 1] - (ball[1] - 0.026 * K) + 0.25 * np.abs(P[:, 0] - ball[0]),
                                                                                                                                                P[:, 2] - 0.040 * K - chunk), 0.004 * K),
                          lo, hi, cap, tag="cap")
                if lace is not None:
                    for i in range(4):
                        t = 0.06 + 0.26 * i
                        c = a0 + (b0 - a0) * t + np.array([0, 0.0, 0.0045 * K])
                        w = (0.0215 - 0.0025 * i) * K
                        F.tube([c + [-w, 0.005 * K, -0.0085 * K], c + [-w * 0.5, 0, 0.0010 * K], c + [w * 0.5, -0.002 * K, 0.0010 * K], c + [w, 0.003 * K, -0.0085 * K]], 0.0031 * K, lace, tag="lace")
                    c = a0 + (b0 - a0) * 0.0 + np.array([0, -0.004 * K, 0.0065 * K])
                    for t in (-1, 1):
                        F.tube([c, c + [t * 0.011 * K, -0.006 * K, 0.004 * K], c + [t * 0.019 * K, -0.004 * K, -0.004 * K], c + [t * 0.009 * K, -0.004 * K, -0.004 * K], c], 0.0026 * K, lace, tag="lace")
                        F.tube([c, c + [t * 0.012 * K, -0.010 * K, -0.010 * K], c + [t * 0.016 * K, -0.012 * K, -0.020 * K]], 0.0024 * K, lace, tag="lace")


def elbowfolds(rig, e, h=0.0040, seed=0, cuff=True):
    """Where a long sleeve bunches: inside the elbow and above the cuff."""
    s = 1 if e == "l" else -1
    J, K = rig.J, rig.k
    sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
    w = 0.0085 * K
    h *= K
    up = folds(sh, el, [(0.93, h * 0.9, w, 0.012 * K, 10 * s, 0.75), (0.74, h * 0.75, w * 1.1, 0.020 * K, 35 * s, 0.6), (0.50, h * 0.5, w * 1.3, -0.016 * K, -40 * s, 0.55), (0.22, h * 0.5, w * 1.5, 0.024 * K, 120 * s, 0.5)])
    it = [(0.10, h, w, -0.012 * K, -5 * s, 0.75), (0.28, h * 0.7, w, 0.016 * K, -30 * s, 0.6)]
    if cuff:
        it += [(0.93, h * 1.1, w * 0.85, 0.007 * K, 60 * s, 1.0), (0.79, h * 0.9, w * 0.95, -0.010 * K, 200, 0.9), (0.62, h * 0.65, w * 1.1, 0.013 * K, 20 * s, 0.7)]
    lo = folds(el, wr, it)
    d1, L = unit(el - sh), np.linalg.norm(el - sh)

    def fn(P):
        t = ((P - sh) @ d1) / L
        return np.where(t < 1.0, up(P), lo(P)) * ramp(t, -0.15, 0.15)
    return fn


def kneefolds(rig, e, h=0.0042, stack=True, seed=0):
    """Trousers: behind the knee, across the top of the thigh, and stacked on the shoe."""
    s = 1 if e == "l" else -1
    J, K = rig.J, rig.k
    hp, kn, an = J["hip_" + e], J["knee_" + e], J["ankle_" + e]
    w = 0.0095 * K
    h *= K
    up = folds(hp, kn, [(0.94, h * 0.8, w, 0.010 * K, 180, 0.7), (0.78, h * 0.6, w * 1.2, -0.018 * K, 150 * s, 0.6), (0.12, h * 0.7, w * 1.4, 0.034 * K, -50 * s, 0.6), (0.30, h * 0.5, w * 1.5, 0.040 * K, -70 * s, 0.5),
                       (0.55, h * 0.35, w * 1.6, -0.020 * K, 30 * s, 0.5)])
    it = [(0.08, h * 0.9, w, -0.010 * K, 180, 0.75), (0.24, h * 0.6, w * 1.1, 0.016 * K, 200, 0.6)]
    if stack:
        it += [(0.96, h * 1.15, w * 0.9, 0.008 * K, 20, 1.0), (0.83, h * 1.0, w, -0.011 * K, 170, 0.95), (0.69, h * 0.7, w * 1.1, 0.013 * K, -30, 0.75), (0.52, h * 0.45, w * 1.2, -0.014 * K, 90 * s, 0.6)]
    lo = folds(kn, an, it)

    def fn(P):
        return np.where(P[:, 2] > kn[2], up(P), lo(P)) * ramp(hp[2] + 0.02 * K - P[:, 2], -0.01 * K, 0.03 * K)
    return fn
