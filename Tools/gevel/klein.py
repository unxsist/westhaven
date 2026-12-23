"""Three very small houses, for the lots where nothing else of ours fits (6.9 m wide, 5.9 deep): a cottage that is mostly roof, a wooden cube with a goat on
its green roof, and a house like a nesting box, with somebody very big looking out of the hole."""
import math
from bouw import *
from villa import deurvak, kapdak, topraam, latten, met, gaten_van, hoekstijl, rechthoek
from berg import boogdeur, dorpje, WIT, ROOM, LUIK
from verre2 import geit
from flank import rond_


def klein1():
    w, d, H = 6.3, 5.7, 2.75
    g = Gebouw("Klein1", w, d, 901)
    p, rng = g.p, g.rng
    col, l = "#fff3d8", "#3f6fa8"
    o = rechthoek(-w / 2, w / 2, 0, -d)
    zij = raamvak("stuc", col, 1.1, .9, 2.1, soort="kruis", sill=ROOM, lintel=ROOM, luiken=l, bloem=1.)
    slab(p, w, H, "stuc", col, [gat(-.62, .62, .14, 1.95, .62)] + [gat(x - .55, x + .55, .85, 2.05) for x in (-2.05, 2.05)])
    boogdeur(p, 0, 1.24, 1.95, l)
    for x in (-2.05, 2.05):
        raam(p, x - .55, x + .55, .85, 2.05, frame=WIT, soort="kruis", sill=ROOM, lintel=ROOM, rng=rng, kans=1.)
        bloembak(p, x - .6, x + .6, .10, .32, .72, .2, rng, "#5a3d28", COLS[0 if x < 0 else 3], 1.)
    for a, b, r in (((w / 2, 0), (w / 2, -d), [zij, zij]), ((w / 2, -d), (-w / 2, -d), [zij, blind("stuc", col), zij]), ((-w / 2, -d), (-w / 2, 0), [zij, zij])):
        g.wand(a, b, 0, H, r)
    p.box(-w / 2 - .02, w / 2 + .02, -.1, .05, 0, .36, "stone", "#b8ad98", .02)
    kapdak(p, -w / 2, w / 2, -d, 0, H, 4.1, "y", "dakpan", WHITE, "stuc", col, .62, .42, WIT, topraam(1.1, .5, 1.75, .55, "stolp", WIT, l, rng), rng)
    schoorsteen(p, 1.5, -3.9, H + 1.4, H + 4.6, "stuc", col, .7, .6, 2)
    lampje_ = [(-.98, 2.35)]
    for x, z in lampje_:
        p.cyl((x, .02, z), (x, .22, z), .02, "paint", IRON, 6), p.ball((x, .24, z - .08), .085, "glow", rgb("#ffe0a8"), 12, 8)
    dorpje(p, -1.05, .30, 0, rng, "#c8643a", .19, 1.0), dorpje(p, 2.9, .30, 0, rng, "#4fb8b0", .17, .8)
    kat(p, .98, .22, .0, "#e8923a", 1.1)
    g.lamp(-.9, .6, 2.3, 130.)
    g.doos(-w / 2, w / 2, -d, 0, H + 1.4)
    g.doos(-1.4, 1.4, -d, 0, H + 3.6)
    return g.klaar()


