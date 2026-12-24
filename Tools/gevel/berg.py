"""The old city on its hillside: plaster houses of every colour with tiled eaves, warehouses on the harbour cove, houses that climb a
slope in terraces with stairs beside them, and corner houses for corners that are not square."""
from bouw import *
from huizen_ import zijkant, topgevel, lantaarn_, vensters, treden
from woningen import lampje, nummer

D = 8.4
WIT, ROOM = "#fbf6ea", "#f2e6cd"
LUIK = ("#2f6f62", "#3f7fa8", "#8a4a32", "#5a7a3a", "#c8573a", "#2f4f7a")
PAARS = ("#c83f9a", "#e05ab0", "#a83fc0")


def dwarsdak(p, w, d, z, h, uit=.55, mat="dakpan", muur="stuc", col=WIT, y0=0., x=0., nok=None):
    """A roof with its ridge along the street: tiled eaves on beams over the pavement, plaster gables at the sides."""
    a, b = y0 + uit, y0 - d - .30
    m = y0 - d / 2 if nok is None else nok
    dz = h * uit / (y0 - m)                                 # how much lower the eave lies than the wall
    top = z + h
    for y1, z1 in ((a, z - dz), (b, z - h * .30 / (m - y0 + d))):
        s = np.array([[x, y1, z1], [x, m, top]])
        l = np.linalg.norm(s[1] - s[0])
        n = np.array([0, (top - z1) * (1 if y1 > m else -1), abs(y1 - m)]) / l
        q = [s[0] + n * .02 + [-w / 2, 0, 0], s[0] + n * .02 + [w / 2, 0, 0], s[1] + n * .02 + [w / 2, 0, 0], s[1] + n * .02 + [-w / 2, 0, 0]]
        vlak(p, q, np.array([x, m, z - 2]), mat, WHITE)
        p.sweep([s[0] - n * .06, s[1] - n * .06], rect(-.055, .055, -w / 2, w / 2) if False else rect(-w / 2, w / 2, -.055, .055), "wood", "#7a5434", up=tuple(n), hard=20)
    p.cyl((x - w / 2, m, top + .02), (x + w / 2, m, top + .02), .13, mat, WHITE, 8)
    k = max(3, int(w / .62))
    for u in (np.arange(k) + .5) / k:                      # the beams under the eaves
        X = x - w / 2 + w * u
        p.box(X - .06, X + .06, y0 - .1, a - .12, z - dz - .19 + .0, z - dz - .04, "wood", "#5f3f26", .01)
    for s in (-1, 1):
        o = np.array([(y0, z - .3), (m, z - .3), (y0 - d, z - .3), (y0 - d, z), (m, top - .06), (y0, z)])
        q = Part()
        t = np.array([(0, 1, 4), (0, 4, 5), (1, 2, 3), (1, 3, 4)])
        P = np.array([(x + s * (w / 2 - .015), y, zz) for y, zz in o])
        f = np.cross(P[1] - P[0], P[4] - P[0])
        p.add(muur, P, t if f[0] * s > 0 else t[:, ::-1], None, None, rgb(col))
    # a gutter with its pipe
    p.pipe([(x - w / 2, a + .04, z - dz - .02), (x + w / 2, a + .04, z - dz - .02)], .065, "gloss", "#b87a4a", 8)
    p.pipe(curve([(x + w / 2 - .22, a + .02, z - dz - .05), (x + w / 2 - .22, y0 + .16, z - dz - .55), (x + w / 2 - .22, y0 + .08, z - dz - .9), (x + w / 2 - .22, y0 + .08, .15)], 14), .045, "gloss", "#b87a4a", 7)


def boogdeur(p, x, b, z1, col, rand=ROOM, dorpel=.14, glas=False):
    """A round-topped door in a rim of cut stone. Its opening is gat(x-b/2, x+b/2, dorpel, z1, b/2)."""
    n = soort_(col, x)
    hal(p, x - b / 2 - .06, x + b / 2 + .06, dorpel, z1 + b * .5 + .03, -.345, 1.7, n)
    deurblad(p, x - b / 2 - .02, x + b / 2 + .02, dorpel + .012, z1 + b * .5 + .012, -.375, col, 2)
    q = [(x - b / 2 - .12, dorpel)] + boog(x - b / 2 - .12, x + b / 2 + .12, z1, b / 2 + .12, 16) + [(x + b / 2 + .12, dorpel)]
    lijn(p, q, .24, .20, .055, "stone", rand)
    p.add("stone", *wig(x, .13, .19, z1 + b / 2 - .04, z1 + b / 2 + .36, -.1, .10), None, None, rgb(rand))
    p.box(x - b / 2 - .2, x + b / 2 + .2, -.3, .34, 0, dorpel, "stone", "#c4bcae", .02)


def dorpje(p, x, y, z, rng, col="#c8643a", r=.2, h=.9, bloem=True):
    """A pot with a plant."""
    p.lathe([(0, 0), (r * .7, 0), (r, r * 1.5), (r * 1.1, r * 1.5), (r * 1.1, r * 1.8), (r * .85, r * 1.8), (0, r * 1.6)], "gloss", col, 14, (x, y, z))
    groen(p, (x - r * 1.5, y - r * 1.3, z + r * 1.6), (x + r * 1.5, y + r * 1.3, z + h), 70, rng, .16)
    if bloem:
        bloesem(p, (x - r * 1.3, y - r * .8, z + h * .55), (x + r * 1.3, y + r * 1.3, z + h), 9, rng, COLS[rng.integers(0, 4)], 1.4)


def bougain(p, x, z0, z1, rng, over=2.0, side=1, cols=PAARS):
    """A bougainvillea: a crooked stem and clouds of purple."""
    l = curve([(x, .10, z0), (x - side * .15, .14, z0 + (z1 - z0) * .4), (x + side * .1, .14, z1 - .5), (x + side * over * .5, .16, z1), (x + side * over, .14, z1 - .25)], 26)
    p.pipe(l, .035, "bark", "#6b4a30", 6)
    for q in l[6:]:
        r = .34 + .16 * rng.random()
        groen(p, (q[0] - r, .03, q[2] - r), (q[0] + r, .34, q[2] + r), 26, rng, .13)
        bloesem(p, (q[0] - r, .10, q[2] - r * 1.1), (q[0] + r, .40, q[2] + r), 13, rng, cols, 1.7)


def pergola(p, x0, x1, y0, y1, z, rng, h=2.35, bloei=PAARS):
    """Posts and beams with a vine over them, a table and lights under it."""
    for x in (x0, x1):
        for y in (y0, y1):
            p.box(x - .07, x + .07, y - .07, y + .07, z, z + h, "wood", "#8a6040", .015)
        p.box(x - .06, x + .06, y0 - .3, y1 + .3, z + h, z + h + .14, "wood", "#8a6040", .01)
    for x in np.linspace(x0 - .25, x1 + .25, max(4, int((x1 - x0) / .55))):
        p.box(x - .035, x + .035, y0 - .35, y1 + .35, z + h + .14, z + h + .24, "wood", "#9a6f4a", 0)
    groen(p, (x0 - .2, y0 - .2, z + h + .15), (x1 + .2, y1 + .3, z + h + .5), int(110 * (x1 - x0) * (y1 - y0)), rng, .2, droop=.3)
    bloesem(p, (x0, y1 - .1, z + h - .35), (x1, y1 + .42, z + h + .35), int(26 * (x1 - x0)), rng, bloei, 1.7)
    bloesem(p, (x0, y0, z + h + .3), (x1, y1, z + h + .55), int(9 * (x1 - x0) * (y1 - y0)), rng, bloei, 1.7)
    garland(p, (x0, y1, z + h - .08), (x1, y1, z + h - .08), .35, .16, ("#ffdca0", "#ffb0d0", "#a8ecff"), .05)
    m = ((x0 + x1) / 2, (y0 + y1) / 2)
    p.put(table(.45), [(*m, z)])
    c = ("#36a6c8", "#ffcf2e", "#ffffff", "#e8573a")[rng.integers(0, 4)]
    p.put(chair(c), [(m[0] - .85, m[1], z), (m[0] + .85, m[1], z), (m[0], m[1] - .85, z)], [PI / 2, -PI / 2, PI])


