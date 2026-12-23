"""What stands between the houses on a slope: a garden wall, a gate in it, a wall that holds the earth back, a flight of stairs."""
from bouw import *
from berg import bougain, dorpje, ROOM, PAARS

ST = "#b9ae9c"


def kapje(p, x0, x1, z, d=.40, y=0., rng=None):
    """A row of roof tiles on top of a wall, sloping to both sides."""
    m = y - d / 2
    for s in (-1, 1):
        a = m + s * (d / 2 + .10)
        vlak(p, [(x0, a, z), (x1, a, z), (x1, m, z + .20), (x0, m, z + .20)], np.array([(x0 + x1) / 2, m, z - .5]), "dakpan", WHITE)
    p.box(x0, x1, y - d - .10, y + .10, z - .06, z, "stone", ROOM, .01)
    p.cyl((x0, m, z + .20), (x1, m, z + .20), .075, "dakpan", WHITE, 8)
    for x, t in ((x0, -1), (x1, 1)):
        P = np.array([(x, y + .10, z), (x, y - d - .10, z), (x, m, z + .20)])
        f = np.cross(P[1] - P[0], P[2] - P[0])
        p.add("stone", P, np.array([(0, 1, 2) if f[0] * t > 0 else (0, 2, 1)]), None, None, rgb(ROOM))


def muur():
    g = Gebouw("Muur", 4.0, .4, 321)
    g.voet = None
    p, rng = g.p, g.rng
    p.box(-2, 2, -.40, 0, -DIEP, .5, "blok", ST, 0)
    p.box(-2, 2, -.36, -.04, .5, 1.8, "stuc", "#f3e3c4", 0)
    p.box(-2, 2, -.42, .02, .46, .54, "stone", ROOM, .01)
    kapje(p, -2, 2, 1.80)
    bougain(p, -1.2, 0, 1.7, rng, 2.2, 1)
    groen(p, (.2, -.45, 1.7), (1.9, .12, 2.35), 150, rng, .16)
    bloesem(p, (.2, -.3, 1.9), (1.9, .16, 2.4), 24, rng, PAARS, 1.6)
    dorpje(p, 1.5, .28, 0, rng, "#3f7fa8", .2, .9)
    g.doos(-2, 2, -.4, 0, 2.0)
    g.deuren = [(0., 0., 0., 0.)]
    return g.klaar()


def poortje():
    g = Gebouw("Poortje", 2.6, .4, 322)
    g.voet = None
    p, rng = g.p, g.rng
    p.box(-1.3, 1.3, -.40, 0, -DIEP, -.02, "blok", ST, 0)
    p.box(-.8, .8, -.44, .06, -.06, .02, "stone", "#c4bcae", 0)
    for s in (-1, 1):
        x0, x1 = sorted((s * 1.3, s * .80))
        p.box(x0, x1, -.40, 0, 0, .5, "blok", ST, 0)
    upright(p, np.array([(-1.3, 0), (-.8, 0)] + boog(-.8, .8, 1.65, .75) + [(.8, 0), (1.3, 0), (1.3, 2.75), (-1.3, 2.75)]), (), -.04, .32, "stuc", "#f3e3c4")
    for y in (0.,):
        lijn(p, [(-.9, .02)] + boog(-.9, .9, 1.65, .85, 18) + [(.9, .02)], .2, .46, .03, "stone", ROOM)
    p.box(-1.3, 1.3, -.42, .02, 2.72, 2.80, "stone", ROOM, .01)
    kapje(p, -1.3, 1.3, 2.80)
    # wings of iron, standing open
    for s in (-1, 1):
        q = Part()
        for x in np.linspace(.04, .74, 7):
            q.cyl((x, 0, .10), (x, 0, 1.55 + .35 * math.sin(x * 2.0)), .014, "paint", IRON, 5)
        for z in (.12, .8, 1.5):
            q.box(.02, .76, -.012, .012, z, z + .035, "paint", IRON, 0)
        q.pipe([(.4 + .16 * math.cos(a), 0, 1.12 + .16 * math.sin(a)) for a in np.linspace(0, 2 * PI, 17)[:-1]], .013, "gloss", GOLD, 5, loop=True)
        p.put(q, [(s * .78, -.36, 0)], -PI / 2 + s * .25)
    p.pipe(curve([(0, .02, 2.62), (0, .25, 2.7), (0, .36, 2.58)], 7), .016, "paint", IRON, 6)
    p.lathe([(0, -.30), (.08, -.30), (.12, -.05), (.04, .04), (0, .08)], "glow", rgb("#ffdf9f"), 8, (0, .36, 2.52), hard=20)
    p.lathe([(.04, .04), (.15, -.04), (.15, -.02), (.02, .12)], "paint", IRON, 8, (0, .36, 2.52), hard=20)
    klim = np.random.default_rng(5)
    bougain(p, -1.12, 0, 2.6, klim, 1.8, 1, ("#ff6f9a", "#ffffff", "#ff9ac0"))
    for s in (-1, 1):
        x0, x1 = sorted((s * 1.3, s * .80))
        g.doos(x0, x1, -.4, 0, 3.0)
    g.doos(-.85, .85, -.4, 0, 3.0, 2.3)
    g.lamp(0, .4, 2.3, 110.)
    g.deuren = [(0., 0., 1.5, 0.)]
    return g.klaar()


