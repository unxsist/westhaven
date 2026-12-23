"""The things a shop sells, big: they stand on the roof edge and hang small on an iron bracket beside the door, so that
somebody who does not read knows what is sold. Feet at z 0, about 1.8 m high, the front towards +y."""
import functools
from gereed import *

G = "gloss"


def ring(part, at, R, r, col, axis="y", seg=28, mat=G, cols=None):
    a = np.arange(seg) / seg * 2 * PI
    c, s = np.cos(a) * R, np.sin(a) * R
    z = np.zeros(seg)
    P = {"y": np.column_stack([c, z, s]), "x": np.column_stack([z, c, s]), "z": np.column_stack([c, s, z])}[axis] + np.asarray(at, float)
    part.pipe(P, r, mat, col, 8, True)


def beer():
    p, b, l = Part(), "#b8743a", "#e8bb85"
    ell(p, (0, 0, .52), (.46, .38, .50), b)
    ell(p, (0, .20, .50), (.30, .24, .34), l)
    ell(p, (0, .02, 1.25), (.42, .38, .38), b)
    for s in (-1, 1):
        ell(p, (s * .33, -.02, 1.56), (.15, .08, .15), b)
        ell(p, (s * .33, .045, 1.56), (.09, .05, .09), l)
        ell(p, (s * .50, .16, .72), (.15, .16, .30), b, R=roty(s * .7))
        ell(p, (s * .34, .30, .18), (.18, .32, .18), b)
        ell(p, (s * .34, .60, .20), (.12, .05, .13), l)
        ell(p, (s * .15, .36, 1.34), (.045, .035, .055), "#17120f")
        ell(p, (s * .17, .20, .90), (.17, .07, .11), "#d8242b", R=roty(s * .35))
    ell(p, (0, .34, 1.15), (.18, .14, .14), l)
    ell(p, (0, .47, 1.20), (.06, .04, .045), "#17120f")
    ell(p, (0, .26, .90), (.07, .06, .07), "#a5161c")
    return p


def ijsje():
    p = Part()
    cone(p, (0, 0, 0), 1.75, ("#ff8fb8", "#fff0c4", "#7a4a2e"))
    q = Part()                      # only the cone and the scoops: the swimming ring of the ship stays there
    p.pack()
    for m, l in p.mats.items():
        for P, T, N, U, C in l:
            far = np.linalg.norm(P[T].mean(1)[:, :2] * [0, 1], axis=1) > .5
            q.add(m, P, T[~far], N[~far], None if U is None else U[~far], C[~far])
    p = Part()
    p.lathe([(0, 0), (.05, .0), (.36, 1.0), (.40, 1.04), (.38, 1.10), (0, 1.10)], "wood", "#e8a94e", 20, hard=50)
    for k in range(7):
        for s in (-1, 1):
            a0 = k / 7 * 2 * PI
            t = np.linspace(.12, .98, 9)
            r = .05 + .31 * t + .012
            p.pipe(np.column_stack([r * np.cos(a0 + s * t * 1.6), r * np.sin(a0 + s * t * 1.6), t]), .013, "wood", "#c47f2c", 4)
    for x, y, z, r, c in ((-.18, .05, 1.22, .28, "#ff7fb0"), (.20, .02, 1.24, .28, "#7fd8b0"), (.0, -.06, 1.58, .29, "#fff0c4")):
        ell(p, (x, y, z), (r, r, r * .95), c, G, 18, 12)
        a = np.arange(9) / 9 * 2 * PI
        for b in a:
            ell(p, (x + r * .86 * math.cos(b), y + r * .86 * math.sin(b), z - r * .42), (.085, .085, .07), c, G, 8, 6)
    ell(p, (.0, -.04, 1.90), (.09, .09, .09), "#d8141c")
    p.pipe(curve([(0, -.04, 1.97), (.03, -.02, 2.08), (.10, 0, 2.16)], 6), .012, "paint", "#3a7a2c", 5)
    return p