def flank(g, w, d, h, col, mat="stuc", ramen=True, y0=-.34, x=0., z=0., achter=True):
    """The sides, blind below and with a small window above, and the back with windows."""
    n = max(1, int(round(h / 3.1)))
    sh = h / n
    hoog = raamvak(mat, col, 1.0, .85, 2.15, soort="stolp", lintel=ROOM, sill=ROOM, kans=.6, bloem=.7)
    dicht = blind(mat, col)
    for k in range(n):
        for a, b in (((x + w / 2, y0), (x + w / 2, -d)), ((x - w / 2, -d), (x - w / 2, y0))):
            g.wand(a, b, z + k * sh, sh, [dicht, hoog, dicht] if ramen and k == n - 1 and sh > 2.4 else [dicht])
        if achter:
            g.wand((x + w / 2, -d), (x - w / 2, -d), z + k * sh, sh, [raamvak(mat, col, 1.0, .9, min(2.3, sh - .3), lintel=None, sill=ROOM, kans=.3)] * max(2, int(w / 2.6)))


def berg(naam, w, seed, col, begane, lagen, dakh, luik=LUIK[0], trim=ROOM, H=3.45, S=3.05, dak=True, extra=None):
    """A hillside house. begane(g, p, rng, w, H): draws the ground floor; lagen: the storeys above it, each a list of bays."""
    g = Gebouw(naam, w, D, seed)
    p, rng = g.p, g.rng
    begane(g, p, rng, w, H)
    z = H
    for r in lagen:
        g.wand((-w / 2, 0), (w / 2, 0), z, S, r)
        strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.07, 0), (.09, .11), (0, .15)], "stone", trim, False, z=z - .08)
        z += S
    p.box(-w / 2, w / 2, -.1, .06, 0, .42, "stone", "#b8ad98", .02)
    flank(g, w, D, z, col)
    if dak:
        dwarsdak(p, w, D, z, dakh, col=col)
        g.doos(-w / 2, w / 2, -D, 0, z + dakh * .55)
        g.doos(-w / 2, w / 2, -D / 2 - 1.6, -D / 2 + 1.6, z + dakh)
        schoorsteen(p, w * .28, -D * .66, z + dakh * .3, z + dakh + .75, "stuc", col, .7, .55, 2)
    if extra:
        extra(g, p, rng, z)
    return g.klaar()


def ramen_(col, luik, b=1.0, bloem=.6, n=1, hoog=0., soort="stolp"):
    return raamvak("stuc", col, b, .75, 2.35 if not hoog else 1.92, n=n, soort=soort, hoog=hoog, lintel=ROOM if not luik else None, sill=ROOM, luiken=luik, bloem=bloem, frame=WIT)


def balk(col, b=1.3, hekcol=IRON, bloem=.9):
    return balkon("stuc", col, .85, "hek", b, WIT, 2.4, ROOM, ROOM, hekcol, .55, bloem, "stolp", True)


def berg1():
    col, l = "#f0b45a", LUIK[0]

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-1.85, -.65, .14, 2.05, .60), gat(.35, 1.95, .9, 2.55)])
        boogdeur(p, -1.25, 1.2, 2.05, l)
        raam(p, .35, 1.95, .9, 2.55, frame=WIT, soort="stolp", sill=ROOM, rng=rng, kans=1.)
        luik(p, .35, 1.95, .88, 2.57, l, .48)
        bloembak(p, .3, 2.0, .12, .36, .74, .2, rng, "#7a4a2a", COLS[0], 1.)
        lampje(p, -.28, 2.1)
        nummer(p, -.30, 1.55, "7")
        g.lamp(-.3, .5, 2.2, 150.)
    return berg("Berg1", 5.6, 201, col, onder, [[ramen_(col, l), balk(col)]], 1.7,
                extra=lambda g, p, rng, z: (bougain(p, 2.45, .1, z - 1.2, rng, 1.6, -1)))


def berg2():
    col, l = "#d8705a", LUIK[1]

    def onder(g, p, rng, w, H):
        # two arches with a little arcade behind them: a chair, a table, a door
        b = 2.1
        xs = (-1.45, 1.45)
        slab(p, w, H, "stuc", col, [gat(x - b / 2, x + b / 2, .02, 1.95, b / 2 * .9) for x in xs])
        for x in xs:
            lijn(p, [(x - b / 2 - .1, .02)] + boog(x - b / 2 - .1, x + b / 2 + .1, 1.95, b / 2 * .9 + .1, 16) + [(x + b / 2 + .1, .02)], .2, .2, .05, "stone", ROOM)
        for s in (-1, 1):
            p.box(s * (w / 2 - .34), s * (w / 2 - .2), -1.7, -.3, 0, H, "stuc", tone(col, 1.1), 0)
        p.box(-w / 2 + .3, w / 2 - .3, -1.65, -.3, H - .3, H - .1, "paint", WIT, 0)
        p.box(-w / 2 + .3, w / 2 - .3, -1.7, .0, -.02, .02, "stone", "#d2b894", 0)
        q = Part()
        slab(q, w - .6, H, "stuc", tone(col, 1.15), [gat(xs[0] - .55, xs[0] + .55, .04, 1.8, .55)], dik=.16)
        boogdeur(q, xs[0], 1.1, 1.8, l, dorpel=.04)
        q.quad((xs[1], .02, 1.5), RIGHT, UP, 1.5, 1.3, "kamer", (0, 0, 1, 1), rgb(WHITE, .4))
        for u in (-.78, .78):
            q.box(xs[1] + u - .05, xs[1] + u + .05, 0, .1, .8, 2.2, "paint", WIT, .01)
        for v in (.8, 2.15):
            q.box(xs[1] - .83, xs[1] + .83, 0, .1, v - .05, v + .05, "paint", WIT, .01)
        p.put(q, [(0, -1.58, 0)])
        p.put(table(.36), [(xs[1], -.85, .02)])
        p.put(chair("#36a6c8"), [(xs[1] - .7, -.85, .02), (xs[1] + .7, -.85, .02)], [PI / 2, -PI / 2])
        ell(p, (0, -.9, H - .45), (.13, .13, .13), rgb("#ffe2a8"), "glow", 12, 7)
        g.lamp(0, -.3, 2.6, 200.)
    f = berg("Berg2", 6.4, 202, col, onder, [[ramen_(col, l, .95), balk(col, 1.3), ramen_(col, l, .95)], [ramen_(col, None, .8, .8, hoog=.40), ramen_(col, None, .8, .8, hoog=.40), ramen_(col, None, .8, .8, hoog=.40)]], 1.6)
    return f


