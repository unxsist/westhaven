"""The gold town: board fronts taller than the houses behind them, porches on posts, a saloon he can walk into, a mill, a water tower."""
from basis import *

ROODZAND, STOF = "#b5673c", "#c98a5c"
GRIJSHOUT = "#8d7f70"


# ------------------------------------------------------------------ what comes back
def zandrand(p, pts, rng, b=.55, h=.16, z=0., col=ROODZAND):
    """Sand that has blown against a wall: pts (x, y) with the wall on their left hand."""
    q = np.asarray(pts, float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    n = max(4, int(L[-1] / .5))
    t = np.linspace(0, L[-1], n)
    m = np.column_stack([np.interp(t, L, q[:, 0]), np.interp(t, L, q[:, 1])])
    r = np.gradient(m, axis=0)
    r /= np.linalg.norm(r, axis=1)[:, None] + 1e-9
    nn = np.column_stack([r[:, 1], -r[:, 0]])
    fa = rng.uniform(0, 6.28, 3)
    prof = np.array([(-.08, 1.), (.15, .72), (.45, .35), (1., -.06)])
    P = np.zeros((n, len(prof), 3))
    for i in range(n):
        k = 1 + .5 * math.sin(t[i] * .9 + fa[0]) + .3 * math.sin(t[i] * 2.7 + fa[1])
        for j, (u, v) in enumerate(prof):
            P[i, j] = (*(m[i] + nn[i] * u * b * (1 + .3 * math.sin(t[i] * 1.6 + fa[2]))), z + (v * h * k if v > 0 else v))
    p.sheet(P, "grond", col, None, flip=True)


def rabat(p, x0, x1, z0, z1, y, rng, col, gaten=(), b=.17):
    """Lapped boards: each leans a little over the one below; here and there one has faded."""
    n = max(1, int(round((z1 - z0) / b)))
    bb = (z1 - z0) / n
    for k in range(n):
        a, c = z0 + k * bb, z0 + (k + 1) * bb + .015
        s = [(x0, x1)]
        for g0, g1, lo, hi in gaten:
            if c > lo + .01 and a < hi - .01:
                s = [t for v, w in s for t in ((v, min(w, g0)), (max(v, g1), w)) if t[1] - t[0] > .03]
        for v, w in s:                                     # boards are never longer than some four metres
            m = max(1, int((w - v) / 4.2 + rng.uniform(.3, .9)))
            r = np.linspace(v, w, m + 1)
            r[1:-1] += rng.uniform(-.5, .5, m - 1) if m > 1 else 0
            for u0, u1 in zip(r[:-1], r[1:]):
                f = rng.uniform(.88, 1.08) * (.86 if rng.random() < .07 else 1)
                y0 = y + rng.uniform(0, .004)
                P = np.array([(u0 + .002, y0 + .042, a), (u1 - .002, y0 + .042, a), (u1 - .002, y0 + .014, c), (u0 + .002, y0 + .014, c), (u0 + .002, y0 - .01, a), (u1 - .002, y0 - .01, a)])
                p.add("wood", P, np.array([(0, 2, 1), (0, 3, 2), (4, 1, 5), (4, 0, 1)]), None, None, rgb(tone(col, f)))


def westraam(p, x, b, z0, z1, rand, rng, kans=.7, hoog=0., gordijn=None):
    """A sash window with a frame of boards and a little hood."""
    raam(p, x - b / 2, x + b / 2, z0, z1, -.20, rand, "schuif", hoog, None, None, rng, kans=kans)
    for s in (-1, 1):
        p.box(x + s * (b / 2 + .06) - .07, x + s * (b / 2 + .06) + .07, .0, .075, z0 - .06, z1 + .06, "paint", rand, .008)
    if hoog:
        lijn(p, boog(x - b / 2 - .07, x + b / 2 + .07, z1, hoog + .07, 14), .15, .08, .08, "paint", rand)
    else:
        p.box(x - b / 2 - .22, x + b / 2 + .22, .0, .13, z1 + .04, z1 + .17, "paint", rand, .012)
        p.box(x - b / 2 - .28, x + b / 2 + .28, .0, .19, z1 + .17, z1 + .22, "paint", tone(rand, .92), .01)
    p.box(x - b / 2 - .20, x + b / 2 + .20, .0, .15, z0 - .14, z0 - .05, "paint", rand, .012)


def houtmuur(col, rand, ramen=(), deur=None, kans=.7, extra=None, hoeken=True, oud=1.):
    """A storey of lapped boards. ramen: (x, wide, z0, z1[, arch]); deur: (x, wide, high, colour, double)."""
    def maak(p, w, h, rng):
        rs = [(*r, 0.) if len(r) == 4 else r for r in ramen]
        gt = [gat(x - b / 2, x + b / 2, a, c, k) for x, b, a, c, k in rs]
        if deur:
            gt.append(gat(deur[0] - deur[1] / 2, deur[0] + deur[1] / 2, 0, deur[2]))
        slab(p, w, h, "wood", tone(col, .7), gt)
        vrij = [(x - b / 2 - .01, x + b / 2 + .01, a - .01, c + k + .01) for x, b, a, c, k in rs]
        if deur:
            vrij.append((deur[0] - deur[1] / 2 - .01, deur[0] + deur[1] / 2 + .01, -1, deur[2] + .01))
        rabat(p, -w / 2, w / 2, .0, h, 0., rng, col, vrij)
        for x, b, a, c, k in rs:
            westraam(p, x, b, a, c, rand, rng, kans, k)
        if deur:
            x, b, hd, dcol, dub = deur
            voordeur(p, x, b, .03, hd, dcol, -.20, 0, True, dub, rand)
            for s in (-1, 1):
                p.box(x + s * (b / 2 + .07) - .08, x + s * (b / 2 + .07) + .08, 0, .08, 0, hd + .06, "paint", rand, .01)
            p.box(x - b / 2 - .22, x + b / 2 + .22, 0, .13, hd + .04, hd + .20, "paint", rand, .012)
        if hoeken:
            for s in (-1, 1):
                p.box(s * w / 2 - .09, s * w / 2 + .09, -.05, .085, 0, h, "paint", rand, .012)
        if extra:
            extra(p, w, h, rng)
    return maak


TOP = dict(
    recht=lambda w, h: [(-w / 2, 0), (w / 2, 0), (w / 2, h), (-w / 2, h)],
    trap=lambda w, h: [(-w / 2, 0), (w / 2, 0), (w / 2, h * .52), (w * .30, h * .52), (w * .30, h), (-w * .30, h), (-w * .30, h * .52), (-w / 2, h * .52)],
    punt=lambda w, h: [(-w / 2, 0), (w / 2, 0), (w / 2, h * .50), (0, h), (-w / 2, h * .50)],
    boog=lambda w, h: [(-w / 2, 0), (w / 2, 0), (w / 2, h * .48), (w * .27, h * .48)] + [(w * .27 * math.cos(t), h * .48 + h * .52 * math.sin(t)) for t in np.linspace(.12, PI - .12, 13)] + [(-w * .27, h * .48), (-w / 2, h * .48)])


def valsfront(p, w, z, h, vorm, col, rand, rng, y=0., bord=None):
    """The part of the front that is only front: boards in a shape, a cornice with brackets, braces behind it."""
    o = np.array(TOP[vorm](w, h), float)
    q = Part()
    upright(q, o, (), 0, .12, "wood", tone(col, .75))
    n = int(h / .17)
    for k in range(n):                                     # boards, cut to the shape
        a, c = h * k / n, h * (k + 1) / n
        zz = (a + c) / 2
        xs = []
        for i in range(len(o)):
            (x0, z0), (x1, z1) = o[i], o[(i + 1) % len(o)]
            if (z0 <= zz) != (z1 <= zz):
                xs.append(x0 + (x1 - x0) * (zz - z0) / (z1 - z0))
        xs.sort()
        for u, v in zip(xs[::2], xs[1::2]):
            if v - u > .1:
                q.box(u + .01, v - .01, 0, .032 + rng.uniform(0, .006), a, c - .006, "wood", tone(col, rng.uniform(.9, 1.08)), .004)
    rug = Part()
    upright(rug, o, (), 0, .02, "wood", tone(col, .62))
    q.put(rug, [(0, -.12, 0)], PI)
    lijst = [tuple(v) for v in o[2:]] + ([] if vorm == "recht" else [])
    pts = np.array([(o[1][0], o[1][1])] + lijst + [(o[0][0], o[0][1])])
    kop = pts[1:-1]
    bocht = [i for i in range(len(kop) - 1) if abs(kop[i][1] - kop[i + 1][1]) > .02 and abs(kop[i][0] - kop[i + 1][0]) > .02]
    if vorm == "boog":                                     # an arch wears one cornice in one piece
        c = kop[bocht[0]:bocht[-1] + 2]
        m = c.mean(0) * [1, 0] + [0, c[:, 1].min()]
        c = curve([(x, .06, z_ + .03) for x, z_ in c], 40)
        q.sweep(c, np.array([(-.20, -.06), (.16, -.06), (.24, .03), (.24, .09), (-.20, .09)]), "paint", rand, up=(0, 0, 1), hard=20)
        for i in range(3, len(c) - 2, 5):                  # brackets under it, pointing to the middle
            r_ = unit(np.array([m[0] - c[i][0], 0, (m[1] - c[i][2]) * 1.0]))
            q.sweep([c[i] + r_ * .02 + [0, .02, 0], c[i] + r_ * .26 + [0, -.02, 0]], rect(-.045, .045, -.06, .10), "paint", rand, up=(0, 1, 0))
    for i, (a, b) in enumerate(zip(kop[:-1], kop[1:])):   # the cornice follows the top
        if vorm == "boog" and i in bocht:
            continue
        if abs(a[0] - b[0]) < .02:
            q.box(*sorted((a[0] - .06, a[0] + .06)), -.05, .12, min(a[1], b[1]), max(a[1], b[1]) + .06, "paint", rand, .01)
            continue
        q.sweep([(a[0] + .10 * np.sign(a[0] - b[0]), .06, a[1] + .03), (b[0] - .10 * np.sign(a[0] - b[0]), .06, b[1] + .03)], np.array([(-.20, -.06), (.16, -.06), (.24, .03), (.24, .09), (-.20, .09)]), "paint", rand, up=(0, 0, 1), hard=20)
        if abs(a[1] - b[1]) < .02:
            for x in np.arange(min(a[0], b[0]) + .2, max(a[0], b[0]) - .1, .48):
                q.sweep(curve([(x, .02, a[1] - .34), (x, .09, a[1] - .24), (x, .22, a[1] - .06)], 5), rect(-.045, .045, -.05, .05), "paint", rand, up=(1, 0, 0))
    q.box(-w / 2, w / 2, 0, .10, -.06, .06, "paint", rand, .012)
    for x in (-w * .3, w * .3):                            # braces behind
        q.sweep([(x, -.1, h * .42), (x, -1.5, .05)], rect(-.05, .05, -.05, .05), "wood", GRIJSHOUT, up=(1, 0, 0))
    p.put(q, [(0, y, z)])


def dakachter(g, w, d, z, h, col="#8a7a68", y=0.):
    """The plain roof behind a front: shingles of grey wood, a few missing."""
    p, rng = g.p, g.rng
    vlak_ = Part()
    s = h / (w / 2)
    for e in (-1, 1):
        L = math.hypot(w / 2 + .35, s * (w / 2 + .35))
        n = int(L / .26)
        for k in range(n):
            u0, u1 = k / n, (k + 1.25) / n
            a = np.array([e * (w / 2 + .35) * (1 - u0), 0, h - s * (w / 2 + .35) * (1 - u0)])
            b = np.array([e * (w / 2 + .35) * (1 - min(1, u1)), 0, h - s * (w / 2 + .35) * (1 - min(1, u1))])
            nn = unit(np.array([e * s, 0, 1.]))
            m = int(d / .95)
            for i in range(m):
                y0, y1 = -d - .3 + (d + .3) * i / m, -d - .3 + (d + .3) * (i + 1) / m
                P = np.array([a + [0, y0 + .006, 0] + nn * .055, a + [0, y1 - .006, 0] + nn * .055, b + [0, y1 - .006, 0] + nn * .012, b + [0, y0 + .006, 0] + nn * .012, a + [0, y0, 0] - nn * .0, a + [0, y1, 0] - nn * .0])
                T = np.array([(0, 1, 2), (0, 2, 3), (4, 5, 1), (4, 1, 0)])
                if e < 0:
                    T = T[:, ::-1]
                vlak_.add("wood", P, T[:, ::-1] if np.cross(P[1] - P[0], P[2] - P[0]) @ nn < 0 and e > 0 else T if np.cross(P[T[0][1]] - P[T[0][0]], P[T[0][2]] - P[T[0][0]]) @ nn > 0 else T[:, ::-1], None, None, rgb(tone(col, rng.uniform(.80, 1.12))))
    p.put(vlak_, [(0, y, z)])
    p.box(-.12, .12, y - d - .3, y, z + h - .02, z + h + .09, "wood", tone(col, .8), .02)
    for yy, yaw in ((y - d, PI), (y - .14, 0)):
        q = Part()
        upright(q, np.array([(-w / 2, 0), (w / 2, 0), (0, h)]), (), 0, .1, "wood", tone(col, .85))
        p.put(q, [(0, yy, z)], yaw)
    vlak(p, [(-w / 2 - .33, y - d - .28, z - s * .33 - .02), (-w / 2 - .33, y, z - s * .33 - .02), (0, y, z + h - .03), (0, y - d - .28, z + h - .03)], np.array([0, y - d / 2, z + 50.]), "wood", tone(col, .6))
    vlak(p, [(w / 2 + .33, y - d - .28, z - s * .33 - .02), (w / 2 + .33, y, z - s * .33 - .02), (0, y, z + h - .03), (0, y - d - .28, z + h - .03)], np.array([0, y - d / 2, z + 50.]), "wood", tone(col, .6))


def pilaar(p, x, y, z0, z1, col, r=.085):
    """A turned post with a base and sawn corners on top."""
    p.box(x - .11, x + .11, y - .11, y + .11, z0, z0 + .55, "paint", col, .015)
    p.lathe([(r * 1.15, z0 + .55), (r * 1.3, z0 + .60), (r * .8, z0 + .68), (r, z0 + .80), (r * .82, z1 - .62), (r * 1.3, z1 - .55), (r, z1 - .50)], "paint", col, 12, (x, y, 0))
    p.box(x - .10, x + .10, y - .10, y + .10, z1 - .50, z1, "paint", col, .015)


def veranda(g, w, diep, z, col, rand, rng, palen=4, stoep_=.16, hek=True, open_=1.8, open_x=0., schuin=.45, dakcol="#8a7a68", dek=False):
    """The covered pavement of planks: floor, posts, sawn corners, rail, a roof of boards (or, with dek, the floor of a balcony)."""
    p = g.p
    planken(p, -w / 2, w / 2, .02, diep, stoep_, rng, "y", .20, tone(GRIJSHOUT, 1.12))
    p.box(-w / 2, w / 2, diep - .10, diep, -.10, stoep_ - .05, "wood", tone(GRIJSHOUT, .8), .01)
    g.doos(-w / 2, w / 2, 0, diep, stoep_, 0, True)
    xs = np.linspace(-w / 2 + .14, w / 2 - .14, palen)
    zv = z - (0 if dek else schuin)
    for x in xs:
        pilaar(p, x, diep - .16, stoep_, zv, rand)
        g.doos(x - .11, x + .11, diep - .27, diep - .05, zv)
        for e in (-1, 1):
            if -w / 2 + .3 < x + e * .5 < w / 2 - .3:      # sawn corner
                o = np.array([(0, 0), (e * .52, 0), (e * .50, -.07), (e * .30, -.12), (e * .16, -.26), (e * .09, -.50), (0, -.52)])
                q = Part()
                upright(q, o if e < 0 else o[::-1], (), .02, .04, "paint", rand)
                p.put(q, [(x + e * .10, diep - .16, zv)])
    p.box(-w / 2, w / 2, diep - .26, diep - .06, zv, zv + .16, "paint", rand, .015)
    if hek:
        for a, b in zip(xs[:-1], xs[1:]):
            if a < open_x + open_ / 2 and b > open_x - open_ / 2 and min(b, open_x + open_ / 2) - max(a, open_x - open_ / 2) > .4:
                continue
            p.box(a + .1, b - .1, diep - .21, diep - .11, stoep_ + .84, stoep_ + .92, "paint", rand, .012)
            p.box(a + .1, b - .1, diep - .19, diep - .13, stoep_ + .12, stoep_ + .18, "paint", rand, .01)
            m = max(1, int(round((b - a) / 1.1)))
            for k in range(m):
                u0, u1 = a + .1 + (b - a - .2) * k / m, a + .1 + (b - a - .2) * (k + 1) / m
                for (c, d_) in (((u0, stoep_ + .18), (u1, stoep_ + .84)), ((u0, stoep_ + .84), (u1, stoep_ + .18))):
                    p.sweep([(c[0], diep - .16, c[1]), (d_[0], diep - .16, d_[1])], rect(-.02, .02, -.03, .03), "paint", rand, up=(0, 1, 0))
            g.doos(a, b, diep - .24, diep - .08, stoep_ + .92)
    if not dek:
        n = int(w / .22)
        for k in range(n):
            a = -w / 2 - .15 + (w + .3) * k / n
            q = Part()
            q.sweep([(0, -.02, 0), (0, diep + .22 + rng.uniform(-.03, .03), -schuin * (diep + .22) / diep)], rect(-.105 * (w / .22) / n, .105 * (w / .22) / n, -.02, .02), "wood", tone(dakcol, rng.uniform(.82, 1.12)), up=(0, 0, 1))
            p.put(q, [(a + (w + .3) / n / 2, 0, z + .20)])
        p.sweep([(0, 0, z + .175), (0, diep + .16, z + .175 - schuin * (diep + .16) / diep)], rect(-w / 2 - .12, w / 2 + .12, -.012, .012), "wood", tone(dakcol, .7), up=(0, 0, 1))
        for x in np.linspace(-w / 2 + .1, w / 2 - .1, palen * 2 - 1):
            p.sweep([(x, 0, z + .09), (x, diep + .10, z + .09 - schuin * (diep + .1) / diep)], rect(-.045, .045, -.07, .07), "wood", tone(GRIJSHOUT, .85), up=(1, 0, 0))
        g.doos(-w / 2 - .1, w / 2 + .1, 0, diep + .2, z + .2, z - schuin - .05)


def letters(p, x0, x1, z0, z1, y, tekst, col, letter, rand):
    p.box(x0, x1, y, y + .06, z0, z1, "paint", col, .012)
    for a, b, c, d in ((x0, x1, z0, z0 + .07), (x0, x1, z1 - .07, z1), (x0, x0 + .07, z0, z1), (x1 - .07, x1, z0, z1)):
        p.box(a, b, y + .02, y + .085, c, d, "paint", rand, .01)
    write_on(p, tekst, ((x0 + x1) / 2, y + .065, (z0 + z1) / 2 - (z1 - z0) * .24), RIGHT, UP, (z1 - z0) * .62, .03, "paint", letter)


def ton(p, x, y, z, r=.34, h=.9, col="#9a6a3c", vol=None):
    """A barrel with hoops."""
    n = 14
    for k in range(n):
        t = 2 * PI * k / n
        c = tone(col, .90 + .2 * ((k * 7) % 5) / 5)
        a = [(r * f * math.cos(t), r * f * math.sin(t)) for f in (.86, 1., .86)]
        p.sweep(curve([(x + a[0][0], y + a[0][1], z), (x + a[1][0], y + a[1][1], z + h / 2), (x + a[2][0], y + a[2][1], z + h)], 6), rect(-.03, .03, -PI * r / n * .98, PI * r / n * .98), "wood", c, up=(math.cos(t), math.sin(t), 0))
    for zz, f in ((.12, .915), (.36, .99), (.64, .99), (.88, .915)):
        p.lathe([(r * f + .034, zz * h - .025), (r * f + .040, zz * h), (r * f + .034, zz * h + .025)], "steel", "#4a4038", 18, (x, y, z))
    if vol == "water":
        p.lathe([(0, h * .9), (r * .84, h * .9)][::-1], "ijs", "#5fb0cc", 16, (x, y, z))
    else:
        p.lathe([(0, h * .95), (r * .85, h * .95)][::-1], "wood", tone(col, .85), 16, (x, y, z))


def kist(p, x, y, z, b=.7, d=.5, h=.45, yaw=0., col="#a87a48"):
    q = Part()
    q.box(-b / 2 + .02, b / 2 - .02, -d / 2 + .02, d / 2 - .02, .01, h - .01, "wood", tone(col, .7), 0)
    for k in range(3):
        for s in (-1, 1):
            q.box(-b / 2, b / 2, *sorted((s * d / 2, s * (d / 2 - .025))), h * k / 3 + .008, h * (k + 1) / 3 - .008, "wood", tone(col, .95 + .06 * k), .006)
            q.box(*sorted((s * b / 2, s * (b / 2 - .025))), -d / 2, d / 2, h * k / 3 + .008, h * (k + 1) / 3 - .008, "wood", tone(col, 1.05 - .05 * k), .006)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q.box(sx * b / 2 - .03, sx * b / 2 + .03, sy * d / 2 - .03, sy * d / 2 + .03, 0, h, "wood", tone(col, .8), .006)
    for k in range(3):
        q.box(-b / 2, b / 2, -d / 2 + d * k / 3 + .006, -d / 2 + d * (k + 1) / 3 - .006, h - .02, h + .01, "wood", tone(col, 1.02 - .06 * k), .005)
    p.put(q, [(x, y, z)], yaw)


def zak(p, x, y, z, s=1., yaw=0., col="#d8c39a"):
    q = Part()
    q.lathe([(0, 0), (.20, .01), (.25, .12), (.25, .34), (.19, .48), (.07, .54), (.12, .62), (.10, .63), (0, .56)], "fabric", col, 14, (0, 0, 0), 60, squash=.78)
    q.lathe([(.075, .53), (.085, .55), (.075, .57)], "wood", "#7a5636", 10, (0, 0, 0), squash=.8)
    p.put(q, [(x, y, z)], yaw, s)


def wagenwiel(p, x, y, z, r=.55, yaw=0., kantel=.18, col="#8a5a34"):
    """A wheel leaning against something."""
    q = Part()
    w = [(r * math.cos(t), 0, r + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]
    q.sweep(w, rect(-.045, .045, -.04, .04), "wood", col, up=(0, 1, 0), loop=True)
    q.sweep([(v[0] * 1.075, 0, r + (v[2] - r) * 1.075) for v in w], rect(-.012, .012, -.045, .045), "steel", "#4a4038", up=(0, 1, 0), loop=True)
    q.cyl((0, -.10, r), (0, .10, r), .10, "wood", tone(col, .8), 12)
    for k in range(10):
        t = 2 * PI * k / 10
        q.cyl((.08 * math.cos(t), 0, r + .08 * math.sin(t)), (r * .97 * math.cos(t), 0, r + r * .97 * math.sin(t)), .024, "wood", tone(col, 1.08), 7)
    p.put(q, [(x, y, z)], yaw, R=rotz(yaw) @ rotx(kantel))


def olielamp(p, x, y, z, uit=.3, yaw=0.):
    q = Part()
    q.pipe(curve([(0, 0, .22), (0, uit * .6, .32), (0, uit, .24), (0, uit, .16)], 8), .014, "steel", "#3a332c", 6)
    q.lathe([(.02, .16), (.09, .12), (.10, .10)][::-1], "steel", "#3a332c", 10, (0, uit, 0))
    q.lathe([(.055, .10), (.085, .0), (.05, -.10)][::-1], "glow", rgb("#ffcf7a", .9), 10, (0, uit, 0))
    q.lathe([(.055, -.10), (.075, -.13), (.075, -.18), (0, -.18)][::-1], "steel", "#6a4a2a", 10, (0, uit, 0))
    p.put(q, [(x, y, z)], yaw)


# ------------------------------------------------------------------ the houses
def west(naam, w, d, seed, col, rand, vorm, htop, tekst, bordcol, letter, lagen=1, h0=3.5, h1=3.0, deur=None, ramen=(), boven=(), diep=2.5, dak=1.7, palen=4, extra=None, achterdeur=True, open_x=0., balkon_=False):
    """A house of the main street."""
    g = Huis(naam, w + .6, d + diep, seed)
    p, rng = g.p, g.rng
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [houtmuur(col, rand, ramen, deur)], 0, 1)
    if lagen > 1:
        g.wand((-w / 2, 0), (w / 2, 0), h0, h1, [houtmuur(col, rand, boven)], 0, 1)
    H = h0 + (h1 if lagen > 1 else 0)
    zijc = tone(col, .86)
    n = max(1, int(d / 4.2))
    zr = [(-d / 2 + d * (k + .5) / n, 1.0, 1.0, 2.35) for k in range(n)]
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h0, [houtmuur(zijc, rand, zr)], 0, 1)
        if lagen > 1:
            g.wand(a, b, h0, h1, [houtmuur(zijc, rand, zr)], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h0, [houtmuur(zijc, rand, [(w * .28, .9, 1.0, 2.2)], (-w * .15, 1.0, 2.6, "#7a5636", False) if achterdeur else None)], 0, 1)
    if lagen > 1:
        g.wand((w / 2, -d), (-w / 2, -d), h0, h1, [houtmuur(zijc, rand, [(-w * .25, .9, 1.0, 2.2), (w * .25, .9, 1.0, 2.2)])], 0, 1)
    dakachter(g, w, d, H - .02, dak)
    valsfront(p, w + .12, H, htop, vorm, col, rand, rng)
    bw = min(w * .56, len(tekst) * .62 + .8)
    if balkon_:                                            # on the rail of the balcony: the front above hides behind its own roof
        letters(p, -bw / 2 - .4, bw / 2 + .4, h0 + .16, h0 + 1.30, diep - .04, tekst, bordcol, letter, rand)
    else:
        letters(p, -bw / 2, bw / 2, H + htop * .16, H + htop * .16 + min(.95, htop * .44), .05, tekst, bordcol, letter, rand)
    veranda(g, w, diep, h0 - .32 if not balkon_ else h0, col, rand, rng, palen, open_x=open_x, dek=balkon_)
    if balkon_:
        planken(p, -w / 2, w / 2, .02, diep, h0 + .20, rng, "y", .2, tone(GRIJSHOUT, 1.1))
        g.doos(-w / 2, w / 2, 0, diep, h0 + .2, h0 - .05, True)
        for a, b, yaw in ((-w / 2, w / 2, 0.),):
            for x in np.linspace(a + .14, b - .14, palen):
                pilaar(p, x, diep - .16, h0 + .2, h0 + h1 - .15, rand, .07)
            for x in np.arange(a + .3, b - .2, .17):
                p.lathe([(.022, 0), (.035, .2), (.018, .4), (.035, .62), (.022, .78)], "paint", rand, 7, (x, diep - .16, h0 + .3))
            p.box(a, b, diep - .22, diep - .10, h0 + 1.06, h0 + 1.14, "paint", rand, .012)
            p.box(a, b, diep - .20, diep - .12, h0 + .25, h0 + .31, "paint", rand, .01)
            g.doos(a, b, diep - .24, diep - .08, h0 + 1.15, h0 + .2)
        p.box(-w / 2, w / 2, diep - .26, diep - .06, h0 + h1 - .15, h0 + h1, "paint", rand, .015)
        for k in range(int(w / .22)):
            a = -w / 2 - .15 + (w + .3) * k / int(w / .22)
            p.sweep([(a + .11, -.02, h0 + h1 + .30), (a + .11, diep + .2, h0 + h1 + .02)], rect(-.105, .105, -.02, .02), "wood", tone("#8a7a68", rng.uniform(.82, 1.12)), up=(0, 0, 1))
        p.sweep([(0, 0, h0 + h1 + .272), (0, diep + .16, h0 + h1 - .003)], rect(-w / 2 - .12, w / 2 + .12, -.012, .012), "wood", tone("#8a7a68", .7), up=(0, 0, 1))
    g.doos(-w / 2, w / 2, -d, 0, H + dak * .6)
    zandrand(p, [(w / 2 + .06, 0), (w / 2 + .06, -d - .06), (-w / 2 - .06, -d - .06), (-w / 2 - .06, 0)], rng)
    zandrand(p, [(-w / 2, diep + .01), (w / 2, diep + .01)][::-1], rng, .5, .09)
    if extra:
        extra(g, p, rng, H)
    return g


