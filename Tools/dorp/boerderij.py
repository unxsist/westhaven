"""The farm: a white farmhouse under thatch, a hay barn with a loft to jump from, a cow stable, a mill with a swing on every sail, a pen with piglets, a henhouse."""
from basis import *
from land import vel
from winter import muurvak
from goudhuis import ton, zak, wagenwiel, kist, stoel

RIET, TEER, PANROOD, HOOI = "#b09a6c", "#2b322f", "#c8603a", "#dcb65a"
GROENH = "#2f7a4a"


def rietdak(p, x0, x1, y0, y1, z, h, rng, uit=.55, kop=.35, dik=.30, langs_="y", col=RIET, nok="#b5573a"):
    """A thatched roof: thick, a little rounded at its edges, with a ridge of clay tiles."""
    L, W = (y1 - y0, x1 - x0) if langs_ == "y" else (x1 - x0, y1 - y0)
    s, X, Y = h / (W / 2), L / 2 + kop, W / 2 + uit
    fa = rng.uniform(0, 6.28, 6)
    nx, ny = max(15, int(X * 2 / .6)), max(17, int(Y * 2 / .42) | 1)
    P, C, U = np.zeros((nx, ny, 3)), np.zeros((nx, ny, 4)), np.zeros((nx, ny, 2))
    for i, u in enumerate(np.linspace(-1, 1, nx)):
        for j, v in enumerate(np.linspace(-1, 1, ny)):
            x, y = u * X, v * Y
            rand = min(1., (1 - abs(u)) * X / .16, (1 - abs(v)) * Y / .22)
            top = dik * (.35 + .65 * math.sqrt(max(0., 1 - (1 - rand) ** 2))) + .025 * math.sin(x * 1.1 + fa[0]) * math.sin(y * 1.7 + fa[1])
            P[i, j] = (x, y, h - s * abs(y) - .16 * math.exp(-(y / .4) ** 2) + top)
            k = .80 + .26 * (1 - abs(v)) + .07 * math.sin(x * 2.1 + fa[2]) * math.sin(y * 3.1 + fa[3]) - (.22 if abs(v) > .93 else 0)
            C[i, j] = rgb(hexa(col, k))
            U[i, j] = (x, y * math.hypot(1, s))
    q = Part()
    vel(q, "riet", P, C, U, om=True)
    O = P.copy()
    O[:, :, 2] = h - s * np.abs(P[:, :, 1]) - .02
    vel(q, "riet", O[:, [0, ny // 2, -1]], rgb(hexa(col, .55)), None, om=False)
    for e in (-1, 1):                                       # the cut edges: eaves and gable ends
        a, b = (P[:, -1], O[:, -1]) if e > 0 else (P[:, 0], O[:, 0])
        vel(q, "riet", np.stack([a, b], 1), rgb(hexa(col, .62)), None, om=e > 0)
        a, b = (P[-1], O[-1]) if e > 0 else (P[0], O[0])
        vel(q, "riet", np.stack([a, b], 1), rgb(hexa(col, .68)), None, om=e < 0)
    n = int(2 * X / .42)
    for k in range(n):
        x = -X + 2 * X * (k + .5) / n
        q.cyl((x - .24, 0, h + dik - .10), (x + .24, 0, h + dik - .07), .17, "gloss", tone(nok, rng.uniform(.85, 1.12)), 10, .19)
    p.put(q, [((x0 + x1) / 2, (y0 + y1) / 2, z)], 0. if langs_ == "x" else PI / 2)


def ruitluik(p, x, z0, z1, b, y=.05):
    """A shutter of a farm: green, a white rim, a diamond of white and red."""
    p.box(x - b / 2, x + b / 2, y - .03, y + .02, z0, z1, "paint", GROENH, .008)
    for u in (x - b / 2 + .03, x + b / 2 - .03):
        p.box(u - .03, u + .03, y + .0, y + .035, z0, z1, "paint", CREME, .004)
    for zz in (z0 + .03, z1 - .03):
        p.box(x - b / 2, x + b / 2, y + .0, y + .035, zz - .03, zz + .03, "paint", CREME, .004)
    m, r = (z0 + z1) / 2, b * .34
    for k, c in ((1., CREME), (.6, ROOD)):
        upright(p, np.array([(x + r * k, m), (x, m + r * 1.5 * k), (x - r * k, m), (x, m - r * 1.5 * k)])[::-1] if False else np.array([(x - r * k, m), (x, m - r * 1.5 * k), (x + r * k, m), (x, m + r * 1.5 * k)]), (), y + .03 + (1 - k) * .02, .02, "paint", c)


def teerrand(p, pts, h=.75):
    """The black foot of a white wall."""
    for a, b in zip(pts[:-1], pts[1:]):
        a, b = np.array(a, float), np.array(b, float)
        L, q = np.linalg.norm(b - a), Part()
        q.box(-L / 2 - .03, L / 2 + .03, -.02, .035, 0, h, "paint", TEER, .008)
        p.put(q, [(*(a + b) / 2, 0)], math.atan2(*(b - a)[::-1]))


def hoeve():
    """The farmhouse: the living part in front, white with green shutters, behind it the wide low part for the beasts, all under one skin of thatch."""
    w, d, H, h = 10.2, 8.2, 3.2, 4.9
    W, D, Hb, hb = 14.4, 12.4, 2.5, 6.6
    g = Huis("Hoeve", W + 1.4, d + D + 1.6, 3001)
    p, rng = g.p, g.rng
    wit = "#f4efe2"
    ramen = [(-3.7, 1.15, .8, 2.45), (-1.95, 1.0, .8, 2.45), (1.95, 1.0, .8, 2.45), (3.7, 1.15, .8, 2.45)]
    g.wand((-w / 2, 0), (w / 2, 0), 0, H, [muurvak("stuc", wit, ramen, None, deur=(0, 1.25, 2.35, GROENH, False, 0.))], 0, 1)
    zij = [(-2.2, 1.15, .8, 2.45), (1.6, 1.15, .8, 2.45)]
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, H, [muurvak("stuc", wit, zij)], 0, 1)
    for x, b, a, c in ramen:
        for s in (-1, 1):
            if abs(x + s * (b / 2 + .25)) < w / 2 - .02 and not (abs(x) < 2.5 and s * x < 0 and False):
                ruitluik(p, x + s * (b / 2 + .24), a, c, .42)
    for s in (-1, 1):
        for x, b, a, c in zij:
            q = Part()
            for e in (-1, 1):
                ruitluik(q, x * s * -1 + e * (b / 2 + .24), a, c, .42)
            p.put(q, [(s * w / 2, -d / 2, 0)], s * -PI / 2 if False else (-PI / 2 if s > 0 else PI / 2))
    teerrand(p, [(w / 2, -d), (w / 2, 0)][::-1]), teerrand(p, [(-w / 2, -d), (-w / 2, 0)])
    for a, b in ((-w / 2, -.72), (.72, w / 2)):
        teerrand(p, [(a, 0), (b, 0)])

    def top(q, W_, h_):
        for x in (-1.15, 1.15):
            raam(q, x - .5, x + .5, .35, 1.65, -.2, CREME, "roeden", 0, STONE, None, rng, kans=.8)
            for e in (-1, 1):
                ruitluik(q, x + e * .72, .35, 1.65, .36)
        raam(q, -.36, .36, 2.35, 3.15, -.2, CREME, "roeden", .3, None, None, rng, kans=1.)
        return [gat(-1.65, -.65, .35, 1.65), gat(.65, 1.65, .35, 1.65), gat(-.36, .36, 2.35, 3.15, .3)]
    kapdak(p, -w / 2, w / 2, -d, 0, H, h, "y", "wood", "#6b4a30", "stuc", wit, .30, .30, CREME, top, rng, False, "#7a5434")
    rietdak(p, -w / 2, w / 2, -d + .3, 0, H + .14, h, rng, .62, .42)
    # a wooden sign on the point of the gable: a horse's head, a heart
    q = Part()
    upright(q, np.array([(-.09, -.5), (.09, -.5), (.09, .7), (0, .95), (-.09, .7)]), (), .03, .06, "paint", CREME)
    hartje(q, 0, .35, .07, .12, ROOD)
    p.put(q, [(0, .48, H + h - .15)])
    # the part of the beasts
    y1, y0 = -d, -d - D
    poort = (0, 4.2, 2.3, GROENH, True, 0.)
    for a, b, l in (((W / 2, y1), (W / 2, y0), [(k, .9, 1.25, 1.95) for k in (-4.4, -1.5, 1.5, 4.4)]), ((-W / 2, y0), (-W / 2, y1), [(k, .9, 1.25, 1.95) for k in (-4.4, -1.5, 1.5, 4.4)])):
        g.wand(a, b, 0, Hb, [muurvak("stuc", wit, l, roe="kruis")], 0, 1)
    g.wand((W / 2, y0), (-W / 2, y0), 0, Hb, [muurvak("stuc", wit, [(-5., .9, 1.2, 1.95), (5., .9, 1.2, 1.95)], deur=poort)], 0, 1)
    for s in (-1, 1):
        g.wand(*(((-W / 2, y1), (-w / 2, y1)) if s < 0 else ((w / 2, y1), (W / 2, y1))), 0, Hb, [muurvak("stuc", wit, [])], 0, 1)
        teerrand(p, [(s * W / 2, y0), (s * W / 2, y1)][::-s], .6)
    kapdak(p, -W / 2, W / 2, y0, y1, Hb, hb, "y", "wood", "#6b4a30", "wood", "#3f5a48", .25, .30, CREME, None, rng, False, "#7a5434")
    rietdak(p, -W / 2, W / 2, y0, y1 + .2, Hb + .12, hb, rng, .66, .40, .34)
    schoorsteen(p, 0, -d + .4, H + h - .5, H + h + 1.5, "stuc", "#e6dcc8", .85, .85, 2)
    g.plek["Rook0"] = (0, -d + .4, H + h + 2.1)
    # in front: a bench, clogs, milk churns, hollyhocks along the wall, a cat at a window
    bank(p, -3.0, .55, 0, 0., 1.7) if False else None
    p.box(1.5, 3.1, .28, .68, .42, .48, "paint", GROENH, .02), p.box(1.5, 3.1, .24, .30, .60, .95, "paint", GROENH, .02)
    for x in (1.62, 2.98):
        p.box(x - .04, x + .04, .26, .66, 0, .42, "paint", CREME, .01), p.box(x - .04, x + .04, .24, .30, .42, .95, "paint", CREME, .01)
    g.doos(1.5, 3.1, .24, .70, .48, 0, True)
    for x in (-1.35, -.98):                                # milk churns
        p.lathe([(.17, 0), (.18, .04), (.18, .42), (.10, .56), (.10, .64), (.135, .66), (.135, .70), (0, .70)], "steel", "#b8c2c8", 18, (x, .42, 0))
    for k, x in enumerate((.95, 1.22)):                    # clogs
        p.lathe([(0, 0), (.075, .01), (.085, .06), (.06, .11), (.045, .10)], "paint", "#f0c23a", 12, (x * 1., .52, 0))
        p.ball((x, .66, .06), .075, "paint", "#f0c23a", 10, 7)
    for x in [*np.arange(-w / 2 + .25, -4.2, .32), *np.arange(-3.0, -2.5, .3), *np.arange(4.3, w / 2 - .1, .3)]:
        H_ = rng.uniform(1.1, 1.9)
        p.cyl((x, .30, 0), (x + rng.uniform(-.06, .06), .30, H_), .018, "leaf", "#4f8a3a", 6)
        for k in range(8):
            z_ = .45 + (H_ - .4) * k / 8
            p.ball((x + rng.uniform(-.09, .09), .34 + rng.uniform(-.05, .07), z_), .075 * (1.2 - .5 * k / 8), "leaf", ("#e8558a", "#f7a0c0", "#fff0f4", "#c8302f")[int(x * 7) % 4], 7, 5)
    p.box(-w / 2, -1.6, .10, .62, -.05, .10, "grond", "#5a4030", .03), p.box(3.3, w / 2, .10, .62, -.05, .10, "grond", "#5a4030", .03)
    lantaarnhuis(p, -.95, .06, 2.05)
    g.lamp(-.95, .5, 2.0, 220), g.lamp(3.0, .8, 2.2, 120), g.lamp(0, -d - D - .8, 2.6, 180)
    g.doos(-w / 2, w / 2, -d, 0, H + 1.6), g.doos(-W / 2, W / 2, y0, y1, Hb + 1.4), g.doos(-w / 2 + 1.5, w / 2 - 1.5, y0, 0, H + h - 1.)
    return g.klaar()


def planklaag(p, w, y, h, top, gaten, col, rng, s=1, rand=CREME):
    """A gable of upright boards with a pointed top and openings (x0, x1, z0, z1)."""
    n = int(w / .28)
    for k in range(n):
        x0, x1 = -w / 2 + w * k / n, -w / 2 + w * (k + 1) / n - .012
        m = (x0 + x1) / 2
        z1 = h + top * (1 - abs(m) / (w / 2)) - .05
        s_ = [(0., z1)]
        for a, b, lo, hi in gaten:
            if x1 > a and x0 < b:
                s_ = [t for v, e in s_ for t in ((v, min(e, lo)), (max(v, hi), e)) if t[1] - t[0] > .05]
        for v, e in s_:
            p.box(x0, x1, y - .035, y + .035, v, e, "wood", tone(col, rng.uniform(.82, 1.15)), .006)
    for a, b, lo, hi in gaten:
        for u in (a - .08, b + .08):
            p.box(u - .09, u + .09, y - .07, y + .07, lo, hi + .16, "paint", rand, .01)
        p.box(a - .17, b + .17, y - .07, y + .07, hi, hi + .17, "paint", rand, .01)


def pannendak(p, w, y0, y1, h, top, rng, uit=.5, kop=.4, col=PANROOD):
    """A roof of clay tiles on both sides of a ridge along y, seen from below as boards."""
    s = top / (w / 2)
    for e in (-1, 1):
        a, b = np.array([e * (w / 2 + uit), h - s * uit]), np.array([0., h + top])
        K = lambda dz: [(a[0], y0 - kop, a[1] + dz), (a[0], y1 + kop, a[1] + dz), (b[0], y1 + kop, b[1] + dz), (b[0], y0 - kop, b[1] + dz)]
        vlak(p, K(.14), np.array([0, (y0 + y1) / 2, -5.]), "dakpan", col)
        vlak(p, K(.02), np.array([0, (y0 + y1) / 2, 60.]), "wood", "#8a6a48")
        for y in (y0 - kop, y1 + kop):
            p.sweep([(a[0], y, a[1] + .06), (b[0], y, b[1] + .06)], rect(-.14, .12, -.035, .035), "paint", CREME, up=(0, 1, 0))
        p.pipe([(a[0] + e * .05, y0 - kop, a[1] + .02), (a[0] + e * .05, y1 + kop, a[1] + .02)], .06, "gloss", "#8a9a90", 8)
    p.cyl((0, y0 - kop, h + top + .15), (0, y1 + kop, h + top + .15), .14, "dakpan", tone(col, .9), 10)


def lichtplaten(p, w, h, top, ys, breed=1.05, u0=.22, u1=.80, sterk=.75):
    """Sheets in the roof that let the day in: seen from inside a bright window, from outside a pale strip between the tiles."""
    L = math.hypot(top, w / 2)
    for e in (-1, 1):
        n = np.array([e * top / L, 0, (w / 2) / L])
        for y in ys:
            for uit_, om in ((.17, e < 0), (-.03, e > 0)):
                K = np.array([[np.array([e * w / 2 * (1 - u), yy, h + top * u]) + n * uit_ for yy in (y - breed / 2, y + breed / 2)] for u in (u0, u1)])
                vel(p, "glowpaint", K, rgb("#fff3d6", sterk if uit_ < 0 else .10), om=om)


def hooi(p, x, y, z, r, h, rng, col=HOOI):
    """A heap of loose hay."""
    n, m = 22, 7
    K = np.zeros((m, n, 3))
    C = np.zeros((m, n, 4))
    f = rng.uniform(0, 6.28, 4)
    for i, u in enumerate(np.linspace(0, 1, m)):
        for j in range(n):
            t = 2 * PI * j / n
            q = r * math.cos(u * PI / 2) ** .8 * (1 + .10 * math.sin(3 * t + f[0]) + .06 * math.sin(7 * t + f[1] + u * 4)) if i < m - 1 else .02
            K[i, j] = (x + q * math.cos(t), y + q * math.sin(t), z + h * math.sin(u * PI / 2) * (1 + .06 * math.sin(4 * t + f[2])) - (.05 if i == 0 else 0))
            C[i, j] = rgb(hexa(col, .72 + .32 * u + .06 * math.sin(9 * t + f[3] + i)))
    vel(p, "riet", K, C, None, dicht=True)
    for k in range(int(r * 60)):                            # stalks that stick out
        t, u = rng.uniform(0, 6.28), rng.uniform(.0, .95)
        q = r * math.cos(u * PI / 2) ** .8
        A = np.array([x + q * math.cos(t), y + q * math.sin(t), z + h * math.sin(u * PI / 2)])
        B = A + np.array([math.cos(t) * .16 + rng.uniform(-.12, .12), math.sin(t) * .16 + rng.uniform(-.12, .12), rng.uniform(.0, .16)])
        p.cyl(tuple(A), tuple(B), .008, "riet", tone(col, rng.uniform(.8, 1.2)), 4)


def baal(p, x, y, z, rng, yaw=0., col=HOOI):
    """A bale of straw with its two cords."""
    q = Part()
    c = tone(col, rng.uniform(.86, 1.1))
    q.box(-.5, .5, -.25, .25, 0, .42, "riet", c, .05)
    for u in (-.24, .24):
        q.box(u - .012, u + .012, -.258, .258, -.004, .428, "fabric", "#c8552f", .004)
    p.put(q, [(x, y, z)], yaw)


def hooischuur():
    """The hay barn: doors on both sides wide open, stairs to a loft full of bales, and under its edge a heap of hay to jump into."""
    w, d, h, top = 12.6, 16., 4.6, 4.2
    g = Huis("Hooischuur", w + 1.4, d + 1.4, 3002)
    p, rng = g.p, g.rng
    col = TEER
    deur = (-2.3, 2.3, 0., 3.7)
    luikgat = (-.95, .95, 5.0, 6.9)
    planklaag(p, w, 0., h, top, [deur, luikgat], col, rng), planklaag(p, w, -d, h, top, [deur], col, rng)
    for x in (-w / 2, w / 2):
        n = int(d / .28)
        for k in range(n):
            y0 = -d + d * k / n
            p.box(x - .035, x + .035, y0, y0 + d / n - .012, 0, h, "wood", tone(col, rng.uniform(.82, 1.15)), .006)
        for y in (-3.2, -8., -12.8):
            p.box(x - .06, x + .06, y - .6, y + .6, 1.7, 2.7, "paint", CREME, .01), p.box(x - .075, x + .075, y - .5, y + .5, 1.8, 2.6, "darkglass", "#22303a", .005)
        for y in (0., -d):
            p.box(x - .12, x + .12, y - .12, y + .12, 0, h + .05, "paint", CREME, .012)
    pannendak(p, w, -d, 0, h, top, rng), lichtplaten(p, w, h, top, (-3.0, -5.6, -11.0, -13.6))
    for y in (.02, -d - .02):                               # the leaves, folded open against the wall, with a cross of white
        s = 1 if y > 0 - .5 else -1
        for e in (-1, 1):
            q = Part()
            for k in range(8):
                q.box(-1.12 + k * .28, -1.12 + k * .28 + .27, 0, .05, .06, 3.6, "wood", tone(GROENH, rng.uniform(.88, 1.12)), .006)
            for z in (.08, 1.75, 3.42):
                q.box(-1.12, 1.12, .05, .09, z, z + .16, "paint", CREME, .006)
            for a, b in (((-1.0, .3), (1.0, 1.7)), ((-1.0, 1.95), (1.0, 3.4))):
                q.sweep([(a[0], .07, a[1]), (b[0], .07, b[1])], rect(-.06, .06, -.02, .02), "paint", CREME, up=(0, 1, 0))
            p.put(q, [(e * 3.6, y + s * .05, 0)], 0 if s > 0 else PI)
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -.1, -.05, .03, "grond", "#8a7048", 0)
    # posts and the loft
    zl, yl = 3.3, -8.4
    for x in (-w / 2 + .3, -2.6, 2.6, w / 2 - .3):
        for y in (yl, -d + .4):
            p.box(x - .13, x + .13, y - .13, y + .13, 0, zl if abs(x) < 3 else h, "wood", "#8a6440", .02)
            if abs(x) < 3:
                g.doos(x - .13, x + .13, y - .13, y + .13, zl)
    p.box(-w / 2 + .1, w / 2 - .1, yl - .12, yl + .12, zl - .3, zl - .06, "wood", "#7a5636", .02)
    for x in np.arange(-w / 2 + .5, w / 2 - .3, .8):
        p.box(x - .06, x + .06, -d + .1, yl, zl - .24, zl - .06, "wood", "#7a5636", .01)
    planken(p, -w / 2 + .1, w / 2 - .1, -d + .1, yl + .15, zl, rng, "x", .24, "#a8804e")
    g.doos(-w / 2 + .1, w / 2 - .1, -d + .1, yl + .15, zl, zl - .3, True)
    # stairs along the left wall
    n, xs = 11, -w / 2 + .85
    for k in range(n):
        z, y = zl * (k + 1) / (n + 1), yl + .15 + (n - k - .5) * .46
        p.box(xs - .62, xs + .62, y - .25, y + .25, z - .06, z, "wood", "#b08a56", .012)
        g.doos(xs - .62, xs + .62, y - .25, y + .25, z, 0 if k < 5 else z - .3, True)
    ys = yl + .15 + n * .46
    for u in (xs - .66, xs + .66):
        p.sweep([(u, ys + .1, -.05), (u, yl + .15, zl - .1)], rect(-.04, .04, -.13, .13), "wood", "#8a6440", up=(1, 0, 0))
    for k in range(4):
        y = ys - .2 - k * 1.55
        z = zl * (ys - y) / (n * .46)
        p.box(xs + .62, xs + .70, y - .04, y + .04, z, z + .95, "wood", "#8a6440", .01)
    p.sweep([(xs + .66, ys - .2, .98), (xs + .66, ys - .2 - 3 * 1.55, zl * (.2 + 4.65) / (n * .46) + .95)], rect(-.035, .035, -.05, .05), "wood", "#a87c4c", up=(1, 0, 0))
    # a rail along the edge, open in the middle over the hay
    for a, b in ((xs + .8, -1.9), (2.4, w / 2 - .2)):
        p.box(a, b, yl + .02, yl + .10, zl + .82, zl + .94, "wood", "#a87c4c", .01), p.box(a, b, yl + .02, yl + .10, zl + .42, zl + .50, "wood", "#a87c4c", .01)
        for x in np.linspace(a + .05, b - .05, 4):
            p.box(x - .05, x + .05, yl, yl + .12, zl, zl + .95, "wood", "#8a6440", .01)
        g.doos(a, b, yl, yl + .12, zl + .95, zl - .1)
    hooi(p, .4, yl + 2.7, .02, 2.5, 1.35, rng)
    g.plek["Hooi"] = (.4, yl + 2.7, .0)
    # bales on the loft: a stair of them for climbing
    for l, rij in enumerate(((0, 6), (0, 5), (0, 4))):
        for k in range(*rij):
            for r in range(3 - l):
                baal(p, w / 2 - .85 - k * 1.03, -d + .5 + r * .53, zl + .42 * l, rng)
        g.doos(w / 2 - .35 - rij[1] * 1.03, w / 2 - .3, -d + .2, -d + .2 + (3 - l) * .53, zl + .42 * (l + 1), zl, True)
    for (x, y, a) in ((-3.2, -13.6, .3), (-4.6, -12.4, 1.2), (-2.4, -11.4, -.4)):
        baal(p, x, y, zl, rng, a), g.doos(x - .4, x + .4, y - .35, y + .35, zl + .42, zl, True)
    # below: bales in a corner, a ladder waggon wheel, sacks, forks on the wall
    for l in range(3):
        for k in range(4 - l):
            baal(p, w / 2 - .5, -1.0 - k * 1.03 - l * .5, .42 * l, rng, PI / 2)
        g.doos(w / 2 - .8, w / 2 - .2, -1.0 - (4 - l) * 1.03 + .5 - l * .5, -.5 - l * .5, .42 * (l + 1), 0, True)
    wagenwiel(p, w / 2 - .2, -6.2, 0, .62, PI / 2, -.14), zak(p, w / 2 - .7, -7.2, 0, 1.1), zak(p, w / 2 - .8, -7.8, 0, 1.0, .5)
    for k, y in enumerate((-2.2, -2.7, -3.2)):
        p.cyl((-w / 2 + .22, y, .1), (-w / 2 + .12, y, 1.75), .02, "wood", "#b08a56", 7)
        for e in (-1, 0, 1):
            p.cyl((-w / 2 + .13, y, 1.72), (-w / 2 + .14, y + e * .10, 2.08), .009, "steel", "#5a6068", 5)
    # the hoist over the hatch
    p.box(-.09, .09, -1.2, 1.5, 7.45, 7.65, "wood", "#8a6440", .02)
    q = Part()
    q.lathe([(.10, -.03), (.16, -.04), (.16, .04), (.10, .03)], "wood", "#c8a060", 18)
    p.put(q, [(0, 1.25, 7.30)], 0, R=np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]))
    p.pipe([(0, 1.25 + .15, 7.3), (0, 1.42, 4.2)], .016, "fabric", "#d9c59a", 6)
    baal(p, 0, 1.42, 3.75, rng, .2)
    for e in (-1, 1):
        p.pipe([(e * .24, 1.42, 4.18), (0, 1.42, 4.45)], .010, "fabric", "#d9c59a", 5)
    g.lamp(0, -3.6, 4.0, 420, "#ffd39a", .4), g.lamp(0, -12, 5.6, 260), hanglamp(p, 0, -12, 5.6, h + top - .3), g.lamp(0, .8, 4.3, 200)
    p.lathe([(0, 0), (.05, 0), (.16, -.12), (.17, -.15), (0, -.15)][::-1], "steel", "#4a5a50", 16, (0, -3.6, 4.32)), p.ball((0, -3.6, 4.16), .06, "lamp", rgb("#ffe2a0"), 8, 6), p.cyl((0, -3.6, 4.3), (0, -3.6, h + top - .3), .01, "steel", "#3a332c", 5)
    for x0, x1, y0, y1 in ((-w / 2 - .05, -w / 2 + .12, -d, 0), (w / 2 - .12, w / 2 + .05, -d, 0), (-w / 2, -2.38, -.12, .12), (2.38, w / 2, -.12, .12), (-w / 2, -2.38, -d - .12, -d + .12), (2.38, w / 2, -d - .12, -d + .12)):
        g.doos(x0, x1, y0, y1, h)
    g.doos(-w / 2, w / 2, -d, 0, h + top - .6, h + .35)
    return g.klaar()


