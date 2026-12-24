"""Houses in a row: canal houses, town houses in three widths and a corner house. 8.6 m deep like the houses of the town kit."""
from bouw import *

D = 8.6


def zijkant(g, w, d, h, mat, col, ramen=True, z=0.0):
    """Plain sides and a back with windows, as high as h."""
    p = g.p
    for s in (-1, 1):
        a, b = ((w / 2, -.34), (w / 2, -d)) if s > 0 else ((-w / 2, -d), (-w / 2, -.34))
        g.wand(a, b, z, h, [blind(mat, col)])
    n = max(1, int(h / 3.3))
    for k in range(n):
        g.wand((w / 2, -d), (-w / 2, -d), z + k * h / n, h / n, [raamvak(mat, col, 1.1, .9, 2.4, lintel=None, kans=.3)] * max(2, int(w / 2.6)))


def topgevel(p, w, mat, col, lijn_, ramen=(), rand=STONE, dik=.34):
    """The gable on top: an outline (x, z) from the left foot over the top to the right foot."""
    o = np.array(lijn_, float)
    upright(p, o, [gat(*r) if len(r) < 5 else gat(*r[:5]) for r in ramen], 0, dik, mat, col)
    if rand:
        lijn(p, o, .24, .44, .08, "stone", rand)


def zadel(p, w, d, z0, z1, mat="dakpan", col=WHITE, y0=-.30, over=.12):
    """A saddle roof with its ridge from the street to the back."""
    m = np.array([0, -d / 2, z0 - 1])
    b = w / 2 + over
    for s in (-1, 1):
        vlak(p, [(s * b, y0, z0 - .05), (0, y0, z1), (0, -d - .1, z1), (s * b, -d - .1, z0 - .05)], m, mat, col)
        p.box(s * b, s * (b - .1), y0, -d - .1, z0 - .2, z0 - .02, "paint", WHITE, 0)
        p.box(s * (w / 2 + .03), s * (w / 2 - .25), -.34, -d - .02, z0 - .40, z0 - .07, "paint", WHITE, 0)     # from the side wall up to the tiles: there one looked right through the house
    p.cyl((0, y0, z1), (0, -d - .1, z1), .12, mat, col, 8)
    upright(p, np.array([(-w / 2, z0 - .3), (w / 2, z0 - .3), (w / 2, z0), (0, z1 - .08), (-w / 2, z0)]), (), -d + .2, .2, "baksteen", BRICKS["rood"])


def krul(pts, n=22):
    return [(a, b) for a, b, _ in curve([(x, z, 0) for x, z in pts], n)]


def bordes(p, x, w, n, col, hekcol=IRON):
    """The high steps of a canal house, with an iron rail, and a cellar window beside them."""
    treden(p, x - w / 2, x + w / 2, n, .16, .27, .30, "#c4bcae", False)
    top = n * .16
    p.box(x - w / 2, x + w / 2, -.35, .32, 0, top, "stone", "#c4bcae", .02)
    for s in (-1, 1):
        u = x + s * (w / 2 - .06)
        a, b = (u, .30 + .27 * n, .16), (u, .30, top)
        for q in (a, b, (u, .02, top)):
            p.cyl(q, (q[0], q[1], q[2] + .95), .025, "paint", hekcol, 7)
            p.ball((q[0], q[1], q[2] + 1.0), .05, "gloss", GOLD, 8, 6)
        p.pipe([(a[0], a[1], a[2] + .92), (b[0], b[1], b[2] + .92), (u, .02, top + .92)], .024, "paint", hekcol, 7)
        for t in np.linspace(.15, .85, 5):
            q = np.add(a, np.multiply(np.subtract(b, a), t))
            p.cyl(q, q + [0, 0, .90], .012, "paint", hekcol, 5)
    return top


