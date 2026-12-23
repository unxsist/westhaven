"""Furniture and fittings. Every piece is drawn in its own frame: front +x, right +y, standing on z 0."""
import json, math
from contextlib import contextmanager
from pathlib import Path
import numpy as np
from kit import lin, mix, shade, put, prop, rounded, circle, spline, minus, rot, WHITE
from plan import *

PI = math.pi
_pics = None
TRIM = "#f6f4ef"
BOOKS = ["#c8342b", "#22385c", "#e8822e", "#2f7fa8", "#4f8a4b", "#f2b933", "#6d4a31", "#efe6d4", "#7b5aa8", "#1b2430", "#b4552d", "#1e5c78", "#d9c9a8", "#8fb8a0"]


def rect(name):
    global _pics
    if _pics is None:
        _pics = json.loads((Path(__file__).resolve().parents[2] / "Art" / "House" / "pics.json").read_text())
    return _pics[name]


def pic(k, name, w=None, h=None, x=0., mat="Pics", col=WHITE, part=None):
    """Picture from the atlas, upright, facing +x. part (u0,v0,u1,v1) shows a piece of it."""
    u0, v0, u1, v1, pw, ph = rect(name)
    if part:
        a, b, c, d = part; pw *= c - a; ph *= d - b; u0, v0, u1, v1 = u0 + (u1 - u0) * a, v0 + (v1 - v0) * b, u0 + (u1 - u0) * c, v0 + (v1 - v0) * d
    if w is None:
        w = h * pw / ph
    if h is None:
        h = w * ph / pw
    k.picture(w, h, mat, (u0, v0, u1, v1), x, col); return w, h


def flatpic(k, name, x0, x1, y0, y1, z, mat="Pics", col=WHITE):
    u = rect(name); k.plane(x0, x1, y0, y1, z, mat, col, uv=(u[0], u[1], u[2], u[3]))


def framed(k, name, x, y, z, yaw, w=None, h=None, fw=.035, d=.035, col=WALNUT, mount=.05, mat="Wood", part=None):
    """Framed picture on a wall: (x,y,z) is its middle on the wall, yaw where it looks."""
    if mat == "Wood" and sum(lin(col)) > 1.9:
        mat = "Satin"
    with k.at(x, y, z, yaw):
        w, h = pic(k, name, w, h, d * .45, part=part); a, b = w / 2 + mount, h / 2 + mount
        if mount:
            k.boxes([(d * .2, 0, 0)], [(d * .4, 2 * a, 2 * b)], "Plain", "#fbfaf6", .001)
        A, B = a + fw, b + fw
        k.boxes([(d / 2, 0, b + fw / 2), (d / 2, 0, -b - fw / 2), (d / 2, a + fw / 2, 0), (d / 2, -a - fw / 2, 0)], [(d, 2 * A, fw), (d, 2 * A, fw), (d, fw, 2 * b), (d, fw, 2 * b)], mat, col, .005, uvoff=True)
    return 2 * A, 2 * B


# ------------------------------------------------------------------ rooms
def trim(k, x0, x1, y0, y1, z, zc, opens=None, skirt=.12, cove=True, col=TRIM, top=.07):
    """Skirting and a small cornice around a room. opens: side N S W E -> [(a0, a1)] without skirting, None leaves the side out."""
    opens = opens or {}
    for s, ax, n, a0, a1, sg in (("N", "x", y0, x0, x1, 1), ("S", "x", y1, x0, x1, -1), ("W", "y", x0, y0, y1, 1), ("E", "y", x1, y0, y1, -1)):
        o = opens.get(s, ())
        if o is None:
            continue
        for r in minus((a0, a1, 0, 1), [(p[0], p[1], 0, 1) for p in o]):
            if r[1] - r[0] > .03:
                lo, hi = sorted((n, n + sg * .018)); k.ax(ax, r[0], r[1], lo, hi, z, z + skirt, "Satin", col, .006)
                lo, hi = sorted((n, n + sg * .03)); k.ax(ax, r[0], r[1], lo, hi, z, z + .012, "Satin", shade(col, .55), .001)
        if cove and zc:
            lo, hi = sorted((n, n + sg * top)); k.ax(ax, a0, a1, lo, hi, zc - .03, zc, "Plaster", col, .01); lo, hi = sorted((n, n + sg * top * .5)); k.ax(ax, a0, a1, lo, hi, zc - .075, zc - .03, "Plaster", col, .01)


def drape(k, axis, n, a0, a1, z0, z1, col, mat="Fabric", fold=.15, amp=.045, seed=1, gather=1.):
    """Curtain: soft folds, two faces."""
    g = np.random.default_rng(seed); m = max(2, round((a1 - a0) / fold)); s = np.linspace(0, 1, m * 10 + 1); zz = np.array([z0, z0 + .02, z0 + (z1 - z0) * .33, z0 + (z1 - z0) * .66, z1 - .12, z1])
    ph = np.interp(s, np.linspace(0, 1, m + 1), np.cumsum(np.concatenate([[0], g.uniform(.8, 1.2, m)]))); ph = ph / ph[-1] * m * math.tau; am = amp * np.interp(s, np.linspace(0, 1, m + 1), g.uniform(.7, 1.25, m + 1))
    for sg in (1, -1):
        P = np.zeros((len(zz), len(s), 3)); NN = np.zeros_like(P); UV = np.zeros((len(zz), len(s), 2))
        for i, z in enumerate(zz):
            t = (z - z0) / (z1 - z0); f = 1. + .25 * (1 - t) - .3 * max(0, t - .9) * 10; off = am * f * np.sin(ph + .25 * math.sin(3 * t + seed)); a = a0 + (a1 - a0) * s + .012 * np.sin(ph * 2)
            da = np.gradient(a); do = np.gradient(off); L = np.hypot(da, do); na, no = -do / L * sg, da / L * sg
            b = n + off + sg * .004
            P[i] = np.stack([a, b, np.full_like(a, z)], 1) if axis == "x" else np.stack([b, a, np.full_like(a, z)], 1); NN[i] = np.stack([na, no, 0 * a], 1) if axis == "x" else np.stack([no, na, 0 * a], 1)
            UV[i, :, 0] = (a1 - a0) * s * 1.5; UV[i, :, 1] = z
        k.grid(P, NN, UV, mat, col)


def rail(k, axis, n, a0, a1, z, col="#3a3d40", r=.014):
    pts = [(a0, n, z), (a1, n, z)] if axis == "x" else [(n, a0, z), (n, a1, z)]; k.rod(*pts, r, "Metal", col)
    for p in pts:
        k.ball(*p, r * 2, mat="Metal", col=col, n=14, m=8)


def carpet(k, x0, x1, y0, y1, z, col, border=None, mat="Plush", r=.06, b=.09, h=.018):
    k.prism(rounded(x0, x1, y0, y1, r), z, z + h, mat, border or col, b=.007, bottom=False)
    if border:
        k.prism(rounded(x0 + b, x1 - b, y0 + b, y1 - b, r * .6), z + h * .5, z + h + .003, mat, col, b=.003, bottom=False)


def roundrug(k, x, y, r, z, cols, mat="Plush"):
    for i, c in enumerate(cols):
        q = r * (1 - i / len(cols)); k.prism(circle(x, y, q, 64), z, z + .016 + i * .002, mat, c, b=.006 if i == 0 else .002, bottom=False)


# ------------------------------------------------------------------ small things
def books(k, y0, y1, z, hmax=.3, d=.2, x=0., seed=0, lean=True, cols=BOOKS):
    """A row of books on a shelf, backs to +x."""
    g = np.random.default_rng(seed + int((y0 + 50) * 100 + z * 977)); y = y0; C, S, K, M, C2, S2, K2 = [], [], [], [], [], [], []
    while y < y1 - .02:
        w = g.uniform(.018, .05); w = min(w, y1 - y)
        if w < .015:
            break
        h = hmax * g.uniform(.66, .97); dd = d * g.uniform(.78, 1.); c = lin(cols[int(g.integers(len(cols)))]); f = g.uniform(.75, 1.15); C.append((x - d / 2 + dd / 2, y + w / 2, z + h / 2)); S.append((dd, w - .002, h)); K.append([v * f for v in c])
        if g.random() < .6:
            e = lin(("#e9d9a8", "#ffffff", "#d9a441")[int(g.integers(3))])
            for q in ((.82, .012), (.16, .012), (.5, h * .25)) if g.random() < .5 else ((.75, .02),):
                C2.append((x - d / 2 + dd, y + w / 2, z + h * q[0])); S2.append((.0016, w * .7 if q[1] < .03 else w * .35, q[1])); K2.append(e)
        y += w
    if C:
        k.boxes(C, S, "Satin", np.array(K), .003)
    if C2:
        k.boxes(C2, S2, "Satin", np.array(K2), .0)


