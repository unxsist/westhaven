"""More houses for the old city on its hillside, each with something of its own that can be told from the end of the street: a
round tower with a telescope, a painter's loggia, a piano on the hoist, a front of tiles, stairs along the front, a pigeon loft, a
thin red house, a music shop; and three more flights of houses, one of them with a slide beside its stairs."""
from berg import *
from bouw import *
from villa import kapdak, topraam, wagentje, bank
from oever import goot, glij


def torenraam(p, c, r, a, z0, z1, hoog, rng, b=.6, trim=ROOM):
    """A window in a round tower: on its skin at angle a (radians, PI/2 looks at the street)."""
    q = Part()
    raam(q, -b / 2, b / 2, z0, z1, -.03, hoog=hoog, soort="stolp", sill=trim, lintel=trim, rng=rng)
    q.box(-b / 2, b / 2, -.16, -.02, z0, z1 + hoog, "paint", "#2a3138", 0)
    zet(p, q, [(c[0] + r * math.cos(a), c[1] + r * math.sin(a), 0)], a - PI / 2, 0., rng)


def telescoop(p, x, y, z, yaw=0., s=1., col="#e8b93a"):
    q = Part()
    for a in np.arange(3) * 2.1 + .3:
        q.cyl((0, 0, 1.05), (.42 * math.cos(a), .42 * math.sin(a), 0), .03, "wood", "#7a4a2c", 6)
    d = np.array([0, math.cos(.45), math.sin(.45)])
    for a, b, r in ((-.55, .15, .075), (.10, .70, .10), (.66, 1.05, .13)):
        q.cyl(d * a + [0, 0, 1.15], d * b + [0, 0, 1.15], r, "gloss", col, 14)
    q.cyl(d * 1.02 + [0, 0, 1.15], d * 1.06 + [0, 0, 1.15], .12, "gloss", "#bfe6f4", 14)
    p.put(q, [(x, y, z)], yaw, s)


# ------------------------------------------------------------------ 7: a round tower on the corner, with a telescope in its top
def berg7():
    col, l, t = "#f4dfae", LUIK[5], (1.62, -.42)

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-2.2, -1.0, .14, 2.05, .60), gat(.15, 2.25, .85, 2.0, .7)])
        boogdeur(p, -1.6, 1.2, 2.05, l)
        raam(p, .15, 2.25, .85, 2.0, hoog=.7, frame="#2f4f7a", soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, .1, 2.3, .12, .36, .68, .2, rng, "#2f4f7a", COLS[1], 1.)
        lampje(p, -.62, 2.35)
        dorpje(p, -2.5, .3, 0, rng, "#3f7fa8", .2, 1.0)
        g.lamp(-.6, .5, 2.3, 140.)

    def boven(g, p, rng, z):
        r = 1.12
        # the tower hangs on the corner: a stone cup under it, a ring at every floor, an open room on top
        p.lathe([(.0, 3.05), (.22, 3.12), (.34, 3.35), (.62, 3.62), (.86, 3.98), (r + .06, 4.18), (r + .10, 4.32), (r, 4.40)], "stone", ROOM, 26, (*t, 0), 50)
        p.lathe([(r, 4.38), (r, z + 1.05)], "stuc", tone(col, 1.06), 30, (*t, 0))
        for zz in (6.55, z + .95):
            p.lathe([(r, zz), (r + .09, zz + .02), (r + .09, zz + .14), (r, zz + .18)], "stone", ROOM, 30, (*t, 0), 40)
        for zz in (4.75, 7.15):
            for a in (.25, PI / 2, PI - .25):
                torenraam(p, t, r, a, zz, zz + 1.0, .30, rng)
        zt = z + 1.12
        p.lathe([(r + .09, zt), (r + .09, zt + .06), (0, zt + .06)], "stone", "#d9a27a", 30, (*t, 0), 40)
        n = 8
        for k in range(n):
            a = 2 * PI * (k + .5) / n
            c = (t[0] + (r - .05) * math.cos(a), t[1] + (r - .05) * math.sin(a))
            p.cyl((*c, zt), (*c, zt + 1.95), .075, "stone", ROOM, 9)
            b = a + PI / n
            m = (t[0] + (r - .05) * math.cos(b), t[1] + (r - .05) * math.sin(b))
            q = Part().box(-.42, .42, -.03, .03, .78, .86, "stone", ROOM, .01)
            for u in (-.24, 0, .24):
                q.lathe([(.05, .05), (.03, .2), (.065, .45), (.03, .78)], "stone", ROOM, 7, (u, 0, 0))
            p.put(q, [(*m, zt)], b - PI / 2)
        p.lathe([(r + .16, zt + 1.92), (r + .22, zt + 2.02), (r + .14, zt + 2.12), (r + .02, zt + 2.5), (.70, zt + 3.1), (.28, zt + 3.45), (0, zt + 3.55)], "gloss", "#2f7fb8", 30, (*t, 0), 60)
        for k in range(12):                                # yellow stars on the dome
            a, v = 2 * PI * k / 12 + .2 * (k % 2), .3 + .35 * (k % 2)
            rr, zz = (r + .05) * (1 - v * .5) + .02, zt + 2.2 + v * 1.25
            p.ball((t[0] + rr * math.cos(a), t[1] + rr * math.sin(a), zz), .075, "glow", rgb("#ffe48a", .4), 6, 4)
        p.cyl((*t, zt + 3.5), (*t, zt + 4.3), .03, "gloss", GOLD, 6)
        p.ball((*t, zt + 3.75), .13, "gloss", GOLD, 10, 7)
        ell(p, (*t, zt + 4.35), (.30, .04, .30), GOLD, "gloss", 14, 5)
        telescoop(p, t[0], t[1] - .1, zt + .06, -.35, .95)
        ell(p, (*t, zt + 1.85), (.10, .10, .12), rgb("#ffe2a8"), "glow", 10, 7)
        g.lamp(t[0], t[1] + .4, zt + 1.6, 160.)
        g.doos(t[0] - 1., t[0] + 1., t[1] - 1., t[1] + 1., zt + .06)
    return berg("Berg7", 5.6, 207, col, onder, [[ramen_(col, l, 1.0), (blind("stuc", col), 2.4)], [balk(col, 1.2), (blind("stuc", col), 2.4)]], 1.5, H=3.6, extra=boven)


# ------------------------------------------------------------------ 8: a painter lives under the roof
def ezel(p, x, y, z, yaw=0., s=1.):
    """An easel with a painting of a rainbow over the sea on it."""
    q = Part()
    for u in (-.42, .42):
        q.cyl((u, .0, 0), (u * .25, -.12, 1.75), .028, "wood", "#c8935a", 6)
    q.cyl((0, -.7, 0), (0, -.14, 1.7), .028, "wood", "#c8935a", 6)
    q.box(-.5, .5, -.04, .06, .62, .67, "wood", "#c8935a", .01)
    q.box(-.55, .55, -.05, .0, .67, 1.50, "paint", WHITE, .01)
    q.box(-.52, .52, .0, .006, .70, 1.47, "glowpaint", rgb("#9fd8f0", .2), 0)
    q.box(-.52, .52, .006, .010, .70, .92, "glowpaint", rgb("#2f86c0", .2), 0)
    for k, c in enumerate(("#e8362f", "#ff9a2e", "#ffdf3a", "#4fb86a", "#3f7fd8")):
        r = .44 - k * .055
        q.pipe([(r * math.cos(a), .014, .90 + r * math.sin(a)) for a in np.linspace(0, PI, 11)], .026, "glowpaint", rgb(c, .2), 5)
    q.ball((.36, .0, 1.32), .07, "glowpaint", rgb("#ffe45a", .2), 10, 6)
    p.put(q, [(x, y, z)], yaw, s)


