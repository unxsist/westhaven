"""Three sisters of the row of town houses (Rijhuis), on the same ground: pointed roofs, round roofs, and green stairs. The new city asks for such a row a hundred times."""
import math
from bouw import *
from villa import kapdak, ooievaar, rookschoorsteen
from schuiten import poesje
from oever import *
W, D, H = 18.9, 11.4, 3.3
FR = "#2c3338"


def onder(q, b, s, mat, col, acc, nr, rng, loof, y=0., fr=FR, rond_deur=False):
    """The ground floor of one house: a coloured door in a recess, a tall window, a tree in a tub."""
    dx = -s * b * .27
    u = min(.95, b * .19)
    r0, r1 = sorted((s * .05, s * (b / 2 - .4)))
    boog_ = .55 if rond_deur else 0.
    slab(q, b, H, mat, col, [gat(dx - u, dx + u, .16, 2.75 - boog_, boog_), gat(r0, r1, .55, 2.75)])
    for u0, u1 in ((dx - u, dx - .58), (dx + .58, dx + u)):
        q.box(u0, u1, -1.15, -1.05, .16, 2.75, "paint", acc, 0)
    q.box(dx - .58, dx + .58, -1.15, -1.05, 2.56, 2.75, "paint", acc, 0)
    for t in (-1, 1):
        q.box(dx + t * u, dx + t * (u + .05), -1.1, -.3, .16, 2.75, "paint", acc, 0)
    q.box(dx - u, dx + u, -1.1, 0 if not rond_deur else -.34, 2.7, 2.75, "glow", rgb("#fff0d0", .6), 0)
    voordeur(q, dx, 1.16, .18, 2.56, tone(acc, .80), y=-1.08, licht=False, dubbel=False, trim=fr)
    q.box(dx - u - .15, dx + u + .15, -1.1, .55, 0, .16, "stone", "#c9c6bf", .02)
    words(q, str(nr), dx + s * (u + .64) / 2, -1.03, 1.9, .20, WHITE, .03)      # between the frame of the door and the side of the recess
    raam(q, r0, r1, .55, 2.75, frame=fr, soort="strak", sill=None, lintel=None, rng=rng)
    q.lathe([(0, 0), (.30, 0), (.38, .62), (.30, .62), (0, .56)], "gloss", acc, 18, (dx + s * (u + .5), .45, 0))
    # a small crown of many small leaves: he walks right past it on his way to the bell
    x, h, eigen = dx + s * (u + .5), .9, np.random.default_rng(nr)
    boompje(Part(), x, .45, .56, .55, .9, rng, loof)        # throws the same dice as before: every window of the house stays where it was
    q.cyl((x, .45, .56), (x, .45, .56 + h), .055, "bark", "#7a5a3a", 8)
    for a in np.arange(4) * 1.6 + .4:
        q.cyl((x, .45, .56 + h * .75), (x + .30 * math.cos(a), .45 + .30 * math.sin(a), .56 + h + .34), .028, "bark", "#7a5a3a", 6)
    groen(q, (x - .54, -.09, .56 + h - .12), (x + .54, .99, .56 + h + .86), 560, eigen, .125, loof)
    groen(q, (x - .36, .09, .56 + h + .02), (x + .36, .81, .56 + h + .68), 160, eigen, .15, tuple(tone(c, .72) for c in loof))
    return dx


def rug(g, x0, b, n, mat, col, y=-D, fr=FR):
    for e in range(n):
        g.wand((x0 + b, y), (x0, y), H * e, H, [raamvak(mat, col, min(1.8, b * .34), .7, 2.7, soort="strak", lintel=None, sill=None, frame=fr)] * 2)


def zijden(g, n, links, rechts, y0=0.):
    for a, b_, (mat, col) in (((W / 2, y0), (W / 2, -D), rechts), ((-W / 2, -D), (-W / 2, y0), links)):
        for e in range(n):
            g.wand(a, b_, H * e, H, [blind(mat, col), raamvak(mat, col, 1.2, .8, 2.6, soort="strak", lintel=None, sill=None, frame=FR), blind(mat, col)])