def keermuur():
    """Its top is the floor of the garden behind it, its face looks down to the street: blind arches, buttresses, green."""
    w, d, h = 6.0, .9, 4.2
    g = Gebouw("Keermuur", w, d, 323)
    g.voet = None
    p, rng = g.p, g.rng
    q = Part()
    slab(q, w, h, "blok", ST, [gat(x - 1.05, x + 1.05, .2, 2.3, .95) for x in (-1.5, 1.5)], dik=.5)
    p.put(bak(q), [(0, 0, -h)])
    p.box(-w / 2, w / 2, -d, -.42, -h, 0, "blok", tone(ST, .88), 0)
    for x in (-1.5, 1.5):
        q = Part()
        lijn(q, [(x - 1.15, .2)] + boog(x - 1.15, x + 1.15, 2.3, 1.05, 16) + [(x + 1.15, .2)], .24, .2, .06, "stone", tone(ST, 1.15))
        q.box(x - 1.05, x + 1.05, -.45, .10, 0, .2, "stone", tone(ST, 1.1), .02)
        p.put(q, [(0, 0, -h)])
    for x in (-w / 2, 0.):                                 # one buttress per half, so that two of these join
        p.box(x + .02, x + .62, -.1, .42, -h, -h + 1.9, "stone", tone(ST, .94), .05)
        p.box(x + .08, x + .56, -.1, .24, -h + 1.88, -.7, "stone", tone(ST, .98), .05)
    p.box(-w / 2, w / 2, -d - .02, .12, -.10, .10, "stone", ROOM, .02)
    p.box(-w / 2, w / 2, -d + .1, -.05, .10, .62, "blok", ST, 0)
    p.box(-w / 2, w / 2, -d + .02, .03, .62, .74, "stone", ROOM, .015)
    # a niche with a fountain head, a niche with flowers; green that hangs over the edge
    dorpje(p, 1.5, -.12, -h + .2, rng, "#c8643a", .34, 1.5)
    p.lathe([(0, 0), (.42, 0), (.55, .16), (.48, .16), (0, .10)], "stone", tone(ST, 1.2), 20, (-1.5, -.10, -h + .75))
    p.cyl((-1.5, -.10, -h + .2), (-1.5, -.10, -h + .8), .14, "stone", tone(ST, 1.1), 12)
    p.lathe([(.46, .13), (0, .13)], "glow", rgb("#6fc8dc", .18), 20, (-1.5, -.10, -h + .75))
    ell(p, (-1.5, -.38, -h + 2.0), (.22, .16, .25), GOLD, "gloss", 16, 9)
    for s in (-1, 1):
        ell(p, (-1.5 + s * .09, -.23, -h + 2.06), (.035, .02, .045), "#1c1c20", "gloss", 8, 5)
        ell(p, (-1.5 + s * .17, -.38, -h + 2.2), (.07, .06, .09), GOLD, "gloss", 9, 6)
    p.pipe(curve([(-1.5, -.24, -h + 1.9), (-1.5, -.10, -h + 1.75), (-1.5, -.06, -h + .9)], 8), .022, "glow", rgb("#bfeaf4", .1), 6)
    for x in np.arange(-w / 2 + .4, w / 2, .62):
        l = rng.uniform(.5, 1.9)
        groen(p, (x - .34, -.05, -l), (x + .34, .30, .55), int(60 + 30 * l), rng, .16, droop=.5)
        if rng.random() < .55:
            bloesem(p, (x - .3, .1, -l * .8), (x + .3, .34, .5), 9, rng, PAARS if rng.random() < .6 else COLS[0], 1.5)
    g.doos(-w / 2, w / 2, -d, 0, .1)
    g.doos(-w / 2, w / 2, -d + .1, -.05, .72)
    g.deuren = [(0., 0., 0., 0.)]
    return g.klaar()