def lantaarn_(p, x, z):
    p.pipe(curve([(x, 0, z), (x, .22, z + .22), (x, .40, z + .10)], 8), .02, "paint", IRON, 6)
    p.lathe([(0, -.36), (.09, -.36), (.14, -.06), (.05, .04), (0, .1)], "glow", rgb("#ffdf9f"), 8, (x, .40, z + .04), hard=20)
    p.lathe([(.05, .04), (.17, -.05), (.17, -.03), (.02, .14)], "paint", IRON, 8, (x, .40, z + .04), hard=20)


def gracht(naam, w, etages, mat, col, vorm, seed, deurkol, frame=WHITE, luiken=None, ramen=2, hoogte=3.35, begane=3.7, trim=STONE, dak="dakpan"):
    """A canal house: cellar, high steps, tall windows that get lower towards the top, a gable with a hoisting beam."""
    g = Gebouw(naam, w, D, seed)
    p, rng = g.p, g.rng
    bx = -w / 2 + 1.25
    # ground floor
    dorpel = 5 * .16
    H0 = begane + dorpel
    slab(p, w, H0, mat, col, [gat(bx - .62, bx + .62, dorpel, dorpel + 2.85)] + [gat(a, b, dorpel + .55, dorpel + 2.95) for a, b in vensters(w, bx + .95, ramen)] + [gat(a + .1, b - .1, .12, .62) for a, b in vensters(w, bx + 1.1, ramen)])
    voordeur(p, bx, 1.24, dorpel, dorpel + 2.85, deurkol, dubbel=False)
    p.box(bx - .85, bx + .85, -.1, .16, dorpel + 2.9, dorpel + 3.05, "stone", trim, .02)
    for a, b in vensters(w, bx + .95, ramen):
        raam(p, a, b, dorpel + .55, dorpel + 2.95, frame=frame, soort="roeden", sill=trim, lintel=trim, rng=rng)
    for a, b in vensters(w, bx + 1.1, ramen):
        p.box(a, b, -.3, -.2, .1, .66, "darkglass", rgb("#1f2a33"), 0)
        for x in np.linspace(a + .2, b - .2, 5):
            p.cyl((x, -.08, .1), (x, -.08, .66), .015, "paint", IRON, 5)
    bordes(p, bx, 1.5, 5, trim)
    lantaarn_(p, bx + .95, dorpel + 2.35)
    p.box(-w / 2, w / 2, -.1, .05, 0, .10, "stone", "#a9a39a", .02)
    strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.10, 0), (.12, .12), (0, .18)], "stone", trim, False, z=H0 - .1)
    # storeys, each a little lower
    z = H0
    for k in range(etages):
        h = hoogte - .28 * k
        g.wand((-w / 2, 0), (w / 2, 0), z, h, [raamvak(mat, col, 1.15, .62, h - .55, soort="roeden" if k == 0 else "schuif", lintel=trim, sill=trim, luiken=luiken if k < 2 else None, bloem=.55, frame=frame)] * (ramen + (1 if w > 6.2 else 0)))
        z += h
    lijstje = lambda zz: strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.09, 0), (.11, .10), (0, .15)], "stone", trim, False, z=zz)
    lijstje(z - .06)
    zijkant(g, w, D, z, mat, col)
    b = w / 2
    # the gable
    zr = z + b * 1.15
    r = [(-.52, .52, z + .75, z + 2.05, .28)]
    if vorm == "trap":
        n = 5
        s = [(b, z)]
        for k in range(n):
            x0, x1 = b - (b - .55) * k / n, b - (b - .55) * (k + 1) / n
            zz = z + .75 + (zr + .3 - z) * k / n
            s += [(x0, zz), (x1, zz)]
        s += [(.55, zr + .75)]
        o = [(-x, h) for x, h in s] + [(x, h) for x, h in s[::-1]]
        topgevel(p, w, mat, col, o, r, None)
        for (x, h), (x1, h1) in zip(s[1::2], s[2::2]):
            for q in (-1, 1):
                p.box(q * (x + .05), q * (x1 - .05), -.38, .08, h - .02, h + .13, "stone", trim, .015)
        p.box(-.62, .62, -.38, .08, zr + .73, zr + .88, "stone", trim, .02)
        p.lathe([(0, 0), (.16, 0), (.10, .1), (.2, .32), (.1, .5), (0, .58)], "stone", trim, 14, (0, -.15, zr + .86))
        zz = z + 2.75
    elif vorm == "hals":
        t = 1.35
        o = [(-b, z), (-b, z + .5), (-t, z + .5), (-t, z + 3.3), (t, z + 3.3), (t, z + .5), (b, z + .5), (b, z)]
        topgevel(p, w, mat, col, o, r, None)
        for s in (-1, 1):
            c = krul([(b - .1, .5), (b - .25, 1.0), (t + .9, 1.25), (t + .45, 1.9), (t + .28, 2.6), (t, 2.9)])
            upright(p, np.array([(s * x, z + h) for x, h in c] + [(s * t, z + .5)]), (), .07, .3, "stone", trim)
            ell(p, (s * (b - .55), .10, z + .85), (.30, .10, .30), trim, "stone", 16, 8)
            p.box(s * b, s * t, -.36, .09, z + .48, z + .62, "stone", trim, .015)
        p.box(-t - .2, t + .2, -.38, .22, z + 3.3, z + 3.48, "stone", trim, .03)
        upright(p, np.array([(-t - .15, z + 3.48), (t + .15, z + 3.48), (0, z + 4.4)]), (), .12, .45, "stone", trim)
        ell(p, (0, .13, z + 3.84), (.24, .06, .24), "#3f86c8", "gloss", 16, 8)
        zz = z + 2.75
    elif vorm == "klok":
        r_ = krul([(b, .0), (b - .05, .5), (b * .80, .95), (b * .58, 1.45), (b * .46, 2.2), (b * .43, 2.9)]) + [(b * .42 * math.cos(a), 3.0 + .95 * math.sin(a)) for a in np.linspace(0, PI / 2, 9)]
        o = [(-x, z + h) for x, h in r_] + [(x, z + h) for x, h in r_[::-1][1:]]
        topgevel(p, w, mat, col, o, r, trim)
        p.lathe([(0, 0), (.16, 0), (.1, .1), (.2, .34), (.1, .52), (0, .6)], "stone", trim, 14, (0, -.15, z + 3.95))
        for s in (-1, 1):
            ell(p, (s * (b - .4), .06, z + .32), (.30, .12, .30), trim, "stone", 16, 8)
        zz = z + 2.75
        zr = z + 3.3
    else:                                                  # a straight cornice with dormers behind it
        kroon(p, [(-b, 0), (b, 0)], z, .85, .5, trim, True, False)
        zr = z + 3.0
        q = blokvorm(w, D)
        strook(p, q, [(.0, .85), (-1.5, 3.2)], dak, WHITE, z=z)
        plaat(p, dij(q, -1.5), z + 3.0, z + 3.25, "stone", trim)
        p.plate(q, (), z + .85, .89, mat, col)                 # from the walls up to where the roof begins: there one looked in under the tiles
        for x in ((-w * .24, w * .24) if w > 6 else (0,)):
            dakkapel(p, x, .02, z + .95, 1.35, 1.55, 1.6, rng, "zadel", dak)
        zz = None
    if vorm != "lijst":
        raam(p, -.52, .52, z + .75, z + 2.05, hoog=.28, frame=frame, soort="stolp", sill=trim, lintel=trim, rng=rng)
        zadel(p, w, D, z + .35, min(zr, z + 3.6), dak)
        hijsbalk(p, zz)
    schoorsteen(p, b * .45, -D * .62, z + .6, zr + .9, "baksteen", BRICKS["donker"])
    g.doos(-w / 2, w / 2, -D, 0, zr)
    g.doos(bx - .75, bx + .75, 0, .32, dorpel, 0, True)
    for k in range(4):
        g.doos(bx - .75, bx + .75, .32 + .27 * k - .02, .30 + .27 * (k + 2), dorpel - .16 * (k + 1), 0, True)
    g.lamp(bx + .95, .5, dorpel + 2.2, 170.)
    return g.klaar()


