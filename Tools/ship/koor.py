"""The shop windows on the promenade: what is behind the glass, and the figures of the choir (IslandKoor.cpp, IslandKoorShow.cpp).
A figure looks to +x, stands on z 0 and is half a metre high. Two of every kind, A and B, stand beside each other in turn."""
import math
import numpy as np
from kit import *

SORTS = dict(s_boeken=0, s_kleding=1, s_bakker=2, s_snoep=3, s_pizza=4, s_cadeau=5)
SWEET = ("#ff5a7a", "#ffd23a", "#3fc8e8", "#7ddc5a", "#b06af0", "#ff9a3a")


def egg(p, at, r, mat="fabric", col="#ffffff", seg=16, rows=9, R=None):
    q = Part(); q.ball((0, 0, 0), 1.0, mat, col, seg, rows); M = np.diag(np.asarray(r, float)); p.put(q, [at], R=M if R is None else R @ M)


def curve(P, n):
    """Through the points, smoothly."""
    P = np.asarray(P, float); Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n:
            a, b, c, d = Q[i - 1:i + 3]; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])


def face(p, x, z, r=.050, gap=.062, mouth=.055, lash=False):
    """Two big eyes, a mouth and rosy cheeks on a front at x."""
    for s in (-1, 1):
        egg(p, (x, s * gap, z), (r * .55, r, r * 1.12), "gloss", "#ffffff", 14, 8); egg(p, (x + r * .40, s * gap * .93, z + r * .08), (r * .30, r * .55, r * .62), "gloss", "#1a1c26", 12, 7)
        p.ball((x + r * .66, s * gap * .93 - r * .16, z + r * .34), r * .16, "gloss", "#ffffff", 6, 4)
        egg(p, (x + .002, s * (gap + r * 1.05), z - r * 1.25), (.006, r * .52, r * .36), "paint", "#ff8fa0", 10, 6)
    egg(p, (x + .002, 0, z - r * 1.75), (.012, mouth * .62, mouth * .55), "gloss", "#7a1424", 14, 8); egg(p, (x + .010, 0, z - r * 1.75 - mouth * .26), (.008, mouth * .36, mouth * .22), "gloss", "#ff7a8a", 10, 6)


def feet(p, col, x=.03, gap=.07, r=(.062, .042, .030)):
    for s in (-1, 1):
        egg(p, (x, s * gap, r[2]), r, "gloss", col, 12, 7)


def hands(p, col, y, z, x=.03, r=.034):
    for s in (-1, 1):
        egg(p, (x, s * y, z), (r, r, r), "fabric", col, 10, 6)


