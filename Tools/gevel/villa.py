"""Houses that stand by themselves in a garden, every one with an outline of its own: thatch, a turret, a tree that grows through it,
a hill with round doors, a stork on the chimney, a giraffe that did not fit."""
from bouw import *
from berg import WIT, ROOM, LUIK, PAARS, boogdeur, dorpje, bougain, pergola
from water import leien, meeuw
from oever import goot, glij, buitentrap


# ------------------------------------------------------------------ pieces
def deurvak(mat, col, dcol, b=1.15, z1=2.3, hoog=0., schuin=0., afdak=None, zij=0., lintel=STONE):
    """A bay with a front door (schuin: metres from the middle); zij: a narrow window beside it."""
    def maak(p, w, h, rng):
        x = schuin
        gaten = [gat(x - b / 2, x + b / 2, .02, z1, hoog)]
        if zij:
            gaten.append(gat(x + b / 2 + .25, x + b / 2 + .25 + zij, .5, z1))
        slab(p, w, h, mat, col, gaten)
        voordeur(p, x, b, .02, z1, dcol, -.26, hoog, True, False)
        if zij:
            raam(p, x + b / 2 + .25, x + b / 2 + .25 + zij, .5, z1, -.24, WIT, "strak", 0., STONE, None, rng, kans=.4)
        if lintel and not hoog:
            p.box(x - b / 2 - .15, x + b / 2 + .15, -.05, .05, z1, z1 + .2, "stone", lintel, .015)
        p.box(x - b / 2 - .2, x + b / 2 + .2, -.3, .42, -.02, .04, "stone", "#b8ad98", .015)
        p.box(x - .42, x + .42, .46, .92, .0, .02, "fabric", "#8a5a34", 0)
        p.ball((x + b / 2 + .16, .03, 1.25), .035, "gloss", GOLD, 8, 5)
        if afdak == "luifel":
            p.box(x - b / 2 - .45, x + b / 2 + .45, -.05, 1.05, z1 + .28, z1 + .38, "paint", WIT, .02)
            for s in (-1, 1):
                p.cyl((x + s * (b / 2 + .35), .0, z1 + .95), (x + s * (b / 2 + .35), .95, z1 + .38), .015, "steel", "#cfd6da", 5)
        elif afdak == "puntje":
            q = Part()
            kapdak(q, -b / 2 - .4, b / 2 + .4, -.1, 1.1, 0, .75, "y", "dakpan", WHITE, None, WHITE, .15, .12)
            p.put(q, [(x, 0, z1 + .35)])
            for s in (-1, 1):
                p.pipe(curve([(x + s * (b / 2 + .3), .0, z1 - .35), (x + s * (b / 2 + .3), .35, z1 + .05), (x + s * (b / 2 + .3), .95, z1 + .33)], 8), .045, "wood", "#8a6040", 7)
    maak.deur = lambda w: (schuin, b)
    return maak


def kapdak(p, x0, x1, y0, y1, z, h, langs_="y", mat="dakpan", col=WHITE, muur="stuc", mcol=WIT, uit=.45, kop=.38, rand=WIT, venster=None, rng=None, nok=True, balken="#7a5434"):
    """A gabled roof over a rectangle; its ridge along y (the gable looks at the street) or along x. venster(q, W, h): draws in the
    gable and gives back the holes for it."""
    W, L = (x1 - x0, y1 - y0) if langs_ == "y" else (y1 - y0, x1 - x0)
    q, s = Part(), h / (W / 2)
    mid = np.array([0, -L / 2, -.5])
    for e in (-1, 1):
        n = unit(np.array([e * h, 0, W / 2]))
        A, C = np.array([e * (W / 2 + uit), kop, -s * uit]), np.array([0, kop, h])
        o = n * .10
        B = np.array([0, -L - 2 * kop, 0])
        if mat == "leisteen" and rng is not None:
            leien(q, A + o, C + o, A + B + o, mid, col, rng, max(5, int(np.linalg.norm(C - A) / .42)), max(3, int(L / 1.3)))
        else:
            vlak(q, [A + o, C + o, C + B + o, A + B + o], mid, mat, col)
        q.sweep([A - n * .0 + B / 2, C - n * .0 + B / 2], rect(-(L / 2 + kop), L / 2 + kop, -.06, .085), "wood", balken, up=tuple(n), hard=20)
        for y in (kop + .02, -L - kop - .02):
            q.sweep([(A[0], y, A[2] + .02), (C[0], y, C[2] + .05)], rect(-.035, .035, -.14, .15), "paint", rand, up=(0, 1, 0))
        q.pipe([(A[0] + e * .03, kop, A[2] + .02), (A[0] + e * .03, -L - kop, A[2] + .02)], .06, "gloss", tone(rand, .92), 7)
    if nok:
        q.cyl((0, kop + .03, h + .13), (0, -L - kop - .03, h + .13), .11, "wood" if mat == "leisteen" and max(rgb(col)[:3]) - min(rgb(col)[:3]) >= .12 else mat, col, 8)
    if muur:
        gaten = venster(q, W, h) if venster else ()
        d = np.array([(-W / 2, -.03), (W / 2, -.03), (0, h - .03)])
        upright(q, d, gaten or (), 0, .30, muur, mcol)
        r = Part()
        upright(r, d, (), 0, .30, muur, mcol)
        q.put(r, [(0, -L, 0)], PI)
    if langs_ == "y":
        p.put(q, [((x0 + x1) / 2, y1, z)])
    else:
        p.put(q, [(x1, (y0 + y1) / 2, z)], -PI / 2)


def topraam(b, z0, z1, hoog=0., soort="stolp", frame=WIT, luik_=None, rng=None, mat_=None):
    """A window in a gable, for kapdak."""
    def maak(q, W, h):
        raam(q, -b / 2, b / 2, z0, z1, -.2, frame, soort, hoog, STONE, None, rng, kans=.6)
        if luik_:
            luik(q, -b / 2, b / 2, z0, z1, luik_, .4)
        return [gat(-b / 2, b / 2, z0, z1, hoog)]
    return maak


def bank(p, x, y, z, yaw=0., col="#4f8fb0", b=1.4):
    q = Part()
    for k in range(3):
        q.box(-b / 2, b / 2, -.22 + k * .15, -.10 + k * .15, .43, .47, "wood", col, .01)
    for k in range(2):
        q.box(-b / 2, b / 2, -.27, -.23, .60 + k * .17, .72 + k * .17, "wood", col, .01)
    for s in (-1, 1):
        q.box(s * b * .42 - .03, s * b * .42 + .03, -.26, .22, 0, .43, "paint", IRON, .01)
        q.box(s * b * .42 - .03, s * b * .42 + .03, -.30, -.24, .43, .92, "paint", IRON, .01)
    p.put(q, [(x, y, z)], yaw)


def rookschoorsteen(p, x, y, z0, z1, mat, col):
    schoorsteen(p, x, y, z0, z1, mat, col, .75, .62, 2)


def laarzen(p, x, y, z, col="#e8362f"):
    for s in (-1, 1):
        p.lathe([(0, 0), (.055, 0), (.055, .24), (.065, .25), (.05, .25), (0, .2)], "gloss", col, 10, (x + s * .075, y, z))
        ell(p, (x + s * .075, y + .06, z + .045), (.055, .10, .045), col, "gloss", 10, 6)


def boom(p, x, y, z0, h, r, rng, cols=LOOF[0], stam=.34, schors="#6f5138"):
    """A big tree: a trunk with roots, five branches, clouds of leaves."""
    p.pipe(curve([(x, y, z0), (x + .1, y - .05, z0 + h * .4), (x - .12, y + .1, z0 + h * .8), (x, y, z0 + h)], 16), stam, "bark", schors, 14)
    for a in np.arange(5) * 1.256 + .3:
        p.pipe(curve([(x, y, z0 + .5), (x + stam * 1.1 * math.cos(a), y + stam * 1.1 * math.sin(a), z0 + .2), (x + stam * 2 * math.cos(a), y + stam * 2 * math.sin(a), z0 - .05)], 6), stam * .42, "bark", schors, 8)
    wolk = [(0, 0, h + r * .55, r)]
    for k, a in enumerate(np.arange(5) * 1.256 + rng.uniform(0, 1)):
        rr = r * rng.uniform(.8, 1.)
        e = (x + rr * math.cos(a), y + rr * math.sin(a), z0 + h + r * rng.uniform(.0, .5))
        p.pipe(curve([(x, y, z0 + h * (.62 + .07 * k)), ((x + e[0]) / 2, (y + e[1]) / 2, z0 + h * .9 + .2), e], 10), stam * .34, "bark", schors, 8)
        wolk.append((e[0] - x, e[1] - y, e[2] - z0, r * .72))
    for a, b, c, q in wolk:
        groen(p, (x + a - q, y + b - q, z0 + c - q * .62), (x + a + q, y + b + q, z0 + c + q * .8), int(300 * q * q), rng, .34, cols)


def ooievaar(p, x, y, z):
    """A nest of twigs with a stork on one leg."""
    p.lathe([(0, .02), (.35, 0), (.62, .16), (.66, .34), (.52, .38), (.42, .26), (0, .22)], "bark", "#8a6a48", 18, (x, y, z), 60)
    rng = np.random.default_rng(5)
    for k in range(34):
        a, t = rng.uniform(0, 6.28), rng.uniform(-.5, .5)
        r, zz = rng.uniform(.52, .68), rng.uniform(.06, .36)
        c = np.array([x + r * math.cos(a), y + r * math.sin(a), z + zz])
        d = np.array([-math.sin(a), math.cos(a), t]) * .3
        p.cyl(c - d, c + d, .014, "bark", ("#7a5a3a", "#9a7a50", "#5f4630")[k % 3], 4)
    z += .30
    p.cyl((x, y, z), (x, y, z + .55), .018, "gloss", "#e8482e", 6)
    p.pipe([(x + .05, y, z + .55), (x + .1, y + .16, z + .38), (x + .04, y + .02, z + .3)], .016, "gloss", "#e8482e", 6)
    ell(p, (x, y, z + .72), (.17, .32, .20), "#ffffff", "fabric", 16, 9)
    ell(p, (x, y - .27, z + .70), (.12, .22, .11), "#1f2126", "fabric", 12, 7)
    p.pipe(curve([(x, y + .24, z + .80), (x, y + .36, z + 1.0), (x, y + .32, z + 1.2)], 8), .055, "fabric", "#ffffff", 9)
    p.ball((x, y + .34, z + 1.24), .085, "fabric", "#ffffff", 12, 8)
    p.cyl((x, y + .40, z + 1.23), (x, y + .80, z + 1.13), .026, "gloss", "#e8482e", 8, r2=.004)
    for s in (-1, 1):
        p.ball((x + s * .07, y + .38, z + 1.27), .016, "gloss", "#16181c", 6, 4)


def schaap(p, x, y, z, a=0., s=1.):
    q = Part()
    rng = np.random.default_rng(int(abs(x * 100)) + 3)
    ell(q, (0, 0, .52), (.26, .42, .25), "#f4efe2", "fabric", 14, 9)
    for k in range(26):
        t, u = rng.uniform(0, 6.28), rng.uniform(-.2, 1.)
        r = math.sqrt(max(0, 1 - u * u))
        q.ball((.25 * r * math.cos(t), .40 * r * math.sin(t), .53 + .23 * u), .10, "fabric", tone("#f7f2e6", rng.uniform(.93, 1.04)), 7, 5)
    ell(q, (0, .50, .68), (.095, .15, .11), "#2f2b2a", "fabric", 12, 8)
    for e in (-1, 1):
        ell(q, (e * .13, .44, .74), (.075, .03, .035), "#2f2b2a", "fabric", 8, 5)
        q.ball((e * .06, .60, .73), .02, "gloss", "#ffffff", 7, 5)
        for v in (-.26, .24):
            q.cyl((e * .13, v, 0), (e * .13, v, .36), .035, "fabric", "#2f2b2a", 7)
    p.put(q, [(x, y, z)], a, s)


