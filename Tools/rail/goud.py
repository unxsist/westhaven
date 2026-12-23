"""Loading gold at Goudstad: a bin on timber legs beside the track with a chute over it, the spout that comes down over the wagon, the wheel on
the platform that opens it, and the heap that grows on the sand wagon. Axes as everywhere: +x along the rails, y 0 their middle, z 0 their top.
The platform lies on +y; nothing hangs lower than 5.35 m over the rails (the caboose is 5.10 high)."""
from werk import *
from stoom import star

W1, W2, W3, NUT, GOLDY = "#a9713c", "#8f5c30", "#c08a50", "#3a3532", "#ffbf24"


def nugget(p, q, r, rng, col=GOLDY, mat="messing"):
    """A lump of gold: knobs and hollows, and small flat faces that catch the sun (smooth and round it was a lemon)."""
    b = Part(); b.ball((0, 0, 0), 1., mat, col, 13, 9)
    k = unit(rng.normal(size=(7, 3))); h = rng.uniform(.22, .50, 7); d_ = unit(rng.normal(size=(3, 3)))
    for m, l in b.mats.items():
        for c in l:
            d = unit(c[0].copy()); f = np.maximum(d @ k.T, 0) ** 5 @ h - .34 * (np.maximum(d @ d_.T, 0) ** 8).sum(1)
            c[0][:] = d * (.74 + f)[:, None]
            c[2] = np.asarray(flat(c[0], c[1]), c[2].dtype)
    p.put(b, [tuple(q)], yaw=rng.uniform(0, 6), scale=np.array([[r * rng.uniform(.9, 1.3), r * rng.uniform(.8, 1.15), r * rng.uniform(.7, .95)]]))


def heap(p, rng):
    """The gold on the sand wagon (13 m long); the game makes it as high as there is gold. z 0: the height of the sand in the middle."""
    nx, ny = 66, 17
    X, Y = np.meshgrid(np.linspace(-6.5, 6.5, nx), np.linspace(-1.30, 1.30, ny), indexing="ij")
    Z = -.62 + 1.12 * np.clip(1 - (Y / 1.42) ** 2, 0, 1) * (.76 + .24 * np.sin(X * 1.25 + 1.1)) * np.clip((6.62 - np.abs(X)) * .75, 0, 1) + rng.normal(0, .022, X.shape)
    p.sheet(np.stack([X, Y, Z], 2), "lak", "#e8950f", None, False)
    for _ in range(230):
        x, y = rng.uniform(-6.2, 6.2), rng.uniform(-1.12, 1.12)
        z = float(Z[np.abs(X[:, 0] - x).argmin(), np.abs(Y[0] - y).argmin()])
        nugget(p, (x, y, z + .02), rng.uniform(.06, .17), rng, *((WHITE, "messing") if rng.random() < .3 else (("#f5a81c", "#ffc43a", "#e8930f")[rng.integers(3)], "lak")))