def figures(parts):
    # ---- 0 books: a thick one, and two on top of each other
    for n, (c, d) in dict(A=("#d8343a", "#8f1c26"), B=("#2f6fd8", "#1c3f86")).items():
        p = parts["Koor0" + n]; feet(p, d)
        h = .46 if n == "A" else .38
        p.box(-.055, .055, -.150, .165, .055, .045 + h, "paint", "#fff6e2", .004)
        for x in (-.066, .054):
            p.box(x, x + .012, -.165, .172, .045, .055 + h, "gloss", c, .004)
        p.box(-.066, .066, -.182, -.150, .045, .055 + h, "gloss", d, .012)
        for z in (.075, .025 + h):
            p.box(.064, .069, -.150, .160, z, z + .012, "gloss", "#ffd23a", .001)
        p.box(-.012, .012, .02, .05, .050 + h, .115 + h, "fabric", "#ffd23a", .004)
        face(p, .066, .055 + h * .62); hands(p, c, .205, .055 + h * .36)
    # ---- 1 socks that are puppets, with a woollen hat
    for n, (a, b, c) in dict(A=("#ff9a2f", "#ffffff", "#2b57c8"), B=("#3fb86a", "#ffe04a", "#d8343a")).items():
        p = parts["Koor1" + n]
        N = 9
        for k in range(N):
            z0, z1 = .36 * k / N, .36 * (k + 1) / N
            p.lathe([(.088 - .012 * k / N, z0), (.093 - .012 * k / N, (z0 + z1) / 2), (.087 - .012 * k / N, z1)], "fabric", a if k % 2 else b, 18)
        egg(p, (.035, 0, .40), (.125, .110, .092), "fabric", a); egg(p, (.135, 0, .385), (.050, .080, .055), "fabric", b)
        for s in (-1, 1):
            egg(p, (.090, s * .052, .478), (.040, .046, .052), "gloss", "#ffffff", 14, 8); egg(p, (.122, s * .049, .482), (.016, .025, .030), "gloss", "#1a1c26", 10, 6)
        p.pipe([(.158, -.050, .372), (.180, -.020, .358), (.180, .020, .358), (.158, .050, .372)], .006, "gloss", "#7a1424", 6)
        p.lathe([(.100, 0), (.108, .014), (.100, .030)], "fabric", b, 18, (.0, 0, .455)); p.lathe([(.094, 0), (.080, .045), (.040, .085), (.0001, .096)], "fabric", c, 18, (.0, 0, .480)); p.ball((0, 0, .590), .036, "fabric", b, 10, 7)
        hands(p, a, .115, .24, .05, .036)
    # ---- 2 bread: a round loaf with a cook's hat, and a long one
    p = parts["Koor2A"]; feet(p, "#7a4a22"); egg(p, (0, 0, .215), (.135, .185, .175), "fabric", "#d98f45", 20, 12)
    for k in (-1, 0, 1):
        p.pipe([(.02 - abs(k) * .01, k * .075 - .045, .375 - abs(k) * .022), (.055, k * .075, .362 - abs(k) * .024), (.075, k * .075 + .045, .340 - abs(k) * .026)], .011, "fabric", "#ffe2ae", 6)
    face(p, .128, .245); hands(p, "#d98f45", .20, .16)
    p.lathe([(.070, .0), (.072, .05), (.100, .065), (.112, .095), (.090, .125), (.0001, .135)], "fabric", "#ffffff", 16, (-.03, 0, .372))
    p = parts["Koor2B"]; feet(p, "#7a4a22", gap=.05)
    p.lathe([(.0001, .03), (.070, .05), (.098, .12), (.104, .30), (.096, .44), (.060, .52), (.0001, .545)], "fabric", "#c97c34", 18)
    for k in range(4):
        p.pipe([(.060, -.062, .455 - k * .030 + .02), (.098, 0, .455 - k * .030), (.060, .062, .455 - k * .030 - .02)] if k < 3 else [(.05, -.05, .10), (.095, 0, .085), (.05, .05, .07)], .009, "fabric", "#ffdc9e", 6)
    face(p, .092, .315, .043, .050, .048); hands(p, "#c97c34", .125, .20)
    # ---- 3 sweets: a lolly with a swirl, and one in paper
    p = parts["Koor3A"]; p.cyl((0, 0, 0), (0, 0, .20), .014, "gloss", "#ffffff", 10); p.lathe([(.0001, 0), (.085, 0), (.080, .02), (.02, .03)], "gloss", "#3fc8e8", 16)
    p.put(_disc(.175, ("#ff4a7a", "#ffffff"), 5), [(0, 0, .355)]); face(p, .046, .372, .046, .058, .052)
    p = parts["Koor3B"]; feet(p, "#2b8fb8", gap=.06); egg(p, (0, 0, .235), (.150, .160, .165), "gloss", "#ffd23a", 20, 12)
    for k in range(3):
        a = np.linspace(-1.25, 1.25, 9); p.pipe(np.column_stack([.150 * np.cos(a) * np.cos((k - 1) * .55) + .004, .165 * np.sin(a) * .0 + (k - 1) * .09, .235 + .165 * np.sin(a) * math.cos((k - 1) * .55)]), .008, "gloss", "#ff7a2f", 6)
    for s in (-1, 1):
        for q in range(5):
            b = (q - 2) * .42; p.cyl((0, s * .150, .235), (0, s * (.150 + .10 * math.cos(b)), .235 + .10 * math.sin(b)), .008, "gloss", "#ffd23a" if q % 2 else "#ff7a2f", 6, r2=.030)
    face(p, .142, .262)
    # ---- 4 pizza: a slice, and a tomato
    p = parts["Koor4A"]; feet(p, "#b5642a")
    a, h = .19, .44; out = np.array([(-a, 0), (a, 0), (.018, h), (-.018, h)])
    p.put(_slab(out, .055, "#f7b733"), [(0, 0, .085)]); p.put(_slab(out * .97 + [0, .004], .008, "#ffd968"), [(.030, 0, .085)])
    p.pipe([(0, -a - .012, .085), (0, 0, .072), (0, a + .012, .085)], .044, "fabric", "#c9803a", 10)
    for y, z, r in ((-.105, .150, .036), (.110, .160, .034), (.012, .420, .026)):
        p.cyl((.034, y, z), (.046, y, z), r, "gloss", "#d8342a", 16)
    p.lathe([(.0001, 0), (.030, .002), (.0001, .03)], "gloss", "#3f9a3a", 8, (0, 0, .52))
    face(p, .036, .312, .042, .050, .050); hands(p, "#f7b733", .19, .26)
    p = parts["Koor4B"]; feet(p, "#3f9a3a"); egg(p, (0, 0, .225), (.165, .180, .165), "gloss", "#e2362a", 20, 12); face(p, .152, .250); hands(p, "#e2362a", .205, .17)
    for k in range(6):
        b = k * PI / 3; p.cyl((0, 0, .388), (.085 * math.cos(b), .085 * math.sin(b), .372), .018, "fabric", "#3f9a3a", 6, r2=.003)
    p.cyl((0, 0, .385), (.012, .008, .450), .011, "fabric", "#2f7a2c", 8)
    # ---- 5 presents: a square one with a bow, and a round one
    for n, (c, r) in dict(A=("#8a4be0", "#ffd23a"), B=("#19b5a5", "#ff5a8a")).items():
        p = parts["Koor5" + n]; feet(p, r)
        if n == "A":
            p.box(-.13, .13, -.16, .16, .045, .33, "gloss", c, .012); p.box(-.14, .14, -.17, .17, .30, .37, "gloss", c, .014); p.box(-.143, .143, -.022, .022, .046, .373, "fabric", r, .003); top, x = .37, .140
        else:
            p.lathe([(.0001, .045), (.150, .045), (.155, .06), (.155, .30), (.165, .30), (.168, .32), (.165, .37), (.0001, .375)], "gloss", c, 24); p.lathe([(.157, .15), (.160, .165), (.157, .18)], "fabric", r, 24); top, x = .372, .156
        for s in (-1, 1):
            p.pipe(curve([(0, 0, top + .012), (0, s * .060, top + .085), (0, s * .125, top + .080), (0, s * .105, top + .022), (0, s * .01, top + .016)], 5), .015, "fabric", r, 8)
        p.ball((0, 0, top + .02), .026, "fabric", r, 10, 6); face(p, x, .235 if n == "A" else .255); hands(p, c, .205, .17)