def berg8():
    col, l = "#c98fb0", LUIK[0]

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(1.35, 2.75, .14, 2.05, .70), gat(-2.95, -1.55, .85, 2.0, .6), gat(-1.05, .35, .85, 2.0, .6)])
        boogdeur(p, 2.05, 1.4, 2.05, l)
        for a in (-2.95, -1.05):
            raam(p, a, a + 1.4, .85, 2.0, hoog=.6, frame=WIT, soort="kruis", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
            bloembak(p, a, a + 1.4, .12, .34, .68, .2, rng, "#7a4a2a", COLS[3], 1.)
        lampje(p, .85, 2.45)
        for k, c in enumerate(("#e8362f", "#ffd23f", "#3f8fd8")):     # pots of paint beside the door, with splashes
            p.lathe([(0, 0), (.10, 0), (.115, .26), (.10, .26), (0, .22)], "gloss", WHITE, 12, (3.12 + .0 * k, .22 + k * .27, 0))
            p.lathe([(.117, .15), (.125, .27), (.10, .27), (0, .245)], "gloss", c, 12, (3.12, .22 + k * .27, 0))
            ell(p, (3.0 - .16 * k, .30 + k * .25, .012), (.15, .10, .008), c, "gloss", 10, 3)
        g.lamp(.85, .5, 2.4, 150.)

    def atelier(p, w, h, rng):
        """The top storey: three arches with a room full of light behind them."""
        b, n = 1.62, 3
        xs = (np.arange(n) - 1) * 2.12
        slab(p, w, h, "stuc", col, [gat(x - b / 2, x + b / 2, .74, 1.75, b / 2) for x in xs])
        for x in xs:
            lijn(p, [(x - b / 2 - .1, .74)] + boog(x - b / 2 - .1, x + b / 2 + .1, 1.75, b / 2 + .1, 16) + [(x + b / 2 + .1, .74)], .18, .2, .05, "stone", ROOM)
        for x in (xs[:-1] + xs[1:]) / 2:
            p.lathe([(.17, .74), (.17, .82), (.12, .88), (.11, 1.6), (.16, 1.7), (.19, 1.78)], "stone", ROOM, 14, (x, -.12, 0))
        p.box(-w / 2 + .1, w / 2 - .1, -.36, .12, .64, .76, "stone", ROOM, .02)
        D_ = 2.6
        p.quad((0, -D_, h / 2), RIGHT, UP, w - .4, h, "glowpaint", (0, 0, 1, 1), rgb("#fff0cf", .30))
        for s, r in ((-1, (0, -1, 0)), (1, (0, 1, 0))):
            p.quad((s * (w / 2 - .2), -D_ / 2 - .15, h / 2), r, UP, D_ - .3, h, "glowpaint", (0, 0, 1, 1), rgb("#f3dfb8", .24))
        p.quad((0, -D_ / 2, h - .12), RIGHT, (0, 1, 0), w - .4, D_, "glowpaint", (0, 0, 1, 1), rgb(WHITE, .3))
        p.box(-w / 2 + .2, w / 2 - .2, -D_, -.3, -.02, .06, "wood", "#b98a5a", 0)
        for k, (x, zz, b_, h_, c, e) in enumerate(((-2.5, 1.2, .8, 1.0, "#4fa86a", "#ffd23f"), (-1.3, 1.5, .6, .6, "#e86a9a", "#ffffff"), (.2, 1.3, 1.0, .75, "#2f86c0", "#ffe45a"), (1.6, 1.5, .7, .9, "#ff9a2e", "#7a3fc0"))):
            p.box(x - b_ / 2, x + b_ / 2, -D_, -D_ + .05, zz, zz + h_, "wood", "#8a5a34", .01)
            p.box(x - b_ / 2 + .06, x + b_ / 2 - .06, -D_ + .05, -D_ + .056, zz + .06, zz + h_ - .06, "glowpaint", rgb(c, .3), 0)
            ell(p, (x, -D_ + .06, zz + h_ / 2), (b_ * .24, .012, h_ * .24), rgb(e, .3), "glowpaint", 14, 4)
        ezel(p, .15, -1.15, .06, -.30)
        q = Part()
        mens(q, 0, 0, .55, rng, True)
        ell(q, (0, -.02, 1.52), (.24, .24, .07), "#c8302f", "fabric", 16, 6)      # a red beret
        q.box(-.2, .2, -.12, .12, 0, .62, "fabric", "#3f5f8a", .05)
        p.put(q, [(-1.45, -.95, .06)], -.5)
        ell(p, (0, -1.3, h - .28), (.16, .16, .10), rgb("#ffe7b8"), "glow", 12, 7)
        for k, c in enumerate(("#e8362f", "#ffd23f", "#3f8fd8", "#4fb86a", "#ff7fb0")):
            p.lathe([(0, 0), (.07, 0), (.08, .16), (0, .15)], "gloss", c, 9, (-.55 + k * .24, -.12, .76))
    return berg("Berg8", 7.0, 208, col, onder, [[ramen_(col, l, 1.0), balk(col, 1.4), ramen_(col, l, 1.0)], [atelier]], 1.6, H=3.55)


# ------------------------------------------------------------------ 9: they are moving a piano
def piano(p, x, y, z, yaw=0., col="#c8302f"):
    """A red upright piano in ropes."""
    q = Part()
    q.box(-.72, .72, -.32, .10, .0, 1.18, "gloss", col, .03)
    q.box(-.76, .76, -.34, .13, 1.18, 1.24, "gloss", tone(col, .8), .015)
    q.box(-.70, .70, .10, .42, .62, .72, "gloss", col, .02)
    for s in (-1, 1):
        q.box(s * .70 - .04, s * .70 + .04, .1, .42, .0, .66, "gloss", tone(col, .85), .02)
    q.box(-.66, .66, .16, .41, .72, .745, "gloss", WHITE, 0)
    k = np.array([i for i in range(18) if i % 7 not in (2, 6)])
    X = -.66 + (k + 1) * 1.32 / 19
    q.boxes(np.column_stack([X - .018, X + .018, np.full(len(X), .16), np.full(len(X), .32), np.full(len(X), .745), np.full(len(X), .77)]), "gloss", "#1c1c20", 0)
    q.box(-.30, .30, .10, .13, .84, 1.10, "paint", "#fff6e0", .0)
    p.put(q, [(x, y, z)], yaw)


def berg9():
    col, l, w = "#e9b04a", LUIK[1], 6.0

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-2.5, -1.2, .14, 2.05, .65), gat(-.35, 2.35, .85, 2.7)])
        boogdeur(p, -1.85, 1.3, 2.05, l)
        raam(p, -.35, 2.35, .85, 2.7, frame=WIT, soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, -.4, 2.4, .12, .36, .68, .2, rng, "#7a4a2a", COLS[0], 1.)
        lampje(p, -.78, 2.4)
        g.lamp(-.7, .5, 2.4, 150.)

    def boven(g, p, rng, z):
        # a front that curls up over the roof
        half = [(-3., 0), (-3., .55), (-2.62, .62), (-2.45, .95), (-2.35, 1.55), (-1.85, 1.75), (-1.55, 2.1), (-1.45, 2.65), (-.95, 2.85), (-.75, 3.25), (0, 3.55)]
        half = krul_(half)
        o = [(x, z + v) for x, v in half] + [(-x, z + v) for x, v in half[-2::-1]]
        topgevel(p, w, "stuc", col, o, [(-.6, .6, z + .35, z + 1.55, .45)], ROOM)
        raam(p, -.6, .6, z + .35, z + 1.55, hoog=.45, frame=WIT, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        for s in (-1, 1):
            p.ball((s * 2.9, -.17, z + .85), .20, "stone", ROOM, 14, 9)
        p.ball((0, -.17, z + 3.85), .24, "stone", ROOM, 14, 9)
        kapdak(p, -w / 2, w / 2, -D, -.34, z, 2.9, "y", "dakpan", WHITE, "stuc", col, uit=.05, kop=.0)
        g.doos(-w / 2, w / 2, -D, 0, z + 1.4)
        g.doos(-1.6, 1.6, -D, 0, z + 2.7)
        schoorsteen(p, 1.5, -5.4, z + 1.2, z + 3.4, "stuc", col, .7, .55, 2)
        # the hoist: a beam, a wheel, two ropes, and a red piano on its way up
        zb = z + 2.55
        p.box(-.09, .09, -.6, 1.75, zb, zb + .20, "wood", "#6f4a2a", .02)
        p.cyl((-.05, 1.5, zb - .22), (.05, 1.5, zb - .22), .17, "wood", "#8a5a34", 14)
        zp = 5.0
        for s in (-1, 1):
            p.pipe([(s * .62, 1.40, zp + 1.24), (0, 1.5, zp + 2.35)], .022, "fabric", "#e2cf9a", 5)
            p.box(s * .5 - .05, s * .5 + .05, 1.10, 1.96, zp - .015, zp + .0, "fabric", "#e2cf9a", 0)
            p.box(s * .5 - .05, s * .5 + .05, 1.09, 1.105, zp, zp + 1.26, "fabric", "#e2cf9a", 0)
        p.pipe([(0, 1.5, zp + 2.3), (.03, 1.5, zb - .2)], .025, "fabric", "#e2cf9a", 5)
        p.pipe([(-.15, 1.5, zb - .25), (-.4, 1.2, 5.), (-.9, .75, .3)], .02, "fabric", "#e2cf9a", 5)
        piano(p, 0, 1.44, zp, .12)
        p.box(-.42, .42, 1.2, 1.6, zp + 1.25, zp + 1.27, "paint", "#fff6e0", 0)
        kat(p, .2, 1.42, zp + 1.26, "#2a2a2e", 1.1)        # the cat came along
    return berg("Berg9", w, 209, col, onder, [[ramen_(col, l, .95), ramen_(col, l, .95)], [ramen_(col, l, .95, 1.), ramen_(col, l, .95, 1.)]], 0, dak=False, H=3.5, extra=boven)


def krul_(pts, n=26):
    """The same outline, brushed."""
    return [(float(a), float(b)) for a, b, _ in curve([(x, z, 0) for x, z in pts], n)]


# ------------------------------------------------------------------ 10: blue and white tiles from the pavement to the roof
def tegels(p, x0, x1, z0, z1, gaten, y=.0, m=.42, c0="#f8fbff", c1="#2f64b8", c2="#ffcf3a"):
    """Tiles on a wall, a diamond and a dot on every one; none where there is a hole (x0, x1, z0, z1)."""
    nx, nz = max(1, int(round((x1 - x0) / m))), max(1, int(round((z1 - z0) / m)))
    a, b = (x1 - x0) / nx, (z1 - z0) / nz
    wit, blauw, dot = [], [], []
    for i in range(nx):
        for j in range(nz):
            u0, u1, v0, v1 = x0 + a * i, x0 + a * (i + 1), z0 + b * j, z0 + b * (j + 1)
            if any(u1 > g[0] - .02 and u0 < g[1] + .02 and v1 > g[2] - .02 and v0 < g[3] + .02 for g in gaten):
                continue
            wit.append((u0 + .012, u1 - .012, y, y + .022, v0 + .012, v1 - .012))
            blauw.append(((u0 + u1) / 2, (v0 + v1) / 2, (i + j) % 2))
    if not wit:
        return
    p.boxes(np.array(wit), "gloss", c0, 0)
    for u, v, k in blauw:
        r = a * .40 if k else a * .27
        P = np.array([(u - r, y + .026, v), (u, y + .026, v - r), (u + r, y + .026, v), (u, y + .026, v + r)])
        p.add("gloss", P, np.array([(0, 1, 2), (0, 2, 3)]), None, None, rgb(c1 if k else "#5fa0dc"))
        r = a * .13
        P = np.array([(u - r, y + .030, v - r), (u + r, y + .030, v - r), (u + r, y + .030, v + r), (u - r, y + .030, v + r)])
        p.add("gloss", P, np.array([(0, 1, 2), (0, 2, 3)]), None, None, rgb(c2 if k else WHITE))


def berg10():
    col, l, w = "#eef3f8", "#2f64b8", 5.8
    geel = "#f2b63a"

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", geel, [gat(.75, 2.05, .14, 2.05, .65), gat(-2.4, -.1, .85, 2.0, .7)])
        boogdeur(p, 1.4, 1.3, 2.05, l)
        raam(p, -2.4, -.1, .85, 2.0, hoog=.7, frame=l, soort="kruis", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, -2.45, -.05, .12, .36, .68, .2, rng, "#2f64b8", COLS[3], 1.)
        lampje(p, .32, 2.35)
        dorpje(p, 2.55, .32, 0, rng, "#2f64b8", .22, 1.2)
        g.lamp(.3, .5, 2.4, 150.)

    def tegelraam(p, w, h, rng):
        b = .52
        slab(p, w, h, "stuc", col, [gat(-b, b, .8, 1.95, .4)])
        raam(p, -b, b, .8, 1.95, hoog=.4, frame=l, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng)
        tegels(p, -w / 2, w / 2, .16, h - .12, [(-b - .12, b + .12, .66, 2.62)])
        if rng.random() < .8:
            bloembak(p, -b, b, .12, .32, .70, .18, rng, l, COLS[rng.integers(0, 4)], 1.)

    def tegelbalkon(p, w, h, rng):
        balkon("stuc", col, .8, "hek", 1.15, l, 2.25, ROOM, ROOM, l, .6, 1., "stolp", True)(p, w, h, rng)
        tegels(p, -w / 2, w / 2, .16, h - .12, [(-.75, .75, -.1, 2.62), (-1.12, 1.12, -.1, .16)])
    return berg("Berg10", w, 210, col, onder, [[tegelraam, (tegelbalkon, 2.4), tegelraam], [tegelraam, tegelraam, tegelraam]], 1.45, H=3.5)


# ------------------------------------------------------------------ 11: stairs along the front, up to a door on the first floor
def berg11():
    col, l, w, H, S = "#9fc7a0", LUIK[4], 8.2, 3.3, 3.05
    g = Gebouw("Berg11", w, D, 211)
    p, rng = g.p, g.rng
    xs, dp = 2.0, 1.45                                     # right of xs the front stands on the pavement; left of it a stair before the wall
    A, B = (-w / 2, -dp), (xs, -dp)
    n = 18
    T, R, x1 = .22, H / n, xs - .08 - .92 + .22            # below a step of a metre, open to the street
    xl = x1 - T * n                                        # the landing begins here
    # the right half: a shop window full of toys
    q = Part()
    b = w / 2 - xs
    slab(q, b, H, "stuc", col, [gat(-.78, .78, .75, 2.0, .8)])
    raam(q, -.78, .78, .75, 2.0, hoog=.8, frame=l, soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
    bloembak(q, -.82, .82, .12, .36, .56, .2, rng, "#7a4a2a", COLS[1], 1.)
    zet(p, bak(q), [((xs + w / 2) / 2, 0, 0)], 0., 0., rng)
    # the wall behind the stairs, with a door under the arch below and one at the top
    q = Part()
    b2, m2 = xs + w / 2, (xs - w / 2) / 2
    slab(q, b2, H, "stuc", tone(col, 1.04), [gat(-2.3, -1.1, .14, 1.55, .5)])
    boogdeur(q, -1.7, 1.2, 1.55, "#2f7f8a")
    zet(p, bak(q), [(m2, -dp, 0)], 0., 0., rng)
    q = Part()
    slab(q, b2, S, "stuc", tone(col, 1.04), [gat(-b2 / 2 + .16, -b2 / 2 + 1.36, .04, 1.9, .6), gat(.3, 1.5, .8, 1.95, .4)])
    boogdeur(q, -b2 / 2 + .76, 1.2, 1.9, l, dorpel=.04)
    raam(q, .3, 1.5, .8, 1.95, hoog=.4, frame=WIT, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
    bloembak(q, .3, 1.5, .12, .32, .62, .18, rng, "#7a4a2a", COLS[0], 1.)
    lampje(q, -b2 / 2 + 1.75, 2.2)
    zet(p, bak(q), [(m2, -dp, H)], 0., 0., rng)
    for z in (0., H):
        p.box(xs - .02, xs + .32, -dp - .1, -.02, z, z + (H if z == 0 else S), "stuc", col, 0)
    # the flight: broad steps on a wall with an arch, a rail, pots on it, a cat half way up
    for i in range(n):
        a = x1 - T * (i + 1)
        p.box(a - .02, a + T, -dp + .02, -.05, R * i - .10 if i else 0, R * (i + 1), "stone", tone("#d2c6b0", 1. + .05 * (i % 2)), .012)
    p.box(x1 - .02, xs + .02, -dp + .02, -.02, 0, R, "stone", "#d8ccb6", .015)
    g.doos(x1 - T, xs, -dp, .0, R, 0, True)
    for i in range(0, n, 2):
        g.doos(x1 - T * (i + 2), x1 - T * i, -dp, -.02, R * (i + 1.5), 0, True)
    p.box(-w / 2, xl + .02, -dp - .02, -.05, H - .22, H, "stone", "#d2c6b0", .012)
    g.doos(-w / 2, xl, -dp, -.02, H, H - .3, True)
    o = np.array([(-w / 2, 0), (x1, 0), (x1, .02), (xl, H - .12), (-w / 2, H - .12)])
    xm = -w / 2 + 1.30
    upright(p, o, [gat(xm - .95, xm + .95, .02, 1.0, .85)], -.02, .26, "stuc", col)
    lijn(p, [(xm - 1.04, .02)] + boog(xm - 1.04, xm + 1.04, 1.0, .94, 16) + [(xm + 1.04, .02)], .2, .18, .03, "stone", ROOM)
    g.doos(-w / 2, xm - .95, -.28, -.02, H)
    g.doos(xm + .95, x1 - .9, -.28, -.02, 1.2)
    P = [(-w / 2 + .05, H + .0), (xl, H), (x1 - .1, .12)]
    p.sweep([(x, -.13, z + .0) for x, z in P], rrect(-.18, .18, -.05, .07, .03, 1), "stone", ROOM, up=(0, 0, 1))
    for a, c in zip(P[:-1], P[1:]):
        for h_ in (.95, .12):
            p.pipe([(a[0], -.10, a[1] + h_), (c[0], -.10, c[1] + h_)], .025 if h_ > .5 else .016, "paint", IRON, 6)
        k = max(2, int(abs(c[0] - a[0]) / .17))
        t = (np.arange(k) + .5) / k
        X = np.column_stack([a[0] + (c[0] - a[0]) * t, np.full(k, -.10), a[1] + (c[1] - a[1]) * t])
        p.cyls(X + [0, 0, .05], X + [0, 0, .95], .011, "paint", IRON, 4, caps=False)
    for a, c in zip(P[:-1], P[1:]):
        for i in range(4 if abs(c[0] - a[0]) > 3 else 1):
            t = (i + .5) / (4 if abs(c[0] - a[0]) > 3 else 1)
            g.doos(a[0] + (c[0] - a[0]) * (t - .13), a[0] + (c[0] - a[0]) * (t + .13), -.16, -.02, max(a[1], c[1]) * 0 + a[1] + (c[1] - a[1]) * t + .9, a[1] + (c[1] - a[1]) * t)
    g.doos(-w / 2 - .02, -w / 2 + .1, -dp, 0, H + .95, H)
    p.pipe([(-w / 2 + .05, -.1, H + .95), (-w / 2 + .05, -dp + .02, H + .95)], .025, "paint", IRON, 6)
    for i, c in ((3, "#c8643a"), (7, "#3f7fa8"), (11, "#e9e4d8")):
        a = x1 - T * (i + .5)
        dorpje(p, a, -dp + .24, R * (i + 1), rng, c, .13, .62)
    kat(p, x1 - T * 9.5, -dp + .3, R * 10, "#e8923a", 1.1)
    dorpje(p, -w / 2 + .35, -dp + .3, H, rng, "#c8643a", .2, 1.1)
    from diensten import fiets
    p.put(fiets("#3f8fd0"), [(xm + .15, -.70, .0)], .12)
    for k in range(3):                                     # logs for the stove, stacked under the arch
        for j in range(5 - k):
            p.cyl((xm - .80 + j * .19 + k * .095, -dp + .05, .10 + k * .165), (xm - .80 + j * .19 + k * .095, -dp + .45, .10 + k * .165), .092, "wood", ("#c89a64", "#b98a5a", "#d6a873")[(j + k) % 3], 9)
    # above: windows over both, and the roof over it all
    g.wand((xs, 0), (w / 2, 0), H, S, [ramen_(col, l, 1.2, 1.)])
    z = H + S
    g.wand((-w / 2, 0), (w / 2, 0), z, S, [ramen_(col, l, .95), balk(col, 1.3), ramen_(col, l, .95), ramen_(col, l, .95)])
    p.box(-w / 2, xs, -dp - .2, -.02, z - .22, z, "wood", "#a8703c", 0)                # the floor above the stairs, on beams
    for x in np.arange(-w / 2 + .3, xs, .62):
        p.box(x - .06, x + .06, -dp, -.06, z - .38, z - .2, "wood", "#7a5434", .01)
    p.box(-w / 2, xs + .1, -.30, .02, z - .46, z, "stuc", col, .01)
    p.box(-w / 2, -w / 2 + .30, -.30, -.02, H, z - .4, "stuc", col, .01)               # a pillar on the landing carries it
    g.doos(-w / 2, -w / 2 + .30, -.30, 0, z, H)
    ell(p, (-1.6, -.8, z - .55), (.11, .11, .14), rgb("#ffdf9f"), "glow", 10, 7)
    g.lamp(-1.6, -.5, z - .9, 170.)
    g.lamp(3.0, .6, 2.5, 160.)
    strook(p, [(-w / 2, 0), (w / 2, 0)], [(0, 0), (.07, 0), (.09, .11), (0, .15)], "stone", ROOM, False, z=z - .08)
    zt = z + S
    p.box(xs, w / 2, -.1, .06, 0, .42, "stone", "#b8ad98", .02)
    flank(g, w, D, zt, col, y0=-dp - .34)
    for s in (-1, 1):                                      # the sides beside the stairs
        e = s * w / 2
        a, c = sorted((e, e - s * .3))
        if s > 0:
            p.box(a, c, -dp - .4, -.02, 0, zt, "stuc", col, 0)
        else:
            p.box(a, c, -dp - .4, -.02, z - .3, zt, "stuc", col, 0)
    dwarsdak(p, w, D, zt, 1.7, col=col)
    schoorsteen(p, w * .28, -D * .66, zt + .5, zt + 2.45, "stuc", col, .7, .55, 2)
    g.doos(-w / 2, w / 2, -D, -dp, zt + .9)
    g.doos(xs, w / 2, -dp, 0, zt + .9)
    g.doos(-w / 2, w / 2, -D / 2 - 1.6, -D / 2 + 1.6, zt + 1.7)
    g.deuren = [(m2 - 1.7, -dp, 1.2, 0.), ((x1 + xs) / 2, 0., 1.1, 0.)]
    g.grond = [np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -D), (-w / 2, -D)])]
    return g.klaar()