def berg3():
    col, l = "#fbf3e2", LUIK[1]

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(1.0, 2.3, .14, 2.05, .65), gat(-2.9, -.2, .75, 2.05, 1.0)])
        boogdeur(p, 1.65, 1.3, 2.05, "#3f7fa8")
        raam(p, -2.9, -.2, .75, 2.05, hoog=1.0, frame="#3f7fa8", soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, -2.95, -.15, .12, .36, .56, .2, rng, "#3f7fa8", COLS[2], 1.)
        lampje(p, 2.75, 2.2)
        dorpje(p, 3.05, .35, 0, rng, "#3f7fa8", .22, 1.1)
        g.lamp(2.6, .5, 2.2, 150.)

    def boven(g, p, rng, z):
        # a roof he can live on: white walls, a pergola, washing, a cat
        w = 7.2
        o = np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -D), (-w / 2, -D)])
        strook(p, o, [(0, 0), (0, .55), (.06, .57), (.06, .70), (-.34, .70), (-.34, .57), (-.28, .55), (-.28, 0)], "stuc", col, z=z)
        p.plate(dij(o, -.28), (), z + .06, .3, "stone", "#d9a27a")
        pergola(p, -2.9, .9, -3.6, -1.0, z + .06, rng)
        from huizen_ import kleren
        for x in (1.5, 3.2):
            p.cyl((x, -2.2, z), (x, -2.2, z + 2.1), .025, "steel", "#cfd6da", 6)
        kleren(p, 1.5, 3.2, -2.2, z + 2.0, rng)
        kat(p, 2.4, -.12, z + .70, "#e8923a", 1.2)
        p.box(-w / 2 + .4, w / 2 - 3.2, -D + .3, -5.0, z, z + 2.5, "stuc", col, .06)
        p.lathe([(1.25, 0), (1.1, .6), (.6, 1.1), (0, 1.3)], "gloss", "#3f8fc8", 22, (-1.4, -6.6, z + 2.45), 70)
        dorpje(p, 2.9, -.75, z + .06, rng, "#c8643a", .24, 1.2)
        g.doos(-w / 2, w / 2, -D, 0, z + .06)
        g.doos(-w / 2 + .4, w / 2 - 3.2, -D + .3, -5.0, z + 2.5)
        for y in ((0, -.3), (-D + .3, -D)):
            g.doos(-w / 2, w / 2, y[1], y[0], z + .7)
    return berg("Berg3", 7.2, 203, col, onder, [[ramen_(col, "#3f7fa8", 1.0), balk(col, 1.5, "#3f7fa8"), ramen_(col, "#3f7fa8", 1.0)]], 0, dak=False, extra=boven)


def berg4():
    col, l = "#8fb8c8", LUIK[2]

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-.65, .65, .14, 2.15, .65), gat(-2.05, -1.25, 1.2, 2.2, .3), gat(1.25, 2.05, 1.2, 2.2, .3)])
        boogdeur(p, 0, 1.3, 2.15, "#c8573a")
        for x in (-1.65, 1.65):
            raam(p, x - .4, x + .4, 1.2, 2.2, hoog=.3, frame=WIT, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng)
        lampje(p, -.98, 2.4)
        dorpje(p, -1.4, .32, 0, rng, "#c8643a", .2, 1.0)
        dorpje(p, 1.5, .32, 0, rng, "#e9e4d8", .2, .9)
        g.lamp(-.9, .5, 2.4, 140.)
    return berg("Berg4", 5.2, 204, col, onder, [[ramen_(col, l, .95), ramen_(col, l, .95)], [balk(col, 1.6, bloem=1.)], [ramen_(col, None, .7, .5, hoog=.35), ramen_(col, None, .7, .5, hoog=.35), ramen_(col, None, .7, .5, hoog=.35)]], 1.25, S=2.85, H=3.4)


def berg5():
    col, l = "#c9d08a", LUIK[3]

    def onder(g, p, rng, w, H):
        # a workshop that stands open: a scooter, tools on the wall, warm light
        x0, x1 = -3.4, -.1
        slab(p, w, H, "stuc", col, [gat(x0, x1, .02, 2.05, .75), gat(1.7, 2.95, .14, 2.05, .62)])
        lijn(p, [(x0 - .1, .02)] + boog(x0 - .1, x1 + .1, 2.05, .85, 18) + [(x1 + .1, .02)], .22, .2, .05, "stone", ROOM)
        p.box(x0 - .2, x1 + .2, -2.9, -2.75, 0, H, "stuc", "#e9dcc0", 0)
        for x in (x0 - .2, x1 + .1):
            p.box(x, x + .1, -2.8, -.3, 0, H, "stuc", "#e2d2b2", 0)
        p.box(x0 - .1, x1 + .1, -2.8, -.3, H - .3, H - .2, "paint", WIT, 0)
        p.box(x0 - .1, x1 + .1, -2.8, 0, -.02, .02, "concrete", "#a8a196", 0)
        p.box(x0 + .5, x1 - .5, -1.9, -1.7, H - .36, H - .3, "glow", rgb("#ffe9c0"), 0)
        p.box(x0 + .1, x1 - .1, -2.72, -2.2, .85, .95, "wood", "#a8703c", .01)
        for x in (x0 + .25, x1 - .25):
            p.box(x - .06, x + .06, -2.6, -2.3, 0, .85, "wood", "#7a4a2a", 0)
        for k, c in enumerate(("#e8362f", "#2f8fd0", "#ffc52e", "#4fb86a", "#e8362f", "#8c969c")):
            x = x0 + .5 + k * .45
            p.box(x - .05, x + .05, -2.74, -2.68, 1.35, 1.95 - .08 * (k % 3), "gloss", c, .01)
            p.box(x - .12, x + .12, -2.74, -2.68, 1.85 - .08 * (k % 3), 2.0 - .08 * (k % 3), "steel", "#9aa4aa", .01)
        from diensten import fiets
        p.put(fiets("#e8362f"), [(-1.75, -1.2, .02)], .35)
        for s in (-1, 1):                                  # the wooden doors, folded open
            x = x0 if s < 0 else x1
            a, b = sorted((x - s * .02, x + s * .10))
            p.box(a, b, .05, 1.1, .05, 2.5, "gloss", l, .02)
            for z in (.4, 1.9):
                p.box(a - .015, b + .015, .1, 1.05, z, z + .1, "paint", IRON, 0)
        boogdeur(p, 2.32, 1.25, 2.05, "#8a4a32")
        lampje(p, 1.15, 2.3)
        nummer(p, 1.15, 1.7, "3")
        g.lamp(-1.7, -.9, 2.5, 260.)
        g.lamp(1.2, .5, 2.3, 120.)

    def erkerhout(p, w, h, rng):
        """A closed wooden balcony, painted green."""
        slab(p, w, h, "stuc", col, [(-1.1, 1.1, .2, h - .4)])
        q = Part()
        y = .80
        q.box(-1.3, 1.3, -.1, y, -.04, .14, "paint", l, .02)
        q.box(-1.3, 1.3, -.1, y, h - .42, h - .26, "paint", l, .02)
        q.box(-1.22, 1.22, .0, y - .06, .14, .85, "paint", l, .01)
        q.box(-1.22, 1.22, 0, y - .06, h - .75, h - .42, "paint", l, .01)
        for x0, x1 in ((-1.2, -.4), (-.4, .4), (.4, 1.2)):
            ruit(q, x0 + .04, x1 - .04, .85, h - .75, y - .1)
            q.box(x0 + .1, x1 - .1, y - .06, y - .03, .24, .74, "paint", tone(l, 1.3), .01)
        achterglas(q, -1.1, 1.1, .9, h - .8, y - .1, rng, 1.)
        for x in (-1.2, -.4, .4, 1.2):
            q.box(x - .05, x + .05, y - .14, y, .14, h - .42, "paint", l, .01)
        for s in (-1, 1):
            q.box(s * 1.22, s * 1.17, 0, y - .1, .85, h - .75, "darkglass", rgb("#5a7a84"), 0)
        for x in (-1.05, 1.05):
            q.sweep(curve([(x, .02, -.7), (x, .2, -.55), (x, .62, -.05)], 8), rrect(-.06, .06, -.08, .08, .02, 1), "wood", "#5f3f26")
        bloembak(q, -1.1, 1.1, y + .0, y + .2, .5, .2, rng, "#7a4a2a", COLS[1], 1.)
        p.merge(bak(q))
    return berg("Berg5", 8.0, 205, col, onder, [[ramen_(col, l, 1.0), (erkerhout, 3.0), ramen_(col, l, 1.0)], [ramen_(col, l, .95, .7), ramen_(col, l, .95, .7), ramen_(col, l, .95, .7)]], 1.7, H=3.6)


