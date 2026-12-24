"""The winter village: chalets with stone below and wood above, an inn, a bakery, a church with an onion tower, a hut at the ice."""
from basis import *

HOUTEN = ("#a8703c", "#8f5a30", "#b98048", "#7a4a2a")


# ------------------------------------------------------------------ snow on a roof
def dakvacht(p, x0, x1, y0, y1, z, h, rng, uit=1.0, kop=1.4, dik=.40, langs_="y", ijs=True, kaal=()):
    """Snow over a gabled roof. x0..y1 is the plan of the walls, z the height of the eaves at the wall, h of the ridge above it."""
    L, W = (y1 - y0, x1 - x0) if langs_ == "y" else (x1 - x0, y1 - y0)
    s = h / (W / 2)
    X, Y = L / 2 + kop, W / 2 + uit
    fa = rng.uniform(0, 6.28, 8)
    nx, ny = max(21, int(X * 2 / .42)), max(21, int(Y * 2 / .34) | 1)
    P = np.zeros((nx, ny, 3))
    for i, u in enumerate(np.linspace(-1, 1, nx)):
        for j, v in enumerate(np.linspace(-1, 1, ny)):
            golf = .10 * math.sin(u * X * .9 + fa[0]) + .06 * math.sin(u * X * 2.3 + fa[1])
            x, y = u * (X + .06 * math.sin(v * 5 + fa[2])), v * (Y + .10 + golf)
            rand = min(1., (1 - abs(u)) * X / .34, (1 - abs(v)) * Y / .42)
            top = dik * math.sqrt(max(0., 1 - (1 - rand) ** 2)) * (1 + .20 * math.sin(u * X * .7 + fa[3]) * math.sin(v * Y * .9 + fa[4]) + .07 * math.sin(x * 2.9 + fa[5]) * math.sin(y * 2.2 + fa[6]))
            nok = .24 * math.exp(-(y / .55) ** 2)
            P[i, j] = (x, y, h - s * abs(y) - nok + top + .13 - (.16 if abs(v) == 1 else .10 if abs(u) == 1 else 0))
    q = Part()
    q.sheet(P, "sneeuw", SNEEUW, None)
    if ijs:
        for v in (-1, 1):
            n = int(X * 2 / .30)
            for k in range(n):
                x = -X + .25 + (2 * X - .5) * (k + rng.uniform(.2, .8)) / n
                if rng.random() < .66:
                    l = rng.uniform(.10, .55) * (.5 + .5 * abs(math.sin(x * .8 + fa[7])))
                    q.cyl((x, v * (Y + .02), h - s * Y + .10), (x, v * (Y + .02), h - s * Y + .02 - l), .034, "ijs", "#cfe8f8", 6, .004)
    p.put(q, [((x0 + x1) / 2, (y0 + y1) / 2, z)], 0. if langs_ == "x" else PI / 2)