def krakeling():
    p = Part()
    q = [(-.10, 0, .10), (-.42, .02, .16), (-.72, 0, .55), (-.70, 0, 1.05), (-.36, 0, 1.30), (0, .02, .98), (.24, .06, .60), (.46, .05, .24)]
    left = curve(q, 40)
    r = np.concatenate([np.linspace(.075, .17, 14), np.full(max(0, len(left) - 28), .17), np.linspace(.17, .085, 14)])[:len(left)]
    a = np.arange(12) / 12 * 2 * PI
    ringp = np.stack([np.cos(a), np.sin(a)], 1)
    for s in (1, -1):
        P = left * [s, -1 if s < 0 else 1, 1]
        p.sweep(P, ringp, G, "#b5651d", scale=r, hard=80)
    rng = np.random.default_rng(3)
    for i in range(60):
        j = rng.integers(8, len(left) - 8)
        s = rng.choice((-1, 1))
        c = left[j] * [s, 1, 1]
        p.box(c[0] - .02, c[0] + .02, c[1] + r[j] - .015, c[1] + r[j] + .02, c[2] - .012 + rng.uniform(-.06, .06), c[2] + .016 + rng.uniform(-.06, .06), "paint", "#fff8ea", .004)
    return p.moved((0, 0, .06), 0, 1.25)


def pizza():
    p = Part()
    o = np.array([(0, .05), (.72, 1.50), (.40, 1.62), (0, 1.67), (-.40, 1.62), (-.72, 1.50)])
    upright(p, o, y=.07, thick=.14, mat="paint", col="#ffc83a", sidecol="#d9852c")
    c = curve([(-.78, 0, 1.50), (-.42, 0, 1.66), (0, 0, 1.72), (.42, 0, 1.66), (.78, 0, 1.50)], 16)
    p.pipe(c, .125, G, "#c9762a", 10)
    for x, z, r in ((-.22, 1.36, .15), (.28, 1.30, .15), (.02, 1.02, .15), (.20, .76, .11), (-.12, .66, .11)):
        p.cyl((x, .05, z), (x, .10, z), r, G, "#c8281c", 16)
        p.cyl((x, .09, z), (x, .106, z), r * .8, G, "#e24a34", 16)
    for x, z in ((-.06, 1.44), (-.30, 1.10), (.05, .42), (.34, 1.06)):
        ell(p, (x, .09, z), (.085, .02, .045), "#3f9a35", "paint", 10, 6, roty(x * 5))
    for x, z in ((.12, 1.28), (-.10, .86)):
        ring(p, (x, .09, z), .05, .02, "#2b2a22", "y", 12)
    for x, z, l in ((-.45, 1.30, .22), (.0, .10, .20), (.45, .92, .16)):
        p.pipe([(x, .05, z + .05), (x + .01, .07, z - l * .6), (x, .06, z - l)], .035, "paint", "#ffd45a", 6)
    return p


def kat():
    p, b, w = Part(), "#f0922c", "#fff3df"
    ell(p, (0, -.05, .50), (.36, .40, .52), b)
    ell(p, (0, .24, .48), (.22, .16, .36), w)
    ell(p, (0, .06, 1.22), (.40, .34, .33), b)
    for s in (-1, 1):
        p.lathe([(.17, 0), (.13, .14), (.0, .34)], G, b, 10, (s * .25, .02, 1.42))
        p.lathe([(.09, 0), (.06, .10), (.0, .22)], G, "#ffb7a5", 8, (s * .25, .09, 1.43))
        ell(p, (s * .16, .35, 1.28), (.085, .05, .10), "#f4ffe0")
        ell(p, (s * .16, .395, 1.28), (.035, .02, .075), "#17201a")
        ell(p, (s * .09, .37, 1.10), (.11, .07, .08), w)
        ell(p, (s * .17, .30, .10), (.13, .22, .10), w)
        for k in (-1, 0, 1):
            p.cyl((s * .16, .42, 1.12 + k * .03), (s * .50, .40, 1.12 + k * .09), .009, "paint", WHITE, 4)
        for k in range(3):
            ell(p, (s * .36, .02 - .0 * k, .35 + k * .18), (.03, .24, .035), "#c56a14", "gloss", 10, 6)
    ell(p, (0, .42, 1.16), (.045, .03, .035), "#ff6f7d")
    for k in (-1, 0, 1):
        ell(p, (k * .11, .14, 1.515 - abs(k) * .03), (.03, .14, .03), "#c56a14", "gloss", 8, 6)
    p.pipe(curve([(.18, -.36, .10), (.55, -.30, .16), (.66, -.12, .55), (.52, -.10, .95), (.64, -.10, 1.18)], 18), .085, G, b, 9)
    ell(p, (.645, -.10, 1.20), (.10, .09, .13), w)
    ring(p, (0, .04, .93), .27, .045, "#d8242b", "z", 24)
    ell(p, (0, .32, .87), (.075, .075, .075), "#ffcf2e")
    return p