def rijhuis2():
    """Four narrow houses of today with steep pointed roofs, each of its own stuff; behind the glass in the points somebody plays."""
    g = Gebouw("Rijhuis2", W, D, 121)
    p, rng = g.p, g.rng
    b = W / 4
    soort = [("stuc", "#fbf7ee", "#ff8a3a", "#3a4650"), ("wood", "#4a5560", "#ffd23f", "#2f363d"), ("steenlicht", "#e8a08a", "#2f9fb8", "#7a3f34"), ("wood", "#e2b071", "#e8483c", "#46525c")]
    for k, (mat, col, acc, dak) in enumerate(soort):
        x0, s = -W / 2 + b * k, 1 if k % 2 == 0 else -1
        m, y = x0 + b / 2, (0., -.45, 0., -.45)[k]
        q = Part()
        dx = onder(q, b, s, mat, col, acc, 21 + 2 * k, rng, LOOF[(k + 1) % 3])
        q2 = Part()
        if k == 1:
            balkon(mat, col, 1.05, "glas", 2.2, FR, 2.75, None, WHITE, vol=1.2, soortraam="strak", consoles=False, breed=3.9)(q2, b, H, rng)
        elif k == 3:                                       # a window that sticks out, with a bench in it
            slab(q2, b, H, mat, col, [gat(-1.5, 1.5, .45, 2.75)])
            for z0, z1 in ((.27, .45), (2.75, 2.92)):
                q2.box(-1.68, 1.68, -.2, .75, z0, z1, "paint", acc, .02)
            for t in (-1, 1):
                q2.box(*sorted((t * 1.52, t * 1.68)), -.2, .75, .45, 2.75, "paint", acc, .02)
            ruit(q2, -1.52, 1.52, .45, 2.75, .60, "kamerbreed"), achterglas(q2, -1.45, 1.45, .47, 2.7, .60, rng, 1.)
        else:
            raamvak(mat, col, 1.35, .5, 2.75, n=2, tussen=.45, soort="strak", sill=None, lintel=None, frame=FR, bloem=1., kans=1.)(q2, b, H, rng)
        q.put(bak(q2), [(0, 0, H)])
        # the point: a tall gable with a great window, each another one
        h = 5.1

        def venster(v, w_, h_, k=k, acc=acc):
            if k == 0:                                     # three panes that follow the roof
                pts = [(-1.35, .35), (1.35, .35), (1.35, 1.75), (0, 3.45), (-1.35, 1.75)]
                upright(v, np.array(pts), (), -.21, .02, "kamerbreed", (1., 1., 1., 1.))
                lijn(v, pts + pts[:1], .13, .16, -.12, "paint", FR)
                for a in (-.45, .45):
                    v.box(a - .035, a + .035, -.2, -.1, .35, 1.75 + (1.35 - abs(a)) * 1.26 - .05, "paint", FR, 0)
                v.box(-1.35, 1.35, -.2, -.1, 1.70, 1.78, "paint", FR, 0)
                mens(v, .5, -.62, .35, rng, True, .9)
                return [np.array(pts)]
            if k == 1:                                     # a big round eye with a cat in it
                pts = [(1.05 * math.cos(t), 1.75 + 1.05 * math.sin(t)) for t in np.arange(36) / 36 * 2 * PI]
                upright(v, np.array(pts), (), -.21, .02, "kamerbreed", (1., 1., 1., 1.))
                lijn(v, pts + pts[:1], .16, .30, .02, "paint", acc)
                poesje(v, .25, -.12, .98, .3, "#e8923a", .9)
                return [np.array(pts)]
            if k == 2:
                for a in (-.85, .85):
                    raam(v, a - .55, a + .55, .35, 2.0, -.2, FR, "strak", .3, None, None, rng, kans=1.)
                return [gat(a - .55, a + .55, .35, 2.0, .3) for a in (-.85, .85)]
            raam(v, -.8, .8, .3, 2.5, -.2, FR, "strak", .8, None, None, rng, kans=1.)
            return [gat(-.8, .8, .3, 2.5, .8)]
        kapdak(q, -b / 2, b / 2, -D - y, 0., 2 * H, h, "y", "leisteen", dak, mat, col, .02, .16, "#f4efe4" if k != 0 else acc, venster, rng, balken=FR)
        zet(p, q, [(m, y, 0)], 0., 0., rng)
        rug(g, x0, b, 2, mat, col)
        g.doos(x0, x0 + b, -D, y, 2 * H + .2)
        for t in range(6):                                 # the roof as steps, so that nobody lands in the air
            c = b / 2 * (1 - (t + .5) / 6)
            g.doos(m - c, m + c, -D, y, 2 * H + h * (t + .5) / 6, 2 * H)
        g.lamp(m + dx, y - .5, 2.4, 150., "#fff0d0", .2)
    zijden(g, 2, soort[0][:2], soort[3][:2], 0.)
    z = 2 * H + 5.1
    x1, x3 = -W / 2 + b * 1.5, -W / 2 + b * 3.5
    for x, y, c in ((-W / 2 + b * .5 + 1.05, -4.2, "#e8dcc8"), (x3 - 1.05, -6.4, "#d86a4a")):
        p.box(x - .36, x + .36, y - .30, y + .30, z - 3.0, z + .55, "steenlicht", c, .02), p.box(x - .44, x + .44, y - .38, y + .38, z + .5, z + .66, "stone", STONE, .02)
        for e in (-.17, .17):
            p.cyl((x + e, y, z + .6), (x + e, y, z + 1.0), .10, "gloss", "#b5563a", 10)
    ooievaar(p, x3 - 1.05, -6.4, z + .98)
    poesje(p, x1, -1.4, z + .16, 1.2, "#3a3f46", 1., "#ffffff")
    # a hoist in the last point, with somebody's bear on the way up
    p.box(x3 - .07, x3 + .07, -1.0, 1.15, 2 * H + 3.72, 2 * H + 3.92, "wood", "#6a4a30", .01)
    p.cyl((x3, 1.02, 2 * H + 3.72), (x3, 1.02, 2 * H + .5), .016, "fabric", "#e8dcc0", 5)
    p.lathe([(.12, -.05), (.16, 0), (.12, .05)], "gloss", "#ffc52e", 14, (x3, 1.02, 2 * H + 3.66), 50)
    beer(p, x3, 1.02, 2 * H - .52, "#c98a4e")
    from diensten import fiets
    p.put(fiets("#ffd23f"), [(-W / 2 + b - .1, .62, 0)], .06)
    return g.klaar()