# ------------------------------------------------------------------ 12: pigeons on the roof, melons on the pavement
def duif(p, x, y, z, yaw=0., s=1., col="#f6f6f2"):
    q = Part()
    ell(q, (0, 0, .16), (.09, .16, .09), col, "fabric", 12, 7)
    ell(q, (0, .13, .27), (.055, .06, .06), col, "fabric", 10, 6)
    q.sweep([(0, .16, .27), (0, .23, .255)], rect(-.012, .012, -.012, .012), "gloss", "#f2a03a", up=(0, 0, 1))
    q.sweep([(0, -.12, .16), (0, -.30, .20)], rect(-.06, .06, -.008, .008), "fabric", tone(col, .9), up=(0, 0, 1))
    for e in (-1, 1):
        q.cyl((e * .03, 0, .09), (e * .03, .01, 0), .008, "gloss", "#e8623a", 5)
        q.ball((e * .045, .165, .285), .010, "gloss", "#1c1c20", 5, 4)
    p.put(q, [(x, y, z)], yaw, s)


def kist(p, x, y, z, c, rng, hel=.35, r=.075, w=.62, d=.44):
    """A sloping crate of fruit."""
    q = Part()
    q.box(-w / 2, w / 2, -d / 2, d / 2, 0, .02, "wood", "#c8935a", 0)
    for a, b, e, f in ((-w / 2, w / 2, -d / 2, -d / 2 + .02), (-w / 2, w / 2, d / 2 - .02, d / 2), (-w / 2, -w / 2 + .02, -d / 2, d / 2), (w / 2 - .02, w / 2, -d / 2, d / 2)):
        q.box(a, b, e, f, 0, .16, "wood", "#d8a86a", 0)
    nx, ny = int((w - .06) / (2 * r)), int((d - .06) / (2 * r))
    for i in range(nx):
        for j in range(ny):
            ell(q, (-w / 2 + .04 + r + i * (w - .08 - 2 * r) / max(1, nx - 1), -d / 2 + .04 + r + j * (d - .08 - 2 * r) / max(1, ny - 1), .10 + .02 * rng.random()), (r, r, r * .95), tone(c, .92 + .16 * rng.random()), "gloss", 9, 6)
    p.put(q, [(x, y, z)], R=rotx(-hel))


