"""Two boats of our own: the sailing yacht and the ferry. Used by build.py. Game axes, metres; z=0 is the water.
Each has a hull that takes the paint of the garage (SailHull, FerryHull: one material) and a second piece with everything else."""
import math
import sys
from maker import *
from hall import on_wall, star_outline, NAVY_, YEL, RED_, STEEL_

WHITE_, TEAK, INK, ROPE = "#f7f9fa", "#d9a55f", "#131a24", "#efe6d2"


def skin(p, G, mat, col, ref, smooth=True, two=False):
    """A sheet that shows its outside: away from the point (or the points, one for each row) `ref`."""
    G = np.asarray(G, float)
    n = np.cross(G[1:, :-1] - G[:-1, :-1], G[:-1, 1:] - G[:-1, :-1])
    c = (G[1:, 1:] + G[:-1, :-1]) * .5
    ref = np.asarray(ref, float)
    if ref.ndim == 2: ref = ((ref[1:] + ref[:-1]) * .5)[:, None, :]
    p.sheet(G, mat, col, flip=float(np.sum(n * (c - ref))) < 0, smooth=smooth, two=two)


class Hull:
    """A round hull: half its width, its deck and its bottom along the length, and points of it at any height."""
    def __init__(self, x0, x1, wide, top, low, rake, full=1.1, n=41):
        self.x0, self.x1, self.wide, self.top, self.low, self.rake, self.full = x0, x1, wide, top, low, rake, full
        self.T = [1 - (1 - k / (n - 1)) ** 1.35 for k in range(n)]

    def x(self, t, z):
        """The bow leans forward: further out at the deck than at the water."""
        return self.x0 + (self.x1 - self.x0) * t - self.rake * max(0., t - .55) / .45 * (1 - (z - self.low(t)) / max(.05, self.top(t) - self.low(t)))

    def side(self, t, z):
        b, h = self.low(t), self.top(t)
        s = min(1., max(0., (z - b) / max(.02, h - b)))
        a = math.acos(max(-1., min(1., 1 - s ** (1 / self.full))))
        return self.wide(t) * math.sin(a) ** .8

    def at(self, t, z, s, out=0.):
        return (self.x(t, z), s * (self.side(t, z) + out), z)

    def band(self, p, z0, z1, mat, col, rows=6, out=0., t0=0., t1=1.):
        """Everything between two heights, on both sides. None: the bottom or the deck."""
        for s in (-1, 1):
            G, ref = [], []
            for t in [v for v in self.T if t0 <= v <= t1]:
                b, h = self.low(t), self.top(t)
                lo = b if z0 is None else min(h, max(b, z0(t) if callable(z0) else z0))
                hi = h if z1 is None else min(h, max(b, z1(t) if callable(z1) else z1))
                G.append([self.at(t, lo + (hi - lo) * k / rows, s, out) for k in range(rows + 1)])
                ref.append((self.x(t, h) - .01, 0., (b + h) * .5 + .3))
            skin(p, G, mat, col, ref)

    def stern(self, p, mat, col, z0=None, z1=None):
        b, h = self.low(0), self.top(0)
        lo, hi = b if z0 is None else z0, h if z1 is None else z1
        G = [[self.at(0, lo + (hi - lo) * k / 12, s) for k in range(13)] for s in (-1, 1)]
        skin(p, G, mat, col, (self.x0 + 2, 0, 0), smooth=False)

    def rail(self, z, inset=0., t0=0., t1=1.):
        return [[(self.x(t, self.top(t)), s * max(0., self.wide(t) - inset), self.top(t) + z) for t in self.T if t0 <= t <= t1] for s in (-1, 1)]


def tee(p, a, b, r, mat, col, seg=10): p.cyl(a, b, r, mat, col, seg)


def ringbuoy(p, at, axis, r=.36, col="#ff5a1f"):
    """A life ring on a wall, looking along the axis x or y."""
    n = 32
    for k in range(8):
        q = [2 * PI * (k + j / 5) / 8 for j in range(6)]
        pts = [(at[0], at[1] + r * math.cos(a), at[2] + r * math.sin(a)) if axis == "x" else (at[0] + r * math.cos(a), at[1], at[2] + r * math.sin(a)) for a in q]
        p.pipe(pts, .075 if r > .3 else .05, "gloss", col if k % 2 else "#ffffff", 10, caps=False)


def flag(p, root, size, back=-1, col=NAVY_, wave=.05):
    """Our own flag, blue with the star, blown to the stern."""
    w, h = size
    G = [[(root[0] + back * w * i / 12, root[1] + wave * math.sin(i / 12 * 5.5) * (i / 12) ** .6 * 2, root[2] + h * j / 2) for i in range(13)] for j in range(3)]
    p.sheet(np.array(G), "fabric", col, two=True)
    for s in (-1, 1):
        o = star_outline(0, 0, h * .33, PI / 2)
        on_wall(p, o, (root[0] + back * w * .42, root[1] + wave * 1.4 + s * .035, root[2] + h * .5), (s * 1., 0, 0), (0, 0, 1), .01, "fabric", YEL)