def sneeuwrand(p, pts, rng, b=.75, h=.42, z=0.):
    """A bank of snow along a wall or a path: pts (x, y) with the wall on their right hand."""
    q = np.asarray(pts, float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    n = max(4, int(L[-1] / .45))
    t = np.linspace(0, L[-1], n)
    m = np.column_stack([np.interp(t, L, q[:, 0]), np.interp(t, L, q[:, 1])])
    r = np.gradient(m, axis=0)
    r /= np.linalg.norm(r, axis=1)[:, None] + 1e-9
    nn = np.column_stack([-r[:, 1], r[:, 0]])              # away from the wall
    fa = rng.uniform(0, 6.28, 3)
    prof = np.array([(-.10, .92), (.10, 1.), (.32, .90), (.55, .62), (.78, .28), (1., -.08)])
    P = np.zeros((n, len(prof), 3))
    for i in range(n):
        eind = min(1., min(t[i], L[-1] - t[i]) / .6)
        k = (1 + .28 * math.sin(t[i] * 1.3 + fa[0]) + .16 * math.sin(t[i] * 3.1 + fa[1]))
        hh, bb = h * k * math.sqrt(max(.0, 1 - (1 - eind) ** 2)), b * (1 + .22 * math.sin(t[i] * 1.9 + fa[2])) * (.55 + .45 * eind)
        for j, (u, v) in enumerate(prof):
            P[i, j] = (*(m[i] + nn[i] * u * bb), z + (v * hh if v > 0 else v))
    p.sheet(P, "sneeuw", SNEEUW, None)


# ------------------------------------------------------------------ walls
def hartluik(p, x0, x1, z0, z1, col, y=.05):
    """Shutters of boards with a heart, open."""
    b = min(.52, (x1 - x0) * .46)
    for s, x in ((-1, x0), (1, x1)):
        a, c = sorted((x + s * .07, x + s * (.07 + b)))
        n = 3
        for k in range(n):
            p.box(a + (c - a) * k / n + .004, a + (c - a) * (k + 1) / n - .004, y, y + .035, z0 - .03, z1 + .03, "wood", tone(col, 1.06 if k % 2 else .97), .006)
        for zz in (z0 + .12, z1 - .24):
            p.box(a + .015, c - .015, y + .03, y + .055, zz, zz + .11, "wood", tone(col, .82), .006)
        hartje(p, (a + c) / 2, (z0 + z1) / 2 + .03, y + .045, .085, CREME, dik=.012)


def groenbak(p, x0, x1, z, rng, y=.05, col="#6b4426"):
    """A window box with fir, red berries and a cap of snow."""
    p.box(x0, x1, y, y + .24, z - .20, z, "wood", col, .012)
    groen(p, (x0 + .02, y + .02, z - .02), (x1 - .02, y + .26, z + .16), int((x1 - x0) * 30), rng, .15, ("#1f5a34", "#2c7040", "#3b8450"))
    for k in range(int((x1 - x0) / .16)):
        p.ball((x0 + .08 + k * .16 + rng.uniform(-.04, .04), y + .22 + rng.uniform(-.02, .05), z + rng.uniform(.0, .14)), .026, "gloss", "#d8231f", 7, 5)
    p.box(x0 + .02, x1 - .02, y + .02, y + .16, z + .06, z + .13, "sneeuw", SNEEUW, .035)


def muurvak(soort, col, ramen=(), luik=None, frame=CREME, staand=False, bak=.0, deur=None, kans=.7, roe="roeden", extra=None):
    """A whole storey of one side. ramen: (x, wide, z0, z1), x from the middle. deur: (x, wide, high, colour, double, arch)."""
    def maak(p, w, h, rng):
        gt = [gat(x - b / 2, x + b / 2, a, c) for x, b, a, c in ramen]
        if deur:
            gt.append(gat(deur[0] - deur[1] / 2, deur[0] + deur[1] / 2, 0, deur[2], deur[5]))
        hout_ = soort == "hout"
        slab(p, w, h, "wood" if hout_ else soort, tone(col, .72) if hout_ else col, gt)
        if hout_:
            plank(p, -w / 2, w / 2, .02, h - .02, 0., rng, .23, col, [(x - b / 2 - .02, x + b / 2 + .02, a - .02, c + .02) for x, b, a, c in ramen], "wood", staand)
        for x, b, a, c in ramen:
            raam(p, x - b / 2, x + b / 2, a, c, -.22, frame, roe if b > .9 else "kruis", 0, None if hout_ else "#cfc6b8", None, rng, kans=kans)
            if hout_:                                      # a frame of boards round it
                for u in (x - b / 2 - .06, x + b / 2 + .06):
                    p.box(u - .06, u + .06, .0, .075, a - .05, c + .05, "wood", tone(col, .62), .008)
                p.box(x - b / 2 - .17, x + b / 2 + .17, .0, .09, c + .02, c + .15, "wood", tone(col, .62), .01)
                p.box(x - b / 2 - .17, x + b / 2 + .17, .0, .12, a - .14, a - .02, "wood", tone(col, .62), .01)
            if luik:
                hartluik(p, x - b / 2 - (.06 if hout_ else 0), x + b / 2 + (.06 if hout_ else 0), a, c, luik, .06 if hout_ else .015)
            if rng.random() < bak and a > .4:
                groenbak(p, x - b / 2 + .02, x + b / 2 - .02, a - .02, rng, .10)
            else:
                p.box(x - b / 2 + .02, x + b / 2 - .02, .0, .13, a, a + .055, "sneeuw", SNEEUW, .025)
        if deur:
            x, b, hd, dcol, dub, hg = deur
            voordeur(p, x, b, .05, hd, dcol, -.22, hg, False, dub, "#cfc6b8" if not hout_ else CREME)
            if hg:
                lijn(p, boog(x - b / 2 - .12, x + b / 2 + .12, hd, hg + .12, 14), .24, .24, .06, "stone", "#b8ada0")
                for s in (-1, 1):
                    p.box(x + s * (b / 2 + .12) - .12, x + s * (b / 2 + .12) + .12, -.18, .06, 0, hd, "stone", "#b8ada0", .015)
        if extra:
            extra(p, w, h, rng)
    return maak


def keien(p, a, b, h, rng, col="#a59c90", dik=.10):
    """A foot of field stones along a wall, uneven on top."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    yaw = math.atan2(*(b - a)[::-1])
    q = Part()
    z = 0.
    while z < h:
        hh, x = rng.uniform(.22, .34), -.05
        while x < L:
            bb = rng.uniform(.28, .62)
            if z + hh < h + rng.uniform(-.05, .28):
                q.box(x + .012, min(x + bb, L + .05) - .012, -.05, dik + rng.uniform(-.02, .035), z + .012, z + hh - .012, "stone", tone(col, rng.uniform(.78, 1.12)), .05)
            x += bb
        z += hh
    p.put(q, [(*a, 0)], yaw)


# ------------------------------------------------------------------ roof
def bergdak(g, w, d, H, h, hout, rand, venster=None, uit=1.05, kop=1.45, staand=True, kop_achter=None, x=0., y=0., dik=.40):
    """The wide roof of a mountain house, its gable to the front: boards in the gable, purlins that stick out, a sawn edge, and snow."""
    p, rng = g.p, g.rng
    x0, x1 = x - w / 2, x + w / 2
    gt = []

    def gevel(q, W, hh):
        r = venster(q, W, hh) if venster else ()
        gt[:] = r
        return r
    kapdak(p, x0, x1, y - d, y, H, h, "y", "wood", "#6b4630", "wood", tone(hout, .72), uit, kop, rand, gevel, rng, False, tone(hout, .8))
    # boards in both gables, one by one, cut along the roof
    for yy, yaw, gg in ((y, 0., [(o[:, 0].min(), o[:, 0].max(), o[:, 1].min(), o[:, 1].max()) for o in map(np.asarray, gt)]), (y - d, PI, [])):
        q = Part()
        n = int(w / .24)
        for k in range(n):
            a, b = -w / 2 + w * k / n + .006, -w / 2 + w * (k + 1) / n - .006
            za, zb = (h * (1 - abs(v) / (w / 2)) - .10 for v in (a, b))
            if min(za, zb) < .06:
                continue
            c = tone(hout, rng.uniform(.88, 1.10))
            st = [(0., None)]
            for u0, u1, lo, hi in gg:
                if b > u0 - .02 and a < u1 + .02:
                    st = [(0., lo - .02), (hi + .02, None)]
            for lo, hi in st:
                if hi is None:
                    if min(za, zb) > lo + .04:
                        upright(q, np.array([(a, lo), (b, lo), (b, zb), (a, za)]), (), .05, .05, "wood", c)
                elif hi > lo + .04:
                    q.box(a, b, 0, .05, lo, min(hi, za, zb), "wood", c, .006)
        p.put(q, [(x, yy, H)], yaw)
    s = h / (w / 2)
    ka = kop if kop_achter is None else kop_achter
    for u in (-.94, -.5, 0., .5, .94):                     # purlins with a carved end and a brace
        zz = H + h * (1 - abs(u)) - .20
        for e, k, yy in ((1, kop, y), (-1, ka, y - d)):
            aa, bb = sorted((yy - e * .1, yy + e * (k - .12)))
            p.box(x + u * w / 2 - .10, x + u * w / 2 + .10, aa, bb, zz - .22, zz, "wood", tone(hout, .70), .025)
            if abs(u) > .3:
                p.sweep([(x + u * w / 2, yy + e * .02, zz - 1.0), (x + u * w / 2, yy + e * (k - .45), zz - .20)], rect(-.065, .065, -.065, .065), "wood", tone(hout, .66), up=(1, 0, 0))
    # the sawn board along the front edge
    for e in (-1, 1):
        A, C = np.array([e * (w / 2 + uit), -s * uit]), np.array([0, h])
        L = float(np.linalg.norm(C - A))
        m = int(L / .30)
        dd = (C - A) / L
        nn = np.array([dd[1], -dd[0]]) * (1 if dd[1] * e < 0 else 1)
        nn = nn if nn[1] < 0 else -nn
        for k in range(m):
            c = A + dd * (L * (k + .5) / m)
            o = [c + dd * .15 + nn * .02, c - dd * .15 + nn * .02] + [c + dd * (-.15 * math.cos(t)) + nn * (.12 + .13 * math.sin(t)) for t in np.linspace(0, PI, 7)]
            o = np.array(o) + [x, H]
            if np.cross(o[1] - o[0], o[2] - o[1]) < 0:
                o = o[::-1]
            upright(p, o, (), y + kop + .055, .03, "paint", rand)
    # crossed boards on top
    for e in (-1, 1):
        t = Part()
        t.sweep(curve([(0, 0, 0), (e * .42, 0, .42 * s + .06), (e * .62, 0, .95 * s * .62 + .30)], 8), rect(-.03, .03, -.11, .11), "wood", tone(hout, .62), up=(0, 1, 0))
        p.put(t, [(x, y + kop + .07 + e * .032, H + h + .02)])
    dakvacht(p, x0, x1, y - d, y, H, h, rng, uit + .05, (kop + ka) / 2, dik, "y")


def balkonbak(p, x0, x1, y, z, h, hout, rng, uit=1.25, zij=True, bakken=True):
    """A balcony across the front with its boards, brackets, fir and snow on the rail."""
    planken(p, x0, x1, y, y + uit, z, rng, "y", .22, tone(hout, .95))
    p.box(x0 - .02, x1 + .02, y + uit - .10, y + uit + .03, z - .26, z - .04, "wood", tone(hout, .66), .02)
    for x in np.linspace(x0 + .25, x1 - .25, max(2, int(round((x1 - x0) / 2.2)) + 1)):
        p.sweep(curve([(x, y + .02, z - .85), (x, y + .30, z - .52), (x, y + uit - .12, z - .14)], 8), rect(-.07, .07, -.08, .08), "wood", tone(hout, .66), up=(1, 0, 0))
        p.box(x - .07, x + .07, y - .05, y + uit - .05, z - .22, z - .05, "wood", tone(hout, .66), .015)
    balustrade(p, x0, x1, y + uit - .04, z, .98, tone(hout, 1.12), (uit - .1, uit - .1) if zij else (0, 0), True, rng)
    p.box(x0 + .02, x1 - .02, y + uit - .13, y + uit + .02, z + .97, z + 1.07, "sneeuw", SNEEUW, .045)
    if bakken:
        n = max(1, int((x1 - x0) / 2.4))
        for k in range(n):
            a = x0 + (x1 - x0) * (k + .5) / n
            groenbak(p, a - .62, a + .62, z + .92, rng, y + uit + .01)


def hoekkoppen(p, w, d, z, h, hout, rng, y=0., x=0.):
    """The ends of the beams that cross at the corners."""
    for sx in (-1, 1):
        for yy, sy in ((y, 1), (y - d, -1)):
            n = int(h / .23)
            for k in range(n):
                zz = z + .03 + (h - .04) * k / n
                c = tone(hout, rng.uniform(.80, 1.04))
                X = x + sx * w / 2
                if k % 2:
                    p.box(*sorted((X - sx * .05, X + sx * .24)), *sorted((yy - sy * .16, yy + sy * .02)), zz, zz + .19, "wood", c, .015)
                else:
                    p.box(*sorted((X - sx * .16, X + sx * .02)), *sorted((yy - sy * .05, yy + sy * .24)), zz, zz + .19, "wood", c, .015)


def schouw(g, x, y, z0, z1, n=0, mat="blok", col="#a8a29a"):
    p = g.p
    p.box(x - .48, x + .48, y - .42, y + .42, z0, z1, mat, col, 0)
    p.box(x - .58, x + .58, y - .52, y + .52, z1 - .02, z1 + .10, "stone", "#8f877c", .02)
    for s in (-1, 1):
        p.box(x + s * .36 - .10, x + s * .36 + .10, y - .36, y + .36, z1 + .08, z1 + .40, "stone", "#8f877c", .015)
    p.box(x - .62, x + .62, y - .55, y + .55, z1 + .38, z1 + .46, "stone", "#7a736a", .015)
    p.lathe([(.62, 0), (.60, .10), (.32, .22), (0, .25)], "sneeuw", SNEEUW, 14, (x, y, z1 + .45), 80)
    g.plek["Rook%d" % n] = (x, y, z1 + .3)


# ------------------------------------------------------------------ the houses
def berg1():
    """The Moose: stone below with a round door, a balcony over the whole front, a smaller one in the gable."""
    w, d, h0, h1, h = 11.4, 12.0, 2.95, 2.75, 3.5
    g = Huis("Berg1", w + 2.4, d + 2, 1201)
    p, rng, hout = g.p, g.rng, HOUTEN[0]
    gw = .24
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [muurvak("stuc", "#f4ead8", [(1.2, 1.5, .95, 2.2), (3.9, 1.5, .95, 2.2)], ROOD, deur=(-2.6, 1.5, 1.75, GROEN, False, .75))], 0, 1)
    zij = [(-3.4, 1.2, .95, 2.15), (.2, 1.2, .95, 2.15), (3.6, 1.2, .95, 2.15)]
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
        g.wand(a, b, 0, h0, [muurvak("stuc", "#f4ead8", zij, ROOD)], 0, 1)
    g.wand((w / 2, -d), (-w / 2, -d), 0, h0, [muurvak("stuc", "#f4ead8", [(-3, 1.2, .95, 2.15), (3, 1.2, .95, 2.15)], ROOD, deur=(0, 1.1, 2.15, "#7a4a2a", False, 0))], 0, 1)
    W, D = w + gw, d + gw                                   # the wood sticks out over the stone
    hh = [(-4.1, 1.05, .75, 2.0), (4.1, 1.05, .75, 2.0), (1.55, 1.05, .75, 2.0)]
    g.wand((-W / 2, gw / 2), (W / 2, gw / 2), h0, h1, [muurvak("hout", hout, hh + [(-1.3, 1.5, .06, 2.1)], None, bak=0.)], 0, 1)
    for a, b in (((W / 2, gw / 2), (W / 2, gw / 2 - D)), ((-W / 2, gw / 2 - D), (-W / 2, gw / 2))):
        g.wand(a, b, h0, h1, [muurvak("hout", hout, [(-3.6, 1.1, .75, 2.0), (0, 1.1, .75, 2.0), (3.6, 1.1, .75, 2.0)], GROEN, bak=.5)], 0, 1)
    g.wand((W / 2, gw / 2 - D), (-W / 2, gw / 2 - D), h0, h1, [muurvak("hout", hout, [(-3, 1.1, .75, 2.0), (3, 1.1, .75, 2.0)], GROEN)], 0, 1)
    p.box(-W / 2 - .03, W / 2 + .03, -D + gw / 2 - .03, gw / 2 + .03, h0 - .16, h0 + .02, "wood", tone(hout, .62), .02)
    hoekkoppen(p, W, D, h0, h1, hout, rng, gw / 2)

    def top(q, W_, hh_):
        raam(q, -.75, .75, .45, 1.75, -.2, CREME, "roeden", 0, None, None, rng, kans=1.)
        hartluik(q, -.75, .75, .45, 1.75, ROOD, .055)
        for s in (-1, 1):
            hartje(q, s * 2.5, .62, .06, .16)
        return [gat(-.75, .75, .45, 1.75)]
    bergdak(g, W, D, h0 + h1, h, hout, "#e9dcc4", top, y=gw / 2)
    balkonbak(p, -W / 2 + .1, W / 2 - .1, gw / 2, h0, h1, hout, rng)
    keien(p, (-w / 2, .02), (-3.7, .02), .75, rng)
    keien(p, (-1.5, .02), (w / 2, .02), .75, rng)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (.9, -d)), ((-.9, -d), (-w / 2, -d))):
        keien(p, a, b, .75, rng)
    schouw(g, 2.2, -d * .55, h0 + h1 + 1.6, h0 + h1 + h + 1.0)
    # what stands at the door: wood under the balcony, skis, a sledge, boots, a bench with a fur, the head of a moose
    houtstapel(p, 2.35, 5.5, .62, .02, .62, rng) if False else houtstapel(p, -w / 2 + .15, -3.95, .66, .02, 1.35, rng, .48)
    ski(p, -1.35, .10, .02, "#2f7fd0"), ski(p, -.85, .10, .02, "#ffb52e")
    bank(p, 1.6, .62, .02, 0., "#8a4a2a", 1.5)
    vacht(p, 1.6, .60, .52, .42)
    laarzen(p, -3.35, .55, .02), laarzen(p, -1.95, .5, .02, "#2f7fd0")
    slee(p, 4.6, .75, .62, .3, R=rotx(1.22))
    lantaarnhuis(p, -3.72, .06, 1.75), lantaarnhuis(p, -1.48, .06, 1.75)
    g.lamp(-2.6, .9, 2.3, 260), g.lamp(1.5, 1.1, 2.4, 160)
    eland(p, 4.2, gw / 2 + .06, h0 + 2.38, .0, .60)
    bordjehang(p, w / 2 - .4, .1, 2.5, "eland")
    g.doos(-W / 2, W / 2, -D + gw / 2, gw / 2 - .05, h0 + h1 + 2.)
    g.doos(-W / 2 + .1, W / 2 - .1, 0, 1.35, h0 + .02, h0 - .2, True)
    g.doos(-w / 2 + .1, -3.9, 0, .68, 1.4), g.doos(.85, 2.35, .2, .95, .5, 0, True)
    sneeuwrand(p, [(w / 2 + .12, .3), (w / 2 + .12, -d - .1), (1.2, -d - .12)], rng), sneeuwrand(p, [(-1.2, -d - .12), (-w / 2 - .12, -d - .1), (-w / 2 - .12, .3)], rng)
    return g.klaar()


def eland(p, x, y, z, yaw=0., s=1.):
    """The head of a friendly wooden moose on a shield."""
    q = Part()
    ell_ = lambda at, r, col, m="wood": q.lathe([(0, -1), (.5, -.87), (.87, -.5), (1, 0), (.87, .5), (.5, .87), (0, 1)], m, col, 14, (0, 0, 0)) if False else q.ball(at, r, m, col, 14, 9)
    o = np.array([(.45 * math.sin(t) * (1 if abs(t) < 2.2 else .8), .50 * math.cos(t) - (.12 if abs(t) > 2.6 else 0)) for t in np.linspace(PI, -PI, 23)[:-1]])
    upright(q, o[::-1], (), .06, .06, "wood", "#c89a64")
    n = Part()
    n.ball((0, 0, 0), 1, "wood", "#7a5232", 16, 10)
    q.put(n, [(0, .24, .10)], 0, np.array([[.22, .26, .25]]))
    q.put(n, [(0, .52, -.10)], 0, np.array([[.18, .26, .17]]), tint={"wood": np.array([[1.2, 1.2, 1.2, 1.]])})
    for e in (-1, 1):
        q.ball((e * .11, .43, .18), .045, "gloss", "#ffffff", 9, 6), q.ball((e * .115, .465, .18), .024, "gloss", "#16181c", 8, 6)
        q.ball((e * .06, .765, -.06), .026, "paint", "#3a2417", 7, 5)
        q.put(n, [(e * .27, .22, .20)], e * -.3, np.array([[.11, .035, .06]]))
        q.pipe(curve([(e * .14, .20, .30), (e * .36, .16, .40), (e * .62, .16, .46), (e * .72, .18, .74)], 10), .045, "wood", "#d9b98a", 7)
        for u, zz in ((.42, .68), (.56, .74), (.30, .60)):
            q.pipe([(e * u, .16, .43), (e * (u + .03), .18, zz)], .032, "wood", "#d9b98a", 6)
    p.put(q, [(x, y, z)], yaw, s)


def bordjehang(p, x, y, z, wat, col="#c8302f"):
    """A round sign on an iron arm across the wall: a picture, no letters, he cannot read."""
    q = Part()
    q.pipe([(0, 0, .55), (0, 1.0, .55)], .022, "steel", IRON, 6)
    q.pipe(curve([(0, 0, .15), (0, .30, .45), (0, .62, .53)], 9), .016, "steel", IRON, 6)
    for yy in (.28, .82):
        q.cyl((0, yy, .55), (0, yy, .43), .008, "steel", IRON, 5)
    for s in (-1, 1):
        r = Part()
        c = lambda R, a=26: np.array([(R * math.cos(t), R * math.sin(t)) for t in np.linspace(0, 2 * PI, a + 1)[:-1]])
        upright(r, c(.44), (), .03, .03, "gloss", col)
        upright(r, c(.38), (), .036, .008, "paint", CREME)
        plaatje(r, wat)
        q.put(r, [(0, .55, 0)], s * PI / 2)
    p.put(q, [(x, y, z)])


def plaatje(r, wat, y=.045, s=1.):
    """Small pictures on a sign, in relief."""
    def rondje(x, z, R, col, yy=0.):
        upright(r, np.array([(x + R * math.cos(t), z + R * math.sin(t)) for t in np.linspace(0, 2 * PI, 19)[:-1]]) * s, (), y + yy, .01, "paint", col)

    def lat(a, b, d, col, yy=0.):
        a, b = np.array(a, float), np.array(b, float)
        n = np.array([-(b - a)[1], (b - a)[0]]) / np.linalg.norm(b - a) * d / 2
        o = np.array([a - n, b - n, b + n, a + n]) * s
        upright(r, o, (), y + yy, .01, "paint", col)
    if wat == "eland":
        rondje(0, -.04, .13, "#7a5232"), rondje(0, -.15, .10, "#9a6a42", .008)
        for e in (-1, 1):
            rondje(e * .05, .0, .02, "#16181c", .012), rondje(e * .035, -.17, .014, "#3a2417", .016)
            lat((e * .09, .06), (e * .22, .14), .03, "#c89a64"), lat((e * .22, .13), (e * .25, .25), .03, "#c89a64"), lat((e * .15, .10), (e * .16, .22), .03, "#c89a64")
    elif wat == "krakeling":
        for x, z in ((-.12, .05), (.12, .05)):
            t = np.linspace(0, 2 * PI, 15)
            for a, b in zip(t[:-1], t[1:]):
                lat((x + .10 * math.cos(a), z + .11 * math.sin(a)), (x + .10 * math.cos(b), z + .11 * math.sin(b)), .05, "#a8602a")
        lat((-.10, -.02), (.10, -.20), .05, "#a8602a", .006), lat((.10, -.02), (-.10, -.20), .05, "#a8602a", .003)
    elif wat == "schaats":
        lat((-.16, .20), (-.02, .20), .10, "#2f6fb0"), lat((-.09, .22), (-.09, -.04), .15, "#2f6fb0"), lat((-.16, -.04), (.14, -.04), .11, "#2f6fb0", .004)
        lat((-.22, -.17), (.24, -.17), .035, "#8a939a"), lat((-.10, -.08), (-.10, -.17), .03, "#8a939a"), lat((.10, -.08), (.10, -.17), .03, "#8a939a")
        for z in (.12, .05, -.02):
            lat((-.09, z), (-.01, z + .02), .018, "#ffffff", .01)
    elif wat == "beker":
        lat((0, -.20), (0, .08), .26, "#c8302f"), lat((-.13, .09), (.13, .09), .05, "#fff3e0", .005)
        for a, b in (((.13, .04), (.21, .02)), ((.21, .03), (.21, -.10)), ((.21, -.09), (.13, -.13))):
            lat(a, b, .035, "#c8302f")
        for x in (-.07, .03):
            lat((x, .15), (x + .03, .21), .025, "#9fb4c0"), lat((x + .03, .20), (x, .28), .025, "#9fb4c0")
    elif wat == "bed":
        lat((-.24, -.08), (.24, -.08), .10, "#c8302f"), lat((-.25, -.18), (-.25, .16), .04, "#7a4a2a"), lat((.25, -.18), (.25, .02), .04, "#7a4a2a"), lat((-.21, .01), (-.06, .01), .09, "#ffffff", .004)
        rondje(.10, .20, .075, "#ffc52e"), rondje(.135, .225, .065, CREME, .006)


def berg2():
    """The small one: logs, its long side to the square, a porch with a swing for two, a dormer."""
    w, d, H, h = 9.6, 8.2, 2.85, 3.1
    g = Huis("Berg2", w + 1.6, d + 2.6, 1202)
    p, rng, hout = g.p, g.rng, HOUTEN[1]
    blauw = "#3f78a8"
    y0 = -2.0                                               # the wall stands back behind the porch
    gt = [(1.0, 2.6, .85, 2.05), (3.9, 5.0, 0., 2.15), (6.6, 8.4, .85, 2.05)]
    balkenmuur(p, (-w / 2, y0), (w / 2, y0), .08, H, gt, rng, .145, hout)
    g.wand((-w / 2, y0 - .06), (w / 2, y0 - .06), 0, H, [muurvak("wood", tone(hout, .62), [((a + b) / 2 - w / 2, b - a, c, e) for a, b, c, e in (gt[0], gt[2])], None, deur=((gt[1][0] + gt[1][1]) / 2 - w / 2, 1.1, 2.15, blauw, False, 0))], 0, 1)
    for a, b, c, e in (gt[0], gt[2]):
        hartluik(p, a - w / 2, b - w / 2, c, e, blauw, y0 + .14)
        groenbak(p, a - w / 2, b - w / 2, c - .04, rng, y0 + .14)
    for a, b in (((w / 2, y0), (w / 2, y0 - d)), ((-w / 2, y0 - d), (-w / 2, y0))):
        z_ = [(1.6, 2.8, .85, 2.05), (5.2, 6.4, .85, 2.05)]
        balkenmuur(p, a, b, .08, H, z_, rng, .145, hout)
        t = np.array([np.sign(a[0]) * -.06, 0])
        g.wand(np.array(a) + t, np.array(b) + t, 0, H, [muurvak("wood", tone(hout, .62), [((k + l) / 2 - d / 2, l - k, m, n) for k, l, m, n in z_])], 0, 1)
    balkenmuur(p, (w / 2, y0 - d), (-w / 2, y0 - d), .08, H, [(3.9, 5.7, .85, 2.05)], rng, .145, hout)
    g.wand((w / 2, y0 - d + .06), (-w / 2, y0 - d + .06), 0, H, [muurvak("wood", tone(hout, .62), [(0, 1.8, .85, 2.05)])], 0, 1)
    # on a slope the back stands free: a foot of field stones down to the land, wide enough for the snow along the wall to lie on (out of sight on level ground)
    r = 1.15                                                # how far the foot stands out
    p.box(-w / 2 + .03, w / 2 - .03, y0 - d + .03, y0 - .03, -2.9, .06, "stone", "#8d867b", 0)
    for x0_, x1_, y0_, y1_ in ((-w / 2 - r + .06, w / 2 + r - .06, y0 - d - r + .06, y0 - d + .03), (w / 2 - .03, w / 2 + r - .06, y0 - d, -.06), (-w / 2 - r + .06, -w / 2 + .03, y0 - d, -.06)):
        p.box(x0_, x1_, y0_, y1_, -2.9, -.13, "stone", "#8d867b", 0)
        g.doos(x0_ - .03, x1_ + .03, y0_ - .03, y1_ + .03, -.12, -2.9, True)
    p.box(-w / 2 - .06, w / 2 + .06, y0 - .03, .0, -1.4, .04, "wood", tone(hout, .5), 0)
    voet, om = Part(), [(w / 2, 0.), (w / 2 + r, 0.), (w / 2 + r, y0 - d - r), (-w / 2 - r, y0 - d - r), (-w / 2 - r, 0.), (-w / 2, 0.)]
    for a, b in zip(om, om[1:]):
        keien(voet, a, b, 2.5, rng)
    p.put(voet, [(0, 0, -2.88)])                             # their uneven top stays below the snow of level ground
    # the roof: ridge along the front, deeper on the side of the porch
    ym, half = y0 - d / 2, d / 2
    kapdak(p, -w / 2, w / 2, y0 - d, y0, H, h, "x", "wood", "#6b4630", "wood", tone(hout, .86), .35, .85, CREME, None, rng, False, tone(hout, .7))
    s = h / half
    # porch roof: a flatter piece from the eaves to the posts
    zv = H - .30
    vlak(p, [(-w / 2 - .85, y0 + .30, H + .10), (w / 2 + .85, y0 + .30, H + .10), (w / 2 + .85, .35, zv), (-w / 2 - .85, .35, zv)], np.array([0, y0, -5.]), "wood", "#6b4630")
    p.box(-w / 2 - .85, w / 2 + .85, y0 + .2, .33, zv - .12, zv - .04, "wood", tone(hout, .7), .01) if False else None
    for x in np.linspace(-w / 2 - .7, w / 2 + .7, 12):
        p.sweep([(x, y0 + .1, H - .02), (x, .30, zv - .10)], rect(-.05, .05, -.07, .07), "wood", tone(hout, .66), up=(1, 0, 0))
    P = np.zeros((36, 9, 3))
    for i, x in enumerate(np.linspace(-w / 2 - .95, w / 2 + .95, 36)):
        for j, u in enumerate(np.linspace(0, 1, 9)):
            rand = min(1., (1 - u) / .22, min(i, 35 - i) / 1.5)
            P[i, j] = (x, y0 + .05 + u * (.48 - y0 + .05 * math.sin(x * 1.7)), H + .42 - u * (H + .42 - zv - .02) + .36 * math.sqrt(max(0, 1 - (1 - rand) ** 2)) * (1 + .15 * math.sin(x * 1.1)) - (.10 if rand == 0 else 0))
    p.sheet(P, "sneeuw", SNEEUW, None)
    dakvacht(p, -w / 2, w / 2, y0 - d, y0, H, h, rng, .40, .95, .42, "x", True)
    for a, b in ((-w / 2 - .9, w / 2 + .9),):
        pegels(p, (a, .50), (b, .50), zv + .02, rng)
    for x in (-w / 2 - .1, -1.55, 1.55, w / 2 + .1):
        p.cyl((x, -.12, 0), (x, -.12, zv - .12), .13, "wood", hout, 10)
        for e in (-1, 1):
            p.sweep([(x, -.12, zv - .85), (x + e * .55, -.12, zv - .20)], rect(-.05, .05, -.05, .05), "wood", tone(hout, .8), up=(0, 1, 0))
    p.box(-w / 2 - .6, w / 2 + .6, -.24, .0, zv - .24, zv - .08, "wood", tone(hout, .7), .02)
    planken(p, -w / 2 - .1, w / 2 + .1, y0, .05, .14, rng, "x", .24, tone(hout, .9))
    for a, b in ((-w / 2 - .1, -1.55), (1.55, w / 2 + .1)):
        balustrade(p, a, b, -.06, .14, .85, tone(hout, 1.1), rng=rng)
        p.box(a, b, -.16, .0, .98, 1.08, "sneeuw", SNEEUW, .04)
    p.box(-1.3, 1.3, .0, .42, 0, .07, "wood", tone(hout, .8), .02)
    # where the land falls away before the house these steps come out of the snow: on level ground they lie under it
    for k, z_ in enumerate((-.17, -.41, -.65)):
        a, b = .02 if k == 0 else .40 + .38 * (k - 1), .42 + .38 * (k + 1)
        p.box(-1.3 - .05 * k, 1.3 + .05 * k, a, b, -2.4, z_, "stone", tone("#8d867b", 1.04 - .05 * k), .03)
        g.doos(-1.3 - .05 * k, 1.3 + .05 * k, a, b, z_, -2.9, True)
        for e in (-1, 1):
            p.box(*sorted((e * (.98 + .05 * k), e * (1.33 + .05 * k))), b - .36, b + .01, z_ - .02, z_ + .07, "sneeuw", SNEEUW, .05)
    p.box(-1.28, 1.28, .02, .40, -2.4, .03, "stone", "#8d867b", 0)
    g.doos(-1.3, 1.3, .0, .42, .07, -2.9, True)
    groenslinger(p, (-w / 2 - .1, .02, zv - .28), (-1.55, .02, zv - .28), .28, rng), groenslinger(p, (-1.55, .02, zv - .28), (1.55, .02, zv - .28), .30, rng), groenslinger(p, (1.55, .02, zv - .28), (w / 2 + .1, .02, zv - .28), .28, rng)
    g.plek["Schommel"] = (3.1, -.95, zv + .02)              # the swinging bench hangs here
    houtstapel(p, -w / 2 + .1, -2.3, y0 + .72, .14, .55, rng, .45)
    dakkapel(p, 0, y0 - .85, H + s * .85 - .25, 1.7, 1.55, 2.0, rng, "zadel", "wood", "#6b4630", hexa(hout, 1.05), 0., CREME)
    q = Part()
    dakvacht(q, -.85, .85, -2.0, 0, 1.55, .72, rng, .22, .16, .22, "y", False)
    p.put(q, [(0, y0 - .85, H + s * .85 - .25)])
    schouw(g, -2.7, ym - .6, H + 1.6, H + h + 1.0)
    ski(p, 2.0, y0 + .18, .14, "#e8462f"), laarzen(p, .75, y0 + .5, .14, "#ffb52e"), laarzen(p, -.95, y0 + .5, .14)
    lantaarnhuis(p, 1.05, y0 + .15, 1.7)
    g.lamp(0, -.9, 2.2, 260)
    g.doos(-w / 2, w / 2, y0 - d, y0, H + 1.6), g.doos(-w / 2 - .1, w / 2 + .1, y0, .05, .14, 0, True)
    for x0_, x1_ in ((-w / 2 - .1, -1.55), (1.55, w / 2 + .1)):
        g.doos(x0_, x1_, -.16, .02, 1.05)
    g.doos(-w / 2 + .1, -2.3, y0, y0 + .74, .75)
    sneeuwrand(p, [(w / 2 + .2, 0.), (w / 2 + .2, y0 - d - .2), (-w / 2 - .2, y0 - d - .2), (-w / 2 - .2, 0.)], rng)
    return g.klaar()


def schildering(p, x, z, b, h, rng, col="#2f6fb0"):
    """Painted curls and flowers round a window, as on the houses in the Alps."""
    for s in (-1, 1):
        l = [(x + s * (b / 2 + .10), .012, z - .10), (x + s * (b / 2 + .26), .012, z + h * .25), (x + s * (b / 2 + .12), .012, z + h * .55), (x + s * (b / 2 + .30), .012, z + h * .85), (x + s * b * .30, .012, z + h + .30), (x, .012, z + h + .46)]
        p.sweep(curve(l, 26), rect(-.004, .006, -.025, .025), "paint", col, up=(0, 1, 0))
        for u, c in ((.22, "#d8332a"), (.48, "#ffc52e"), (.74, "#d8332a")):
            q = np.array(curve(l, 26))[int(u * 25)]
            for t in range(5):
                a = t * 2 * PI / 5
                upright(p, np.array([(q[0] + .055 * math.cos(a) + .038 * math.cos(v), q[2] + .055 * math.sin(a) + .038 * math.sin(v)) for v in np.linspace(0, 2 * PI, 8)[:-1]]), (), .020, .012, "paint", c)
            upright(p, np.array([(q[0] + .03 * math.cos(v), q[2] + .03 * math.sin(v)) for v in np.linspace(0, 2 * PI, 8)[:-1]]), (), .026, .012, "paint", "#fff3e0")


def berg3():
    """The tall painted one: two storeys of soft yellow plaster with painted curls, wood on top."""
    w, d, h0, h1, h2, h = 8.8, 10.4, 2.95, 2.8, 2.6, 3.0
    g = Huis("Berg3", w + 2.4, d + 2, 1203)
    p, rng, hout, muur = g.p, g.rng, HOUTEN[3], "#f0d79c"

    def verf(n):
        def f(q, W, H, r):
            for x in n:
                schildering(q, x, .85, 1.15, 1.3, r)
        return f
    g.wand((-w / 2, 0), (w / 2, 0), 0, h0, [muurvak("stuc", muur, [(-2.5, 1.3, .9, 2.15)], GROEN, deur=(1.5, 1.6, 1.8, "#a8302a", True, .8))], 0, 1)
    g.wand((-w / 2, 0), (w / 2, 0), h0, h1, [muurvak("stuc", muur, [(-2.7, 1.15, .85, 2.15), (0, 1.15, .85, 2.15), (2.7, 1.15, .85, 2.15)], None, bak=1., extra=verf((-2.7, 0, 2.7)))], 0, 1)
    for z, hh, v in ((0, h0, [(-3.2, 1.1, .9, 2.1), (0, 1.1, .9, 2.1), (3.2, 1.1, .9, 2.1)]), (h0, h1, [(-3.2, 1.1, .85, 2.15), (0, 1.1, .85, 2.15), (3.2, 1.1, .85, 2.15)])):
        for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0))):
            g.wand(a, b, z, hh, [muurvak("stuc", muur, v, GROEN)], 0, 1)
        g.wand((w / 2, -d), (-w / 2, -d), z, hh, [muurvak("stuc", muur, [(-2.2, 1.1, .9, 2.1), (2.2, 1.1, .9, 2.1)], GROEN)], 0, 1)
    gw = .3
    W, D, z2 = w + gw, d + gw, h0 + h1
    g.wand((-W / 2, gw / 2), (W / 2, gw / 2), z2, h2, [muurvak("hout", hout, [(-2.9, 1.05, .7, 1.95), (0, 1.5, .06, 2.05), (2.9, 1.05, .7, 1.95)], None)], 0, 1)
    for a, b in (((W / 2, gw / 2), (W / 2, gw / 2 - D)), ((-W / 2, gw / 2 - D), (-W / 2, gw / 2))):
        g.wand(a, b, z2, h2, [muurvak("hout", hout, [(-2.6, 1.05, .7, 1.95), (2.6, 1.05, .7, 1.95)], ROOD)], 0, 1)
    g.wand((W / 2, gw / 2 - D), (-W / 2, gw / 2 - D), z2, h2, [muurvak("hout", hout, [(0, 1.05, .7, 1.95)], ROOD)], 0, 1)
    p.box(-W / 2 - .03, W / 2 + .03, -D + gw / 2 - .03, gw / 2 + .03, z2 - .16, z2 + .02, "wood", tone(hout, .62), .02)
    hoekkoppen(p, W, D, z2, h2, hout, rng, gw / 2)

    def top(q, W_, h_):
        raam(q, -.55, .55, .35, 1.4, -.2, CREME, "kruis", 0, None, None, rng, kans=1.)
        return [gat(-.55, .55, .35, 1.4)]
    bergdak(g, W, D, z2 + h2, h, hout, "#d9c49a", top, y=gw / 2)
    balkonbak(p, -W / 2 + .1, W / 2 - .1, gw / 2, z2, h2, hout, rng, 1.2)
    # a painted sun over the door, and a band with waves
    zon = Part()
    upright(zon, np.array([(.36 * math.cos(t), .36 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]), (), .03, .02, "paint", "#ffc52e")
    for k in range(14):
        t = k * 2 * PI / 14
        upright(zon, np.array([(.40 * math.cos(t - .12), .40 * math.sin(t - .12)), (.62 * math.cos(t), .62 * math.sin(t)), (.40 * math.cos(t + .12), .40 * math.sin(t + .12))]), (), .02, .012, "paint", "#e88a2e")
    for e in (-1, 1):
        upright(zon, np.array([(e * .12 + .035 * math.cos(t), .08 + .05 * math.sin(t)) for t in np.linspace(0, 2 * PI, 10)[:-1]]), (), .036, .012, "paint", "#5a2f1a")
        upright(zon, np.array([(e * .21 + .06 * math.cos(t), -.06 + .05 * math.sin(t)) for t in np.linspace(0, 2 * PI, 10)[:-1]]), (), .036, .012, "paint", "#ff9a7a")
    lijn(zon, [(.15 * math.cos(t), -.02 + .15 * math.sin(t)) for t in np.linspace(PI + .4, 2 * PI - .4, 8)], .03, .012, .038, "paint", "#5a2f1a")
    p.put(zon, [(-2.5, .0, 2.55 + .25)], 0, .55) if False else p.put(zon, [(1.5, .02, h0 - .02)], 0, .0001) if False else None
    keien(p, (-w / 2, .02), (.55, .02), .7, rng), keien(p, (2.5, .02), (w / 2, .02), .7, rng)
    for a, b in (((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (-w / 2, -d))):
        keien(p, a, b, .7, rng)
    schouw(g, -1.9, -d * .45, z2 + h2 + 1.2, z2 + h2 + h + .9)
    p.box(.35, 2.65, .02, .85, 0, .12, "stone", "#b8ada0", .025)
    g.doos(.35, 2.65, 0, .85, .12, 0, True)
    kerstboompje(p, .2, .55, 0, 1.25, rng), kerstboompje(p, 2.95, .55, 0, 1.25, rng)
    ski(p, -3.9, .12, .02, "#3f9a5a"), slee(p, -1.0, .55, .02, .5, "#2f6fb0")
    lantaarnhuis(p, .42, .06, 1.8), lantaarnhuis(p, 2.6, .06, 1.8)
    g.lamp(1.5, 1.0, 2.4, 260)
    g.doos(-W / 2, W / 2, -D + gw / 2, 0, z2 + h2 + 1.5), g.doos(-W / 2 + .1, W / 2 - .1, 0, 1.3, z2 + .02, z2 - .2, True)
    sneeuwrand(p, [(w / 2 + .12, .3), (w / 2 + .12, -d - .12), (-w / 2 - .12, -d - .12), (-w / 2 - .12, .3)], rng)
    return g.klaar()


def kerstboompje(p, x, y, z, h, rng, lampjes=True, pot=True):
    """A small fir in a tub, with lights and a cap of snow."""
    if pot:
        p.lathe([(.17, 0), (.23, .30), (.25, .30), (.25, .34), (.20, .34), (.20, .28)], "wood", "#8a4a2a", 12, (x, y, z))
        p.lathe([(0, .29), (.20, .29)][::-1], "sneeuw", SNEEUW, 10, (x, y, z))
    z0 = z + (.28 if pot else 0)
    p.cyl((x, y, z0), (x, y, z0 + h * .9), .03, "bark", "#6f5138", 7)
    for k in range(5):
        u = k / 5
        r, zz = h * .34 * (1 - u * .86), z0 + h * (.16 + u * .78)
        n = 11 - k
        for i in range(n):
            t = 2 * PI * i / n + k * .5
            q = np.array([math.cos(t), math.sin(t)])
            groen(p, (x + q[0] * r * .45 - .05, y + q[1] * r * .45 - .05, zz - .08), (x + q[0] * r * .9 + .05, y + q[1] * r * .9 + .05, zz + .05), 5, rng, h * .13, ("#1f5a34", "#2c7040", "#3b8450"))
        if lampjes:
            for i in range(5 - k // 2):
                t = 2 * PI * i / (5 - k // 2) + k * .9
                p.ball((x + r * math.cos(t), y + r * math.sin(t), zz - .02), .026, "lamp", rgb(("#ffd98a", "#ff8a6a", "#9fd0ff")[(i + k) % 3]), 6, 4)
        p.lathe([(r * .62, .0), (r * .40, .07), (0, .13)], "sneeuw", SNEEUW, 9, (x, y, zz + .02), 80)
    p.ball((x, y, z0 + h * 1.02), .05, "lamp", rgb("#ffd34a"), 8, 6)


GEBOUWEN = (berg1, berg2, berg3)