def berg12():
    col, l, w = "#f7efe0", LUIK[3], 7.6

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-3.2, .7, .55, 2.6), gat(1.75, 3.05, .14, 2.05, .65)])
        p.box(-3.3, .8, -.5, -.42, .4, 2.75, "ruit07", WHITE, 0)
        p.quad((-1.25, -.40, 1.58), RIGHT, UP, 3.9, 2.05, "ruit07", (0, 0, 1, 1))
        for x in (-3.2, -1.9, -.6, .7):
            p.box(x - .05, x + .05, -.22, -.08, .55, 2.6, "paint", l, .01)
        for z in (.55, 2.58):
            p.box(-3.25, .75, -.22, -.08, z - .05, z + .05, "paint", l, .01)
        from winkels import awning
        awning(p, -3.35, .85, 2.74, 1.25, .5, l, WIT, 9)
        for k, (c, r) in enumerate((("#f28a1f", .07), ("#d8322a", .065), ("#ffd23f", .06), ("#6fb43a", .07), ("#7a3f8a", .05))):
            kist(p, -2.95 + k * .68, .38, .42, c, rng, r=r)
            p.box(-3.25 + k * .68, -2.66 + k * .68, .14, .20, 0, .55, "wood", "#a8703c", 0)
            p.box(-3.25 + k * .68, -2.66 + k * .68, .52, .58, 0, .36, "wood", "#a8703c", 0)
        for k, (x, r) in enumerate(((-3.0, .17), (-2.62, .19), (-2.25, .16))):
            ell(p, (x, .86, r * .95), (r * 1.15, r, r * .95), "#4f9a3a" if k % 2 else "#7fbf4a", "gloss", 14, 9)
        boogdeur(p, 2.4, 1.3, 2.05, "#4f8a3a")
        lampje(p, 1.28, 2.45)
        g.doos(-3.3, .75, 0, .62, .7)
        g.lamp(-1.2, .8, 2.3, 210.)

    def boven(g, p, rng, z):
        o = np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -D), (-w / 2, -D)])
        strook(p, o, [(0, 0), (0, .55), (.06, .57), (.06, .70), (-.34, .70), (-.34, .57), (-.28, .55), (-.28, 0)], "stuc", col, z=z)
        p.plate(dij(o, -.28), (), z + .06, .3, "stone", "#d9a27a")
        # the loft: a little white house on legs with round holes, ledges and pigeons everywhere
        c, zz = (-1.9, -5.4), z + 1.15
        for a in (-1, 1):
            for b in (-1, 1):
                p.box(c[0] + a * .85 - .06, c[0] + a * .85 + .06, c[1] + b * .75 - .06, c[1] + b * .75 + .06, z, zz + .1, "wood", "#7a5434", .01)
        p.box(c[0] - 1., c[0] + 1., c[1] - .9, c[1] + .9, zz, zz + 1.6, "paint", WIT, .02)
        for i in range(4):
            for j in range(2):
                x, v = c[0] - .72 + i * .48, zz + .45 + j * .65
                p.cyl((x, c[1] + .9, v), (x, c[1] + .915, v), .13, "paint", "#2a3138", 16)
                p.box(x - .2, x + .2, c[1] + .9, c[1] + 1.12, v - .20, v - .165, "wood", "#c8573a", 0)
        kapdak(p, c[0] - 1., c[0] + 1., c[1] - .9, c[1] + .9, zz + 1.6, .85, "x", "dakpan", WHITE, "paint", WIT, uit=.25, kop=.2)
        for k in range(9):
            duif(p, c[0] - .72 + (k % 4) * .48, c[1] + 1.0 + .02 * (k % 3), zz + .285 + (k // 4 % 2) * .65, rng.uniform(-1., 1.), 1., ("#f6f6f2", "#e9e4da", "#c9ced6")[k % 3])
        for k in range(6):
            duif(p, -w / 2 + .6 + k * .95 + rng.uniform(-.2, .2), -.12, z + .70, rng.uniform(-.7, .7), 1.1, ("#f6f6f2", "#aab2be", "#f6f6f2")[k % 3])
        for k in range(4):
            duif(p, c[0] - .8 + k * .5, c[1], zz + 2.62, PI / 2 * (k % 2), 1., "#f6f6f2")
        # a hammock between two posts, a parasol, a bench
        A, B = np.array([.4, -1.6, z + 1.35]), np.array([2.9, -3.2, z + 1.35])
        for q in (A, B):
            p.cyl((q[0], q[1], z), (q[0], q[1], z + 1.6), .06, "wood", "#8a6040", 8)
        d = unit(np.cross(B - A, [0, 0, 1]))
        u = np.linspace(0, 1, 13)
        rows = [[A + (B - A) * t + d * e * .42 * math.sin(PI * t) ** .5 + [0, 0, -.75 * math.sin(PI * t) + .10 * abs(e)] for t in u] for e in (-1, -.4, .4, 1)]
        p.sheet(np.array(rows), "fabric", "#ff8f4a", two=True)
        ell(p, tuple((A + B) / 2 + [-.35, .25, -.55]), (.22, .16, .12), "#ffffff", "fabric", 12, 7)
        p.put(parasol("#2f8fd0", "#ffffff", 1.2, 2.4), [(2.6, -5.2, z + .06)])
        bank(p, 2.6, -6.2, z + .06, 0., "#4f8a3a")
        dorpje(p, 3.2, -.75, z + .06, rng, "#c8643a", .24, 1.2)
        g.doos(-w / 2, w / 2, -D, 0, z + .06)
        for y in ((0, -.3), (-D + .3, -D)):
            g.doos(-w / 2, w / 2, y[1], y[0], z + .7)
        g.doos(c[0] - 1., c[0] + 1., c[1] - .9, c[1] + .9, zz + 2.2)
        g.doos(.7, 2.6, -3.0, -1.8, z + .7, z + .5, True)
    return berg("Berg12", w, 212, col, onder, [[ramen_(col, l, 1.0), balk(col, 1.4, l), ramen_(col, l, 1.0)]], 0, dak=False, H=3.55, extra=boven)


# ------------------------------------------------------------------ 13: thin, tall and red, with a rooster on top
def haan(p, x, y, z, s=1.):
    """A golden rooster on an arrow."""
    q = Part()
    q.cyl((0, 0, 0), (0, 0, .75), .02, "paint", IRON, 6)
    q.box(-.55, .5, -.012, .012, .42, .45, "gloss", GOLD, 0)
    q.plate(np.array([(.5, -.10), (.72, 0), (.5, .10)]), (), 0, .02, "gloss", GOLD)
    b = [(-.10, .62), (.12, .60), (.26, .74), (.30, .96), (.42, 1.02), (.34, 1.10), (.30, 1.20), (.18, 1.18), (.14, .98), (.0, .88), (-.16, 1.02), (-.36, 1.08), (-.44, .96), (-.40, .80), (-.24, .70)]
    upright(q, np.array(b), (), .015, .03, "gloss", GOLD)
    upright(q, np.array([(.17, 1.17), (.33, 1.19), (.30, 1.32), (.24, 1.24), (.20, 1.33)]), (), .017, .034, "gloss", "#e8362f")
    p.put(q, [(x, y, z)], .5, s)


def berg13():
    col, l, w = "#d84f3f", "#fff3df", 4.6

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-1.85, -.55, .14, 2.05, .65), gat(.35, 1.85, .95, 2.45)])
        boogdeur(p, -1.2, 1.3, 2.05, "#2f7f8a")
        raam(p, .35, 1.85, .95, 2.45, frame=WIT, soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, .3, 1.9, .12, .36, .78, .2, rng, WIT, COLS[2], 1.)
        lampje(p, -.1, 2.4)
        g.lamp(-.1, .5, 2.4, 140.)

    def rondraam(p, w, h, rng):
        """One big round window with a cross in it."""
        r, v = .82, 1.45
        slab(p, w, h, "stuc", col, [np.array([(r * math.cos(a), v + r * math.sin(a)) for a in np.linspace(0, 2 * PI, 28)[:-1]])])
        ruit(p, -r, r, v - r, v + r, -.22)
        lijn(p, [((r - .03) * math.cos(a), v + (r - .03) * math.sin(a)) for a in np.linspace(0, 2 * PI, 29)], .10, .12, -.06, "paint", WIT)
        lijn(p, [((r + .08) * math.cos(a), v + (r + .08) * math.sin(a)) for a in np.linspace(0, 2 * PI, 29)], .20, .2, .06, "stone", ROOM)
        p.box(-r, r, -.16, -.09, v - .03, v + .03, "paint", WIT, 0)
        p.box(-.03, .03, -.16, -.09, v - r, v + r, "paint", WIT, 0)

    def boven(g, p, rng, z):
        kapdak(p, -w / 2, w / 2, -D, 0, z, 3.4, "y", "dakpan", WHITE, "stuc", col, uit=.32, kop=.34, venster=topraam(.95, .55, 1.45, .4, luik_=l, rng=rng))
        haan(p, 0, -.9, z + 3.55, 1.25)
        schoorsteen(p, 1.0, -5.6, z + 1.5, z + 4.0, "stuc", col, .65, .5, 2)
        g.doos(-w / 2, w / 2, -D, 0, z + 1.5)
        g.doos(-1.1, 1.1, -D, 0, z + 3.1)
    return berg("Berg13", w, 213, col, onder, [[ramen_(col, l, .9), ramen_(col, l, .9)], [balk(col, 1.7, WIT, 1.)], [rondraam]], 0, dak=False, H=3.45, S=2.95, extra=boven)