# ---------------------------------------------------------------- the sailing yacht
def fair(t, a, b, power): return max(0., (t - a) / (b - a)) ** power


YACHT = Hull(-5.85, 6.35,
             lambda t: max(.02, 1.95 * (1 - fair(t, .40, 1., 2.3)) ** .92 * (.84 + .16 * min(1., t / .38) ** .8)),
             lambda t: .80 + .34 * t ** 2.2,
             lambda t: -.60 + .47 * fair(.45 - t, 0., .45, 1.8) + .70 * fair(t, .45, 1., 2.6), .55)
MAST, BOOM = .54, 2.36
FLOOR, CX0, CX1, CY = .60, -4.85, -1.95, 1.14                       # the cockpit


def main_at(u, v):
    """The big sail: u from the mast to the back, v from the boom to the top."""
    chord = 5.55 * (1 - v) ** .86 + .30 + .55 * math.sin(PI * v) ** 1.2
    belly = .62 * math.sin(PI * u ** .75) * (1 - .55 * v) + .55 * u * (1 - v) + .25 * u
    return (MAST - .10 - u * chord, belly, BOOM + .12 + 13.2 * v + .10 * u * (1 - v))


def jib_at(u, v):
    tack, head = np.array([6.05, 0., 1.55]), np.array([MAST + .28, 0., 14.3])
    a = tack + (head - tack) * v
    chord = 5.3 * (1 - v) ** 1.02
    return (a[0] - u * chord, .72 * math.sin(PI * u ** .72) * (1 - .7 * v) + .55 * u * (1 - v), a[2] + u * .62 * (1 - v))


def cloth(p, f, v0, v1, mat, col, out=0., nu=16, nv=6):
    """A piece of a sail, to be seen from both sides."""
    G = np.array([[f(i / nu, v0 + (v1 - v0) * j / nv) for i in range(nu + 1)] for j in range(nv + 1)])
    if not out: p.sheet(G, mat, col, two=True); return
    for s in (-1, 1): skin(p, G + np.array([0., s * out, 0.]), mat, col, (G[..., 0].mean(), -s * 50., G[..., 2].mean()))