def klein2():
    w, d, H = 6.5, 5.7, 5.7
    g = Gebouw("Klein2", w, d, 902)
    p, rng = g.p, g.rng
    hout, k = "#c98d55", "#2f363c"
    # below: a door and a big window under the wooden room above
    slab(p, w, 2.7, "stuc", "#f4f1ea", [gat(-2.75, .75, .35, 2.45), gat(1.45, 2.65, .06, 2.35)])
    raam(p, -2.75, .75, .35, 2.45, frame=k, soort="strak", sill=None, rng=rng, kans=1.)
    voordeur(p, 2.05, 1.2, .06, 2.35, "#ffc52e", trim=k)
    zij = raamvak("stuc", "#f4f1ea", 1.0, 1.0, 2.3, soort="strak", frame=k, sill=None, lintel=None)
    dicht = blind("stuc", "#f4f1ea")
    for a, b, r in (((w / 2, 0), (w / 2, -d), [zij, dicht]), ((w / 2, -d), (-w / 2, -d), [zij, zij]), ((-w / 2, -d), (-w / 2, 0), [dicht, zij])):
        g.wand(a, b, 0, 2.7, r)
    b = .55                                                 # the wooden cube on top, a little forward over the door
    q = np.array([(-w / 2, b), (w / 2, b), (w / 2, -d), (-w / 2, -d)])
    p.plate(q, (), 2.72, .12, "wood", "#a8703c")
    vier = raamvak("stuc", hout, 1.9, .55, 2.15, soort="strak", frame=k, sill=None, lintel=None, kans=1.)
    vw = latten("stuc", hout, met(vier, gaten_van(1.9, .55, 2.15)), .19)
    sm = latten("stuc", hout, met(raamvak("stuc", hout, .9, .55, 2.15, soort="strak", frame=k, sill=None, lintel=None), gaten_van(.9, .55, 2.15)), .19)
    for a, c, r in ((q[0], q[1], [vw, vw]), (q[1], q[2], [sm, sm]), (q[2], q[3], [sm, sm]), (q[3], q[0], [sm, sm])):
        g.wand(tuple(a), tuple(c), 2.7, 2.75, r)
    # the green roof, with whoever keeps it short
    z = 5.45
    strook(p, q, [(0, 0), (.05, 0), (.05, .42), (-.18, .42), (-.18, .12)], "steel", k, z=z)
    p.plate(dij(q, -.17), (), z + .22, .2, "turf", "#6fae42")
    groen(p, (-w / 2 + .3, -d + .3, z + .16), (w / 2 - .3, b - .3, z + .36), 420, rng, .16, ("#5c9a38", "#79b548", "#8fc85a"))
    bloesem(p, (-w / 2 + .4, -d + .4, z + .25), (w / 2 - .4, b - .4, z + .42), 60, rng, COLS[0], 1.)
    geit(p, 1.1, -.5, z + .2, .35, 1.05), geit(p, -1.6, -3.4, z + .2, 2.2, .62, "#c8a27a")
    p.lathe([(0, 0), (.16, 0), (.24, .2), (.2, .2), (0, .1)], "steel", "#aab2be", 16, (2.4, -.2, z + .2))
    dorpje(p, 1.15, .34, 0, rng, "#33393f", .2, 1.3), dorpje(p, -2.95, .3, 0, rng, "#ffffff", .18, .8)
    for x in (-2.2, -1.9):                                  # a small bicycle's stand-in: two balls and a scooter leaning on the wall
        p.ball((x, .30, .16), .16, "gloss", "#e8452e" if x < -2 else "#3f8fd8", 14, 9)
    g.lamp(2.05, .5, 2.5, 150.)
    g.doos(-w / 2, w / 2, -d, 0, 2.7), g.doos(-w / 2, w / 2, -d, b, z + .24, 2.6)
    return g.klaar()


def mus(p, x, y, z, s=1.):
    """A sparrow far too big for his house, looking out: head, bib, beak and one foot on the perch."""
    B, L, D, K = "#a8683a", "#f2e6cf", "#5a3520", "#1c1c20"
    ell(p, (x, y - .35 * s, z - .55 * s), (.86 * s, .62 * s, .80 * s), L, "fabric", 26, 14)
    ell(p, (x, y - .05 * s, z + .18 * s), (.66 * s, .60 * s, .56 * s), B, "fabric", 26, 14)
    ell(p, (x, y - .02 * s, z + .42 * s), (.52 * s, .50 * s, .36 * s), D, "fabric", 22, 10)
    ell(p, (x, y + .30 * s, z - .18 * s), (.34 * s, .30 * s, .30 * s), K, "fabric", 18, 9)
    for e in (-1, 1):
        ell(p, (x + e * .38 * s, y + .30 * s, z + .08 * s), (.26 * s, .26 * s, .22 * s), L, "fabric", 16, 9)
        p.ball((x + e * .27 * s, y + .50 * s, z + .30 * s), .095 * s, "gloss", K, 14, 9), p.ball((x + e * .25 * s, y + .585 * s, z + .335 * s), .028 * s, "gloss", "#ffffff", 8, 6)
        p.pipe(curve([(x + e * .24 * s, y + .30 * s, z - .95 * s), (x + e * .26 * s, y + .52 * s, z - 1.0 * s), (x + e * .27 * s, y + .62 * s, z - 1.12 * s)], 6), .05 * s, "paint", "#e8954a", 7)
    p.add("gloss", *kegel((x, y + .50 * s, z + .10 * s), (x, y + 1.0 * s, z + .03 * s), .17 * s), None, None, rgb("#e8b04a"))


def kegel(a, b, r, n=14):
    """A cone from a to its tip b."""
    a, b = np.array(a, float), np.array(b, float)
    d = unit(b - a)
    u = unit(np.cross(d, [0, 0, 1.]))
    v = np.cross(u, d)
    P = np.array([a + r * (u * math.cos(t) + v * math.sin(t)) for t in np.linspace(0, 2 * PI, n, endpoint=False)] + [b, a])
    T = [(i, (i + 1) % n, n) for i in range(n)] + [((i + 1) % n, i, n + 1) for i in range(n)]
    f = np.cross(P[T[0][1]] - P[T[0][0]], P[T[0][2]] - P[T[0][0]])
    if f @ (P[0] + P[1] - 2 * a) < 0:
        T = [t[::-1] for t in T]
    return P, np.array(T)