# ------------------------------------------------------------------ 14: the music shop, with a tuba over its door and a tune on its wall
def tuba(p, x, y, z, s=1., col=GOLD):
    """A golden horn as big as a car: a coil and a wide bell that looks down the street."""
    a = np.linspace(-.5 * PI, 2.2 * PI, 40)
    L = [(.62 * math.cos(t), .10 + .05 * k / 40, .85 + .62 * math.sin(t)) for k, t in enumerate(a)]
    L = [(-.55, .02, .05), (-.25, .06, .12)] + L[2:]
    q = Part()
    q.sweep(np.array(L), rrect(-.10, .10, -.10, .10, .095, 3), "gloss", col, up=(0, 1, 0), scale=np.linspace(.5, 1.25, len(L)), hard=70)
    e, d = np.array(L[-1]), unit(np.array([.1, .75, .75]))
    u = unit(np.cross(d, [1, 0, 0]))
    v = np.cross(d, u)
    prof = [(.12, 0.), (.14, .3), (.20, .6), (.34, .85), (.62, 1.05), (.80, 1.12), (.78, 1.14), (.58, 1.06), (.28, .85), (.10, .5)]
    q.lathe(prof, "gloss", col, 26, (0, 0, 0), 60) if False else None
    b = Part().lathe(prof, "gloss", col, 26, (0, 0, 0), 60)
    q.put(b, [tuple(e)], R=np.column_stack([v, u, d]) if np.linalg.det(np.column_stack([v, u, d])) > 0 else np.column_stack([-v, u, d]))
    for k in range(3):
        q.cyl((-.18 + k * .18, .16, .75), (-.18 + k * .18, .16, 1.15), .055, "gloss", tone(col, .9), 9)
        q.ball((-.18 + k * .18, .16, 1.19), .06, "gloss", "#fff6e0", 8, 6)
    p.put(q, [(x, y, z)], 0., s)