def beer(p, x, y, z, c, s=1.):
    """A teddy bear on a rope: his feet hang down."""
    ell(p, (x, y, z + .42 * s), (.27 * s, .22 * s, .33 * s), c, "fabric", 18, 12), ell(p, (x, y + .10 * s, z + .40 * s), (.17 * s, .14 * s, .22 * s), "#f2dcb8", "fabric", 14, 9)
    ell(p, (x, y, z + .92 * s), (.23 * s, .21 * s, .21 * s), c, "fabric", 18, 12), ell(p, (x, y + .18 * s, z + .87 * s), (.10 * s, .09 * s, .08 * s), "#f2dcb8", "fabric", 12, 8), p.ball((x, y + .27 * s, z + .90 * s), .03 * s, "gloss", "#2a1c14", 8, 6)
    for e in (-1, 1):
        ell(p, (x + e * .17 * s, y, z + 1.10 * s), (.08 * s, .05 * s, .08 * s), c, "fabric", 10, 8), p.ball((x + e * .08 * s, y + .195 * s, z + .97 * s), .025 * s, "gloss", "#14161c", 7, 5)
        ell(p, (x + e * .30 * s, y + .06 * s, z + .52 * s), (.09 * s, .09 * s, .20 * s), c, "fabric", 12, 8), ell(p, (x + e * .14 * s, y + .10 * s, z + .10 * s), (.10 * s, .13 * s, .15 * s), c, "fabric", 12, 8)