def berg6():
    col, l = "#e8a0a8", LUIK[0]

    def onder(g, p, rng, w, H):
        # a baker's window with an awning, and his door
        slab(p, w, H, "stuc", col, [gat(-2.9, .2, .7, 2.65), gat(1.15, 2.4, .14, 2.05, .62)])
        p.box(-3.0, .3, -.5, -.42, .5, 2.8, "ruit03", WHITE, 0)
        p.quad((-1.35, -.40, 1.68), RIGHT, UP, 3.1, 1.95, "ruit03", (0, 0, 1, 1))
        for x in (-2.9, -1.35, .2):
            p.box(x - .05, x + .05, -.22, -.08, .7, 2.65, "paint", l, .01)
        for z in (.7, 2.62):
            p.box(-2.95, .25, -.22, -.08, z - .05, z + .05, "paint", l, .01)
        p.box(-3.05, .35, -.2, .22, .58, .70, "stone", ROOM, .02)
        for k in range(6):                                 # loaves on the sill
            ell(p, (-2.6 + k * .5, .08, .78), (.18, .10, .09), ("#c8803a", "#d89a4a", "#a8622a")[k % 3], "fabric", 12, 7)
        from winkels import awning
        awning(p, -3.0, .3, 2.72, 1.05, .5, l, WIT, 7)
        boogdeur(p, 1.78, 1.25, 2.05, "#8a4a32")
        words(p, "BROOD", -1.35, .02, 3.12, .42, "#7a3f2a", .05)
        lampje(p, .72, 2.4)
        g.lamp(-1.2, .8, 2.3, 200.)
    return berg("Berg6", 6.8, 206, col, onder, [[balk(col, 1.3), ramen_(col, l, 1.0)], [ramen_(col, l, 1.0, .8), ramen_(col, l, 1.0, .8)]], 1.5, H=3.6,
                extra=lambda g, p, rng, z: bougain(p, -3.1, 3.7, z - .9, rng, 2.0, 1))


# ------------------------------------------------------------------ the harbour cove
def kade(naam, w, seed, mat, col, luikcol, gevel_, n, boot=False, tekst=""):
    """A warehouse: a stone foot, a big door, loading doors above each other with a hoist, small arched windows with iron shutters."""
    d = 10.
    g = Gebouw(naam, w, d, seed)
    p, rng = g.p, g.rng
    H, S = 4.4, 3.0
    trim = "#e6dcc4"
    b = 3.4 if boot else 2.5
    laag = H - b / 2 * .7 - .45
    zij = [(-w / 2 + .75, -b / 2 - .7), (b / 2 + .7, w / 2 - .75)]
    zij = [(a, c) for a, c in zij if c - a > .7]
    slab(p, w, H, "blok", "#b9ae9c", [gat(-b / 2, b / 2, .02, laag, b / 2 * .7)] + [gat(a, c, 1.3, 2.7, .3) for a, c in zij], dik=.5)
    lijn(p, [(-b / 2 - .14, .02)] + boog(-b / 2 - .14, b / 2 + .14, laag, b / 2 * .7 + .14, 20) + [(b / 2 + .14, .02)], .30, .24, .07, "stone", trim)
    for a, c in zij:
        raam(p, a, c, 1.3, 2.7, -.3, frame="#3a4a3f", soort="roeden", hoog=.3, sill=trim, lintel=trim, rng=rng)
        for x in np.linspace(a + .15, c - .15, 4):
            p.cyl((x, .02, 1.3), (x, .02, 2.9), .018, "paint", IRON, 6)
    # behind the door: a room with goods, or a boat on its trestles
    y1 = -5.2 if boot else -3.0
    for x in (-b / 2 - .35, b / 2 + .25):
        p.box(x, x + .1, y1, -.45, 0, H, "wood", "#a87a4e", 0)
    p.box(-b / 2 - .3, b / 2 + .3, y1 - .1, y1, 0, H, "wood", "#946a44", 0)
    p.box(-b / 2 - .3, b / 2 + .3, y1, -.45, H - .35, H - .25, "wood", "#7a5434", 0)
    p.box(-b / 2 - .3, b / 2 + .3, y1, 0, -.04, .02, "concrete", "#a39b8d", 0)
    ell(p, (0, -1.6, H - .55), (.16, .16, .10), rgb("#ffe2a8"), "glow", 12, 7)
    if boot:
        p.put(sloep("#2f7fb0", "#ffffff"), [(0, -2.7, .55)], PI / 2, .92)
        for y in (-3.9, -1.5):
            p.box(-.75, .75, y - .08, y + .08, .02, .50, "wood", "#7a4a2a", .01)
        for k in range(3):
            p.lathe([(.20, -.05), (.29, 0), (.20, .05), (.11, 0), (.20, -.05)], "gloss", ("#e8362f", "#ffc52e", "#2f8fd0")[k], 18, (0, 0, 0), 80) if False else None
        ring = Part().lathe([(.24, -.07), (.34, 0), (.24, .07), (.15, 0), (.24, -.07)], "gloss", "#e8362f", 22, hard=80)
        p.put(ring, [(-1.1, y1 + .12, 2.2), (1.1, y1 + .12, 2.2)], R=STAND)
    else:
        for x, y, r, c in ((-.75, -1.9, .36, "#8a5a34"), (.1, -2.3, .36, "#94623a"), (.85, -1.8, .36, "#8a5a34"), (-.3, -2.2, .34, "#a06c40")):
            zz = 0 if c != "#a06c40" else .95
            p.lathe([(0, 0), (r * .82, 0), (r, .46), (r * .82, .92), (0, .92)], "wood", c, 16, (x, y, zz + .02), 60)
            for h in (.2, .66):
                p.lathe([(r * .93, h), (r * .97, h), (r * .97, h + .07), (r * .93, h + .07)], "paint", IRON, 16, (x, y, zz + .02))
        p.box(.55, 1.15, -1.1, -.5, .02, .6, "wood", "#c89a5e", .02)
    kuil(p, b + .5, -y1 - .1, H - .4, b, 1)
    if boot:
        g.binnen += [(-.85, .85, -4.6, -.9, 0., 1.35, True)]
    else:
        g.binnen += [(-1.12, -.40, -2.3, -1.5, 0., .94, True), (-.40, .47, -2.7, -1.9, 0., .94, True), (.47, 1.25, -2.2, -1.4, 0., .94, True), (.55, 1.15, -1.1, -.5, 0., .60, True)]
    for s in (-1, 1):                                      # the big doors, open against the wall
        x0, x1 = sorted((s * (b / 2 + .06), s * (b / 2 + .14)))
        p.box(x0, x1, .06, b / 2 * .95, .05, laag + .4, "gloss", luikcol, .02)
        for z in (.5, laag - .1):
            p.box(x0 - .02, x1 + .02, .1, b / 2 * .9, z, z + .12, "paint", IRON, 0)
    strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.12, 0), (.16, .14), (0, .24)], "stone", trim, False, z=H - .1)
    # storeys: a loading door in the middle, windows with shutters beside it

    def laad(q, b_, h, r):
        slab(q, b_, h, mat, col, [gat(-.75, .75, .10, 1.95, .5)])
        open_ = r.random() < .5
        q.box(-.75, .75, -.3, -.24, .1, 2.45, "wood", tone(luikcol, .6), 0)
        if open_:
            for s in (-1, 1):
                x0, x1 = sorted((s * .78, s * 1.45))
                q.box(x0, x1, .03, .09, .12, 1.95, "gloss", luikcol, .015)
                for z in (.5, 1.5):
                    q.box(x0 + .03, x1 - .03, .09, .11, z, z + .08, "paint", IRON, 0)
            q.quad((0, -.22, 1.25), RIGHT, UP, 1.5, 2.3, "kamer", (0, 0, 1, 1), rgb(WHITE, float(r.random())))
            for k in range(3):
                ell(q, (-.42 + k * .42, -.10, .30), (.24, .13, .20), ("#d9c49a", "#c8b083", "#e2d2ac")[k], "fabric", 12, 7)
        else:
            for s in (-1, 1):
                q.box(s * .02, s * .74, -.20, -.12, .12, 2.02, "gloss", luikcol, .015)
                for z in (.5, 1.5):
                    q.box(s * .06, s * .70, -.12, -.10, z, z + .08, "paint", IRON, 0)
        lijn(q, [(-.86, .1)] + boog(-.86, .86, 1.95, .61, 14) + [(.86, .1)], .2, .2, .05, "stone", trim)
        q.box(-.95, .95, -.1, .32, .0, .11, "stone", trim, .02)
    wr = raamvak(mat, col, .85, .65, 1.75, hoog=.28, soort="roeden", lintel=trim, sill=trim, frame="#3a4a3f", luiken=luikcol, kans=.5, bloem=.12)
    z = H
    k = 1 if w < 8 else 1
    for e in range(n):
        g.wand((-w / 2, 0), (w / 2, 0), z, S, [wr] * k + [(laad, 3.0)] + [wr] * k)
        z += S
    strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.10, 0), (.13, .10), (0, .18)], "stone", trim, False, z=z - .08)
    B = w / 2
    zr = z + B * .95
    if gevel_ == "tuit":                                   # straight sides with little shoulders
        o = [(-B, z), (-B, z + .5), (-B + .5, z + .5), (-.7, zr), (-.7, zr + .55), (.7, zr + .55), (.7, zr), (B - .5, z + .5), (B, z + .5), (B, z)]
    elif gevel_ == "trap":
        s = [(B, z)]
        m = 4
        for j in range(m):
            zz = z + .7 + (zr - z) * j / m
            s += [(B - (B - .7) * j / m, zz), (B - (B - .7) * (j + 1) / m, zz)]
        s += [(.7, zr + .6)]
        o = [(-x, h) for x, h in s] + [(x, h) for x, h in s[::-1]]
    else:
        r_ = [(B, 0), (B, .4), (B * .86, .75), (B * .62, 1.25), (B * .44, 2.0), (.9, zr - z - .2), (.75, zr - z + .3)]
        o = [(-x, z + h) for x, h in r_] + [(x, z + h) for x, h in r_[::-1]]
    topgevel(p, w, mat, col, o, [(-.55, .55, z + .55, z + 1.65, .4)], trim)
    q = Part()
    q.box(-.55, .55, -.3, -.24, z + .5, z + 2.1, "wood", tone(luikcol, .6), 0)
    for s in (-1, 1):
        q.box(s * .02, s * .54, -.2, -.12, z + .56, z + 1.7, "gloss", luikcol, .012)
    p.merge(q)
    if tekst:
        words(p, tekst, 0, .03, z - S * .02 - .36 + 0, .0001, trim, .03) if False else None
    from huizen_ import zadel
    zadel(p, w, d, z + .35, min(zr + .1, z + 3.6), "dakpan")
    # the hoist: a beam with a wheel, a rope and a net with goods
    zb = z + 2.55
    p.box(-.11, .11, -.3, 1.25, zb, zb + .24, "wood", "#5a3a22", .015)
    p.sweep([(0, .05, zb - .75), (0, .85, zb)], rect(-.06, .06, -.06, .06), "wood", "#5a3a22")
    p.cyl((-.05, 1.05, zb - .22), (.05, 1.05, zb - .22), .17, "gloss", IRON, 14)
    zl = H + S * (.55 if n > 1 else .2)
    p.cyl((0, 1.18, zb - .22), (0, 1.18, zl + 1.0), .016, "fabric", "#d9c49a", 5)
    p.cyls([(0, 1.18, zl + 1.0)] * 4, [(sx * .36, 1.18 + sy * .30, zl + .62) for sx in (-1, 1) for sy in (-1, 1)], .012, "fabric", "#d9c49a", 5)
    p.box(-.42, .42, .84, 1.52, zl, zl + .10, "wood", "#a8703c", .01)
    p.box(-.38, .02, .88, 1.30, zl + .10, zl + .52, "wood", "#c89a5e", .015)
    ell(p, (.22, 1.22, zl + .28), (.18, .20, .19), "#d9c49a", "fabric", 12, 7)
    ell(p, (.2, 1.0, zl + .24), (.16, .14, .15), "#e8362f", "fabric", 12, 7)
    zijkant(g, w, d, z, mat, col)
    schoorsteen(p, B * .5, -d * .7, z + .4, zr + .3, "baksteen", BRICKS["donker"], .7, .6, 2)
    for s in (-1, 1):
        lantaarn_(p, s * (b / 2 + .75), 2.95)
        g.lamp(s * (b / 2 + .75), .5, 2.8, 130.)
    p.lathe([(0, 0), (.24, 0), (.24, .1), (.15, .16), (.13, .5), (.22, .62), (.18, .74), (0, .78)], "gloss", IRON, 16, (-w / 2 + .5, .8, 0))
    p.lathe([(0, 0), (.30, 0), (.37, .42), (.30, .84), (0, .84)], "wood", "#8a5a34", 16, (w / 2 - .5, .55, 0), 60)
    if boot:
        g.doos(-w / 2, -b / 2, -d, 0, zr)
        g.doos(b / 2, w / 2, -d, 0, zr)
        g.doos(-b / 2 - .1, b / 2 + .1, -d, y1, zr)
        g.doos(-b / 2 - .1, b / 2 + .1, y1 - .1, 0, zr, laag + .3)
        g.doos(-.85, .85, -4.6, -.75, 1.35)
    else:
        g.doos(-w / 2, w / 2, -d, 0, zr)
    g.grond = [blokvorm(w, d)]
    g.lamp(0, -1.0, 3.2, 220.)
    return g.klaar()