def patch(p, f, outline, u0, v0, su, sv, mat, col, out):
    """A flat shape laid on a sail, on both sides of it."""
    o = np.asarray(outline, float); n = len(o)
    for s in (-1, 1):
        rows = []
        for r in np.linspace(0., 1., 7):
            row = []
            for k in range(n * 3 + 1):
                a, b = o[(k // 3) % n], o[(k // 3 + 1) % n]
                q = (a + (b - a) * (k % 3) / 3) * r
                x, y, z = f(u0 + q[0] * su, v0 + q[1] * sv)
                row.append((x, y + s * out, z))
            rows.append(row)
        skin(p, rows, mat, col, (rows[0][0][0], -s * 50., rows[0][0][2]))


def yacht(parts):
    h, p = parts["SailHull"], parts["SailTrim"]
    line = lambda t: .10 + .05 * t                                  # the water line rises a little to the bow
    YACHT.band(h, lambda t: line(t) + .10, None, "gloss", RED_, 8); YACHT.stern(h, "gloss", RED_)
    YACHT.band(p, lambda t: line(t), lambda t: line(t) + .10, "gloss", WHITE_, 1, .002)
    YACHT.band(p, None, line, "gloss", NAVY_, 8)
    YACHT.band(p, lambda t: YACHT.top(t) - .19, lambda t: YACHT.top(t) - .14, "gloss", YEL, 1, .006, t1=.97)
    # Teak, a white rail along the edge, and the hole he stands in.
    def boards(x0, x1, y0, y1, n=14):
        G = []
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n
            t = min(1., (x - YACHT.x0) / (YACHT.x1 - YACHT.x0)); w = max(.01, YACHT.wide(t) - .03)
            lo, hi = max(-w, y0 if y0 is not None else -w), min(w, y1 if y1 is not None else w)
            G.append([(x, lo + (hi - lo) * j / 6, YACHT.top(t) - .015 + .05 * (1 - (lo + (hi - lo) * j / 6) ** 2 / 4)) for j in range(7)])
        skin(p, G, "teak", TEAK, (0, 0, -40))
    boards(CX1, 6.20, None, None, 24); boards(-5.83, CX0, None, None, 5); boards(CX0, CX1, None, -CY, 8); boards(CX0, CX1, CY, None, 8)
    for path in YACHT.rail(.03, .03): p.pipe(path, .035, "gloss", WHITE_, 8)
    p.pipe([(-5.84, y, .84) for y in np.linspace(-1.6, 1.6, 9)], .035, "gloss", WHITE_, 8)
    z1 = .80
    p.box(CX0, CX1, -CY, CY, FLOOR - .05, FLOOR, "teak", TEAK, 0)
    for s in (-1, 1):
        p.box(CX0, CX1, *sorted((s * (CY - .02), s * (CY + .06))), FLOOR - .05, 1.02, "gloss", WHITE_, .03)     # the coaming
        p.box(CX0 + .5, CX1 - .1, *sorted((s * .70, s * (CY - .02))), FLOOR, .88, "gloss", WHITE_, .03)          # benches with blue cushions
        p.box(CX0 + .52, CX1 - .12, *sorted((s * .71, s * (CY - .05))), .88, .96, "fabric", "#2a62c4", .035)
        for x in (-3.9, -2.3): p.lathe([(.10, 0), (.085, .06), (.075, .16), (.095, .20), (.02, .215)], "steel", STEEL_, 20, (x, s * (CY + .24), .86))   # winches
    p.box(CX0 - .06, CX0, -CY, CY, FLOOR - .05, .90, "gloss", WHITE_, .02)
    # The wheel and its pillar.
    p.box(-2.98, -2.80, -.13, .13, FLOOR, 1.36, "gloss", WHITE_, .05); p.cyl((-2.88, 0, 1.36), (-2.88, 0, 1.44), .12, "gloss", INK, 20); p.ball((-2.88, 0, 1.44), .10, "steel", STEEL_, 16, 8)
    a = np.linspace(0, 2 * PI, 41)[:-1]
    p.pipe([(-3.05, .46 * math.cos(t), 1.20 + .46 * math.sin(t)) for t in a], .022, "steel", "#eef1f3", 10, loop=True)
    for k in range(6): p.cyl((-3.03, 0, 1.20), (-3.05, .46 * math.cos(k * PI / 3), 1.20 + .46 * math.sin(k * PI / 3)), .011, "steel", STEEL_, 6)
    p.cyl((-2.98, 0, 1.20), (-3.07, 0, 1.20), .05, "steel", STEEL_, 14)
    # The cabin: low and round, with a long dark window.
    X0, X1, BASE = CX1, 3.7, .80
    wide = lambda x: 1.33 * (1 - fair(x, 0., X1 + .25, 2.4)) ** .8
    high = lambda x: (.66 if x < 0 else .66 * max(0., 1 - (x / X1) ** 2.6)) + .02
    def roof(x, f, out=0.):
        c, s_ = math.cos(f), math.sin(f)
        return (x, (wide(x) + out) * math.copysign(abs(c) ** .45, c), BASE + .10 * max(0., x) / X1 + (high(x) + out) * max(0., s_) ** .62)
    xs = list(np.linspace(X0, X1, 30))
    skin(p, [[roof(x, f) for f in np.linspace(0, PI, 33)] for x in xs], "gloss", WHITE_, [(x, 0, .6) for x in xs])
    skin(p, [[roof(X0, f) for f in np.linspace(0, PI, 33)], [(X0, 0, .9)] * 33], "gloss", WHITE_, (X0 + 3, 0, .9), smooth=False)
    for a0, a1 in ((.24, .62), (PI - .62, PI - .24)):
        ws = np.linspace(-1.6, 2.5, 24)
        G = []
        for x in ws:
            e = min(1., (x + 1.62) / .25, (2.52 - x) / .7) ** .5; m = (a0 + a1) / 2
            G.append([roof(x, m + (f - m) * e, .012) for f in np.linspace(a0, a1, 7)])
        skin(p, G, "gloss", INK, [(x, 0, .6) for x in ws])
    p.box(X0 - .01, X0 + .06, -CY - .04, CY + .04, FLOOR - .05, .90, "gloss", WHITE_, .01)
    p.box(X0 - .03, X0 + .02, -.34, .34, FLOOR + .10, 1.38, "gloss", INK, .02); p.box(X0 - .3, X0 + .55, -.40, .40, 1.47, 1.52, "gloss", INK, .02)
    for x in (1.0, 2.4): p.box(x - .24, x + .24, -.24, .24, BASE + high(x) + .05, BASE + high(x) + .13, "gloss", INK, .03)
    for s in (-1, 1): p.pipe([(-1.4, s * .82, 1.44), (-1.3, s * .82, 1.55), (.9, s * .82, 1.56), (1.0, s * .82, 1.46)], .020, "steel", STEEL_, 8)
    # Mast, boom, stays.
    top = 16.1
    p.lathe([(.10, .8), (.105, 8.), (.085, 13.), (.06, top), (.01, top + .03)], "gloss", WHITE_, 20, (MAST, 0, 0))
    p.pipe([(MAST - .08, 0, BOOM), (MAST - 6.05, .84, BOOM + .06)], .075, "gloss", WHITE_, 14)
    for z, w in ((6.2, .85), (10.8, .62)):
        for s in (-1, 1): p.cyl((MAST, 0, z), (MAST - .25, s * w, z + .10), .028, "gloss", WHITE_, 8)
    for s in (-1, 1):
        p.pipe([(MAST - .1, s * 1.86, .90), (MAST - .25, s * .85, 6.30), (MAST - .25, s * .62, 10.9), (MAST, s * .03, 15.6)], .011, "steel", STEEL_, 6)
        p.cyl((MAST - .5, s * 1.86, .88), (MAST, s * .05, 6.1), .010, "steel", STEEL_, 6)
        p.cyl((-5.75, s * .75, .88), (MAST - .9, 0, 13.6), .008, "steel", STEEL_, 6)
    p.cyl((MAST - .9, 0, 13.6), (MAST - .02, 0, 15.95), .010, "steel", STEEL_, 6); p.cyl((6.20, 0, 1.18), (MAST + .06, 0, 14.9), .016, "steel", STEEL_, 8)
    p.pipe([(-3.9, .55, BOOM), (-3.75, .0, 1.05)], .016, "fabric", ROPE, 6); p.pipe([(-4.05, .57, BOOM), (-3.75, .0, 1.05)], .016, "fabric", ROPE, 6)
    p.pipe([jib_at(1., 0.), (-.6, 1.45, 1.0), (-2.3, CY + .24, 1.0)], .014, "fabric", "#e2382f", 6)
    # Sails: white, two broad stripes that take his colour (in the painted piece) and a yellow star.
    for v0, v1, col in ((0., .16, "#ffffff"), (.16, .27, None), (.27, .62, "#fbfcfd"), (.62, .73, None), (.73, 1., "#ffffff")):
        cloth(p, main_at, v0, v1, "fabric", col or "#ffffff", 0., 18, 6 if v1 - v0 < .2 else 14)
        if col is None: cloth(h, main_at, v0, v1, "gloss", RED_, .012, 18, 6)
    for v0, v1, col in ((0., .20, "#ffffff"), (.20, .34, None), (.34, 1., "#fbfcfd")):
        cloth(p, jib_at, v0, v1, "fabric", col or "#ffffff", 0., 16, 6 if v1 - v0 < .2 else 16)
        if col is None: cloth(h, jib_at, v0, v1, "gloss", RED_, .012, 16, 6)
    patch(p, main_at, star_outline(0, 0, 1., PI / 2), .46, .425, -.30, .098, "fabric", YEL, .02)
    for v in (.13, .33, .52, .70, .86):                             # battens
        p.pipe([tuple(np.array(main_at(u, v)) + np.array([0, .012, 0])) for u in np.linspace(.35, 1., 8)], .012, "fabric", "#d5dbe2", 5)
    # Rails: a basket at the bow and the stern, posts and two wires.
    posts = [t for t in np.linspace(.03, .90, 11)]
    for s in (-1, 1):
        for z in (.34, .62):
            p.pipe([(YACHT.x(t, YACHT.top(t)), s * (YACHT.wide(t) - .07), YACHT.top(t) + z) for t in np.linspace(.02, .92, 24)], .009 if z < .6 else .012, "steel", STEEL_, 6)
        for t in posts: tee(p, (YACHT.x(t, YACHT.top(t)), s * (YACHT.wide(t) - .07), YACHT.top(t)), (YACHT.x(t, YACHT.top(t)), s * (YACHT.wide(t) - .07), YACHT.top(t) + .63), .013, "steel", STEEL_, 8)
    for z in (.36, .66):
        p.pipe([(YACHT.x(t, 2.), s * max(0., YACHT.wide(t) - .06), YACHT.top(t) + z) for s, ts in ((-1, (.88, .92, .96, .985)), (1, (.985, .96, .92, .88))) for t in ts], .017, "steel", STEEL_, 8)
        p.pipe([(-5.2, -1.62, .8 + z), (-5.7, -1.58, .8 + z), (-5.78, -1.2, .8 + z), (-5.78, 1.2, .8 + z), (-5.7, 1.58, .8 + z), (-5.2, 1.62, .8 + z)], .017, "steel", STEEL_, 8)
    ringbuoy(p, (-5.84, -.85, 1.28), "x", .27)
    p.cyl((-5.76, .55, .84), (-5.95, .55, 2.25), .018, "gloss", WHITE_, 8); flag(p, (-5.93, .55, 1.62), (.95, .58))
    for s, col in ((-1, "#e02a2a"), (1, "#1fae4e")): p.box(5.55, 5.72, *sorted((s * .27, s * .33)), 1.62, 1.74, "strip", col, .02)
    p.ball((MAST, 0, top + .08), .055, "strip", "#fff2cc", 12, 8); p.box(MAST - .35, MAST - .05, -.012, .012, top - .05, top + .02, "gloss", RED_, .004)
    for s in (-1, 1):                                               # fenders, and the name
        for x in (-2.9, .2):
            t = (x - YACHT.x0) / (YACHT.x1 - YACHT.x0); y = s * (YACHT.wide(t) + .09)
            p.lathe([(.01, 0), (.07, .03), (.09, .12), (.09, .42), (.07, .51), (.02, .55)], "gloss", WHITE_, 14, (x, y, .20)); p.cyl((x, y, .74), (x, s * (YACHT.wide(t) - .06), 1.42), .010, "fabric", ROPE, 5)
        t = .70; x = YACHT.x(t, .7); y0, y1 = YACHT.side(t, .62), YACHT.side(t + .06, .62)
        ahead = np.array([.06 * (YACHT.x1 - YACHT.x0), y1 - y0]); ahead /= np.linalg.norm(ahead)
        right = (s * ahead[0], ahead[1] * (1 if s > 0 else -1) * s, 0)
        write_on(p, "ZEESTER", (x, s * (y0 + .02), .56), (ahead[0], ahead[1], 0) if s > 0 else (-ahead[0], ahead[1], 0), (0, 0, 1), .30, .05, "gloss", "#ffffff", spacing=1.1)
    write_on(p, "ZEESTER", (-5.845, 0, .42), (0, 1, 0), (0, 0, 1), .30, .02, "gloss", "#ffffff", spacing=1.1)


# ---------------------------------------------------------------- the ferry
FERRY = Hull(-15.1, 16.0,
             lambda t: max(.02, 4.23 * (1 - fair(t, .66, 1., 2.3)) ** .72 * (.93 + .07 * min(1., t / .08))),
             lambda t: 1.98 + .28 * fair(t, .60, 1., 1.4) + .85 * min(1., fair(t, .74, .84, 1.5)),
             lambda t: -1.32 + .75 * fair(.10 - t, 0., .10, 1.4) + 1.75 * fair(t, .76, 1., 2.), .9, 1.05, 49)
SUN_Z, HOUSE = 4.97, (2.4, 8.7, 2.45)                               # the floor of the sun deck; the wheelhouse: from, to, half as wide


def walkway(t): return 1.96 + .28 * fair(t, .60, 1., 1.4)


def pane_on(p, at, right, w, h, mat=None, col=INK, r=.14):
    on_wall(p, rrect(-w / 2 - .05, w / 2 + .05, -h / 2 - .05, h / 2 + .05, r + .04), at, right, (0, 0, 1), .012, "steel", "#e8ecef")
    on_wall(p, rrect(-w / 2, w / 2, -h / 2, h / 2, r), at, right, (0, 0, 1), .022, mat or "gloss", col)


def bench(p, x, y0, y1, z, col):
    """A bench on the sun deck: you look to the bow."""
    for y in (y0 + .15, y1 - .15): p.box(x - .20, x + .20, y - .03, y + .03, z, z + .42, "steel", STEEL_, .01)
    for k in range(3): p.box(x - .22 + k * .155, x - .09 + k * .155, y0, y1, z + .42, z + .46, "gloss", col, .015)
    for k in range(2):
        q = Part(); q.box(-.02, .02, y0, y1, .10 + k * .19, .25 + k * .19, "gloss", col, .015); p.put(q, ((x - .24, 0, z + .42),), R=roty(-.18))


def railing(p, line, z, high, col, every=1.35, bars=(.35, .68), closed=True):
    line = np.asarray(line, float)
    if closed: line = np.vstack([line, line[:1]])
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    n = max(1, int(round(d[-1] / every)))
    for k in range(n + (0 if closed else 1)):
        x, y = np.interp(k * d[-1] / n, d, line[:, 0]), np.interp(k * d[-1] / n, d, line[:, 1])
        p.cyl((x, y, z), (x, y, z + high), .028, "gloss", col, 8)
    pts = line[:-1] if closed else line
    for b in bars: p.pipe([(x, y, z + b * high) for x, y in pts], .014, "gloss", col, 6, loop=closed)
    p.pipe([(x, y, z + high) for x, y in pts], .042, "teak", TEAK, 8, loop=closed)


def bunting(p, a, b, sag, n):
    """A string of little flags in the colours of the town."""
    a, b = np.array(a, float), np.array(b, float)
    f = lambda t: a + (b - a) * t - np.array([0, 0, sag * 4 * t * (1 - t)])
    p.pipe([tuple(f(t)) for t in np.linspace(0, 1, 15)], .012, "fabric", ROPE, 5)
    for k in range(n):
        c, e = f((k + .15) / n), f((k + .85) / n); m = (c + e) / 2 - np.array([0, 0, .42])
        G = np.array([[c, e], [m - (m - c) * .02, m + (e - m) * .02]])
        for s in (-1, 1): skin(p, G + np.array([0, s * .004, 0]), "fabric", (RED_, "#ffffff", "#2a7de0", YEL, "#2fb45e")[k % 5], (m[0], m[1] - s * 40., m[2]), smooth=False)


def ferry(parts):
    from sub import turned
    h, p = parts["FerryHull"], parts["FerryTrim"]
    FERRY.band(h, .55, None, "gloss", "#0451c7", 10); FERRY.stern(h, "gloss", "#0451c7")
    FERRY.band(p, .38, .55, "gloss", WHITE_, 1, .003); FERRY.band(p, None, .38, "gloss", "#a3231d", 8)
    FERRY.band(p, 1.50, 1.62, "gloss", YEL, 1, .012, t1=.985)
    # The stem closes the bow.
    for q, z0, z1, c in ((h, .55, FERRY.top(1.), "#0451c7"), (p, .38, .55, WHITE_), (p, FERRY.low(1.), .38, "#a3231d")): q.pipe([(FERRY.x(1., z), 0., z) for z in np.linspace(z0, z1, 7)], .045, "gloss", c, 10)
    # Decks, the inside of the bulwark at the bow and a fat white rail on it.
    G, ref = [], []
    for t in FERRY.T:
        z = walkway(t); w = max(.01, FERRY.side(t, z) - .02)
        G.append([(FERRY.x(t, z), w * j / 4, z) for j in range(-4, 5)])
    skin(p, G, "teak", TEAK, (0, 0, -60))
    for s in (-1, 1):
        ts = [t for t in FERRY.T if t > .72]
        skin(p, [[FERRY.at(t, walkway(t) + (FERRY.top(t) - walkway(t)) * k / 3, s, -.07) for k in range(4)] for t in ts], "gloss", WHITE_, (5., s * 90., 2.5))
    for path in FERRY.rail(.02, .03): p.pipe(path, .075, "gloss", WHITE_, 10)
    p.pipe([(-15.08, y, 2.0) for y in np.linspace(-3.8, 3.8, 9)], .075, "gloss", WHITE_, 10)
    railing(p, [(-6., -4.12), (-11., -4.10), (-14.95, -3.82), (-14.95, 3.82), (-11., 4.10), (-6., 4.12)], 1.98, 1.0, WHITE_, 1.3, closed=False)
    # Along the side: old tyres, round windows with light behind them, and the name.
    for s in (-1, 1):
        r = (1, 0, 0) if s > 0 else (-1, 0, 0)
        for x in np.arange(-12.5, 7.6, 2.55):
            t = (x - FERRY.x0) / (FERRY.x1 - FERRY.x0); y = s * (FERRY.side(t, 1.1) + .10)
            p.pipe([(x + .30 * math.cos(a), y, 1.02 + .30 * math.sin(a)) for a in np.linspace(0, 2 * PI, 19)[:-1]], .10, "rubber", "#1d1f22", 8, loop=True)
            p.cyl((x, y, 1.40), (x, s * FERRY.side(t, 1.9), 1.98), .018, "fabric", ROPE, 5)
        for x in np.arange(-11.2, 6.5, 2.55):
            t = (x - FERRY.x0) / (FERRY.x1 - FERRY.x0); y = FERRY.side(t, 1.08)
            p.cyl((x, s * (y - .05), 1.08), (x, s * (y + .035), 1.08), .24, "steel", STEEL_, 26); p.cyl((x, s * (y - .02), 1.08), (x, s * (y + .045), 1.08), .175, "strip", "#7a5a2a", 22)
        # The name on the high bulwark, letter by letter around the curve of the bow.
        for k, c in enumerate("WESTHAVEN"):
            x = 12.0 + (k - 4) * .50 * s
            t = (x - FERRY.x0) / (FERRY.x1 - FERRY.x0); a_, b_ = FERRY.at(t - .008, 2.2, s), FERRY.at(t + .008, 2.2, s)
            d = np.array([b_[0] - a_[0], b_[1] - a_[1]]); d /= np.linalg.norm(d); m = FERRY.at(t, 2.2, s, .04)
            write_on(p, c, (m[0], m[1], 1.98), (s * d[0], s * d[1], 0), (0, 0, 1), .58, .07, "gloss", "#ffffff")
    write_on(p, "WESTHAVEN", (-15.09, 0, 1.0), (0, 1, 0), (0, 0, 1), .60, .03, "gloss", "#ffffff", spacing=1.08)
    # The saloon: white with round corners, big windows, doors in our blue.
    room = rrect(-12.4, 10.0, -3.68, 3.68, 1.5, 10)
    p.wall([tuple(q) for q in room], 1.95, 4.64, "gloss", WHITE_, closed=True)
    for s in (-1, 1):
        r = (1, 0, 0) if s > 0 else (-1, 0, 0)
        for k in range(13):
            x = -10.2 + 1.55 * k
            if k in (3, 10): pane_on(p, (x, s * 3.68, 3.02), r, .92, 1.98, "gloss", "#1f57b8", .12); pane_on(p, (x, s * 3.70, 3.48), r, .52, .72, r=.10); continue
            pane_on(p, (x, s * 3.68, 3.42), r, 1.20, 1.02)
        p.box(-11.2, 8.8, *sorted((s * 3.67, s * 3.70)), 2.34, 2.46, "gloss", YEL, .01)
    for y in (-1.45, 0, 1.45): pane_on(p, (10.0, y, 3.42), (0, -1, 0), 1.20, 1.02); pane_on(p, (-12.4, y, 3.42 if y else 3.0), (0, 1, 0), 1.10 if y else .95, 1.02 if y else 1.95, "gloss", INK if y else "#1f57b8")
    # The sun deck: a slab with a blue edge, boards, a railing and rows of coloured benches, with room to walk between them.
    def slab(q, x0, x1, w, r, z0, z1, mat, col): q.prism(rrect(x0, x1, -w, w, r, 10), z0, z1, mat, col)
    slab(p, -13.3, 11.0, 4.18, 1.8, 4.60, 4.93, "gloss", WHITE_); slab(h, -13.34, 11.04, 4.22, 1.84, 4.70, 4.84, "gloss", "#0451c7"); slab(p, -13.1, 10.8, 3.98, 1.65, 4.92, SUN_Z, "teak", TEAK)
    edge = rrect(-13.1, 10.8, -3.98, 3.98, 1.65, 10)
    railing(p, edge, SUN_Z, 1.02, WHITE_)
    n = 34; L = np.vstack([edge, edge[:1]]); d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))])
    for k in range(n):                                              # small lamps under the edge
        x, y = np.interp((k + .5) * d[-1] / n, d, L[:, 0]), np.interp((k + .5) * d[-1] / n, d, L[:, 1]); p.ball((x * 1.004, y * 1.012, 4.56), .055, "strip", "#ffd890", 10, 6)
    for k, x in enumerate((-11.4, -10.0, -7.6, -6.2, -4.8)):
        for s in (-1, 1): bench(p, x, *sorted((s * 1.05, s * 3.35)), SUN_Z, (RED_, YEL, "#2a7de0", "#2fb45e", RED_)[k])
    # A striped awning over the last benches.
    for x in (-8.3, -4.1):
        for s in (-1, 1): p.cyl((x, s * 3.45, SUN_Z), (x, s * 3.45, 7.15), .05, "gloss", WHITE_, 10)
    for k in range(10):
        y0, y1 = -3.7 + .74 * k, -3.7 + .74 * (k + 1)
        roof = lambda y: 7.55 - .42 * (abs(y) / 3.7) ** 2
        G = [[(x, y, roof(y) - .10 * abs(x + 6.2) / 2.4) for y in np.linspace(y0, y1, 4)] for x in np.linspace(-8.6, -3.8, 7)]
        p.sheet(np.array(G), "fabric", "#ffffff" if k % 2 else RED_, two=True)
        for x in (-8.6, -3.8):
            Y = np.linspace(y0, y1, 7); G = np.array([[(x, y, roof(y) - .10) for y in Y], [(x, y, roof(y) - .34 - .09 * math.sin(PI * (y - y0) / (y1 - y0))) for y in Y]])
            for s in (-1, 1): skin(p, G + np.array([s * .004, 0, 0]), "fabric", "#ffffff" if k % 2 else RED_, (x - s * 40., y0, 7.), smooth=False)
    # The wheelhouse: you look right through it, at him behind the wheel.
    a, b, w = HOUSE
    box = rrect(a, b, -w, w, .7, 8)
    for z0, z1 in ((SUN_Z, 5.78), (6.84, 7.22)): p.wall([tuple(q) for q in box], z0, z1, "gloss", WHITE_, closed=True)
    inner = rrect(a + .06, b - .06, -w + .06, w - .06, .66, 8)
    for z0, z1 in ((SUN_Z, 5.78), (6.84, 7.22)): p.wall([tuple(q) for q in inner], z0, z1, "gloss", "#e8dcc4", closed=True, flip=True)
    p.pipe([(x, y, 5.78) for x, y in rrect(a + .03, b - .03, -w + .03, w - .03, .68, 8)], .045, "gloss", WHITE_, 8, loop=True)
    slab(p, a - .35, b + .45, w + .32, .9, 7.22, 7.32, "gloss", WHITE_); slab(h, a - .37, b + .47, w + .34, .92, 7.31, 7.42, "gloss", "#0451c7")
    slab(p, a + .06, b - .06, w - .06, .6, 7.10, 7.21, "gloss", "#f4ead2")
    parts["FerryPane"].wall([tuple(q) for q in rrect(a + .03, b - .03, -w + .03, w - .03, .68, 8)], 5.80, 6.84, "pane", "#ffffff", closed=True)
    line = np.vstack([box, box[:1]]); d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    for k in range(14):
        x, y = np.interp((k + .5) * d[-1] / 14, d, line[:, 0]), np.interp((k + .5) * d[-1] / 14, d, line[:, 1]); p.cyl((x * .998, y * .99, 5.78), (x * .998, y * .99, 6.84), .05, "gloss", WHITE_, 10)
    for s in (-1, 1): pane_on(p, (a + 1.0, s * w, 5.72), (s, 0, 0), .78, 1.36, "gloss", "#1f57b8", .1)
    p.box(b - 1.05, b - .35, -1.7, 1.7, SUN_Z, 5.86, "gloss", "#2f6f9f", .08); p.box(b - 1.08, b - .32, -1.75, 1.75, 5.84, 5.90, "teak", "#b97f45", .02)
    for k, y in enumerate((-1.3, -.85, .85, 1.3)): p.cyl((b - .8, y, 5.89), (b - .8, y, 5.95), .13, "strip", ("#39c46a", "#ffb52e", "#39a8e0", "#ff5a4a")[k], 16)
    ang = np.linspace(0, 2 * PI, 33)[:-1]; x = b - 1.22
    p.pipe([(x, .44 * math.cos(t), 5.82 + .44 * math.sin(t)) for t in ang], .034, "teak", "#a8642c", 10, loop=True)
    for k in range(8): p.cyl((x, 0, 5.82), (x, .58 * math.cos(k * PI / 4), 5.82 + .58 * math.sin(k * PI / 4)), .020, "teak", "#a8642c", 8)
    p.cyl((x - .05, 0, 5.82), (b - .9, 0, 5.82), .06, "steel", "#e6b23a", 14)
    # The funnel in his colour, with the star; the mast with the radar and a horn.
    q = Part(); q.lathe([(1.02, 0), (.98, .5), (.90, 2.6), (.88, 3.05)], "gloss", "#0451c7", 40, squash=.72); h.put(q, ((.55, 0, SUN_Z),))
    p.lathe([(.90, 3.04), (.93, 3.05), (.91, 3.55), (.76, 3.56), (.74, 3.2), (.01, 3.2)], "gloss", INK, 40, (.55, 0, SUN_Z), squash=.72); p.lathe([(.945, 2.72), (.955, 2.74), (.945, 2.94), (.90, 2.95)], "gloss", WHITE_, 40, (.55, 0, SUN_Z), squash=.72)
    for s in (-1, 1): on_wall(p, star_outline(0, 0, .52, PI / 2), (.55, s * .675, SUN_Z + 1.55), (s, 0, 0), (0, 0, 1), .05, "gloss", YEL)
    top = 11.2; mx = 4.2
    p.lathe([(.13, 0), (.10, 2.0), (.06, top - 7.42), (.01, top - 7.40)], "gloss", WHITE_, 16, (mx, 0, 7.42))
    p.cyl((mx, -1.3, 9.5), (mx, 1.3, 9.5), .045, "gloss", WHITE_, 10); p.box(mx + .1, mx + .5, -.2, .2, 8.4, 8.5, "gloss", WHITE_, .02); p.cyl((mx + .35, 0, 8.5), (mx + .35, 0, 8.72), .08, "steel", STEEL_, 12); p.box(mx + .29, mx + .41, -.95, .95, 8.72, 8.88, "gloss", WHITE_, .03)
    for y, c in ((-1.25, "#e02a2a"), (1.25, "#1fae4e")): p.ball((mx, y, 9.6), .09, "strip", c, 12, 8)
    p.ball((mx, 0, top), .09, "strip", "#fff2cc", 12, 8)
    for s in (-1, 1): turned(p, [(.05, -.35), (.06, .1), (.10, .28), (.19, .42), (.17, .42), (.02, .1)], "steel", "#e6b23a", 20, b + .1, s * .5, 7.62)
    bunting(p, (mx, 0, top - .3), (15.3, 0, 3.6), 1.0, 22); bunting(p, (mx, 0, top - .3), (-13.0, 0, 6.6), 1.3, 30)
    p.cyl((-13.0, 0, SUN_Z), (-13.0, 0, 7.9), .045, "gloss", WHITE_, 10); flag(p, (-13.05, 0, 6.75), (1.7, 1.05), wave=.09)
    # Life boats, life rings, a bell and a winch.
    for s in (-1, 1):
        turned(p, [(.02, -1.9), (.45, -1.65), (.68, -.9), (.72, 0), (.68, .9), (.42, 1.65), (.02, 1.9)], "gloss", "#ff6a1a", 28, -1.3, s * 3.35, 6.15); turned(p, [(.735, -.10), (.745, 0), (.735, .10)], "gloss", WHITE_, 28, -1.3, s * 3.35, 6.15)
        for x in (-2.5, -.1): p.pipe([(x, s * 2.5, SUN_Z), (x, s * 2.5, 6.6), (x, s * 2.75, 7.15), (x, s * 3.35, 7.25), (x, s * 3.35, 6.6)], .055, "gloss", WHITE_, 10)
        for x in (-9.2, 5.6): ringbuoy(p, (x, s * 4.05, SUN_Z + .55), "y")
    p.cyl((12.6, 0, 2.1), (12.6, 0, 2.75), .30, "gloss", NAVY_, 24); p.cyl((12.6, 0, 2.30), (12.6, 0, 2.60), .33, "fabric", ROPE, 24)
    for s in (-1, 1): p.cyl((13.4, s * 1.1, 2.1), (13.4, s * 1.1, 2.55), .11, "gloss", NAVY_, 14); p.cyl((13.4, s * 1.1, 2.55), (13.4, s * 1.1, 2.62), .16, "gloss", NAVY_, 14)