def klein3():
    w, d, H = 5.6, 5.7, 6.4
    g = Gebouw("Klein3", w, d, 903)
    p, rng = g.p, g.rng
    col = "#d8573a"
    # below: a green door between two little windows; above: the hole
    slab(p, w, 2.8, "stuc", col, [gat(-.6, .6, .14, 1.9, .6), gat(-2.2, -1.3, 1.0, 2.0), gat(1.3, 2.2, 1.0, 2.0)])
    boogdeur(p, 0, 1.2, 1.9, "#4f8a3a", WIT)
    for x in (-1.75, 1.75):
        raam(p, x - .45, x + .45, 1.0, 2.0, frame=WIT, soort="kruis", sill=WIT, lintel=WIT, rng=rng, kans=1.)
    r, c = 1.18, 4.65
    q = Part()
    upright(q, rect(-w / 2, w / 2, 0, H - 2.8), [np.array([(r * math.cos(t), c - 2.8 + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 40, endpoint=False)])], 0, .34, "stuc", col)
    p.put(q, [(0, 0, 2.8)])
    p.sweep([(r * math.cos(t), .02, c + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 40, endpoint=False)], rrect(-.10, .10, -.11, .11, .03, 2), "paint", WIT, up=(0, 1, 0), loop=True)
    p.box(-r - .1, r + .1, -1.75, -1.65, c - r - .1, c + r + .1, "wood", "#3a2517", 0)                      # the dark inside of the box
    for e in (-1, 1):
        p.box(*sorted((e * (r + .02), e * (r + .12))), -1.75, -.3, c - r - .1, c + r + .1, "wood", "#4a2f1e", 0)
        p.box(-r - .1, r + .1, -1.75, -.3, *sorted((c + e * (r + .02), c + e * (r + .12))), "wood", "#4a2f1e", 0)
    mus(p, 0, -.42, c + .05, .98)
    p.cyl((0, -.1, c - r - .38), (0, 1.15, c - r - .38), .085, "wood", "#c98d55", 14), p.ball((0, 1.17, c - r - .38), .12, "wood", "#e8a24a", 14, 9)
    zij = raamvak("stuc", col, .95, 1.0, 2.1, soort="kruis", sill=WIT, lintel=WIT, bloem=.5)
    dicht = blind("stuc", col)
    for z, h in ((0, 2.8), (2.8, H - 2.8)):
        for a, b, rr in (((w / 2, 0), (w / 2, -d), [zij, zij]), ((w / 2, -d), (-w / 2, -d), [zij, zij]), ((-w / 2, -d), (-w / 2, 0), [zij, zij])):
            g.wand(a, b, z, h, rr)
    o = rechthoek(-w / 2, w / 2, 0, -d)
    hoekstijl(p, o, .3, H, WIT, .10)
    p.box(-w / 2 - .02, w / 2 + .02, -.1, .05, 0, .36, "stone", "#b8ad98", .02)
    strook(p, o, [(0, 0), (.06, 0), (.06, .14), (0, .14)], "paint", WIT, z=2.74)
    kapdak(p, -w / 2, w / 2, -d, 0, H, 2.5, "y", "leisteen", "#7a5434", "stuc", col, .55, .5, WIT, None, rng)
    p.cyl((0, -.6, H + 2.45), (0, -.6, H + 3.1), .025, "steel", IRON, 6)                                   # the ring it would hang from
    p.sweep([(.24 * math.cos(t), -.6, H + 3.3 + .24 * math.sin(t)) for t in np.linspace(0, 2 * PI, 20, endpoint=False)], rrect(-.035, .035, -.035, .035, .01, 1), "steel", "#aab2be", up=(0, 1, 0), loop=True)
    dorpje(p, -1.0, .30, 0, rng, "#4fb8b0", .18, .9), dorpje(p, 1.0, .30, 0, rng, "#ffd23f", .18, 1.1)
    g.lamp(0, .7, 2.6, 130.)
    g.doos(-w / 2, w / 2, -d, 0, H + .9)
    g.doos(-1.2, 1.2, -d, 0, H + 2.3)
    return g.klaar()


def wiel(p, x, r, col="#d8362e", y=.06):
    """A wheel of a toy train against the front: tyre, spokes and hub."""
    c = r + .02
    p.sweep([(x + r * .88 * math.cos(t), y + .02, c + r * .88 * math.sin(t)) for t in np.linspace(0, 2 * PI, 29)[:-1]], rrect(-r * .12, r * .12, -.09, .09, .02, 2), "gloss", col, up=(0, 1, 0), loop=True)
    q = Part()
    upright(q, circle(x, c, r * .80, 24), (), y - .03, .05, "gloss", "#2a2c34")
    p.merge(q)
    for k in range(8):
        t = k * PI / 4 + .2
        p.cyl((x, y + .02, c), (x + r * .80 * math.cos(t), y + .02, c + r * .80 * math.sin(t)), .045, "gloss", col, 7)
    p.ball((x, y + .06, c), .13, "gloss", GOLD, 14, 9)