def koestal():
    """The cow stable: open to the yard and the meadow, a feeding lane in the middle, hay along it, bars, a brush that turns for whoever has an itch."""
    w, d, h, top = 15., 22., 3.9, 2.9
    g = Huis("Koestal", w + 1.4, d + 1.4, 3003)
    p, rng = g.p, g.rng
    for x in (-w / 2, w / 2):                               # low walls of blocks, boards above with air between them
        p.box(x - .14, x + .14, -d, 0, 0, 1.15, "blok", "#d8cfc0", .02)
        for k in range(int(d / .34)):
            y0 = -d + k * .34
            p.box(x - .03, x + .03, y0, y0 + .26, 1.15, h, "wood", tone("#a8804e", rng.uniform(.85, 1.12)), .006)
        g.doos(x - .14, x + .14, -d, 0, h)
    for y in (0., -d):
        for k in range(int(w / .34)):
            x0 = -w / 2 + k * .34
            m = abs(x0 + .13)
            z1 = h + top * (1 - m / (w / 2)) - .06
            p.box(x0, x0 + .28, y - .03, y + .03, 3.3 if m < 6.4 else 0, z1, "wood", tone(GROENH, rng.uniform(.84, 1.14)), .006)
        p.box(-6.5, 6.5, y - .09, y + .09, 3.12, 3.32, "paint", CREME, .012)
        for x in (-6.5, -2.3, 2.3, 6.5):
            p.box(x - .11, x + .11, y - .11, y + .11, 0, 3.2, "paint", CREME, .012), g.doos(x - .11, x + .11, y - .11, y + .11, 3.2)
        s = 1 if y == 0 else -1                             # a cow's head over the middle
        q = Part()
        koekop(q)
        p.put(q, [(0, y + s * .07, 4.75)], 0 if s > 0 else PI, 1.25)
    pannendak(p, w, -d, 0, h, top, rng, .7, .5, "#a8553a"), lichtplaten(p, w, h, top, (-3.2, -7.4, -11.6, -15.8, -19.4))
    for k in range(6):                                      # frames
        y = -d + d * (k + .5) / 6
        for s in (-1, 1):
            p.box(s * 2.3 - .11, s * 2.3 + .11, y - .11, y + .11, 0, h + top * .62, "wood", "#9a7448", .015)
            p.sweep([(s * 2.3, y, h + .9), (s * (w / 2 - .1), y, h - .12)], rect(-.08, .08, -.11, .11), "wood", "#8a6440", up=(0, 1, 0))
            g.doos(s * 2.3 - .11, s * 2.3 + .11, y - .11, y + .11, 3.)
        p.box(-2.4, 2.4, y - .08, y + .08, 4.25, 4.45, "wood", "#8a6440", .015)
        if k % 2 == 0:
            p.lathe([(0, -.15), (.17, -.15), (.16, -.12), (.05, 0), (0, 0)], "gloss", "#f4f4ee", 16, (0, y, 4.1)), p.ball((0, y, 3.95), .07, "lamp", rgb("#ffe6b8"), 8, 6), p.cyl((0, y, 4.1), (0, y, 4.3), .012, "steel", "#3a332c", 5)
            g.lamp(0, y, 3.7, 420, "#ffe2b0", .35)
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -.1, -.05, .03, "concrete", "#a8a296", 0)
    for s in (-1, 1):
        p.box(min(s * 2.45, s * 7.3), max(s * 2.45, s * 7.3), -d + .3, -.3, .028, .10, "grond", "#c8a860", .02)                # straw to lie on
        g.doos(min(s * 2.45, s * 7.3), max(s * 2.45, s * 7.3), -d + .3, -.3, .09, 0, True)
        K = np.zeros((40, 6, 3))                            # a long roll of hay in front of their noses
        for i, y in enumerate(np.linspace(-d + .8, -.8, 40)):
            for j, t in enumerate(np.linspace(0, PI, 6)):
                r = (.42 + .06 * math.sin(i * 1.7) + .04 * math.sin(i * 3.3 + j)) * min(1., min(i, 39 - i) / 2 + .1)
                K[i, j] = (s * 1.75 + r * math.cos(t), y, .02 + .8 * r * math.sin(t))
        vel(p, "riet", K, rgb(HOOI), None, om=True)
        for zz in (.55, 1.05, 1.35):
            p.pipe([(s * 2.3, -d + .3, zz), (s * 2.3, -.3, zz)], .035, "steel", "#8a9aa0", 8)
        for k in range(12):                                 # bars, each with room for a neck
            y = -d + .9 + k * (d - 1.8) / 11
            p.pipe([(s * 2.3, y, .05), (s * 2.3, y, 1.35)], .028, "steel", "#8a9aa0", 7)
        for k in range(5):                                  # between the beds
            y = -d + d * (k + 1) / 6
            p.pipe([(s * 3.4, y, 0.05), (s * 3.4, y, 1.1), (s * 6.6, y, 1.1), (s * 6.6, y, .5), (s * 3.4, y, .5)], .035, "steel", "#8a9aa0", 7)
            g.doos(min(s * 3.3, s * 6.7), max(s * 3.3, s * 6.7), y - .08, y + .08, 1.15)
        g.doos(s * 2.3 - .06, s * 2.3 + .06, -d + .3, -4.4, 1.4)
        p.box(min(s * 6.9, s * 7.3), max(s * 6.9, s * 7.3), -3.2, -1.2, .25, .75, "steel", "#7a8a90", .03), p.box(min(s * 6.95, s * 7.25), max(s * 6.95, s * 7.25), -3.1, -1.3, .66, .70, "ijs", "#7fb4c8", 0)
    # the brush: red and yellow bristles on an arm
    q = Part()
    for k in range(26):
        for m in range(14):
            t = 2 * PI * m / 14 + k * .3
            q.cyl((0, 0, -1.0 + k * .042), (.26 * math.cos(t), .26 * math.sin(t), -1.0 + k * .042), .012, "fabric", (ROOD, "#ffd23a")[(k // 4) % 2], 4)
    q.cyl((0, 0, -1.1), (0, 0, .15), .05, "steel", "#5a6068", 10)
    p.put(q, [(-4.9, -1.5, 2.45)]), p.box(-5.05, -4.75, -1.65, -1.35, 2.55, 3.2, "gloss", "#2f6fb0", .02)
    # where he milks: a stool with three legs and a pail
    p.lathe([(0, .30), (.17, .30), (.18, .34), (.17, .37), (0, .37)], "wood", "#c89a5c", 16, (3.55, -2.35, .1))
    for k in range(3):
        t = 2 * PI * k / 3 + .4
        p.cyl((3.55 + .10 * math.cos(t), -2.35 + .10 * math.sin(t), .42), (3.55 + .17 * math.cos(t), -2.35 + .17 * math.sin(t), .1), .02, "wood", "#8a6440", 7)
    p.lathe([(.13, 0), (.17, .30), (.185, .31), (.185, .33), (.155, .32), (.12, .02), (0, .02)], "steel", "#c8d2d8", 20, (4.15, -2.5, .1)), p.lathe([(0, 0), (.15, 0)][::-1], "paint", "#ffffff", 16, (4.15, -2.5, .33))
    g.plek["Melk"] = (3.7, -2.45, .1)
    return g.klaar()


def koekop(q):
    """The head of a cow with a flower in her mouth, flat enough for a wall; looks +y."""
    q.ball((0, .16, 0), 1., "paint", "#ffffff", 18, 12, scale=(.34, .22, .44)) if False else None
    q.put(Part().ball((0, 0, 0), 1., "paint", "#fbf7ee", 20, 14), [(0, .10, .02)], 0, np.array([[.34, .20, .42]]))
    q.put(Part().ball((0, 0, 0), 1., "paint", "#2a2624", 14, 10), [(-.15, .15, .18)], 0, np.array([[.19, .17, .22]]))
    q.put(Part().ball((0, 0, 0), 1., "gloss", "#f4a8a8", 18, 12), [(0, .20, -.27)], 0, np.array([[.27, .19, .18]]))
    for s in (-1, 1):
        q.put(Part().ball((0, 0, 0), 1., "gloss", "#7a3a3a", 8, 6), [(s * .11, .37, -.25)], 0, np.array([[.035, .03, .05]]))
        q.put(Part().ball((0, 0, 0), 1., "gloss", "#ffffff", 12, 8), [(s * .16, .25, .12)], 0, np.array([[.075, .06, .09]])), q.put(Part().ball((0, 0, 0), 1., "gloss", "#1a1412", 10, 8), [(s * .155, .30, .11)], 0, np.array([[.045, .035, .06]]))
        q.put(Part().ball((0, 0, 0), 1., "paint", "#2a2624" if s < 0 else "#fbf7ee", 12, 8), [(s * .44, .08, .20)], 0, np.array([[.17, .06, .10]]))
        q.pipe(curve([(s * .16, .08, .38), (s * .27, .08, .50), (s * .24, .10, .62)], 6), .035, "gloss", "#e8dcc0", 8)
    q.pipe([(-.05, .34, -.36), (.30, .42, -.42)], .012, "leaf", "#4f8a3a", 6)
    for k in range(6):
        t = k * PI / 3
        q.ball((.34 + .06 * math.cos(t), .43, -.42 + .06 * math.sin(t)), .038, "leaf", "#ffffff", 7, 5)
    q.ball((.34, .45, -.42), .035, "leaf", "#ffd23a", 7, 5)


def molen():
    """The mill: eight sides of thatch on a white foot, a cap like a boat turned over, its tail. The sails hang loose (Wieken: axis along y, centre in the origin)."""
    g = Huis("Molen", 9.4, 9.4, 3004)
    p, rng = g.p, g.rng
    c, Zk = (0., -4.4), 10.6                                # its middle: the sails turn just in front of the origin

    def acht(r, z, n=8, s=0.):
        return np.array([(c[0] + r * math.cos(2 * PI * (k + .5) / n + s), c[1] + r * math.sin(2 * PI * (k + .5) / n + s), z) for k in range(n)])
    # the white foot with two doors
    o = acht(4.35, 0)[:, :2]
    for k in range(8):
        a, b = o[(k + 1) % 8], o[k]                         # a wall is seen from outside from a (left) to b (right): the other way round its rooms stand outside
        m = (a + b) / 2 - np.array(c)
        voor = abs(m[0]) < .5
        g.wand(a[::1], b, 0, 2.3, [muurvak("stuc", "#f4efe2", [] if voor else [(0, .8, 1.0, 1.8)], roe="kruis", deur=(0, 1.3, 2.05, GROENH, True, 0.) if voor else None)], 0, 1)
        teerrand(p, [a, b] if not voor else [a, a + (b - a) * .29], .55)
        if voor:
            teerrand(p, [a + (b - a) * .71, b], .55)
    # the body under thatch, eight flat sides that lean inwards, a skirt over the foot
    prof = [(4.75, 2.05), (4.62, 2.30), (4.05, 4.4), (3.5, 6.6), (3.05, 8.8), (2.78, Zk)]
    for k in range(8):
        t0, t1 = 2 * PI * (k + .5) / 8, 2 * PI * (k + 1.5) / 8
        R, C = np.zeros((len(prof), 5, 3)), np.zeros((len(prof), 5, 4))
        for i, (r, z) in enumerate(prof):
            A, B = np.array([r * math.cos(t0), r * math.sin(t0)]), np.array([r * math.cos(t1), r * math.sin(t1)])
            for j, u in enumerate(np.linspace(0, 1, 5)):
                q = A + (B - A) * u
                R[i, j] = (c[0] + q[0], c[1] + q[1], z)
                C[i, j] = rgb(hexa(RIET, (.74 + .05 * i) * (.92 if u in (0, 1) else 1.) * (.97 + .03 * (k % 2))))
        U = np.stack([np.tile(np.linspace(0, 3.4, 5), (len(prof), 1)), np.tile(np.array([z for _, z in prof])[:, None], (1, 5))], -1)
        vel(p, "riet", R, C, U, om=False)
        p.pipe([tuple(R[i, 0]) for i in range(1, len(prof))], .055, "wood", "#7a6848", 6)
    K = acht(4.75, 2.05)
    vlak_o = Part()
    vel(vlak_o, "riet", np.stack([K, acht(4.2, 2.12)], 0), rgb(hexa(RIET, .5)), None, dicht=True, om=True)
    p.put(vlak_o, [(0, 0, 0)])
    for z, r in ((4.7, 3.98), (7.3, 3.36)):                # little windows in the thatch
        for k in (1, 3, 5, 7):
            t = 2 * PI * k / 8 + (PI / 4 if z > 5 else 0) * 0
            q = Part()
            q.box(-.42, .42, -.35, .10, 0, .95, "paint", CREME, .02), q.box(-.34, .34, .09, .115, .07, .88, "kamer" if False else "glowpaint", rgb("#ffcf7a", .8), 0), q.box(-.02, .02, .11, .13, .05, .9, "paint", CREME, 0), q.box(-.36, .36, .11, .13, .45, .50, "paint", CREME, 0)
            p.put(q, [(c[0] + r * .945 * math.cos(t), c[1] + r * .945 * math.sin(t), z)], t - PI / 2)
    # the cap
    p.lathe([(2.9, 0), (3.02, .12), (2.9, .30)], "paint", CREME, 40, (*c, Zk - .1))
    m, n = 12, 30
    R, C = np.zeros((m, n, 3)), np.zeros((m, n, 4))
    for i, u in enumerate(np.linspace(0, 1, m)):
        for j in range(n):
            t = 2 * PI * j / n
            f = math.cos(u * PI / 2) ** .62 if i < m - 1 else .02
            R[i, j] = (c[0] + 2.85 * f * math.cos(t), c[1] + (3.25 + .35 * math.sin(t)) * f ** .8 * math.sin(t), Zk + .18 + 3.05 * math.sin(u * PI / 2) ** 1.0)
            C[i, j] = rgb(hexa(RIET, .78 + .24 * u))
    vel(p, "riet", R, C, None, dicht=True)
    p.pipe([(c[0], c[1] + y, Zk + 3.30 - .055 * y * y) for y in np.linspace(-1.9, 1.9, 9)], .13, "gloss", PANROOD, 9)
    # the shield in front, painted, with the shaft through it
    q = Part()
    o_ = np.array([(-1.5, 0), (1.5, 0), (1.35, 1.6), (.7, 2.5), (0, 2.8), (-.7, 2.5), (-1.35, 1.6)])
    upright(q, o_, (), 0, .14, "paint", GROENH), upright(q, o_ * .86 + [0, .16], (), .03, .04, "paint", CREME), upright(q, o_ * .72 + [0, .32], (), .06, .04, "paint", ROOD)
    q.box(-1.7, 1.7, -.05, .16, -.25, .02, "paint", CREME, .02)
    letters_ = "1623"
    p.put(q, [(c[0], c[1] + 3.35, Zk + .30)])
    p.cyl((c[0], c[1] + 1.5, Zk + 1.62), (c[0], -.55, Zk + 1.62), .30, "wood", "#7a5434", 14)
    # the tail that turns the cap to the wind, down to a wheel on the ground
    for s in (-1, 1):
        p.sweep([(c[0] + s * 2.6, c[1] - .6, Zk + .5), (c[0] + s * .35, c[1] - 7.6, 1.4)], rect(-.09, .09, -.09, .09), "wood", "#8a6440", up=(0, 0, 1))
        p.sweep([(c[0] + s * 2.0, c[1] - 2.0, Zk + .5), (c[0] + s * .2, c[1] - 7.4, 1.9)], rect(-.07, .07, -.07, .07), "wood", "#8a6440", up=(0, 0, 1))
    p.sweep([(c[0], c[1] - 2.6, Zk + 1.2), (c[0], c[1] - 7.9, .6)], rect(-.13, .13, -.13, .13), "wood", "#8a6440", up=(1, 0, 0))
    wagenwiel(p, c[0] + .3, c[1] - 7.7, 0, .7, PI / 2, 0, ROOD)
    g.doos(c[0] - .4, c[0] + .5, c[1] - 8.2, c[1] - 7.1, 1.6)
    # millstones against the wall, sacks of flour, a flag
    q = Part()
    q.lathe([(.12, -.12), (.62, -.12), (.64, 0), (.62, .12), (.12, .12), (.12, -.12)], "stone", "#a8a298", 30)
    p.put(q, [(2.75, -.95, .62)], -PI / 4, R=np.array([[1., 0, 0], [0, .15, -.99], [0, .99, .15]])) if False else p.lathe([(.12, 0), (.62, 0), (.64, .1), (.62, .22), (.12, .22)], "stone", "#a8a298", 30, (3.0, -.55, 0))
    zak(p, 1.6, -.05, 0, 1.2), zak(p, 2.1, .1, 0, 1.0, .6), zak(p, -1.7, -.1, 0, 1.1, -.4)
    g.plek.update(As=(c[0], .30, Zk + 1.62), Rook1=(0, -40, -50))
    del g.plek["Rook1"]
    r = 4.35 * math.cos(PI / 8)
    for k in range(3):                                      # three turned squares make the eight sides
        pass
    g.doos(-r, r, c[1] - r * .42, c[1] + r * .42, 10.), g.doos(-r * .42, r * .42, c[1] - r, c[1] + r, 10.), g.doos(-r * .74, r * .74, c[1] - r * .74, c[1] + r * .74, 10.)
    g.lamp(1.3, .5, 2.4, 240), g.lamp(-1.3, .5, 2.4, 200)
    for s in (-1, 1):
        lantaarnhuis(p, s * 1.2, c[1] + r + .05, 1.7)
    return g.klaar()


def wieken():
    """The cross of the mill, 10.6 m each: beams, laths, cloth in four colours, rims that glow a little at night. And the swing that hangs at every end."""
    p = Part()
    R = 10.6
    doek = ("#d8433a", "#f4f0e2", "#2f7fc0", "#f2b52a")
    for k in range(4):
        q = Part()
        q.sweep([(0, 0, .2), (0, 0, R)], rect(-.13, .13, -.11, .11), "wood", "#8a4a30", up=(0, 1, 0))
        n = 19
        for i in range(n):
            z = 2.2 + (R - 2.4) * i / (n - 1)
            q.box(-.42, 1.75, -.02, .025, z - .022, z + .022, "wood", "#b08a56", .004)
        for x in (.62, 1.18, 1.75):
            q.box(x - .022, x + .022, .0, .045, 2.2, R - .2, "wood", "#b08a56", .004)
        q.box(-.46, -.36, -.03, .05, 2.2, R - .2, "paint", CREME, .006)
        K = np.zeros((14, 6, 3))
        for i, z in enumerate(np.linspace(3.0, R - .35, 14)):
            for j, x in enumerate(np.linspace(.16, 1.66, 6)):
                K[i, j] = (x, -.05 - .10 * math.sin(PI * j / 5) * (1 + .25 * math.sin(z * 2.2)), z)
        for om in (False, True):
            vel(q, "fabric", K, rgb(doek[k]), None, om=om)
        for z in np.arange(3.0, R - .3, .82):              # small lamps along the edge
            q.ball((1.78, .06, z), .035, "lamp", rgb("#ffe2a0"), 6, 5)
        q.box(-.2, .2, -.16, .16, R - .1, R + .18, "gloss", doek[k], .03)
        q.cyl((0, .0, R - .9), (0, .62, R - .9), .05, "steel", "#5a6068", 10), q.ball((0, .64, R - .9), .085, "gloss", GOLD, 10, 8)
        p.put(q, [(0, 0, 0)], 0, R=roty(k * PI / 2))
    p.cyl((0, -.35, 0), (0, .32, 0), .34, "steel", "#8a3a2a", 18), p.ball((0, .34, 0), .22, "gloss", GOLD, 14, 10)
    s = Part()                                              # hangs from its pin (the origin), seat 1.9 below; looks +y
    for e in (-1, 1):
        s.pipe([(0, 0, 0), (e * .40, 0, -.35), (e * .40, 0, -1.88)], .018, "fabric", "#d9c59a", 6)
        s.ball((e * .40, 0, -.35), .04, "gloss", GOLD, 8, 6)
    s.box(-.52, .52, -.20, .20, -1.93, -1.86, "gloss", ROOD, .02)
    s.box(-.46, .46, -.23, -.19, -1.50, -1.36, "gloss", ROOD, .015)
    for e in (-1, 1):
        s.cyl((e * .44, -.21, -1.9), (e * .44, -.21, -1.35), .015, "steel", "#5a6068", 6)
    return {"Wieken": p, "Wiekschommel": s}


def varkenshok():
    """The pen of the pigs: a fence he can look over, a house with straw, a pool of mud, a trough, an apple tree's worth of apples."""
    g = Huis("Varkenshok", 14.4, 10.4, 3005)
    p, rng = g.p, g.rng
    w, d = 13., 9.
    c = "#b08a56"
    gaten = {"voor": (3.4, 5.2)}
    zij = [((-w / 2, 0), (w / 2, 0)), ((w / 2, 0), (w / 2, -d)), ((w / 2, -d), (-w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))]
    for a, b in zij:
        a, b = np.array(a), np.array(b)
        L, yaw = np.linalg.norm(b - a), math.atan2(*(b - a)[::-1])
        q = Part()
        n = int(round(L / 1.8))
        for k in range(n + 1):
            q.box(-L / 2 + L * k / n - .07, -L / 2 + L * k / n + .07, -.07, .07, -.1, 1.0, "wood", tone(c, .8), .012)
        poort = a[1] == b[1] == 0                             # the front side: between the fifth and the sixth post it is open
        for zz in (.18, .46, .76):
            for k in range(n):
                if poort and k == 5:
                    continue
                q.box(-L / 2 + L * k / n, -L / 2 + L * (k + 1) / n, .05, .085, zz, zz + .17, "wood", tone(c, rng.uniform(.88, 1.12)), .008)
        p.put(q, [(*(a + b) / 2, 0)], yaw)
    # the gate, wide open against the fence outside
    q = Part()
    for zz in (.18, .46, .76):
        q.box(.06, 1.72, -.02, .02, zz, zz + .15, "paint", CREME, .008)
    for x in (.06, 1.62):
        q.box(x, x + .1, -.035, .035, .12, .98, "paint", CREME, .008)
    q.sweep([(.1, .03, .24), (1.66, .03, .86)], rect(-.05, .05, -.015, .015), "paint", CREME, up=(0, 1, 0)), q.ball((1.68, 0, 1.0), .05, "gloss", GOLD, 8, 6)
    p.put(q, [(-w / 2 + w * 6 / 7, .10, 0)], .14)
    for x0, x1, y0, y1 in ((-w / 2, -w / 2 + w * 5 / 7, -.08, .08), (-w / 2 + w * 6 / 7, w / 2, -.08, .08), (-w / 2, w / 2, -d - .08, -d + .08), (-w / 2 - .08, -w / 2 + .08, -d, 0), (w / 2 - .08, w / 2 + .08, -d, 0)):
        g.doos(x0, x1, y0, y1, 1.0)
    p.box(-w / 2 + .1, w / 2 - .1, -d + .1, -.1, -.06, .025, "grond", "#8a6a48", .02)
    # the pool
    n = 40
    f = rng.uniform(0, 6.28, 3)
    r = lambda t: 1 + .13 * math.sin(2 * t + f[0]) + .08 * math.sin(3 * t + f[1])
    K = np.array([[(1.6 + k * 2.6 * r(t) * math.cos(t), -3.4 + k * 1.75 * r(t) * math.sin(t), z) for t in np.linspace(0, 2 * PI, n + 1)[:-1]] for k, z in ((1.16, .02), (1.06, .075), (.98, .05), (.02, .05))])
    vel(p, "grond", K[:3], rgb("#6a4a32"), None, dicht=True), vel(p, "ijs", K[2:], rgb("#5a3a26"), None, dicht=True)
    g.plek["Modder"] = (1.6, -3.4, .05)
    # the house with a round roof
    x0, x1, y0, y1 = -5.8, -1.8, -8.4, -5.4
    for x in (x0, x1):
        p.box(x - .05, x + .05, y0, y1, 0, 1.71, "wood", ROOD, .01)
    m = (x0 + x1) / 2
    # both ends are filled up to the round roof; in front stays the door of the pigs
    t0 = math.acos(2.05 / 2.27)
    boog = [(m + 2.27 * math.cos(t), 1.2 + 1.12 * math.sin(t)) for t in np.linspace(t0, PI - t0, 17)]
    upright(p, np.array([(m + 2.05, 0.), *boog, (m - 2.05, 0.)]), (), y0, .10, "wood", ROOD)
    upright(p, np.array([(m + 2.05, 0.), *boog, (m - 2.05, 0.), (m - .92, 0.), (m - .92, 1.35), (m - .62, 1.62), (m + .62, 1.62), (m + .92, 1.35), (m + .92, 0.)]), (), y1, .10, "wood", ROOD)
    K = np.array([[(m + 2.3 * math.cos(t), y, 1.2 + 1.15 * math.sin(t)) for t in np.linspace(0, PI, 17)] for y in (y0 - .25, y1 + .35)])
    vel(p, "steel", K, rgb("#c8d2d4"), None, om=True), vel(p, "steel", K - [0, 0, .03], rgb("#8a9498"), None, om=False)
    p.box(x0 + .08, x1 - .08, y0 + .08, y1 + .3, .0, .10, "riet", HOOI, .03)
    q = Part()                                              # a curly tail as its sign
    q.pipe([(.05 * math.cos(t) * (1 + t * .16), .06, .05 * math.sin(t) * (1 + t * .16) + .02 * t) for t in np.linspace(0, 11, 34)], .022, "gloss", "#f7a0b0", 7)
    p.put(q, [(m, y1 + .34, 2.05)], 0, 2.)
    g.doos(x0, x1, y0, y1 - .1, 2.2, 1.7), g.doos(x0, x1, y0 - .1, y0 + .1, 1.9), g.doos(x0 - .1, x0 + .1, y0, y1, 1.9), g.doos(x1 - .1, x1 + .1, y0, y1, 1.9)
    for a, b in ((x0, x0 + 1.1), (x1 - 1.1, x1)):
        g.doos(a, b, y1 - .08, y1 + .08, 1.6)
    # the trough with apples and carrots
    p.box(-1.2, 1.4, -.95, -.35, .08, .16, "wood", tone(c, .8), .01)
    for y in (-.98, -.38):
        p.box(-1.2, 1.4, y - .03, y + .03, .08, .42, "wood", tone(c, .9), .01)
    for x in (-1.2, 1.4):
        p.box(x - .03, x + .03, -1.0, -.34, .0, .44, "wood", tone(c, .8), .01)
    for k in range(34):
        p.ball((rng.uniform(-1.05, 1.25), rng.uniform(-.85, -.5), .24 + rng.uniform(0, .10)), .07, "gloss", ("#d8332a", "#8fc23a", "#f0a030")[k % 3], 8, 6)
    g.doos(-1.25, 1.45, -1.0, -.33, .44)
    g.plek["Trog"] = (.1, -.65, .2)
    return g.klaar()


def big():
    """A pink pig, .8 m long: rigid, the game lets it trot. Looks +y, stands on z 0."""
    p = Part()
    roze, licht = "#f3a3ac", "#f9c3c6"
    e = lambda at, s, c=roze, m="paint", n=16: p.put(Part().ball((0, 0, 0), 1., m, c, n, max(8, n * 2 // 3)), [at], 0, np.array([s]))
    e((0, -.02, .31), (.19, .33, .19), n=20), e((0, .30, .37), (.145, .17, .145)), e((0, .45, .34), (.075, .07, .062), licht)
    for s in (-1, 1):
        e((s * .026, .515, .345), (.014, .012, .020), "#a85a64", "gloss", 8)
        e((s * .062, .405, .425), (.026, .022, .030), "#ffffff", "gloss", 10), e((s * .064, .424, .425), (.016, .012, .020), "#241816", "gloss", 8)
        q = Part()
        upright(q, np.array([(-.055, 0), (.055, 0), (.035, .10), (.0, .135), (-.03, .10)]), (), 0, .02, "paint", roze)
        p.put(q, [(s * .085, .30, .485)], s * -.35, R=rotx(.5))
        for y in (-.21, .17):
            p.cyl((s * .095, y, .22), (s * .10, y + .01, .045), .052, "paint", roze, 9, .042), p.cyl((s * .10, y + .01, .05), (s * .10, y + .015, 0), .044, "gloss", "#7a4a4c", 9, .040)
    p.pipe([(.035 * math.cos(t), -.345 - .008 * t, .36 + .035 * math.sin(t)) for t in np.linspace(0, 9.5, 22)], .013, "paint", roze, 6)
    e((.10, -.10, .42), (.075, .10, .055), "#8a6a5c")
    return {"Big": p}


def kippenhok():
    """The henhouse on legs with a ramp, nests with a lid at the side, a run of wire."""
    g = Huis("Kippenhok", 6.6, 5.4, 3006)
    p, rng = g.p, g.rng
    x0, x1, y0, y1, z0, z1 = -2.9, -.3, -3.6, -1.4, .75, 2.2
    for x in (x0 + .1, x1 - .1):
        for y in (y0 + .1, y1 - .1):
            p.box(x - .06, x + .06, y - .06, y + .06, 0, z0, "wood", "#8a6440", .01)
    q = Part()
    gat_ = [(-1.05, -.55, 0, .75), (.25, .95, .45, 1.05)]
    plank(q, x0 + 1.6, x1 + 1.6, 0, z1 - z0, 0, rng, .2, "#e8b23a", gat_, "wood", True, .05)
    p.put(q, [(-1.6, y1 - .05, z0)])
    for a, b in ((x0, y0), (x1 - .05, y0)):
        p.box(a, a + .05, y0, y1, z0, z1, "wood", "#e8b23a", .008)
    p.box(x0, x1, y0, y0 + .05, z0, z1, "wood", "#e8b23a", .008), p.box(x0, x1, y0, y1, z0 - .06, z0, "wood", "#8a6440", .01), p.box(x0 + .05, x1 - .05, y0 + .06, y0 + .1, z0, z1, "wood", "#3a2a1e", 0)
    p.box(-1.36, -.64, y1 - .02, y1 + .04, z0 + .42, z0 + 1.08, "paint", CREME, .008), p.box(-1.29, -.71, y1 + .02, y1 + .05, z0 + .48, z0 + 1.02, "glowpaint", rgb("#ffcf7a", .8), 0), p.box(-1.02, -.98, y1 + .04, y1 + .06, z0 + .46, z0 + 1.04, "paint", CREME, 0)
    m = (x0 + x1) / 2
    for s in (-1, 1):
        q = Part()
        for k in range(5):
            u0, u1 = k / 5, (k + 1.15) / 5
            A, B = np.array([s * 1.65 * (1 - u0), z1 - .12 + .95 * u0]), np.array([s * 1.65 * (1 - min(1, u1)), z1 - .12 + .95 * min(1, u1)])
            q.sweep([(m + A[0], 0, A[1] + .03), (m + B[0], 0, B[1] + .0)], rect(*((y0 - .25, y1 + .3) if s < 0 else (-y1 - .3, -y0 + .25)), -.02, .02), "wood", tone(ROOD, rng.uniform(.88, 1.1)), up=(0, 0, 1))
        p.put(q, [(0, 0, 0)])
    for y in (y0 + .02, y1 - .03):
        upright(p, np.array([(x0, z1 - .02), (x1, z1 - .02), (m, z1 + .72)]), (), y, .05, "wood", "#e8b23a")
    k_ = Part()                                             # a cock on the roof
    k_.put(Part().ball((0, 0, 0), 1., "gloss", GOLD, 12, 8), [(0, 0, .22)], 0, np.array([[.05, .16, .11]])), k_.put(Part().ball((0, 0, 0), 1., "gloss", GOLD, 10, 8), [(0, .14, .38)], 0, np.array([[.04, .06, .07]]))
    for k in range(4):
        k_.pipe(curve([(0, -.10, .24), (0, -.24, .36 + k * .05), (0, -.30 + k * .03, .30 + k * .11)], 6), .018, "gloss", GOLD, 6)
    k_.ball((0, .15, .46), .03, "gloss", ROOD, 7, 5), k_.cyl((0, 0, 0), (0, 0, .14), .015, "gloss", GOLD, 6), k_.cyl((0, .19, .38), (0, .25, .37), .018, "gloss", "#f0a030", 6, .003)
    p.put(k_, [(m, (y0 + y1) / 2, z1 + .80)], 0, 1.2)
    A, B = np.array([-2.4, y1 + .02, z0 + .0]), np.array([-2.4, y1 + 1.45, .02])                 # the ramp with laths
    p.sweep([tuple(A), tuple(B)], rect(-.22, .22, -.02, .02), "wood", "#b08a56", up=(0, 0, 1))
    for k in range(7):
        c = A + (B - A) * (k + .5) / 7
        p.box(c[0] - .22, c[0] + .22, c[1] - .02, c[1] + .02, c[2] + .01, c[2] + .05, "wood", "#8a6440", .004)
    # nests along the right side, open for him: straw and eggs
    for k in range(3):
        y = y0 + .4 + k * .68
        p.box(x1, x1 + .5, y - .30, y + .30, z0 - .02, z0 + .03, "wood", "#c8942f", .006), p.box(x1 + .46, x1 + .5, y - .30, y + .30, z0, z0 + .26, "wood", "#c8942f", .006)
        for e in (-.30, .30):
            p.box(x1, x1 + .5, y + e - .015, y + e + .015, z0, z0 + .42, "wood", "#c8942f", .004)
        hooi(p, x1 + .24, y, z0 + .02, .22, .10, rng)
        if k != 1:
            p.put(Part().ball((0, 0, 0), 1., "paint", ("#f4e2c8", "#ffffff", "#e8c8a0")[k], 12, 9), [(x1 + .24, y, z0 + .15)], 0, np.array([[.055, .07, .055]]))
    g.plek["Ei"] = (x1 + .24, y0 + .4 + .68, z0 + .14)
    # the run
    X0, X1, Y0, Y1 = -3.2, 3.2, -4.6, .0
    ho = [(X0, Y1), (X0, Y0), (X1, Y0), (X1, Y1)]
    for a, b in (((X0, Y1), (X0, Y0)), ((X0, Y0), (X1, Y0)), ((X1, Y0), (X1, Y1)), ((X0, Y1), (.8, Y1))):
        a, b = np.array(a), np.array(b)
        L = np.linalg.norm(b - a)
        n = max(1, int(round(L / 1.6)))
        for k in range(n + 1):
            c = a + (b - a) * k / n
            p.cyl((*c, 0), (*c, 1.25), .035, "wood", "#8a6440", 7)
        for zz in np.arange(.08, 1.2, .16):
            p.cyl((*a, zz), (*b, zz), .006, "steel", "#a8b2b8", 4)
        for k in range(int(L / .2)):
            c = a + (b - a) * (k + .5) * .2 / L
            p.cyl((*c, .05), (*c, 1.2), .005, "steel", "#a8b2b8", 4)
        u = np.array([b[1] - a[1], a[0] - b[0]]) / L * .05
        g.doos(min(a[0], b[0]) - .05, max(a[0], b[0]) + .05, min(a[1], b[1]) - .05, max(a[1], b[1]) + .05, 1.25)
    p.lathe([(0, .0), (.22, .0), (.22, .05), (.13, .08), (.13, .34), (.10, .40), (0, .42)], "gloss", ROOD, 16, (1.4, -3.2, 0)), p.box(.9, 2.2, -1.9, -1.7, .02, .10, "wood", "#8a6440", .01)
    g.doos(x0, x1, y0, y1, z1 + .4), g.doos(x1, x1 + .5, y0 + .1, y1 - .1, z0 + .3)
    g.lamp(-1.0, y1 + .5, 1.7, 90)
    return g.klaar()


def silo():
    """A silo for the winter food of the cows: rolled steel in rings, a red cap, a ladder in a cage, a pipe down to the cow stable."""
    g = Huis("Silo", 6.4, 6.4, 3007)
    p, rng = g.p, g.rng
    R, H, c = 2.5, 10.4, (0., -3.0)
    q, ringen = [], 52
    for k in range(ringen):                                 # waves in the steel
        z = .35 + (H - .35) * k / ringen
        s = (H - .35) / ringen
        q += [(R, z), (R + .035, z + s * .25), (R, z + s * .5), (R - .03, z + s * .75)]
    p.lathe([(R + .22, 0), (R + .22, .35), (R, .35)], "concrete", "#b8b4aa", 40, (*c, 0))
    p.lathe(q + [(R, H)], "steel", "#c4ced2", 40, (*c, 0))
    for z in np.linspace(1.6, H - .5, 6):
        p.lathe([(R + .03, z - .07), (R + .075, z - .05), (R + .075, z + .05), (R + .03, z + .07)], "steel", "#8e9aa0", 40, (*c, 0))
    p.lathe([(R + .02, H - .04), (R + .20, H - .02), (R + .20, H + .10), (R * .93, H + .55), (R * .72, H + 1.15), (R * .40, H + 1.62), (.34, H + 1.80), (.34, H + 2.05), (0, H + 2.15)], "gloss", ROOD, 40, (*c, 0))
    for k in range(8):                                      # ribs over the cap
        t = 2 * PI * k / 8
        p.pipe([(c[0] + r * math.cos(t), c[1] + r * math.sin(t), H + z) for r, z in ((R * .94, .57), (R * .73, 1.17), (R * .41, 1.65), (.34, 1.83))], .035, "gloss", tone(ROOD, .8), 6)
    p.pipe([(c[0], c[1], H + 2.1), (c[0], c[1], H + 2.9)], .02, "gloss", GOLD, 6), p.ball((c[0], c[1], H + 2.95), .09, "gloss", GOLD, 10, 8)
    # the ladder on the side of the yard
    y = c[1] + R + .16
    for e in (-1, 1):
        p.box(e * .24 - .02, e * .24 + .02, y - .02, y + .03, .4, H + .5, "gloss", "#f2b52a", .006)
    for z in np.arange(.6, H + .4, .32):
        p.cyl((-.24, y, z), (.24, y, z), .014, "steel", "#8e9aa0", 6)
    for z in np.arange(2.6, H + .5, .92):
        p.pipe([(.36 * math.cos(t) * 1.05, y + .02 + .62 * math.sin(t), z) for t in np.linspace(0, PI, 11)], .016, "gloss", "#f2b52a", 6)
    for t in (.35, PI / 2, PI - .35):
        p.box(.378 * math.cos(t) - .014, .378 * math.cos(t) + .014, y + .02 + .62 * math.sin(t) - .01, y + .02 + .62 * math.sin(t) + .01, 2.6, H + .35, "gloss", "#f2b52a", 0)
    # the pipe that fills it, a hatch, a cow painted on its belly
    p.pipe([(-R - .34, c[1], .5), (-R - .34, c[1], H + .2), (-R + .1, c[1], H + 1.35), (-.5, c[1], H + 1.95)], .13, "steel", "#a8b4b8", 12)
    p.lathe([(.34, 0), (.34, .05), (.28, .08), (0, .08)], "gloss", "#2f6fb0", 20, (-R - .34, c[1], .0))
    p.box(1.0, 1.75, c[1] + 2.05, c[1] + 2.42, .7, 1.7, "gloss", "#2f6fb0", .04)
    g.doos(-R, R, c[1] - R * .42, c[1] + R * .42, H + 1.), g.doos(-R * .42, R * .42, c[1] - R, c[1] + R, H + 1.), g.doos(-R * .74, R * .74, c[1] - R * .74, c[1] + R * .74, H + 1.), g.doos(-R - .5, -R, c[1] - .16, c[1] + .16, H)
    return g.klaar()


def ei():
    """Small things that move: an egg, the basket they go in, the milk that rises in the pail."""
    a, b, c = Part(), Part(), Part()
    a.lathe([(0, -.075), (.022, -.072), (.040, -.058), (.052, -.034), (.055, -.008), (.050, .022), (.038, .050), (.020, .068), (0, .075)], "paint", "#f4e2c8", 14)
    rng = np.random.default_rng(5)
    for k in range(9):                                      # woven: rings of willow, each a little beside the last
        r = .20 + .055 * math.sin(k / 8 * PI * .55)
        b.pipe([((r + .010 * (-1) ** (m + k)) * math.cos(2 * PI * m / 24), (r + .010 * (-1) ** (m + k)) * math.sin(2 * PI * m / 24), .02 + k * .026) for m in range(25)], .015, "wood", tone("#b98a4e", rng.uniform(.85, 1.12)), 6)
    for m in range(12):
        t = 2 * PI * m / 12
        b.pipe([((.20 + .055 * math.sin(u * PI * .55)) * math.cos(t), (.20 + .055 * math.sin(u * PI * .55)) * math.sin(t), .02 + u * .21) for u in np.linspace(0, 1, 5)], .011, "wood", "#8a6440", 5)
    b.lathe([(0, .012), (.20, .012)][::-1], "wood", "#a87c4c", 20), b.lathe([(0, .05), (.19, .05)][::-1], "riet", HOOI, 16)
    b.pipe([(.25 * math.cos(t), 0, .22 + .27 * math.sin(t)) for t in np.linspace(0, PI, 13)], .015, "wood", "#a87c4c", 7)
    c.lathe([(0, 0), (.15, 0)][::-1], "gloss", "#fffdf6", 20)
    return {"Ei": a, "Mand": b, "Melkspiegel": c}


GEBOUWEN = (hoeve, hooischuur, koestal, molen, varkenshok, kippenhok, silo)
DINGEN = (wieken, big, ei)