def winkel():
    """The shop with everything: sacks, barrels, brooms, a ladder, a cat on the counter."""
    def erbij(g, p, rng, H):
        z = .16
        ton(p, -3.6, .55, z), ton(p, -2.85, .50, z, .30, .8), zak(p, 2.6, .5, z, 1.15, .3), zak(p, 3.15, .55, z, 1.2, -.4), zak(p, 2.9, .95, z, 1., .9, "#c9a878")
        kist(p, -3.5, 1.25, z, .8, .55, .42, .1), kist(p, -3.45, 1.22, z + .42, .6, .45, .36, -.2, "#b98a5a")
        for k in range(14):
            p.ball((-3.5 + rng.uniform(-.2, .2), 1.22 + rng.uniform(-.14, .14), z + .80 + rng.uniform(0, .05)), .055, "gloss", ("#d8332a", "#e8b52e", "#7ab83f")[k % 3], 8, 6)
        for k, c in enumerate(("#c8302f", "#2f7fb8", "#3f9a5a")):       # brooms and a shovel
            x = 1.75 + k * .16
            p.cyl((x, .35, z), (x + .02, .09, z + 1.5), .014, "wood", "#c89a64", 6)
            p.cyl((x, .37, z), (x, .30, z + .32), .07, "riet", "#e0c070", 9, .03)
        olielamp(p, -1.0, .08, 2.15), olielamp(p, 1.0, .08, 2.15)
        g.lamp(0, 1.4, 2.6, 260)
        wagenwiel(p, 4.35, 2.2, 0, .55, .5) if False else None
        kat(p, -2.3, .5, z + .0)
    g = west("Winkel", 9.4, 10., 2201, "#5f8f86", CREME, "trap", 2.7, "WINKEL", "#2f4f4a", "#ffe9a8", 1, 3.7, deur=(0, 1.7, 2.95, "#c8302f", True), ramen=[(-2.9, 2.1, .75, 2.65), (2.9, 2.1, .75, 2.65)], extra=erbij, open_=None) if False else west("Winkel", 9.4, 10., 2201, "#5f8f86", CREME, "trap", 2.7, "WINKEL", "#2f4f4a", "#ffe9a8", 1, 3.7, deur=(0, 1.7, 2.95, "#c8302f", True), ramen=[(-2.9, 2.1, .75, 2.65), (2.9, 2.1, .75, 2.65)], extra=erbij)
    return g.klaar()