def giraffe(p, x, y, z, yaw=0., s=1.):
    """Only what comes out of the roof: a neck of three metres with its head, and the look of somebody who lives there."""
    G, V, H_ = "#f4c04a", "#b8702c", "#fff0cf"
    q = Part()
    hals = curve([(0, -.25, -.4), (0, -.22, .6), (0, -.05, 1.7), (0, .10, 2.5)], 14)
    for k, (a, b) in enumerate(zip(hals[:-1], hals[1:])):
        t = k / len(hals)
        q.pipe([a, tuple(np.array(b) + (np.array(b) - np.array(a)) * .12)], .34 - .12 * t, "fabric", G, 18)
    ell(q, (0, .32, 2.72), (.25, .42, .25), G, "fabric", 20, 12), ell(q, (0, .68, 2.62), (.19, .24, .17), H_, "fabric", 16, 10)
    rng = np.random.default_rng(5)
    for k in range(26):                                    # its spots
        u, a = rng.uniform(.05, .92), rng.uniform(0, 2 * PI)
        c = np.array(hals[int(u * (len(hals) - 1))])
        r = .34 - .12 * u
        ell(q, (c[0] + r * .93 * math.cos(a), c[1] + r * .93 * math.sin(a), c[2]), (.10, .10, .12), V, "fabric", 9, 6)
    for e in (-1, 1):
        q.cyl((e * .10, .14, 2.90), (e * .13, .08, 3.22), .035, "fabric", G, 8), q.ball((e * .13, .08, 3.26), .07, "fabric", V, 10, 7)
        ell(q, (e * .30, .10, 2.86), (.15, .05, .08), G, "fabric", 10, 6)
        q.ball((e * .20, .45, 2.82), .075, "gloss", "#1c1c20", 12, 8), q.ball((e * .215, .505, 2.85), .024, "gloss", "#ffffff", 7, 5)
        q.ball((e * .07, .89, 2.68), .022, "gloss", "#7a4a2a", 7, 5)
    q.pipe([(-.10, .86, 2.55), (0, .90, 2.52), (.10, .86, 2.55)], .012, "gloss", "#7a4a2a", 5)
    p.put(q, [(x, y, z)], yaw, s)