def fiets(col="#e8392c", s=1.0, basket=True):
    p, st = Part(), "#dfe5e8"
    R = .36
    A, B = np.array([-.55, 0, R]), np.array([.55, 0, R])
    for c in (A, B):
        ring(p, c, R - .03, .032, "#20242a", "y", 28, "rubber")
        ring(p, c, R - .07, .012, st, "y", 28, "steel")
        a = np.arange(12) / 12 * PI * 2
        p.cyls(np.repeat([c], 12, 0), np.column_stack([c[0] + np.cos(a) * (R - .07), np.zeros(12), c[2] + np.sin(a) * (R - .07)]), .005, "steel", st, 4, caps=False)
        p.cyl(c - [0, .05, 0], c + [0, .05, 0], .035, "steel", st, 10)
    k, h, sd = np.array([-.10, 0, .32]), np.array([.40, 0, .86]), np.array([-.22, 0, .84])
    for a, b, r in ((A, k, .017), (k, sd, .024), (A, sd, .015), (k, h - [.02, 0, .1], .026), (sd - [0, 0, .06], h, .024), (h + [0, 0, .06], B, .020)):
        p.cyl(a, b, r, G, col, 9)
    p.cyl(h + [0, 0, .05], h + [-.03, 0, .22], .018, "steel", st, 8)
    p.pipe(curve([(.20, -.29, 1.10), (.32, -.24, 1.10), (.37, 0, 1.08), (.32, .24, 1.10), (.20, .29, 1.10)], 12), .015, "steel", st, 7)
    for s_ in (-1, 1):
        p.cyl((.20, s_ * .29, 1.10), (.09, s_ * .30, 1.10), .023, "rubber", "#3a2c22", 8)
        p.cyl(k + [0, s_ * .06, 0], k + [s_ * .12, s_ * .09, -s_ * .11], .012, "steel", st, 6)
        p.box(k[0] + s_ * .12 - .05, k[0] + s_ * .12 + .05, s_ * .09 - .04, s_ * .09 + .04, k[2] - s_ * .11 - .015, k[2] - s_ * .11 + .015, "rubber", "#20242a", .005)
    p.cyl(sd, sd + [-.02, 0, .12], .016, "steel", st, 7)
    ell(p, sd + [-.05, 0, .16], (.16, .085, .05), "#5a3a22")
    p.cyl(k - [0, .035, 0], k + [0, .035, 0], .09, "steel", "#8c949a", 14)
    p.pipe([(k[0], .04, k[2] + .09), (A[0], .04, A[2] + .035), (A[0], .04, A[2] - .035), (k[0], .04, k[2] - .09)], .007, "steel", "#5c5f62", 4, True)
    for c in (A, B):
        a = np.linspace(.2, PI * .95, 9)
        p.sweep(np.column_stack([c[0] - np.cos(a) * (R + .035), np.zeros(9), c[2] + np.sin(a) * (R + .035)]), np.array([(-.04, 0), (.04, 0), (.03, .012), (-.03, .012)]), G, col, up=(0, 1, 0) if False else None, hard=80)
    ell(p, B + [.0, 0, .62] + [-.02, 0, 0], (.05, .05, .05), "#fff2c0", "lamp")
    if basket:
        p.lathe([(.0, 0), (.13, 0), (.17, .20), (.155, .20), (.12, .03), (0, .03)], "wood", "#c08a4a", 12, (.62, 0, .86))
    return p if s == 1.0 else p.moved((0, 0, 0), 0, s)