def stack(k, x, y, z, n=3, yaw=0., seed=0):
    g = np.random.default_rng(seed); h = 0
    for i in range(n):
        t = g.uniform(.02, .04); k.cbox(x, y, z + h + t / 2, g.uniform(.2, .26), g.uniform(.15, .19), t, "Satin", BOOKS[int(g.integers(len(BOOKS)))], .003, yaw=yaw + g.uniform(-.3, .3)); h += t
    return h


def book(k, name, x, y, z, yaw=0., w=.2, flat=True, pitch=1.25):
    """A book with a drawn cover, lying down or standing."""
    u = rect(name); h = w * u[5] / u[4]
    if flat:
        with k.at(x, y, z, yaw):
            k.box(-h / 2, h / 2, -w / 2, w / 2, 0, .022, "Satin", "#f1ead8", .002); t = .0235; k._push("Pics", [(h / 2, -w / 2, t), (h / 2, w / 2, t), (-h / 2, w / 2, t), (-h / 2, -w / 2, t)][::1], np.broadcast_to((0, 0, 1.), (4, 3)), [(u[2], u[1]), (u[0], u[1]), (u[0], u[3]), (u[2], u[3])][::1], WHITE, [(0, 1, 2, 3)], None)
    else:
        with k.at(x, y, z + h / 2 * .98, yaw, pitch=.2):
            k.cbox(0, 0, 0, .025, w, h, "Satin", "#f1ead8", .002); pic(k, name, w, h, .0135)


def vase(k, x, y, z, h=.35, r=.1, col="#e9e2d6", mat="Satin", kind=0):
    prof = [[(0, 0), (.55, 0), (1., .3), (.95, .55), (.45, .85), (.5, 1.), (.42, 1.), (.38, .85), (0, .8)], [(0, 0), (.7, 0), (.8, .02), (1., .7), (.85, 1.), (.78, 1.), (.75, .7), (0, .6)], [(0, 0), (.5, 0), (.6, .3), (.35, .7), (.6, 1.), (.52, 1.), (.28, .7), (0, .6)]][kind % 3]
    k.lathe([(a * r, b * h) for a, b in prof], mat, col, 28, 50., x, y, z)


def pillow(k, x, y, z, s=.45, col=ORANGE, yaw=0., pitch=1.2, roll=0., mat="Fabric", t=.14, piping=None):
    """Scatter cushion, thin along its own z."""
    k.cushion(x, y, z, s, s, t * .5, mat, col, r=t * .24, puff=t * .42, yaw=yaw, pitch=pitch, roll=roll, piping=piping)


def downlight(k, x, y, z, r=.05):
    k.lathe([(r + .016, z), (r + .016, z - .006), (r, z - .008), (r - .004, z - .002)], "Plain", "#d8d6d0", 16, x=x, y=y); k.lathe([(r, z - .003), (0, z - .003)], "Lamp", WARMLAMP, 12, x=x, y=y)


def pendant(k, x, y, z, top, r=.16, col="#22262a", kind="dome", glow_=WARMLAMP, inner="#f1d9a8"):
    """Hanging lamp; z is its lower edge."""
    k.rod((x, y, z + r * .8), (x, y, top), .004, "Plain", "#1c1e20", 6); k.cyl(x, y, top - .025, top, .05, "Metal", "#3a3d40", 20)
    if kind == "dome":
        pr = [(r, 0), (r * .985, r * .25), (r * .82, r * .62), (r * .45, r * .9), (r * .12, r), (r * .1, r * 1.25), (0, r * 1.25)]; k.lathe(pr, "Satin", col, 32, 40, x, y, z); k.lathe([(a * .96, b * .95) for a, b in pr[:5]][::-1], "Satin", inner, 32, 60, x, y, z); k.ball(x, y, z + r * .42, r * .33, mat="Lamp", col=glow_, n=18, m=10)
    elif kind == "globe":
        k.ball(x, y, z + r, r, mat="Lamp", col=glow_, n=28, m=16); k.cyl(x, y, z + r * 1.93, z + r * 2.3, r * .3, "Metal", col, 20)
    elif kind == "drum":
        k.lathe([(r, 0), (r, r * .9)], "Lamp", mix(glow_, "#ffffff", .3), 40, x=x, y=y, z=z); k.lathe([(r, r * .9), (r * .99, 0)], "Lamp", glow_, 40, x=x, y=y, z=z)
        for q in (0, r * .88):
            k.tube([(x + r * math.cos(math.tau * i / 32), y + r * math.sin(math.tau * i / 32), z + q) for i in range(32)], .008, "Metal", col, 6, closed=True)


def floorlamp(k, x, y, z, h=1.6, col=BRASS, shade_="#f4e9d2", r=.2):
    k.cyl(x, y, z, z + .025, .15, "Metal", col, 28); k.rod((x, y, z + .02), (x, y, z + h), .011, "Metal", col); k.lathe([(r, 0), (r * .72, r * 1.15)], "Lamp", mix(shade_, WARMLAMP, .6), 36, x=x, y=y, z=z + h - .06)
    k.lathe([(r * .72, r * 1.15), (r * .995, .0)], "Lamp", WARMLAMP, 36, x=x, y=y, z=z + h - .06); k.ball(x, y, z + h + .08, .045, mat="Lamp", col=WARMLAMP, n=14, m=8)


def switch(k, x, y, z, yaw):
    with k.at(x, y, z, yaw):
        k.cbox(.006, 0, 0, .012, .085, .085, "Satin", "#fbfaf7", .003); k.cbox(.013, 0, 0, .006, .05, .05, "Satin", "#ffffff", .002)


# ------------------------------------------------------------------ seats and tables
def sofa_unit(k, w, d=1.02, col="#cdbfa8", back=True, sh=.44, mat="Fabric", piping=True, split=1):
    p = shade(col, .72) if piping else None
    k.cushion(0, 0, .21, d - .02, w, .2, mat, col, .04, .004); k.boxes([(sx * (d / 2 - .12), sy * (w / 2 - .1), .055) for sx in (-1, 1) for sy in (-1, 1)], [(.05, .05, .11)], "Wood", WALNUT, .006)
    for i in range(split):
        u = w / split; k.cushion(.07, -w / 2 + (i + .5) * u, sh - .06, d - .2, u - .012, .19, mat, shade(col, 1.04), .06, .028, piping=p)
    if back:
        k.cushion(-d / 2 + .1, 0, .46, .2, w, .64, mat, col, .06, .008)
        for i in range(split):
            u = w / split; k.cushion(-d / 2 + .28, -w / 2 + (i + .5) * u, sh + .24, .2, u - .03, .44, mat, shade(col, 1.05), .075, .035, pitch=.2, piping=p)


def arm(k, y, d=1.02, col="#cdbfa8", w=.2, h=.62, mat="Fabric", x0=None):
    k.cushion(0, y, h / 2 + .04, d - .01, w, h - .08, mat, col, .05, .006)


def stool(k, h=.68, col="#b4552d", leg=STEEL):
    k.cyl(0, 0, 0, .02, .2, "Metal", leg, 28); k.cyl(0, 0, .02, h - .06, .022, "Metal", leg, 16); k.tube([(.15 * math.cos(math.tau * i / 24), .15 * math.sin(math.tau * i / 24), .24) for i in range(24)], .009, "Metal", leg, 8, closed=True); k.rod((-.15, 0, .24), (.15, 0, .24), .007, "Metal", leg)
    k.lathe([(0, h - .07), (.17, h - .065), (.19, h - .03), (.175, h), (.1, h + .008), (0, h + .004)], "Leather", col, 32, 60); k.tube([(.165 * math.cos(a), .165 * math.sin(a), h + .13 + .02 * math.cos(a)) for a in np.linspace(PI * .6, PI * 1.4, 12)], .035, "Leather", col, 10)
    for a in (PI * .72, PI * 1.28):
        k.rod((.15 * math.cos(a), .15 * math.sin(a), h - .03), (.165 * math.cos(a), .165 * math.sin(a), h + .12), .008, "Metal", leg)