NOOT = ("#e8362f", "#ff9a2e", "#ffd23f", "#4fb86a", "#3f8fd8", "#8a5fd0", "#ff7fb0")


def berg14():
    col, l, w = "#7fb6c8", "#c8573a", 8.4

    def onder(g, p, rng, w, H):
        slab(p, w, H, "stuc", col, [gat(-3.7, -.6, .55, 2.6), gat(1.2, 2.6, .14, 2.05, .70)])
        p.box(-3.8, -.5, -.95, -.90, .4, 2.75, "glowpaint", rgb("#ffe6b8", .45), 0)
        ruit(p, -3.7, -.6, .55, 2.6, -.18, "darkglass", rgb("#cfe6ee")) if False else None
        for x in (-3.7, -2.15, -.6):
            p.box(x - .05, x + .05, -.22, -.08, .55, 2.6, "paint", l, .01)
        for z in (.55, 2.58):
            p.box(-3.75, -.55, -.22, -.08, z - .05, z + .05, "paint", l, .01)
        p.box(-3.75, -.55, -.9, .14, .42, .56, "wood", "#a8703c", .02)
        # behind it: a drum kit, guitars on the wall, a xylophone in seven colours
        p.lathe([(0, 0), (.36, 0), (.36, .34), (0, .34)], "gloss", "#e8362f", 22, (0, 0, 0)) if False else None
        p.cyl((-3.05, -.78, 1.0), (-3.05, -.44, 1.0), .40, "gloss", "#e8362f", 24)
        p.cyl((-3.05, -.442, 1.0), (-3.05, -.425, 1.0), .37, "gloss", WIT, 24)
        for x, zz, r, c in ((-3.35, 1.52, .17, "#ffd23f"), (-2.8, 1.52, .17, "#3f8fd8"), (-2.45, 1.05, .20, "#4fb86a")):
            p.cyl((x, -.6, zz), (x, -.6, zz + .20), r, "gloss", c, 16)
            p.cyl((x, -.6, zz + .20), (x, -.6, zz + .215), r * .96, "gloss", WIT, 16)
        for x, zz in ((-3.5, 1.95), (-2.55, 1.85)):
            p.cyl((x, -.7, .56), (x, -.7, zz), .012, "steel", "#cfd6da", 5)
            ell(p, (x, -.7, zz), (.22, .22, .025), GOLD, "gloss", 18, 4)
        for k, c in enumerate(("#c8573a", "#3f8fd8", "#ffc52e")):
            x = -1.75 + k * .42
            ell(p, (x, -.86, 1.35), (.15, .04, .17), c, "gloss", 16, 7)
            ell(p, (x, -.86, 1.58), (.115, .04, .13), c, "gloss", 16, 7)
            p.cyl((x, -.815, 1.45), (x, -.81, 1.45), .045, "paint", "#2a1c14", 12)
            p.box(x - .022, x + .022, -.88, -.84, 1.68, 2.2, "wood", "#6f4a2a", 0)
            p.box(x - .04, x + .04, -.88, -.845, 2.2, 2.34, "wood", "#3a2618", 0)
        for k in range(7):
            p.box(-1.95 + k * .17, -1.81 + k * .17, -.62 + .015 * k, -.18 - .015 * k, .80, .825, "gloss", NOOT[k], 0)
        for e in (-.52, -.28):
            p.box(-1.98, -.75, e - .02, e + .02, .56, .80, "wood", "#8a5a34", 0)
        boogdeur(p, 1.9, 1.4, 2.05, "#8a4a32")
        lampje(p, 3.05, 2.4)
        tuba(p, 1.9, .12, 2.95, .95)
        g.lamp(-2.1, .5, 2.2, 220.)
        g.lamp(2.9, .5, 2.4, 140.)

    def wijs(p, w, h, rng):
        """A tune on the wall: five lines that wave, a key, and notes in colours."""
        slab(p, w, h, "stuc", col)
        t = np.linspace(-w / 2 + .15, w / 2 - .15, 30)
        f = lambda x: .22 * math.sin(x * 1.3)
        for k in range(5):
            p.sweep([(x, .012, .72 + k * .24 + f(x)) for x in t], rect(-.016, .016, -.012, .012), "paint", WIT, up=(0, 0, 1))
        c = curve([(-w / 2 + .62, .03, .35), (-w / 2 + .42, .03, .5), (-w / 2 + .68, .03, .75), (-w / 2 + .72, .03, 1.75), (-w / 2 + .55, .03, 2.05), (-w / 2 + .46, .03, 1.75), (-w / 2 + .86, .03, 1.2), (-w / 2 + .68, .03, .82), (-w / 2 + .42, .03, 1.05), (-w / 2 + .70, .03, 1.28)], 34)
        p.pipe(c, .035, "gloss", "#ffd23f", 6)
        n = max(3, int((w - 1.4) / .62))
        for k in range(n):
            x = -w / 2 + 1.35 + k * (w - 1.75) / max(1, n - 1)
            v = .72 + .12 * ((k * 5 + 2) % 8) + f(x)
            cc = NOOT[k % 7]
            q = Part()
            ell(q, (0, 0, 0), (.15, .045, .105), cc, "gloss", 14, 7)
            p.put(q, [(x, .04, v)], R=roty(-.35))
            p.box(x + .115, x + .145, .02, .05, v + .03, v + .74, "gloss", cc, 0)
            if k % 3 != 1:
                p.sweep([(x + .13, .035, v + .72), (x + .30, .035, v + .52), (x + .30, .035, v + .32)], rect(-.012, .012, -.03, .03), "gloss", cc, up=(0, 1, 0))
    return berg("Berg14", w, 214, col, onder, [[ramen_(col, l, 1.0), (wijs, 4.6), ramen_(col, l, 1.0)], [ramen_(col, l, .95), balk(col, 1.4, l), balk(col, 1.4, l), ramen_(col, l, .95)]], 1.75, H=3.75)


def lijst():
    return [("Berg7", berg7), ("Berg8", berg8), ("Berg9", berg9), ("Berg10", berg10), ("Berg11", berg11), ("Berg12", berg12), ("Berg13", berg13), ("Berg14", berg14)]


# ------------------------------------------------------------------ more flights of houses
def f_boog(q, W, S, col, l, rng, g):
    """A cellar that stands open with somebody's little car in it, and a door."""
    x0, x1 = -W / 2 + .35, W / 2 - 2.0
    slab(q, W, S, "stuc", col, [gat(x0, x1, .02, 1.6, .7), gat(W / 2 - 1.6, W / 2 - .45, .14, 1.75, .56)])
    lijn(q, [(x0 - .1, .02)] + boog(x0 - .1, x1 + .1, 1.6, .8, 18) + [(x1 + .1, .02)], .2, .2, .05, "stone", ROOM)
    q.box(x0 - .1, x1 + .1, -3.2, -3.1, 0, S - .2, "stuc", "#e9dcc0", 0)
    for x in (x0 - .1, x1):
        q.box(x, x + .1, -3.2, -.3, 0, S - .2, "stuc", "#e2d2b2", 0)
    q.box(x0 - .1, x1 + .1, -3.2, -.3, S - .3, S - .2, "paint", WIT, 0)
    q.box(x0 - .1, x1 + .1, -3.2, 0, -.02, .02, "concrete", "#a8a196", 0)
    ell(q, ((x0 + x1) / 2, -1.6, S - .42), (.14, .14, .10), rgb("#ffe9c0"), "glow", 10, 6)
    auto(q, (x0 + x1) / 2, -1.55, .02, "#e8c23a", min(1., (x1 - x0) / 2.1))
    boogdeur(q, W / 2 - 1.02, 1.15, 1.75, l)