def sloep(col="#2f7fb0", rand=WHITE, L=4.4):
    """A rowing boat along x, 1.7 wide, its keel in z 0."""
    q = Part()
    t = np.linspace(-1, 1, 25)
    n = 9
    rows, inn = [], []
    for u in t:
        w = .82 * (1 - abs(u) ** 3.2) ** .72 * (1. if u < 0 else 1.) + .02
        if u < -.9:
            w = max(w, .42)
        sheer = .78 + .16 * u * u + (.10 if u > .8 else 0) * (u - .8) * 5
        keel = .02 + .30 * max(0, (abs(u) - .7) / .3) ** 2
        a = np.linspace(-PI / 2, PI / 2, n)
        rows.append([(u * L / 2, w * math.sin(b) * (abs(math.sin(b)) ** -.25 if abs(math.sin(b)) > .01 else 1), sheer - (sheer - keel) * math.cos(b) ** .7) for b in a])
        w2, k2 = max(.0, w - .06), keel + .07
        inn.append([(u * (L / 2 - .06), w2 * math.sin(b) * (abs(math.sin(b)) ** -.25 if abs(math.sin(b)) > .01 else 1), sheer - (sheer - k2) * math.cos(b) ** .7) for b in a])
    q.sheet(rows, "gloss", col, flip=True)                 # the paint outside, the wood inside (it was the other way round until 24 December)
    q.sheet(inn, "wood", "#c89a62")
    for s in (0, n - 1):
        q.pipe([rows[i][s] for i in range(len(t))], .045, "gloss", rand, 7)
    q.pipe([rows[0][j] for j in range(n)], .04, "gloss", rand, 6)
    for x in (-1.15, .0, 1.05):
        q.box(x - .13, x + .13, -.68, .68, .50, .55, "wood", "#a8703c", .01)
    for s in (-1, 1):
        q.cyl((-1.3, s * .36, .60), (1.35, s * .46, .66), .025, "wood", "#d8a86a", 7)
        q.box(1.3, 1.85, s * .46 - .07, s * .46 + .07, .64, .68, "gloss", "#e8362f", .01)
    return q