def loader(p, rng):
    tone = lambda: (W1, W2, W3)[rng.integers(3)]
    post = lambda a, b, w=.15: p.sweep([a, b], [(-w, -w), (w, -w), (w, w), (-w, w)], "plankhout", tone(), True, up=(1, 0, 0))
    y0, y1, x0, x1, zb = -8.4, -3.7, -2.5, 2.5, 7.4
    for x in (x0, 0., x1):
        for y in (y0, y1):
            post((x, y, zb + .1), (x, y + (-.35 if y == y0 else .0), -4.0), .17)
        for z in (1.6, 4.6):
            post((x, y0 - .1, z), (x, y1, z), .10)
        post((x + .20, y0, 1.6), (x + .20, y1, 4.6), .08); post((x + .20, y0, 7.2), (x + .20, y1, 4.6), .08)
    for y in (y0, y1):
        for z in (1.6, 4.6):
            p.box(x0 - .3, x1 + .3, y - .27 if y == y0 else y + .17, y - .17 if y == y0 else y + .27, z - .11, z + .11, "plankhout", tone(), .012)
        for a, b in ((x0, 0.), (0., x1)):
            o = y - .32 if y == y0 else y + .30
            for za, zb_ in (((1.7, 4.5), (4.7, 7.2)) if y == y0 else ((4.7, 7.2),)):
                p.sweep([(a, o, za), (b, o, zb_)], [(-.09, -.03), (.09, -.03), (.09, .03), (-.09, .03)], "plankhout", tone(), True, up=(0, 1, 0))
    p.box(x0 - .35, x1 + .35, y0 - .35, y1 + .35, zb - .02, zb + .20, "plankhout", W2, .02)
    # the bin: planks lying down, uprights outside, and gold over its edge
    zt = zb + 2.6
    for k in range(9):
        z = zb + .22 + k * .265
        for y in (y0, y1):
            p.box(x0, x1, y - .05, y + .05, z, z + .25, "plankhout", tone(), .010)
        for x in (x0, x1):
            p.box(x - .05, x + .05, y0, y1, z, z + .25, "plankhout", tone(), .010)
    for x in (x0, -.85, .85, x1):
        for y in (y0 - .13, y1 + .13):
            p.box(x - .09, x + .09, y - .09, y + .09, zb, zt + .15, "plankhout", W2, .012)
    for y in (y0 + 1.5, y1 - 1.5):
        for x in (x0 - .13, x1 + .13):
            p.box(x - .09, x + .09, y - .09, y + .09, zb, zt + .15, "plankhout", W2, .012)
    X, Y = np.meshgrid(np.linspace(x0 + .06, x1 - .06, 22), np.linspace(y0 + .06, y1 - .06, 20), indexing="ij")
    Z = zt - .45 + .95 * np.clip(1 - (X / 2.9) ** 2, 0, 1) * np.clip(1 - ((Y - (y0 + y1) / 2) / 2.8) ** 2, 0, 1) + rng.normal(0, .03, X.shape)
    p.sheet(np.stack([X, Y, Z], 2), "lak", "#e8950f", None, False)
    for _ in range(110):
        i, j = rng.integers(1, 21), rng.integers(1, 19)
        nugget(p, (X[i, j], Y[i, j], Z[i, j] + .03), rng.uniform(.10, .24), rng, *((WHITE, "messing") if rng.random() < .3 else (("#f5a81c", "#ffc43a", "#e8930f")[rng.integers(3)], "lak")))
    # four posts and a roof of planks over it, with a star on both ends
    for x in (x0, x1):
        for y in (y0, y1):
            post((x, y, zt + .1), (x, y, zt + 2.2), .10)
        p.box(x - .09, x + .09, y0 - .2, y1 + .2, zt + 2.12, zt + 2.30, "plankhout", W2, .012)
    ym, half = (y0 + y1) / 2, (y1 - y0) / 2 + .55
    for s in (-1, 1):
        for k in range(8):
            a, b = k / 8, (k + 1.08) / 8
            P = [(x0 - .6, ym + s * half * a, zt + 3.55 - 1.3 * a), (x1 + .6, ym + s * half * a, zt + 3.55 - 1.3 * a), (x1 + .6, ym + s * half * b, zt + 3.52 - 1.3 * b), (x0 - .6, ym + s * half * b, zt + 3.52 - 1.3 * b)]
            p.sweep([((x0 - .6), ym + s * half * (a + b) / 2, zt + 3.55 - 1.3 * (a + b) / 2 + .03 * (k % 2)), ((x1 + .6), ym + s * half * (a + b) / 2, zt + 3.55 - 1.3 * (a + b) / 2 + .03 * (k % 2))],
                    [(-.20, -.025), (.20, -.025), (.20, .025), (-.20, .025)], "plankhout", ("#b8503a", "#a94632", "#c25a42")[rng.integers(3)], True, up=(0, s * 1.3 / 2.9, 1))
    for x, s in ((x0 - .16, -1), (x1 + .16, 1)):
        q = Part(); plaat(q, star(.62, .46), (), 0, 1, .07, "messing", GOLDY); p.put(q, [(x, ym, zt + 2.72)], R=np.array([[0, float(s), 0], [-float(s), 0, 0], [0, 0, 1.]]))
        p.sweep([(x - s * .05, ym - half, zt + 2.27), (x - s * .05, ym, zt + 3.50)], [(-.07, -.05), (.07, -.05), (.07, .05), (-.07, .05)], "plankhout", W2, True, up=(1, 0, 0))
        p.sweep([(x - s * .05, ym + half, zt + 2.27), (x - s * .05, ym, zt + 3.50)], [(-.07, -.05), (.07, -.05), (.07, .05), (-.07, .05)], "plankhout", W2, True, up=(1, 0, 0))
    # the chute: a trough of planks with an iron floor, from the bin to over the middle of the track, held up by two struts
    a, b = np.array([0, y1 + .1, zb + .55]), np.array([0, -.02, 6.55])
    d = unit(b - a); up = np.array([0, -d[2], d[1]])
    for x in (-.62, .62):
        for k in range(2):
            p.sweep([a + [x, 0, 0] + up * (.16 + .27 * k), b + [x, 0, 0] + up * (.16 + .27 * k)], [(-.03, -.13), (.03, -.13), (.03, .13), (-.03, .13)], "plankhout", tone(), True, up=tuple(up))
    p.sweep([a, b], [(-.62, -.03), (.62, -.03), (.62, .03), (-.62, .03)], "ijzer", "#8d9399", True, up=tuple(up))
    for t in (.12, .5, .9):
        c = a + (b - a) * t
        p.box(-.74, .74, c[1] - .06, c[1] + .06, c[2] - .16, c[2] - .03, "plankhout", W2, .01)
        for x in (-.70, .70):
            p.box(x - .045, x + .045, c[1] - .06, c[1] + .06, c[2] - .10, c[2] + .62, "plankhout", W2, .01)
    for x in (-.62, .62):
        post((x, y1, 4.9), tuple(a + (b - a) * .55 + [x, 0, -.16]), .07)
    # a collar at its end for the spout, wheels and a rope over the roof
    turned(p, [(.50, 5.62), (.62, 5.62), (.62, 6.62), (.50, 6.62)], (0, 0, 0), "z", "ijzer", "#6a7076", 26)
    for z in (5.70, 6.10, 6.50):
        turned(p, [(.61, z), (.655, z + .01), (.655, z + .07), (.61, z + .08)], (0, 0, 0), "z", "messing", WHITE, 26)
    # a ladder, a lantern by the chute, crates and a barrow on the ground side
    for s in (-1, 1):
        p.sweep([(x1 + .62, y0 + 1.2 + s * .24, -1.6), (x1 + .34, y0 + 1.2 + s * .24, zt + .7)], [(-.035, -.05), (.035, -.05), (.035, .05), (-.035, .05)], "plankhout", W3, True, up=(0, 1, 0))
    for z in np.arange(-1.3, zt + .5, .34):
        x = x1 + .62 - .28 * (z + 1.6) / (zt + 2.3)
        p.cyl((x, y0 + .96, z), (x, y0 + 1.44, z), .025, "plankhout", W1, 7)
    for x in (-1.6, 1.6):
        p.pipe([(x, y1 + .2, 6.95), (x, y1 + .75, 7.05), (x, y1 + .95, 6.85)], .025, "ijzer", NUT, 6)
        turned(p, [(.02, 0), (.12, .02), (.13, .10), (.02, .16)], (x, y1 + .95, 6.68), "z", "ijzer", NUT, 14); p.ball((x, y1 + .95, 6.60), .085, "schijn", "#ffcf7a", 12, 8)