def chair(k, col="#3f6f86", wood=OAK, seat="Fabric"):
    """Dining chair with a curved shell back."""
    for sx, sy in ((.19, .19), (.19, -.19), (-.2, .18), (-.2, -.18)):
        k.tube([(sx * 1.08, sy * 1.1, 0), (sx * .9, sy * .9, .43)], .016, "Wood", wood, 10, r1=.021)
    k.cushion(.01, 0, .45, .44, .46, .07, seat, col, .03, .012); a = np.linspace(-1.05, 1.05, 15); r = .235
    for f in (0, 1):
        P = np.array([[(.02 - (r + .03 * (z - .5) + f * .022) * math.cos(t) * (1. + .1 * (z - .5)), (r + f * .022) * 1. * math.sin(t), z) for t in a] for z in np.linspace(.5, .5 + .33, 6)]); P[-1, :, 2] -= .05 * np.abs(a) ** 2; NN = np.array([[(math.cos(t) * (1 if not f else -1), -math.sin(t) * (1 if not f else -1), .0) for t in a]] * 6); k.grid(P, NN, np.stack([P[..., 1], P[..., 2]], -1), seat, col)
    rim = [(.02 - (r + .03 * .33 + .011) * math.cos(t) * 1.033, (r + .011) * math.sin(t), .83 - .05 * t * t) for t in a]; k.tube([(rim[0][0], rim[0][1], .5), *rim, (rim[-1][0], rim[-1][1], .5)], .013, seat, shade(col, .85), 8)


def table(k, sx, sy, h=.75, top="Wood", col=OAK, leg="#2a2d30", th=.04, style="legs", r=.05):
    k.prism(rounded(-sx / 2, sx / 2, -sy / 2, sy / 2, min(r, sx / 2 - .01, sy / 2 - .01)), h - th, h, top, col, b=.006)
    if style == "legs":
        for a in (-1, 1):
            for b in (-1, 1):
                k.tube([(a * (sx / 2 - .08), b * (sy / 2 - .08), 0), (a * (sx / 2 - .12), b * (sy / 2 - .12), h - th)], .018, "Metal", leg, 12, r1=.024)
    elif style == "trestle":
        for a in (-1, 1):
            x = a * (sx / 2 - .45); k.cbox(x, 0, .03, .09, sy - .2, .06, "Wood", shade(col, .8), .01); k.cbox(x, 0, h - th - .03, .09, sy - .24, .06, "Wood", shade(col, .8), .01); k.cbox(x, .12, h / 2, .07, .09, h - .16, "Wood", shade(col, .85), .01, roll=.2); k.cbox(x, -.12, h / 2, .07, .09, h - .16, "Wood", shade(col, .85), .01, roll=-.2)
        k.cbox(0, 0, .2, sx - .9, .06, .08, "Wood", shade(col, .8), .01)


def beanbag(k, x, y, z, yaw=0., r=.48, col="#2f7fa8", seed=1):
    """Squashed drop with a dent where he sits."""
    n, m = 30, 16; g = np.random.default_rng(seed); th = np.linspace(0, math.tau, n + 1); P = []
    for i in range(m + 1):
        t = i / m; rr = r * (.55 + .48 * math.sin(PI * min(1., t * 1.15 + .12))) if t < .97 else .03; rr = r * math.sqrt(max(1e-4, 1 - (t * 1.02 - .35) ** 2 / .46)) if t < 1 else .02; zz = .78 * r * 1.9 * t ** 1.15 * .62
        ring = []
        for a in th:
            w = 1 + .03 * math.sin(a * 5 + t * 6 + seed) + .02 * math.sin(a * 9 - t * 4); lift = (.16 * max(0, -math.cos(a)) - .13 * max(0, math.cos(a))) * t * t * r * 2; ring.append((rr * w * math.cos(a) - .12 * r * t, rr * w * math.sin(a), zz + lift))
        P.append(ring)
    P = np.array(P); P[-1] = P[-2].mean(0) + (0, 0, .004); P[:, -1] = P[:, 0]; du = np.gradient(P, axis=1); dv = np.gradient(P, axis=0); du[:, 0] = du[:, -1] = (P[:, 1] - P[:, -2]) / 2; N = np.cross(dv, du); c = P.mean((0, 1)); N *= np.sign(((P - c) * N).sum(-1))[..., None]; N /= np.maximum(1e-9, np.linalg.norm(N, axis=-1))[..., None]
    with k.at(x, y, z, yaw):
        k.grid(P, N, np.stack([np.repeat((th * r)[None], m + 1, 0), np.repeat(np.linspace(0, r * 2, m + 1)[:, None], n + 1, 1)], -1), "Fabric", col)
        for a in np.linspace(0, math.tau, 7)[:-1]:
            i = int(round(a / math.tau * n)); k.tube(P[1:, i] + N[1:, i] * .002, .006, "Fabric", shade(col, .7), 5)


# ------------------------------------------------------------------ big pieces
def shelving(k, w, h, d=.34, cols=4, rows=5, mat="Wood", col=OAK, back=WALL, t=.03, light=False, plinth=.08):
    """Open cabinet against a wall: back at x 0, opening to +x. Returns the cells (y0, y1, z)."""
    cells = []; k.box(0, .012, -w / 2, w / 2, 0, h, "Plain", back, .0); k.box(.0, d - .02, -w / 2, w / 2, 0, plinth, mat, shade(col, .7), .004)
    for i in range(cols + 1):
        y = -w / 2 + (w - t) * i / cols; k.box(.0, d, y, y + t, plinth, h, mat, col, .004, rnd=True)
    for j in range(rows + 1):
        z = plinth + (h - plinth - t) * j / rows; k.box(.0, d - .004, -w / 2 + t, w / 2 - t, z, z + t, mat, col, .003, rnd=True)
        if light and j:
            for i in range(cols):
                y0 = -w / 2 + (w - t) * i / cols + t; k.box(.02, .035, y0 + .03, y0 + (w - t) / cols - t - .03, z - .012, z - .001, "Strip", WARMLAMP, .001)
        if j < rows:
            for i in range(cols):
                y0 = -w / 2 + (w - t) * i / cols + t; cells.append((y0 + .02, y0 + (w - t) / cols - t - .02, z + t))
    return cells


def cabinet(k, w, h, d, doors=2, col="#f1ede4", mat="Satin", z=0., plinth=.1, handle="line", top=None, hc="#4a4d50", drawers=0, gap=.004):
    """Closed unit: back at x 0, doors to +x. drawers: number of drawers per field instead of doors."""
    k.box(0, d - .022, -w / 2, w / 2, z + plinth, z + h, mat, shade(col, .8), .003)
    if plinth:
        k.box(.0, d - .08, -w / 2 + .01, w / 2 - .01, z, z + plinth, "Plain", "#2c2e30", .002)
    f = w / doors; C, S, H, T = [], [], [], []
    for i in range(doors):
        y = -w / 2 + (i + .5) * f; n = drawers or 1; hh = (h - plinth) / n
        for j in range(n):
            zz = z + plinth + (j + .5) * hh; C.append((d - .011, y, zz)); S.append((.022, f - gap, hh - gap))
            if handle == "line":
                if drawers:
                    H.append((d + .012, y, zz + hh / 2 - .05)); T.append((.012, f * .55, .012))
                else:
                    H.append((d + .012, y + (f / 2 - .05) * (1 if i % 2 == 0 else -1), zz)); T.append((.012, .012, min(.5, hh * .4)))
            elif handle == "knob":
                k.ball(d + .016, y + (0 if drawers else (f / 2 - .05) * (1 if i % 2 == 0 else -1)), zz + (hh * .3 if drawers else 0), .016, mat="Metal", col=hc, n=12, m=8)
    k.boxes(C, S, mat, col, .004, uvoff=True, grain=False if mat != "Wood" else None)
    if H:
        k.boxes(H, T, "Metal", hc, .004)
    if top:
        k.box(-.005, d + .02, -w / 2 - .01, w / 2 + .01, z + h, z + h + .03, *top, .005)


def mirror(k, w, h, z, fw=.03, col=BRASS, r=None):
    if r:
        with k.at(0, 0, z):
            k.plate(circle(0, 0, r, 64), .012, "Chrome", "#e9eef0", .012, .002); k.tube([(.014, r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, math.tau, 65)[:-1]], fw / 2, "Metal", col, 10, closed=True)
        return
    k.box(.006, .014, -w / 2, w / 2, z, z + h, "Chrome", "#e9eef0", .001); k.boxes([(.012, 0, z + h + fw / 2), (.012, 0, z - fw / 2), (.012, w / 2 + fw / 2, z + h / 2), (.012, -w / 2 - fw / 2, z + h / 2)], [(.03, w + 2 * fw, fw), (.03, w + 2 * fw, fw), (.03, fw, h), (.03, fw, h)], "Metal", col, .004)