def bloem_groot():
    p = Part()
    rng = np.random.default_rng(7)
    for x, y, h, c, t in ((0, .0, 1.35, "#ff5fa0", 0), (-.52, -.08, .92, "#ffcf2e", 0), (.52, -.05, 1.02, "#8a5be0", 0)):
        p.pipe(curve([(x * .3, y, 0), (x * .7, y, h * .5), (x, y, h)], 8), .035, G, "#3f8f35", 8)
        n = 11
        for k in range(n):
            a = k / n * 2 * PI
            R = .30 if h > 1.2 else .22
            ell(p, (x + math.cos(a) * R, y + .05, h + math.sin(a) * R), (R * .72, .035, R * .34), c, G, 10, 6, roty(-a))
        ell(p, (x, y + .08, h), (.13, .07, .13) if h > 1.2 else (.10, .06, .10), "#ffd23f" if c != "#ffcf2e" else "#8a4a1c")
        for s in (-1, 1):
            ell(p, (x * .6 + s * .16, y, h * .38), (.20, .03, .075), "#57ab3f", G, 10, 6, roty(-s * .6))
    return p


def boek():
    p = Part()
    z = 0
    for w, d, h, c, t in ((1.25, .85, .22, "#1f6fd0", .03), (1.10, .78, .18, "#e8a21e", -.12), (1.16, .80, .20, "#d8342c", .08)):
        q = Part()
        q.box(-w / 2, w / 2, -d / 2, d / 2, 0, .03, G, c, .01)
        q.box(-w / 2, w / 2, -d / 2, d / 2, h - .03, h, G, c, .01)
        q.box(-w / 2, -w / 2 + .04, -d / 2, d / 2, 0, h, G, c, .01)
        q.box(-w / 2 + .03, w / 2 - .03, -d / 2 + .03, d / 2 - .03, .03, h - .03, "paint", "#fbf4e2", 0)
        p.put(q, [(0, 0, z)], t)
        z += h
    for s in (-1, 1):                  # an open one leans on top
        c = np.array([(0, 0), (.16, .10), (.40, .10), (.62, .0)])
        rows = [[(s * x, -.22 + v * .10 - y * .35 + .0, z + .04 + v * .86 + y * .25) for x, y in c] for v in (0, .5, 1)]
        p.sheet(rows, "paint", "#fffaf0", None, False, flip=s > 0, two=True)
        rows2 = [[(s * x * 1.05, -.27 + v * .10 - y * .30, z + .02 + v * .90 + y * .2) for x, y in c] for v in (0, .5, 1)]
        p.sheet(rows2, G, "#2f9e58", None, False, flip=s > 0, two=True)
        for k in range(5):
            zz = z + .20 + k * .13
            p.boxes([[min(s * .20, s * .52), max(s * .20, s * .52), -.235 + k * .013, -.215 + k * .013, zz, zz + .03]], "paint", "#6d7a86" if k else "#d8342c", 0, rotz(0))
    return p


def lolly():
    p = Part()
    p.cyl((0, 0, 0), (0, 0, .92), .04, "paint", "#fffaf2", 10)
    c = (0, 0, 1.30)
    for i, col in enumerate(("#ff4f9a", "#fff4f8", "#ffc62e", "#ff4f9a", "#fff4f8", "#5ec6f0")):
        ring(p, c, .46 - i * .083, .055, col, "y", 32)
    p.cyl((0, -.03, 1.30), (0, .03, 1.30), .46, G, "#ff8fbf", 28)
    for x, z, col in ((-.55, .30, "#36b6d8"), (.56, .34, "#f2492e")):
        ell(p, (x, .06, z), (.24, .20, .20), col)
        for s in (-1, 1):
            o = [(x + s * .22, .06, z), (x + s * .46, .02, z + .17), (x + s * .42, .10, z + .02), (x + s * .47, .04, z - .16)]
            p.add(G, o, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb(col))
        for k in range(3):
            ring(p, (x - .10 + k * .10, .06, z), .195 - abs(k - 1) * .02, .018, WHITE, "x", 18)
    ell(p, (0, .12, .93), (.20, .06, .10), "#36b6d8")
    return p