def spout(p):
    """The iron pipe in the collar: it comes down 1.05 m when the gold flows. z 0: the lower edge while it is up (5.37 m)."""
    turned(p, [(.44, 0), (.50, 0), (.475, 1.38), (.415, 1.38)], (0, 0, 0), "z", "ijzer", "#9aa1a7", 26)
    turned(p, [(.49, .0), (.535, .01), (.535, .10), (.49, .11)], (0, 0, 0), "z", "messing", WHITE, 26)


def stand(p):
    """The post with the wheel, on the platform (z 0 the platform). A picture of gold on it instead of words."""
    p.box(-.34, .34, -.24, .24, 0, .10, "ijzer", NUT, .02)
    p.prism([(-.17, -.14), (.17, -.14), (.17, .14), (-.17, .14)], .10, 1.02, "plankhout", W1)
    p.box(-.21, .21, -.18, .18, 1.0, 1.10, "messing", WHITE, .015)
    plaat(p, rrect(-.42, .42, 1.12, 1.80, .08), (), -.05, 1, .05, "lak", "#7a2f22"); plaat(p, rrect(-.46, .46, 1.08, 1.84, .10), [rrect(-.40, .40, 1.14, 1.78, .07)], -.03, 1, .08, "messing", WHITE)
    rng = np.random.default_rng(4)
    for x, z, r in ((-.17, 1.32, .13), (.13, 1.30, .14), (-.01, 1.50, .13), (.02, 1.29, .10)):
        nugget(p, (x, .01, z), r, rng, "#ffb727", "lak")