def kat(p, x, y, z, yaw=0., col="#e08a3a"):
    """A cat that sleeps, rolled up."""
    q = Part()
    b = Part()
    b.ball((0, 0, 0), 1, "fabric", col, 14, 9)
    q.put(b, [(0, 0, .10)], 0, np.array([[.23, .19, .115]]))
    q.put(b, [(.16, .12, .11)], .3, np.array([[.10, .095, .085]]))
    for e in (-1, 1):
        q.cyl((.16 + e * .05, .12, .17), (.16 + e * .065, .12, .235), .035, "fabric", tone(col, .9), 6, .003)
    q.pipe(curve([(-.2, .02, .05), (-.16, .20, .05), (.02, .25, .05), (.12, .22, .06)], 9), .03, "fabric", tone(col, 1.15), 7)
    p.put(q, [(x, y, z)], yaw)


def hotel():
    def erbij(g, p, rng, H):
        z = .16
        for x in (-4.4, 4.4):
            schommelstoel(p, x, 1.0, z, .2 if x < 0 else -.2)
        olielamp(p, -1.4, .08, 2.2), olielamp(p, 1.4, .08, 2.2)
        g.lamp(0, 1.5, 2.7, 280), g.lamp(0, 1.4, 6.0, 160)
        q = Part()                                          # the picture of the house: a bed under the moon
        t = np.linspace(-.42 * PI, .42 * PI, 13)
        upright(q, np.vstack([np.column_stack([-.15 + .62 * np.cos(t + PI / 2 + .5), .95 + .62 * np.sin(t + PI / 2 + .5)]), np.column_stack([.06 + .50 * np.cos(t[::-1] + PI / 2 + .62), .80 + .50 * np.sin(t[::-1] + PI / 2 + .62)])]), (), .04, .04, "gloss", "#ffd34a")
        upright(q, np.array([(-.95, 0), (.95, 0), (.95, .26), (-.95, .26)]), (), .04, .04, "paint", "#ffffff"), upright(q, np.array([(-.40, .10), (.97, .10), (.97, .34), (-.40, .34)]), (), .08, .03, "paint", "#3f7fc8")
        upright(q, np.array([(-.90, .24), (-.45, .24), (-.45, .44), (-.90, .44)]), (), .08, .03, "paint", "#fff3d8")
        for x, b in ((-1.05, .75), (.98, .5)):
            upright(q, np.array([(x, -.16), (x + .10, -.16), (x + .10, b), (x, b)]), (), .04, .07, "wood", "#6b3a22")
        p.put(q, [(0, .03, H + .75)], 0, 1.15)
        for x in (-4.6, -1.6, 1.6, 4.6):
            bloembak(p, x - .5, x + .5, 2.44, 2.68, 4.55, .18, rng, "#7a4a2a", COLS[1], 1.0)
    return west("Hotel", 13.4, 11.5, 2202, "#e3d2ac", "#7a3a2c", "boog", 2.6, "HOTEL", "#7a3a2c", "#ffe9a8", 2, 3.6, 3.1, deur=(0, 1.8, 2.9, "#2f7a6a", True), ramen=[(-4.6, 1.2, .8, 2.5), (-2.6, 1.2, .8, 2.5), (2.6, 1.2, .8, 2.5), (4.6, 1.2, .8, 2.5)],
                boven=[(-4.6, 1.1, .75, 2.2), (-2.3, 1.1, .75, 2.2), (0, 1.3, .22, 2.3), (2.3, 1.1, .75, 2.2), (4.6, 1.1, .75, 2.2)], palen=5, extra=erbij, balkon_=True).klaar()