def auto(col="#d8242b", two="#fff3d8"):
    p = Part()
    body = np.array([(-.98, .20), (.98, .20), (1.04, .36), (1.02, .52), (.62, .60), (-.95, .62), (-1.03, .50), (-1.04, .32)])
    roof = np.array([(-.72, .60), (.52, .59), (.24, .98), (.10, 1.03), (-.42, 1.03), (-.56, .97)])
    for o, h, c in ((body, .44, col), (roof, .37, two)):
        q = Part()
        q.plate(o, (), 0, 2 * h, G, c)
        p.put(q, [(0, h, 0)], R=STAND)
    for s in (-1, 1):
        for o in ([(-.60, .64), (-.16, .64), (-.16, .95), (-.47, .95)], [(-.09, .64), (.41, .64), (.20, .95), (-.09, .95)]):
            upright(p, np.array(o), y=s * .385 if s > 0 else -.375, thick=.012, mat=G, col="#2b4a5c")
        for x in (-.60, .60):
            p.cyl((x, s * .30, .22), (x, s * .47, .22), .22, "rubber", "#20242a", 20)
            p.cyl((x, s * .46, .22), (x, s * .482, .22), .13, "steel", "#e8edf0", 16)
        ell(p, (1.02, s * .30, .42), (.05, .08, .08), "#fff2c0", "lamp")
        ell(p, (-1.02, s * .30, .46), (.04, .07, .06), "#ff4a30", "glow")
    p.box(-1.08, 1.08, -.38, .38, .22, .29, "steel", "#e8edf0", .02)
    return p.moved((0, 0, .02), 0, 1.0)


def spook():
    """The little monster of every old arcade, in blocks that shine."""
    rows = ["..X.....X..", "...X...X...", "..XXXXXXX..", ".XX.XXX.XX.", "XXXXXXXXXXX", "X.XXXXXXX.X", "X.X.....X.X", "...XX.XX..."]
    p, s = Part(), .155
    b = [[(i - 5.5) * s + .006, (i - 4.5) * s - .006, -.12, .12, (8 - j) * s + .05, (9 - j) * s + .038] for j, r in enumerate(rows) for i, ch in enumerate(r) if ch == "X"]
    p.boxes(b, "lamp", rgb("#46f0a0"), .02)
    p.boxes([[x - .012, x + .012, -.13, .0, .0, .3] for x in (-.3, .3)], "paint", "#2a2f36", 0)
    return p.moved((0, 0, 0), 0, 1.05)


def bal():
    p, r = Part(), .72
    ell(p, (0, 0, .74), (r, r, r), "#f6f8f9", G, 28, 18)
    g = (1 + 5 ** .5) / 2
    v = unit(np.array([(0, a, b * g) for a in (-1, 1) for b in (-1, 1)] + [(a, b * g, 0) for a in (-1, 1) for b in (-1, 1)] + [(b * g, 0, a) for a in (-1, 1) for b in (-1, 1)]))
    for d in v:
        h = unit(np.cross(d, [.3, .2, 1]))
        k = np.cross(d, h)
        a = np.arange(5) / 5 * 2 * PI
        o = [unit(d * .93 + (h * math.cos(t) + k * math.sin(t)) * .34) * r * 1.008 + [0, 0, .74] for t in a]
        o.append(d * r * 1.012 + [0, 0, .74])
        T = [(i, (i + 1) % 5, 5) for i in range(5)]
        n = np.cross(o[1] - o[0], o[5] - o[0])
        p.add(G, o, T if n @ d > 0 else [t[::-1] for t in T], None, None, rgb("#1c2126"))
        for t in a:
            e = unit(d * .93 + (h * math.cos(t) + k * math.sin(t)) * .34)
            f = unit(d * .80 + (h * math.cos(t) + k * math.sin(t)) * .62)
            p.cyl(e * r + [0, 0, .74], f * r + [0, 0, .74], .010, "paint", "#5b646b", 4, caps=False)
    return p


def paal():
    """Barber's pole."""
    p = Part()
    n, m, r, h = 24, 40, .25, 1.35
    a = np.arange(n) / n * 2 * PI
    z = np.linspace(0, h, m + 1)
    rows = np.array([[(r * math.cos(b), r * math.sin(b), .22 + q) for b in a] for q in z])
    cols = np.empty((m, n, 4), F)
    for i in range(m):
        for j in range(n):
            t = (j / n + i / m * 2.4) % 1.0
            cols[i, j] = rgb("#e2262c" if t < .25 else "#ffffff" if t < .5 else "#1f5fc8" if t < .75 else "#ffffff", .8)
    p.sheet(rows, "glowpaint", cols, closed_v=True, flip=True)
    for z0 in (.0, 1.57):
        p.lathe([(0, z0), (.31, z0), (.33, z0 + .05), (.31, z0 + .22), (0, z0 + .22)], "steel", "#f2d58a", 24)
    ell(p, (0, 0, 1.90), (.17, .17, .17), "#fff6e0", "lamp")
    return p