def rijhuis3():
    """Three houses with round roofs like loaves of bread, of shining tiles, with round windows, striped awnings and a ball that lies in the gutter."""
    g = Gebouw("Rijhuis3", W, D, 131)
    p, rng = g.p, g.rng
    b = W / 3
    soort = [("#bfe6d8", "#ff7f8a", "#3fa89a"), ("#fff3dc", "#3f9fd8", "#e8735a"), ("#f8c6cf", "#ffc52e", "#5a86c8")]
    R = 2.7
    for k, (col, acc, dak) in enumerate(soort):
        mat = "stuc"
        x0, s = -W / 2 + b * k, (1, -1, 1)[k]
        m, y = x0 + b / 2, (0., -.35, 0.)[k]
        q = Part()
        dx = onder(q, b, s, mat, col, acc, 41 + 2 * k, rng, LOOF[(k * 2 + 1) % 4], rond_deur=True)
        r0, r1 = sorted((s * .05, s * (b / 2 - .4)))
        # a striped awning over the window
        for j in range(8):
            u0, u1 = r0 - .1 + (r1 - r0 + .2) * j / 8, r0 - .1 + (r1 - r0 + .2) * (j + 1) / 8
            t = np.linspace(0, 1, 7)
            P = np.array([[(u, .02 + 1.05 * math.sin(v * 1.35), 3.12 - .62 * (1 - math.cos(v * 1.45))) for u in (u0, u1)] for v in t])
            q.sheet(P, "fabric", (acc, "#ffffff")[j % 2], None, True, False, two=True)
        # above: a wide balcony or round windows
        q2 = Part()
        if k == 1:
            balkon(mat, col, 1.15, "glas", 2.8, FR, 2.75, None, WHITE, vol=1.5, soortraam="strak", consoles=False, breed=5.2)(q2, b, H, rng)
        else:
            C = [(-1.55, 1.62), (1.55, 1.62)]
            ringen = [np.array([(cx + .98 * math.cos(t), cz + .98 * math.sin(t)) for t in np.arange(36) / 36 * 2 * PI]) for cx, cz in C]
            slab(q2, b, H, mat, col, ringen)
            for (cx, cz), o in zip(C, ringen):
                upright(q2, o, (), -.21, .02, "kamerbreed", (1., 1., 1., 1.)), lijn(q2, [tuple(v) for v in o] + [tuple(o[0])], .17, .32, .03, "gloss", acc)
                achterglas(q2, cx - .62, cx + .62, cz - .72, cz + .62, -.21, rng, 1.)
                q2.box(cx - .03, cx + .03, -.2, -.12, cz - .95, cz + .95, "paint", WHITE, 0), q2.box(cx - .95, cx + .95, -.2, -.12, cz - .03, cz + .03, "paint", WHITE, 0)
        q.put(bak(q2), [(0, 0, H)])
        # the round roof: a wall with a round top, a great round-headed window, tiles in rows over it
        z, B = 2 * H, b / 2
        A = np.linspace(0, PI, 41)
        rond_ = lambda r, h: [(r * math.cos(a), h * math.sin(a) ** .92 if 0 < a < PI else 0.) for a in A]
        ruit_ = [(-1.7, .4)] + [(1.7 * math.cos(a), .75 + 1.25 * math.sin(a)) for a in np.linspace(PI, 0, 25)] + [(1.7, .4)]
        ruit_ = np.array(ruit_)[::-1]
        wand_ = np.array([(-B + .02, 0)] + [(-(B - .02) * math.cos(a), max(0., R * math.sin(a) ** .92)) for a in np.linspace(.02, PI - .02, 41)] + [(B - .02, 0)])[::-1]
        q.put(upright(Part(), wand_, [ruit_], 0, .34, mat, col), [(0, 0, z)]), q.put(upright(Part(), wand_, (), 0, .30, mat, col), [(0, -D - y + .30, z)], PI)
        v = Part()
        upright(v, ruit_, (), -.21, .02, "kamerbreed", (1., 1., 1., 1.)), lijn(v, [tuple(e) for e in ruit_] + [tuple(ruit_[0])], .16, .20, -.08, "paint", FR)
        for a in (-.6, .6):
            v.box(a - .035, a + .035, -.2, -.1, .4, .75 + 1.25 * math.sqrt(1 - (a / 1.7) ** 2), "paint", FR, 0)
        achterglas(v, -1.5, 1.5, .42, 1.8, -.21, rng, 1.)
        q.put(v, [(0, 0, z)])
        L = D + y
        rijen_ = 26
        for j in range(rijen_):                            # rows of glazed tiles, each a little over the one below
            a0, a1 = PI * j / rijen_, PI * (j + 1) / rijen_
            op = lambda a, o: (-(B + o) * math.cos(a), (R + o) * max(0., math.sin(a)) ** .92)
            lo, hi = (a0, a1) if a0 < PI / 2 else (a1, a0)
            (xl, zl), (xh, zh) = op(lo, .13), op(hi, .06)
            Y = np.linspace(.22, -L - .05, 15)
            P = np.array([[(xl, yy, z + zl) for yy in Y], [(xh, yy, z + zh) for yy in Y]])
            c = tone(dak, 1. + .10 * math.sin(j * 2.7 + k))
            q.sheet(P, "gloss", c, None, False, False, two=True)
        for yy in (.22, -L - .05):
            q.pipe([(-(B + .08) * math.cos(a), yy, z + (R + .08) * max(0., math.sin(a)) ** .92) for a in A], .10, "gloss", WHITE, 9)
        zet(p, q, [(m, y, 0)], 0., 0., rng)
        rug(g, x0, b, 2, mat, col)
        g.doos(x0, x0 + b, -D, y, 2 * H + .15)
        for t in range(6):
            h_ = (t + .5) / 6
            c = B * math.sqrt(max(0., 1 - h_ ** 2))
            g.doos(m - c, m + c, -D, y, 2 * H + R * (t + 1) / 6, 2 * H)
        g.lamp(m + dx, y - .5, 2.4, 150., "#fff0d0", .2)
    zijden(g, 2, ("stuc", soort[0][0]), ("stuc", soort[2][0]))
    # a ball between two roofs, a kite on a chimney, a cat that lies on top
    q = Part()
    ST = [(PI * i / 12) for i in range(13)]
    for i in range(6):
        a0, a1 = i * PI / 3, (i + 1) * PI / 3
        P = np.array([[(.52 * math.sin(t) * math.cos(a), .52 * math.sin(t) * math.sin(a), .52 * math.cos(t)) for a in np.linspace(a0, a1, 7)] for t in ST])
        q.sheet(P, "gloss", ("#e8362f", "#ffffff", "#2f7fd0", "#ffffff", "#ffc52e", "#ffffff")[i], None, True, False)
    p.put(q, [(-W / 2 + b, -2.6, 2 * H + .98)], R=rotx(.6))
    for x, y in ((W / 2 - b * .5 + 1.2, -7.0),):
        p.box(x - .4, x + .4, y - .35, y + .35, 2 * H + 1.6, 2 * H + 3.5, "stuc", "#fff6e8", .03), p.box(x - .48, x + .48, y - .43, y + .43, 2 * H + 3.45, 2 * H + 3.62, "stone", STONE, .02)
        p.cyl((x, y, 2 * H + 3.6), (x, y, 2 * H + 4.1), .15, "gloss", "#b5563a", 12)
        q = Part()                                         # the kite
        q.plate(np.array([(0, -.75), (.5, .15), (0, .6), (-.5, .15)]), (), .02, .04, "fabric", "#ff5f8a"), q.box(-.5, .5, .14, .17, .02, .04, "wood", "#c9a070", 0), q.box(-.015, .015, -.75, .6, .02, .04, "wood", "#c9a070", 0)
        p.put(q, [(x - .55, y + .35, 2 * H + 3.35)], R=STAND @ rotz(.5))
        for i in range(5):
            p.box(x - .95 - .16 * i, x - .80 - .16 * i, y + .30, y + .32, 2 * H + 2.62 - .22 * i, 2 * H + 2.74 - .22 * i, "fabric", ("#ffd23f", "#4fc0c8")[i % 2], 0)
    poesje(p, 0, -1.2, 2 * H + R + .10, .4, "#e8923a", 1.05)
    from diensten import fiets
    p.put(fiets("#3fa89a"), [(-W / 2 + b - .3, .62, 0)], .08), p.put(fiets("#ff7f8a"), [(W / 2 - b - .2, .62, 0)], PI - .05)
    return g.klaar()