def schommelstoel(p, x, y, z, yaw=0., col="#8a5a34"):
    q = Part()
    for s in (-.26, .26):
        q.pipe(curve([(s, -.42, .10), (s, -.1, .02), (s, .25, .03), (s, .48, .12)], 10), .025, "wood", col, 6)
        for y0 in (-.2, .22):
            q.cyl((s, y0, .04), (s, y0, .42), .022, "wood", col, 6)
        q.cyl((s, .22, .42), (s, .22, .66), .02, "wood", col, 6), q.box(s - .035, s + .035, -.25, .28, .65, .69, "wood", col, .008)
        q.pipe([(s, -.2, .42), (s, -.36, 1.1)], .022, "wood", col, 6)
    for k in range(5):
        q.box(-.25, .25, -.22 + k * .095, -.14 + k * .095, .42, .45, "wood", tone(col, 1.1), .006)
        q.pipe([(-.2 + k * .1, -.21, .44), (-.2 + k * .1, -.35, 1.06)], .012, "wood", tone(col, 1.1), 5)
    q.box(-.29, .29, -.40, -.35, 1.03, 1.15, "wood", col, .012)
    p.put(q, [(x, y, z)], yaw)


def smidse():
    """The smith: open in front, a fire that glows, an anvil, horseshoes, a big wheel to mend."""
    w, d, h0 = 9.6, 8.6, 3.7
    g = Huis("Smidse", w + 1, d + 2, 2203)
    p, rng = g.p, g.rng
    col, rand = "#8a6a4c", "#5a3f2c"
    for a, b, l in (((w / 2, 0), (w / 2, -d), [(1.4, 1.2, 1.1, 2.2)]), ((-w / 2, -d), (-w / 2, 0), [(-1.4, 1.2, 1.1, 2.2)]), ((w / 2, -d), (-w / 2, -d), [(-2.6, 1.0, 1.2, 2.2)])):
        g.wand(a, b, 0, h0, [houtmuur(col, rand, l, kans=0.)], 0, 1)
    q = Part()                                              # the insides of the walls
    for a, b in (((-w / 2 + .36, -d + .36), (w / 2 - .36, -d + .36)), ((-w / 2 + .36, 0), (-w / 2 + .36, -d + .36)), ((w / 2 - .36, -d + .36), (w / 2 - .36, 0))):
        a, b = np.array(a), np.array(b)
        L = np.linalg.norm(b - a)
        t = Part()
        plank(t, -L / 2, L / 2, 0, h0, 0, rng, .26, "#6b4f38", (), "wood", True)
        yaw = math.atan2(*(b - a)[::-1])
        p.put(t, [(*(a + b) / 2, 0)], yaw)
    for x in (-w / 2 + .2, -1.6, 1.6, w / 2 - .2):         # three bays, open
        p.box(x - .15, x + .15, -.32, .0, 0, h0, "wood", rand, .02)
        g.doos(x - .15, x + .15, -.32, 0, h0)
        for e in (-1, 1):
            if abs(x + e * .8) < w / 2:
                p.sweep([(x + e * .1, -.16, h0 - .95), (x + e * .85, -.16, h0 - .15)], rect(-.07, .07, -.07, .07), "wood", rand, up=(0, 1, 0))
    p.box(-w / 2, w / 2, -.34, .02, h0 - .26, h0, "wood", rand, .02)
    dakachter(g, w, d, h0 - .02, 1.7)
    valsfront(p, w + .1, h0, 2.3, "punt", col, "#d8c8a0", rng)
    letters(p, -1.8, 1.8, h0 + .32, h0 + 1.12, .05, "SMID", "#3a2f28", "#ffb84a", "#d8c8a0")
    p.box(-w / 2 + .3, w / 2 - .3, -d + .3, .1, -.05, .03, "grond", "#6a5444", 0)
    # the hearth of stones with a hood, its fire, bellows
    x, y = 2.9, -d + 1.7
    p.box(x - 1.0, x + 1.0, y - .8, y + .8, 0, .85, "blok", "#9a8f82", .03)
    p.box(x - .85, x + .85, y - .62, y + .62, .85, .93, "stone", "#6a625a", .02)
    for k in range(34):
        c = ("#ff5a1e", "#ff9a2e", "#3a2a24", "#ffcf4a")[k % 4]
        p.ball((x + rng.uniform(-.5, .5), y + rng.uniform(-.38, .38), .97 + rng.uniform(0, .10)), rng.uniform(.06, .11), "glow" if k % 4 != 2 else "stone", rgb(c, .9) if k % 4 != 2 else c, 7, 5)
    hood = [(np.array([(-1.0, -.8), (1.0, -.8), (1.0, .8), (-1.0, .8)]), 2.0), (np.array([(-.35, -.35), (.35, -.35), (.35, .35), (-.35, .35)]), 3.1)]
    for k in range(4):
        a, b = hood[0][0][k], hood[0][0][(k + 1) % 4]
        c, e = hood[1][0][(k + 1) % 4], hood[1][0][k]
        vlak(p, [(x + a[0], y + a[1], 2.0), (x + b[0], y + b[1], 2.0), (x + c[0], y + c[1], 3.1), (x + e[0], y + e[1], 3.1)], np.array([x, y, 2.4]), "steel", "#5a524a")
    p.box(x - .35, x + .35, y - .35, y + .35, 3.1, h0 + 2.7, "blok", "#9a8f82", 0)
    p.box(x - .45, x + .45, y - .45, y + .45, h0 + 2.7, h0 + 2.85, "stone", "#7a736a", .02)
    g.plek["Rook0"], g.plek["Vuur"], g.plek["Aambeeld"] = (x, y, h0 + 3.0), (x, y, 1.0), (.2, -2.9, .92)
    g.lamp(x, y + 1.0, 1.6, 420, "#ff8a3a", .4)
    # the anvil on its block
    p.cyl((.2, -2.9, 0), (.2, -2.9, .58), .30, "bark", "#8a6a4c", 14), p.cyl((.2, -2.9, .575), (.2, -2.9, .585), .28, "wood", "#d6a873", 14)
    p.box(.05, .35, -3.02, -2.78, .58, .66, "steel", "#5a6068", .02), p.box(.10, .30, -2.98, -2.82, .66, .78, "steel", "#5a6068", .02), p.box(-.08, .46, -3.0, -2.80, .78, .92, "steel", "#7a828a", .015)
    p.cyl((.44, -2.9, .855), (.82, -2.9, .88), .085, "steel", "#7a828a", 12, .015)
    g.doos(-.1, .5, -3.15, -2.65, .92), g.doos(x - 1, x + 1, y - .8, y + .8, 2.0)
    # a workbench with tongs, horseshoes on the wall, a trough of water, a waggon wheel
    p.box(-w / 2 + .4, -w / 2 + 1.15, -6.6, -3.2, .82, .92, "wood", "#9a7048", .02)
    for yy in (-6.4, -3.4):
        p.box(-w / 2 + .45, -w / 2 + 1.1, yy - .06, yy + .06, 0, .82, "wood", "#7a5636", .015)
    g.doos(-w / 2 + .4, -w / 2 + 1.15, -6.6, -3.2, .92)
    for k in range(7):
        hoef(p, -w / 2 + .40, -6.2 + k * .5, 1.75 + .16 * (k % 2), PI / -2 + PI)
    for k in range(4):
        p.pipe([(-w / 2 + .6 + .1 * k, -6.1 + k * .75, .95), (-w / 2 + .95, -5.7 + k * .75, .95)], .014, "steel", "#4a5058", 5)
    p.box(-2.9, -1.5, -2.6, -2.0, 0, .55, "wood", "#7a5636", .03), p.box(-2.82, -1.58, -2.52, -2.08, .47, .50, "ijs", "#5fb0cc", 0)
    g.doos(-2.9, -1.5, -2.6, -2.0, .55)
    wagenwiel(p, 4.35, .22, 0, .62, 0, -.16), wagenwiel(p, -4.3, .22, 0, .5, 0, -.16, "#a8703c"), ton(p, -3.5, .35, 0, .32, .85, vol="water")
    hoef(p, 0, .10, h0 + 1.52, 0, 3.2, GOLD)
    for a, b, c, e in ((-w / 2, -w / 2 + .36, -d, 0), (w / 2 - .36, w / 2, -d, 0), (-w / 2, w / 2, -d, -d + .36)):
        g.doos(a, b, c, e, h0)
    g.doos(-w / 2, w / 2, -d, .1, h0 + 1.6, h0 - .3)
    zandrand(p, [(w / 2 + .06, 0), (w / 2 + .06, -d - .06), (-w / 2 - .06, -d - .06), (-w / 2 - .06, 0)], rng)
    g.lamp(-1.5, -3.5, 3.0, 220)
    return g.klaar()