def auto(p, x, y, z, col, s=1.):
    """A small round car, its nose to the street."""
    q = Part()
    sec = lambda b, h, z0: rrect(-b, b, z0, z0 + h, .16, 4)
    q.sweep(np.array([(0, yy, 0) for yy in (-1.35, -1.25, -.7, .55, 1.15, 1.35)]), sec(.68, .50, .28), "gloss", col, up=(0, 0, 1), hard=60, scale=np.array([.86, .97, 1., 1., .96, .82]))
    ell(q, (0, -.28, .80), (.60, .88, .52), col, "gloss", 22, 12)
    ell(q, (0, -.20, .82), (.615, .70, .38), "#22303a", "darkglass", 22, 12)
    for sx in (-1, 1):
        for yy in (-.85, .85):
            q.cyl((sx * .50, yy, .27), (sx * .69, yy, .27), .27, "rubber", "#22262a", 18)
            q.cyl((sx * .69, yy, .27), (sx * .70, yy, .27), .16, "gloss", "#e9edf0", 14)
        ell(q, (sx * .42, 1.27, .60), (.12, .07, .12), rgb("#fff6d8", .4), "glow", 12, 7)
        q.box(sx * .62, sx * .84, .30, .38, .86, .96, "gloss", col, .02)
    q.box(-.58, .58, 1.30, 1.40, .30, .38, "steel", "#dfe5e8", .02)
    q.box(-.22, .22, 1.40, 1.415, .40, .50, "paint", "#ffd23f", 0)
    p.put(q, [(x, y, z)], 0., s)


def f_drie(q, W, S, col, l, rng, g):
    """Three small arches side by side."""
    n = 3
    b = min(.85, (W - 1.) / n - .25)
    xs = [-W / 2 + W * (k + .5) / n for k in range(n)]
    slab(q, W, S, "stuc", col, [gat(x - b / 2, x + b / 2, .75, 1.75, b / 2) for x in xs])
    for x in xs:
        raam(q, x - b / 2, x + b / 2, .75, 1.75, hoog=b / 2, frame=l, soort="stolp", sill=ROOM, lintel=ROOM, rng=rng, kans=.9)
        if rng.random() < .7:
            bloembak(q, x - b / 2, x + b / 2, .12, .32, .65, .18, rng, "#7a4a2a", COLS[rng.integers(0, 4)], 1.)


def f_rond(q, W, S, col, l, rng, g):
    """A round window between two arched doors to the terrace."""
    r, v = .62, 1.55
    ring = np.array([(r * math.cos(a), v + r * math.sin(a)) for a in np.linspace(0, 2 * PI, 25)[:-1]])
    u = W / 2 - .95
    slab(q, W, S, "stuc", col, [ring, gat(-u - .5, -u + .5, .04, 1.8, .5), gat(u - .5, u + .5, .04, 1.8, .5)])
    ruit(q, -r, r, v - r, v + r, -.22)
    for rr, wd, dk, yy, mat, c in ((r - .02, .09, .12, -.06, "paint", WIT), (r + .08, .18, .2, .06, "stone", ROOM)):
        lijn(q, [(rr * math.cos(a), v + rr * math.sin(a)) for a in np.linspace(0, 2 * PI, 25)], wd, dk, yy, mat, c)
    q.box(-r, r, -.16, -.09, v - .025, v + .025, "paint", WIT, 0)
    q.box(-.025, .025, -.16, -.09, v - r, v + r, "paint", WIT, 0)
    for e in (-u, u):
        raam(q, e - .5, e + .5, .04, 1.8, hoog=.5, frame=l, soort="stolp", sill=None, lintel=ROOM, rng=rng, kans=.7)


def t_tafel(p, X0, X1, y0, y1, zt, rng, g):
    """A long table laid for everybody under strings of lights."""
    m, y = (X0 + X1) / 2, (y0 + y1) / 2 + .2
    L = min(2.0, (X1 - X0) / 2 - .9)
    p.box(m - L, m + L, y - .42, y + .42, zt + .72, zt + .78, "wood", "#b9824a", .015)
    p.box(m - L * .96, m + L * .96, y - .30, y + .30, zt + .78, zt + .786, "fabric", "#ffffff", 0)
    for a in (-1, 1):
        p.box(m + a * L * .8 - .05, m + a * L * .8 + .05, y - .35, y + .35, zt, zt + .72, "wood", "#8a5a34", .01)
        p.box(m - L, m + L, y + a * .82 - .16, y + a * .82 + .16, zt + .42, zt + .47, "wood", "#c8935a", .01)
        for b in (-1, 1):
            p.box(m + b * L * .75 - .04, m + b * L * .75 + .04, y + a * .82 - .12, y + a * .82 + .12, zt, zt + .42, "wood", "#8a5a34", 0)
    for k in range(7):
        x, e = m - L * .82 + k * L * .273, .2 if k % 2 else -.2
        p.lathe([(0, .01), (.06, .01), (.12, .03), (.12, .035), (0, .02)], "gloss", ("#ffffff", "#8fd0e8", "#ffd23f")[k % 3], 14, (x, y + e, zt + .78))
        ell(p, (x, y + e, zt + .83), (.07, .07, .045), ("#d8322a", "#f0a03a", "#6fb43a", "#e8d8a0")[k % 4], "fabric", 9, 6)
    p.lathe([(0, 0), (.08, 0), (.10, .13), (.05, .22), (.07, .27), (0, .25)], "gloss", "#3f7fa8", 12, (m, y, zt + .78))
    bloesem(p, (m - .16, y - .12, zt + 1.05), (m + .16, y + .12, zt + 1.3), 9, rng, COLS[1], 1.3)
    for x in (X0 + .35, X1 - .35):
        for v in (y0 - .4, y1 + .5):
            p.cyl((x, v, zt), (x, v, zt + 2.6), .04, "wood", "#7a4a2c", 7)
    for v in (y0 - .4, y1 + .5):
        garland(p, (X0 + .35, v, zt + 2.55), (X1 - .35, v, zt + 2.55), .45, .40, ("#ffdca0", "#ffb0d0", "#a8ecff"), .055)
    garland(p, (X0 + .35, y0 - .4, zt + 2.55), (X1 - .35, y1 + .5, zt + 2.55), .5, .40, ("#ffdca0",), .055)
    g.doos(m - L, m + L, y - .42, y + .42, zt + .78, zt)
    g.lamp(m, y, zt + 2.2, 170.)


def t_bad(p, X0, X1, y0, y1, zt, rng, g):
    """A paddling pool with a duck, a parasol, a lounger, an orange tree in a pot."""
    m, y = (X0 + X1) / 2 - .5, (y0 + y1) / 2 + .3
    for k, c in enumerate(("#2f8fd8", "#ffd23f", "#ff7fa8")):
        t = np.linspace(0, 2 * PI, 25)[:-1]
        p.pipe([(m + 1.12 * math.cos(a), y + .95 * math.sin(a), zt + .11 + k * .17) for a in t], .10, "gloss", c, 8, loop=True)
    p.plate(np.array([(m + 1.08 * math.cos(a), y + .92 * math.sin(a)) for a in np.linspace(0, 2 * PI, 25)[:-1]]), (), zt + .40, .02, "gloss", "#7fdcf0")
    ell(p, (m + .3, y + .2, zt + .50), (.20, .15, .13), "#ffd23f", "gloss", 14, 8)
    p.ball((m + .46, y + .2, zt + .68), .10, "gloss", "#ffd23f", 12, 8)
    p.box(m + .54, m + .64, y + .16, y + .24, zt + .655, zt + .685, "gloss", "#f28a1f", .008)
    p.put(parasol("#ff7fa8", "#ffffff", 1.2, 2.3), [(X1 - 1.2, y1 + 1.2, zt)])
    p.put(chair("#36a6c8"), [(X1 - 1.6, y0 - 1.0, zt)], .6)
    p.lathe([(0, 0), (.26, 0), (.34, .5), (.30, .5), (0, .45)], "gloss", "#c8643a", 14, (X0 + .6, y1 + .7, zt))
    boompje(p, X0 + .6, y1 + .7, zt + .4, .55, 1.0, rng, LOOF[0])
    for k in range(14):
        a, b = rng.uniform(0, 2 * PI), rng.uniform(-.3, .9)
        p.ball((X0 + .6 + .55 * math.cos(a), y1 + .7 + .55 * math.sin(a), zt + 1.8 + b * .5), .06, "gloss", "#f28a1f", 7, 5)
    g.doos(m - 1.1, m + 1.1, y - .95, y + .95, zt + .40, zt)