def _disc(r, cols, turns):
    """An upright round of sugar looking to +x, with a swirl on both sides."""
    q = Part(); n = 64
    t = np.linspace(0, 2 * PI, n + 1); rr = np.linspace(.0, 1, 13)
    prof = lambda u: .044 * np.sqrt(np.maximum(0, 1 - u ** 4))
    P = np.array([[(prof(u), r * u * math.cos(b), r * u * math.sin(b)) for b in t] for u in rr])
    C = np.array([[rgb(cols[int(((j / n) * 6 + rr[i] * 1.6) % 2 >= 1)]) for j in range(n)] for i in range(len(rr) - 1)])
    q.sheet(P, "gloss", C, flip=False); B = P.copy(); B[..., 0] *= -1; q.sheet(B, "gloss", C, flip=True)
    return q


def _slab(out, thick, col):
    """A flat shape (y, z) of this thickness, looking to +x."""
    q = Part(); q.plate(out, (), thick / 2, thick, "fabric", col); m = Part(); m.put(q, R=np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]])); return m


# ------------------------------------------------------------------ behind the glass
def back(t, s, y0, y1, z, sort):
    """The wall of a shop at the back of its window, 62 cm behind the front. True when it is made here and needs no picture."""
    X = lambda d: s * (9.62 - d)
    def box(d0, d1, a, b, c0, c1, mat, col, bev=.006): t.box(*sorted((X(d0), X(d1))), a, b, c0, c1, mat, col, bev)
    R = rotz(PI if s > 0 else 0)                                             # turns +x to the hall
    rng = np.random.default_rng(int(abs(y0) * 7) + sort)
    a, b = y0 + .22, y1 - .22; top = z + 3.1
    if sort == 3:
        n = 12; w = (b - a) / n
        for k in range(n):
            box(-.02, 0 if k % 2 else .004, a + k * w, a + (k + 1) * w, z + .42, top, "paint", "#ffd2e4" if k % 2 else "#fff3f8", 0)
        for j, zz in enumerate((1.50, 1.93, 2.36)):
            box(0, .27, a, b, z + zz, z + zz + .035, "gloss", "#ff7fae", .008); box(.262, .272, a, b, z + zz + .004, z + zz + .030, "lamp", rgb("#fff0f6"), 0)
            m = int((b - a - .2) / .30)
            for k in range(m):
                y = a + .25 + k * (b - a - .5) / (m - 1); c = SWEET[(k * 5 + j * 2) % 6]; at = (X(.14), y, z + zz + .035)
                t.lathe([(0, 0), (.095, 0), (.112, .03), (.112, .21), (.080, .245), (.0001, .245)], "gloss", c, 16, at); t.lathe([(.1135, .075), (.1135, .160)], "paint", "#ffffff", 16, at)
                t.lathe([(.086, .240), (.092, .262), (.020, .280), (.0001, .280)], "gloss", "#ffffff", 14, at); t.ball((at[0], y, at[2] + .300), .026, "gloss", c, 8, 6)
        for y in np.linspace(a + .7, b - .7, 3):
            t.put(_disc(.17, (SWEET[int(rng.integers(0, 6))], "#ffffff"), 5), [(X(.10), y, z + 2.90)], R=R)
        return True
    if sort == 4:
        n, m = int((b - a) / .22), 7; ys = np.linspace(a, b, n + 1); zs = np.linspace(z + .42, z + 1.96, m + 1)
        C = np.array([[rgb("#d8342a" if (i + j) % 2 else "#fffaf0") for j in range(n)] for i in range(m)])
        t.sheet([[(X(.002), y, q) for y in ys] for q in zs], "gloss", C, smooth=False, flip=s < 0)
        box(-.02, 0, a, b, z + 1.96, top, "paint", "#ffe9c4", 0); box(0, .05, a, b, z + 1.94, z + 2.00, "wood", "#a8683a", .01)
        c = (y0 + y1) / 2; ang = np.linspace(0, PI, 19)                       # the oven, with fire in it
        arch = lambda r, h: np.vstack([np.column_stack([r * np.cos(ang), h + r * np.sin(ang)]), [(-r, 0), (r, 0)]])
        q = Part(); q.plate(arch(.92, .62), (), .30, .30, "paint", "#b5482f"); q.plate(arch(.60, .52), (), .315, .02, "paint", "#5a2418"); q.plate(arch(.50, .50), (), .322, .01, "glow", rgb("#ff8a2a", .8))
        for k, (y, h, r) in enumerate(((-.26, .42, .13), (0, .62, .17), (.27, .38, .12))):
            q.plate(np.array([(y - r, .10), (y + r, .10), (y + r * .7, .10 + h * .45), (y + r * .1, .10 + h), (y - r * .75, .10 + h * .5)]), (), .328, .004, "glow", rgb("#ffe06a", 1.))
        M = R @ np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]); t.put(q, [(X(0), c, z + .50)], R=M)
        for k in range(13):                                                   # stones round the mouth
            g = PI * k / 12; t.put(_brick(), [(X(.325), c + .56 * math.cos(g) * (1 if s < 0 else -1), z + .50 + .52 + .56 * math.sin(g))], R=R @ rotx(g - PI / 2))
        for y in (a + .45, a + 1.05, b - 1.05, b - .45):                      # pizzas in the pan on the wall
            u = Part(); u.lathe([(0, 0), (.20, 0), (.225, .035), (.21, .035), (.195, .018), (.0001, .018)], "steel", "#d8dde2", 24); u.lathe([(.0001, .034), (.180, .034), (.192, .022)][::-1], "fabric", "#ffc94a", 22); u.lathe([(.192, .02), (.200, .036), (.180, .040)], "fabric", "#c9803a", 22)
            for k in range(6):
                u.cyl((.11 * math.cos(k * 1.05), .11 * math.sin(k * 1.05), .034), (.11 * math.cos(k * 1.05), .11 * math.sin(k * 1.05), .043), .034, "gloss", "#d8342a", 12)
            u.ball((0, 0, .036), .022, "gloss", "#3f9a3a", 8, 5); t.put(u, [(X(.01), y, z + 2.52)], R=R @ np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))
        return True
    if sort == 5:
        box(-.02, 0, a, b, z + .42, top, "paint", "#4a2f8f", 0)
        for k in range(46):
            q = Part(); q.plate(circle(0, 0, .030, 10), (), .003, 0, "paint", "#ffd23a" if k % 3 else "#ffffff"); y = a + .15 + rng.uniform() * (b - a - .3); t.put(q, [(X(0), y, z + 1.2 + rng.uniform() * 1.8)], R=R @ np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]))
        for zz in (1.50, 2.12):
            box(0, .29, a, b, z + zz, z + zz + .035, "wood", "#f0c890", .008); y = a + .10
            while y < b - .40:
                w, h, c, r = rng.uniform(.24, .42), rng.uniform(.20, .46), SWEET[int(rng.integers(0, 6))], SWEET[int(rng.integers(0, 6))]
                r = "#ffffff" if r == c else r; m = y + w / 2; e = z + zz + .035
                box(.04, .25, y, y + w, e, e + h, "gloss", c, .010); box(.036, .254, m - .02, m + .02, e, e + h + .003, "fabric", r, .002); box(.036, .254, y - .003, y + w + .003, e + h * .5 - .02, e + h * .5 + .02, "fabric", r, .002)
                for v in (-1, 1):
                    t.pipe([(X(.145), m, e + h), (X(.145), m + v * .05, e + h + .06), (X(.145), m + v * .09, e + h + .035), (X(.145), m + v * .02, e + h + .008)], .013, "fabric", r, 6)
                y += w + rng.uniform(.05, .14)
        return True
    return False


def _brick():
    q = Part(); q.box(-.03, .03, -.055, .055, -.05, .05, "paint", "#d8c0a0", .012); return q