def hoef(p, x, y, z, yaw=0., s=1., col="#6a7078"):
    """A horseshoe on a wall, its opening up."""
    q = Part()
    t = np.linspace(PI * .82, PI * 2.18, 15)
    q.sweep([(.085 * math.cos(v), .02, .10 * math.sin(v)) for v in t], rect(-.010, .010, -.018, .018), "steel" if s < 2 else "gloss", col, up=(0, 1, 0))
    p.put(q, [(x, y, z)], yaw, s)


def saloon():
    """The saloon: swing doors, a long bar, a piano, a wheel full of lamps, a stage. He can walk in."""
    w, d, h0, h1, diep = 15.0, 12.6, 4.3, 3.1, 2.7
    col, rand = "#b5463a", "#f4e4bc"
    g = Huis("Saloon", w + .6, d + diep, 2204)
    p, rng = g.p, g.rng
    zf, dik = .16, .34
    open_ = [(-1.05, 1.05, 0, 2.75)]
    rs = [(-5.3, 2.2, .95, 2.75), (-2.75, 1.5, .95, 2.75), (2.75, 1.5, .95, 2.75), (5.3, 2.2, .95, 2.75)]

    # walls: boards outside, panels inside, real openings
    def dubbel(a, b, z, h, gaten, ramen):
        """One wall with both its faces."""
        def maak(q, W, H_, r):
            slab(q, W, H_, "wood", tone(col, .7), [gat(*v) for v in gaten])
            rabat(q, -W / 2, W / 2, 0, H_, 0, r, col if ramen != "zij" else tone(col, .86), gaten)
            for s in (-1, 1):
                q.box(s * W / 2 - .09, s * W / 2 + .09, -.05, .085, 0, H_, "paint", rand, .012)
        g.wand(a, b, z, h, [maak], 0, 1)
        a, b = np.array(a, float), np.array(b, float)
        L = np.linalg.norm(b - a)
        yaw = math.atan2(*(b - a)[::-1])
        e = (b - a) / L
        n = np.array([-e[1], e[0]])
        q = Part()
        spiegel = [(-v[1] - .004, -v[0] + .004, v[2] - .004 if v[2] > 0 else 0, v[3] + .004) for v in gaten]      # a hair wider, or the two skins count as one
        upright(q, rect(-L / 2 + dik, L / 2 - dik, 0, h), [gat(*v) for v in spiegel], 0, .02, "fabric", "#8a2f3a")
        plank(q, -L / 2 + dik, L / 2 - dik, 0, 1.12, .0, rng, .22, "#7a4a2c", spiegel, "wood", True, .035)
        s = [(-L / 2 + dik, L / 2 - dik)]
        for g0, g1, lo, hi in spiegel:
            if lo < 1.1:
                s = [t for v, w_ in s for t in ((v, min(w_, g0)), (max(v, g1), w_)) if t[1] - t[0] > .03]
        for v, w_ in s:
            q.box(v, w_, 0, .075, 1.10, 1.18, "wood", "#5a3420", .012)
        q.box(-L / 2 + dik, L / 2 - dik, 0, .10, h - .22, h - .02, "wood", "#5a3420", .02)
        m = (a + b) / 2 - n * dik
        p.put(q, [(*m, z)], yaw + PI)
    zijg = [(-4.0, -2.7, 1.0, 2.6), (1.0, 2.3, 1.0, 2.6)]
    dubbel((-w / 2, 0), (w / 2, 0), 0, h0, open_ + [(x - b / 2, x + b / 2, a, c) for x, b, a, c in rs], None)
    dubbel((w / 2, 0), (w / 2, -d), 0, h0, zijg, "zij")
    dubbel((-w / 2, -d), (-w / 2, 0), 0, h0, [(-v[1], -v[0], v[2], v[3]) for v in zijg], "zij")
    dubbel((w / 2, -d), (-w / 2, -d), 0, h0, [], "zij")
    # windows you can look through, with a gold line and curtains inside
    def doorkijk(q, x, b, z0, z1):
        for u in np.linspace(x - b / 2 + .04, x + b / 2 - .04, 3 if b > 1.8 else 2):
            q.box(u - .035, u + .035, -.24, -.13, z0, z1, "paint", rand, .008)
        for zz in (z0 + .035, z0 + (z1 - z0) * .62, z1 - .035):
            q.box(x - b / 2, x + b / 2, -.24, -.13, zz - .035, zz + .035, "paint", rand, .008)
        for s in (-1, 1):
            q.box(x + s * (b / 2 + .06) - .07, x + s * (b / 2 + .06) + .07, .0, .075, z0 - .06, z1 + .06, "paint", rand, .008)
        q.box(x - b / 2 - .24, x + b / 2 + .24, 0, .15, z1 + .04, z1 + .20, "paint", rand, .012), q.box(x - b / 2 - .20, x + b / 2 + .20, 0, .15, z0 - .14, z0 - .05, "paint", rand, .012)
        for s in (-1, 1):                                  # curtains
            P = np.array([[(x + s * (b / 2 + .10 - .42 * u * (1 - .55 * math.sin(v * PI * .9))), -.42 - .04 * math.sin(u * 16), z1 + .12 - v * (z1 - z0 + .3)) for v in np.linspace(0, 1, 7)] for u in np.linspace(0, 1, 13)])
            q.sheet(P, "fabric", "#c8302f", None, two=True)
        q.cyl((x - b / 2 - .2, -.42, z1 + .14), (x + b / 2 + .2, -.42, z1 + .14), .02, "gloss", GOLD, 7)
    for x, b, a, c in rs:
        doorkijk(p, x, b, a, c)
    for s, x in ((-1, w / 2), (1, -w / 2)):
        for a, b, c, e in zijg:
            q = Part()
            m = (a + b) / 2
            doorkijk(q, 0, b - a, c, e)
            p.put(q, [(x, -(d / 2 + m) if s < 0 else -d / 2 - m, 0)], s * PI / 2)
    # floor and ceiling
    planken(p, -w / 2 + .1, w / 2 - .1, -d + .1, .02, zf, rng, "x", .19, "#9a6a40")
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -.1, h0 - .03, h0 + .02, "wood", "#c9a878", 0)
    for y in np.arange(-d + 1.4, -.8, 1.9):
        p.box(-w / 2 + .3, w / 2 - .3, y - .11, y + .11, h0 - .30, h0 - .02, "wood", "#6b4426", .02)
    g.doos(-w / 2, w / 2, -d, 0, zf, 0, True)
    # the storey above, a balcony, the front on top
    boven = [(-5.4, 1.1, .8, 2.3), (-2.8, 1.1, .8, 2.3), (0, 1.5, .24, 2.4), (2.8, 1.1, .8, 2.3), (5.4, 1.1, .8, 2.3)]
    g.wand((-w / 2, 0), (w / 2, 0), h0, h1, [houtmuur(col, rand, boven)], 0, 1)
    zr = [(-3.8, 1.0, .8, 2.2), (0, 1.0, .8, 2.2), (3.8, 1.0, .8, 2.2)]
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (-w / 2, -d))):
        g.wand(a, b, h0, h1, [houtmuur(tone(col, .86), rand, zr)], 0, 1)
    H = h0 + h1
    dakachter(g, w, d, H - .02, 2.2)
    valsfront(p, w + .12, H, 3.0, "boog", col, rand, rng)
    letters(p, -3.5, 3.5, h0 + .14, h0 + 1.34, diep - .04, "SALOON", "#3a1f1c", "#ffd34a", rand)
    q = Part()                                              # the picture above it: a glass of lemonade with a straw, among stars
    upright(q, np.array([(-.24, 0), (.24, 0), (.33, .72), (-.33, .72)]), (), .04, .03, "gloss", "#ffd34a")
    upright(q, np.array([(-.31, .56), (.31, .56), (.335, .74), (-.335, .74)]), (), .05, .03, "paint", "#ffffff")
    q.pipe([(.05, .07, .60), (.26, .07, 1.05)], .028, "gloss", "#e8362f", 6)
    for s in (-1, 1):
        upright(q, np.array([(s * .9 + (.22 if k % 2 == 0 else .09) * math.sin(k * PI / 5), .40 + (.22 if k % 2 == 0 else .09) * math.cos(k * PI / 5)) for k in range(10)])[::-1], (), .04, .03, "gloss", GOLD)
    p.put(q, [(0, .03, H + .95)], 0, 1.45)
    looplicht(p, [(x, diep + .05, zz) for x, zz in ((-3.7, h0 + .06), (-3.7, h0 + 1.44), (3.7, h0 + 1.44), (3.7, h0 + .06), (-3.7, h0 + .06))], .045, ("#ffd97a",), 4)
    veranda(g, w, diep, h0, col, rand, rng, 6, zf, True, 2.6, 0., 0, dek=True)
    planken(p, -w / 2, w / 2, .02, diep, h0 + .20, rng, "y", .2, tone(GRIJSHOUT, 1.1))
    g.doos(-w / 2, w / 2, 0, diep, h0 + .2, h0 - .05, True)
    for x in np.linspace(-w / 2 + .14, w / 2 - .14, 6):
        pilaar(p, x, diep - .16, h0 + .2, H - .15, rand, .07)
    for x in np.arange(-w / 2 + .3, w / 2 - .2, .17):
        p.lathe([(.022, 0), (.035, .2), (.018, .4), (.035, .62), (.022, .78)], "paint", rand, 7, (x, diep - .16, h0 + .3))
    p.box(-w / 2, w / 2, diep - .22, diep - .10, h0 + 1.06, h0 + 1.14, "paint", rand, .012), p.box(-w / 2, w / 2, diep - .26, diep - .06, H - .15, H, "paint", rand, .015)
    n = int(w / .22)
    for k in range(n):
        a = -w / 2 - .15 + (w + .3) * (k + .5) / n
        p.sweep([(a, -.02, H + .30), (a, diep + .2, H + .02)], rect(-.105, .105, -.02, .02), "wood", tone("#8a7a68", rng.uniform(.82, 1.12)), up=(0, 0, 1))
    p.sweep([(0, 0, H + .272), (0, diep + .16, H - .003)], rect(-w / 2 - .12, w / 2 + .12, -.012, .012), "wood", tone("#8a7a68", .7), up=(0, 0, 1))
    g.doos(-w / 2, w / 2, diep - .24, diep - .08, h0 + 1.15, h0 + .2)
    # ---------------- inside
    xb, yb = -w / 2 + 2.35, -d / 2 - 1.2                    # the bar, along the left wall
    L = 7.2
    p.box(xb - .32, xb + .30, yb - L / 2, yb + L / 2, zf, zf + 1.02, "wood", "#6b3a22", .02)
    for k in range(6):
        y0 = yb - L / 2 + .12 + (L - .24) * k / 6
        p.box(xb + .30, xb + .335, y0 + .06, y0 + (L - .24) / 6 - .06, zf + .18, zf + .90, "wood", "#8f5230", .02)
        p.box(xb + .335, xb + .355, y0 + .20, y0 + (L - .24) / 6 - .20, zf + .32, zf + .76, "wood", "#a8683c", .015)
    p.box(xb - .42, xb + .48, yb - L / 2 - .08, yb + L / 2 + .08, zf + 1.02, zf + 1.11, "gloss", "#7a3f22", .03)
    p.pipe([(xb + .50, yb - L / 2, zf + .16), (xb + .50, yb + L / 2, zf + .16)], .03, "gloss", GOLD, 8)
    g.doos(xb - .42, xb + .5, yb - L / 2 - .08, yb + L / 2 + .08, zf + 1.11)
    for k in range(5):
        kruk(p, xb + 1.0, yb - L / 2 + .7 + k * 1.45, zf)
        g.doos(xb + .8, xb + 1.2, yb - L / 2 + .5 + k * 1.45, yb - L / 2 + .9 + k * 1.45, zf + .74)
    # the back bar: a mirror between turned posts, bottles in every colour of lemonade
    xw = -w / 2 + dik
    p.box(xw, xw + .5, yb - L / 2, yb + L / 2, zf, zf + .95, "wood", "#6b3a22", .02), p.box(xw, xw + .56, yb - L / 2 - .05, yb + L / 2 + .05, zf + .95, zf + 1.0, "wood", "#8f5230", .012)
    p.box(xw + .02, xw + .05, yb - 1.9, yb + 1.9, zf + 1.15, zf + 2.6, "steel", "#cfe0e4", 0)
    for y in (yb - L / 2, yb - 2.0, yb + 2.0, yb + L / 2):
        p.box(xw, xw + .22, y - .10, y + .10, zf + 1.0, zf + 2.75, "wood", "#7a4428", .03)
    p.box(xw, xw + .32, yb - L / 2 - .15, yb + L / 2 + .15, zf + 2.72, zf + 2.95, "wood", "#7a4428", .03)
    for y0, y1 in ((yb - L / 2 + .15, yb - 2.15), (yb + 2.15, yb + L / 2 - .15)):
        for zz in (1.0, 1.55, 2.1):
            p.box(xw, xw + .26, y0, y1, zf + zz - .02, zf + zz + .02, "wood", "#8f5230", .006)
            for y in np.arange(y0 + .08, y1 - .03, .125):
                fles(p, xw + .13, y, zf + zz + .02, rng)
    for y in np.arange(yb - 1.8, yb + 1.85, .24):
        glas_(p, xw + .28, y, zf + 1.0, rng)
    for k, y in enumerate((yb - 1.9, yb - .3, yb + 1.6)):
        glas_(p, xb + .1, y, zf + 1.11, rng, vol=True)
    # piano on the right behind, a stage beside it with a curtain
    piano(p, w / 2 - 1.05, -4.1, zf, -PI / 2)
    g.doos(w / 2 - 1.5, w / 2 - .34, -5.0, -3.2, zf + 1.35), kruk(p, w / 2 - 2.05, -4.1, zf, .52)
    sx0, sx1, sy = .4, w / 2 - dik, -d + 3.6
    planken(p, sx0, sx1, -d + dik, sy, zf + .42, rng, "x", .2, "#a8703c")
    p.box(sx0, sx1, sy - .06, sy, zf, zf + .38, "wood", "#5a3420", .012)
    g.doos(sx0, sx1, -d + dik, sy, zf + .42, 0, True)
    for x in np.linspace(sx0 + .3, sx1 - .3, 8):           # footlights
        p.lathe([(.10, 0), (.11, .10), (0, .14)], "gloss", GOLD, 10, (x, sy - .15, zf + .42)), p.ball((x, sy - .27, zf + .50), .045, "lamp", rgb("#ffe2a0"), 7, 5)
    for s, x0_, x1_ in ((-1, sx0 - .05, sx0 + 1.35), (1, sx1 - 1.35, sx1)):
        P = np.array([[(x0_ + (x1_ - x0_) * u, -d + dik + .62 + .09 * math.sin(u * 30), zf + .44 + (h0 - .75) * v) for v in (0, 1)] for u in np.linspace(0, 1, 46)])
        p.sheet(P, "fabric", "#a8202c", None, two=True)
    P = np.array([[(sx0 + (sx1 - sx0) * u, -d + dik + .70 + .08 * math.sin(u * 60), h0 - .28 - v * (.42 + .26 * abs(math.sin(u * PI * 5)))) for v in np.linspace(0, 1, 4)] for u in np.linspace(0, 1, 91)])
    p.sheet(P, "fabric", "#c8302f", None, two=True)
    p.box(sx0 + .1, sx1 - .1, -d + dik + .01, -d + dik + .03, zf + .42, h0 - .1, "paint", "#e8b87a", 0)
    q = Part()                                              # painted on the back cloth: mesas and a sun
    for o, c in (([(-3.2, 0), (3.2, 0), (3.2, .9), (-3.2, .7)], "#c8683c"), ([(-2.8, .6), (-1.2, .6), (-1.35, 1.7), (-2.6, 1.7)], "#a8482c"), ([(.6, .7), (2.6, .7), (2.35, 2.0), (1.5, 2.0), (1.45, 1.6), (.8, 1.6)], "#b5562f")):
        upright(q, np.array(o), (), .02, .015, "paint", c)
    upright(q, circle(-.3, 1.75, .45, 26), (), .012, .01, "paint", "#ffd34a")
    p.put(q, [((sx0 + sx1) / 2, -d + dik + .02, zf + .44)])
    # tables with cards that hold pictures, chairs
    for (x, y) in ((1.1, -2.6), (-.9, -6.2), (3.4, -6.4)):
        p.lathe([(0, .74), (.62, .74), (.64, .76), (.62, .79), (0, .79)], "wood", "#8f5230", 26, (x, y, zf)), p.cyl((x, y, zf), (x, y, zf + .74), .06, "wood", "#6b3a22", 10), p.lathe([(.32, 0), (.30, .05), (.06, .12)], "wood", "#6b3a22", 14, (x, y, zf))
        g.doos(x - .5, x + .5, y - .5, y + .5, zf + .79)
        a0 = rng.uniform(0, 6)
        for k in range(3):
            a = a0 + k * 2 * PI / 3
            stoel(p, x + .95 * math.cos(a), y + .95 * math.sin(a), zf, a + PI / 2 + rng.uniform(-.2, .2))
        glas_(p, x + .2, y + .1, zf + .79, rng, True), glas_(p, x - .25, y + .15, zf + .79, rng, True)
        for k in range(5):
            r = Part()
            r.box(-.035, .035, -.05, .05, 0, .004, "paint", CREME, 0), r.box(-.02, .02, -.03, .03, .003, .006, "paint", ("#d8332a", "#2f7fb8", "#3f9a5a")[k % 3], 0)
            p.put(r, [(x - .1 + k * .07, y - .22 + .03 * (k % 2), zf + .79)], rng.uniform(-.5, .5))
    # a wheel full of lamps on chains
    for x, y in ((1.2, -4.4), (-3.0, -4.4)) if False else ((1.4, -5.0),):
        q = Part()
        ring = [(.95 * math.cos(t), .95 * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 31)[:-1]]
        q.sweep(ring, rect(-.05, .05, -.05, .05), "wood", "#6b4426", up=(0, 0, 1), loop=True), q.cyl((0, 0, -.09), (0, 0, .09), .12, "wood", "#5a3420", 12)
        for k in range(8):
            t = 2 * PI * k / 8
            q.cyl((.1 * math.cos(t), .1 * math.sin(t), 0), (.94 * math.cos(t), .94 * math.sin(t), 0), .028, "wood", "#7a4e2c", 7)
            q.lathe([(.04, .05), (.045, .10), (.03, .14)], "gloss", GOLD, 9, (.95 * math.cos(t), .95 * math.sin(t), 0)), q.lathe([(.045, .14), (.075, .22), (.035, .34)], "glow", rgb("#ffd98a", .95), 9, (.95 * math.cos(t), .95 * math.sin(t), 0))
            if k % 2 == 0:
                q.pipe([(.94 * math.cos(t), .94 * math.sin(t), .04), (0, 0, 1.05)], .012, "steel", "#3a332c", 5)
        p.put(q, [(x, y, h0 - 1.35)])
        g.lamp(x, y, h0 - 1.2, 900, "#ffc987", .6)
    g.lamp(xb + .9, yb, 2.9, 420), g.lamp((sx0 + sx1) / 2, sy - .4, 2.6, 420, "#ffd9a0"), g.lamp(0, 1.5, 2.8, 300), g.lamp(-3, 1.4, h0 + 2.2, 160), g.lamp(3, 1.4, h0 + 2.2, 160)
    for x in (-1.5, 1.5):
        olielamp(p, x, .08, 2.25)
    for s in (-1, 1):
        p.box(s * 1.05 - .09, s * 1.05 + .09, -.36, .08, zf, 2.80, "paint", rand, .012)
    p.box(-1.14, 1.14, -.36, .13, 2.75, 2.95, "paint", rand, .012)
    # walls that hold him, the way in is free
    for a, b, c, e in ((-w / 2, -1.05, -dik, 0), (1.05, w / 2, -dik, 0), (-w / 2, -w / 2 + dik, -d, 0), (w / 2 - dik, w / 2, -d, 0), (-w / 2, w / 2, -d, -d + dik), (-w / 2, -w / 2 + .9, yb - L / 2, yb + L / 2)):
        g.doos(a, b, c, e, h0)
    g.doos(-w / 2, w / 2, -d, 0, H + 1.4, h0 - .05)
    g.plek.update(Klapdeur=(0, -.17, zf + .38), Piano=(w / 2 - 1.05, -4.1, zf), Bar=(xb, yb, zf + 1.11), BarL=(L / 2 - .4, 0, 0), Podium=((sx0 + sx1) / 2, -d + 2.0, zf + .42), Barman=(xb - .95, yb, zf))
    zandrand(p, [(w / 2 + .06, 0), (w / 2 + .06, -d - .06), (-w / 2 - .06, -d - .06), (-w / 2 - .06, 0)], rng), zandrand(p, [(w / 2, diep + .01), (-w / 2, diep + .01)], rng, .5, .09)
    ton(p, -6.6, 1.0, zf), ton(p, 6.7, .8, zf, .3, .8)
    schommelstoel(p, 5.2, 1.3, zf, -.3)
    return g.klaar()