def klein4():
    """The house that is a toy train: an engine with a round boiler and two carriages, each the home of somebody. The tallest one had to make a hole in the roof."""
    w, d = 14.8, 6.0
    g = Gebouw("Klein4", w, d, 904)
    p, rng = g.p, g.rng
    zij = lambda col: raamvak("stuc", col, 1.0, 1.0, 2.2, soort="strak", frame=WIT, sill=WIT, lintel=None, kans=1.)
    dicht = lambda col: blind("stuc", col)

    def bak_(x0, x1, H, col, gaten, achter=3):
        """One carriage: four walls."""
        q = Part()
        m = (x0 + x1) / 2
        slab(q, x1 - x0, H, "stuc", col, [gat(a - m, b - m, c, e, h) for a, b, c, e, h in gaten])
        p.put(q, [(m, 0, 0)])
        g.wand((x1, 0), (x1, -d), 0, H, [dicht(col), zij(col)]), g.wand((x0, -d), (x0, 0), 0, H, [zij(col), dicht(col)])
        g.wand((x1, -d), (x0, -d), 0, H, [(zij(col), dicht(col))[k % 2] for k in range(achter)])

    def dakje(x0, x1, z, hoog, col, uit=.28):
        """A roof that is round from front to back, with a white edge."""
        n = 14
        A = [(uit - (d + 2 * uit) * k / n, z + hoog * math.sin(PI * k / n) ** .72) for k in range(n + 1)]
        P = np.array([[(x, y, zz) for y, zz in A] for x in (x0 - .12, x1 + .12)])
        p.sheet(P, "gloss", col, None, two=True)
        for x in (x0 - .12, x1 + .12):
            p.pipe([(x, y, zz) for y, zz in A], .07, "gloss", WIT, 8)
            vul = np.array([(-y, zz) for y, zz in A])
        for x, s_ in ((x0 + .02, -1), (x1 - .02, 1)):      # the ends under it
            pts = np.array([(x, y, zz - .03) for y, zz in A] + [(x, -d - uit, z - .10), (x, uit, z - .10), (x, uit, z - .03)])
            c = np.array([x, -d / 2, z + .1])
            for a, b in zip(pts[:-1], pts[1:]):
                T = np.array([c, a, b])
                nn = np.cross(T[1] - T[0], T[2] - T[0])
                p.add("stuc", T if nn[0] * s_ > 0 else T[[0, 2, 1]], np.array([[0, 1, 2]]), None, None, rgb(WIT))
        p.pipe([(x0 - .12, uit, z), (x1 + .12, uit, z)], .07, "gloss", WIT, 8), p.pipe([(x0 - .12, -d - uit, z), (x1 + .12, -d - uit, z)], .07, "gloss", WIT, 8)

    # the last carriage, blue: the giraffe's
    B, Y, R_ = "#3f8fd0", "#ffc52e", "#e0402f"
    bak_(-7.4, -3.0, 3.15, B, [(-6.85, -5.35, 1.15, 2.45, 0), (-4.75, -3.55, .12, 2.35, 0)])
    raam(p, -6.85, -5.35, 1.15, 2.45, frame=WIT, soort="kruis", sill=WIT, rng=rng, kans=1.), bloembak(p, -6.85, -5.35, .10, .32, 1.0, .2, rng, WIT, COLS[0], 1.)
    voordeur(p, -4.15, 1.2, .12, 2.35, "#ff8a2e", trim=WIT)
    dakje(-7.4, -3.0, 3.15, 1.15, "#2c6fae")
    p.lathe([(.62, 0), (.74, .02), (.74, .18), (.60, .20), (.56, .05)], "gloss", WIT, 26, (-6.0, -2.0, 4.18))
    giraffe(p, -6.0, -2.0, 4.0, .25, 1.05)
    # the middle one, yellow: with a terrace of flags on its roof
    bak_(-2.6, 1.6, 3.15, Y, [(-2.2, -.9, .12, 2.35, 0), (-.45, 1.15, 1.05, 2.45, 0)])
    voordeur(p, -1.55, 1.2, .12, 2.35, "#2f9f7a", trim=WIT)
    raam(p, -.45, 1.15, 1.05, 2.45, frame=WIT, soort="kruis", sill=WIT, rng=rng, kans=1.), bloembak(p, -.45, 1.15, .10, .32, .90, .2, rng, WIT, COLS[2], 1.)
    dakje(-2.6, 1.6, 3.15, 1.15, "#f4a01e")
    # the engine, red: a cab of two floors, a boiler, a funnel with a cloud, a dome and a bell
    bak_(2.0, 4.3, 5.0, R_, [(2.55, 3.75, .12, 2.35, 0), (2.45, 3.85, 3.15, 4.45, 0)], 1)
    voordeur(p, 3.15, 1.2, .12, 2.35, "#2f64c0", trim=WIT)
    raam(p, 2.45, 3.85, 3.15, 4.45, frame=WIT, soort="kruis", sill=WIT, rng=rng, kans=1.), bloembak(p, 2.45, 3.85, .10, .32, 3.0, .2, rng, WIT, COLS[3], 1.)
    dakje(2.0, 4.3, 5.0, .95, "#22303f", .42)
    q = Part()                                             # the boiler: a wall with two portholes, and a round back
    n, x0, x1, zb, hb = 16, 4.3, 7.15, 2.9, 1.55
    ogen = [np.array([(x + .46 * math.cos(t) - (x0 + x1) / 2, 2.05 + .46 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]) for x in (5.05, 6.4)]
    slab(q, x1 - x0, zb, "stuc", R_, ogen)
    p.put(q, [((x0 + x1) / 2, 0, 0)])
    for x in (5.05, 6.4):
        p.sweep([(x + .48 * math.cos(t), .03, 2.05 + .48 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], rrect(-.08, .08, -.08, .08, .02, 2), "gloss", GOLD, up=(0, 1, 0), loop=True)
        ruit(p, x - .47, x + .47, 1.58, 2.52, -.14, nr=.6 if x < 6 else .3)
    g.wand((x1, -d), (x0, -d), 0, zb, [zij(R_)]), g.wand((x1, 0), (x1, -d), 0, zb, [dicht(R_), dicht(R_)])
    A = [(-d * k / n, zb + hb * math.sin(PI * k / n) ** .72) for k in range(n + 1)]
    p.sheet(np.array([[(x, y, zz) for y, zz in A] for x in (x0 - .05, x1)]), "gloss", R_, None, two=True)
    for x in (4.75, 5.75, 6.75):
        p.pipe([(x, y, zz + .01) for y, zz in A], .055, "gloss", GOLD, 8), p.box(x - .055, x + .055, -.02, .05, 1.0, zb, "gloss", GOLD, .01)
    for a, b in zip(A[:-1], A[1:]):                        # the nose
        T = np.array([(x1 - .01, -d / 2, zb), (x1 - .01, *a), (x1 - .01, *b)])
        p.add("stuc", T if np.cross(T[1] - T[0], T[2] - T[0])[0] > 0 else T[[0, 2, 1]], np.array([[0, 1, 2]]), None, None, rgb(R_))
    q = Part()                                             # a face on the end wall
    upright(q, circle(0, 2.3, 1.45, 40), (), .10, .12, "gloss", "#3a4350"), upright(q, circle(0, 2.3, 1.22, 40), (), .14, .06, "stuc", "#f4e6cf")
    for e in (-1, 1):
        upright(q, circle(e * .45, 2.62, .24, 22), (), .17, .04, "gloss", "#ffffff"), upright(q, circle(e * .42, 2.60, .12, 16), (), .19, .03, "gloss", "#1c1c20"), upright(q, circle(e * .38, 2.66, .04, 9), (), .20, .02, "gloss", "#ffffff")
        ell(q, (e * .80, .15, 2.15), (.20, .05, .13), "#ff9a8a", "gloss", 12, 7)
    ell(q, (0, .18, 2.28), (.15, .14, .13), "#ff8a5a", "gloss", 14, 9), q.pipe(curve([(-.55, .17, 1.98), (-.28, .19, 1.76), (0, .20, 1.70), (.28, .19, 1.76), (.55, .17, 1.98)], 6), .035, "gloss", "#7a2a22", 7)
    p.put(q, [(x1, -d / 2, 0)], -PI / 2)
    zt = zb + hb
    p.lathe([(.34, -.5), (.34, 1.0), (.42, 1.15), (.60, 1.75), (.66, 1.75), (.66, 1.92), (.50, 1.92), (.32, 1.3), (0, 1.2)], "gloss", "#22303f", 24, (6.25, -d / 2, zt)), p.lathe([(.655, 1.70), (.72, 1.72), (.72, 1.95), (.655, 1.97)], "gloss", GOLD, 24, (6.25, -d / 2, zt))
    for k, (a, b, c, r) in enumerate(((.05, 0, 2.5, .50), (-.45, .25, 3.05, .62), (-.95, -.2, 3.65, .78), (-1.5, .1, 4.1, .60), (-.55, -.35, 3.5, .5))):
        ell(p, (6.25 + a, -d / 2 + b, zt + c), (r, r * .9, r * .78), "#ffffff", "fabric", 18, 11)
    p.lathe([(.40, -.3), (.40, .22), (.30, .46), (0, .55)], "gloss", GOLD, 20, (5.0, -d / 2, zt))
    # what they roll on: wheels, a rod, buffers between the carriages
    for x0_, x1_, r in ((-7.35, -5.0, .46), (-.75, 1.55, .46)):
        for x in ((x0_ + .62), (x1_ - .42)):
            wiel(p, x, r, "#22303f" if r < .5 else R_)
    for x in (4.95, 6.45):
        wiel(p, x, .62, "#f4f1ea")
    p.box(4.75, 6.65, .13, .20, .58, .70, "gloss", GOLD, .02)
    for x in (-2.8, 1.8):
        p.box(x - .21, x + .21, -d + .5, -.35, .0, 2.7, "rubber", "#2a2c34", .02)
        for z in (.7, 1.2, 1.7, 2.2):
            p.box(x - .22, x + .22, -.36, -.30, z, z + .10, "rubber", "#4a4f5a", .02)
        p.cyl((x - .24, -.12, .62), (x + .24, -.12, .62), .10, "steel", "#aab2be", 12)
    for a, b in ((-7.42, -4.95), (-3.35, -2.98), (-2.62, -2.35), (-.75, 1.62), (1.98, 2.35), (3.95, 7.17)):
        p.box(a, b, -.08, .035, 0, .30, "gloss", "#2a2c34", .015)
    for y in (.44, .02):                                   # a bit of track in the pavement
        p.box(-7.5, 7.3, y, y + .05, .0, .035, "steel", "#aab2be", 0) if y > .2 else None
    mens(p, -6.1, -.9, 1.25, rng, True)
    garland(p, (-7.3, .30, 3.35), (1.5, .30, 3.35), .22, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .055)
    dorpje(p, 4.15, .30, 0, rng, "#ffd23f", .18, .9)
    for x, k in ((-4.15, "#ffcf8a"), (-1.55, "#ffcf8a"), (3.15, "#ffe0b0")):
        g.lamp(x, .6, 2.5, 120., k)
    g.doos(-7.4, -3.0, -d, 0, 4.0), g.doos(-2.6, 1.6, -d, 0, 4.0), g.doos(2.0, 4.3, -d, 0, 5.7), g.doos(4.3, 7.15, -d, 0, 4.0), g.doos(-3.0, -2.6, -d + .5, -.3, 2.7), g.doos(1.6, 2.0, -d + .5, -.3, 2.7)
    return g.klaar()


def klein5():
    """A shelf of books as high as houses, side by side with their backs to the street. There is a door in three of them, and a worm lives in the green one."""
    w, d = 14.7, 6.0
    g = Gebouw("Klein5", w, d, 905)
    p, rng = g.p, g.rng
    GO, BL = "#f0c04a", "#fff3d8"
    #        wide, high, colour, trim, what
    rij = [(1.50, 5.2, "#d8483a", GO, "raam"), (2.05, 6.4, "#2f64b0", BL, "deur"), (1.05, 4.7, "#ffc52e", "#d8483a", "smal"), (1.95, 5.8, "#4fa04a", BL, "worm"), (2.10, 6.9, "#f4f0e4", "#e0402f", "deur"),
           (1.15, 5.4, "#8a5bc0", GO, "smal"), (1.75, 6.1, "#ff8a3d", BL, "raam"), (2.05, 5.0, "#2f9fa8", GO, "deur")]
    x, plek = -w / 2 + .05, []
    P0 = .30                                               # the shelf
    p.box(-w / 2, w / 2, -d, .10, 0, P0, "wood", "#c98d55", .03)
    for k, (b, H, col, tr, wat) in enumerate(rij):
        x0, x1, m = x, x + b, x + b / 2
        x += b + .02
        plek.append((x0, x1, H))
        ram, z = [], P0
        if wat == "deur":
            ram = [(m - .6, m + .6, P0 + .02, 2.45, 0), (m - .55, m + .55, 3.25, 4.35, .3 if k != 4 else 0)]
        elif wat == "raam":
            ram = [(m - .48, m + .48, 1.05, 2.25, 0), (m - .48, m + .48, 3.0, 4.1, .48)]
        elif wat == "smal":
            ram = [(m - .26, m + .26, 1.3, 2.3, 0), (m - .26, m + .26, 2.9, 3.7, 0)]
        q = Part()
        holes = [gat(a - m, c - m, e - P0, f - P0, h) for a, c, e, f, h in ram]
        if wat == "worm":
            holes = [np.array([(.60 * math.cos(t), 1.75 + .60 * math.sin(t)) for t in np.linspace(0, 2 * PI, 29)[:-1]])] + [gat(-.5, .5, 3.35, 4.35)]
            ram = [(m - .5, m + .5, P0 + 3.35, P0 + 4.35, 0)]
        slab(q, b, H - P0, "stuc", col, holes)
        p.put(q, [(m, 0, P0)])
        for a, c, e, f, h in ram:
            if wat == "deur" and e < 1.:
                voordeur(p, m, 1.2, e, f, {1: "#ffc52e", 4: "#2f9fa8", 7: "#e0402f"}[k], trim=tr)
            else:
                raam(p, a, c, e, f, frame=WIT, soort="kruis", hoog=h, sill=WIT, rng=rng, kans=1.)
                if wat != "smal":
                    bloembak(p, a, c, .10, .30, e - .14, .2, rng, tr, COLS[k % 4], 1.)
        for s_, xx in ((-1, x0), (1, x1)):                 # the covers, and the round edges of the spine
            p.box(min(xx, xx - s_ * .13), max(xx, xx - s_ * .13), -d, -.02, P0, H, "stuc", col, 0)
            p.cyl((xx - s_ * .07, -.02, P0), (xx - s_ * .07, -.02, H), .075, "stuc", tone(col, .92), 10)
        laag = (2.75, -2.35) if wat == "deur" else (P0, -.36) if wat != "worm" else (P0, -1.75)
        z1 = H - .26                                       # the pages: cream, with lines above and behind
        p.box(x0 + .13, x1 - .13, -d + .10, laag[1], P0, z1, "paint", "#fff6df", 0)
        if laag[1] < -.4:
            p.box(x0 + .13, x1 - .13, laag[1], -.36, 2.75, z1, "paint", "#fff6df", 0)
        for j in range(1, int(b / .16)):
            xj = x0 + .13 + (b - .26) * j / int(b / .16)
            p.box(xj - .008, xj + .008, -d + .10, -.36, z1, z1 + .012, "paint", "#d8c69a", 0), p.box(xj - .008, xj + .008, -d + .085, -d + .10, P0, z1, "paint", "#d8c69a", 0)
        for z, h in ((.52, .07), (.64, .03), (2.62, .06), (H - .62, .03), (H - .52, .07)):      # gold bands over the back
            for a, c in ([(x0 + .02, m - .74), (m + .74, x1 - .02)] if wat == "deur" and z < 2.5 else [(x0 + .02, x1 - .02)]):
                if c > a:
                    p.box(a, c, -.02, .05, z, z + h, "gloss", tr, .012)
    # signs instead of titles: a sun, a boat, a star, a fish, a moon
    def teken(x, z, r, wat, col):
        q = Part()
        if wat == "zon":
            upright(q, circle(0, 0, r * .55, 24), (), .05, .05, "gloss", col)
            for k in range(8):
                t = k * PI / 4
                lijn(q, [(r * .7 * math.cos(t), r * .7 * math.sin(t)), (r * math.cos(t), r * math.sin(t))], r * .16, .04, .045, "gloss", col)
        elif wat == "ster":
            upright(q, np.array([((r if k % 2 == 0 else r * .45) * math.sin(k * PI / 5), (r if k % 2 == 0 else r * .45) * math.cos(k * PI / 5)) for k in range(10)]), (), .05, .05, "gloss", col)
        elif wat == "boot":
            upright(q, np.array([(-r, -.2 * r), (r, -.2 * r), (r * .6, -.75 * r), (-r * .6, -.75 * r)]), (), .05, .05, "gloss", col), upright(q, np.array([(-.05 * r, -.05 * r), (-.05 * r, r), (.75 * r, -.05 * r)]), (), .05, .05, "gloss", col)
        elif wat == "vis":
            upright(q, np.array([(-r * .6 + r * .75 * math.cos(t) + r * .35, r * .42 * math.sin(t)) for t in np.linspace(2 * PI, 0, 25)[:-1]]), (), .05, .05, "gloss", col), upright(q, np.array([(.40 * r, 0), (r, .42 * r), (r, -.42 * r)]), (), .05, .05, "gloss", col)
        elif wat == "maan":
            upright(q, np.array([(r * math.cos(t), r * math.sin(t)) for t in np.linspace(PI * 1.72, PI * .28, 18)] + [(r * .42 + r * .72 * math.cos(t), r * .72 * math.sin(t)) for t in np.linspace(PI * .38, PI * 1.62, 16)]), (), .05, .05, "gloss", col)
        p.put(q, [(x, 0, z)])
    mid = [((a + b) / 2, H) for a, b, H in plek]
    for k, z, r, wat, col in ((0, 4.40, .27, "zon", GO), (1, 5.35, .42, "boot", BL), (2, 3.98, .16, "ster", "#d8483a"), (4, 5.50, .52, "zon", "#ffb81e"), (5, 4.35, .22, "maan", GO), (6, 5.05, .34, "ster", BL)):
        teken(mid[k][0], z, r, wat, col)
    # the worm with its glasses, and the hole it ate
    wx = mid[3][0]
    p.sweep([(wx + .62 * math.cos(t), .02, P0 + 1.75 + .62 * math.sin(t)) for t in np.linspace(0, 2 * PI, 29)[:-1]], rrect(-.08, .08, -.09, .09, .03, 2), "paint", "#fff6df", up=(0, 1, 0), loop=True)
    p.box(wx - .75, wx + .75, -1.72, -1.66, P0 + .95, P0 + 2.55, "paint", "#3a2a1e", 0)
    lijf = curve([(wx - .1, -1.5, P0 + 1.35), (wx - .05, -.6, P0 + 1.45), (wx + .05, .25, P0 + 1.40), (wx + .15, .62, P0 + 1.75), (wx + .10, .72, P0 + 2.35)], 6)
    for k, q_ in enumerate(lijf[::2]):
        ell(p, tuple(q_), (.27, .27, .25), "#b8dc4a" if k % 2 else "#9acb38", "gloss", 18, 11)
    kop = np.array(lijf[-1]) + [0, .03, .32]
    ell(p, tuple(kop), (.36, .34, .34), "#c8e85a", "gloss", 22, 13)
    for e in (-1, 1):
        q = Part()
        q.pipe([(.13 * math.cos(t), 0, .13 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]], .022, "gloss", "#d8362e", 7, loop=True)
        p.put(q, [(kop[0] + e * .155, kop[1] + .33, kop[2] + .06)])
        p.ball((kop[0] + e * .15, kop[1] + .27, kop[2] + .06), .085, "gloss", "#ffffff", 12, 8), p.ball((kop[0] + e * .14, kop[1] + .345, kop[2] + .05), .04, "gloss", "#1c1c20", 9, 6)
        p.cyl((kop[0] + e * .13, kop[1], kop[2] + .28), (kop[0] + e * .20, kop[1] + .02, kop[2] + .52), .018, "gloss", "#7a9a2a", 6), p.ball((kop[0] + e * .20, kop[1] + .02, kop[2] + .54), .05, "gloss", "#ff8a3d", 9, 6)
    p.pipe(curve([(kop[0] - .14, kop[1] + .29, kop[2] - .12), (kop[0], kop[1] + .33, kop[2] - .18), (kop[0] + .14, kop[1] + .29, kop[2] - .12)], 6), .018, "gloss", "#5a7a1a", 6)
    # a ribbon to know where he was, a lamp to read by, a cat on the lowest book
    a, b, H = plek[4]
    lint = curve([((a + b) / 2, -1.4, H - .22), ((a + b) / 2, .02, H - .10), ((a + b) / 2, .14, H - .5), ((a + b) / 2 + .1, .15, H - 1.0)], 7)
    p.sweep(lint, rect(-.16, .16, -.012, .012), "fabric", "#e0402f", up=(1, 0, 0))
    kat(p, plek[2][0] + .5, -.7, plek[2][2] - .25, "#8f949c", 1.3), kat(p, plek[7][0] + 1.0, -.5, plek[7][2] - .25, "#e8923a", 1.2)
    a, b, H = plek[6]
    lamp = curve([(b - .6, -1.0, H - .3), (b - .6, -1.0, H + .8), (b - .2, -.4, H + 1.5), (b + .2, .3, H + 1.35)], 8)
    p.pipe(lamp, .06, "gloss", "#2f363c", 9)
    q = Part()
    q.lathe([(.10, .12), (.14, .08), (.46, -.42), (.42, -.42), (.10, .04)], "gloss", "#e0402f", 24), q.ball((0, 0, -.26), .20, "glow", rgb("#fff0c0"), 14, 9)
    p.put(q, [(b + .2, .3, H + 1.30)], R=rotx(.25))
    dorpje(p, plek[0][0] + .35, .32, 0, rng, "#4fb8b0", .18, .9), dorpje(p, plek[5][0] + .6, .32, 0, rng, "#ff6f91", .18, 1.0)
    g.lamp(b + .2, .9, H + .5, 170.), g.lamp(mid[1][0], .6, 2.7, 120.), g.lamp(mid[4][0], .6, 2.7, 120.)
    for a, b, H in plek:
        g.doos(a, b, -d, 0, H - .2)
    g.doos(-w / 2, w / 2, -d, .10, P0, 0, True)
    return g.klaar()


def lijst():
    return [("Klein1", klein1), ("Klein2", klein2), ("Klein3", klein3), ("Klein4", klein4), ("Klein5", klein5)]