def trapstraat():
    """Sixteen steps between two low walls, with flower pots and lamps: 2.72 m up over 6.4 m."""
    w, L, n, h = 3.2, 6.4, 16, .17
    g = Gebouw("Trapstraat", w, L, 324)
    g.voet = None
    p, rng = g.p, g.rng
    b = w / 2 - .30
    T = L / n
    for k in range(n):
        p.box(-b, b, -L, -T * k, h * k - (.0 if k else 1.2), h * (k + 1), "stone", tone("#cbbfa9", 1. + .06 * (k % 2)), .015) if k in (0,) else p.box(-b, b, -T * (k + 1) - .05, -T * k, h * k - .3, h * (k + 1), "stone", tone("#cbbfa9", 1. + .06 * (k % 2)), .015)
        if k % 2 == 0:                                     # a coloured tile in every other riser
            for x in np.linspace(-b + .2, b - .2, 8):
                p.box(x - .10, x + .10, -T * k, -T * k + .008, h * k + .03, h * (k + 1) - .03, "gloss", ("#3f8fc8", "#ffffff", "#ffc52e", "#e8573a")[int(k / 2 + x * 3) % 4], 0)
    p.box(-b, b, -L, -.4, -DIEP, -.02, "blok", ST, 0)
    for s in (-1, 1):
        x0, x1 = sorted((s * b, s * w / 2))
        P = np.array([(0, -DIEP), (0, .62), (-L, .62 + h * n), (-L, -DIEP)])
        q = Part()
        q.plate(P[::-1], (), 0., .30, "stuc", "#f3e3c4")
        for mat, l in q.mats.items():
            for c in l:
                V = c[0]
                p.add(mat, np.column_stack([V[:, 2] + x1, V[:, 0], V[:, 1]]), c[1], None, None, c[4][0, 0] if c[4].ndim == 3 else c[4][0])
        m = (x0 + x1) / 2
        p.sweep([(m, .04, .66), (m, -L, .66 + h * n)], rrect(-.20, .20, -.06, .06, .04, 2), "stone", ROOM, up=(0, 0, 1))
        for t in (.12, .55):
            y, z = -L * t, .72 + h * n * t
            dorpje(p, m, y, z + .0, rng, ("#c8643a", "#3f7fa8")[t > .3], .13, .55)
        p.box(m - .17, m + .17, -.22, .10, 0, 1.0, "stone", ROOM, .03)
        for i in range(8):
            g.doos(x0, x1, -L * (i + 1) / 8, -L * i / 8, .66 + h * n * (i + .7) / 8)
    p.lathe([(0, 0), (.10, .02), (.17, .28), (.05, .40), (0, .44)], "glow", rgb("#ffdf9f"), 8, (b + .15, -.06, 1.02), hard=20)
    p.lathe([(.19, .28), (.19, .31), (.03, .50), (0, .50)], "paint", IRON, 8, (b + .15, -.06, 1.02), hard=20)
    p.lathe([(0, 0), (.16, 0), (.22, .30), (.17, .30), (0, .26)], "gloss", "#c8643a", 14, (-b - .15, -.06, 1.0))
    groen(p, (-b - .42, -.32, 1.22), (-b + .12, .2, 1.75), 60, rng, .15)
    for k in range(0, n, 2):
        g.doos(-b, b, -T * (k + 2) - (.0), -T * k, h * (k + 1.5), 0, True)
    g.lamp(b + .15, -.06, 1.6, 120.)
    g.deuren = [(0., 0., 2.6, 0.)]
    return g.klaar()


def lijst():
    return [("Muur", muur), ("Poortje", poortje), ("Keermuur", keermuur), ("Trapstraat", trapstraat)]