def make(parts):
    yacht(parts); ferry(parts)


def shots(obs, out):
    for n, o in obs.items(): o.location = (0, 6000, 0)
    place(obs["SailHull"], 0, 40, 0); place(obs["SailTrim"], 0, 40, 0)
    if "zeil" in sys.argv:
        shoot(out / "zeil_a.png", (13, 58, 5.), (0, 40, 4.6), 30, (1280, 960), 24)
        shoot(out / "zeil_b.png", (-9.5, 47, 4.6), (-1.5, 40, 1.4), 34, (1280, 720), 24)
        shoot(out / "zeil_c.png", (6, 31, 2.6), (.5, 40, 1.2), 34, (1280, 720), 24)
    for n in ("FerryHull", "FerryTrim", "FerryPane"): place(obs[n], 0, 90, 0)
    shoot(out / "veer_a.png", (27, 112, 8.), (0, 90, 4.2), 32, (1280, 720), 20)
    shoot(out / "veer_d.png", (24, 100, 4.), (8, 90, 3.), 40, (1280, 720), 20)
    shoot(out / "veer_b.png", (-25, 75, 14.), (-1.5, 90, 4.2), 34, (1280, 720), 20)
    shoot(out / "veer_c.png", (17, 96, 7.6), (6, 90, 5.6), 34, (1280, 720), 20)