def stap3():
    """The one with the slide: up the stairs, down the slide, and again."""
    def top(g, p, rng, X0, X1, z):
        for s in (-1, 1):                                  # an arch of flags over the beginning of the slide
            pass
        x = -10.6 / 2 + 1.45 + .6
        y = -11.6 - .4
        for e in (-.62, .62):
            p.cyl((x + e, y, 6.12), (x + e, y, 8.5), .06, "gloss", "#ffcf3a", 8)
        p.pipe(curve([(x - .62, y, 8.45), (x - .3, y, 8.85), (x + .3, y, 8.85), (x + .62, y, 8.45)], 12), .07, "gloss", "#e8362f", 8)
        ell(p, (x, y, 9.12), (.26, .08, .26), rgb("#ffd23f", .4), "glow", 16, 6)
        for k in range(10):
            a = 2 * PI * k / 10
            p.box(x + .33 * math.cos(a) - .03, x + .33 * math.cos(a) + .03, y - .03, y + .03, 9.12 + .33 * math.sin(a) - .03, 9.12 + .33 * math.sin(a) + .03, "glow", rgb("#ffd23f", .4), 0)
    return stap("Stap3", 10.6, 16.0, 221, [("#8fc4d8", LUIK[4]), ("#fbe3a0", LUIK[1]), ("#f2a08a", LUIK[0])], 5.8, 4.4, fronten=[None, f_drie, f_rond], baan=1.2, top=top, terras=[t_tafel, None])


def stap4():
    """A narrow one with a car under it and a lantern room on top."""
    def top(g, p, rng, X0, X1, z):
        # a glass lantern room with a green cap: his own lighthouse
        c = ((X0 + X1) / 2, -13.0)
        o = [(1.25 * math.cos(a), 1.25 * math.sin(a)) for a in np.linspace(0, 2 * PI, 9)[:-1] + PI / 8]
        p.lathe([(1.5, -.2), (1.5, .16), (1.35, .20), (1.3, .9), (1.4, .95), (0, .97)], "stuc", "#fbf6ea", 24, (*c, z), 40)
        for x, y in o:
            p.cyl((c[0] + x, c[1] + y, z + .95), (c[0] + x, c[1] + y, z + 2.45), .05, "paint", "#2f6f62", 7)
        p.lathe([(1.18, .96), (1.18, 2.44)], "darkglass", rgb("#cfe6ee"), 8, (*c, z), 20)
        p.lathe([(1.5, 2.42), (1.55, 2.52), (1.2, 2.9), (.5, 3.35), (.12, 3.5), (0, 3.52)], "gloss", "#3f8f6a", 24, (*c, z), 60)
        p.ball((*c, z + 3.62), .14, "gloss", GOLD, 10, 7)
        ell(p, (*c, z + 1.6), (.28, .28, .42), rgb("#fff0b8"), "glow", 14, 9)
        g.lamp(c[0], c[1] + 1.4, z + 1.7, 260.)
        g.doos(X0, X1, -14.8, -10.6, z + .02)
        g.doos(c[0] - 1.3, c[0] + 1.3, c[1] - 1.3, c[1] + 1.3, z + 2.6)
        zz = np.array([(X0, -10.65), (X1, -10.65), (X1, -14.75), (X0, -14.75)])
        p.plate(zz, (), z + .02, .3, "stone", "#d9a27a")
        strook(p, zz, [(0, -.3), (.08, -.28), (.08, .02), (0, .03)], "stone", ROOM, z=z)
        leuning(p, dij(zz, -.1), z + .02, .95, IRON, True)
        for k in range(4):
            dorpje(p, X0 + .5 + k * (X1 - X0 - 1.) / 3, -11.05, z + .02, rng, ("#c8643a", "#3f7fa8")[k % 2], .18, .8)
    return stap("Stap4", 7.8, 14.8, 222, [("#f7efe0", LUIK[2]), ("#d8907a", LUIK[1]), ("#cfd89a", LUIK[3])], 5.3, 4.2, links=False, fronten=[f_boog, None, f_drie], top=top, dak3=False, terras=[t_bad, None])


def stap5():
    """A broad one: a double front, a table laid for the street, and a little windmill that pumps."""
    def molentje(g, p, rng, X0, X1, z):
        c = (X1 - 1.3, -14.7)
        for a in np.arange(4) * PI / 2 + PI / 4:
            p.cyl((c[0] + .7 * math.cos(a), c[1] + .7 * math.sin(a), z + .4), (c[0] + .12 * math.cos(a), c[1] + .12 * math.sin(a), z + 4.4), .05, "wood", "#e9e4d8", 6)
        for v in (1.5, 2.6, 3.6):
            r = .7 - .58 * (v - .4) / 4.
            p.pipe([(c[0] + r * math.cos(a), c[1] + r * math.sin(a), z + v) for a in np.arange(4) * PI / 2 + PI / 4], .03, "wood", "#e9e4d8", 5, loop=True)
        p.cyl((c[0], c[1] - .3, z + 4.5), (c[0], c[1] + .55, z + 4.5), .07, "gloss", "#e8362f", 8)
        for k in range(12):
            a = 2 * PI * k / 12
            q = Part().box(-.10, .10, -.008, .008, .28, 1.15, "gloss", ("#ffffff", "#e8362f")[k % 2], 0)
            p.put(q, [(c[0], c[1] + .5, z + 4.5)], R=roty(a) @ rotz(.5))
        p.pipe([(c[0] + .95 * math.cos(a), c[1] + .5, z + 4.5 + .95 * math.sin(a)) for a in np.linspace(0, 2 * PI, 21)[:-1]], .02, "gloss", "#e9e4d8", 5, loop=True)
        upright(p, np.array([(-.0, -.05), (.9, -.35), (.9, .35), (0, .05)]) * [0, 0] + np.array([(c[0] - .3, z + 4.3), (c[0] + .3, z + 4.3), (c[0] + .3, z + 4.7), (c[0] - .3, z + 4.7)]), (), c[1] - .3, .02, "gloss", "#e8362f")
    return stap("Stap5", 9.4, 16.0, 223, [("#e0b0c0", LUIK[5]), ("#b8d0b0", LUIK[4]), ("#fbf3e2", LUIK[1])], 5.7, 4.6, links=True, fronten=[f_drie_deur, f_rond, None], top=molentje, terras=[t_bad, t_tafel])


def f_drie_deur(q, W, S, col, l, rng, g):
    """A shop of flowers: buckets on steps before a wide arch, a door beside it."""
    x0, x1 = .1, W / 2 - .5
    slab(q, W, S, "stuc", col, [gat(-W / 2 + .5, -W / 2 + 1.65, .14, 1.85, .57), gat(x0, x1, .55, 1.75, .75)])
    boogdeur(q, -W / 2 + 1.08, 1.15, 1.85, l)
    raam(q, x0, x1, .55, 1.75, hoog=.75, frame=l, soort="roeden", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
    c = ("#ff5f8f", "#ffd23f", "#8a5fd0", "#ffffff", "#e8362f", "#ff9a2e")
    for k in range(3):
        q.box(x0 - .1, x1 + .1, .05 + k * .24, .30 + k * .24, 0, .42 - k * .17, "wood", "#c8935a", .01)
        n = 5
        for i in range(n):
            x, y, z = x0 + .1 + i * (x1 - x0 - .2) / (n - 1), .175 + k * .24, .42 - k * .17
            q.lathe([(0, 0), (.075, 0), (.10, .2), (.085, .2), (0, .17)], "gloss", ("#9fb6c0", "#3f7fa8", "#e9e4d8")[(i + k) % 3], 10, (x, y, z))
            groen(q, (x - .12, y - .1, z + .18), (x + .12, y + .1, z + .40), 12, rng, .10)
            bloesem(q, (x - .13, y - .11, z + .32), (x + .13, y + .12, z + .48), 9, rng, (c[(i + 2 * k) % 6], c[(i + 2 * k) % 6], WHITE), 1.25)
    lampje(q, -W / 2 + 2.05, 2.1)
    g.doos((-1 if W < 0 else 1) * 0 + 1.2, 1.2 + (x1 - x0), 0, .75, .5) if False else None


lijst_ = lijst


def lijst():
    return lijst_() + [("Stap3", stap3), ("Stap4", stap4), ("Stap5", stap5)]