def planken_(g, a, b, z, h, col, rij, mat="stuc"):
    """Boards along a wall, over the bays that stand there already."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    return g.wand(a, b, z, h, rij)


def hoekstijl(p, o, z0, z1, col=WIT, b=.14):
    for x, y in o:
        p.box(x - b, x + b, y - b, y + b, z0, z1, "paint", col, .015)


def latten(mat, col, maak_, stap=.22, uit=.028):
    """A bay whose wall is clad with lapped boards: maak_ is the bay itself."""
    def maak(p, w, h, rng):
        maak_(p, w, h, rng)
        gaten = getattr(maak_, "gaten", None)
        z = np.arange(.0, h - .02, stap)
        vrij = gaten(w) if gaten else []
        for a in z:
            stuk = [(-w / 2, w / 2)]
            for x0, x1, z0, z1 in vrij:
                if a + stap > z0 and a < z1:
                    nieuw = []
                    for u, v in stuk:
                        if x1 <= u or x0 >= v:
                            nieuw.append((u, v))
                        else:
                            nieuw += [(u, x0)] * int(x0 - u > .03) + [(x1, v)] * int(v - x1 > .03)
                    stuk = nieuw
            for u, v in stuk:
                p.boxes(np.array([[u, v, -.01, uit, a, min(h, a + stap * .93)]]), mat, tone(col, 1.0 if int(a / stap) % 2 else .965), 0)
    if hasattr(maak_, "deur"):
        maak.deur = maak_.deur
    return maak


def gaten_van(b, z0, z1, n=1, tussen=.5, marge=.10, luik_=0.):
    """Where the windows of a raamvak with these numbers lie, for latten."""
    def f(w):
        bb = min(b, (w - .3 - (n - 1) * tussen) / n)
        t = n * bb + (n - 1) * tussen
        return [(-t / 2 + k * (bb + tussen) - marge - luik_, -t / 2 + k * (bb + tussen) + bb + marge + luik_, z0 - marge, z1 + marge) for k in range(n)]
    return f


def met(maak, gaten):
    maak.gaten = gaten
    return maak


# ------------------------------------------------------------------ the houses
def huis1():
    """The thatched house: low white walls, a roof like a hat with two raised eyebrows, roses, a stable door."""
    w, d, H = 11.0, 8.4, 2.55
    g = Gebouw("Huis1", w, d, 701)
    p, rng = g.p, g.rng
    muur = "#f6efdf"
    r = raamvak("stuc", muur, 1.25, .75, 2.0, soort="roeden", lintel=None, sill=ROOM, luiken="#3f7f6a", bloem=1.)
    e = raamvak("stuc", muur, 1.0, .8, 2.0, soort="roeden", lintel=None, sill=ROOM, bloem=.5)
    g.ring(blokvorm(w, d), 0, H, lambda i, L: [r, deurvak("stuc", muur, "#2f7f8a", 1.1, 2.12, lintel=None), r] if i == 0 else [e, blind("stuc", muur), e] if i % 2 else [e] * 4)
    # the hat: a height for every point of the plan
    ux, uy, h = .75, .70, 4.6
    X = np.linspace(-w / 2 - ux, w / 2 + ux, 57)
    V = np.linspace(0, 1, 33)
    brauw = (-3.55, 3.55)

    def hoogte(x, v):
        t = 1 - abs(2 * v - 1)                              # 0 at the eaves, 1 at the ridge
        z = H - .32 + (h + .42) * (t ** .93)
        kop = max(0., abs(x) - (w / 2 - 2.1))              # the ends lean in
        z = min(z, H + h + .1 - kop * 1.55) if kop > 0 else z
        if v < .5:
            for b in brauw:
                k = math.exp(-((x - b) / .98) ** 4)
                z = max(z, (H + 1.75 + t * 1.6) * k + z * (1 - k))
        return z
    P = np.array([[(x, uy - (d + 2 * uy) * v, hoogte(x, v)) for v in V] for x in X])
    # round the ridge off
    m = len(V) // 2
    P[:, m, 2] -= .10
    P[:, m - 1, 2] -= .02
    P[:, m + 1, 2] -= .02
    uv = np.stack([P[:, :, 0], np.concatenate([np.zeros((len(X), 1)), np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=2), 1)], 1)], 2)
    riet = "#c9a870"
    p.sheet(P, "riet", riet, uv, flip=True, two=False)
    O = P - [0, 0, .34]
    p.sheet(O, "riet", tone(riet, .6), uv, flip=False, two=False)
    for a, b, f in ((P[:, 0], O[:, 0], True), (P[:, -1], O[:, -1], False), (P[0], O[0], False), (P[-1], O[-1], True)):
        s = np.stack([a, b], 1)
        q = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(a, axis=0), axis=1))])
        p.sheet(s, "riet", tone(riet, .78), np.stack([np.repeat(q[:, None], 2, 1), np.tile([0, .34], (len(a), 1))], 2), flip=f, two=True)
    # the ridge: a darker cap with points
    n = 26
    for k in range(n):
        x = -w / 2 + 2.0 + (w - 4.0) * (k + .5) / n
        for s in (-1, 1):
            z = H + h
            q = Part()
            o = np.array([(-(w - 4.) / n / 2, 0), (0, -.62), ((w - 4.) / n / 2, 0), ((w - 4.) / n / 2, .5), (-(w - 4.) / n / 2, .5)])
            o = o if area(o) > 0 else o[::-1]
            upright(q, o, (), .06, .10, "riet", tone("#a8854e", 1. + .06 * (k % 2)))
            hell = math.atan2(d / 2 + uy, h + .42)
            p.put(q, [(x, -d / 2 + s * .32, z - .17)], R=(rotz(0) if s > 0 else rotz(PI)) @ rotx(-hell))
    p.pipe([(-w / 2 + 1.95, -d / 2, H + h + .12), (w / 2 - 1.95, -d / 2, H + h + .12)], .16, "riet", "#a8854e", 9)
    # the eyebrows: a little wall with a round-topped window
    for b in brauw:
        q = Part()
        o = np.vstack([[(-1.25, -.1), (1.25, -.1)], [(1.25 * math.cos(t), .35 + 1.02 * math.sin(t)) for t in np.linspace(.0, PI, 13)]])
        upright(q, o, [gat(-.55, .55, .12, .72, .42)], 0, .3, "stuc", muur)
        raam(q, -.55, .55, .12, .72, -.2, WIT, "roeden", .42, ROOM, None, rng, kans=.8)
        for s in (-1, 1):
            q.box(s * 1.2 - .05, s * 1.2 + .05, -1.6, -.02, -.1, 1.0, "stuc", muur, 0)
        p.put(q, [(b, .02, H)])
    rookschoorsteen(p, 1.6, -d / 2 - .7, H + h - 1.2, H + h + 1.1, "baksteen", BRICKS["rood"])
    klimroos(p, -.95, 0, 2.3, rng, COLS[0], 1, 1.9)
    klimroos(p, 5.2, 0, 2.2, rng, COLS[1], -1, .8)
    bank(p, 2.4, .42, 0, 0, "#3f7f6a", 1.2) if False else None
    dorpje(p, .95, .4, 0, rng, "#c8643a", .2, .85)
    kat(p, 1.35, .35, .02, "#e8923a", 1.2)
    laarzen(p, -.85, .3, 0)
    for k in range(3):
        p.lathe([(0, 0), (.055, 0), (.055, .17), (.03, .23), (.035, .27), (0, .27)], "gloss", "#f7f5ef", 10, (.62 + .13 * k, .22, .04))
    g.doos(-w / 2, w / 2, -d, 0, H + .6)
    g.doos(-w / 2 + .8, w / 2 - .8, -d + 1.6, -1.6, H + 2.4)
    g.doos(-w / 2 + 2.4, w / 2 - 2.4, -d / 2 - 1.1, -d / 2 + 1.1, H + h)
    g.lamp(0, .7, 2.0, 150.)
    return g.klaar()


def huis2():
    """The house with the turret: lapped boards, a porch all along the front with a swing seat, white lace, a round tower with a pointed hat."""
    w, d, H, S, V = 11.4, 9.6, 3.2, 3.0, 2.3
    g = Gebouw("Huis2", w, d, 702)
    p, rng = g.p, g.rng
    col, wit, dak = "#9cc4d0", WIT, "#c4574a"
    y0 = -V                                                # the wall stands behind the porch
    o = np.array([(-w / 2, y0), (w / 2 - 1.6, y0), (w / 2 - 1.6, -d), (-w / 2, -d)])
    rr = latten("stuc", col, met(raamvak("stuc", col, 1.1, .7, 2.35, soort="stolp", lintel=wit, sill=wit, bloem=.4), gaten_van(1.1, .7, 2.35, marge=.16)))
    dd = latten("stuc", col, met(deurvak("stuc", col, "#c8362f", 1.2, 2.3, lintel=None), lambda w: [(-.75, .75, 0, 2.45)]))
    kaal_ = latten("stuc", col, met(blind("stuc", col), lambda w: []))
    for e in range(2):
        z, h = (0, H) if e == 0 else (H, S)
        g.ring(o, z, h, lambda i, L: ([rr, (dd, 2.2), rr, (kaal_, 1.8)] if e == 0 else [rr, rr, rr, (kaal_, 1.8)]) if i == 0 else [rr, rr] if i % 2 else [rr, kaal_, rr])
        strook(p, dij(o, .03), [(0, 0), (.05, 0), (.05, .22), (0, .24)], "paint", wit, z=z + h - .24)
    hoekstijl(p, [(o[0][0], o[0][1]), (o[3][0], o[3][1]), (o[2][0], o[2][1])], 0, H + S)
    # the round tower at the right
    R, m = 1.95, (w / 2 - 1.95, y0 + .35)
    N = 24
    c = np.array([(m[0] + R * math.sin(t), m[1] + R * math.cos(t)) for t in np.linspace(0, 2 * PI, N, endpoint=False)])
    top = H + S + 2.7
    for z0, z1 in ((0, .7), (2.45, 3.75), (5.5, H + S + .7), (H + S + 2.05, top)):
        k = 0
        for z in np.arange(z0, z1 - .02, .22):
            zz = min(z1, z + .22)
            p.lathe([(R + .0, 0), (R + .028, 0), (R + .012, zz - z)], "stuc", tone(col, 1. if k % 2 else .965), 36, (*m, z), 60)
            k += 1
    for z0, z1 in ((.7, 2.45), (3.75, 5.5), (H + S + .7, H + S + 2.05)):
        n = 10
        for k in range(n):
            t = 2 * PI * (k + .5) / n
            q = Part()
            b = R * math.tan(PI / n)
            q.box(-b - .02, -b + .14, -.10, .03, 0, z1 - z0, "paint", wit, .01)
            q.box(b - .14, b + .02, -.10, .03, 0, z1 - z0, "paint", wit, .01)
            ruit(q, -b + .1, b - .1, .0, z1 - z0, -.08)
            q.box(-b, b, -.10, .04, (z1 - z0) * .5 - .03, (z1 - z0) * .5 + .03, "paint", wit, .008)
            q.box(-b - .02, b + .02, -.05, .08, -.09, .02, "paint", wit, .012)
            q.box(-b - .02, b + .02, -.05, .06, z1 - z0 - .02, z1 - z0 + .10, "paint", wit, .012)
            p.put(q, [(m[0] + R * math.sin(t), m[1] + R * math.cos(t), z0)], -t)
    p.lathe([(R, -.12), (R + .30, -.05), (R + .34, .05), (R + .30, .10), (0, .10)], "paint", wit, 36, (*m, top), 30)
    # its hat, in rings of slates
    k = 13
    for i in range(k):
        a, b = 1 - i / k, 1 - (i + 1.05) / k
        fr_ = lambda t: (R + .42) * (t ** 1.12) + .02
        p.lathe([(fr_(a), 4.3 * i / k), (fr_(a) + .03, 4.3 * i / k + .03), (fr_(max(0, b)), 4.3 * (i + 1.05) / k)], "wood", tone(dak, 1. + .1 * ((i * 7) % 3 - 1)), 30, (*m, top + .08), 25)
    p.lathe([(0, 0), (.06, 0), (.05, .5), (.13, .62), (.13, .74), (.04, .84), (.02, 1.5), (0, 1.5)], "gloss", GOLD, 12, (*m, top + 4.3))
    vlaggetje(p, m[0], m[1], top + 5.2, 1.0, ("#e8362f", "#ffffff", "#2f64c0"), .9)
    # the roof of the house
    kapdak(p, -w / 2, w / 2 - 1.6, -d, y0, H + S, 3.1, "x", "leisteen", dak, "stuc", col, .45, .35, wit, None, rng)
    q = Part()
    kapdak(q, -1.7, 1.7, -3.2, 0, 0, 2.0, "y", "leisteen", dak, "stuc", tone(col, 1.1), .35, .3, wit, topraam(.95, .25, .95, .42, "stolp", wit, None, rng), rng)
    p.put(q, [(-w / 2 + 2.6, y0 + .12, H + S - .05)])
    p.box(-w / 2 + .75, -w / 2 + 4.45, y0 - 1.2, y0 + .1, H + S - .35, H + S - .02, "paint", wit, .02)
    rookschoorsteen(p, 1.2, -d / 2 - 2.4, H + S + 1.2, H + S + 4.0, "baksteen", BRICKS["donker"])
    # the porch
    X = np.array([-w / 2 + .1, -4.1, -2.6, -.75, w / 2 - 4.3])          # the step lies right before the door (x -1.70), the seat hangs beside it
    p.box(-w / 2, w / 2 - 1.2, y0, .0, -.02, .16, "wood", "#b8895a", .02)
    for u in np.arange(-w / 2 + .1, w / 2 - 1.3, .16):
        p.box(u, u + .145, y0 + .02, .02, .16, .175, "wood", tone("#c89a68", 1. + .06 * math.sin(u * 9)), 0)
    for x in X:
        p.box(x - .07, x + .07, -.24, -.10, .16, 2.75, "paint", wit, .02)
        for e in (-1, 1):
            if X[0] - .1 < x + e * .5 < X[-1] + .1:
                p.pipe(curve([(x, -.17, 2.2), (x + e * .22, -.17, 2.55), (x + e * .55, -.17, 2.72)], 8), .035, "paint", wit, 6)
    p.box(X[0] - .1, X[-1] + .1, -.28, -.06, 2.72, 2.92, "paint", wit, .015)
    for x in np.arange(X[0], X[-1], .16):
        p.cyl((x, -.17, 2.50), (x, -.17, 2.72), .018, "paint", wit, 5)
    p.box(X[0], X[-1], -.19, -.15, 2.48, 2.52, "paint", wit, 0)
    leien(p, (-w / 2 - .2, .28, 2.92), (-w / 2 - .2, y0 + .02, 3.55), (w / 2 - 3.6, .28, 2.92), np.array([0, y0, 1.]), dak, rng, 6, 8)
    p.box(-w / 2 - .18, w / 2 - 3.62, y0 + .02, .24, 2.84, 2.92, "wood", "#e8e0d0", 0)
    leuning(p, [(X[0], -.17), (X[2] - .1, -.17)], .16, .85, wit, stap=.14)
    leuning(p, [(X[3] + .1, -.17), (X[-1], -.17)], .16, .85, wit, stap=.14)
    leuning(p, [(X[0], -.17), (X[0], y0 + .1)], .16, .85, wit, stap=.14)
    treden(p, X[2], X[3], 1, .16, .32, .0, "#c9c0ae", False)
    # a seat that hangs from the roof, a lamp, plants
    q = Part()
    for k in range(4):
        q.box(-.8, .8, -.24 + k * .13, -.13 + k * .13, .42, .46, "wood", "#e8a04a", .01)
    for k in range(3):
        q.box(-.8, .8, -.30, -.26, .54 + k * .14, .65 + k * .14, "wood", "#e8a04a", .01)
    for s in (-1, 1):
        q.cyl((s * .78, .2, .44), (s * .78, .0, 2.7), .012, "steel", "#8a9298", 5)
        q.cyl((s * .78, -.28, .9), (s * .78, .0, 2.7), .012, "steel", "#8a9298", 5)
        q.box(s * .78 - .03, s * .78 + .03, -.28, .24, .62, .66, "wood", "#c87f34", .01)
    ell(q, (.4, -.12, .58), (.2, .1, .17), "#e8573a", "fabric", 12, 7)
    ell(q, (-.45, -.12, .58), (.2, .1, .17), "#ffd23f", "fabric", 12, 7)
    p.put(q, [(.42, -1.15, .14)])
    dorpje(p, X[0] + .5, -.55, .17, rng, "#3a6ea5", .2, .9)
    dorpje(p, X[1] - .2, y0 + .5, .17, rng, "#ffd23f", .17, .8)
    kat(p, X[-1] + .3, -.9, .17, "#5a5a62", 1.15)
    laarzen(p, X[2] - .1, y0 + .35, .17, "#ffc52e")
    g.lamp((X[2] + X[3]) / 2, -1.0, 2.3, 170.)
    bougain(p, w / 2 - 3.9, .0, 3.0, rng, 1.2, -1, COLS[0]) if False else None
    g.deuren = [((X[2] + X[3]) / 2, .0, X[3] - X[2] - .2, 0.)]
    g.grond = [np.array([(-w / 2, 0), (w / 2 - 1.2, 0), (w / 2, y0 + .2), (w / 2, y0 - 1.4), (w / 2 - 1.4, -d), (-w / 2, -d)])]
    g.doos(-w / 2, w / 2 - 1.6, -d, y0, H + S + 1.2)
    g.doos(-w / 2, w / 2 - 1.6, (-d + y0) / 2 - 1.3, (-d + y0) / 2 + 1.3, H + S + 3.1)
    g.doos(m[0] - R * .8, m[0] + R * .8, m[1] - R * .8, m[1] + R * .8, top)
    g.doos(-w / 2, w / 2 - 3.8, y0, 0., .17, -.5, True)
    g.doos(-w / 2, w / 2 - 3.8, y0, 0., 3.2, 2.85)
    # its railing and the seat: this house keeps to its own plan (IslandGevelVrij.cpp)
    g.doos(X[0] - .06, X[2] + .07, -.24, -.10, 1.05)
    g.doos(X[3] - .07, X[-1] + .07, -.24, -.10, 1.05)
    g.doos(X[0] - .06, X[0] + .06, y0, -.24, 1.05)
    g.doos(-.40, 1.24, -1.42, -.88, .62)
    return g.klaar()


def huis3():
    """The modern house: two white boxes, one across the other, warm wood, a garage with a red car behind glass, a deck with a pool upstairs."""
    w, d, H, S = 12.0, 10.2, 3.1, 3.1
    g = Gebouw("Huis3", w, d, 703)
    p, rng = g.p, g.rng
    wit, hout, zw = "#f4f3ee", "#b87a48", "#2f363c"
    # below: a garage at the left, glass and wood at the right, set back
    y0 = -1.5
    x_ = -w / 2 + 4.6                                       # where the garage ends
    glas = raamvak("stuc", wit, 2.6, .06, 2.7, soort="strak", lintel=None, sill=None, frame=zw, kans=.8)
    klein = raamvak("stuc", wit, .8, 1.4, 2.4, soort="strak", lintel=None, sill=None, frame=zw, kans=.3)
    g.wand((x_, y0), (w / 2, y0), 0, H, [(deurvak("wood", hout, "#ffc52e", 1.15, 2.5, schuin=-.35, zij=.5, lintel=None), 2.7), glas])
    g.wand((w / 2, y0), (w / 2, -d), 0, H, [klein, glas, klein])
    g.wand((w / 2, -d), (-w / 2, -d), 0, H, [glas, klein, glas])
    g.wand((-w / 2, -d), (-w / 2, 0), 0, H, [klein, blind("stuc", wit), klein])
    slab_ = Part()
    slab(slab_, 4.6, H, "stuc", wit, [(-1.75, 1.75, .02, 2.55)])
    p.put(slab_, [(-w / 2 + 2.3, 0, 0)])
    g.wand((x_, 0), (x_, y0 - .1), 0, H, [blind("stuc", wit)])
    # the garage: a lit room with a car, tools on the wall
    a, b = -w / 2 + .55, x_ - .55
    p.box(a, b, -5.9, -5.8, 0, H - .1, "paint", "#e4e2da", 0)
    for x in (a - .05, b):
        p.box(x, x + .05, -5.8, -.3, 0, H - .1, "paint", "#eceae2", 0)
    p.box(a, b, -5.8, -.05, -.02, .02, "concrete", "#a9aeb0", 0)
    p.box(a, b, -5.8, -.3, H - .2, H - .12, "paint", WHITE, 0)
    p.box(a + .8, b - .8, -3.4, -3.2, H - .23, H - .2, "glow", rgb("#fff2d8", .3), 0)
    wagentje(p, -w / 2 + 2.3, -2.9, .02, "#e8362f")
    p.box(a + .2, b - .2, -5.8, -5.76, 1.1, 2.2, "wood", "#c89a68", 0)
    for k in range(6):
        p.box(a + .4 + k * .5, a + .48 + k * .5, -5.76, -5.70, 1.3, 1.9, "gloss", ("#e8362f", "#2f8fd0", "#ffc52e", "#4fb86a")[k % 4], .01)
    # the door has rolled up half way: a boy can see it
    for k in range(4):
        p.box(-w / 2 + .6, -w / 2 + 4.0, -.30, -.24, 1.78 + k * .2, 1.96 + k * .2, "gloss", "#dfe3e4", .012)
    # above: a long box of wood that sticks out over the front
    U0, U1, uy = -w / 2 + 3.2, w / 2, .0
    ho = lambda maak, gg: latten("wood", hout, met(maak, gg), .16, .03)
    breed = raamvak("wood", hout, 3.6, .35, 2.6, soort="strak", lintel=None, sill=None, frame=zw, kans=1.)
    smal = raamvak("wood", hout, 1.0, .35, 2.6, soort="strak", lintel=None, sill=None, frame=zw, kans=.5)
    g.wand((U0, uy), (U1, uy), H, S, [(ho(breed, gaten_van(3.6, .35, 2.6, marge=.06)), 4.6), ho(smal, gaten_van(1.0, .35, 2.6, marge=.06)), ho(smal, gaten_van(1., .35, 2.6, marge=.06))])
    g.wand((U1, uy), (U1, -6.4), H, S, [ho(smal, gaten_van(1., .35, 2.6, marge=.06)), ho(blind("wood", hout), lambda w: []), ho(smal, gaten_van(1., .35, 2.6, marge=.06))])
    g.wand((U1, -6.4), (U0, -6.4), H, S, [glas, glas])
    g.wand((U0, -6.4), (U0, uy), H, S, [ho(blind("wood", hout), lambda w: []), ho(smal, gaten_van(1., .35, 2.6, marge=.06))])
    p.box(U0 - .05, U1 + .05, -6.45, uy + .06, H - .14, H + .02, "paint", zw, .015)
    p.box(U0 - .12, U1 + .12, -6.52, uy + .14, H + S - .05, H + S + .30, "paint", wit, .02)
    zonnepanelen(p, U0 + .5, U1 - 1.2, -5.9, -1.6, H + S + .32, 3)
    # the deck: over the garage and behind the box, with a pool and a slide into the garden
    p.box(-w / 2, U0, -6.4, 0, H - .02, H + .10, "teak", WHITE, 0)
    p.box(-w / 2, w / 2, -d, -6.4, H - .02, H + .10, "teak", WHITE, 0)
    glaswand(p, [(-w / 2 + .1, -d + .1), (-w / 2 + .1, -.1), (U0, -.1)], H + .1, .95)
    glaswand(p, [(w / 2 - .1, -6.45), (w / 2 - .1, -d + .1), (-w / 2 + .1, -d + .1)], H + .1, .95)
    p.box(-w / 2 + 1.2, w / 2 - 3.4, -d + .5, -d + 3.0, H + .1, H + .62, "mosaic", "#bfe6ee", .03)
    p.box(-w / 2 + 1.4, w / 2 - 3.6, -d + .7, -d + 2.8, H + .55, H + .60, "glow", rgb("#4fc8e4", .2), 0)
    p.lathe([(.35, 0), (.42, .08), (.35, .16), (.28, .08), (.35, 0)], "gloss", "#ff7fa8", 20, (-1.5, -d + 1.8, H + .58), 80)
    p.put(parasol("#ffc52e", "#ffffff", 1.1, 2.2), [(-w / 2 + 1.5, -1.6, H + .1)])
    p.put(chair("#36a6c8"), [(-w / 2 + 1.5, -.8, H + .1), (-w / 2 + 1.5, -2.5, H + .1)], [PI, 0])
    groen(p, (-w / 2 + .2, -6.2, H + .1), (-w / 2 + .7, -3.2, H + 1.0), 160, rng, .2)
    for k, x in enumerate((x_ + .3, w / 2 - .5)):
        dorpje(p, x, y0 + .55, 0, rng, zw, .25, 1.2, False)
    p.box(x_ + .05, x_ + .13, y0 + .1, -.1, .0, H - .15, "wood", hout, 0)
    words(p, "7", x_ + .6, y0 + .02, 2.35, .45, zw, .05, mat="paint") if False else None
    g.deuren = [(x_ + 1.1, y0, 1.6, 0.), (-w / 2 + 2.3, 0, 3.5, 0.)]
    g.grond = [np.array([(-w / 2, 0), (x_, 0), (x_, y0), (w / 2, y0), (w / 2, -d), (-w / 2, -d)])]
    g.lamp(x_ + 1.3, y0 + .9, 2.4, 160.)
    g.lamp(-w / 2 + 2.3, -1.5, 2.5, 220., "#fff0d8")
    g.doos(-w / 2, -w / 2 + .5, -6, 0, H)
    g.doos(x_ - .5, x_, -6, 0, H)
    g.doos(-w / 2, x_, -d, -5.8, H + .1)
    g.doos(x_, w / 2, -d, y0, H + .1)
    g.doos(-w / 2, x_, -6, 0, H + .1, 2.55, True)
    g.doos(-w / 2 + 1.35, -w / 2 + 3.25, -4.9, -.9, 1.2)
    g.doos(U0, U1, -6.4, uy, H + S + .3, H - .1, True)
    g.doos(-w / 2 + 1.2, w / 2 - 3.4, -d + .5, -d + 3., H + .6, H)
    return g.klaar()


def wagentje(p, x, y, z, col):
    """A small round car, nose to the street."""
    q = Part()
    n = 15
    Y = np.linspace(-1, 1, n)
    for u0, u1, hh, z0, c, m, ln in ((.80, .74, .46, .34, col, "gloss", 1.95), (.62, .50, .62, .72, "#27323a", "darkglass", 1.02)):
        P = []
        for t in Y:
            k = (1 - abs(t) ** 3.2) ** .5
            ring_ = [(u0 * (.62 + .38 * k) * math.cos(a) * 1.0, t * ln, z0 + hh * k * math.sin(a)) for a in np.linspace(0, PI, 13)]
            P.append(ring_)
        q.sheet(np.array(P), m, c, None, flip=True, two=True)
    q.box(-.42, .42, -.55, .35, 1.30, 1.36, "gloss", col, .03)
    q.box(-.78, .78, -1.8, 1.8, .22, .42, "gloss", tone(col, .8), .06)
    q.box(-.5, .5, 1.86, 1.96, .28, .42, "gloss", "#e8ecee", .03)
    for s in (-1, 1):
        for yy in (-1.15, 1.15):
            q.cyl((s * .62, yy, .32), (s * .84, yy, .32), .32, "rubber", "#1c1e22", 18)
            q.cyl((s * .80, yy, .32), (s * .86, yy, .32), .18, "steel", "#e4e8ea", 14)
        ell(q, (s * .52, 1.72, .62), (.13, .08, .13), rgb("#fff4d0", .3), "glow", 12, 7)
    p.put(q, [(x, y, z)])


def huis4():
    """Beams and plaster: a steep tiled gable to the street, floors that lean out one over the other, a stork on the chimney."""
    w, d, H, S = 9.0, 8.8, 2.9, 2.75
    g = Gebouw("Huis4", w, d, 704)
    p, rng = g.p, g.rng
    kalk, eik = "#f2e4c4", "#5a3a26"
    in_ = .55                                              # the ground floor stands back
    o0 = rechthoek(-w / 2 + .3, w / 2 - .3, -in_, -d + .2)
    r = raamvak("blok", "#cbb896", 1.2, .8, 2.1, n=1, soort="roeden", lintel=ROOM, sill=ROOM, bloem=1., luiken="#a8362f")
    zij = raamvak("blok", "#cbb896", 1.0, .9, 2.0, soort="roeden", lintel=ROOM, sill=ROOM, bloem=.5)
    g.ring(o0, 0, H, lambda i, L: [r, deurvak("blok", "#cbb896", "#3f6f4a", 1.15, 2.0, .35, lintel=ROOM), r] if i == 0 else [zij] * 3)

    def vakwerk(p, w, h, rng, raam_=True, kruis=False):
        z0, z1 = .75, 2.05
        b = .95
        slab(p, w, h, "stuc", kalk, [(-b / 2, b / 2, z0, z1)] if raam_ else ())
        B = lambda x0, x1, za, zb: p.box(x0, x1, -.05, .06, za, zb, "wood", tone(eik, rng.uniform(.9, 1.1)), .012)
        B(-w / 2, w / 2, 0, .20)
        B(-w / 2, w / 2, h - .20, h)
        for x in (-w / 2 + .085, w / 2 - .085):
            B(x - .085, x + .085, .2, h - .2)
        if raam_:
            raam(p, -b / 2, b / 2, z0, z1, -.2, WIT, "roeden", 0., None, None, rng, kans=.7)
            for x in (-b / 2 - .08, b / 2 + .08):
                B(x - .08, x + .08, .2, h - .2)
            B(-b / 2, b / 2, z0 - .14, z0)
            B(-b / 2, b / 2, z1, z1 + .12)
            bloembak(p, -b / 2, b / 2, .06, .28, z0 - .12, .18, rng, "#5a3d28", COLS[rng.integers(0, 4)], .9)
            for s in (-1, 1):
                x0, x1 = s * (b / 2 + .16), s * (w / 2 - .17)
                if abs(x1 - x0) > .25:
                    p.sweep([(x0, .0, .2), (x1, .0, h * .62)], rect(-.055, .06, -.07, .07), "wood", eik, up=(0, 1, 0))
        elif kruis:
            for s in (-1, 1):
                p.sweep([(s * (w / 2 - .2), .0, .2), (-s * (w / 2 - .2), .0, h - .2)], rect(-.055, .06, -.075, .075), "wood", eik, up=(0, 1, 0))
        else:
            B(-w / 2, w / 2, h * .5 - .08, h * .5 + .08)
    vak1 = lambda p, w, h, rng: vakwerk(p, w, h, rng)
    vak2 = lambda p, w, h, rng: vakwerk(p, w, h, rng, False, True)
    vak3 = lambda p, w, h, rng: vakwerk(p, w, h, rng, False)
    o1 = blokvorm(w, d)
    g.ring(o1, H, S, lambda i, L: [vak1, (vak2, 1.6), vak1, (vak2, 1.6), vak1] if i == 0 else [vak1, vak3, vak1, vak3, vak1])
    # the heads of the beams that carry it
    for x in np.arange(-w / 2 + .25, w / 2, .58):
        p.box(x - .08, x + .08, -in_ - .1, .10, H - .24, H - .02, "wood", tone(eik, 1.15), .02)
    for s in (-1, 1):
        for y in np.arange(-d + .3, -.2, .72):
            p.box(*sorted((s * (w / 2 - .4), s * (w / 2 + .08))), y - .08, y + .08, H - .24, H - .02, "wood", tone(eik, 1.15), .02)
    for x in (-w / 2 + .35, w / 2 - .35, -1.4, 1.75):
        p.pipe(curve([(x, -in_ + .05, H - 1.05), (x, -in_ + .22, H - .5), (x, -.06, H - .24)], 8), .07, "wood", eik, 7)
    # the gable, in beams too
    z, h = H + S, 5.0

    def top_(q, W, hh):
        k = hh / (W / 2)
        for zz in (.02, 2.1, 3.5):
            b = (hh - zz) / k - .12
            q.box(-b, b, -.05, .07, zz, zz + .19, "wood", eik, .012)
        for x in (-2.9, -1.6, 1.6, 2.9):
            q.box(x - .08, x + .08, -.05, .055, .2, min(2.1, (W / 2 - abs(x)) * k - .1), "wood", eik, .012)
        for s in (-1, 1):
            q.sweep([(s * 1.68, .0, .2), (s * 2.82, .0, 1.5)], rect(-.055, .055, -.07, .07), "wood", eik, up=(0, 1, 0))
            q.box(s * .62 - .07, s * .62 + .07, -.05, .06, .2, 2.1, "wood", eik, .012)
            q.box(s * .55 - .06, s * .55 + .06, -.05, .06, 2.29, 3.5, "wood", eik, .012)
        raam(q, -.5, .5, .55, 1.75, -.2, WIT, "roeden", 0., ROOM, None, rng, kans=.9)
        raam(q, -.3, .3, 2.5, 3.2, -.2, WIT, "roeden", 0., None, None, rng, kans=.0)
        bloembak(q, -.55, .55, .07, .30, .42, .18, rng, "#5a3d28", COLS[1], .9)
        return [gat(-.5, .5, .55, 1.75), gat(-.3, .3, 2.5, 3.2)]
    kapdak(p, -w / 2, w / 2, -d, 0, z, h, "y", "dakpan", WHITE, "stuc", kalk, .5, .55, eik, top_, rng)
    for y in (-2.6, -6.2):
        dakkapel(p, 0, 0, 0, 1.3, 1.2, 1.9, rng, yaw=0) if False else None
    for s in (-1, 1):
        q = Part()
        dakkapel(q, 0, 0, 0, 1.4, 1.25, 1.7, rng, "zadel", "dakpan", WHITE, kalk)
        p.put(q, [(s * (w / 2 - .75), -d / 2, z + .55)], -s * PI / 2)
    x, y = 1.9, -d + 2.2
    rookschoorsteen(p, x, y, z + 1.6, z + h + .9, "blok", "#c4b08c")
    ooievaar(p, x, y, z + h + 1.0)
    klimroos(p, -w / 2 + .55, 0 - in_ + .05, 2.4, rng, COLS[1], 1, 1.6)
    q = Part()
    bank(q, 0, 0, 0, 0, "#3f6f4a", 1.3)
    p.put(q, [(w / 2 - 1.6, -.05, 0)]) if False else None
    dorpje(p, -.65, -.1, 0, rng, "#c8643a", .2, .9)
    dorpje(p, 1.35, -.1, 0, rng, "#c8643a", .17, .7)
    p.lathe([(0, 0), (.30, 0), (.36, .35), (.30, .72), (.27, .72), (0, .68)], "wood", "#8a5a34", 16, (w / 2 - .45, -.2, 0))
    g.lamp(.35, .4, 2.1, 150.)
    g.doos(-w / 2 + .3, w / 2 - .3, -d + .2, -in_, H)
    g.doos(-w / 2, w / 2, -d, 0, z + 1.2, H - .2)
    g.doos(-w / 2 + 1.3, w / 2 - 1.3, -d, 0, z + 2.8, z)
    g.doos(-1.2, 1.2, -d, 0, z + h, z)
    return g.klaar()


def huis5():
    """The tree house: an old tree grows right through it. Stairs go up to the roof, a second one into the tree, and a slide goes down."""
    w, d, H = 11.0, 9.4, 3.0
    g = Gebouw("Huis5", w, d, 705)
    p, rng = g.p, g.rng
    ceder, zw = "#c08050", "#3a3430"
    rr = latten("wood", ceder, met(raamvak("wood", ceder, 1.5, .55, 2.3, soort="strak", lintel=None, sill=None, frame="#f0e8d8", kans=.8), gaten_van(1.5, .55, 2.3, marge=.06)), .2, .03)
    dd = latten("wood", ceder, met(deurvak("wood", ceder, "#4fa06a", 1.15, 2.25, lintel=None, hoog=0.), lambda w: [(-.66, .66, 0, 2.32)]), .2, .03)
    kl = latten("wood", ceder, met(raamvak("wood", ceder, .9, 1.0, 2.1, soort="strak", lintel=None, sill=None, frame="#f0e8d8", kans=.5), gaten_van(.9, 1.0, 2.1, marge=.06)), .2, .03)
    y0 = -1.4                                              # room for the stairs along the front
    o = rechthoek(-w / 2, w / 2, y0, -d)
    g.ring(o, 0, H, lambda i, L: [rr, (dd, 1.9), rr, kl] if i == 0 else [kl, rr, kl])
    hoekstijl(p, o, 0, H, "#8a5a38", .11)
    # a deck for a roof, with a railing
    p.box(-w / 2 - .25, w / 2 + .25, -d - .25, y0 + .25, H - .02, H + .16, "wood", "#8a5a38", .02)
    p.box(-w / 2 - .2, w / 2 + .2, -d - .2, y0 + .2, H + .16, H + .19, "teak", WHITE, 0)
    Z = H + .19
    # the tree
    T = (-1.7, -5.4)
    boom(p, *T, 0, 8.0, 2.9, rng, LOOF[0], .52)
    p.lathe([(.62, 0), (.95, 0), (.95, .10), (.62, .10)], "wood", "#7a4e30", 18, (*T, Z - .01), 30)
    # the little house up in it
    zt = H + 3.1
    hx0, hx1, hy0, hy1 = T[0] - 1.9, T[0] + 1.9, T[1] - 1.75, T[1] + 1.95
    p.box(hx0 - .1, hx1 + 1.3, hy0 - .1, hy1 + .5, zt - .2, zt, "wood", "#9a6a42", .02)
    for a, b in ((hx0, hy0), (hx1, hy0), (hx0, hy1), (hx1, hy1)):
        p.pipe(curve([(T[0], T[1], zt - 1.7), ((T[0] + a) / 2, (T[1] + b) / 2, zt - .8), (a, b, zt - .2)], 7), .09, "wood", "#7a4e30", 7)
    geel = ("#ffc52e", "#f47a5a", "#5fb8c8", "#8fc04a")
    n = 9
    for k in range(n):
        x0, x1 = hx0 + (hx1 - hx0) * k / n, hx0 + (hx1 - hx0) * (k + 1) / n
        if not 2 <= k <= 3:
            for zz in ((zt, zt + .75), (zt + 1.45, zt + 2.0)) if 5 <= k <= 7 else ((zt, zt + 2.0),):
                p.box(x0 + .01, x1 - .01, hy1 - .07, hy1, *zz, "wood", geel[k % 4], .01)
        p.box(x0 + .01, x1 - .01, hy0, hy0 + .07, zt, zt + 2.0, "wood", geel[(k + 1) % 4], .01)
    for x in (hx0, hx1 - .07):
        for k in range(8):
            u0 = hy0 + (hy1 - hy0) * k / 8
            p.box(x, x + .07, u0 + .01, u0 + (hy1 - hy0) / 8 - .01, zt, zt + (.8 if 2 <= k <= 4 else 2.0), "wood", geel[(k + 2) % 4], .01)
    ell(p, (T[0] - .6, hy1 - .6, zt + 1.7), (.12, .12, .15), rgb("#ffe0a0"), "glow", 10, 6)
    kapdak(p, hx0, hx1, hy0, hy1, zt + 2.0, 1.25, "x", "leisteen", "#e8573a", "wood", "#f0e0c0", .3, .25, WIT, None, rng)
    leuning(p, [(hx1 + 1.2, hy0), (hx1 + 1.2, hy1 + .4), (hx1 + .1, hy1 + .4)], zt, .9, "#7a4e30", stap=.22, mat="wood")
    leuning(p, [(hx0, hy1 + .42), (hx0 + .85, hy1 + .42)], zt, .9, "#7a4e30", stap=.22, mat="wood")
    # stairs: from the garden to the roof along the front, from the roof to the tree house
    xe = buitentrap(g, -w / 2 + .2, 1, y0 + .28, 1.08, 0, Z, 19, "#c89a68", "#7a4e30")
    p.box(xe - .1, xe + 1.3, y0 - .3, y0 + 1.36, Z - .12, Z, "wood", "#9a6a42", .02)
    g.doos(xe - .1, xe + 1.3, y0 - .3, y0 + 1.36, Z, Z - .3, True)
    for x, y in ((xe + 1.2, y0 + 1.26), (xe, y0 + 1.26)):
        p.cyl((x, y, 0), (x, y, Z), .07, "wood", "#7a4e30", 8)
    leuning(p, [(xe + .05, y0 + 1.30), (xe + 1.25, y0 + 1.30), (xe + 1.25, y0 + .2)], Z, .9, "#7a4e30", stap=.22, mat="wood")
    leuning(p, [(-w / 2 - .1, y0 + .1), (-w / 2 - .1, -d - .1), (w / 2 + .1, -d - .1), (w / 2 + .1, y0 - 1.9)], Z, .9, "#7a4e30", stap=.22, mat="wood")
    leuning(p, [(-w / 2 - .1, y0 + .12), (xe - .2, y0 + .12)], Z, .9, "#7a4e30", stap=.22, mat="wood")
    leuning(p, [(xe + 1.4, y0 + .12), (w / 2 - .3, y0 + .12)], Z, .9, "#7a4e30", stap=.22, mat="wood")
    x2 = T[0] + 1.9 + 1.25 + 18 * .27 * .9
    m_ = 17
    for k in range(m_):                                    # a ladder of broad steps
        t = (k + 1) / m_
        x = hx1 + 1.2 + (1 - t) * 4.4
        p.box(x - .16, x + .16, T[1] - .55, T[1] + .55, Z + (zt - Z) * t - .08, Z + (zt - Z) * t, "wood", ("#e8a04a", "#d08a3a")[k % 2], .01)
    for y in (T[1] - .6, T[1] + .6):
        p.sweep([(hx1 + 5.75, y, Z), (hx1 + 1.25, y, zt - .1)], rect(-.04, .04, -.14, .06), "wood", "#7a4e30", up=(0, 0, 1))
        p.pipe([(hx1 + 5.6, y, Z + .9), (hx1 + 1.25, y, zt + .85)], .03, "wood", "#7a4e30", 6)
    for k in range(0, m_, 2):
        x1 = hx1 + 1.2 + (1 - k / m_) * 4.4
        g.doos(x1 - 4.4 * 2 / m_, x1 + .02, T[1] - .6, T[1] + .6, Z + (zt - Z) * (k + 1.5) / m_, Z + (zt - Z) * k / m_ - .2, True)
    # the slide: from the roof at the right, round the corner to the front
    P = [(w / 2 - 1.8, y0 - 1.05, Z + .30), (w / 2 - .3, y0 - 1.05, Z + .22), (w / 2 + .35, y0 - .6, Z - .45), (w / 2 + .25, y0 + .7, Z - 1.35), (w / 2 - .8, y0 + 1.15, 1.05), (w / 2 - 2.2, y0 + 1.25, .48), (w / 2 - 3.2, y0 + 1.25, .20)]
    l = buig(P, 50)
    goot(p, l, .55, "#36a6c8", "#ffcf3a", grond=lambda x, y: 0. if x > w / 2 + .1 or y > y0 + .2 else Z)
    glij(g, l, 18)
    # a swing under a branch, a rope of flags
    garland(p, (hx1 + 1.2, hy1 + .4, zt + 1.4), (w / 2, y0, Z + 1.9), .5, .35, ("#ffdca0", "#ff9ad0", "#a8ecff"), .055)
    p.cyl((w / 2, y0 + .1, Z), (w / 2, y0 + .1, Z + 2.0), .04, "wood", "#7a4e30", 7)
    vlaggetje(p, hx1 - .1, hy0 + .2, zt + 3.1, 1.8, ("#ffc52e", "#e8362f", "#36a6c8"), 1.1)
    p.put(table(.4), [(w / 2 - 2.6, -d + 1.4, Z)])
    p.put(chair("#ffcf2e"), [(w / 2 - 3.4, -d + 1.4, Z), (w / 2 - 1.8, -d + 1.4, Z)], [PI / 2, -PI / 2])
    plantenbak(p, -w / 2 + .1, -w / 2 + .6, -d + .3, -d + 3.2, Z, .4, rng, "#8a5a38", .5, False, "wood")
    dorpje(p, 1.55, y0 + .5, 0, rng, "#4fa06a", .2, .9)
    kat(p, .1, y0 + .35, .0, "#f0f0f0", 1.15) if False else None
    g.lamp(-.9, y0 + .8, 2.3, 140.)
    g.lamp(T[0], hy1 - .5, zt + 1.6, 120.)
    g.doos(-w / 2, w / 2, -d, y0, Z)
    g.doos(hx0, hx1, hy0, hy0 + .12, zt + 2., zt)
    g.doos(hx0, hx0 + .12, hy0, hy1, zt + 2., zt)
    g.doos(hx0 + 1.75, hx1, hy1 - .12, hy1, zt + .8, zt)
    g.doos(hx1 - .12, hx1, hy0, hy0 + .9, zt + 2., zt)
    g.doos(hx0 - .1, hx1 + 1.3, hy0 - .1, hy1 + .5, zt, zt - .3, True)
    g.doos(hx0, hx1, hy0, hy1, zt + 3.0, zt + 2.0, True)
    g.doos(T[0] - .5, T[0] + .5, T[1] - .5, T[1] + .5, zt + 1.6, Z)
    stoep(g, -6.7, -5.2, -1.25, .35)
    g.deuren = [(-1.517, -1.4, 1.15, 0.), (-5.95, .35, 1.3, 0.)]
    return g.klaar()


def huis6():
    """The tent of wood and glass: a roof down to the ground, all windows in front, a balcony, a round stove pipe."""
    w, d, h = 8.4, 9.6, 8.6
    g = Gebouw("Huis6", w, d, 706)
    p, rng = g.p, g.rng
    rood, hout = "#c8483a", "#a8703c"
    y0 = -1.3
    k_ = h / (w / 2)
    b = lambda z: max(0., (h - z) / k_)
    for s in (-1, 1):
        n = unit(np.array([s * h, 0, w / 2]))
        A, C, B = np.array([s * w / 2, .15, .0]), np.array([0, .15, h]), np.array([0, -d - .3, 0])
        leien(p, A + n * .10, C + n * .10, A + B + n * .10, np.array([0, -d / 2, 1.]), rood, rng, 22, 8)
        p.sweep([A + B / 2 - [0, 0, 0], C + B / 2], rect(-(d + .3) / 2, (d + .3) / 2, -.12, .085), "wood", hout, up=tuple(n), hard=20)
        for y in (.18, -d - .18):
            p.sweep([(A[0], y, A[2]), (C[0], y, C[2] + .1)], rect(-.05, .05, -.18, .18), "paint", WIT, up=(0, 1, 0))
        # a roof window
        for y in (-3.4, -6.6):
            c = np.array([s * b(3.6), y, 3.6]) + n * .14
            q = Part()
            q.box(-.5, .5, -.06, .06, -.7, .7, "paint", WIT, .02)
            ruit(q, -.40, .40, -.6, .6, .075)
            u = unit(C - A)
            zij = np.cross(n, u) * (1)
            p.put(q, [c], R=np.column_stack([np.cross(n, u), n, u]))
    p.cyl((0, .2, h + .15), (0, -d - .2, h + .15), .13, "wood", tone(rood, .8), 8)
    # the glass front, behind a deck
    ho = h - .25
    for z0, z1 in ((.12, 2.35), (2.75, 4.9), (5.1, 7.4)):
        n = max(1, int(2 * b(z0) / 1.25))
        X = np.linspace(-b(z0) + .16, b(z0) - .16, n + 1)
        for a, c in zip(X[:-1], X[1:]):
            if z0 < 1 and a < -.01 and c > -.01 and a > -1.6:
                deur = (a, c)
                continue
            t = np.array([(a + .05, z0), (c - .05, z0), (c - .05, min(z1, h - abs(c) * k_ - .2)), (a + .05, min(z1, h - abs(a) * k_ - .2))])
            t = t[t[:, 1] > z0 - .01]
            if len(t) > 2 and max(t[2:, 1]) > z0 + .3:
                m = Part()
                x0, x1 = a + .05, c - .05
                top = np.minimum(z1, np.array([h - abs(x1) * k_ - .2, h - abs(x0) * k_ - .2]))
                P = np.array([(x0, y0 - .05, z0), (x1, y0 - .05, z0), (x1, y0 - .05, max(z0, top[0])), (x0, y0 - .05, max(z0, top[1]))])
                U = np.array([[(0, 0), (1, 0), (1, (P[2, 2] - z0) / (z1 - z0))], [(0, 0), (1, (P[2, 2] - z0) / (z1 - z0)), (0, (P[3, 2] - z0) / (z1 - z0))]])
                p.add("kamer", P, np.array([(0, 2, 1), (0, 3, 2)]), None, U[:, [0, 2, 1]], rgb(WHITE, float(rng.random())))
            p.box(a - .05, a + .05, y0 - .1, y0 + .06, z0, max(z0 + .1, min(z1, h - abs(a) * k_ - .1)), "wood", hout, .01)
    for z in (.0, 2.35, 4.9, 7.35):
        p.box(-b(z) + .08, b(z) - .08, y0 - .12, y0 + .08, z, z + (.12 if z == 0 else .24), "wood", hout, .015)
    q = Part()
    voordeur(q, 0, deur[1] - deur[0] - .1, .12, 2.35, "#ffc52e", .0, 0., False, False)
    p.put(q, [((deur[0] + deur[1]) / 2, y0 + .0, 0)])
    # the back: boards
    q = Part()
    upright(q, np.array([(-w / 2 + .1, 0), (w / 2 - .1, 0), (0, h - .25)]), [gat(-1.6, -.4, .9, 2.2), gat(.4, 1.6, .9, 2.2), gat(-.5, .5, 3.4, 4.6)], 0, .2, "wood", hout)
    for a in ((-1.6, -.4, .9, 2.2), (.4, 1.6, .9, 2.2), (-.5, .5, 3.4, 4.6)):
        raam(q, *a, -.15, WIT, "stolp", 0., None, None, rng)
    p.put(q, [(0, -d, 0)], PI)
    # balcony on the first floor, a table on the deck
    p.box(-b(2.4) + .2, b(2.4) - .2, y0, -.05, 2.45, 2.6, "wood", "#c89a68", .015)
    leuning(p, [(-b(2.6) + .35, -.14), (b(2.6) - .35, -.14)], 2.6, .9, WIT, stap=.16)
    bloembak(p, -1.6, 1.6, -.08, .16, 3.1, .2, rng, "#c8483a", COLS[0], 1.)
    p.box(-w / 2 + .3, w / 2 - .3, y0, .9, -.05, .12, "wood", "#b8895a", .02)
    for u in np.arange(-w / 2 + .3, w / 2 - .35, .17):
        p.box(u, u + .15, y0 + .1, .92, .12, .14, "wood", tone("#c89a68", 1. + .06 * math.sin(u * 7)), 0)
    p.put(chair("#36a6c8"), [(-2.6, -.2, .14)], .4)
    dorpje(p, 2.9, -.1, .14, rng, "#36a6c8", .22, 1.0)
    dorpje(p, 1.0, -.95, .14, rng, "#c8643a", .16, .7)
    kat(p, -1.0, -.9, .14, "#e8923a", 1.2)
    p.cyl((1.6, -5.2, 4.5), (1.6, -5.2, h + .6), .17, "steel", "#4a5258", 14)
    p.lathe([(.28, 0), (.0, .22), (.0, .24), (.30, .02)], "steel", "#4a5258", 14, (1.6, -5.2, h + .75))
    # wood for the winter
    for k in range(24):
        a, zz = k % 8, k // 8
        p.cyl((-w / 2 + .5 - .0 + a * .0, -2.2 - a * .27, .16 + zz * .25), (-w / 2 + .95, -2.2 - a * .27, .16 + zz * .25), .12, "bark", "#b88a5a", 8) if False else None
    vlaggetje(p, 0, .1, h, 1.6, ("#e8362f", "#ffffff", "#2f64c0"), .9)
    garland(p, (-b(2.4) + .2, .1, 2.45), (b(2.4) - .2, .1, 2.45), .22, .28, ("#ffdca0",), .05)
    g.deuren = [((deur[0] + deur[1]) / 2, .9, 2.4, 0.)]
    g.lamp(0, -.3, 2.2, 170.)
    for z0, z1 in ((0, 1.6), (1.6, 3.4), (3.4, 5.4), (5.4, h)):
        g.doos(-b(z0) * .94, b(z0) * .94, -d, y0, z1, z0 - (.1 if z0 else 0))
    g.doos(-w / 2 + .3, w / 2 - .3, y0, .9, .14, -.5, True)
    g.doos(-b(2.4) + .2, b(2.4) - .2, y0, -.05, 2.6, 2.4, True)
    return g.klaar()


def huis7():
    """The house in the hill: grass over the roof, round doors and round windows, sheep on top, a chimney with a hat."""
    w, d, h = 13.4, 10.4, 5.2
    g = Gebouw("Huis7", w, d, 707)
    p, rng = g.p, g.rng
    muur, hout = "#efdcb4", "#7a5030"
    # the front: a wall under an arch of grass
    lijn_ = lambda x: 1.35 + (h - 1.75) * max(0., 1 - (abs(x) / (w / 2)) ** 2.3) ** .75
    X = np.linspace(-w / 2 + .25, w / 2 - .25, 41)
    o = np.vstack([[(X[0], 0), (X[-1], 0)], [(x, lijn_(x)) for x in X[::-1]]])
    rond_ = [(-1.6, 1.32, 1.18), (2.35, 1.55, .82), (4.55, 1.35, .60), (-4.4, 1.45, .74)]
    upright(p, o, [circle(x, z, r, 30) for x, z, r in rond_], 0, .4, "stuc", muur)
    for i, (x, z, r) in enumerate(rond_):
        c = circle(x, z, r, 34)
        lijn(p, np.vstack([c, c[:1]]), .26 if i == 0 else .18, .26, .10, "wood" if i else "blok", hout if i else "#c8b48c")
        if i:
            p.quad((x, -.24, z), RIGHT, UP, 2 * r, 2 * r, "kamer", (0, 0, 1, 1), rgb(WHITE, float(rng.random())))
            p.box(x - .03, x + .03, -.22, -.12, z - r, z + r, "paint", WIT, .01)
            p.box(x - r, x + r, -.22, -.12, z - .03, z + .03, "paint", WIT, .01)
            bloembak(p, x - r * .9, x + r * .9, .05, .30, z - r - .22, .2, rng, "#5a3d28", COLS[i], 1.)
    x, z, r = rond_[0]
    hal(p, x - r - .12, x + r + .12, .10, z + r + .12, -.40, 1.9, 5, True)            # the round door swings open: Blad5
    deurblad(p, x - r + .02, x + r - .02, z - r + .02, z + r - .02, -.24, "#3f9a5a", 5)
    p.box(x - .85, x + .85, -.2, .62, -.02, .10, "stone", "#c4b89c", .03)
    # the hill
    U, Vv = np.linspace(-1, 1, 37), np.linspace(0, 1, 19)
    P = []
    for u in U:
        rij = []
        for v in Vv:
            y = .34 - (d + .2) * v
            k = 1 - .55 * max(0, (v - .35) / .65) ** 2.2     # lower to the back
            x_ = u * (w / 2) * (1 - .10 * max(0, v - .6))
            zz = (lijn_(abs(u) * (w / 2 - .25)) + .10) * k
            zz *= 1. if v < .96 else .5
            rij.append((x_, y, zz + .10 * math.sin(u * 5 + v * 7) * math.sin(v * 6) * (v > .1)))
        P.append(rij)
    P = np.array(P)
    p.sheet(P, "turf", "#8fc85a", np.stack([P[:, :, 0], P[:, :, 1]], 2) / 2.0, flip=True, two=False)
    for kant, flip in ((0, True), (-1, False)):
        s = np.stack([P[kant], P[kant] * [1, 1, 0]], 1)
        p.sheet(s, "turf", "#7ab84a", np.stack([s[:, :, 1], s[:, :, 2]], 2) / 2., flip=flip, two=True)
    s = np.stack([P[:, -1], P[:, -1] * [1, 1, 0]], 1)
    p.sheet(s, "turf", "#7ab84a", np.stack([s[:, :, 0], s[:, :, 2]], 2) / 2., two=True)
    rand = np.array([(x, .34, lijn_(x) + .06) for x in np.linspace(-w / 2 + .1, w / 2 - .1, 60)])
    for q in rand:                                          # a fringe of grass and flowers that hangs over the front
        groen(p, (q[0] - .22, .12, q[2] - .28), (q[0] + .22, .48, q[2] + .16), 14, rng, .16, LOOF[2])
    bloesem(p, (-w / 2 + 1, .30, 1.6), (w / 2 - 1, .5, 1.7), 0, rng, COLS[0]) if False else None
    hoogte_ = lambda x, y: float((lijn_(min(abs(x), w / 2 - .3)) + .10) * (1 - .55 * max(0, ((.34 - y) / (d + .2) - .35) / .65) ** 2.2))
    for k in range(150):
        x, y = rng.uniform(-w / 2 + .6, w / 2 - .6), rng.uniform(-d + .8, -.2)
        q = hoogte_(x, y)
        bloesem(p, (x - .1, y - .1, q + .06), (x + .1, y + .1, q + .14), 1, rng, COLS[k % 4], 1.6)
        if k % 2:
            groen(p, (x - .15, y - .15, q - .02), (x + .15, y + .15, q + .22), 7, rng, .14, LOOF[2])
    for x, y, a in ((2.4, -3.0, .9), (-3.2, -4.2, -1.2), (.4, -6.2, 2.4)):
        schaap(p, x, y, hoogte_(x, y) - .02, a, 1.05)
    x, y = -4.2, -2.6
    z = hoogte_(x, y)
    p.lathe([(.42, -.4), (.36, .9), (.42, .95), (.42, 1.1), (.28, 1.1), (.26, .8), (0, .8)], "blok", "#c8b48c", 16, (x, y, z), 40)
    for a in np.arange(4) * PI / 2:
        p.cyl((x + .34 * math.cos(a), y + .34 * math.sin(a), z + 1.1), (x + .34 * math.cos(a), y + .34 * math.sin(a), z + 1.4), .035, "paint", IRON, 6)
    p.lathe([(.55, 1.38), (.0, 1.85), (0, 1.8), (.50, 1.36)], "gloss", "#c8573a", 16, (x, y, z), 20)
    # a letter box, a lamp, a wheelbarrow of flowers
    p.pipe(curve([(x_ := rond_[0][0] + 1.55, .02, 2.35), (x_, .35, 2.55), (x_, .55, 2.35)], 8), .02, "paint", IRON, 6)
    p.lathe([(0, -.30), (.09, -.30), (.13, -.05), (.05, .02), (0, .06)], "glow", rgb("#ffdf9f"), 8, (x_, .55, 2.30), hard=20)
    p.lathe([(.05, .02), (.17, -.04), (.17, -.02), (.02, .12)], "paint", IRON, 8, (x_, .55, 2.30), hard=20)
    p.box(5.4, 5.75, .3, .8, .95, 1.25, "gloss", "#e8362f", .04)
    p.cyl((5.57, .55, 0), (5.57, .55, .95), .05, "wood", hout, 7)
    dorpje(p, .1, .5, 0, rng, "#c8643a", .24, .95)
    dorpje(p, -3.1, .5, 0, rng, "#3a6ea5", .2, .8)
    g.lamp(x_, .8, 2.1, 160.)
    g.deuren = [(rond_[0][0], 0, 2.2, 0.)]
    # it can be climbed: he runs up the hill from the side
    for u0, u1 in zip(np.linspace(-w / 2, w / 2, 23)[:-1], np.linspace(-w / 2, w / 2, 23)[1:]):
        for v0, v1 in ((.0, .40), (.40, .62), (.62, .80), (.80, 1.)):
            ya, yb = .2 - d * v1, .2 - d * v0
            g.doos(u0, u1, ya, yb, max(.3, hoogte_((u0 + u1) / 2, (ya + yb) / 2) - .02), 0, True)
    g.grond = [np.array([(-w / 2 + .3, 0), (w / 2 - .3, 0), (w / 2 - .4, -d), (-w / 2 + .4, -d)])]
    return g.klaar()


def huis8():
    """The beach house: on legs, all in the colour of ice cream, a deck with a hammock, boards in a row, a rope ladder and a pole to slide down."""
    w, d, F, H = 10.2, 9.4, 1.25, 2.9
    g = Gebouw("Huis8", w, d, 708)
    p, rng = g.p, g.rng
    col, wit = "#f7a8a0", WIT
    y0 = -2.9
    p.box(-w / 2, w / 2, -d, 0, F - .22, F, "wood", "#a87a50", .02)
    for u in np.arange(-w / 2, w / 2 - .1, .2):
        p.box(u + .008, u + .192, -3.0, .03, F, F + .02, "wood", tone("#d8b080", 1. + .06 * math.sin(u * 8)), 0)
    for x in np.linspace(-w / 2 + .3, w / 2 - .3, 5):
        for y in (-.3, -3.2, -6.2, -d + .3):
            p.cyl((x, y, -DIEP), (x, y, F - .2), .13, "wood", "#7a5a3c", 9)
        if x < w / 2 - 1:
            p.cyl((x, -.3, .1), (x + 2.4, -.3, F - .25), .04, "wood", "#7a5a3c", 5)
    g.voet = None
    rr = latten("stuc", col, met(raamvak("stuc", col, 1.3, .6, 2.2, soort="stolp", lintel=wit, sill=wit, luiken="#4fb8b0", bloem=.7), gaten_van(1.3, .6, 2.2, marge=.14, luik_=.52)))
    kl = latten("stuc", col, met(raamvak("stuc", col, 1.1, .8, 2.1, soort="stolp", lintel=wit, sill=wit, bloem=.3), gaten_van(1.1, .8, 2.1, marge=.14)))
    dd = latten("stuc", col, met(deurvak("stuc", col, "#4fb8b0", 1.2, 2.25, lintel=None), lambda w: [(-.72, .72, 0, 2.35)]))
    o = rechthoek(-w / 2 + .4, w / 2 - .4, y0, -d + .1)
    g.ring(o, F, H, lambda i, L: [rr, (dd, 2.0), rr] if i == 0 else [kl, kl] if i % 2 else [kl, kl, kl])
    hoekstijl(p, o, F, F + H, wit, .11)
    kapdak(p, o[0][0], o[1][0], -d + .1, y0, F + H, 2.7, "x", "leisteen", "#6fc0c0", "stuc", col, .45, .35, wit, None, rng)
    q = Part()
    kapdak(q, -1.75, 1.75, -3., 0, 0, 1.75, "y", "leisteen", "#6fc0c0", "stuc", "#ffe0a8", .32, .3, wit, topraam(1.0, .2, .8, .5, "stolp", wit, None, rng), rng)
    p.put(q, [(0, y0 + .15, F + H - .05)])
    # the roof over the deck, on posts
    X = np.linspace(-w / 2 + .15, w / 2 - .15, 5)
    leien(p, (-w / 2 - .1, .25, F + 2.45), (-w / 2 - .1, y0, F + 2.95), (w / 2 + .1, .25, F + 2.45), np.array([0, y0, 1.]), "#6fc0c0", rng, 7, 9)
    p.box(-w / 2 - .08, w / 2 + .08, y0, .2, F + 2.36, F + 2.45, "wood", "#f4e8d4", 0)
    for x in X:
        p.box(x - .07, x + .07, -.22, -.08, F, F + 2.38, "paint", wit, .015)
    for a, b in ((X[0], X[1]), (X[3], X[4])):
        leuning(p, [(a, -.15), (b, -.15)], F, .85, wit, stap=.16)
    for s in (-1, 1):
        leuning(p, [(s * (w / 2 - .15), -.15), (s * (w / 2 - .15), y0)], F, .85, wit, stap=.16)
    treden(p, X[1] + .15, X[2] - .1, 7, F / 7, .28, 0, "#d8b080", False)
    for k in range(7):
        g.doos(X[1] + .1, X[2] - .05, .28 * k - .3, .28 * (k + 1), F - F / 7 * k, 0, True)
    # the hammock
    A, B = np.array([X[3] + .1, -.4, F + 1.5]), np.array([X[4] - .05, -2.2, F + 1.5])
    G = []
    for t in np.linspace(0, 1, 13):
        c = A + (B - A) * t - [0, 0, .85 * math.sin(PI * t) ** .8]
        zij = np.array([-(B - A)[1], (B - A)[0], 0])
        zij = zij / np.linalg.norm(zij) * .42 * math.sin(PI * min(max(t, .02), .98)) ** .5
        G.append([c + zij * u + [0, 0, .16 * u * u] for u in np.linspace(-1, 1, 7)])
    G = np.array(G)
    for k in range(6):
        p.sheet(G[:, k:k + 2], "fabric", ("#ff7fa8", "#ffd23f", "#4fc0c8", "#ffffff", "#ff8a3d", "#8fc04a")[k], None, two=True)
    # boards against the wall, a towel, a crab
    for k, (c, e) in enumerate((("#ffd23f", "#e8362f"), ("#36a6c8", "#ffffff"), ("#ff7fa8", "#fff6e2"))):
        q = Part()
        ov = np.array([(.27 * math.sin(t), 1.05 - 1.05 * math.cos(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]])
        ov[:, 0] *= np.where(ov[:, 1] > 1.2, .85, 1.)
        upright(q, ov if area(ov) > 0 else ov[::-1], (), .04, .07, "gloss", c)
        q.box(-.03, .03, .035, .045, .1, 2.0, "gloss", e, 0)
        p.put(q, [(-w / 2 + 1.0 + k * .66, y0 + .55, F + .03)], R=rotx(.18))
    p.box(X[3] + .3, X[3] + 1.0, -.2, -.1, F + .30, F + .90, "fabric", "#ffd23f", .02)
    meeuw(p, X[0] + .8, -.15, F + .87, .5, 1.1)
    q = F + .02
    dorpje(p, .95, y0 + .4, q, rng, "#4fb8b0", .2, .9)
    p.put(chair("#ffcf2e"), [(-1.2, -2.2, q)], .4)
    garland(p, (X[0], -.1, F + 2.35), (X[4], -.1, F + 2.35), .25, .4, ("#ffdca0", "#ff9ad0", "#a8ecff"), .055)
    vlaggetje(p, w / 2 - .6, -d + .6, F + H + 1.0, 2.4, ("#4fc0c8", "#ffffff", "#ff7fa8"), 1.1)
    g.lamp(-.9, y0 + 1.1, F + 2.1, 170.)
    g.deuren = [((X[1] + X[2]) / 2, 1.95, 1.8, 0.)]
    g.doos(-w / 2, w / 2, -d, 0., F + .02, 0, True)
    g.doos(-w / 2 + .4, w / 2 - .4, -d + .1, y0, F + H + 1.0, F)
    g.doos(-w / 2 + .4, w / 2 - .4, (y0 - d) / 2 - 1.2, (y0 - d) / 2 + 1.2, F + H + 2.7, F)
    g.doos(-w / 2, w / 2, y0, .1, F + 2.7, F + 2.36, True)
    return g.klaar()


def huis9():
    """The crooked house: three floors that do not lie straight on each other, every window another one, and a giraffe that looks out of the roof."""
    w, d = 8.6, 8.4
    g = Gebouw("Huis9", w, d, 709)
    p, rng = g.p, g.rng
    F_ = [(3.0, 8.0, 7.6, "#ffc94a", 0., 0.), (2.8, 7.0, 6.9, "#ff8f7a", .35, .045), (2.7, 6.2, 6.3, "#6fc4c0", -.30, -.06)]
    z = 0.
    for e, (H, b, t, col, dx, sch) in enumerate(F_):
        k = Gebouw("x", b, t, 900 + e)
        soorten = [raamvak("stuc", col, 1.2, .7, 2.1, soort=s, lintel=WIT, sill=WIT, luiken=l, bloem=.8, hoog=hh) for s, l, hh in (("roeden", "#3f7f9a", 0.), ("stolp", None, .35), ("schuif", "#e8573a", 0.), ("strak", None, 0.))]
        o = rechthoek(-b / 2, b / 2, 0, -t)
        k.ring(o, 0, H, lambda i, L: ([soorten[0], (deurvak("stuc", col, "#e8362f", 1.15, 2.1, 0, -.4, None, .5, None), 2.4), soorten[1]] if e == 0 else [soorten[1], soorten[2]] if e == 1 else [soorten[3], soorten[0]]) if i == 0 else [soorten[(i + e) % 4], soorten[(i + e + 1) % 4]])
        q = k.p
        for maak, ww, hh, _, l in k.vakken.values():
            for v in l:
                r_ = Part()
                maak(r_, ww, hh, rng)
                q.put(r_, [v[:3]], v[3])
        if e == 0:
            g.deuren = [(float(k.deuren[0][0]) + dx, -.3, 1.2, 0.)]
        strook(q, o, [(0, -.12), (.14, -.10), (.18, .04), (.10, .12), (0, .14)], "paint", WIT, z=H)
        hoekstijl(q, o, 0, H, WIT, .10)
        q.box(-b / 2 - .1, b / 2 + .1, -t - .1, .1, H, H + .16, "wood", "#a8703c", .02)
        bak(q)
        p.put(q, [(dx, -.3 - e * .35, z)], R=roty(-sch) @ rotz(sch * .6))
        z += H + .10
    # the hat: a tall roof with a kink, patches of colour, and a hole for the neck
    top = z
    kleur = ("#8a5ac0", "#a070d8", "#7a4ab0", "#b88ae8")
    N, cx, cy = 9, -.3, -4.15
    for i in range(N):
        a, b = i / N, (i + 1) / N
        f = lambda t: 3.65 * (1 - t) ** 1.15 + .12
        sx = lambda t: cx + .9 * t * t
        c0 = [(sx(a) - f(a), cy + f(a)), (sx(a) + f(a), cy + f(a)), (sx(a) + f(a), cy - f(a)), (sx(a) - f(a), cy - f(a))]
        c1 = [(sx(b) - f(b), cy + f(b)), (sx(b) + f(b), cy + f(b)), (sx(b) + f(b), cy - f(b)), (sx(b) - f(b), cy - f(b))]
        z0, z1 = top + 4.6 * a, top + 4.6 * b + .05
        for j in range(4):
            A0, A1, B0, B1 = (np.array(v) for v in (c0[j], c0[(j + 1) % 4], c1[j], c1[(j + 1) % 4]))
            for m in range(4):
                u0, u1 = m / 4, (m + 1) / 4
                P = [(*(A0 + (A1 - A0) * u0), z0), (*(A0 + (A1 - A0) * u1), z0), (*(B0 + (B1 - B0) * u1), z1), (*(B0 + (B1 - B0) * u0), z1)]
                vlak(p, P, np.array([cx, cy, top]), "wood", kleur[int(rng.integers(0, 4))])
            p.box(*sorted((min(c0[j][0], c0[(j + 1) % 4][0]) - .02, max(c0[j][0], c0[(j + 1) % 4][0]) + .02)), *sorted((min(c0[j][1], c0[(j + 1) % 4][1]) - .02, max(c0[j][1], c0[(j + 1) % 4][1]) + .02)), z0 - .05, z0, "wood", "#5a3a7a", 0) if i == 0 else None
    p.ball((cx + .95, cy, top + 4.85), .22, "gloss", "#ffd23f", 16, 10)
    rookschoorsteen(p, cx - 1.7, cy - 1.0, top + .8, top + 4.2, "baksteen", BRICKS["oranje"])
    # the giraffe
    giraf(p, cx + .9, cy + 2.7, top + .7)
    # a ladder, a plank with a bird house, washing
    klimroos(p, -w / 2 + .9, 0, 2.4, rng, COLS[2], 1, 1.2) if False else None
    dorpje(p, -1.2, .15, 0, rng, "#36a6c8", .2, .9)
    dorpje(p, 1.15, .15, 0, rng, "#e8573a", .24, 1.1)
    laarzen(p, .8, .0, .03, "#36a6c8")
    p.lathe([(.35, 0), (.35, .02), (0, .02)], "rubber", "#3a3a40", 18, (3.2, .5, 0))
    g.lamp(0, .5, 2.2, 150.)
    g.grond = [rechthoek(-4.0, 4.0, -.3, -7.9)]
    g.doos(-4.0, 4.0, -7.9, -.3, 3.1)
    g.doos(-3.3, 4.0, -7.8, -.6, 6.0, 3.)
    g.doos(-3.5, 2.9, -7.4, -.9, top + .3, 5.9)
    g.doos(-2.4, 2.2, -6.2, -2.1, top + 2.2, top)
    g.doos(-.9, 1.4, -5.1, -3.2, top + 4.4, top)
    return g.klaar()


def giraf(p, x, y, z):
    """The neck and the head of a giraffe that looks down on whoever stands before the door."""
    vel, vlek = "#f2c25a", "#a8602a"
    p.lathe([(.78, 0), (.78, .10), (.62, .16), (.62, .0)], "wood", "#f7f0e0", 20, (x, y, z), 30)
    l = curve([(x, y - .1, z - .6), (x, y + .05, z + .5), (x + .05, y + .25, z + 1.5), (x, y + .55, z + 2.35)], 20)
    N = len(l)
    dik = np.linspace(.40, .22, N)
    p.sweep(l, circle(0, 0, 1., 14), "fabric", vel, closed=True, scale=dik, up=(1, 0, 0), hard=60)
    rng = np.random.default_rng(77)
    t = np.gradient(l, axis=0)
    for k in range(30):
        i = int(rng.integers(3, N - 1))
        a = rng.uniform(0, 6.28)
        r = dik[i]
        n = unit(t[i])
        u = unit(np.cross(n, [1, 0, 0]))
        v = np.cross(n, u)
        c = l[i] + (u * math.cos(a) + v * math.sin(a)) * (r - .012)
        ell(p, c, (.10, .10, .10), vlek, "fabric", 8, 5)
    for k in range(4, N):                                  # the mane
        n = unit(np.cross(t[k], [1, 0, 0]))
        c = l[k] - n * np.sign(n[1]) * dik[k]
        ell(p, c, (.05, .10, .11), "#8a4a20", "fabric", 7, 5)
    h = np.array([x, y + .62, z + 2.5])
    ell(p, h, (.27, .38, .27), vel, "fabric", 18, 11)
    ell(p, h + [0, .42, -.13], (.20, .30, .17), "#ffe0a0", "fabric", 16, 10)
    p.pipe(curve([h + [-.13, .64, -.15], h + [0, .72, -.21], h + [.13, .64, -.15]], 8), .016, "paint", "#8a3a2a", 5)
    for s in (-1, 1):
        ell(p, h + [s * .20, .20, .09], (.075, .08, .10), "#ffffff", "gloss", 12, 8)
        ell(p, h + [s * .22, .26, .08], (.04, .045, .06), "#1c1612", "gloss", 10, 7)
        ell(p, h + [s * .08, .71, -.07], (.025, .02, .03), "#6a3a1c", "fabric", 7, 5)
        ell(p, h + [s * .36, -.08, .14], (.19, .05, .08), vel, "fabric", 10, 6, R=roty(-s * .35))
        p.cyl(h + [s * .11, -.05, .22], h + [s * .13, -.08, .50], .035, "fabric", vel, 7)
        p.ball(h + [s * .13, -.08, .53], .06, "fabric", "#5a3018", 9, 6)
    # a scarf
    a = l[13]
    p.lathe([(.27, -.10), (.36, -.05), (.36, .08), (.26, .12)], "fabric", "#e8362f", 18, tuple(a), 60)
    p.box(a[0] + .12, a[0] + .30, a[1] + .24, a[1] + .30, a[2] - .72, a[2] - .02, "fabric", "#e8362f", .02)


def huis10():
    """The star house: white walls, a copper dome that is open a little with a telescope in it, a stair round the tower, stars on the shutters."""
    w, d, H, S = 11.0, 9.4, 3.0, 2.8
    g = Gebouw("Huis10", w, d, 710)
    p, rng = g.p, g.rng
    col, blauw = "#f3ead6", "#2f4a7a"
    rr = raamvak("stuc", col, 1.2, .7, 2.2, soort="stolp", lintel=None, sill=ROOM, luiken=blauw, bloem=.8)
    kl = raamvak("stuc", col, 1.0, .9, 2.1, soort="stolp", lintel=None, sill=ROOM, bloem=.3)
    x1 = w / 2 - 3.6
    o = rechthoek(-w / 2, x1 + .6, -.6, -d)
    g.ring(o, 0, H, lambda i, L: [rr, (deurvak("stuc", col, "#ffc52e", 1.15, 2.2, 0., -.45, None, .55, None), 2.6), rr] if i == 0 else [kl, blind("stuc", col), kl])
    q = [(-w / 2, -.6), (x1 + .6, -.6)]
    kapdak(p, o[0][0], o[1][0], -d, -.6, H, 3.2, "x", "dakpan", WHITE, "stuc", col, .45, .35, WIT, None, rng)
    for x in (-w / 2 + 1.8, -w / 2 + 5.0):
        dakkapel(p, x, -1.7, H + .55, 1.35, 1.2, 2.0, rng, "zadel", "dakpan", WHITE, WIT)
    # the tower
    R, m = 2.05, (w / 2 - 2.05, -2.55)
    top = 6.6
    N = 40
    p.lathe([(R, 0), (R, .5)], "blok", "#c4b48e", N, (*m, 0), 60)
    c = np.array([(m[0] + R * math.sin(t), m[1] + R * math.cos(t)) for t in np.linspace(0, 2 * PI, N + 1)])
    p.lathe([(R + .0, .5), (R + .0, top)], "stuc", col, N, (*m, 0), 60)
    p.lathe([(R + .08, .38), (R + .10, .5), (R + .0, .56)], "stone", ROOM, N, (*m, 0), 60)
    for k, (t, z) in enumerate(((.0, 1.2), (.9, 2.6), (-.9, 3.6), (.15, 4.4))):
        q = Part()
        c_ = circle(0, 0, .46, 24)
        lijn(q, np.vstack([c_, c_[:1]]), .14, .14, .09, "paint", WIT)
        q.quad((0, .03, 0), RIGHT, UP, .92, .92, "kamer", (0, 0, 1, 1), rgb(WHITE, float(rng.random())))
        q.box(-.02, .02, .03, .07, -.46, .46, "paint", WIT, 0)
        q.box(-.46, .46, .03, .07, -.02, .02, "paint", WIT, 0)
        p.put(q, [(m[0] + R * math.sin(t), m[1] + R * math.cos(t), z)], -t)
    # stars of brass on the tower
    for k in range(16):
        t, z, r = rng.uniform(-1.9, 1.7), rng.uniform(1.6, 6.0), rng.uniform(.10, .22)
        q = Part()
        st = np.array([(r * (1 if i % 2 == 0 else .42) * math.sin(i * PI / 5), r * (1 if i % 2 == 0 else .42) * math.cos(i * PI / 5)) for i in range(10)])
        upright(q, st if area(st) > 0 else st[::-1], (), .06, .05, "glowpaint", rgb("#ffe08a", .7))
        p.put(q, [(m[0] + R * math.sin(t), m[1] + R * math.cos(t), z)], -t)
    # a balcony round the top, and the dome
    p.lathe([(R, -.3), (R + .75, -.06), (R + .80, .0), (R + .80, .10), (0, .10)], "stone", ROOM, N, (*m, top), 40)
    a = np.linspace(0, 2 * PI, 33)[:-1]
    leuning(p, np.column_stack([m[0] + (R + .68) * np.sin(a), m[1] + (R + .68) * np.cos(a)]), top + .10, .85, blauw, True, .2)
    p.lathe([(R - .1, .1), (R - .1, 1.0), (R, 1.0), (R, 1.14)], "stuc", col, N, (*m, top), 40)
    open_ = .30                                            # half the slot of the dome, in radians
    D = np.linspace(0, PI / 2, 12)
    for a0, a1 in ((open_, 2 * PI - open_),):
        A = np.linspace(a0, a1, 40)
        P = np.array([[(m[0] + R * math.cos(e) * math.sin(b), m[1] + R * math.cos(e) * math.cos(b), top + 1.12 + R * math.sin(e)) for e in D] for b in A])
        p.sheet(P, "gloss", COPPER, None, two=True)
        for b in A[::4]:
            p.pipe([(m[0] + (R + .01) * math.cos(e) * math.sin(b), m[1] + (R + .01) * math.cos(e) * math.cos(b), top + 1.12 + (R + .01) * math.sin(e)) for e in D], .03, "gloss", tone(COPPER, .85), 5)
    p.pipe([(m[0] + R * math.cos(t), m[1] + R * math.sin(t), top + 1.12) for t in np.linspace(0, 2 * PI, 41)], .07, "gloss", tone(COPPER, .8), 7)
    p.cyl((m[0], m[1], top + .1), (m[0], m[1], top + 1.25), .16, "steel", "#8a9298", 12)
    A, B = np.array([m[0], m[1] - .5, top + 1.2]), np.array([m[0], m[1] + 1.9, top + 2.75])
    p.cyl(A, A + (B - A) * .62, .24, "gloss", "#f4f2ea", 20)
    p.cyl(A + (B - A) * .58, B, .30, "gloss", "#f4f2ea", 20)
    for t in (.0, .30, .58, .97):
        c = A + (B - A) * t
        p.cyl(c, c + unit(B - A) * .10, .33 if t > .5 else .27, "gloss", GOLD, 20)
    p.cyl(B - unit(B - A) * .02, B + unit(B - A) * .02, .27, "darkglass", "#3a6a9a", 20)
    p.box(m[0] - 1.6, m[0] + 1.6, m[1] - 1.6, m[1] - 1.5, top + .1, top + 1.0, "glow", rgb("#ffb070", .1), 0)
    # beside the door
    klimroos(p, -w / 2 + .5, -.55, 2.5, rng, COLS[2], 1, 1.5)
    dorpje(p, -1.0, -.15, 0, rng, blauw, .22, .95)
    kat(p, -2.75, -.2, 0, "#3a3a44", 1.25)
    schoorsteen(p, -w / 2 + 1.3, -d + 2.4, H + 1.2, H + 3.9, "blok", "#c4b48e", .7, .6, 2)
    g.lamp(-1.7, .3, 2.2, 150.)
    g.lamp(m[0], m[1] + .5, top + 1.7, 160., "#ffc890")
    g.grond = [np.array(o)]
    voet(g, np.array([(m[0] + R * math.sin(t), m[1] + R * math.cos(t)) for t in np.linspace(0, 2 * PI, 9)[:-1]]), "steen", None)
    g.doos(-w / 2, x1 + .6, -d, -.6, H + 1.0)
    g.doos(-w / 2, x1 + .6, (-d - .6) / 2 - 1.4, (-d - .6) / 2 + 1.4, H + 3.2)
    g.doos(m[0] - R * .82, m[0] + R * .82, m[1] - R * .82, m[1] + R * .82, top + .1)
    g.doos(m[0] - R * .7, m[0] + R * .7, m[1] - R * .7, m[1] + R * .7, top + 2.7, top)
    return g.klaar()


def huis11():
    """Two under one roof, of the nineteen thirties: warm brick, round bays with stained glass, a deep roof, two different front doors."""
    w, d, H, S = 13.6, 9.2, 3.05, 2.85
    g = Gebouw("Huis11", w, d, 711)
    p, rng = g.p, g.rng
    col, wit = BRICKS["oranje"], WIT
    r = raamvak("baksteen", col, 1.9, .75, 2.35, n=1, soort="stolp", lintel="#e8dcc0", sill="#4a4038", bloem=.6)
    kl = raamvak("baksteen", col, 1.0, .85, 2.25, soort="stolp", lintel="#e8dcc0", sill="#4a4038", bloem=.4)
    b = blind("baksteen", col)
    portiek = lambda c: deurvak("baksteen", col, c, 1.15, 2.15, 0., -.4, None, .56, None)
    o = blokvorm(w, d)
    g.ring(o, 0, H, lambda i, L: [(portiek("#2f6f5a"), 2.3), (b, 3.3), (b, 1.2), (b, 1.2), (b, 3.3), (portiek("#c8362f"), 2.3)] if i == 0 else [kl, b, kl] if i % 2 else [r, kl, kl, r])
    g.ring(o, H, S, lambda i, L: [(kl, 2.3), (b, 3.3), (kl, 1.2), (kl, 1.2), (b, 3.3), (kl, 2.3)] if i == 0 else [kl, b, kl] if i % 2 else [r, kl, kl, r])
    # the bays: half round, over two floors, with coloured glass on top
    for s in (-1, 1):
        x = s * 2.85
        R = 1.5
        n = 7
        A = np.linspace(-PI / 2 * .92, PI / 2 * .92, n + 1)
        for z0, h in ((0., H), (H, S)):
            for a0, a1 in zip(A[:-1], A[1:]):
                q = Part()
                hb = R * math.tan((a1 - a0) / 2) + .01
                t = (a0 + a1) / 2
                upright(q, rect(-hb, hb, 0, .75), (), 0, .16, "baksteen", col)
                upright(q, rect(-hb, hb, 2.42, h), (), 0, .16, "paint", wit)
                q.box(-hb, hb, -.12, .07, .74, .84, "paint", wit, .01)
                ruit(q, -hb + .03, hb - .03, .84, 1.86, -.05)
                glasc = ("#ff8a6a", "#ffd23f", "#6fc4c0", "#8fc04a", "#ff9ad0", "#6fa8e8")
                for j in range(3):
                    u0, u1 = -hb + .05 + (2 * hb - .1) * j / 3, -hb + .05 + (2 * hb - .1) * (j + 1) / 3
                    q.box(u0 + .01, u1 - .01, -.07, -.045, 1.94, 2.38, "glow", rgb(tone(glasc[int(rng.integers(0, 6))], .85), .15), 0)
                q.box(-hb, hb, -.09, .03, 1.86, 1.93, "paint", wit, 0)
                q.box(-hb, hb, -.09, .05, 2.38, 2.46, "paint", wit, 0)
                for e in (-1, 1):
                    q.box(e * hb - .045, e * hb + .045, -.09, .04, .8, 2.45, "paint", wit, .008)
                p.put(q, [(x + R * math.sin(t) * .98, -.35 + R * math.cos(t), z0)], -t)
        v = np.vstack([[(x + (R + .18) * math.sin(t), -.35 + (R + .18) * math.cos(t)) for t in np.linspace(-PI / 2, PI / 2, 17)]])
        p.prism(v, H - .12, H + .04, "paint", wit)
        p.prism(v, H + S - .14, H + S + .02, "paint", wit)
        g.doos(x - 1.3, x + 1.3, 0, .85, H + S)
        g.doos(x - .8, x + .8, .8, 1.15, H + S)
    # a deep roof, hipped, with a high middle and flared eaves
    schilddak(p, o, H + S, 4.0, .75, "dakpan", WHITE, 2.6)
    for s in (-1, 1):
        dakkapel(p, s * 2.85, -1.0, H + S + .55, 2.0, 1.35, 2.3, rng, "plat", "dakpan", WHITE, wit)
        rookschoorsteen(p, s * 2.6, -d / 2, H + S + 2.8, H + S + 4.9, "baksteen", col)
    # canopies over the doors, a low wall of flowers between
    for s, c in ((-1, "#2f6f5a"), (1, "#c8362f")):
        x = s * (w / 2 - 1.15)
        p.box(x - 1.1, x + 1.1, -.1, 1.0, 2.45, 2.58, "paint", wit, .02)
        p.box(x + s * .95 - .07, x + s * .95 + .07, .78, .92, 0, 2.45, "wood", c, .02)
        dorpje(p, x - s * .85, .5, 0, rng, c, .2, .9)
        g.lamp(x, .8, 2.2, 130.)
        words(p, "1" if s < 0 else "3", x - s * .85, .03, 1.75, .30, wit, .04, mat="paint") if False else None
        g.doos(x + s * .95 - .1, x + s * .95 + .1, .75, .95, 2.5)
    p.put(diensten_fiets("#36a6c8"), [(w / 2 - 2.65, .55, 0)], .1)
    kat(p, -w / 2 + .4, .4, 0, "#e8923a", 1.15)
    mens(p, 2.85, .72, H + .86, rng, True, .95) if False else None
    g.doos(-w / 2, w / 2, -d, 0, H + S + .8)
    g.doos(-w / 2 + 2, w / 2 - 2, -d + 2, -2, H + S + 2.6)
    g.doos(-2.8, 2.8, -d / 2 - .8, -d / 2 + .8, H + S + 4.0)
    return g.klaar()


def diensten_fiets(col):
    from diensten import fiets
    return fiets(col)


def huis12():
    """The bungalow with wings: a roof that folds up like a butterfly, stone and glass, a camper van under the carport, boards on its roof."""
    w, d, H = 13.6, 8.6, 2.7
    g = Gebouw("Huis12", w, d, 712)
    p, rng = g.p, g.rng
    steen, hout, wit = "#cdb890", "#c08a58", "#f6f1e4"
    x_ = -w / 2 + 4.4                                       # the carport lies left of this
    glas = raamvak("stuc", wit, 2.3, .06, 2.35, n=1, soort="strak", lintel=None, sill=None, frame="#4a3a2c", kans=.9)
    kl = raamvak("blok", steen, 1.0, 1.0, 2.2, soort="strak", lintel=None, sill=None, frame="#4a3a2c", kans=.5)
    y0 = -.9
    o = rechthoek(x_, w / 2, y0, -d)
    g.ring(o, 0, H, lambda i, L: [(blind("blok", steen), 1.1), glas, (deurvak("stuc", wit, "#ff7a4a", 1.15, 2.3, lintel=None), 1.7), glas] if i == 0 else [kl, blind("blok", steen), kl])
    # the wings: two slopes that meet over the door
    xm, xl, xr = x_ + 2.0, -w / 2 - .3, w / 2 + .5
    hoog = lambda x: H + .12 + abs(x - xm) * .20
    for a, b in ((xl, xm), (xm, xr)):
        P = [(a, .75, hoog(a)), (b, .75, hoog(b)), (b, -d - .5, hoog(b)), (a, -d - .5, hoog(a))]
        p.sweep([(a, (.25 - d) / 2, hoog(a) + .10), (b, (.25 - d) / 2, hoog(b) + .10)], rect(-(d + 1.25) / 2, (d + 1.25) / 2, -.12, .12), "paint", wit, up=(0, 0, 1), hard=20)
        p.sweep([(a, (.25 - d) / 2, hoog(a) - .06), (b, (.25 - d) / 2, hoog(b) - .06)], rect(-(d + 1.1) / 2, (d + 1.1) / 2, -.04, .03), "wood", hout, up=(0, 0, 1), hard=20)
    for y in np.arange(-d + .2, .5, 1.25):                   # beams that stick out
        for a, b in ((xl - .12, xm), (xm, xr + .12)):
            p.sweep([(a, y, hoog(a) - .2), (b, y, hoog(b) - .2)], rect(-.06, .06, -.10, .10), "wood", "#7a5030", up=(0, 0, 1))
    # glass between wall and wing
    for y in (y0 - .05, -d + .05):
        n = 9
        X = np.linspace(x_ + .1, w / 2 - .1, n + 1)
        for a, b in zip(X[:-1], X[1:]):
            P = np.array([(a, y, H), (b, y, H), (b, y, hoog(b) - .1), (a, y, hoog(a) - .1)])
            T = np.array([(0, 2, 1), (0, 3, 2)]) if y > -d / 2 else np.array([(0, 1, 2), (0, 2, 3)])
            p.add("darkglass", P, T, None, None, rgb("#7fb4c4"))
            p.box(b - .03, b + .03, y - .05, y + .06, H, hoog(b) - .08, "wood", hout, 0)
    p.box(x_, w / 2, y0 - .16, y0 + .05, H - .05, H + .05, "wood", hout, .01)
    for x, s in ((w / 2, 1), (x_, -1)):
        p.box(*sorted((x, x - s * .25)), -d, y0, H, hoog(x) - .1, "blok", steen, 0)
    # the carport: posts, a van, boards
    for x, y in ((-w / 2 + .15, .3), (-w / 2 + .15, -d + .3), (-w / 2 + .15, -d / 2)):
        p.box(x - .09, x + .09, y - .09, y + .09, 0, hoog(x) - .25, "wood", "#7a5030", .015)
    p.box(-w / 2, x_, -d, .3, -.02, .03, "concrete", "#c4c0b4", 0)
    p.box(-w / 2 + .1, x_, -d - .05, -d + .05, 0, 2.2, "wood", hout, 0)
    busje(p, -w / 2 + 2.25, -3.3, .03, "#4fc0c8", "#fdf6e4")
    p.put(diensten_fiets("#e8362f"), [(-w / 2 + .55, -d + 1.6, .03)], PI / 2)
    # in front: a desert of plants, a bench, a round lamp
    p.box(1.2, w / 2, .15, .85, 0, .42, "blok", steen, .03) if False else None
    plantenbak(p, x_ + 4.9, w / 2 - .2, y0 + .35, y0 + 1.0, 0, .42, rng, "#cdb890", .5, False, "blok")
    g.doos(x_ + 4.9, w / 2 - .2, y0, y0 + 1.0, .42, 0, True)
    dorpje(p, x_ + .55, y0 + .5, 0, rng, "#ff7a4a", .26, 1.2, False)
    for k in range(3):
        p.ball((x_ + 5.3 + k * 1.0, y0 + .2, 2.0 + .0 * k), .0001, "paint", wit, 4, 3) if False else None
    ell(p, (x_ + 3.65 - 1.0, y0 + .45, H - .35), (.16, .16, .16), rgb("#ffe6b0"), "glow", 14, 8)
    p.cyl((x_ + 2.65, y0 + .45, H - .2), (x_ + 2.65, y0 + .45, hoog(x_ + 2.65) - .1), .012, "paint", IRON, 5)
    p.box(w / 2 - 2.6, w / 2 - 1.6, -d + 1.6, -d + 2.4, H + .3, H + 2.3, "blok", steen, .02)
    g.deuren = [(x_ + 3.9, y0, 1.6, 0.)] if False else g.deuren
    g.grond = [rechthoek(-w / 2, w / 2, .3, -d)]
    g.lamp(x_ + 2.65, y0 + .9, 2.2, 170.)
    g.lamp(-w / 2 + 2.2, -1.0, 2.3, 130.)
    g.doos(x_, w / 2, -d, y0, H)
    g.doos(-w / 2, x_, -d - .1, -d + .1, 2.2)
    g.doos(-w / 2, -w / 2 + .3, .15, .45, 3.)
    for a, b in zip(np.linspace(xl, xr, 10)[:-1], np.linspace(xl, xr, 10)[1:]):
        g.doos(a, b, -d - .5, .75, hoog((a + b) / 2) + .22, hoog((a + b) / 2) - .1, True)
    g.doos(-w / 2 + 1.35, -w / 2 + 3.15, -5.3, -1.3, 2.05)
    return g.klaar()


def busje(p, x, y, z, col, licht):
    """A round camper van, nose to the street, with boards on the roof."""
    q = Part()
    prof = lambda t: (1 - abs(t) ** 7) ** .25
    Y = np.linspace(-1, 1, 21)
    for z0, z1, c, m, g_ in ((.32, 1.05, col, "gloss", 0.), (1.05, 1.98, licht, "gloss", .13)):
        for s in (-1, 1):
            P = np.array([[(s * (.90 * (.55 + .45 * prof(t)) - g_ * u), t * (2.12 - g_ * 1.6 * u * (t > 0)), z0 + (z1 - z0) * u) for u in np.linspace(0, 1, 5)] for t in Y])
            q.sheet(P, m, c, None, two=True)
        for e in (-1, 1):
            k = .55 * .90
            P = np.array([[(v * (k - g_ * u), e * (2.12 - g_ * 1.6 * u * (e > 0)), z0 + (z1 - z0) * u) for u in np.linspace(0, 1, 5)] for v in np.linspace(-1, 1, 5)])
            q.sheet(P, m, c, None, two=True)
    o = np.array([((.90 * (.55 + .45 * prof(t)) - .13), t * (2.12 - .2 * (t > 0))) for t in Y] + [(-(.90 * (.55 + .45 * prof(t)) - .13), t * (2.12 - .2 * (t > 0))) for t in Y[::-1]])
    q.prism(o, 1.95, 2.06, "gloss", licht)
    q.box(-.8, .8, -1.9, 1.9, .25, .5, "rubber", "#2a2c30", .03)
    for s in (-1, 1):
        for a, b in ((-1.65, -.75), (-.6, .3), (.45, 1.35)):
            q.box(*sorted((s * .81, s * .86)), a, b, 1.22, 1.72, "darkglass", "#5f8a98", .02)
        for yy in (-1.25, 1.25):
            q.cyl((s * .62, yy, .33), (s * .90, yy, .33), .33, "rubber", "#1c1e22", 18)
            q.cyl((s * .86, yy, .33), (s * .92, yy, .33), .17, "steel", "#eceff0", 14)
        ell(q, (s * .42, 2.10, .82), (.15, .06, .15), rgb("#fff4d0", .3), "glow", 14, 8)
        q.box(*sorted((s * .04, s * .43)), 1.93, 2.0, 1.22, 1.76, "darkglass", "#5f8a98", .02)
    q.box(-.55, .55, 2.12, 2.2, .36, .50, "gloss", licht, .03)
    for k, c in enumerate(("#ffd23f", "#ff7fa8", "#e8573a")):
        ov = np.array([(.24 * math.sin(t) + (k - 1) * .52, -1.15 * math.cos(t)) for t in np.linspace(0, 2 * PI, 23)[:-1]])
        q.prism(ov if area(ov) > 0 else ov[::-1], 2.2, 2.27, "gloss", c)
    for yy in (-.7, .7):
        q.box(-.8, .8, yy - .03, yy + .03, 2.14, 2.2, "steel", "#cfd6da", .01)
    p.put(q, [(x, y, z)])


def lijst():
    return [("Huis%d" % (k + 1), f) for k, f in enumerate((huis1, huis2, huis3, huis4, huis5, huis6, huis7, huis8, huis9, huis10, huis11, huis12))]