# ------------------------------------------------------------------ houses that climb
def stap(naam, w, d, seed, kleuren, L, diep3, links=True, S=3.06, top=None, fronten=None, baan=0., dak3=True, terras=None):
    """Three houses in a flight, each on the shoulders of the one below, with stairs beside them from the street to the street
    above. The slope rises behind the front; the stairs are open and he can climb them."""
    g = Gebouw(naam, w, d, seed)
    p, rng = g.p, g.rng
    n, T = 18, .25                                         # steps per flight, and how deep one is
    b = 1.45                                               # the width of the stairs
    s = -1 if links else 1                                 # the side of the stairs
    x_ = sorted((s * w / 2, s * (w / 2 - b)))
    X0, X1 = (-w / 2 + b + baan, w / 2) if links else (-w / 2, w / 2 - b - baan)          # baan: the width of a slide between them
    m, W = (X0 + X1) / 2, X1 - X0
    R = S / n
    diepten = [(0, -L), (-L, -2 * L), (-2 * L, -d)]
    trap_c, wang = "#c9bfac", "#e2d8c4"
    bin_ = sorted((s * (w / 2 - .06), s * (w / 2 - b)))    # what lies under them stays inside the outer wall
    for k in range(3):
        col, luikc = kleuren[k]
        y0, y1 = diepten[k]
        z = S * k
        dd = y0 - y1
        q = Part()
        g2 = Gebouw("x", W, dd, seed + k)
        g2.rng = rng
        fr = WIT
        if fronten and fronten[k]:
            fronten[k](q, W, S, col, luikc, rng, g)
        elif k == 0:
            slab(q, W, S, "stuc", col, [gat(-W / 2 + .5, -W / 2 + 1.65, .14, 1.85, .57), gat(.2, W / 2 - .7, .8, 2.3)])
            boogdeur(q, -W / 2 + 1.08, 1.15, 1.85, luikc)
            raam(q, .2, W / 2 - .7, .8, 2.3, frame=fr, soort="stolp", sill=ROOM, rng=rng, kans=1.)
            luik(q, .2, W / 2 - .7, .78, 2.32, luikc, .5)
            bloembak(q, .15, W / 2 - .65, .12, .36, .64, .2, rng, "#7a4a2a", COLS[0], 1.)
            lampje(q, -W / 2 + 2.05, 2.1)
            dorpje(q, W / 2 - .35, .3, 0, rng)
        elif k == 1:
            slab(q, W, S, "stuc", col, [gat(-W / 2 + .7, -W / 2 + 2.7, .02, 1.7, .8), gat(.7, W / 2 - .8, .85, 2.25)])
            raam(q, -W / 2 + .7, -W / 2 + 2.7, .02, 1.7, hoog=.8, frame=luikc, soort="stolp", sill=None, lintel=ROOM, rng=rng, kans=.7)
            raam(q, .7, W / 2 - .8, .85, 2.25, frame=fr, soort="stolp", sill=ROOM, rng=rng, kans=1.)
            luik(q, .7, W / 2 - .8, .83, 2.27, luikc, .46)
            bougain(q, W / 2 - .2, 0, S - .5, rng, 1.7, -1)
        else:
            slab(q, W, S, "stuc", col, [gat(-1.2, 1.2, .02, 1.75, .85), gat(-W / 2 + .45, -W / 2 + 1.25, .9, 2.0, .3), gat(W / 2 - 1.25, W / 2 - .45, .9, 2.0, .3)])
            raam(q, -1.2, 1.2, .02, 1.75, hoog=.85, frame=luikc, soort="stolp", sill=None, lintel=ROOM, rng=rng, kans=.7)
            for u in (-W / 2 + .85, W / 2 - .85):
                raam(q, u - .4, u + .4, .9, 2.0, hoog=.3, frame=fr, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng)
        p.put(bak(q), [(m, y0, z)])
        # its sides: blind next door, with a window over the stairs
        zijr = raamvak("stuc", col, .8, .95, 1.9, hoog=.3, soort="stolp", lintel=ROOM, sill=ROOM, kans=.5, bloem=.6)
        dicht = blind("stuc", col)
        a, c = (X0, y1), (X0, y0 - .34)
        g.wand(a, c, z, S, [dicht, zijr] if links and k < 2 else [dicht])
        g.wand((X1, y0 - .34), (X1, y1), z, S, [zijr, dicht] if not links and k < 2 else [dicht])
        zt = z + S
        if k < 2:
            # the terrace: tiles, a wall on the street side, and what they put on it
            o = np.array([(X0, y0), (X1, y0), (X1, y1), (X0, y1)])
            p.plate(o, (), zt + .02, .3, "stone", "#d9a27a")
            r_ = np.array([(X0, y0 - .02), (X1, y0 - .02)])
            strook(p, [(X0, y0), (X1, y0)], [(.0, -.14), (.09, -.12), (.09, .02), (0, .04)], "stone", ROOM, False, z=zt)
            leuning(p, [(X0 + .06, y0 - .10), (X1 - .06, y0 - .10)] if not links else [(X0 + .06, y0 - .10), (X1 - .06, y0 - .10)], zt + .02, .98, IRON)
            bloembak(p, X0 + .3, X1 - .3, y0 + .0, y0 + .22, zt + .45, .2, rng, "#7a4a2a", COLS[k + 1], 1.)
            e = X1 if links else X0
            p.box(*sorted((e, e + (-.2 if links else .2))), y1, y0, zt, zt + 1.0, "stuc", col, .03)
            if terras and terras[k]:
                terras[k](p, X0, X1, y0, y1, zt, rng, g)
            elif k == 0:
                pergola(p, m - W * .28, m + W * .30, y1 + 1.5, y0 - 1.15, zt + .02, rng)
            else:
                from huizen_ import kleren
                yy = y0 - 1.5
                for x in (m - W * .32, m + W * .32):
                    p.cyl((x, yy, zt), (x, yy, zt + 2.15), .028, "steel", "#cfd6da", 6)
                kleren(p, m - W * .32, m + W * .32, yy, zt + 2.05, rng)
                p.put(chair("#ffcf2e"), [(m + .5, y0 - 3.2, zt + .02)], .5)
                dorpje(p, m - W * .3, y0 - .6, zt + .02, rng, "#3f7fa8", .24, 1.3)
                kat(p, m + W * .25, y0 - .5, zt + .02, "#8d8880", 1.2)
            g.doos(X0, X1, y1 - .1, y0, zt + .02)
        # the flight of stairs beside it
        if k < 2:
            for i in range(n):
                p.box(*x_, y0 - T * (i + 1) - .06, y0 - T * i, z + R * i - (.35 if i or k else 0.), z + R * (i + 1), "stone", tone(trap_c, 1. + .05 * (i % 2)), .015)
            for i in range(0, n, 2):
                g.doos(*x_, y0 - T * (i + 2), y0 - T * i, z + R * (i + 1.5), 0, True)
            p.box(*x_, y1 - .02, y0 - T * n, zt - .4, zt, "stone", trap_c, .01)
            g.doos(*x_, y1 - .1, y0 - T * n, zt, 0, True)
            p.box(*bin_, y1, y0 - T * 1.2, -DIEP, z - .3 + (.0 if k else -.05), "blok", "#b9ae9c", 0)     # solid below
    # the landing at the back goes on to the street above
    zt = 2 * S
    p.box(*x_, -d, -2 * L, zt - .4, zt, "stone", trap_c, .01)
    p.box(*bin_, -d, -2 * L, -DIEP, zt - .42, "blok", "#b9ae9c", 0)
    g.doos(*x_, -d, -2 * L, zt, 0, True)
    # the outer wall of the stairs climbs along, with a rounded cap and lamps
    prof = [(0., .0)]
    a = [(0., .55), (-T * n, S + .55), (-L, S + .55), (-L - T * n, 2 * S + .55), (-d, 2 * S + .55)]
    a = [(y, z + .35) for y, z in a]
    P = np.array([(y, z) for y, z in a] + [(-d, -DIEP), (0., -DIEP)])
    w1, w2 = sorted((s * w / 2, s * (w / 2 - .2)))
    flat = Part()
    flat.plate(P[::-1] if False else P, (), .2, .2, "stuc", kleuren[1][0])
    # lay the plate (y, z) upright along the side
    q = Part()
    for mat_, l in flat.mats.items():
        for c in l:
            V = c[0]
            N = np.column_stack([V[:, 2] + w1, V[:, 0], V[:, 1]])
            T_ = c[1]
            q.add(mat_, N, T_, None, None, c[4][0, 0] if c[4].ndim == 3 else c[4][0])
    p.merge(bak(q))
    lijn_ = np.array([((w1 + w2) / 2, y, z) for y, z in a])
    p.sweep(lijn_, rrect(-.16, .16, -.06, .09, .05, 2), "stone", ROOM, up=(0, 0, 1))
    for y, z in ((-.12, a[0][1]), (-L + .3, a[2][1]), (-2 * L + .2, a[4][1])):
        x = (w1 + w2) / 2
        p.box(x - .15, x + .15, y - .15, y + .15, z - .3, z + .28, "stone", ROOM, .03)
        p.lathe([(0, 0), (.12, .02), (.19, .30), (.06, .42), (0, .46)], "glow", rgb("#ffdf9f"), 8, (x, y, z + .30), hard=20)
        p.lathe([(.21, .30), (.21, .33), (.03, .54), (0, .54)], "paint", IRON, 8, (x, y, z + .30), hard=20)
        g.lamp(x, y, z + .6, 130.)
    # the wall holds him in, in pieces that climb along
    for (ya, za), (yb, zb) in zip(a[:-1], a[1:]):
        m_ = 1 if abs(za - zb) < .1 else 6
        for i in range(m_):
            g.doos(w1, w2, yb + (ya - yb) * (1 - (i + 1) / m_) - .01, yb + (ya - yb) * (1 - i / m_), max(za, zb) if m_ == 1 else za + (zb - za) * (i + 1) / m_)
    # the roof of the top house
    q = Part()
    if dak3:
        dwarsdak(q, W, diep3, 3 * S, 1.5, uit=.5, col=kleuren[2][0], y0=0.)
    p.put(bak(q), [(m, -2 * L, 0)])
    g.wand((X1, -d), (X0, -d), 2 * S, S, [raamvak("stuc", kleuren[2][0], 1.0, .8, 2.2, lintel=None, sill=ROOM, kans=.4)] * 2)
    g.doos(X0, X1, -d, -2 * L, 3 * S + .8)
    if dak3:
        schoorsteen(p, m + W * .25, -d + 1.2, 3 * S + .4, 3 * S + 2.1, "stuc", kleuren[2][0], .7, .55, 2)
    if baan:
        # the slide: beside the stairs, from the street above to the pavement, over a bed of the same stone
        xb = s * (w / 2 - b - baan / 2)
        lo, hi = xb - baan / 2, xb + baan / 2
        q_ = [(-d + .4, 2 * S + .55), (-2 * L + .3, 2 * S + .42), (-L - T * n - .3, 2 * S + .18), (-L - T * n * .5, 1.5 * S + .22), (-L - .5, S + .42), (-L + .7, S + .24), (-T * n + .1, S + .02), (-T * n * .5, .5 * S + .18), (-.9, .52), (-.1, .22), (.55, .14)]
        l_ = curve([(xb, y, z) for y, z in q_], 60)
        from oever import goot, glij
        goot(p, l_, .50, "#e8362f" if links else "#2f8fd8", "#ffcf3a")
        glij(g, l_)
        ys = np.linspace(-d, -.35, 27)
        zs = np.interp(ys, l_[:, 1], l_[:, 2]) - .10
        for (ya, za), (yc, zc) in zip(zip(ys[:-1], zs[:-1]), zip(ys[1:], zs[1:])):
            p.box(lo, hi, ya, yc + .01, -DIEP if ya < -.6 else 0, min(za, zc) - .02, "stone", "#d8ccb6", 0)
            g.doos(lo, hi, ya, yc, min(za, zc), 0, True)
        p.box(lo - .02, lo + .1, -d, -.35, -.02, .02, "stone", "#d8ccb6", 0)
    if top:
        top(g, p, rng, X0, X1, 3 * S)
    g.deuren = [(X0 + 1.08, 0., 1.2, 0.), (s * (w / 2 - b / 2 - .1), 0., b - .3, 0.)]
    g.grond = [np.array([(X0, 0), (X1, 0), (X1, -d), (X0, -d)])]
    g.lamp(X0 + 2.0, .5, 2.2, 130.)
    return g.klaar()