def rijhuis4():
    """The green stairs: three houses whose floors lie back one behind the other, every step a garden, with trees, hammocks and people who water their plants."""
    g = Gebouw("Rijhuis4", W, D, 141)
    p, rng = g.p, g.rng
    b, S = W / 3, 2.35
    soort = [("wood", "#d9a566", "#4fa86a"), ("stuc", "#ffffff", "#ff9a3a"), ("wood", "#b98458", "#e85f7a")]
    for k, (mat, col, acc) in enumerate(soort):
        x0, s = -W / 2 + b * k, (1, -1, 1)[k]
        m = x0 + b / 2
        q = Part()
        dx = onder(q, b, s, mat, col, acc, 61 + 2 * k, rng, LOOF[(0, 1, 2)[k]])
        for e in (1, 2):
            z, y = H * e, -S * e
            v = Part()
            slab(v, b, H, mat, col, [gat(-b / 2 + .75, b / 2 - .75, .12, 2.72)])
            ruit(v, -b / 2 + .75, b / 2 - .75, .12, 2.72, -.22, "kamerbreed"), achterglas(v, -b / 2 + .9, b / 2 - .9, .14, 2.65, -.22, rng, 1.)
            for a in np.linspace(-b / 2 + .75, b / 2 - .75, 4):
                v.box(a - .045, a + .045, -.24, -.10, .12, 2.72, "paint", FR, 0)
            v.box(-b / 2 + .75, b / 2 - .75, -.24, -.10, 2.64, 2.74, "paint", FR, 0), v.box(-b / 2 + .75, b / 2 - .75, -.24, -.10, .10, .20, "paint", FR, 0)
            q.put(bak(v), [(0, y, z)])
            terras(q, -b / 2, b / 2, y, y + S, z, acc, rng, (k + e) % 4)
        z = 3 * H                                          # the roof: a meadow with a tree
        terras(q, -b / 2, b / 2, -D, -2 * S, z, acc, rng, 4 + k)
        zet(p, q, [(m, 0, 0)], 0., 0., rng)
        rug(g, x0, b, 3, mat, col)
        for e in range(3):
            g.doos(x0, x0 + b, -D, -S * e, H * (e + 1) + .06, H * e if e else 0.)
        for e in range(3):                                 # the trough along the edge
            g.doos(x0, x0 + b, -S * e - .42, -S * e + .10, H * (e + 1) + .62, H * (e + 1))
        for e in range(1, 3):                              # wall between two gardens
            for x in (x0, x0 + b):
                g.doos(x - .06, x + .06, -S * e, -S * (e - 1), H * e + 1.1, H * e)
        g.lamp(m + dx, -.5, 2.4, 150., "#fff0d0", .2)
    for t, (mat, col) in ((-1, soort[0][:2]), (1, soort[2][:2])):
        for e in range(3):
            y = -S * e
            rij = [raamvak(mat, col, 1.2, .8, 2.6, soort="strak", lintel=None, sill=None, frame=FR), blind(mat, col)]
            a, c = (W / 2, y), (W / 2, -D)
            g.wand(*((a, c) if t > 0 else ((-W / 2, -D), (-W / 2, y))), H * e, H, rij if t > 0 else rij[::-1])
    from diensten import fiets
    p.put(fiets("#ff9a3a"), [(-W / 2 + b - .3, .62, 0)], .08), p.put(fiets("#4fa86a"), [(W / 2 - .95, .62, 0)], .02)
    return g.klaar()