def vensters(w, x0, n):
    """n equal openings between x0 and the right edge."""
    x1 = w / 2 - .45
    s = (x1 - x0) / n
    b = min(1.25, s - .35)
    return [(x0 + s * (k + .5) - b / 2, x0 + s * (k + .5) + b / 2) for k in range(n)]


def herenhuis(naam, w, seed, mat, col, deurkol, trim=STONE, dak="leisteen", erkers=True):
    """A broad town house: door in the middle under a little balcony on columns, bay windows, a slate roof with dormers."""
    g = Gebouw(naam, w, D, seed)
    p, rng = g.p, g.rng
    H = 4.3
    zij = raamvak("blok", trim, 1.25, 1.05, 3.35, soort="schuif", lintel=None, sill=trim, bloem=.4)
    mid = 2.7
    g.wand((-w / 2, 0), (w / 2, 0), 0, H, [zij, zij, (None, mid), zij, zij] if w > 10 else [zij, (None, mid), zij])
    dorpel = .48
    q = Part()
    slab(q, mid, H, "blok", trim, [gat(-.85, .85, dorpel, dorpel + 2.35, .85)])
    voordeur(q, 0, 1.7, dorpel, dorpel + 2.35, deurkol, hoog=.85, trim=WHITE)
    treden(q, -1.2, 1.2, 3, .16, .30, .0, "#c9c2b4", True)
    p.merge(bak(q))
    for x in (-1.32, 1.32):
        zuil(p, x, .78, .0, H - .35, .16, trim)
    p.box(-1.75, 1.75, -.1, 1.15, H - .35, H - .02, "stone", trim, .03)
    p.box(-1.65, 1.65, 0, 1.05, H - .36, H - .34, "paint", WHITE, 0)
    ell(p, (0, .5, H - .40), (.16, .16, .10), rgb("#ffe7bd"), "glow", 14, 8)
    hek(p, -1.62, 1.62, 1.02, H, .85, IRON, sides=1.0)
    bloembak(p, -1.4, 1.4, 1.05, 1.24, H + .5, .20, rng, "#3a5a40", COLS[seed % 4], 1.)
    strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.12, 0), (.16, .14), (0, .22)], "stone", trim, False, z=H - .22)
    vlak_ = raamvak(mat, col, 1.2, .55, 2.7, soort="schuif", lintel=trim, sill=trim, bloem=.4, luiken=None)
    er = erker(mat, col)
    deur_ = raamvak(mat, col, 1.7, .02, 2.75, soort="stolp", lintel=trim, sill=None)
    for k in range(2):
        rij = [er if erkers else vlak_, (deur_, mid) if k == 0 else (vlak_, mid), er if erkers else vlak_]
        if w > 10:
            rij = [er, vlak_, rij[1], vlak_, er] if erkers else [vlak_, vlak_, rij[1], vlak_, vlak_]
        g.wand((-w / 2, 0), (w / 2, 0), H + 3.35 * k, 3.35, rij)
    z = H + 6.7
    for s in (-1, 1):
        for zz in np.arange(H + .1, z - .3, .56):          # quoins
            b = .46 if int(round((zz - H) / .56)) % 2 else .30
            x0, x1 = sorted((s * w / 2, s * (w / 2 - b)))
            p.box(x0, x1, -.1, .05, zz, zz + .5, "stone", trim, .02)
    zijkant(g, w, D, z, mat, col)
    o = blokvorm(w, D)
    kroon(p, o, z, .9, .55, trim)
    strook(p, o, [(-.05, .9), (-.35, 1.6), (-.75, 2.6), (-1.05, 3.6)], dak, WHITE, z=z)
    strook(p, dij(o, -1.05), [(-.1, -.1), (.10, -.05), (.12, .12), (-.2, .16)], "stone", trim, z=z + 3.6)
    plaat(p, dij(o, -1.1), z + 3.4, z + 3.68, "concrete", "#8c969c")
    xs = (-w * .33, 0, w * .33) if w > 9 else (-w * .24, w * .24)
    for i, x in enumerate(xs):
        dakkapel(p, x, .0, z + 1.0, 1.5, 1.75, 1.2, rng, "rond" if len(xs) == 3 and i == 1 else "zadel", "leisteen")
    for s in (-1, 1):
        schoorsteen(p, s * (w / 2 - .5), -D * .5, z + .5, z + 4.6, mat, col)
    hek(p, -w / 2 + 1.3, w / 2 - 1.3, -1.25, z + 3.7, .45, IRON, .18)
    g.doos(-w / 2, w / 2, -D, 0, z + 3.7)
    for x in (-1.32, 1.32):
        g.doos(x - .2, x + .2, .58, .98, H)
    for k in range(3):
        g.doos(-1.2, 1.2, -.1, .3 * (3 - k), .16 * (k + 1), 0, True)
    g.lamp(0, .6, H - .7, 260.)
    return g.klaar()