def stap1():
    return stap("Stap1", 8.0, 15.0, 211, [("#f2c46a", LUIK[0]), ("#fbf3e2", LUIK[1]), ("#e08a6a", LUIK[2])], 5.6, 3.8)


def stap2():
    def torentje(g, p, rng, X0, X1, z):
        # a small round tower with a blue dome over the bay
        c = (X0 + 1.5, -14.2)
        p.lathe([(1.35, -1.), (1.35, 2.5), (1.5, 2.6), (1.5, 2.8), (1.2, 2.85)], "stuc", "#fbf3e2", 28, (*c, z))
        for a in np.linspace(-.2, PI + .2, 6):
            q = Part()
            raam(q, -.3, .3, .9, 1.7, -.03, hoog=.3, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng)
            q.box(-.3, .3, -.16, -.02, .9, 2.0, "paint", "#2a3138", 0)
            zet(p, q, [(c[0] + 1.36 * math.cos(a), c[1] + 1.36 * math.sin(a), z)], a - PI / 2, 0., rng)
        p.lathe([(1.5, 2.8), (1.42, 3.4), (1.0, 4.0), (.4, 4.35), (0, 4.4)], "gloss", "#3f8fc8", 28, (*c, z), 70)
        p.ball((*c, z + 4.5), .16, "gloss", GOLD, 12, 7)
        g.doos(c[0] - 1.3, c[0] + 1.3, c[1] - 1.3, c[1] + 1.3, z + 3.2)
    return stap("Stap2", 10.0, 16.0, 212, [("#e8957a", LUIK[1]), ("#f7e2a8", LUIK[0]), ("#a8c8c0", LUIK[4])], 5.8, 4.4, links=False, top=torentje)