def kruk(p, x, y, z, h=.74):
    p.lathe([(0, h - .07), (.17, h - .07), (.20, h - .03), (.18, h), (0, h)], "wood", "#8f5230", 16, (x, y, z))
    for k in range(4):
        t = PI / 4 + k * PI / 2
        p.cyl((x + .11 * math.cos(t), y + .11 * math.sin(t), z + h - .05), (x + .19 * math.cos(t), y + .19 * math.sin(t), z), .02, "wood", "#6b3a22", 7)
    p.pipe([(x + .16 * math.cos(t), y + .16 * math.sin(t), z + .24) for t in np.linspace(0, 2 * PI, 13)[:-1]], .011, "wood", "#6b3a22", 5, loop=True)


def stoel(p, x, y, z, yaw, col="#7a4a2a"):
    q = Part()
    q.box(-.21, .21, -.20, .20, .42, .46, "wood", tone(col, 1.15), .015)
    for sx in (-1, 1):
        q.cyl((sx * .18, .17, 0), (sx * .18, .17, .42), .02, "wood", col, 7), q.pipe([(sx * .18, -.18, 0), (sx * .18, -.18, .45), (sx * .19, -.25, .95)], .021, "wood", col, 7)
    for zz in (.62, .78, .92):
        q.box(-.19, .19, -.25 + (.92 - zz) * .15, -.22 + (.92 - zz) * .15, zz - .035, zz + .035, "wood", tone(col, 1.1), .01)
    p.put(q, [(x, y, z)], yaw)