def wheel_(p):
    """The wheel itself, round its axle along y, z 0 the middle: red, with a knob to turn it by."""
    ring(p, 0, 0, 0, .33, .05, .05, "lak", "#d8332a") if False else p.pipe([(.33 * math.cos(a), 0, .33 * math.sin(a)) for a in np.linspace(0, 2 * PI, 33)], .032, "lak", "#d8332a", 9)
    for k in range(5):
        a = 2 * PI * k / 5
        p.cyl((0, 0, 0), (.33 * math.cos(a), 0, .33 * math.sin(a)), .018, "lak", "#d8332a", 8)
    p.cyl((0, -.10, 0), (0, .05, 0), .055, "messing", WHITE, 16); p.cyl((.33, 0, 0), (.33, .13, 0), .028, "plankhout", W3, 10)


def make(parts, seats):
    rng = np.random.default_rng(31)
    loader(parts["Goudlader"], rng); spout(parts["GoudTuit"]); stand(parts["GoudPost"]); wheel_(parts["GoudRad"]); heap(parts["GoudBult"], rng); nugget(parts["GoudKlomp"], (0, 0, 0), .11, rng, "#ffb727", "lak")


LOOSE = ("GoudBult", "Goudlader")


def views(parts, out):
    from goederen import wagon, sand, WHEEL, BOG
    s = Part(); sand(s, np.random.default_rng(12)); ax = Part(); axle(ax, WHEEL, "wheel", n=9, hub=.11, rim=.07, col="#4a3a2e")
    it = [(parts["Goudlader"], (0, 0, 0)), (parts["GoudTuit"], (0, 0, 4.32)), (s, (0, 0, 0)), (parts["GoudBult"], (0, 0, .98 + 2.08)), (parts["GoudPost"], (-2, 2.6, 1.05)), (parts["GoudRad"], (-2, 2.86, 1.85))]
    it += [(ax, (e * BOG + d, 0, WHEEL)) for e in (-1, 1) for d in (-.95, .95)]
    look_at(scene(it), {"goud_a": ((13, 11, 4.2), (0, -2, 4.6), 62), "goud_b": ((-6, 6.5, 2.9), (.5, -.5, 3.4), 66), "goud_c": ((-3.2, 5.2, 2.7), (-1.6, 2.4, 2.3), 50), "goud_d": ((-13, -15, 6), (0, -5, 5), 60)}, out, ground=-1.0)