def terras(q, x0, x1, y0, y1, z, acc, rng, soort):
    """One step of the green stairs: boards, a trough with a hanging hedge along the edge, and what somebody does there."""
    q.box(x0, x1, y0, y1 + .10, z - .34, z, "stuc", "#fbf8f0", .02), q.box(x0 + .1, x1 - .1, y0, y1 - .40, z, z + .06, "teak", WHITE, 0)
    q.box(x0 + .02, x1 - .02, y1 - .40, y1 + .10, z, z + .52, "stuc", "#fbf8f0", .03)
    groen(q, (x0 + .05, y1 - .38, z + .42), (x1 - .05, y1 + .08, z + 1.0), 250, rng, .20), bloesem(q, (x0 + .1, y1 - .3, z + .6), (x1 - .1, y1 + .14, z + 1.05), 26, rng, COLS[int(rng.integers(0, 4))], 1.5)
    groen(q, (x0 + .15, y1 + .06, z - .75), (x1 - .15, y1 + .24, z + .5), 420, rng, .20)          # it hangs over the edge
    for x in (x0, x1):
        q.box(x - .05, x + .05, y0, y1 - .38, z, z + 1.1, "wood", "#a8703c", .01)
    m, y, f = (x0 + x1) / 2, (y0 + y1 - .4) / 2, z + .06
    t = int(rng.integers(0, 3))
    if soort == 0:                                         # a hammock between two trees
        boompje(q, x0 + .8, y, f, .75, 1.7, rng, LOOF[1], .07), boompje(q, x1 - .8, y, f, .75, 1.6, rng, LOOF[2], .07)
        from verre import hangmat
        hangmat(q, (x0 + .85, y, f + 1.2), (x1 - .85, y, f + 1.2), acc, "#fff4d8", .6)
    elif soort == 1:
        q.put(parasol(acc, "#ffffff", 1.05, 2.3), [(m - .9, y, f)]), q.put(chair("#ffffff"), [(m - 1.7, y - .1, f), (m - .1, y - .1, f)], [PI / 2, -PI / 2]), mens(q, m + 1.4, y + .1, f, rng, True, .95)
        boompje(q, x1 - .6, y - .3, f, .6, 1.3, rng, LOOF[0], .06)
    elif soort == 2:                                       # somebody with a watering can among pots
        mens(q, m - .5, y, f, rng, False, .95)
        for i, x in enumerate(np.linspace(m + .3, x1 - .6, 4)):
            q.lathe([(0, 0), (.15, 0), (.21, .32), (.16, .32), (0, .28)], "gloss", ("#c8643a", "#ffffff", acc, "#4f9fd0")[i], 12, (x, y - .3 + .4 * (i % 2), f)), groen(q, (x - .2, y - .5 + .4 * (i % 2), f + .3), (x + .2, y - .1 + .4 * (i % 2), f + .9), 40, rng, .15), bloesem(q, (x - .2, y - .5 + .4 * (i % 2), f + .6), (x + .2, y - .1 + .4 * (i % 2), f + .95), 6, rng, COLS[i], 1.5)
        boompje(q, x0 + .7, y, f, .7, 1.5, rng, LOOF[3 if t == 0 else 2], .07)
    elif soort == 3:                                       # a paddling pool with a duck
        q.lathe([(.95, 0), (1.12, .06), (1.18, .18), (1.12, .30), (.98, .32), (.92, .22)], "gloss", acc, 28, (m, y, f)), q.lathe([(.95, .22), (0, .22)], "glow", rgb("#6fd8f0", .35), 28, (m, y, f))
        ell(q, (m + .3, y + .1, f + .32), (.16, .22, .12), "#ffd23f", "gloss", 14, 9), q.ball((m + .3, y + .26, f + .48), .10, "gloss", "#ffd23f", 12, 8), ell(q, (m + .3, y + .38, f + .46), (.05, .07, .02), "#ff8a2a", "gloss", 9, 6)
        boompje(q, x0 + .65, y, f, .65, 1.4, rng, LOOF[1], .06), q.put(chair(acc), [(x1 - .7, y, f)], [-PI / 2 - .4])
    else:                                                  # the roof
        n = rng.integers(0, 3)
        q.box(x0 + .4, x1 - .4, y0 + .4, y0 + 3.4, f, f + .10, "turf", "#8fc04a", .03)
        boompje(q, m - 1.4, y0 + 1.7, f, 1.35, 2.3, rng, LOOF[(0, 1, 3)[soort - 4]], .12), boompje(q, m + 1.7, y0 + 1.4, f, .9, 1.7, rng, LOOF[2], .09)
        bloesem(q, (x0 + .5, y0 + .5, f + .12), (x1 - .5, y0 + 3.3, f + .35), 40, rng, COLS[int(n)], 1.2)
        if soort == 5:                                     # a tent
            c = (m + .4, y0 + 5.1)
            q.lathe([(1.15, 0), (.05, 1.75), (0, 1.75)], "fabric", "#ffcf3a", 6, (*c, f), 20), q.lathe([(1.17, .55), (.80, 1.05)][::-1], "fabric", "#ffffff", 6, (*c, f), 20)
        elif soort == 4:
            q.put(table(.45), [(m + .3, y0 + 5.0, f)]), q.put(chair("#ffffff"), [(m - .5, y0 + 5.0, f), (m + 1.1, y0 + 5.0, f)], [PI / 2, -PI / 2]), q.put(parasol("#ff7fa8", "#ffffff", 1.2, 2.4), [(m + .3, y0 + 5.0, f)])
        else:                                              # bees
            for i in range(3):
                q.box(m - 1.2 + i * .95, m - .55 + i * .95, y0 + 4.7, y0 + 5.3, f + .25, f + 1.0, "wood", ("#ffd23f", "#8fd0e8", "#ffffff")[i], .03), q.box(m - 1.27 + i * .95, m - .48 + i * .95, y0 + 4.63, y0 + 5.37, f + 1.0, f + 1.08, "steel", "#c8ccd0", .01), q.box(m - 1.1 + i * .95, m - .65 + i * .95, y0 + 5.30, y0 + 5.31, f + .32, f + .36, "paint", "#2a2420", 0)
                for e in (-.25, .25):
                    q.box(m - .875 + i * .95 + e - .03, m - .875 + i * .95 + e + .03, y0 + 4.8, y0 + 5.2, f, f + .25, "wood", "#8a6a48", 0)


def lijst():
    return [("Rijhuis2", rijhuis2), ("Rijhuis3", rijhuis3), ("Rijhuis4", rijhuis4)]