def hoekhuis(naam, seed, mat, col, winkel, trim=STONE):
    """A corner house of 11 m square whose right front corner goes round, with a turret on it: fronts at y 0 and at x +w/2."""
    w, d = 11., 11.
    g = Gebouw(naam, w, d, seed)
    p, rng = g.p, g.rng
    R = 3.0
    o = rond(blokvorm(w, d), R, corners=(1,), n=6)
    H, S, n = 4.6, 3.3, 3
    kort = lambda L: L < 1.2
    winkelpui = pui(*winkel)
    from winkels import awning

    def beneden(i, L):
        if kort(L):
            return [(rondpui, None)]
        if i == 0 or i == 7:
            return [winkelpui]
        return [raamvak(mat, col, 1.1, 1.0, 3.2)] * max(1, int(L / 2.8))

    def rondpui(q, b, h, rng_):
        q.box(-b / 2, b / 2, -.3, .02, 0, .62, "paint", winkel[2], 0)
        q.quad((0, -.12, 2.0), RIGHT, UP, b, 2.75, "ruit%02d" % winkel[0], (.3, 0, .55, 1))
        q.box(-b / 2 - .04, -b / 2 + .04, -.16, .04, .62, 3.45, "paint", winkel[4], .01)
        q.box(-b / 2, b / 2, -.3, .12, 3.42, h - .22, "paint", winkel[3], 0)
        q.box(-b / 2, b / 2, -.16, .05, .62, .70, "paint", winkel[4], 0)
        q.box(-b / 2, b / 2, -.16, .02, 2.75, 2.82, "paint", winkel[4], 0)
    g.ring(o, 0, H, beneden)
    strook(p, o, [(.1, 0), (.3, .02), (.3, .16), (.16, .18), (.16, .24), (-.1, .24)], "paint", winkel[4], z=H - .24)
    dv = raamvak(mat, col, 1.15, .7, 2.6, lintel=trim, sill=trim, bloem=.5, soort="schuif")
    bl = balkon(mat, col, 1.0, "hek", 1.5)
    rd = raamvak(mat, col, .62, .7, 2.6, lintel=None, sill=trim, soort="strak", kans=.2)
    for k in range(n):
        g.ring(o, H + S * k, S, lambda i, L: [rd] if kort(L) else [dv, bl, dv] if i in (0, 7) else [dv] * max(1, int(L / 2.8)))
        strook(p, o, [(0, 0), (.08, 0), (.10, .12), (0, .16)], "stone", trim, z=H + S * k)
    z = H + S * n
    kroon(p, o, z, .8, .5, trim)
    dak = dij(o, -.1)
    strook(p, dak, [(0, .8), (-1.5, 3.3)], "dakpan", WHITE, z=z)
    plaat(p, dij(dak, -1.5), z + 3.1, z + 3.35, "stone", trim)
    p.plate(o, (), z + .6, .2, "stone", trim)
    for x in (-3.4, -.4):
        dakkapel(p, x, .0, z + .9, 1.4, 1.6, 1.6, rng, "zadel")
    for y in (-10.2 + 1.6, -5.8):
        dakkapel(p, w / 2, y, z + .9, 1.4, 1.6, 1.6, rng, "zadel", yaw=-PI / 2)
    # the turret on the bend
    c = (w / 2 - R, -R)
    r = R + .10
    p.lathe([(r - 1.0, -.9), (r, 0), (r, 3.6)], mat if mat == "stuc" else "stuc", col if mat == "stuc" else CREAM, 36, (*c, z))
    for k in range(9):
        a = PI / 2 + .3 - k * (PI + .6) / 8 - PI / 4 + PI / 4
        q = Part()
        raam(q, -.42, .42, .7, 2.6, -.10, hoog=.42, soort="stolp", sill=trim, lintel=trim, rng=rng)
        q.box(-.42, .42, -.2, -.02, .7, 3.0, "paint", "#2a3138", 0)
        zet(p, q, [(c[0] + r * math.cos(a) * 1.0, c[1] + r * math.sin(a) * 1.0, z)], a - PI / 2, 0., rng)
    p.lathe([(r - .1, 3.55), (r + .16, 3.6), (r + .30, 3.75), (r + .34, 3.95), (r - .1, 4.0)], "stone", trim, 36, (*c, z))
    prof = [(r + .40, 3.95), (r + .1, 4.4), (r * .62, 6.0), (r * .30, 8.0), (.10, 10.2), (0, 10.3)]
    p.lathe(prof, "leisteen", WHITE, 36, (*c, z), 70)
    p.ball((*c, z + 10.4), .22, "gloss", GOLD, 14, 8)
    vlaggetje(p, *c, z + 10.5, 1.6, ("#d8332a", "#ffd23f"), 1.0)
    schoorsteen(p, -3.6, -6.5, z + 2, z + 4.5, "baksteen", BRICKS["donker"])
    g.doos(-w / 2, w / 2 - R, -d, 0, z + 3.3)
    g.doos(w / 2 - R - .1, w / 2, -d, -R, z + 3.3)
    g.doos(w / 2 - R - .1, w / 2 - R * .29, -R - .1, -R * .29, z + 3.3)
    g.lamp(-2, 1.0, 3.6, 260.)
    return g.klaar()