# ------------------------------------------------------------------ corners that are not square
def punt(naam, o, seed, mat, col, winkel, straten, R, n, S=3.2, H=4.5, trim=STONE, dakcol="leisteen", neus=None, w=12., d=10.4, koepel_=True):
    """A corner house on an outline of its own: shops below, balconies on the corner, a slate roof and a turret where the
    streets meet. straten: the pieces of the outline (before the rounding) that look at a street."""
    g = Gebouw(naam, w, d, seed)
    p, rng = g.p, g.rng
    r = rond(o, R, corners=(1,), n=7)
    straat = lambda i: i == 0 or i == 8                    # after the rounding: piece 0, seven pieces of the bend, piece 8
    bocht_ = lambda i: 0 < i < 8
    winkelpui = pui(*winkel)

    def rondpui(q, b, h, rng_):
        q.box(-b / 2, b / 2, -.3, .02, 0, .62, "paint", winkel[2], 0)
        q.quad((0, -.12, 2.0), RIGHT, UP, b, 2.75, "ruit%02d" % winkel[0], (.3, 0, .55, 1))
        q.box(-b / 2 - .04, -b / 2 + .04, -.16, .04, .62, 3.42, "paint", winkel[4], .01)
        q.box(-b / 2, b / 2, -.3, .12, 3.40, h - .22, "paint", winkel[3], 0)
        q.box(-b / 2, b / 2, -.16, .05, .62, .70, "paint", winkel[4], 0)
        q.box(-b / 2, b / 2, -.16, .02, 2.75, 2.82, "paint", winkel[4], 0)
    dicht = blind(mat, col)
    achter = raamvak(mat, col, 1.0, .9, 2.3, lintel=None, kans=.3)
    g.ring(r, 0, H, lambda i, L: [rondpui] if bocht_(i) else [winkelpui] * max(1, int(round(L / 6.5))) if straat(i) else [dicht])
    voor = np.array([r[k] for k in range(10)])
    strook(p, voor, [(.1, 0), (.3, .02), (.3, .16), (.16, .18), (.16, .24), (-.1, .24)], "paint", winkel[4], False, z=H - .24)
    dv = raamvak(mat, col, 1.1, .7, 2.5, lintel=trim, sill=trim, bloem=.5, soort="schuif")
    bl = balkon(mat, col, .95, "hek", 1.4, z1=2.55)
    bl0 = balkon(mat, col, .95, "hek", 1.4, z1=2.55, consoles=False)        # over a shop: nothing hangs before its name
    smal = raamvak(mat, col, .60, .7, 2.5, lintel=None, sill=trim, soort="strak", kans=.2)
    for k in range(n):
        z = H + S * k
        g.ring(r, z, S, lambda i, L: [smal] if bocht_(i) and L > .72 else [kaal(mat, col)] if bocht_(i) else [((bl if k else bl0) if (m + k) % 3 == 1 else dv) for m in range(max(2, int(L / 2.6)))] if straat(i) else [dicht, achter] if L > 4 else [dicht])
        strook(p, r, [(0, 0), (.08, 0), (.10, .12), (0, .16)], "stone", trim, z=z)
    # a balcony that goes round the corner
    b_ = np.vstack([r[1] + unit(r[0] - r[1]) * .9, r[1:9], r[8] + unit(r[9] - r[8]) * .9])
    for k in (0, 2)[:max(1, n - 1)]:
        galerij(p, b_, 1.0, H + S * k + .10, col=trim, hekcol=IRON)
        q = pad(b_, 1.02)
        for u, v in zip(q[1:-2:2], q[2:-1:2]):
            m_, e = (u + v) / 2, unit(v - u)
            t = Part()
            bloembak(t, -.42, .42, .0, .2, .45, .2, rng, "#3a5a40", COLS[(seed + k) % 4], 1.)
            zet(p, t, [(*m_, H + S * k + .10)], math.atan2(e[1], e[0]), 0., rng)
    z = H + S * n
    kroon(p, r, z, .8, .5, trim)
    # a mansard roof along the outline, flat on top
    dak = dij(r, -.1)
    prof = [(0, .8), (-.45, 2.0), (-.95, 3.1)]
    strook(p, dak, prof, dakcol, WHITE, z=z)
    strook(p, dij(dak, -.95), [(-.1, -.1), (.10, -.05), (.12, .12), (-.2, .16)], "stone", trim, z=z + 3.1)
    p.plate(dij(dak, -1.0), (), z + 3.18, .3, "concrete", "#8c969c")
    p.plate(r, (), z + .6, .2, "stone", trim)
    for i in (0, 8):
        a, b = r[i], r[(i + 1) % len(r)]
        L = np.linalg.norm(b - a)
        e = unit(b - a)
        m_ = max(1, int(L / 2.7))
        for t in (np.arange(m_) + .5) / m_:
            c = a + e * L * t
            dakkapel(p, c[0], c[1], z + .9, 1.3, 1.55, 1.2, rng, "rond", "leisteen", yaw=math.atan2(e[1], e[0]))
    # the turret
    c = neus
    q = 1.0
    ro = np.linalg.norm(r[4] - np.array(c)) + .12
    for k in range(1):
        p.lathe([(ro - .9, -.9), (ro, 0), (ro, 3.3)], "stuc", CREAM if mat != "stuc" else col, 36, (*c, z))
    richting = unit(r[4] - np.array(c))
    a0 = math.atan2(richting[1], richting[0])
    for k in range(7):
        a = a0 + (k - 3) * .52
        t = Part()
        raam(t, -.38, .38, .7, 2.4, -.10, hoog=.38, soort="stolp", sill=trim, lintel=trim, rng=rng)
        t.box(-.38, .38, -.2, -.02, .7, 2.75, "paint", "#2a3138", 0)
        zet(p, t, [(c[0] + ro * math.cos(a), c[1] + ro * math.sin(a), z)], a - PI / 2, 0., rng)
    p.lathe([(ro - .1, 3.25), (ro + .16, 3.3), (ro + .30, 3.45), (ro + .34, 3.65), (ro - .1, 3.7)], "stone", trim, 36, (*c, z))
    if koepel_:
        koepel(p, *c, z + 3.7, ro + .12, (ro + .1) * 1.15, COPPER, ribben=12)
        g.lamp(c[0], c[1], z + 5.5, 200.)
    else:
        p.lathe([(ro + .40, 3.65), (ro + .1, 4.1), (ro * .62, 5.6), (ro * .30, 7.6), (.10, 9.6), (0, 9.7)], dakcol, WHITE, 36, (*c, z), 70)
        p.ball((*c, z + 9.8), .22, "gloss", GOLD, 14, 8)
        vlaggetje(p, *c, z + 9.9, 1.6, ("#2f64c0", "#ffffff"), 1.0)
    # its walls: slices along x, each as deep as the outline is there
    xs = np.linspace(r[:, 0].min(), r[:, 0].max(), 9)
    for x0, x1 in zip(xs[:-1], xs[1:]):
        ys = []
        for x in (x0 + .02, (x0 + x1) / 2, x1 - .02):
            hits = [a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]) for a, b in zip(r, np.roll(r, -1, 0)) if (a[0] - x) * (b[0] - x) < 0]
            ys.append((min(hits), max(hits)))
        g.doos(float(x0), float(x1), float(np.mean([y[0] for y in ys])), float(np.mean([y[1] for y in ys])), z + 3.2)
    g.grond = [r]
    g.lamp(float(r[4][0]) + richting[0], float(r[4][1]) + richting[1], 3.6, 260.)
    return g.klaar()


def punt60():
    h = math.radians(60)
    o = np.array([(-6., 0), (6., 0), (6. - 10.4 / math.tan(h), -10.4), (-6., -10.4)])
    R = 1.9
    c = np.array([6. - R / math.tan(h / 2), -R])
    return punt("Punt60", o, 221, "baksteen", BRICKS["oranje"], (14, "IJSJES", "#2f6f8a", "#1f4a5e", "#fff0d6", "#ff7fa8", "#fff6e6"), (0, 1), R, 3, neus=c)


def punt120():
    h = math.radians(120)
    o = np.array([(-6.5, 0), (1.0, 0), (6.5, -9.5), (-6.5, -9.5)])
    R = 5.0
    c = np.array([1.0 - R / math.tan(h / 2), -R])
    c = c + unit(np.array([1.0, 0]) - c) * 2.7             # a turret of its own size, at the bend
    return punt("Punt120", o, 222, "stuc", "#f3cf9a", (4, "PIZZA", "#a8322a", "#6f1c18", "#fff0d6", "#2f8f5a", "#fff6e6"), (0, 1), R, 2, neus=c, w=13., d=9.5, koepel_=False, dakcol="dakpan")


def lijst():
    return [("Berg1", berg1), ("Berg2", berg2), ("Berg3", berg3), ("Berg4", berg4), ("Berg5", berg5), ("Berg6", berg6),
            ("Kade1", lambda: kade("Kade1", 7.0, 301, "baksteen", BRICKS["donker"], "#2f6a4a", "trap", 2)),
            ("Kade2", lambda: kade("Kade2", 8.4, 302, "baksteen", BRICKS["oranje"], "#2f5f8a", "tuit", 2, True)),
            ("Kade3", lambda: kade("Kade3", 6.2, 303, "steenlicht", BRICKS["geel"], "#a8322a", "klok", 3)),
            ("Stap1", stap1), ("Stap2", stap2), ("Punt60", punt60), ("Punt120", punt120)]