def upright(k, y, poly, th, mat, col, b=.004):
    """Side panel: polygon of (x,z) standing at this y."""
    with k.at(0, y, 0, PI / 2):
        k.plate([(-a, c) for a, c in poly], th, mat, col, b=b)


def piano(k, col="#0b0c0e"):
    """Grand piano; the player sits on +x and looks to -x. Bass side +y."""
    W = .76; poly = [(.2, W), (.2, -W), (-.35, -W), *[tuple(p) for p in spline([(-.35, -W), (-.75, -.68), (-1.05, -.36), (-1.4, -.1), (-1.72, .12), (-1.84, .42), (-1.7, .7), (-1.5, W)], 5)[1:]]]
    k.prism(poly, .62, .88, "Gloss", col, b=.01); ring = poly + [poly[0]]; pts = []
    for a, b in zip(ring, ring[1:]):
        n = max(1, int(math.hypot(b[0] - a[0], b[1] - a[1]) / .15)); pts += [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n, .0) for i in range(n)]
    pts.append(pts[0]); k.sweep([(-.028, .86), (-.028, 1.0), (.0, 1.0), (.0, .86)], pts, "Gloss", col); k.sweep([(0, .86), (0, 1.0), (-.028, 1.0), (-.028, .86)], pts, "Gloss", col, flip=True)
    inner = [(x * .965 - .03, y * .95) for x, y in poly if x < .1]; k.prism(inner + [(0.0, W * .95), (0.0, -W * .95)][::1] if 0 else [(-.02, W * .94), (-.02, -W * .94), *inner[1:]], .87, .9, "Metal", "#b88a3c", bottom=False)
    C, S, K = [], [], []                                                                                # strings and hammers
    for i in range(46):
        y = W * .88 - i * W * 1.76 / 45; L = 1.55 - (i / 45) ** .7 * 1.15; C.append((-.12 - L / 2, y, .925)); S.append((L, .0022, .0022)); K.append(lin("#d9dde0"))
    k.boxes(C, S, "Metal", np.array(K), 0); k.box(-.14, -.1, -W * .92, W * .92, .9, .95, "Fabric", "#8a2f28", .006)
    for b in (-.5, -.2, .1, .4):
        k.cbox(-.7, b, .935, .9 if abs(b) < .3 else .6, .035, .03, "Metal", "#b88a3c", .006)
    # keys
    k.box(.2, .42, -W, W, .62, .68, "Gloss", col, .01); k.box(.16, .2, -W, W, .68, .9, "Gloss", col, .006)
    for s in (-1, 1):
        k.box(.16, .42, s * W - (.1 if s > 0 else 0), s * W + (.1 if s < 0 else 0), .66, .76, "Gloss", col, .012)
    n = 52; kw = 1.3 / n; C = [(.285, -.65 + (i + .5) * kw, .705) for i in range(n)]; k.boxes(C, [(.17, kw - .0012, .02)], "Satin", "#fbfaf4", .002); blk = [i for i in range(n - 1) if (i % 7) in (0, 1, 3, 4, 5)]; k.boxes([(.25, -.65 + (i + 1) * kw, .722) for i in blk], [(.1, .013, .02)], "Satin", "#0c0d0f", .002)
    k.box(.195, .2, -.64, .64, .71, .725, "Fabric", "#8a2f28", .001)
    with k.at(.06, 0, 1.0, 0, pitch=.32):                                                                 # music desk
        k.box(-.012, .004, -.42, .42, 0, .26, "Gloss", col, .006); k.box(0, .03, -.42, .42, 0, .015, "Gloss", col, .003)
        with k.at(.008, 0, .15):
            pic(k, "music", .36)
    with k.at(0, W, 1.0, 0, roll=-.62):                                                                   # lid, hinged on the bass side
        k.prism([(x - .02 if x > 0 else x, y - W) for x, y in poly], .0, .022, "Gloss", col, b=.004)
    k.rod((-.75, -.6, .9), (-.72, -.36, 1.0 + (W + .36) * math.tan(.62) * .98), .009, "Metal", BRASS)
    for x, y in ((.02, .6), (.02, -.6), (-1.45, .35)):
        k.lathe([(0, 0), (.02, 0), (.03, .02), (.03, .045), (.028, .05), (.045, .07), (.05, .1), (.06, .4), (.075, .6), (.075, .63)], "Gloss", col, 20, 40, x, y); k.cyl(x, y, 0, .05, .032, "Metal", BRASS, 16)
    k.cbox(-.15, 0, .36, .06, .28, .5, "Gloss", col, .01); k.cbox(-.13, 0, .12, .14, .32, .07, "Gloss", col, .01)
    for y in (-.08, 0, .08):
        k.cbox(-.02, y, .07, .13, .035, .014, "Metal", BRASS, .005)


def bench(k, w=.75, d=.36, h=.48, col="#0b0c0e", seat="#14161a"):
    k.boxes([(a * (d / 2 - .04), b * (w / 2 - .04), h / 2 - .04) for a in (-1, 1) for b in (-1, 1)], [(.05, .05, h - .08)], "Gloss", col, .006); k.box(-d / 2, d / 2, -w / 2, w / 2, h - .12, h - .06, "Gloss", col, .006); k.cushion(0, 0, h - .02, d, w, .08, "Leather", seat, .03, .01)