def kop():
    p = Part()
    p.lathe([(0, .10), (.70, .10), (.80, .18), (.78, .22), (.30, .14), (0, .14)], G, "#fff8ec", 32)
    p.lathe([(.0, .16), (.26, .16), (.34, .24), (.50, .62), (.55, .92), (.51, .92), (.46, .66), (0, .60)], G, "#d8452c", 32)
    p.lathe([(0, .845), (.50, .845)], G, "#6b3f22", 28)
    ring(p, (.60, 0, .62), .19, .055, "#d8452c", "y", 20)
    ell(p, (0, 0, .90), (.32, .32, .07), "#fff8ec", "paint")
    for x, h in ((-.17, .60), (.12, .74)):
        p.pipe(curve([(x, 0, 1.00), (x + .10, 0, 1.00 + h * .3), (x - .08, 0, 1.00 + h * .62), (x + .05, 0, 1.00 + h)], 12), .045, "glowpaint", rgb("#ffffff", .5), 8)
    return p


def raket():
    p = Part()
    p.lathe([(.0, .34), (.20, .34), (.33, .62), (.36, .95), (.30, 1.35), (.16, 1.72), (.0, 1.98)], G, "#f4f7f9", 24, hard=70)
    p.lathe([(.302, 1.36), (.165, 1.73), (.0, 2.0)], G, "#e2362a", 24, hard=70)
    p.lathe([(.355, .74), (.372, .78), (.374, .86), (.362, .90)], G, "#e2362a", 24, hard=80)
    p.cyl((0, .28, 1.12), (0, .375, 1.12), .15, "steel", "#cfd6da", 20)
    p.cyl((0, .36, 1.12), (0, .385, 1.12), .115, "lamp", rgb("#7fe0ff"), 20)
    for k in range(3):
        a = PI / 2 + k * 2 * PI / 3 + PI / 3
        q = Part()
        q.plate(np.array([(.24, .74), (.30, .40), (.62, .10), (.60, .46), (.36, .86)]), (), .03, .06, G, "#1f6fd0")
        d = np.array([math.cos(a), math.sin(a), 0])
        p.put(q, [(0, 0, 0)], R=np.stack([d, [0, 0, 1.0], np.cross(d, [0, 0, 1.0])], 1))
    p.lathe([(0, .06), (.05, .12), (.13, .26), (.17, .36), (0, .36)], "lamp", rgb("#ff9a2a"), 14)
    p.lathe([(0, .16), (.03, .20), (.08, .30), (.0, .37)], "lamp", rgb("#fff0a0"), 12)
    return p


def laarzen():
    p = Part()
    for s, c in ((-1, "#ffcf2e"), (1, "#ffcf2e")):
        x = s * .30
        p.lathe([(0, .10), (.17, .10), (.17, .40), (.19, .78), (.20, .84), (.17, .84), (.15, .60), (0, .60)], G, c, 18, (x, -.10, 0))
        ell(p, (x, .12, .17), (.17, .36, .17), c)
        p.box(x - .17, x + .17, -.28, .44, 0, .07, "rubber", "#7a3a1c", .03)
        for z, y in ((.45, .06), (.62, .075)):
            ell(p, (x + s * .10, y - .03, z), (.05, .05, .05), "#e2362a")
    q = parasol("#e2362a", "#2f8fd8", .82, 1.35)
    p.put(q, [(0, -.22, .62)], .2, .95)
    p.pipe(curve([(0, -.22, .75), (0, -.22, .62), (.07, -.22, .56), (.13, -.22, .63)], 8), .03, "wood", "#8a5a33", 7)
    return p


ALLE = [beer, ijsje, krakeling, pizza, kat, lambda: fiets().moved((0, 0, 0), 0, 1.55), bloem_groot, boek, lolly, auto, spook, bal, paal, kop, raket, laarzen]


@functools.lru_cache(None)
def beeld(i):
    """Sculpture of shop i (0-15), standing on the ground, at most 1.9 m high."""
    p = ALLE[i]().pack()
    P = np.concatenate([c[0] for l in p.mats.values() for c in l])
    lo, hi = P.min(0), P.max(0)
    s = min(1.95 / (hi[2] - lo[2]), 2.3 / (hi[0] - lo[0]))
    return p.moved((-(lo[0] + hi[0]) / 2 * s, 0, -lo[2] * s), 0, s)