def fles(p, x, y, z, rng):
    c = ("#e8462f", "#ffb52e", "#6fc04a", "#3f9fd8", "#e86fa8", "#b07ae0", "#f4e6b0")[rng.integers(0, 7)]
    h = rng.uniform(.24, .34)
    p.lathe([(0, 0), (.042, 0), (.045, .02), (.045, h * .55), (.018, h * .75), (.016, h), (0, h)], "gloss", c, 9, (x, y, z))
    p.lathe([(.018, h - .02), (.018, h + .015), (0, h + .015)], "wood", "#c89a64", 7, (x, y, z))


def glas_(p, x, y, z, rng, vol=False):
    p.lathe([(0, .006), (.032, .006), (.042, .13), (.036, .13), (.03, .015)], "gloss", rgb("#dff0f2"), 10, (x, y, z))
    if vol:
        p.lathe([(0, .105), (.034, .105), (.030, .01)][::-1], "gloss", ("#ffd34a", "#ff8a5a", "#8fd06a")[rng.integers(0, 3)], 9, (x, y, z)), p.cyl((x, y, z + .05), (x + .04, y + .01, z + .20), .006, "gloss", "#e8362f", 5)


def piano(p, x, y, z, yaw=0.):
    """An upright piano with candle arms; its keys look at +y."""
    q = Part()
    c = "#5a3018"
    q.box(-.75, .75, -.45, -.05, 0, 1.32, "wood", c, .02), q.box(-.79, .79, -.48, -.02, 1.32, 1.38, "gloss", tone(c, 1.2), .015)
    q.box(-.75, .75, -.05, .30, .62, .72, "wood", c, .015)
    for s in (-1, 1):
        q.box(s * .72 - .05, s * .72 + .05, -.05, .32, .72, .86, "wood", tone(c, 1.1), .02), q.lathe([(.05, 0), (.03, .1), (.05, .5), (.06, .62)], "wood", c, 9, (s * .68, .25, 0))
        q.pipe(curve([(s * .55, -.05, 1.0), (s * .55, .10, .98), (s * .55, .12, 1.06)], 6), .012, "gloss", GOLD, 6), q.cyl((s * .55, .12, 1.06), (s * .55, .12, 1.18), .016, "paint", CREME, 7), q.ball((s * .55, .12, 1.21), .018, "lamp", rgb("#ffd98a"), 6, 5)
    n = 36
    for k in range(n):
        a = -.66 + 1.32 * k / n
        q.box(a + .001, a + 1.32 / n - .001, .02, .27, .72, .745, "gloss", "#fbf6e8", 0)
        if k % 7 in (0, 1, 3, 4, 5):
            q.box(a + 1.32 / n - .011, a + 1.32 / n + .011, .02, .17, .745, .765, "gloss", "#1a1a1e", 0)
    q.box(-.62, .62, -.055, -.03, .92, 1.24, "wood", tone(c, 1.35), .02)
    for s in (-1, 1):
        hartje(q, s * .36, 1.08, -.028, .10, tone(c, 1.9), "wood", .02)
    q.box(-.25, .25, -.03, .02, .90, .93, "wood", c, .006), q.box(-.17, .17, -.02, -.008, .93, 1.16, "paint", CREME, 0)
    p.put(q, [(x, y, z)], yaw)


def klapdeur():
    """One leaf of the swing doors of the saloon: hinge in x 0, .98 wide, 1.35 high, the same on both sides."""
    p = Part()
    c, w = "#a8703c", .98
    top = lambda x: 1.12 + .22 * math.cos((x / w) * PI * .5) ** .8
    xs = np.linspace(0, w, 11)
    o = [(x, .10 * (1 - math.cos(x / w * PI * .5))) for x in xs] + [(x, top(x)) for x in xs[::-1]]
    upright(p, np.array(o), [np.array([(.11, .20), (w - .10, .26), (w - .10, .98), (.11, 1.10)])], .022, .044, "wood", c)
    q = Part()
    upright(q, np.array(o), [np.array([(.11, .20), (w - .10, .26), (w - .10, .98), (.11, 1.10)])], .022, .001, "wood", c)
    p.put(Part(), [(0, 0, 0)]) if False else None
    for z in np.arange(.25, 1.06, .075):
        p.sweep([(.10, 0, z), (w - .09, 0, z)], rect(-.030, .030, -.007, .007) @ np.array([[.8, .6], [-.6, .8]]), "wood", tone(c, 1.12), up=(0, 0, 1))
    p.box(-.02, .06, -.03, .03, .30, .36, "gloss", GOLD, .006), p.box(-.02, .06, -.03, .03, .92, .98, "gloss", GOLD, .006)
    return {"Klapdeur": p}