def arcade(k, i, col, trimc):
    """Upright cabinet .74 wide, .86 deep, 1.86 high; the player stands at +x."""
    side = [(-.42, 0), (.36, 0), (.36, .12), (.3, .16), (.3, .78), (.44, .92), (.44, 1.0), (.3, 1.04), (.12, 1.62), (.3, 1.7), (.3, 1.9), (-.42, 1.9)]
    for s in (-1, 1):
        upright(k, s * .36, side, .025, "Satin", col); pts = [(a, s * .36, b) for a, b in side]; k.tube(pts, .008, "Neon", trimc, 6, closed=True)
        with k.at(-.15, s * .3735, .93, s * PI / 2):
            pic(k, "side%d" % i, None, 1.)
    k.box(-.4, .28, -.35, .35, .02, .78, "Satin", shade(col, .7), .004); k.box(-.42, -.1, -.35, .35, .78, 1.9, "Satin", "#15171b", .004)
    with k.at(.302 - .002, 0, 0):                                                                         # coin door, plain: no money, just a light
        k.box(-.02, .004, -.16, .16, .2, .52, "Metal", "#3a3d42", .006); k.box(.0, .008, -.05, .05, .3, .42, "Neon", trimc, .004)
    k.cbox(.365, 0, .95, .24, .695, .03, "Plain", "#1a1c21", .004, pitch=-.26); k.box(.27, .44, -.347, .347, .82, .92, "Satin", shade(col, .6), .006)
    with k.at(.365, 0, .965, pitch=-.26):
        k.cyl(0, .17, 0, .012, .045, "Plain", "#2a2d33", 20); k.rod((0, .17, 0), (.0, .17, .085), .007, "Metal", STEEL); k.ball(0, .17, .1, .024, mat="Gloss", col="#e0392c", n=16, m=10)
        for q, c in enumerate(("#f5cf3a", "#39a6e8", "#5cc46a", "#e0392c", "#ffffff", "#ef8a2a")):
            k.cyl(-.03 + .06 * (q // 3), -.06 - .07 * (q % 3), 0, .02, .022, "Neon", c, 16, b=.005)
    with k.at(.17, 0, 1.33, pitch=.3):
        k.cbox(-.03, 0, 0, .03, .695, .66, "Plain", "#0c0d10", .004); pic(k, "arcade%d" % i, .6, .5, -.006, "PicsGlow"); k.boxes([(-.006, 0, .275), (-.006, 0, -.275), (-.006, .315, 0), (-.006, -.315, 0)], [(.03, .68, .05), (.03, .68, .05), (.03, .05, .55), (.03, .05, .55)], "Plain", "#17191d", .006)
    k.box(.08, .29, -.347, .347, 1.64, 1.7, "Plain", "#17191d", .003)
    with k.at(.295, 0, 1.8):
        pic(k, "marquee%d" % i, .695, .18, 0, "PicsGlow")
    k.box(-.1, .292, -.347, .347, 1.7, 1.9, "Plain", "#17191d", .002)


def pinball(k, col="#5a1fb5", tc="#ffe27a"):
    for x, y in ((.55, .26), (.55, -.26), (-.5, .26), (-.5, -.26)):
        k.cbox(x, y, .38, .05, .05, .76, "Chrome", STEEL, .006)
    with k.at(0, 0, .8, pitch=-.1):
        k.box(-.65, .68, -.33, .33, -.16, .06, "Satin", col, .01); flat_ = [(-.6, .63, -.29, .29)]; k.plane(-.6, .63, -.29, .29, .03, "Neon", "#123a6b"); g = k.rng
        for x, y, r, c in ((-.3, .0, .05, "#e0392c"), (-.2, -.14, .05, "#f5cf3a"), (-.18, .13, .05, "#39a6e8"), (-.42, -.16, .035, "#5cf29a"), (-.42, .16, .035, "#ff8ad1")):
            k.cyl(x, y, .03, .06, r, "Neon", c, 20); k.cyl(x, y, .06, .068, r * 1.15, "Gloss", "#ffffff", 20)
        for s in (-1, 1):
            k.cbox(.42, s * .09, .042, .13, .022, .022, "Gloss", "#e0392c", .008, yaw=-s * .5); k.cbox(.25, s * .22, .045, .2, .012, .03, "Metal", STEEL, .003, yaw=-s * .35)
        for i in range(16):
            k.ball(-.55 + .07 * (i % 8), -.24 + .48 * (i // 8), .035, .009, mat="Neon", col=tc, n=8, m=5)
        for s in (-1, 1):
            k.box(-.65, .68, s * .33 - .015, s * .33 + .015, .05, .075, "Chrome", STEEL, .005)
        k.box(.66, .69, -.34, .34, -.02, .075, "Chrome", STEEL, .008); k.ball(.69, .25, -.04, .02, mat="Gloss", col="#e0392c", n=12, m=8)
    k.box(-.74, -.5, -.36, .36, .86, 1.75, "Satin", col, .01)
    with k.at(-.497, 0, 1.33):
        pic(k, "poster0", .64, .74, 0, "PicsGlow", part=(0, .16, 1, .77))
    k.tube([(-.49, a, b) for a, b in ((-.34, .9), (.34, .9), (.34, 1.73), (-.34, 1.73))], .008, "Neon", tc, 6, closed=True)


def footballtable(k, loose=False):
    """Table football, goals on the short sides (along x); rods along y."""
    L, W = 1.42, .76; k.boxes([(a * (L / 2 - .07), b * (W / 2 - .07), .33) for a in (-1, 1) for b in (-1, 1)], [(.1, .1, .66)], "Wood", "#3a2a20", .01); k.box(-L / 2, L / 2, -W / 2, W / 2, .66, .72, "Wood", "#4a3428", .004)
    for s in (-1, 1):
        k.box(-L / 2, L / 2, s * W / 2 - .02, s * W / 2 + .02, .66, .95, "Wood", "#4a3428", .008); k.box(-L / 2, L / 2, s * W / 2 - .03, s * W / 2 + .03, .95, .965, "Wood", OAK, .005); k.box(s * L / 2 - .02, s * L / 2 + .02, -W / 2, W / 2, .66, .95, "Wood", "#4a3428", .008); k.box(s * L / 2 - .03, s * L / 2 + .03, -W / 2, W / 2, .95, .965, "Wood", OAK, .005); k.cbox(s * (L / 2 - .021), 0, .79, .004, .2, .1, "Plain", "#0b0c0d", .001)
    k.plane(-L / 2 + .02, L / 2 - .02, -W / 2 + .02, W / 2 - .02, .725, "Turf", "#4c9a3a"); z = .7265; li = "#f4f4f0"
    k.box(-.004, .004, -W / 2 + .02, W / 2 - .02, z - .002, z, "Plain", li, 0); k.tube([(.1 * math.cos(a), .1 * math.sin(a), z - .002) for a in np.linspace(0, math.tau, 33)[:-1]], .003, "Plain", li, 4, closed=True)
    for s in (-1, 1):
        for r in ((s * .69, s * .5, -.17, -.164), (s * .69, s * .5, .164, .17), (s * .5, s * .506, -.17, .17)):
            k.box(min(r[0], r[1]), max(r[0], r[1]), r[2], r[3], z - .002, z, "Plain", li, 0)
    if loose:                                                                   # the game turns the rods and moves the ball (samen.py)
        return
    for i, (n, t) in enumerate(((1, 0), (2, 0), (3, 1), (5, 0), (5, 1), (3, 0), (2, 1), (1, 1))):
        x = -L / 2 + .1 + i * (L - .2) / 7; off = k.rng.uniform(-.04, .04); k.rod((x, -W / 2 - .22, .88), (x, W / 2 + .22, .88), .007, "Chrome", STEEL, 10); s = 1 if t else -1; k.tube([(x, s * (W / 2 + .12), .88), (x, s * (W / 2 + .24), .88)], .017, "Plain", "#15171a", 12); c = ("#c8342b", "#2f5fa8")[t]; pit = k.rng.uniform(-.35, .35)
        for j in range(n):
            y = (j - (n - 1) / 2) * (.11 if n == 5 else .2 if n == 3 else .26) + off
            with k.at(x, y, .88, pitch=pit):
                k.cbox(0, 0, -.015, .022, .032, .07, "Gloss", c, .008); k.ball(0, 0, .04, .014, mat="Gloss", col="#f2c29b", n=10, m=6); k.cbox(0, 0, -.08, .016, .024, .06, "Gloss", "#f4f4f4" if t else "#1b2430", .004); k.cbox(.004, 0, -.118, .03, .024, .022, "Gloss", "#15171a", .005)
    k.ball(.13, .08, z + .016, .017, mat="Gloss", col="#f6f4ea", n=12, m=8)


def airhockey(k):
    L, W = 2.3, 1.2; k.prism(rounded(-L / 2 + .25, L / 2 - .25, -W / 2 + .2, W / 2 - .2, .1), 0, .6, "Satin", "#1c2a5a", b=.01); k.prism(rounded(-L / 2, L / 2, -W / 2, W / 2, .2), .6, .78, "Satin", "#1c2a5a", b=.01, top=False); ring = rounded(-L / 2 + .03, L / 2 - .03, -W / 2 + .03, W / 2 - .03, .17, 8)
    k.prism(rounded(-L / 2 + .05, L / 2 - .05, -W / 2 + .05, W / 2 - .05, .15), .7, .74, "Satin", "#f3f7fa", b=0); k.tube([(x, y, .79) for x, y in ring], .035, "Gloss", "#e0392c", 12, closed=True); k.tube([(x * 1.02, y * 1.035, .62) for x, y in ring], .012, "Neon", "#4fd8ff", 6, closed=True)
    for r in (.17, .16):
        k.prism(circle(0, 0, r, 40), .7395, .7415 + (.17 - r) * .05, "Plain", "#2f7fc4" if r == .17 else "#f3f7fa", bottom=False)
    k.box(-.006, .006, -W / 2 + .07, W / 2 - .07, .739, .7418, "Plain", "#e0392c", 0)
    for s, c in ((-1, "#e0392c"), (1, "#2f7fc4")):
        k.cbox(s * (L / 2 - .05), 0, .77, .06, .34, .05, "Plain", "#0b0c0d", .004); k.lathe([(0, 0), (.05, 0), (.05, .025), (.03, .03), (.018, .04), (.016, .07), (.0, .075)], "Gloss", c, 24, 40, s * .7, s * .16, .742)
    k.cyl(.22, -.2, .742, .75, .032, "Gloss", "#22c48a", 24)
    for s in (-1, 1):
        k.rod((0, s * (W / 2 - .01), .78), (0, s * (W / 2 - .01), 1.75), .022, "Metal", "#2a2d30", 12)
    k.box(-.09, .09, -W / 2, W / 2, 1.68, 1.86, "Satin", "#1c2a5a", .015)
    for s in (-1, 1):
        for i, (c, y) in enumerate((("#ff5a3a", -.3), ("#4fd8ff", .3))):
            seven(k, s * .092, y, 1.77, (3, 5)[i], c, s, .1)
    k.box(-.06, .06, -W / 2 + .1, W / 2 - .1, 1.665, 1.68, "Lamp", WARMLAMP, .002)


SEG = {0: "abcdef", 1: "bc", 2: "abged", 3: "abgcd", 4: "fgbc", 5: "afgcd", 6: "afgedc", 7: "abc", 8: "abcdefg", 9: "abfgcd"}


def seven(k, x, y, z, n, col, side=1, h=.1):
    """Glowing digit facing side * x."""
    w = h * .5; t = h * .12; g = dict(a=(0, .5, 1), b=(.5, .25, 0), c=(.5, -.25, 0), d=(0, -.5, 1), e=(-.5, -.25, 0), f=(-.5, .25, 0), g=(0, 0, 1))
    for q in SEG[n]:
        a, b, hz = g[q]; k.cbox(x, y - side * a * w, z + b * h, .004, w if hz else t, t if hz else h * .5, "Neon", col, .001)


def racesim(k):
    """Racing chair with three screens; the driver looks to +x, the chair stands at the origin."""
    fr = "#23262b"
    for s in (-1, 1):
        k.tube([(-.55, s * .3, .04), (1.15, s * .3, .04)], .03, "Metal", fr, 12); k.tube([(.45, s * .3, .05), (.6, s * .3, .7)], .025, "Metal", fr, 12); k.tube([(1.1, s * .3, .05), (1.1, s * .3, 1.15)], .028, "Metal", fr, 12)
    for x in (-.5, .3, 1.1):
        k.tube([(x, -.3, .04), (x, .3, .04)], .025, "Metal", fr, 12)
    k.tube([(.6, -.3, .7), (.6, .3, .7)], .025, "Metal", fr, 12); red, bl = "#c8342b", "#191b1f"
    with k.at(-.15, 0, .16):                                                                              # bucket seat
        k.cushion(.02, 0, .1, .52, .42, .14, "Fabric", bl, .05, .015); k.cushion(-.26, 0, .48, .14, .46, .78, "Fabric", bl, .06, .02, pitch=.2); k.cushion(-.215, 0, .48, .1, .2, .7, "Fabric", red, .04, .02, pitch=.2)
        for s in (-1, 1):
            k.cushion(.04, s * .24, .16, .5, .09, .2, "Leather", red, .04, .01, roll=-s * .12); k.cushion(-.2, s * .24, .52, .18, .09, .5, "Leather", red, .04, .01, pitch=.2); k.cbox(-.28, s * .07, .78, .05, .07, .03, "Plain", "#0b0c0d", .004, pitch=.2)
        k.cushion(-.335, 0, .93, .12, .28, .2, "Fabric", bl, .05, .015, pitch=.2); k.box(-.28, .26, -.2, .2, -.05, .03, "Metal", fr, .006)
    with k.at(.5, 0, .78, pitch=.35):                                                                     # wheel
        k.rod((.16, 0, 0), (.0, 0, 0), .03, "Metal", fr); k.tube([(0, .15 * math.cos(a), .13 * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], .017, "Leather", bl, 12, closed=True); k.cbox(0, 0, 0, .03, .26, .06, "Metal", "#3a3d42", .008); k.cbox(0, 0, -.06, .025, .05, .1, "Metal", "#3a3d42", .006)
        for i, c in enumerate(("#f5cf3a", "#5cc46a", "#39a6e8", "#e0392c")):
            k.cyl(0, 0, 0, .001, .001, "Plain", bl, 6) if 0 else k.ball(-.018, (-.09, -.05, .05, .09)[i], .012, .01, mat="Neon", col=c, n=10, m=6)
        with k.at(.07, 0, .1, PI):
            pic(k, "dials", .2, None, 0, "PicsGlow")
        k.cbox(.085, 0, .1, .02, .22, .14, "Plain", bl, .006)
    for i, y in enumerate((-.12, 0, .12)):
        k.cbox(.98, y, .2, .015, .06, .14, "Metal", STEEL, .005, pitch=.5); k.rod((1.02, y, .05), (.98, y, .2), .008, "Metal", fr)
    k.cyl(.35, .36, .5, .52, .05, "Metal", fr, 16); k.rod((.35, .36, .5), (.33, .36, .68), .01, "Metal", STEEL); k.ball(.33, .36, .7, .025, mat="Gloss", col=bl, n=14, m=8); k.tube([(.42, .3, .5), (.35, .36, .5)], .015, "Metal", fr)
    for i, (a, b) in enumerate(((0., 1 / 3), (1 / 3, 2 / 3), (2 / 3, 1.))):                               # screens, seen by somebody looking to +x: left is -y
        yaw = (i - 1) * .62; cx, cy = 1.2 - abs(i - 1) * .2, (i - 1) * .84
        with k.at(cx, cy, 1.2, PI + yaw):
            k.cbox(-.03, 0, 0, .045, .92, .6, "Plain", "#0d0e11", .008); pic(k, "race", .88, .55, .0, "PicsGlow", part=(a, 0, b, 1)); k.boxes([(.0, 0, .285), (.0, 0, -.285), (0, .45, 0), (0, -.45, 0)], [(.018, .92, .02), (.018, .92, .02), (.018, .02, .59), (.018, .02, .59)], "Plain", "#17191d", .004)
    k.tube([(1.22, -.6, 1.15), (1.24, 0, 1.15), (1.22, .6, 1.15)], .02, "Metal", fr, 10)


def carbed(k, col="#c8342b"):
    """Racing car bed, 2.5 x 1.5 m, nose to +x; the mattress lies between the side panels."""
    L = 2.5; W = 1.46; body = spline([(-1.2, .22), (-1.26, .42), (-1.22, .74), (-1.0, .82), (-.7, .72), (-.35, .6), (.2, .56), (.6, .6), (.95, .58), (1.2, .46), (1.28, .3), (1.22, .18)], 4)
    low = [(1.0, .14), (.98, .3), (.86, .42), (.7, .46), (.54, .42), (.42, .3), (.4, .14), (-.42, .14), (-.44, .3), (-.56, .42), (-.72, .46), (-.88, .42), (-1.0, .3), (-1.02, .14)]
    poly = [tuple(p) for p in body] + low
    for s in (-1, 1):
        upright(k, s * (W / 2 - .05), poly, .1, "Gloss", col, .02)
        for x in (.7, -.72):
            with k.at(x, s * (W / 2 - .04), .25, s * PI / 2):
                k.lathe([(0, -.08), (.2, -.08), (.235, -.06), (.245, 0), (.235, .06), (.2, .075), (.17, .07), (.165, .04), (.0, .03)], "Plain", "#17191c", 36, 40) if 0 else None
                wheel(k, .245, .14)
        with k.at(-.12, s * (W / 2 + .0015), .38, s * PI / 2):
            k.plate(circle(0, 0, .15, 40), .004, "Satin", "#ffffff", .0, .001); pic(k, "seven", .24, .24, .0025, part=(.06, .06, .94, .94)) if 0 else pic(k, "seven", .21, .21, .0028, part=(.15, .15, .85, .85))
        with k.at(-.98, s * (W / 2 + .001), .62, s * PI / 2):
            pic(k, "check", .3, .075, .002)
        k.tube([(a, s * (W / 2 + .004), b - .035) for a, b in body[10:-10]], .008, "Gloss", "#f2b933", 6); k.ball(1.12, s * .5, .42, .1, .13, .07, "Lamp", (1., .9, .7), 18, 10, pitch=-.5)
    nose = [(-W / 2 + .05, 1.1), (W / 2 - .05, 1.1)]
    k.cushion(1.02, 0, .33, .52, W - .16, .34, "Gloss", col, .12, .03); k.cbox(1.18, 0, .17, .24, W - .1, .07, "Gloss", "#17191c", .02); k.cbox(1.275, 0, .33, .03, .62, .12, "Plain", "#111316", .012); k.boxes([(1.285, 0, .3 + i * .03) for i in range(3)], [(.02, .58, .006)], "Metal", STEEL, .002)
    with k.at(1.03, 0, .515, 0, pitch=-.12):
        flatpic(k, "racer", -.07, .07, -.3, .3, .006) if 0 else None
    k.box(-1.24, -1.12, -W / 2 + .06, W / 2 - .06, .15, 1.05, "Gloss", col, .04); k.cushion(-1.1, 0, .8, .08, W - .26, .42, "Leather", "#1c1f24", .035, .02)
    for s in (-1, 1):
        k.cbox(-1.2, s * .5, 1.16, .09, .05, .3, "Gloss", "#17191c", .01)
    k.cushion(-1.22, 0, 1.33, .34, W + .1, .05, "Gloss", col, .022, .004, pitch=-.12)
    for s in (-1, 1):
        k.cbox(-1.22, s * (W / 2 + .05), 1.32, .4, .025, .16, "Gloss", "#f2b933", .008)
    k.box(-1.12, .8, -W / 2 + .1, W / 2 - .1, .15, .34, "Satin", "#2a2d31", .01); k.cushion(-.15, 0, .42, 1.92, W - .26, .18, "Fabric", "#f6f4ee", .06, .01)
    duvet(k, -.5, .78, W - .27, .5, "#2f5fa8", "#f2b933", h=.07, drop=.1); k.cushion(-.82, 0, .58, .42, .72, .12, "Fabric", "#ffffff", .05, .04, pitch=.14)


def wheel(k, r, w, rim="#d9dde0", spokes=5):
    """Wheel around the local x axis, outer face to +x."""
    with k.at(0, 0, 0, 0, pitch=-PI / 2):                                                                  # lathe axis z -> x
        k.lathe([(r * .62, -w / 2), (r * .92, -w / 2), (r, -w * .3), (r, w * .3), (r * .92, w / 2), (r * .7, w / 2), (r * .66, w * .42), (r * .64, 0), (0, 0)], "Plain", "#17191c", 36, 30)
        k.lathe([(r * .7, w * .5), (r * .64, w * .52), (r * .6, w * .42), (r * .58, w * .1)], "Metal", rim, 36, 60); k.cyl(0, 0, 0, w * .42, r * .16, "Metal", rim, 20)
    for i in range(spokes):
        a = math.tau * i / spokes + .3; k.cbox(w * .34, r * .38 * math.cos(a), r * .38 * math.sin(a), w * .12, r * .52, r * .13, "Metal", rim, .006, roll=a)


def duvet(k, x0, x1, w, z, col, back, mat="Fabric", h=.09, fold=True, drop=.2):
    """Blanket over a mattress whose top is at z: soft sheet with wrinkles, hanging over the sides, turned over at the top."""
    d = np.array([1., .66, .33, .08]); ys = np.concatenate([np.full(4, -w / 2 - .02), np.linspace(-w / 2, w / 2, 22), np.full(4, w / 2 + .02)]); dy = np.concatenate([d, np.zeros(22), d[::-1]])
    xs = np.concatenate([np.linspace(x0, x1, 26), np.full(4, x1 + .02)]); dx = np.concatenate([np.zeros(26), d[::-1]]); X, Y = np.meshgrid(xs, ys, indexing="ij"); D = np.maximum(dx[:, None], dy[None, :])
    e = np.clip(1 - (np.abs(Y) / (w / 2 + .021)) ** 8, 0, 1) ** .6 * np.clip((X - x0) / .05, 0, 1) ** .5 * np.clip((x1 + .021 - X) / .05, 0, 1) ** .5
    Z = z + .012 + h * e * (1 + .14 * np.sin(X * 7 + Y * 5) * np.cos(Y * 8 - X * 2)) - drop * D; wav = .012 * D * np.sin((X + Y) * 23); X = X + np.where(dx[:, None] > 0, wav, 0); Y = Y + np.where(dy[None, :] > 0, np.sign(Y) * wav, 0)
    P = np.stack([X, Y, Z], -1); N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1)); N[..., :] *= np.where(N[..., 2:] < -1e-6, -1, 1); side = (dy[None, :] > .1) & (np.abs(N[..., 2]) < 1e-3); out = np.stack([np.zeros_like(Y), np.sign(Y), 0 * Y], -1)
    N = np.where((N * np.stack([X - (x0 + x1) / 2, Y, 0 * Z + .3], -1)).sum(-1, keepdims=True) < 0, -N, N); L = np.linalg.norm(N, axis=-1)[..., None]; N = np.where(L < 1e-9, out, N / np.maximum(1e-9, L))
    k.grid(P, N, np.stack([X + dx[:, None] * drop, Y + np.sign(Y) * dy[None, :] * drop], -1), mat, col)
    if fold:
        k.cushion(x0 + .12, 0, z + h * .9, .32, w + .03, .07, mat, back, .03, .01)


def bed(k, w=1.8, l=2.1, col="#e9e2d6", quilt="#3f6f86", wood=WALNUT, pil=2):
    """Grown-up bed, headboard at x 0, foot to +x."""
    k.cushion(.06, 0, .62, .14, w + .16, 1.1, "Fabric", col, .05, .01)
    for i in range(1, 6):
        k.tube([(.135, -w / 2 - .06 + i * (w + .12) / 6, .12), (.135, -w / 2 - .06 + i * (w + .12) / 6, 1.14)], .006, "Fabric", shade(col, .75), 5)
    k.box(.1, l + .1, -w / 2 - .04, w / 2 + .04, .1, .3, "Wood", wood, .012); k.boxes([(a, b * (w / 2 - .1), .05) for a in (.25, l) for b in (-1, 1)], [(.06, .06, .1)], "Plain", "#222", .005); k.cushion(l / 2 + .12, 0, .4, l - .04, w - .04, .24, "Fabric", "#fbfaf6", .07, .012)
    duvet(k, .78, l + .1, w - .03, .525, quilt, "#fbfaf6", h=.07)
    for i in range(pil):
        y = (i - (pil - 1) / 2) * w / pil; k.cushion(.3, y, .74, .46, w / pil - .1, .16, "Fabric", "#ffffff", .07, .03, pitch=1.15); k.cushion(.5, y * .85, .7, .36, .44, .12, "Fabric", (ORANGE, SEA)[i % 2], .05, .035, pitch=1.1)


def telescope(k, z=1.15, pitch=.25):
    """Brass telescope on a wooden tripod, looking to +x."""
    for a in (.5, PI, -.5):
        k.tube([(0, 0, z - .08), (.42 * math.cos(a) * 1., .42 * math.sin(a), .0)], .018, "Wood", WALNUT, 10, r1=.014); k.ball(.42 * math.cos(a), .42 * math.sin(a), .015, .02, mat="Metal", col=BRASS, n=10, m=6)
    k.tube([(.25 * math.cos(a), .25 * math.sin(a), z * .42) for a in (.5, PI, -.5)], .006, "Metal", BRASS, 6, closed=True); k.cyl(0, 0, z - .1, z - .02, .045, "Metal", BRASS, 20); k.ball(0, 0, z, .04, mat="Metal", col=BRASS, n=16, m=10)
    with k.at(0, 0, z + .05, pitch=pitch):
        with k.at(0, 0, 0, pitch=-PI / 2):
            k.lathe([(0, -.42), (.018, -.42), (.022, -.36), (.018, -.35), (.018, -.3), (.03, -.3), (.032, -.1), (.042, -.1), (.044, .3), (.058, .31), (.06, .42), (.052, .42), (.05, .34), (0, .33)], "Metal", BRASS, 28, 30)
            for q in (-.1, .12, .28):
                k.lathe([(.046, q), (.049, q + .004), (.049, q + .02), (.046, q + .024)], "Metal", "#8a6a2c", 28)
        k.rod((-.05, .0, .055), (.14, .0, .055), .009, "Metal", BRASS)


def rocketlamp(k, h=1.5):
    """Floor lamp in the shape of a rocket; the belly glows."""
    s = h / 1.5; r = .2 * s
    k.lathe([(0, .3 * s), (r * .7, .3 * s), (r * .95, .5 * s), (r, .75 * s), (r * .88, 1.02 * s)], "Lamp", (1., .86, .62), 36, 50); k.lathe([(r * .9, 1.02 * s), (r * .72, 1.2 * s), (r * .36, 1.4 * s), (.012, 1.5 * s), (0, 1.5 * s)], "Gloss", "#c8342b", 36, 50); k.lathe([(r * .55, .22 * s), (r * .74, .3 * s), (r * .72, .31 * s), (0, .31 * s)], "Gloss", "#2a2d31", 36)
    for q in (.5, 1.02):
        k.lathe([(r * (.955 if q < .6 else .89), (q - .015) * s), (r * (.985 if q < .6 else .92), q * s), (r * (.955 if q < .6 else .88), (q + .015) * s)], "Metal", STEEL, 36)
    for i in range(3):
        with k.at(0, 0, 0, math.tau * i / 3 + .3):
            upright(k, 0, [(r * .7, .62 * s), (r * .9, .34 * s), (r * .6, .3 * s), (r * 1.0, .02), (r * 1.9, 0), (r * 1.75, .22 * s), (r * 1.2, .45 * s)], .03, "Gloss", "#c8342b", .006)
    for i in range(3):
        a = math.tau * (i + .5) / 3 + .3
        with k.at(r * .965 * math.cos(a), r * .965 * math.sin(a), .76 * s, a):
            k.plate(circle(0, 0, .055 * s, 28), .02, "Metal", STEEL, .006, .004); k.plate(circle(0, 0, .04 * s, 28), .006, "Lamp", (.4, .75, 1.), .018, .001)
    k.lathe([(.0, .04), (r * .34, .12 * s), (r * .42, .22 * s)], "Lamp", (1., .42, .08), 20, 60)


def plant(k, name, x, y, z, r=.2, h=.4, scale=1., col="#e9e2d6", mat="Satin", yaw=0.):
    k.lathe([(0, 0), (r * .78, 0), (r * .8, .01), (r, h - .015), (r, h), (r - .025, h), (r - .03, h - .04), (0, h - .04)], mat, col, 32, 40, x, y, z); k.lathe([(r - .027, h - .035), (0, h - .02)], "Rock", "#3b2c20", 18, 40, x, y, z); put(k, name, x, y, z + h - .04, yaw, scale)


# ------------------------------------------------------------------ the aquarium
def fish(k, cx, cy, z, rad, phase, L=.2, col=ORANGE, col2="#ffffff", speed=1, tall=.45, seed=0, flatten=.35):
    """Fish that swims its own ring: aux carries the middle of the ring (local to the piece), the phase and the radius. rad 0 stays."""
    n, m = 12, 9; a = phase; px, py = cx + rad * math.cos(a), cy + rad * flatten * math.sin(a); t = np.linspace(0, 1, m); th = np.linspace(0, math.tau, n + 1)
    prof = np.sin(np.clip(t * 1.06, 0, 1) ** .72 * PI) * .5 * tall; prof = np.maximum(prof, .035 * (t > .02)); yaw = math.atan2(flatten * math.cos(a), -math.sin(a))
    with k.at(px, py, z, yaw):
        P = np.stack([np.repeat(((.5 - t) * L)[:, None], n + 1, 1), np.outer(prof, np.cos(th)) * L * .42, np.outer(prof, np.sin(th)) * L], -1); N = np.stack([np.repeat((t - .5)[:, None], n + 1, 1) * -.9, np.repeat(np.cos(th)[None], m, 0) * 2, np.repeat(np.sin(th)[None], m, 0)], -1); N /= np.linalg.norm(N, axis=-1)[..., None]
        C = np.broadcast_to(np.array(lin(col)), P.shape).copy(); band = ((t > .22) & (t < .34)) | ((t > .56) & (t < .68)); C[band] = lin(col2); C *= (1 + .25 * np.repeat(np.sin(th)[None], m, 0))[..., None] * .9; aux = (cx, cy, a, rad); k.grid(P, N, np.zeros(P.shape[:2] + (2,)), "Fish", np.clip(C, 0, 1), aux=aux)
        for sh in ([(-.42, 0), (-.72, .26), (-.62, 0), (-.72, -.26)], [(.2, tall * .44), (-.02, tall * .78), (-.26, tall * .3)], [(.05, -tall * .44), (-.12, -tall * .7), (-.22, -tall * .3)]):
            p = np.array([(x * L, 0, zz * L) for x, zz in sh]); tri = [(0, 1, 2), (0, 2, 3)] if len(sh) == 4 else [(0, 1, 2)]
            for s in (-1, 1):
                k._push("Fish", p + (0, s * .0015, 0), np.broadcast_to((0, s, 0.), p.shape), np.zeros((len(p), 2)), lin(shade(col, .8)), None, tri, aux)
        for s in (-1, 1):
            k.ball(.31 * L, s * .075 * L, .05 * L, .035 * L, mat="Fish", col="#0b0c0d", n=8, m=5, aux=aux)


def coral(k, x, y, z, h=.4, kind=0, col="#e86a5c", seed=1):
    g = np.random.default_rng(seed)
    if kind == 0:                                                                                          # branches
        def br(p, d, l, r, lv):
            q = p + d * l; k.tube([p, (p + q) / 2 + g.normal(0, l * .05, 3), q], r, "Plain", col, 7, r1=r * .65)
            if lv:
                for _ in range(int(g.integers(2, 4))):
                    e = d + g.normal(0, .5, 3); e[2] = abs(e[2]) * .7 + .35; br(q, e / np.linalg.norm(e), l * .68, r * .65, lv - 1)
            else:
                k.ball(*q, r * .72, mat="Plain", col=mix(col, "#ffffff", .4), n=8, m=5)
        for _ in range(3):
            d = np.array([g.normal(0, .3), g.normal(0, .3), 1.]); br(np.array([x, y, z]) + g.normal(0, .03, 3) * (1, 1, 0), d / np.linalg.norm(d), h * .38, h * .05, 3)
    elif kind == 1:                                                                                        # brain
        k.ball(x, y, z + h * .2, h * .55, h * .5, h * .42, "Rock", col, 28, 14, z0=-.4)
    elif kind == 2:                                                                                        # tubes
        for i in range(7):
            a, r = g.uniform(0, 6.3), g.uniform(.0, h * .3); H = h * g.uniform(.45, 1.); q = h * g.uniform(.06, .11); k.lathe([(q * .7, 0), (q, H), (q * .72, H), (q * .6, H * .8), (0, H * .75)], "Plain", shade(col, g.uniform(.8, 1.15)), 14, 40, x + r * math.cos(a), y + r * math.sin(a), z)
    else:                                                                                                  # weed
        for i in range(9):
            a, r = g.uniform(0, 6.3), g.uniform(0, .12); H = h * g.uniform(.6, 1.1); t = np.linspace(0, 1, 9); ph = g.uniform(0, 6); p = np.stack([x + r * math.cos(a) + .05 * H * np.sin(t * 7 + ph), y + r * math.sin(a) + .04 * H * np.cos(t * 6 + ph), z + t * H], 1); k.tube(p, np.maximum(.002, .013 * (1 - t * .75)), "Leaf", shade(col, g.uniform(.7, 1.25)), 5)


def bike(k, r=.28, col="#2f7fa8"):
    """Child's bicycle along x, leaning on its stand."""
    for x in (-.42, .42):
        with k.at(x, 0, r, PI / 2):
            k.tube([(0, (r - .025) * math.cos(a), (r - .025) * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], .024, "Plain", "#17191c", 10, closed=True); k.tube([(0, (r - .05) * math.cos(a), (r - .05) * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], .009, "Chrome", STEEL, 6, closed=True)
            for i in range(14):
                a = math.tau * i / 14; k.rod((.015 * (-1) ** i, 0, 0), (0, (r - .05) * math.cos(a), (r - .05) * math.sin(a)), .0016, "Metal", STEEL, 4)
            k.rod((-.04, 0, 0), (.04, 0, 0), .02, "Metal", STEEL, 10)
    f = lambda *p: k.tube(p, .017, "Gloss", col, 10)
    f((-.42, 0, r), (-.05, 0, r)); f((-.42, 0, r), (-.16, 0, .58)); f((-.05, 0, r), (-.18, 0, .64)); f((-.05, 0, r), (.3, 0, .62)); f((-.15, 0, .55), (.28, 0, .68)); f((.27, 0, .72), (.42, 0, r)); k.tube([(.27, 0, .7), (.24, 0, .82)], .014, "Metal", STEEL)
    k.tube([(.16, -.24, .84), (.24, -.12, .86), (.24, .12, .86), (.16, .24, .84)], .011, "Metal", STEEL, 8); [k.tube([(.16, s * .24, .84), (.1, s * .27, .835)], .017, "Plain", "#e0392c", 8) for s in (-1, 1)]; k.cushion(-.19, 0, .68, .22, .13, .05, "Leather", "#17191c", .022, .008); k.cyl(-.05, 0, 0, .001, .001, "Plain", "#000", 6) if 0 else None
    with k.at(-.05, .03, r, PI / 2):
        wheel(k, .07, .012, spokes=4)
    for s in (-1, 1):
        k.rod((-.05, s * .05, r), (-.05 + s * .1, s * .05, r - s * .05), .009, "Metal", STEEL, 6); k.cbox(-.05 + s * .1, s * .09, r - s * .05, .08, .06, .018, "Plain", "#17191c", .004)
    k.rod((-.2, .03, r - .02), (-.24, .2, .01), .009, "Metal", STEEL, 6)