def lijst():
    B = BRICKS
    return [
        ("Gracht1", lambda: gracht("Gracht1", 5.8, 3, "baksteen", B["rood"], "trap", 11, "#1f4a3c", luiken="#2f6a4a")),
        ("Gracht2", lambda: gracht("Gracht2", 6.6, 3, "baksteen", B["donker"], "hals", 12, "#7a1f1f", trim="#f1e6cc")),
        ("Gracht3", lambda: gracht("Gracht3", 7.4, 2, "steenlicht", B["geel"], "klok", 13, "#1f3f7a")),
        ("Gracht4", lambda: gracht("Gracht4", 6.2, 3, "stuc", "#e9b0a0", "lijst", 14, "#2b3036", ramen=2)),
        ("Gracht5", lambda: gracht("Gracht5", 7.0, 3, "stuc", "#8fb8cc", "klok", 15, "#a8452a")),
        ("Gracht6", lambda: gracht("Gracht6", 5.4, 4, "steenlicht", B["bruin"], "trap", 16, "#22496e", luiken="#8a2f2a")),
        ("Heren1", lambda: herenhuis("Heren1", 11.4, 21, "baksteen", B["oranje"], "#1f4a6e")),
        ("Heren2", lambda: herenhuis("Heren2", 9.6, 22, "stuc", "#f0dcae", "#8a2f2a", dak="dakpan", erkers=False)),
        ("Hoek1", lambda: hoekhuis("Hoek1", 31, "baksteen", B["rood"], (14, "CAFÉ", "#1f5a4a", "#123a30", "#fff0d6", "#2f8f6a", "#fff6e6"))),
        ("Hoek2", lambda: hoekhuis("Hoek2", 32, "stuc", "#f3d9a0", (3, "BAKKER", "#b8322a", "#6f1c18", "#fff0d6", "#c8342c", "#fff6e6"))),
    ]