def watertoren():
    """The water tower: a tub of staves on a frame of beams, with a spout, a ladder and a leak."""
    p, rng = Part(), np.random.default_rng(2210)
    H, R, h = 6.4, 2.3, 3.4
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.sweep([(sx * 2.1, sy * 2.1, 0), (sx * 1.55, sy * 1.55, H)], rect(-.14, .14, -.14, .14), "wood", GRIJSHOUT, up=(0, 1, 0))
            p.box(sx * 2.1 - .3, sx * 2.1 + .3, sy * 2.1 - .3, sy * 2.1 + .3, -.3, .16, "stone", "#a8937c", .04)
    f = lambda z: 2.1 - .55 * z / H
    for z0, z1 in ((.5, 3.2), (3.2, 5.9)):
        for s in (-1, 1):
            for a, b in ((-1, 1), (1, -1)):
                p.sweep([(a * f(z0), s * (f(z0) + .1), z0), (b * f(z1), s * (f(z1) + .1), z1)], rect(-.035, .035, -.09, .09), "wood", tone(GRIJSHOUT, .92), up=(0, 1, 0))
                p.sweep([(s * (f(z0) + .1), a * f(z0), z0), (s * (f(z1) + .1), b * f(z1), z1)], rect(-.035, .035, -.09, .09), "wood", tone(GRIJSHOUT, .92), up=(1, 0, 0))
        for s in (-1, 1):
            p.box(-f(z1) - .2, f(z1) + .2, s * f(z1) - .08, s * f(z1) + .08, z1 - .09, z1 + .09, "wood", tone(GRIJSHOUT, .85), .015), p.box(s * f(z1) - .08, s * f(z1) + .08, -f(z1) - .2, f(z1) + .2, z1 - .09, z1 + .09, "wood", tone(GRIJSHOUT, .85), .015)
    for k in range(7):
        x = -2.2 + k * 4.4 / 6
        p.box(x - .09, x + .09, -2.5, 2.5, H, H + .22, "wood", tone(GRIJSHOUT, .8), .015)
    planken(p, -2.6, 2.6, -2.6, 2.6, H + .28, rng, "x", .24, tone(GRIJSHOUT, 1.05))
    z0 = H + .28
    n = 40
    for k in range(n):
        t = 2 * PI * k / n
        q = Part()
        q.box(-PI * R / n + .004, PI * R / n - .004, -.05, .05, 0, h, "wood", tone("#9a7450", rng.uniform(.80, 1.10)), .012)
        p.put(q, [(R * math.cos(t), R * math.sin(t), z0)], t + PI / 2)
    for zz in (.25, .9, 1.7, 2.5, 3.15):
        p.lathe([(R + .055, zz - .035), (R + .07, zz), (R + .055, zz + .035)], "steel", "#5a4a3c", 44, (0, 0, z0))
    n = 22                                                  # a pointed roof of shingles
    for lag in range(6):
        r0, r1 = (R + .45) * (1 - lag / 6), (R + .45) * (1 - (lag + 1.2) / 6)
        a0, a1 = z0 + h + 1.7 * lag / 6, z0 + h + 1.7 * min(1, (lag + 1.2) / 6)
        for k in range(n):
            t0, t1 = 2 * PI * (k + .5 * (lag % 2)) / n + .01, 2 * PI * (k + 1 + .5 * (lag % 2)) / n - .01
            r1_ = max(.02, r1)
            P = np.array([(r0 * math.cos(t0), r0 * math.sin(t0), a0 + .05), (r0 * math.cos(t1), r0 * math.sin(t1), a0 + .05), (r1_ * math.cos(t1), r1_ * math.sin(t1), a1), (r1_ * math.cos(t0), r1_ * math.sin(t0), a1), (r0 * math.cos(t0), r0 * math.sin(t0), a0), (r0 * math.cos(t1), r0 * math.sin(t1), a0)])
            p.add("wood", P, np.array([(0, 1, 2), (0, 2, 3), (4, 5, 1), (4, 1, 0)]), None, None, rgb(tone("#7a6a5a", rng.uniform(.8, 1.15))))
    p.lathe([(R + .44, 0), (0, .02)], "wood", "#5a4a3c", 24, (0, 0, z0 + h - .02)) if False else p.lathe([(0, .0), (R + .42, .0)], "wood", "#5a4a3c", 24, (0, 0, z0 + h))
    p.ball((0, 0, z0 + h + 1.75), .12, "gloss", GOLD, 10, 7)
    # the spout with its chain, a ladder, a drop picture on the tub
    p.pipe(curve([(0, R, z0 + .45), (0, R + .8, z0 + .40), (0, R + 1.5, z0 - .1), (0, R + 1.75, z0 - .9)], 12), .13, "steel", "#6a5a4a", 12), p.lathe([(.14, 0), (.17, -.10), (.14, -.10)], "steel", "#8a7a68", 12, (0, R + 1.76, z0 - .88))
    p.pipe([(0, R + 1.5, z0 - .0), (0, R + .15, z0 + 1.6)], .012, "steel", "#3a332c", 5)
    for s in (-.22, .22):
        p.cyl((R + .35, s, 0), (R + .20, s, z0 + h - .1), .03, "wood", GRIJSHOUT, 6)
    for z in np.arange(.4, z0 + h - .2, .38):
        x = R + .35 - .15 * z / (z0 + h)
        p.cyl((x, -.24, z), (x, .24, z), .02, "wood", tone(GRIJSHOUT, 1.1), 6)
    q = Part()
    dr = np.array([(0, .62)] + [(.34 * math.sin(t), .12 - .34 * math.cos(t)) for t in np.linspace(2.3, -2.3, 15)][::1])
    upright(q, dr[::-1] if np.cross(dr[1] - dr[0], dr[2] - dr[1]) < 0 else dr, (), .03, .05, "gloss", "#5fb8e0")
    p.put(q, [(0, R + .06, z0 + 1.65)])
    return {"Watertoren": p}


def windmolen():
    """The farm windmill of the plains: a tower of laths; its wheel turns by itself (Windrad: axis along y, centre in the origin)."""
    p = Part()
    H = 11.
    f = lambda z: 1.5 - 1.25 * z / H
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.sweep([(sx * 1.5, sy * 1.5, 0), (sx * .25, sy * .25, H)], rect(-.07, .07, -.07, .07), "wood", GRIJSHOUT, up=(0, 1, 0))
    zs = [0, 2.6, 5., 7.2, 9.1, 10.7]
    for i, (z0, z1) in enumerate(zip(zs[:-1], zs[1:])):
        for s in (-1, 1):
            p.cyl((-f(z1), s * f(z1), z1), (f(z1), s * f(z1), z1), .04, "wood", GRIJSHOUT, 6), p.cyl((s * f(z1), -f(z1), z1), (s * f(z1), f(z1), z1), .04, "wood", GRIJSHOUT, 6)
            for a in (-1, 1):
                p.cyl((a * f(z0), s * f(z0), z0), (-a * f(z1), s * f(z1), z1), .018, "steel", "#7a6a5a", 5), p.cyl((s * f(z0), a * f(z0), z0), (s * f(z1), -a * f(z1), z1), .018, "steel", "#7a6a5a", 5)
    p.box(-.75, .75, -.75, .75, H - .25, H - .18, "wood", GRIJSHOUT, .01), p.cyl((0, 0, 0), (0, 0, H - .2), .03, "steel", "#8a9298", 6)
    q = Part()
    q.box(-.16, .16, -.55, .45, -.18, .18, "steel", "#8a5a4a", .05), q.cyl((0, .45, 0), (0, .75, 0), .06, "steel", "#5a6068", 10), q.cyl((0, 0, -.2), (0, 0, -.6), .07, "steel", "#5a6068", 10)
    q.box(-.025, .025, -2.6, -.5, -.05, .05, "steel", "#8a5a4a", .01)
    o = np.array([(-2.3, -.18), (-1.3, -.42), (-1.3, .42), (-2.3, .18), (-3.3, .62), (-3.3, -.62)])
    v = Part()
    upright(v, o, (), .012, .024, "gloss", "#c8302f")
    w = Part()
    upright(w, o, (), .0, .0, "gloss", "#c8302f") if False else None
    q.put(v, [(0, 0, 0)], PI / 2), q.put(v, [(0, 0, 0)], 0, R=rotz(PI / 2) @ np.diag([1., -1., 1.])) if False else None
    r = Part()
    n, R = 18, 1.75
    for k in range(n):
        t = 2 * PI * k / n
        b = Part()
        P = np.array([(-.10, .05, .55), (.10, -.05, .55), (.235, -.10, R), (-.235, .10, R)])
        b.add("steel", np.vstack([P, P]), np.array([(0, 1, 2), (0, 2, 3), (6, 5, 4), (7, 6, 4)]), None, None, rgb("#dfe6ea" if k % 3 else "#c8302f"))
        r.put(b, [(0, 0, 0)], 0, R=roty(t))
    for rr in (.62, 1.35):
        r.pipe([(rr * math.cos(t), -.06, rr * math.sin(t)) for t in np.linspace(0, 2 * PI, 37)[:-1]], .016, "steel", "#8a9298", 5, loop=True)
    for k in range(6):
        t = 2 * PI * k / 6
        r.cyl((0, -.06, 0), (1.36 * math.cos(t), -.06, 1.36 * math.sin(t)), .015, "steel", "#8a9298", 5)
    r.cyl((0, -.14, 0), (0, .10, 0), .12, "steel", "#8a5a4a", 12)
    return {"Windmolen": p, "Windkop": q, "Windrad": r}


GEBOUWEN = (winkel, hotel, smidse, saloon)
DINGEN = (klapdeur, watertoren, windmolen)
