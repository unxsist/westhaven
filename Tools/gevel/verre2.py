"""The other half of the houses for the islands: earth and domes in the desert, painted round huts in the savanna, a roof of grass with goats on it, a tea
house among the blossom, a station on legs on the ice, a round door in a hill and a boat that became a house."""
import math
from berg import *
from bouw import *
from villa import kapdak, laarzen
from oever import goot, glij
from bezoek import pinguin
from berg2 import ezel, haan, telescoop, tegels
from water import meeuw
from verre import GRAS, HOUT, RIET, SNEEUW, balkenmuur, kano, kegel, lampion, paal, peddel, planken, touw, touwleuning, vacht, vuurpot, zitkussen, hangmat, golfdak

AARDE = ("#c87848", "#b96a40", "#d48c58", "#a85a32")


def cactus_(p, x, y, z, h=1.8, rng=None, bloem=True):
    """A cactus with two arms and flowers on its head."""
    c = "#4f8f4a"
    def stam(P, r):
        P = curve(P, 10)
        n = 10
        a = np.linspace(0, 2 * PI, 4 * n + 1)[:-1]
        prof = np.column_stack([r * (1 + .13 * np.cos(n * a)) * np.cos(a), r * (1 + .13 * np.cos(n * a)) * np.sin(a)])
        p.sweep(P, prof, "fabric", c, up=(0, 1, 0), hard=70)
        p.ball(tuple(P[-1]), r * .98, "fabric", c, 12, 7)
    stam([(x, y, z - .1), (x, y, z + h * .5), (x, y, z + h)], .17)
    stam([(x, y, z + h * .42), (x + .32, y, z + h * .48), (x + .40, y, z + h * .80)], .10)
    stam([(x, y, z + h * .55), (x - .28, y + .02, z + h * .58), (x - .36, y + .02, z + h * .92)], .09)
    if bloem:
        for a, b in ((x, z + h + .15), (x + .40, z + h * .80 + .10), (x - .36, z + h * .92 + .09)):
            for k in range(6):
                t = k * 1.047
                ell(p, (a + .055 * math.cos(t), y + .055 * math.sin(t), b), (.045, .045, .03), "#ff6fa8", "gloss", 7, 4)
            p.ball((a, y, b + .02), .03, "gloss", "#ffd23f", 7, 4)


def pepers(p, x, y, z, l=.7):
    """A string of red peppers."""
    p.cyl((x, y, z), (x, y, z - l), .008, "fabric", "#8a6442", 4)
    for k in range(int(l / .055)):
        t = k * 2.4
        q = (x + .055 * math.cos(t), y + .055 * math.sin(t), z - .06 - k * .055)
        p.cyl(q, (q[0] + .03 * math.cos(t), q[1] + .03 * math.sin(t), q[2] - .12), .022, "gloss", ("#d8261e", "#e8452e", "#b81e1a")[k % 3], 6, .003)


def kruik(p, x, y, z, h=.7, col="#c8643a", band="#fff0d0"):
    r = h * .36
    p.lathe([(0, 0), (r * .55, 0), (r, h * .42), (r * .95, h * .60), (r * .45, h * .84), (r * .45, h * .92), (r * .62, h), (r * .45, h), (r * .35, h * .85), (0, h * .8)], "stone", col, 18, (x, y, z), 60)
    for v in (.40, .52):
        p.lathe([(r * 1.012, 0), (r * 1.018, h * .05)], "paint", band, 18, (x, y, z + h * v))


def leemblok(g, x0, x1, y0, y1, z, h, fronten, col, r=.38, balken_=True, rand=.42, open_=()):
    """A block of earth with round corners. fronten: rows of bays for front, right, back, left (None: plain).
    open_: gaps in the low wall round the roof, as (side, from, to) measured along that side."""
    p, rng = g.p, g.rng
    c = [(x0, y1), (x1, y1), (x1, y0), (x0, y0)]
    for i in range(4):
        a, b = np.array(c[i], float), np.array(c[(i + 1) % 4], float)
        e = (b - a) / np.linalg.norm(b - a)
        g.wand(a + e * r, b - e * r, z, h, fronten[i] or [blind("stuc", col)])
        n = np.array([-e[1], e[0]])
        m = a + e * r - n * r                              # the corner before this wall
        t0 = math.atan2(n[1], n[0])
        A = np.linspace(t0 + PI / 2, t0, 7)
        o = [(m[0] + r * math.cos(t), m[1] + r * math.sin(t)) for t in A]
        strook(p, o, [(0, 0), (0, h)], "stuc", col, False, 80., z=z)
        # the low wall round the roof, thick and soft
        L = float(np.linalg.norm(b - a))
        x = [(-.0, L)]
        for s, g0, g1 in open_:
            if s == i:
                x = [w for u, v in x for w in ((u, min(v, g0)), (max(u, g1), v)) if w[1] - w[0] > .1]
        for u, v in x:
            q0, q1 = a + e * (u + (.16 if u < .01 else .0)), a + e * (v - (.16 if v > L - .01 else 0.))
            P = np.array([(*(q0 - n * .16), z + h + rand * .42), (*(q1 - n * .16), z + h + rand * .42)])
            p.sweep(P, np.array([(.17 * math.cos(k) * 1.02, rand * .60 * math.sin(k)) for k in np.linspace(0, 2 * PI, 17)[:-1]]), "stuc", tone(col, 1.02), up=(0, 0, 1), hard=80)
            lo, hi = np.minimum(q0, q1 - n * .32), np.maximum(q0, q1 - n * .32)
            lo, hi = np.minimum(lo, q0 - n * .32), np.maximum(hi, q1)
            g.doos(lo[0], hi[0], lo[1], hi[1], z + h + rand, z + h)
        if balken_ and i in (0, 1, 3):                     # beams that stick out under the roof
            k_ = max(2, int(L / .85))
            for k in range(k_):
                q = a + e * (L * (k + .5) / k_)
                p.cyl((*(q - n * .1), z + h - .34), (*(q + n * rng.uniform(.30, .42)), z + h - .35), .085, "wood", tone("#8a5a34", rng.uniform(.9, 1.1)), 9)
    p.plate(rechthoek(x0 + .1, x1 - .1, y1 - .1, y0 + .1), (), z + h + .02, .1, "stuc", tone(col, .96))


def leemtrap(g, x0, richting, y0, y1, z, h, n, T, col, langs_="x"):
    """Steps of earth, solid down to the ground. langs_ x: they climb along x from x0, between y0 and y1; y: along y from x0, between x = y0 and y1."""
    p = g.p
    R = h / n
    for k in range(n):
        a, b = sorted((x0 + richting * T * k, x0 + richting * (T * n if False else T * (k + 1))))
        q = (a, b, y0, y1) if langs_ == "x" else (y0, y1, a, b)
        p.box(*q, z - (.3 if z else DIEP), z + R * (k + 1), "stuc", tone(col, 1. + .03 * (k % 2)), .05)
        g.doos(*q, z + R * (k + 1), 0, True)
    return x0 + richting * T * n


# ------------------------------------------------------------------ 5: three houses of earth on top of each other
def leem1():
    """Red earth, blue doors, stairs from roof to roof; a donkey below, a hammock and a telescope for the stars on top."""
    w, d = 11.6, 10.6
    g = Gebouw("Leem1", w, d, 911)
    p, rng = g.p, g.rng
    A, B, C_ = AARDE[0], AARDE[2], AARDE[1]
    bl = "#1f8fa8"
    rm = lambda c: raamvak("stuc", c, .85, .95, 1.95, soort="kruis", lintel="#8a5a34", sill="#8a5a34", frame=bl, kans=1.)
    H1, H2, H3 = 3.05, 2.75, 2.55
    X, Y = w / 2, -1.25
    def deurvak_(c, dcol):
        def maak(q, b, h, r):
            slab(q, b, h, "stuc", c, [gat(-.62, .62, .04, 2.12)])
            voordeur(q, 0, 1.24, .04, 2.12, dcol, -.22, licht=False, dubbel=False, trim="#8a5a34")
            q.box(-.85, .85, -.06, .14, 2.12, 2.34, "wood", "#8a5a34", .02)
            for s in (-1, 1):
                pepers(q, s * .98, .10, 2.15, .8)
        maak.deur = lambda b: (0., 1.24)
        return maak
    leemblok(g, -X, X, -d, Y, 0, H1, [[deurvak_(A, bl), (blind("stuc", A), 1.0), rm(A), (blind("stuc", A), 3.6)], [rm(A), rm(A), rm(A)], [rm(A)] * 3, [rm(A), rm(A)]], A, open_=[(0, 2 * X - 5.35, 2 * X - 4.15)])
    # the first flight: along the front, on the right
    x1 = leemtrap(g, X - .15, -1, Y + .0, Y + 1.2, 0, H1 + .02, 9, .46, tone(A, .97))
    p.box(x1 - 1.15, x1 + .02, Y, Y + 1.2, -DIEP, H1 + .02, "stuc", tone(A, .98), .05)
    g.doos(x1 - 1.15, x1 + .02, Y - .1, Y + 1.2, H1 + .02, 0, True)
    p.box(x1 - 1.20, X - .15, Y + 1.10, Y + 1.24, -.02, .02, "stuc", A, 0) if False else None
    for k in range(9):                                     # a soft wall beside it
        if k > 1:
            xk = X - .15 - .46 * (k + .5)
            p.ball((xk, Y + 1.12, (H1 + .02) * (k + 1) / 9 + .06), .13, "stuc", tone(A, 1.03), 8, 6)
    x0b, x1b, yb = -X + .25, .9, -4.7
    leemblok(g, x0b, x1b, -d + .15, yb, H1, H2, [[deurvak_(B, "#e8b93a"), rm(B)], [rm(B), (blind("stuc", B), 3.4)], [rm(B)] * 2, [rm(B), rm(B)]], B, open_=[(1, 4.35, 5.6)])
    y1 = leemtrap(g, yb - .15, -1, x1b, x1b + 1.1, H1, H2, 8, .46, tone(B, .97), "y")
    p.box(x1b, x1b + 1.1, y1 - 1.05, y1 + .02, H1 - .1, H1 + H2 + .02, "stuc", B, .05)
    g.doos(x1b - .1, x1b + 1.1, y1 - 1.05, y1 + .02, H1 + H2 + .02, 0, True)
    x1c, yc = -2.0, -7.3
    z2 = H1 + H2
    leemblok(g, x0b + .15, x1c, -d + .3, yc, z2, H3, [[deurvak_(C_, "#d8483a")], [rm(C_)], [rm(C_)], [rm(C_)]], C_, open_=[(0, 0., 1.2)] if False else [(1, 1.75, 2.75)])
    y2 = leemtrap(g, yc + 1.6, -1, x1c + .0, x1c + 1.0, z2, H3, 7, .44, tone(C_, .97), "y")
    p.box(x1c, x1c + 1.0, y2 - .75, y2 + .02, z2 - .1, z2 + H3 + .02, "stuc", C_, .05)
    g.doos(x1c - .1, x1c + 1.0, y2 - .75, y2 + .02, z2 + H3 + .02, 0, True)
    zt = z2 + H3
    # the lowest roof: a shade of branches, rugs, jars, a cat; peppers dry on a cloth
    for x in (2.6, 5.0):
        for y in (-4.4, -7.2):
            paal(p, x, y, H1, H1 + 2.3, .07)
    for y in (-4.4, -7.2):
        p.cyl((2.2, y, H1 + 2.32), (5.4, y, H1 + 2.32), .07, "bark", "#7a5636", 8)
    for k in range(22):
        x = 2.25 + k * .145
        p.cyl((x, -4.0 + rng.uniform(-.15, .15), H1 + 2.42), (x + rng.uniform(-.05, .05), -7.6 + rng.uniform(-.15, .15), H1 + 2.42), .035, "bark", tone("#a8855c", rng.uniform(.85, 1.1)), 5)
    p.box(2.5, 5.0, -7.0, -4.6, H1 + .02, H1 + .05, "fabric", "#c8302f", 0)
    for k in range(5):
        p.box(2.6 + k * .5, 2.75 + k * .5, -6.9, -4.7, H1 + .05, H1 + .056, "fabric", ("#ffc52e", "#1f8fa8", "#fff0d0")[k % 3], 0)
    for x, y, c in ((3.0, -5.2, "#ffc52e"), (4.5, -5.3, "#1f8fa8"), (3.8, -6.5, "#ff8a5a")):
        zitkussen(p, x, y, H1 + .05, c, .33)
    p.lathe([(0, .26), (.45, .26), (.48, .30), (0, .31)], "gloss", GOLD, 20, (3.75, -5.7, H1 + .05))
    p.lathe([(.05, 0), (.13, .08), (.12, .18), (.05, .24), (.05, .28), (0, .30)], "gloss", "#c0c8cc", 12, (3.65, -5.7, H1 + .36))
    kat(p, 5.35, Y - .15, H1 + .40, "#e8923a", 1.1)
    for x, y, h, c in ((-5.1, Y - .8, .8, "#c8643a"), (-4.5, Y - .7, .55, "#a8482c"), (2.0, -9.6, .9, "#c8643a")):
        kruik(p, x, y, H1 + .02, h, c)
    # the second roof: washing, a hammock
    paal(p, 0.55, -5.2, z2, z2 + 1.9, .07), paal(p, -1.0, -5.2, z2, z2 + 1.9, .07) if False else None
    from huizen_ import kleren
    kleren(p, -4.6, .4, -5.6, z2 + 1.75, rng)
    for x in (-4.7, .5):
        paal(p, x, -5.6, z2, z2 + 1.95, .05)
    dorpje(p, .4, -9.9, z2 + .02, rng, "#1f8fa8", .22, 1.0)
    # on top: a telescope and a lantern
    telescoop(p, -4.2, -8.6, zt + .02, .3, 1.)
    zitkussen(p, -3.2, -9.4, zt + .02, "#c8302f", .33)
    lampion(p, -2.5, -9.7, zt + 1.6, "#ffcf7a", .18, .0)
    paal(p, -2.5, -9.7, zt, zt + 1.42, .045)
    # below: a donkey with a hat, a cactus, jars, a rug on the wall
    ezel(p, -4.6, -.45, 0, 1.35, 1.)
    cactus_(p, -1.35, -.65, 0, 1.75, rng), cactus_(p, -5.5, -.9, 0, 1.1, rng, False)
    kruik(p, .1, -.75, 0, .85), kruik(p, .65, -.55, 0, .55, "#a8482c")
    q = Part()
    for k in range(9):
        q.box(-.55, .55, 0, .035, .14 * k, .14 * (k + 1), "fabric", ("#c8302f", "#ffc52e", "#1f8fa8", "#fff0d0", "#7a2f6a")[(k * 2) % 5], 0)
    for k in range(9):
        q.box(-.54 + k * .125, -.50 + k * .125, 0, .03, -.12, 0, "fabric", "#fff0d0", 0)
    p.put(q, [(1.95, Y + .02, 1.0)]) if False else p.put(q, [(-3.0, yb + .02, H1 + .95)])
    # painted on the wall of the stair: a sun, steps in colours, a lizard that climbs it
    v = Y + 1.2
    sx, sz = x1 - .52, 1.95
    upright(p, np.array([(sx + .34 * math.cos(t), sz + .34 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]), (), v + .012, .02, "paint", "#ffc52e")
    for k in range(12):
        t = k * PI / 6
        e, n_ = np.array([math.cos(t), math.sin(t)]), np.array([-math.sin(t), math.cos(t)])
        c = np.array([sx, sz])
        upright(p, np.array([c + e * .40 - n_ * .075, c + e * (.62 if k % 2 else .54), c + e * .40 + n_ * .075]), (), v + .012, .02, "paint", ("#c8302f", "#1f8fa8")[k % 2])
    for k in range(9):                                     # a stepped band that goes along with the stair
        xk = X - .15 - .46 * (k + 1)
        zk = (H1 + .02) * (k + 1) / 9
        for j, c in enumerate(("#c8302f", "#fff0d0", "#1f8fa8")):
            if zk - .20 - .13 * j > .06:
                p.box(xk + .01, xk + .46, v, v + .014, zk - .24 - .13 * j, zk - .125 - .13 * j, "paint", c, 0)
    q = Part()
    ell(q, (0, .05, 0), (.10, .06, .34), "#2f9f5a", "gloss", 14, 9)
    ell(q, (0, .06, .42), (.10, .06, .13), "#2f9f5a", "gloss", 12, 8)
    q.pipe(curve([(0, .04, -.28), (.05, .035, -.52), (-.07, .03, -.72), (.03, .03, -.92)], 12), .038, "gloss", "#2f9f5a", 7)
    for s in (-1, 1):
        q.ball((s * .07, .11, .47), .028, "gloss", "#1c1c20", 7, 5)
        for z_, u in ((.20, .12), (-.20, -.10)):
            q.pipe([(s * .07, .04, z_), (s * .24, .04, z_ + u * .4), (s * .28, .03, z_ + u * 1.6)], .028, "gloss", "#2f9f5a", 6)
            for t in (-.5, 0, .5):
                q.cyl((s * .28, .03, z_ + u * 1.6), (s * .28 + .07 * math.sin(t + s * .6), .025, z_ + u * 1.6 + .07 * math.cos(t)), .012, "gloss", "#2f9f5a", 5)
    for k in range(5):
        ell(q, (0, .102 - .004 * abs(k - 2), .22 - k * .11), (.05, .014, .032), "#ffd23f", "gloss", 9, 5)
    p.put(q, [(x1 + .95, v + .01, .92)], R=np.array([[math.cos(.5), 0, math.sin(.5)], [0, 1, 0], [-math.sin(.5), 0, math.cos(.5)]]), scale=1.05)
    g.lamp(-3.6, .1, 2.2, 170., "#ffc070")
    g.lamp(3.7, -5.6, H1 + 2.0, 170., "#ffc070")
    g.lamp(-2.5, -9.4, zt + 1.4, 90., "#ffc070")
    p.box(-X - .05, X + .05, Y + .02, .0, -.06, .0, "stuc", tone(A, .9), 0)
    g.doos(-X, X, -d, Y, H1 + .02)
    g.doos(x0b, x1b, -d + .15, yb, z2 + .02)
    g.doos(x0b + .15, x1c, -d + .3, yc, zt + .02)
    g.grond = [np.array([(-X, Y), (X, Y), (X, -d), (-X, -d)])]
    g.voetkleur = "#c08a66"
    stoep(g, -5.7, 6.9, Y - .3, 1.2, "leem", "#c08a66")
    g.deuren = [(-3.9, 1.2, 2.4, 0.), (5.6, 1.2, 1.8, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 6: domes and a tower that catches the wind
def leem2():
    """White domes on sand-coloured walls, a tower that catches the wind, three arches with carpets and lamps in their shade."""
    w, d = 12.0, 10.4
    g = Gebouw("Leem2", w, d, 912)
    p, rng = g.p, g.rng
    zand_, wit, bl = "#ecd2a2", "#fbf3e4", "#1c6fb0"
    H, Y, z = 3.7, 0., .14
    X = w / 2
    ry = -2.9                                              # the back of the arcade
    ar = [(-4.3, -2.1), (-1.3, 1.3), (2.1, 4.3)]
    # the front: three arches
    q = Part()
    slab(q, w, H + .7, "stuc", zand_, [gat(a, b, z, 1.85, (b - a) / 2 * 1.05) for a, b in ar], dik=.45)
    for a, b in ar:
        m, r = (a + b) / 2, (b - a) / 2
        lijn(q, [(a - .10, z)] + boog(a - .10, b + .10, 1.85, r * 1.05 + .10, 18) + [(b + .10, z)], .20, .10, .05, "stone", wit)
    for x in (-5.15, -1.7, 1.7, 5.15):                     # pierced stars that glow
        for k in range(6):
            a = k * PI / 3
            q.box(x - .02, x + .02, .0, .03, 3.45, 3.46, "stone", wit, 0) if False else None
        stervorm = np.array([(x + (.26 if j % 2 == 0 else .12) * math.sin(j * PI / 8), 3.3 + (.26 if j % 2 == 0 else .12) * math.cos(j * PI / 8)) for j in range(16)][::-1])
        upright(q, stervorm, (), .02, .02, "glow", rgb("#ffd98a", .35))
        upright(q, np.array([(x + .34 * math.cos(t), 3.3 + .34 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]), (), .012, .02, "gloss", bl)
    p.put(bak(q), [(0, 0, 0)])
    strook(p, [(-X, 0), (X, 0)], [(0, 0), (.10, .03), (.12, .12), (.04, .18), (0, .18)], "stone", wit, False, z=H + .1)
    tegels(p, -X + .2, X - .2, H + .30, H + .62, [], .012, .16, "#ffffff", bl, "#ffcf3a")
    # the arcade: floor of tiles, a wall with a blue door and lamps of coloured glass
    r_ = raamvak("stuc", wit, .9, .95, 2.0, hoog=.45, soort="roeden", lintel=None, sill=bl, frame=bl, kans=1.)
    def dv(q, b, h, r):
        slab(q, b, h, "stuc", wit, [gat(-.65, .65, z, 1.95, .65)])
        boogdeur(q, 0, 1.3, 1.95, bl, wit)
    dv.deur = lambda b: (0., 1.3)
    g.wand((-X, ry), (X, ry), 0, H, [r_, dv, r_])
    from zalen import tegelvloer
    tegelvloer(p, -X + .3, X - .3, ry, -.02, "#fff6e4", "#8fbcd0", .55, z)
    p.box(-X + .02, X - .02, ry - .02, .02, -.02, z - .01, "stone", "#e2d2b0", 0)
    p.quad((0, ry / 2, H - .02), RIGHT, (0, 1, 0), w - .4, -ry, "stuc", (0, 0, w - .4, -ry), wit)
    zk = raamvak("stuc", zand_, .8, 1.0, 2.0, hoog=.4, soort="roeden", lintel=None, sill=wit, frame=bl, kans=1.)
    g.wand((X, 0), (X, -d), 0, H + .7, [(blind("stuc", zand_), 2.9), zk, zk])
    g.wand((X, -d), (-X, -d), 0, H + .7, [zk] * 3)
    g.wand((-X, -d), (-X, 0), 0, H + .7, [zk, zk, (blind("stuc", zand_), 2.9)])
    for k, (x, c) in enumerate(((-3.2, "#ff6a3a"), (-2.6, "#3fc0d8"), (0., "#ffcf3a"), (2.7, "#c85ad0"), (3.4, "#4fd07a"))):
        lampion(p, x, -1.35 - (k % 2) * .4, 2.75 - (k % 3) * .12, c, .17, .7)
    # carpets over a rail, a bench with cushions, a water pipe that is a fountain
    for x, cs in ((-3.75, ("#c8302f", "#ffc52e", "#1c6fb0")), (-2.65, ("#1c6fb0", "#fff0d0", "#c8302f"))):
        for k in range(8):
            p.box(x - .46, x + .46, ry + .10, ry + .15, .45 + k * .2, .65 + k * .2, "fabric", cs[(k + (k > 3)) % 3], 0)
        ell(p, (x, ry + .16, 1.25), (.22, .012, .34), cs[1], "fabric", 6, 4)
    p.box(1.95, 4.5, ry + .02, ry + .75, z, z + .42, "stuc", wit, .05)
    for k in range(4):
        p.box(2.0 + k * .62, 2.55 + k * .62, ry + .06, ry + .70, z + .42, z + .54, "fabric", ("#c8302f", "#ffc52e", "#1c6fb0", "#ff8a5a")[k], .05)
        p.box(2.05 + k * .62, 2.5 + k * .62, ry + .04, ry + .16, z + .52, z + .92, "fabric", ("#ffc52e", "#1c6fb0", "#fff0d0", "#c8302f")[k], .05)
    g.binnen = [(1.95, 4.5, ry, ry + .75, 0., z + .44, True)]
    # the roof: a big dome, two small ones, the tower
    zt = H + .06
    p.plate(rechthoek(-X + .3, X - .3, -.4, -d + .3), (), H + .08, .1, "stuc", tone(zand_, .97))
    for i, (a, b) in enumerate((((X, 0), (X, -d)), ((X, -d), (-X, -d)), ((-X, -d), (-X, 0)))):
        strook(p, [a, b], [(0, .55), (0, .70), (-.32, .70), (-.32, 0)], "stuc", zand_, False, z=H)
    strook(p, [(-X, 0), (X, 0)], [(0, .70), (-.45, .70), (-.45, 0)], "stuc", zand_, False, z=H)
    dx, dy, R = .9, -6.7, 2.35
    muurring(p, cirkel(dx, dy, R, 36)[::1], H + .05, H + 1.0, "stuc", wit)
    for k in range(10):
        a = k * PI / 5 + .15
        q = Part()
        upright(q, rect(-.24, .24, 0, .2) if False else np.vstack([[(-.2, 0), (.2, 0)], [(.2 * math.cos(t), .25 + .22 * math.sin(t)) for t in np.linspace(0, PI, 9)]]), (), .02, .03, "glow", rgb("#ffe0a0", .45))
        p.put(q, [(dx + (R + .0) * math.cos(a), dy + (R + .0) * math.sin(a), H + .38)], a - PI / 2)
    prof = [(R + .12, 0), (R + .12, .10), (R * 1.0, .14)] + [(R * math.cos(t) ** .9 * (1 + .05 * math.sin(2 * t)), .14 + 2.35 * math.sin(t)) for t in np.linspace(.03, PI / 2 - .05, 16)] + [(0, 2.62)]
    p.lathe(prof, "stuc", bl if False else "#2f8fc8", 40, (dx, dy, H + 1.0), 60)
    p.lathe([(.10, 0), (.16, .10), (.07, .22), (.05, .5), (.12, .62), (.05, .75), (0, 1.0)], "gloss", GOLD, 12, (dx, dy, H + 3.55))
    for x, y, r in ((4.6, -8.8, .95), (4.6, -3.6, .95)):
        p.lathe([(r + .08, 0), (r + .08, .35), (r, .38)] + [(r * math.cos(t), .38 + r * .95 * math.sin(t)) for t in np.linspace(.03, PI / 2, 9)], "stuc", wit, 24, (x, y, H + .05), 60)
        p.ball((x, y, H + 1.42), .10, "gloss", GOLD, 9, 6)
        g.doos(x - r, x + r, y - r, y + r, H + 1.3, H)
    tx, ty, b, zt2 = -4.2, -7.6, 1.1, 10.2
    q = Part()
    slab(q, 2 * b, zt2 - H, "stuc", zand_, [gat(-.72 + k * .52, -.38 + k * .52, 3.9, 5.7, .17) for k in range(3)], dik=.25)
    for k in range(3):
        q.box(-.72 + k * .52, -.38 + k * .52, -.35, -.24, 3.9, 5.95, "paint", "#5a4632", 0)
    for zz in (3.4, 6.1):
        q.box(-b - .06, b + .06, -.04, .08, zz, zz + .14, "stone", wit, .02)
    for k in range(7):
        q.box(-.95 + k * .30, -.79 + k * .30, 0, .025, 2.7 + .25 * (k % 2), 2.86 + .25 * (k % 2), "gloss", bl, 0)
    bak(q)
    for a in range(4):
        t = a * PI / 2
        p.put(q, [(tx + b * math.cos(t + PI / 2), ty + b * math.sin(t + PI / 2), H)], t)
    for a in range(5):                                     # sticks for the birds
        for s in (-1, 1):
            p.cyl((tx - .7 + .35 * a, ty + s * (b - .1), zt2 - .45), (tx - .7 + .35 * a, ty + s * (b + .45), zt2 - .45), .035, "bark", "#7a5636", 5)
    strook(p, rechthoek(tx - b, tx + b, ty + b, ty - b), [(0, 0), (.12, .04), (.12, .16), (-.3, .2)], "stone", wit, z=zt2)
    p.lathe([(b * .9 * math.cos(t), b * .75 * math.sin(t)) for t in np.linspace(0, PI / 2, 8)], "stuc", "#2f8fc8", 20, (tx, ty, zt2 + .16), 60)
    p.ball((tx, ty, zt2 + 1.05), .11, "gloss", GOLD, 9, 6)
    # stairs on the left go up to the roof; cushions and a cloth for shade
    n = 11
    for k in range(n):
        a = -.35 - .44 * k
        R_ = (H + .10) / n
        p.box(-X - 1.15, -X, a - .44, a, -DIEP, R_ * (k + 1), "stuc", tone(zand_, 1. - .03 * (k % 2)), .04)
        g.doos(-X - 1.15, -X, a - .44, a, R_ * (k + 1), 0, True)
    ye = -.35 - .44 * n
    p.box(-X - 1.15, -X + .02, ye - 1.1, ye + .02, -DIEP, H + .10, "stuc", zand_, .04)
    g.doos(-X - 1.15, -X + .35, ye - 1.1, ye, H + .10, 0, True)
    p.box(-X - .04, -X + .36, ye - 1.05, ye - .05, H + .06, H + .12, "stone", wit, .01)
    zl = [np.array(v) for v in ((-5.6, -.5, 2.3), (-1.6, -.6, 2.0), (-1.4, -4.0, 2.7), (-5.4, -3.9, 2.4))]
    for x, y, h in zl:
        paal(p, x, y, H + .05, H + h, .055)
    U = np.linspace(0, 1, 11)
    p.sheet(np.array([[tuple((zl[0] * (1 - u) + zl[1] * u) * (1 - v) + (zl[3] * (1 - u) + zl[2] * u) * v + np.array([0, 0, H - .75 * math.sin(PI * u) * math.sin(PI * v)])) for u in U] for v in U]), "fabric", "#ff8a5a", None, two=True)
    for x, y, c in ((-4.4, -1.6, "#ffc52e"), (-2.6, -1.4, "#1c6fb0"), (-3.5, -2.9, "#c8302f")):
        zitkussen(p, x, y, H + .08, c, .36)
    p.lathe([(0, .26), (.45, .26), (.48, .30), (0, .31)], "gloss", GOLD, 20, (-3.5, -2.0, H + .08))
    # before the door: a round basin with a jet, palms in pots
    for s in (-1, 1):
        kruik(p, s * 5.35, .45, 0, .9)
        palm_(p, s * 5.35, .45, .75, 1.7, rng)
    g.doos(-X, X, -d, ry, H + .10)
    g.doos(-X, X, ry, 0, H + .10, H - .3)
    for a, b_ in zip([-X] + [v[1] for v in ar], [v[0] for v in ar] + [X]):
        g.doos(a, b_, -.45, 0, H)
    for x in (-X + .15, X - .15):
        g.doos(x - .15, x + .15, ry, 0, H)
    g.doos(-X, X, ry, .05, z, 0, True)
    for a, b_, y0_, y1_ in ((-X, X, -.45, 0), (X - .32, X, -d, 0), (-X, X, -d, -d + .32), (-X, -X + .32, ye, 0), (-X, -X + .32, -d, ye - 1.1)):
        g.doos(a, b_, y0_, y1_, H + .70, H)
    g.doos(dx - R * .8, dx + R * .8, dy - R * .8, dy + R * .8, H + 2.6, H)
    g.doos(tx - b, tx + b, ty - b, ty + b, zt2, H)
    g.zalen.append((0., -.02, z, 0., w - .6, 2.8, 3.5, 2.6, 1))
    g.lamp(0, -1.5, 2.5, 280., "#ffc070")
    g.lamp(3.2, -1.5, 2.3, 160., "#ffb0e0")
    g.lamp(-3.4, -2.0, H + 1.6, 130., "#ffc070")
    g.voetkleur = "#cdb48a"
    g.grond = [rechthoek(-X, X, 0, -d)]
    g.deuren = [(0., 0., 2.6, 0.), (-X - .57, -.35, 1.1, 0.)]
    return g.klaar()


def palm_(p, x, y, z, h, rng, col="#4f8f3a"):
    """A small palm with feathered leaves."""
    p.pipe(curve([(x, y, z), (x + .05, y, z + h * .5), (x + .02, y + .03, z + h)], 8), .07, "bark", "#8a6a48", 8)
    for k in range(9):
        a = k * 2 * PI / 9 + rng.uniform(-.1, .1)
        l = h * rng.uniform(.60, .75)
        P = curve([(x + .02, y + .03, z + h), (x + l * .55 * math.cos(a), y + l * .55 * math.sin(a), z + h + l * .32), (x + l * math.cos(a), y + l * math.sin(a), z + h - l * .12)], 9)
        s = np.array([-math.sin(a), math.cos(a), 0])
        B = np.interp(np.linspace(0, 1, 9), [0, .15, .5, 1], [.03, .16, .17, .01])
        p.sheet(np.array([[tuple(q - s * b - [0, 0, b * .55]), tuple(q), tuple(q + s * b - [0, 0, b * .55])] for q, b in zip(P, B)]), "fabric", tone(col, rng.uniform(.88, 1.12)), None, two=True)


# ------------------------------------------------------------------ 7: round huts in the savanna
def rond1():
    """Two round huts painted in bright patterns, under pointed roofs of reed; a giraffe looks over, meerkats stand on guard."""
    w, d = 12.0, 10.6
    g = Gebouw("Rond1", w, d, 913)
    g.voet = None
    p, rng = g.p, g.rng
    kl = ("#fff3dc", "#d8452e", "#ffb52e", "#1f6f9a", "#2b2320", "#4f9f5a")
    def hut(cx, cy, R, H, deur, seed, open_=False):
        """Wall with a doorway and two round windows, bands of triangles and zigzags all round."""
        db = .72 if open_ else .62
        half = math.asin(db / R)
        a0, a1 = deur + half, deur - half + 2 * PI
        n = 48
        A = np.linspace(a0, a1, n + 1)
        P = lambda r, a, z: (cx + r * math.cos(a), cy + r * math.sin(a), z)
        rijen_ = [(-3.8, 0), (0, 0), (0, H)]
        p.sheet(np.array([[P(R + .10, a, z_) for a in np.linspace(0, 2 * PI, 49)] for z_ in (-3.8, .0)]), "stuc", "#b88a62", None, flip=True)
        p.sheet(np.array([[P(R, a, 0.) for a in A], [P(R, a, H) for a in A]]), "stuc", kl[0], None, flip=True)
        p.sheet(np.array([[P(R - .22, a, 0.) for a in A], [P(R - .22, a, H) for a in A]]), "glowpaint", rgb("#e8c890", .18), None, flip=False)
        for a in (a0, a1):                                 # the sides of the doorway
            p.sheet(np.array([[P(R - .22, a, 0), P(R + .02, a, 0)], [P(R - .22, a, H), P(R + .02, a, H)]]), "stuc", kl[0], None, two=True)
            p.cyl(P(R + .03, a, 0), P(R + .03, a, 2.15), .075, "bark", "#6f4a2c", 8)
        p.sweep([P(R + .03, a1 - 2 * PI, 2.18), P(R + .03, a0, 2.18)], rect(-.09, .09, -.09, .09), "wood", "#6f4a2c", up=(0, 0, 1))
        B = np.linspace(a1 - 2 * PI, a0, 5)                 # wall over the door
        p.sheet(np.array([[P(R, a, 2.2) for a in B], [P(R, a, H) for a in B]]), "stuc", kl[0], None, two=True)
        # bands: (height, kind)
        def driehoek(a, b, z0, z1, col, op=True):
            m = (a + b) / 2
            v = [P(R + .012, a, z0 if op else z1), P(R + .012, m, z1 if op else z0), P(R + .012, b, z0 if op else z1)]
            v = v if op else v[::-1]
            p.add("paint", np.array(v), np.array([(0, 2, 1)]), None, None, rgb(col))
        N = int(round((a1 - a0) * R / .42))
        G = np.linspace(a0 + .02, a1 - .02, N + 1)
        rings = lambda z0, z1, col: p.sheet(np.array([[P(R + .010, a, z0) for a in A], [P(R + .010, a, z1) for a in A]]), "paint", col, None, flip=True)
        rings(0, .16, kl[3]), rings(.16, .20, kl[4])
        for k in range(N):
            driehoek(G[k], G[k + 1], .22, .62, kl[1 + (k + seed) % 2])
            driehoek(G[k], G[k + 1], H - .52, H - .16, kl[(3, 5)[(k + seed) % 2]], False)
        rings(.66, .70, kl[4]), rings(H - .14, H - .06, kl[1]), rings(H - .60, H - .56, kl[4])
        for k in range(N):                                 # a zigzag round the middle
            a, b = G[k], G[k + 1]
            m = (a + b) / 2
            for (u, z0), (v, z1) in (((a, 1.92), (m, 2.05)), ((m, 2.05), (b, 1.92))):
                Q = np.array([P(R + .012, u, z0 - .035), P(R + .012, v, z1 - .035), P(R + .012, v, z1 + .035), P(R + .012, u, z0 + .035)])
                p.add("paint", Q, np.array([(0, 2, 1), (0, 3, 2)]), None, None, rgb(kl[1]))
        for t in (deur + 1.25, deur - 1.25):               # round windows with a painted sun about them
            c, e = np.array(P(R + .015, t, 1.32)), np.array([-math.sin(t), math.cos(t), 0.])
            q = Part()
            for k in range(14):
                b = k * 2 * PI / 14
                q.add("paint", np.array([(.36 * math.cos(b - .16), 0, .36 * math.sin(b - .16)), (.36 * math.cos(b + .16), 0, .36 * math.sin(b + .16)), (.54 * math.cos(b), 0, .54 * math.sin(b))]), np.array([(0, 2, 1)]), None, None, rgb(kl[2] if k % 2 else kl[1]))
            q.pipe([(.33 * math.cos(b), .02, .33 * math.sin(b)) for b in np.linspace(0, 2 * PI, 19)[:-1]], .05, "stuc", kl[3], 6, loop=True)
            q.plate(cirkel(0, 0, .31, 18), (), 0., 0., "glow", rgb("#ffcf7a", .42)) if False else None
            upright(q, np.array([(.31 * math.cos(b), .31 * math.sin(b)) for b in np.linspace(0, 2 * PI, 19)[:-1]]), (), .012, .02, "glow", rgb("#ffcf7a", .42))
            for s in (-.1, .1):
                q.cyl((s, .03, -.29), (s, .03, .29), .018, "wood", "#6f4a2c", 5)
            p.put(q, [tuple(c)], t - PI / 2)
        kegel(p, cx, cy, H - .12, R + .85, R * 1.05, rng, RIET, 4, 30)
        for k in range(10):                                # posts under the brim
            a = k * 2 * PI / 10 + .31
            if abs((a - deur + PI) % (2 * PI) - PI) > .3:
                p.cyl(P(R + .62, a, -.3), P(R + .62, a, H - .05), .05, "bark", "#7a5636", 6)
        p.plate(cirkel(cx, cy, R - .2, 28), (), .05, 0., "stuc", "#c8956a")
    c1, R1, c2, R2 = (2.0, -5.9), 3.1, (-3.6, -4.2), 2.15
    hut(*c1, R1, 2.75, PI / 2 + .12, 0, True)
    hut(*c2, R2, 2.45, PI / 2 - .25, 1, True)
    # inside the big one: a rug, drums, a bowl of fruit, masks
    for k in range(6):
        p.lathe([(2.0 - .3 * k, .055 + k * .001), (0, .055 + k * .001)], "fabric", kl[(1, 2, 3, 0, 5, 1)[k]], 26, (c1[0], c1[1], 0))
    def trom(x, y, h, r, c):
        p.lathe([(r * .75, 0), (r * .62, h * .35), (r, h * .92), (r, h), (0, h)], "wood", c, 16, (x, y, .05))
        p.lathe([(r * .96, .002), (0, .002)], "fabric", "#fff0d8", 16, (x, y, .05 + h))
        for k in range(10):
            t = k * .628
            p.cyl((x + r * 1.01 * math.cos(t), y + r * 1.01 * math.sin(t), .05 + h * .95), (x + r * .72 * math.cos(t + .3), y + r * .72 * math.sin(t + .3), .05 + h * .4), .010, "fabric", kl[2], 4)
    trom(c1[0] - 1.1, c1[1] - 1.5, .75, .28, "#a8552c"), trom(c1[0] - .4, c1[1] - 2.0, .55, .24, "#7a3f22"), trom(c1[0] + .35, c1[1] - 2.0, .9, .22, "#c8783a")
    vuurpot(p, c1[0], c1[1] + .1, .05, .8)
    for x, y, c in ((1.5, .6, kl[2]), (-1.6, .5, kl[1]), (1.6, -1.0, kl[3])):
        zitkussen(p, c1[0] + x, c1[1] + y, .05, c, .32)
    hangmat(p, (c2[0] - 1.6, c2[1] - .9, 1.55), (c2[0] + 1.6, c2[1] - .9, 1.55), "#1f6f9a", "#ffc52e", .6)
    # a wall that joins them, with shells and birds painted on it
    q = Part()
    slab(q, 2.4, 1.35, "stuc", kl[2], (), dik=.26)
    for k, c in enumerate((kl[1], kl[3], kl[0], kl[4], kl[5])):
        upright(q, np.array([(-1.0 + k * .45, .2), (-.8 + k * .45, .55), (-1.0 + k * .45, .9), (-1.2 + k * .45, .55)][::-1]), (), .012, .012, "paint", c)
    p.put(bak(q), [(-1.45, -3.6, 0)], .1)
    p.pipe([(-2.6, -3.75, 1.38), (-.3, -3.5, 1.38)], .16, "stuc", kl[0], 9)
    g.doos(-2.6, -.4, -3.95, -3.4, 1.5)
    # a giraffe behind the wall, meerkats on the roof, a calabash tree, pots, a drum before the door
    giraf_(p, -1.4, -6.6, 0, .35)
    for x, y, zz, a in ((c2[0] + .1, c2[1] + 1.25, 3.05, 0.), (c2[0] - .55, c2[1] + 1.1, 3.0, .5), (c2[0] + .75, c2[1] + 1.05, 3.0, -.5)):
        stokstaart(p, x, y, zz, a)
    kruik(p, -.75, -2.2, 0, .85, kl[1], kl[2]), kruik(p, -.2, -1.8, 0, .55, kl[3], kl[0]), kruik(p, 5.2, -2.4, 0, 1.0, kl[2], kl[4])
    trom(-5.2, -1.3, .8, .32, "#a8552c")
    vuurpot(p, -1.6, -1.2, 0, 1.)
    for x, y, a in ((-2.6, -.95, .4), (-.6, -.8, -.5)):
        p.cyl((x - .4 * math.cos(a), y - .4 * math.sin(a), .16), (x + .4 * math.cos(a), y + .4 * math.sin(a), .16), .16, "bark", "#7a5636", 10)
    # boxes: rings with a doorway
    for (cx, cy), R, deur in ((c1, R1, PI / 2 + .12), (c2, R2, PI / 2 - .25)):
        n = 11
        half = .66
        dx = cx + R * math.cos(deur)
        for k in range(n):
            x0, x1 = cx - R + 2 * R * k / n, cx - R + 2 * R * (k + 1) / n
            m0, m1 = min(abs(x0 - cx), abs(x1 - cx)), max(abs(x0 - cx), abs(x1 - cx))
            yo = math.sqrt(max(.15, R * R - ((m0 + m1) / 2) ** 2))
            yi = math.sqrt(max(0., (R - .24) ** 2 - m1 ** 2)) if m1 < R - .24 else 0.
            for s in (-1, 1):
                stuk = [(x0, x1)]
                if s > 0:
                    stuk = [v for v in ((x0, min(x1, dx - half)), (max(x0, dx + half), x1)) if v[1] - v[0] > .03]
                for u, v in stuk:
                    a, b = sorted((cy + s * yi, cy + s * yo))
                    g.doos(u, v, a, b, 2.6)
        g.doos(cx - R * .75, cx + R * .75, cy - R * .75, cy + R * .75, 3.4, 2.7)
        g.binnen.append((cx - R + .2, cx + R - .2, cy - R + .2, cy + R - .2, -.6, .05, True))
    g.binnen += [(c1[0] - .4, c1[0] + .4, c1[1] - .3, c1[1] + .5, 0., .4, False)]
    g.doos(-2.1, -.9, -7.4, -5.6, 2.2)
    g.lamp(c1[0], c1[1] + .2, 1.6, 220., "#ffab55")
    g.lamp(c2[0], c2[1], 1.6, 130., "#ffc070")
    g.lamp(-1.6, -1.2, 1.1, 130., "#ff9a4a")
    g.deuren = [(c1[0], -1.2, 1.6, 0.)]
    g.grond = []
    return g.klaar()


def stokstaart(p, x, y, z, yaw=0., s=1.):
    q = Part()
    c, l, k_ = "#c89a64", "#ecd2a6", "#4a3426"
    ell(q, (0, 0, .22), (.075, .065, .20), c, "fabric", 12, 8)
    ell(q, (0, .025, .22), (.055, .05, .16), l, "fabric", 10, 7)
    ell(q, (0, .01, .46), (.062, .065, .062), c, "fabric", 12, 8)
    ell(q, (0, .07, .445), (.028, .045, .025), l, "fabric", 8, 5)
    q.ball((0, .115, .45), .012, "gloss", k_, 6, 4)
    for e in (-1, 1):
        ell(q, (e * .032, .052, .475), (.020, .014, .018), k_, "fabric", 8, 5)
        q.ball((e * .032, .066, .478), .009, "gloss", "#ffffff", 5, 4)
        q.ball((e * .058, -.01, .50), .018, "fabric", k_, 6, 4)
        q.pipe([(e * .06, .02, .33), (e * .065, .075, .27), (e * .02, .10, .26)], .014, "fabric", c, 5)
        ell(q, (e * .045, .04, .02), (.03, .055, .02), c, "fabric", 8, 5)
    q.pipe([(0, -.05, .06), (0, -.14, .03), (.03, -.26, .03)], .015, "fabric", k_, 5)
    p.put(q, [(x, y, z)], yaw, s * 1.15)


def giraf_(p, x, y, z, yaw=0.):
    from villa import giraf
    q = Part()
    giraf(q, 0, 0, 0)
    p.put(q, [(x, y, z)], yaw)


def zode(p, P):
    """A skin of real turf over a grid of points, its colour running from light to dark like a meadow (it was a chequered cloth: a colour per square)."""
    p.sheet(P, "turf", "#8fc85a", P[:, :, :2] / 2.0, flip=True)
    c = p.mats["turf"][-1]
    Q = np.asarray(c[0], float)
    n = .5 + .25 * np.sin(Q[:, 0] * .9 + 1.3 * np.sin(Q[:, 1] * .55)) + .25 * np.sin(Q[:, 1] * 1.1 - Q[:, 0] * .37 + 2.)
    a, b = rgb("#74ae45"), rgb("#9fd063")
    c[4] = (a + (b - a) * n[:, None])[c[1]].astype(c[4].dtype)


def sprieten(p, plek, rng, n=7, hoog=.17):
    """Blades of grass in tufts, each one thin triangle; they show both sides."""
    A = np.repeat(np.asarray(plek, float), n, 0)
    k = len(A)
    t, r = rng.uniform(0, 2 * PI, k), rng.uniform(0, .09, k)
    voet = A + np.column_stack([r * np.cos(t), r * np.sin(t), np.full(k, -.03)])
    h, b, s = hoog * rng.uniform(.55, 1.25, k), rng.uniform(.010, .017, k), t + rng.normal(0, .8, k)
    zij = np.column_stack([-np.sin(s) * b, np.cos(s) * b, np.zeros(k)])
    top = voet + np.column_stack([np.cos(s) * h * .45, np.sin(s) * h * .45, h])
    V = np.stack([voet - zij, voet + zij, top], 1).reshape(-1, 3)
    K = np.array([rgb(q) for q in ("#5f9a34", "#7dbb46", "#a3cf5f")])[rng.integers(0, 3, k)]
    p.add("leaf", V, np.arange(3 * k).reshape(-1, 3), np.tile(np.array([0., 0., 1.]), (k, 3, 1)), None, K)


# ------------------------------------------------------------------ 8: a roof of grass
def turf1():
    """Three gables under one roof of grass that comes down to the ground on the right: walk up it, past the goats, to the bench on the ridge."""
    w, d = 13.4, 9.0
    g = Gebouw("Turf1", w, d, 914)
    p, rng = g.p, g.rng
    H, h, n = 2.15, 2.15, 3
    X0, B = -w / 2, 3.05                                   # three houses of 3.05 m, then the hill
    kl = (("#c8302f", "#ffffff"), ("#22506f", "#fff3d6"), ("#e0a52e", "#ffffff"))
    y1, y0 = -.5, -d
    for k in range(n):
        x0 = X0 + B * k
        q = Part()
        o = np.array([(-B / 2 + .28, 0), (B / 2 - .28, 0), (B / 2 - .28, H - .15), (0, H + h - .35), (-B / 2 + .28, H - .15)])
        c, wit = kl[k]
        gaten = [gat(-.55, .55, .05, 2.0)] if k == 1 else [gat(-.62, .62, .85, 1.95)]
        upright(q, o, gaten + [np.array([(.30 * math.cos(t), 2.95 + .30 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]])], 0, .25, "wood", c)
        for j in range(9):                                 # upright battens
            x = -B / 2 + .42 + j * (B - .84) / 8
            top = H - .15 + (h - .2) * (1 - abs(x) / (B / 2 - .28))
            for z0, z1 in ([(0, .8), (2.02, top)] if k != 1 and abs(x) < .72 else [(2.12, top)] if k == 1 and abs(x) < .66 else [(0, top)]):
                if abs(x) < .36:
                    for a, b in ((z0, min(z1, 2.58)), (max(z0, 3.32), z1)):
                        if b - a > .05:
                            q.box(x - .025, x + .025, 0, .03, a, b, "wood", tone(c, .85), 0)
                elif z1 - z0 > .05:
                    q.box(x - .025, x + .025, 0, .03, z0, z1, "wood", tone(c, .85), 0)
        if k == 1:
            voordeur(q, 0, 1.1, .05, 2.0, "#2f7f5a", -.18, licht=False, dubbel=False, trim=wit)
        else:
            raam(q, -.62, .62, .85, 1.95, -.16, wit, "kruis", 0, wit, None, rng, kans=1.)
            bloembak(q, -.62, .62, .10, .30, .62, .2, rng, wit, COLS[k], 1.)
        upright(q, np.array([(.29 * math.cos(t), 2.95 + .29 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]]), (), -.12, .02, "kamer", (1., 1., 1., .5)) if False else q.quad((0, -.13, 2.95), RIGHT, UP, .62, .62, "kamer", (0, 0, 1, 1), (1., 1., 1., .4))
        q.pipe([(.32 * math.cos(t), .02, 2.95 + .32 * math.sin(t)) for t in np.linspace(0, 2 * PI, 19)[:-1]], .045, "paint", wit, 6, loop=True)
        for s in (-1, 1):                                  # boards along the slope, crossed at the top
            a, b = np.array([s * (B / 2 - .02), .12, H - .28]), np.array([-s * .22, .12, H + h + .14])
            q.sweep([tuple(a), tuple(b)], rect(-.035, .035, -.13, .13), "paint", wit, up=(0, 1, 0))
            ell(q, tuple(b + [0, .02, .06]), (.11, .05, .11), wit, "paint", 10, 6)
        p.put(q, [(x0 + B / 2, y1, 0)])
        # stacked stones between the houses
    for k in range(n + 1):
        x = X0 + B * k
        for j in range(9):
            for i in range(2):
                p.boxes(np.array([[x - .30 + i * .30 + rng.uniform(-.02, .02), x + (i * .30) + rng.uniform(-.02, .02), y1 - .5, y1 + .06 + rng.uniform(-.04, .05), .24 * j, .24 * j + .23]]), "stone", tone("#8f8b84", rng.uniform(.85, 1.15)), .035) if 0 < k or i else None
    # the grass: a height for every point, three ridges that end in a hill on the right
    x_h = X0 + B * n                                       # the last ridge ends here, the hill begins
    def hoogte(x, y):
        z = -9.
        for k in range(n):
            c = X0 + B * (k + .5)
            z = max(z, H + h - h * abs(x - c) / (B / 2) * 1.0)
        z = max(z, H - .10) if x < x_h else z
        c = X0 + B * (n - .5)
        if x > c:
            z = max(H + h - (x - c) * .655, -.3)
        # a hollow behind the ridges, so that he walks from one to the next
        u = min(1., max(0., (-4.4 - y) / 1.2))
        zv = H + h - .25 if x < c else z
        return z * (1 - u) + max(z, zv) * u
    xs = np.linspace(X0 - .35, w / 2 + .9, 74)
    ys_ = np.linspace(y1 + .10, y0 - .1, 34)
    P = np.array([[(x, y, hoogte(x, y) + .10 + .035 * math.sin(x * 3.1) * math.cos(y * 2.7)) for y in ys_] for x in xs])
    zode(p, P)
    for a, f in ((P[:, 0], True), (P[:, -1], False)):      # the cut edge: brown earth
        p.sheet(np.array([a, a - [0, 0, .30]]), "wood", "#a07850", np.stack([np.stack([np.arange(len(a)) * .2, np.zeros(len(a))], 1), np.stack([np.arange(len(a)) * .2, np.full(len(a), .3)], 1)]), two=True)
    # walls of stacked field stones under the grass: the left flank, the back, the front of the hill
    def stapelmuur(a, b, top, y=0.):
        """From a to b (seen from outside: from left to right); top(t) its height at t metres from a."""
        a, b = np.array(a, float), np.array(b, float)
        L = float(np.linalg.norm(b - a))
        q = Part()
        T_ = np.linspace(0, L, max(2, int(L / .5) + 1))
        o = np.vstack([[(-L / 2, -DIEP), (L / 2, -DIEP)], [(t - L / 2, max(top(t) - .06, -.3)) for t in T_[::-1]]])
        upright(q, o, (), y, .22, "blok", "#a8a29a")
        z = 0.
        rij = 0
        while z < H + h:                                   # big stones that stand out of it
            t = .15 + .3 * (rij % 2)
            while t < L - .2:
                l_ = rng.uniform(.38, .72)
                if min(top(t), top(min(L, t + l_))) > z + .42 and rng.random() < .62:
                    q.box(t - L / 2, t + l_ - .04 - L / 2, y - .05, y + rng.uniform(.03, .09), z + .02, z + .30, "stone", tone("#a39d94", rng.uniform(.82, 1.16)), .05)
                t += l_
            z += .32
            rij += 1
        m_ = (a + b) / 2
        p.put(bak(q), [(m_[0], m_[1], 0)], math.atan2(b[1] - a[1], b[0] - a[0]))
    for (a, b), f_ in ((((X0 - .28, y0), (X0 - .28, y1)), lambda t: hoogte(X0 - .28, y0 + t)), (((w / 2 + .6, y0), (X0 - .28, y0)), lambda t: hoogte(w / 2 + .6 - t, y0)), (((x_h - .1, y1 - .12), (w / 2 + .6, y1 - .12)), lambda t: hoogte(x_h - .1 + t, y1 - .12))):
        stapelmuur(a, b, f_)
    zaai = np.random.default_rng(9141)
    sprieten(p, [(x, y, hoogte(x, y) + .1) for x, y in zip(zaai.uniform(X0 - .2, w / 2 + .7, 1700), zaai.uniform(y0, y1, 1700)) if hoogte(x, y) > .05], zaai)
    for k in range(230):                                   # flowers
        x, y = rng.uniform(X0, w / 2 + .6), rng.uniform(y0 + .1, y1)
        z = hoogte(x, y) + .1
        if k % 6 == 0:
            bloesem(p, (x - .1, y - .1, z + .08), (x + .1, y + .1, z + .22), 2, rng, COLS[k % 4], 1.2)
    # who lives on it: two goats, a bench, a chimney, a flag
    geit(p, X0 + B * 1.5 + .1, -2.6, H + h + .08, .5), geit(p, X0 + B * .5, -5.9, H + h - .1, -1.0, .8, "#c8a27a")
    geit(p, x_h + .8, -6.8, hoogte(x_h + .8, -6.8) + .1, 2.2, .62)
    zb = H + h - .15
    bankje(p, X0 + B * 2.0, -6.9, zb, PI, "#c8302f")
    schoorsteen(p, X0 + B * 1.0, -7.9, H + .8, H + h + .9, "blok", "#a8a29a", .75, .7, 1)
    vlaggetje(p, X0 + B * 2.5, -1.2, H + h + .05, 2.6, ("#22506f", "#ffd23f", "#22506f"), 1.1)
    laarzen(p, X0 + B * 1.5 + .75, -.2, 0), laarzen(p, X0 + B * 1.5 + 1.0, -.25, 0, "#22506f")
    q = Part()                                             # fish on a rack, a boat hook, a round shield
    for s in (-.8, .8):
        q.cyl((s, 0, 0), (s, 0, 1.8), .05, "bark", "#7a5636", 7)
    q.cyl((-.95, 0, 1.75), (.95, 0, 1.75), .04, "bark", "#7a5636", 7)
    for k in range(6):
        ell(q, (-.62 + k * .25, 0, 1.48), (.045, .02, .17), ("#9fb8c4", "#d8a07a")[k % 2], "gloss", 8, 6)
        q.plate(np.array([(0, 0)] * 3), (), 0, 0, "gloss", "#9fb8c4") if False else None
    p.put(q, [(x_h + 1.2, .15, 0)])
    # boxes: the ridges in slabs, the hill in steps
    g.doos(X0, x_h, y0, y1, H - .02)
    for k in range(n):
        c = X0 + B * (k + .5)
        for e in range(4):
            b = B / 2 * (1 - (e + .5) / 4.6)
            g.doos(c - b, c + b, y0, y1 - .1, H + h * (e + 1) / 4.6, 0, True)
    g.doos(X0, x_h - B * .5, y0, -5.3, H + h - .15, 0, True)
    c, m = X0 + B * (n - .5), 13
    xe = w / 2 + .75
    for e in range(m):
        a, b = c + (xe - c) * e / m, c + (xe - c) * (e + 1) / m
        g.doos(a, b, y0, y1 - .1, max(.12, hoogte((a + b) / 2, -2.) + .1), 0, True)
    g.lamp(X0 + B * 1.5, .5, 2.0, 160., "#ffc070")
    g.lamp(X0 + B * .5, .4, 1.6, 90., "#ffc070")
    g.grond = []
    g.voet = None
    p.box(X0 - .28, x_h + .1, y0, y1 - .05, -DIEP, .0, "stone", "#8f8b84", 0)
    g.deuren = [(X0 + B * 1.5, y1, 1.3, 0.)]
    return g.klaar()


def geit(p, x, y, z, yaw=0., s=1., col="#f4efe4"):
    q = Part()
    ell(q, (0, 0, .62), (.20, .40, .21), col, "fabric", 14, 9)
    ell(q, (0, .42, .84), (.10, .13, .19), col, "fabric", 10, 7, R=rotx(-.5))
    ell(q, (0, .60, 1.02), (.095, .17, .10), col, "fabric", 12, 8, R=rotx(.35))
    ell(q, (0, .74, .97), (.05, .05, .045), "#e8b8a8", "fabric", 8, 5)
    p_ = [(0, .66, .90), (0, .68, .76)]
    q.cyl(p_[0], p_[1], .04, "fabric", tone(col, .85), 7, .006)
    for e in (-1, 1):
        q.ball((e * .075, .65, 1.06), .018, "gloss", "#1c1c20", 6, 4)
        ell(q, (e * .15, .52, 1.05), (.075, .03, .035), col, "fabric", 8, 5)
        q.pipe(curve([(e * .045, .53, 1.10), (e * .07, .44, 1.28), (e * .10, .30, 1.30)], 7), .022, "bark", "#6f5a48", 6)
        for v in (-.27, .26):
            q.cyl((e * .11, v, 0), (e * .11, v, .5), .038, "fabric", col, 7)
            q.cyl((e * .11, v, 0), (e * .11, v, .06), .042, "gloss", "#4a3a30", 7)
    q.cyl((0, -.38, .72), (0, -.50, .84), .035, "fabric", col, 6, .01)
    p.put(q, [(x, y, z)], yaw, s)


def bankje(p, x, y, z, yaw, col):
    q = Part()
    for k in range(3):
        q.box(-.75, .75, -.22 + k * .15, -.09 + k * .15, .42, .47, "wood", col, .012)
    for k in range(2):
        q.box(-.75, .75, -.29, -.25, .58 + k * .18, .72 + k * .18, "wood", col, .012)
    for s in (-.6, .6):
        q.box(s - .04, s + .04, -.27, .18, 0, .42, "wood", "#6f4a2c", .012)
        q.box(s - .04, s + .04, -.31, -.27, .3, .95, "wood", "#6f4a2c", .012)
    p.put(q, [(x, y, z)], yaw)


# ------------------------------------------------------------------ 9: a tea house among the blossom
def krulldak(p, x0, x1, y0, y1, z, h, uit=1.0, col="#3f5660", mat="leisteen", krul=.55, rand="#c8302f", kop=.32):
    """A hipped roof with a hollow line and corners that turn up."""
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    A, B = (x1 - x0) / 2 + uit, (y1 - y0) / 2 + uit
    nk = max(.05, A - B) if A > B else .05
    n, m = 10, 18
    zf = lambda t, j: z + h * (t ** 1.55) + krul * (abs(2 * j / m - 1) ** 4) * (1 - t) ** 3
    for kant in range(4):
        rows = []
        for i in range(n + 1):
            t = i / n
            ex, ey = A + (nk - A) * t, B * (1 - t) + .02 * t
            c = [(-ex, ey), (ex, ey), (ex, -ey), (-ex, -ey)]
            a, b = np.array(c[kant]), np.array(c[(kant + 1) % 4])
            rows.append([(cx + (a + (b - a) * j / m)[0], cy + (a + (b - a) * j / m)[1], zf(t, j)) for j in range(m + 1)])
        P = np.array(rows)
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P[:, m // 2], axis=0), axis=1))])
        S = np.linalg.norm(P - P[:, m // 2:m // 2 + 1], axis=2) * np.sign(np.arange(m + 1) - m / 2)
        p.sheet(P, mat, col, np.stack(np.broadcast_arrays(S, L[:, None]), 2), flip=False)
        p.sheet(np.array([P[0] - [0, 0, .14], P[0]]), "paint", rand, None, flip=False)
        D = P[0] - [0, 0, .14]
        p.sheet(np.array([D, D * [0, 0, 1] + (D - [cx, cy, 0]) * [.72, .68, 0] + [cx, cy, .18]]), "wood", "#7a4a2c", None, flip=True)
        # ribs of round tiles
        for j in range(0, m + 1, 1):
            q = [tuple(P[i, j] + [0, 0, .03]) for i in range(0, n + 1 if 6 <= j <= m - 6 else max(3, int(n * min(1., (min(j, m - j) + 2) / 8.)) + 1), 2)]
            if len(q) > 1 and 0 < j < m:
                p.pipe(q, .035, "gloss", tone(col, 1.12), 5)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = []
            for t in np.linspace(0, 1, 9):
                ex, ey = A + (nk - A) * t, B * (1 - t)
                q.append((cx + sx * ex, cy + sy * ey, zf(t, 0) + .06))
            p.pipe(q, .085, "gloss", tone(col, .9), 8)
            p.pipe(curve([q[0], (q[0][0] + sx * .16, q[0][1] + sy * .16, q[0][2] + .10), (q[0][0] + sx * .20, q[0][1] + sy * .20, q[0][2] + .30)], 6), .06, "gloss", GOLD, 7)
    p.box(cx - nk - .2, cx + nk + .2, cy - .12, cy + .12, z + h - .02, z + h + kop, "gloss", tone(col, .9), .04)
    for s in (-1, 1):
        ell(p, (cx + s * (nk + .22), cy, z + h + kop), (.13, .11, .22), GOLD, "gloss", 10, 7)
    return z + h


def karper(p, x, y, z, yaw, c, s=1.):
    q = Part()
    ell(q, (0, 0, 0), (.09, .24, .035), "#fff6ee", "glowpaint", 12, 5)
    ell(q, (.01, .07, .012), (.065, .09, .03), c, "glowpaint", 10, 5)
    ell(q, (-.01, -.10, .010), (.05, .06, .03), c, "glowpaint", 8, 5)
    q.plate(np.array([(0, -.20), (.10, -.38), (0, -.33), (-.10, -.38)]), (), .012, 0., "glowpaint", "#ffe0d0")
    for e in (-1, 1):
        q.plate(np.array([(e * .07, .08), (e * .19, .0), (e * .08, .0)]), (), .008, 0., "glowpaint", "#ffe0d0")
    p.put(q, [(x, y, z)], yaw, s)


def thee1():
    """Paper doors that glow, a roof with corners that turn up, a red bridge over a pond of carp, a cherry tree in flower."""
    w, d = 11.0, 11.6
    g = Gebouw("Thee1", w, d, 915)
    p, rng = g.p, g.rng
    rood, hout = "#c8302f", "#8a5a34"
    z, H = .55, 2.75
    X, y1, y0 = 3.7, -5.0, -10.4                           # the room; before it a veranda, before that the pond
    vy = -3.7
    # the platform on short posts
    p.box(-X - 1.1, X + 1.1, y0 - .8, vy, z - .22, z - .06, "wood", hout, .02)
    planken(p, -X - 1.1, X + 1.1, y0 - .8, vy, z, rng, "x", .30, ("#c8935a", "#b9824a", "#c08a50"))
    for x in np.linspace(-X - .9, X + .9, 6):
        for y in (vy - .2, y0 - .6):
            p.box(x - .09, x + .09, y - .09, y + .09, -DIEP, z - .2, "wood", "#6f4a2c", .01)
            p.lathe([(.22, 0), (.18, .14), (0, .14)], "stone", "#a8a49a", 10, (x, y, 0))
    g.doos(-X - 1.1, X + 1.1, y0 - .8, vy, z, 0, True)
    # walls: posts, white panels below, paper with a grid above; the middle stands open
    def paneel(q, b, h, r, open_=False):
        for s in (-1, 1):
            q.box(s * b / 2 - .07, s * b / 2 + .07, -.10, .05, 0, h, "wood", hout, .01)
        q.box(-b / 2, b / 2, -.10, .05, h - .16, h, "wood", hout, .01)
        if open_:
            return
        q.box(-b / 2, b / 2, -.08, .02, 0, .10, "wood", hout, .01)
        q.box(-b / 2 + .07, b / 2 - .07, -.05, -.02, .10, .62, "wood", "#c8935a", 0)
        q.quad((0, -.03, (.62 + h - .5) / 2), RIGHT, UP, b - .14, h - 1.12, "glow", (0, 0, 1, 1), rgb("#fff0cc", .62))
        for x in np.linspace(-b / 2 + .07, b / 2 - .07, 5):
            q.box(x - .012, x + .012, -.03, .0, .62, h - .5, "wood", hout, 0)
        for zz in np.linspace(.62, h - .5, 6):
            q.box(-b / 2 + .07, b / 2 - .07, -.03, .0, zz - .012, zz + .012, "wood", hout, 0)
        q.box(-b / 2, b / 2, -.09, .03, h - .54, h - .46, "wood", hout, 0)
        q.quad((0, -.03, h - .31), RIGHT, UP, b - .14, .3, "glow", (0, 0, 1, 1), rgb("#ffe6b0", .6))
        q.quad((0, -.085, h / 2), (-1, 0, 0), UP, b, h - .2, "glowpaint", (0, 0, 1, 1), rgb("#fff4dc", .3))
    vak = lambda open_: (lambda q, b, h, r: paneel(q, b, h, r, open_))
    dicht_, open__ = vak(False), vak(True)
    b4 = 2 * X / 4
    g.wand((-X, y1), (X, y1), z, H, [(dicht_, b4), (open__, 2 * b4), (dicht_, b4)])
    g.wand((X, y1), (X, y0), z, H, [dicht_] * 3)
    g.wand((X, y0), (-X, y0), z, H, [dicht_] * 4)
    g.wand((-X, y0), (-X, y1), z, H, [dicht_] * 3)
    # inside: mats, a low table with tea, cushions, a picture of a mountain, a bonsai
    for i in range(4):
        for j in range(3):
            x0_, y0_ = -X + .1 + i * (2 * X - .2) / 4, y0 + .1 + j * (y1 - y0 - .2) / 3
            p.box(x0_ + .01, x0_ + (2 * X - .2) / 4 - .01, y0_ + .01, y0_ + (y1 - y0 - .2) / 3 - .01, z, z + .03, "fabric", ("#d8d09a", "#cfc68c")[(i + j) % 2], .006)
            p.box(x0_ + .01, x0_ + .06, y0_ + .01, y0_ + (y1 - y0 - .2) / 3 - .01, z + .03, z + .033, "fabric", "#4f6f4a", 0)
    tz = z + .03
    p.box(-.8, .8, -8.2, -7.2, tz + .30, tz + .36, "gloss", "#7a2f22", .02)
    for s in (-1, 1):
        for y in (-8.1, -7.3):
            p.box(s * .7 - .05, s * .7 + .05, y - .05, y + .05, tz, tz + .3, "gloss", "#7a2f22", .01)
    for x, y, c in ((-1.3, -7.7, rood), (1.3, -7.7, "#22506f"), (0, -6.6, "#ffc52e"), (0, -8.8, "#4f8f5a")):
        zitkussen(p, x, y, tz, c, .36)
    p.lathe([(.08, 0), (.17, .07), (.16, .18), (.06, .23), (0, .24)], "gloss", "#4f7f8a", 14, (0, -7.7, tz + .36))
    p.pipe(curve([(-.13, -7.7, tz + .56), (0, -7.7, tz + .80), (.13, -7.7, tz + .56)], 8), .014, "bark", "#8a6442", 5)
    p.cyl((.13, -7.7, tz + .46), (.27, -7.7, tz + .56), .025, "gloss", "#4f7f8a", 6)
    for x, y in ((-.45, -7.6), (.5, -7.9), (.35, -7.4)):
        p.lathe([(.04, 0), (.065, .08), (.05, .08), (0, .06)], "gloss", "#fff6e6", 9, (x, y, tz + .36))
    q = Part()
    q.box(-1.0, 1.0, 0, .03, 0, 1.2, "paint", "#fff6e2", 0)
    q.quad((0, .035, .6), RIGHT, UP, 1.86, 1.06, "glowpaint", (0, 0, 1, 1), rgb("#bfe0ea", .1))
    upright(q, np.array([(-.85, .1), (.85, .1), (.22, .78), (.08, .74), (-.06, .80), (-.2, .74)]), (), .040, .003, "paint", "#5f8fae")
    upright(q, np.array([(-.24, .70), (-.2, .74), (-.06, .80), (.08, .74), (.22, .78), (.31, .68), (.14, .62), (.02, .68), (-.12, .60)][::-1]), (), .044, .003, "paint", "#ffffff")
    upright(q, np.array([(.5 + .14 * math.cos(t), .92 + .14 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]]), (), .044, .003, "paint", rood)
    p.put(q, [(0, y0 + .10, z + .75)])
    p.box(-2.9, -2.0, y0 + .3, y0 + .8, tz, tz + .4, "wood", "#7a4a2c", .02)
    p.box(-2.75, -2.15, y0 + .38, y0 + .72, tz + .4, tz + .5, "gloss", "#22506f", .02)
    p.pipe(curve([(-2.5, y0 + .55, tz + .48), (-2.35, y0 + .55, tz + .7), (-2.6, y0 + .55, tz + .86), (-2.3, y0 + .55, tz + 1.05)], 10), .035, "bark", "#6f4a2c", 7)
    for x, zz in ((-2.62, .92), (-2.25, 1.1), (-2.42, .72)):
        groen(p, (x - .2, y0 + .38, tz + zz - .05), (x + .2, y0 + .72, tz + zz + .12), 30, rng, .10, LOOF[0])
    zwaaikat(p, 2.5, y0 + .55, tz, .0)
    p.quad((0, (y0 + y1) / 2, z + H - .02), RIGHT, (0, 1, 0), 2 * X, y1 - y0, "wood", (0, 0, 2 * X, y1 - y0), "#c8935a")
    lampion(p, 0, -7.7, z + 1.75, "#ffd98a", .34, .5)
    # posts of the veranda, the roof in two layers
    for x in (-X - .85, -1.95, 1.95, X + .85):
        p.box(x - .08, x + .08, vy - .35, vy - .19, z, z + H, "wood", rood, .015)
    p.box(-X - 1.1, X + 1.1, vy - .36, vy - .18, z + H - .2, z + H, "wood", rood, .015)
    zt = krulldak(p, -X - .3, X + .3, y0 - .1, vy - .3, z + H - .05, 1.5, 1.05, "#41606a", krul=.5)
    p.box(-1.9, 1.9, -8.9, -6.3, zt - .9, zt + .75, "stuc", "#fff6e6", 0)
    for s in np.linspace(-1.9, 1.9, 7):
        for y in (-6.29, -8.91):
            p.box(s - .05, s + .05, y - .03, y + .03, zt - .4, zt + .75, "wood", rood, 0)
    p.box(-1.75, 1.75, -6.31, -6.27, zt - .02, zt + .45, "glow", rgb("#ffe6b0", .5), 0)
    krulldak(p, -1.9, 1.9, -8.9, -6.3, zt + .7, 1.2, .85, "#41606a", krul=.42)
    for x in (-X - .95, X + .95):
        lampion(p, x * 1.13, vy + .42, z + H - .62, "#ff5a3a", .22, .34)
    for x in (-1.95, 1.95):
        lampion(p, x, vy - .02, z + H - .62, "#ff5a3a", .20, .3)
    # the pond: stones, water, carp, lilies; a red bridge goes over it to the door
    px0, px1, py0, py1 = -w / 2 + .5, w / 2 - .5, vy + .25, -.5
    a = np.linspace(0, 2 * PI, 41)[:-1]
    o = np.array([((px1 - px0) / 2 * np.sign(math.cos(t)) * abs(math.cos(t)) ** .6 * (1 + .04 * math.sin(3 * t)), (py0 + py1) / 2 + (py1 - py0) / 2 * np.sign(math.sin(t)) * abs(math.sin(t)) ** .7 * (1 + .05 * math.sin(5 * t))) for t in a])
    p.plate(o, (), .045, .0, "glow", rgb("#3f9fae", .74))
    p.plate(dij(o[::-1], .5), (), .02, .3, "stuc", "#8a9a5a") if False else None
    for k in range(40):
        q = o[k] * 1.0
        r = rng.uniform(.16, .30)
        ell(p, (q[0], q[1], .05), (r * 1.15, r, r * .6), tone("#a8a49a", rng.uniform(.82, 1.12)), "stone", 9, 6, R=rotz(rng.uniform(0, 3)))
    for x, y, t, c in ((-3.2, -1.7, .6, "#ff6a2e"), (-2.4, -2.6, 2.4, "#e8362f"), (-3.6, -2.7, -1.2, "#ffb52e"), (2.6, -1.8, -.5, "#ff6a2e"), (3.4, -2.5, 1.9, "#2b2b34"), (3.7, -1.5, 3.0, "#e8362f")):
        karper(p, x, y, .055, t, c, 1.25)
    for x, y, r in ((-4.0, -1.9, .24), (-2.8, -1.25, .19), (2.0, -2.8, .22), (4.2, -2.0, .2), (3.0, -1.1, .17)):
        t = np.linspace(.25, 2 * PI - .05, 15)
        p.plate(np.array([(x, y)] + [(x + r * math.cos(v), y + r * math.sin(v)) for v in t]), (), .066, .0, "gloss", "#5f9f4a")
    for x, y in ((-3.9, -1.8), (2.1, -2.7)):
        for k in range(8):
            v = k * PI / 4
            ell(p, (x + .06 * math.cos(v), y + .06 * math.sin(v), .12), (.06, .03, .05), "#ff9fc8", "gloss", 7, 4, R=rotz(v))
        p.ball((x, y, .14), .035, "gloss", "#ffd23f", 7, 4)
    n, L0, L1 = 15, .15, vy - .05
    bz = lambda u: .06 + (z - .06) * u + .62 * math.sin(PI * u)
    Q = [(L0 + (L1 - L0) * k / n, bz(k / n)) for k in range(n + 1)]
    for k in range(n):
        (ya, za), (yb, zb) = Q[k], Q[k + 1]
        p.box(-.85, .85, yb, ya - .015, min(za, zb) - .06, (za + zb) / 2, "wood", tone("#c8935a", .95 + .1 * (k % 2)), .012)
        g.doos(-.85, .85, yb, ya, (za + zb) / 2, 0, True)
    for s in (-1, 1):
        p.sweep([(s * .88, y, zz - .10) for y, zz in Q], rect(-.05, .05, -.11, .11), "gloss", rood, up=(0, 0, 1))
        p.pipe([(s * .88, y, zz + .78) for y, zz in Q], .05, "gloss", rood, 8)
        p.pipe([(s * .88, y, zz + .42) for y, zz in Q], .028, "gloss", rood, 6)
        for k in range(0, n + 1, 3):
            y, zz = Q[k]
            p.box(s * .88 - .055, s * .88 + .055, y - .055, y + .055, zz - .1, zz + .92, "gloss", rood, .012)
            p.lathe([(.06, 0), (.085, .05), (.05, .12), (0, .16)], "gloss", GOLD, 9, (s * .88, y, zz + .92))
        for k in range(0, n, 3):
            y0b, z0b = Q[k]
            y1b, z1b = Q[min(k + 3, n)]
            g.doos(*sorted((s * .82, s * .94)), y1b, y0b, min(z0b, z1b) + .85, min(z0b, z1b))
    # the cherry tree, a stone lantern, bamboo, a deer scarer
    kers(p, 4.55, -3.55, 0, 3.6, rng) if False else kers(p, -4.75, -3.45, 0, 3.4, rng)
    for x, y in ((4.7, -.5), (-4.7, -.45)):
        stenen_lamp(p, x, y)
        g.lamp(x, y + .1, 1.1, 60., "#ffc070")
    for k in range(9):
        x, y = 4.6 + rng.uniform(-.4, .5), -4.1 + rng.uniform(-.35, .3)
        h_ = rng.uniform(2.6, 3.9)
        p.cyl((x, y, -.1), (x + rng.uniform(-.15, .15), y, h_), .045, "gloss", ("#7fae4a", "#94bf5a")[k % 2], 7)
        groen(p, (x - .4, y - .35, h_ * .55), (x + .4, y + .35, h_ + .2), 34, rng, .20, ("#6f9f3f", "#8abf4f", "#a5cf6a"))
    # what holds him
    q = Part()
    hw = 2 * b4 - .2
    for a, b, c, e in ((-X, -b4, y1 - .1, y1 + .05), (b4, X, y1 - .1, y1 + .05), (-X - .05, -X + .1, y0, y1), (X - .1, X + .05, y0, y1), (-X, X, y0 - .05, y0 + .1)):
        g.doos(a, b, c, e, z + H, z)
    g.doos(-X - 1.3, X + 1.3, y0 - 1.1, vy + .7, z + H + .5, z + H - .1)
    g.doos(-X - .3, X + .3, y0 + .4, vy - .8, z + H + 1.4, z + H)
    g.doos(-1.9, 1.9, -8.9, -6.3, zt + 1.6, z + H)
    g.binnen += [(-.8, .8, -8.2, -7.2, z, tz + .36, True), (px0, -.95, py0, py1, -.6, .03, True), (.95, px1, py0, py1, -.6, .03, True)]
    g.doos(-4.95, -4.55, -3.65, -3.25, 3.)
    g.zalen.append((0., y1 - .06, tz, 0., 2 * X - .5, y1 - y0 - .3, H - .1, 2 * b4 - .2, 1))
    g.lamp(0, -7.7, z + 1.6, 260., "#ffcf8a")
    g.lamp(0, vy + .3, z + 2.0, 130., "#ff9a6a")
    g.grond = [rechthoek(-X - 1., X + 1., vy, y0 - .7)] if False else []
    g.voet = None
    p.box(-w / 2, w / 2, y0 - .9, .1, -DIEP, .012, "stuc", "#a29e8c", .02)
    g.doos(-5.0, 5.0, -3.75, -3.45, 0., 0., True)
    g.deuren = [(0., .1, 1.8, 0.)]
    return g.klaar()


def kers(p, x, y, z, h, rng):
    """A cherry tree in flower."""
    p.pipe(curve([(x, y, z - .1), (x + .25, y - .05, z + h * .25), (x - .1, y + .05, z + h * .5)], 9), .17, "bark", "#5f4636", 9)
    top = np.array([x - .1, y + .05, z + h * .5])
    for k in range(6):
        a = k * 1.05 + .3
        l = rng.uniform(1.0, 1.6)
        e = top + [l * math.cos(a), l * .8 * math.sin(a), h * rng.uniform(.28, .46)]
        p.pipe(curve([tuple(top - [0, 0, .1]), tuple((top + e) / 2 + [0, 0, .25]), tuple(e)], 7), .07, "bark", "#5f4636", 7)
        for c in (e, (top + e) / 2 + [0, 0, .4]):
            r = rng.uniform(.62, .85)
            groen(p, tuple(c - [r, r * .85, r * .5]), tuple(c + [r, r * .85, r * .55]), 150, rng, .20, ("#ffc4da", "#ffaecb", "#ffe0ec"))
    for k in range(40):                                    # petals on the ground and the water
        a, r = rng.uniform(0, 6.28), rng.uniform(.3, 2.2)
        p.plate(cirkel(x + r * math.cos(a), y + r * math.sin(a), .035, 5), (), z + .058 + .02 * (k % 2), 0., "fabric", "#ffc4da")


def stenen_lamp(p, x, y, s=1.):
    c = "#a8a49a"
    p.lathe([(.30, 0), (.30, .12), (.14, .20), (.12, .62), (.28, .70), (.28, .78), (.17, .80)], "stone", c, 8, (x, y, 0), 25)
    p.lathe([(.165, 0), (.165, .28)], "glow", rgb("#ffd07a", .3), 8, (x, y, .80))
    for k in range(4):
        a = k * PI / 2 + PI / 4
        p.box(x + .17 * math.cos(a) - .035, x + .17 * math.cos(a) + .035, y + .17 * math.sin(a) - .035, y + .17 * math.sin(a) + .035, .79, 1.08, "stone", c, .008)
    p.lathe([(.40, 0), (.38, .06), (.16, .20), (.05, .24), (.08, .30), (.05, .38), (0, .40)], "stone", c, 8, (x, y, 1.08), 25)


def zwaaikat(p, x, y, z, yaw=0., s=1.):
    """The cat that beckons."""
    q = Part()
    w = "#fffaf0"
    ell(q, (0, 0, .30), (.26, .22, .30), w, "gloss", 18, 11)
    ell(q, (0, .02, .72), (.24, .20, .20), w, "gloss", 18, 11)
    for e in (-1, 1):
        q.put(cone_(.085, .16, w), [(e * .15, 0, .86)])
        q.put(cone_(.05, .10, "#ff9aa8"), [(e * .15, .045, .87)])
        q.pipe(curve([(e * .13, .185, .74), (e * .09, .20, .765), (e * .05, .195, .74)], 5), .010, "gloss", "#2b2b34", 4)
        ell(q, (e * .12, .12, .05), (.10, .14, .06), w, "gloss", 10, 6)
    ell(q, (0, .205, .69), (.022, .015, .016), "#ff7a8a", "gloss", 7, 4)
    q.pipe(curve([(.22, .06, .42), (.34, .12, .60), (.33, .14, .86)], 8), .075, "gloss", w, 9)
    q.ball((.33, .15, .90), .09, "gloss", w, 10, 7)
    q.pipe(curve([(-.20, .10, .42), (-.16, .22, .32), (-.02, .25, .30)], 7), .065, "gloss", w, 8)
    q.cyl((0, .24, .30), (0, .27, .30), .13, "gloss", GOLD, 18)
    q.lathe([(.19, 0), (.215, .03), (.19, .06)], "gloss", "#e8362f", 18, (0, .01, .53), 80)
    q.ball((0, .215, .55), .04, "gloss", GOLD, 9, 6)
    p.put(q, [(x, y, z)], yaw, s)


def cone_(r, h, col):
    return Part().lathe([(r, 0), (r * .6, h * .6), (0, h)], "gloss", col, 9, hard=70)


# ------------------------------------------------------------------ 10: a station on the ice
def pool1():
    """Three red and blue capsules on legs, windows like eyes, a dome full of green, and a tube to slide out of."""
    w, d = 15.0, 10.0
    g = Gebouw("Pool1", w, d, 916)
    g.voet = None
    p, rng = g.p, g.rng
    zf, h2 = 2.3, 1.55                                     # floor of the capsules, half their height
    cz = zf + h2
    def capsule(x0, x1, y, col, ramen_l=(), voor=()):
        """A long eight-sided body with round ends along x."""
        A = np.linspace(0, 2 * PI, 25)
        sup = lambda t: (np.sign(math.cos(t)) * abs(math.cos(t)) ** .72 * 1.75, np.sign(math.sin(t)) * abs(math.sin(t)) ** .72 * h2)
        xs = [x0, x0 + .05, x0 + .22, x0 + .55, x0 + 1.0, x1 - 1.0, x1 - .55, x1 - .22, x1 - .05, x1]
        fs = [.60, .70, .84, .95, 1., 1., .95, .84, .70, .60]
        P = np.array([[(x, y + f * sup(t)[0], cz + f * sup(t)[1]) for t in A] for x, f in zip(xs, fs)])
        p.sheet(P, "gloss", col, None, flip=True)
        for s, i in ((-1, 0), (1, -1)):
            R_ = [tuple(q) for q in P[i][:-1]]
            c = np.array([xs[i], y, cz])
            p.sheet(np.array([P[i], np.broadcast_to(c, P[i].shape)]), "gloss", tone(col, .9), None, flip=s > 0, smooth=False)
        for x in np.linspace(x0 + 1.0, x1 - 1.0, max(2, int((x1 - x0) / 1.6))):
            p.sweep([(x - .05, y, cz), (x + .05, y, cz)], np.array([(sup(t)[0] * 1.02, sup(t)[1] * 1.02) for t in A[:-1]]), "gloss", "#f4f7fa", up=(0, 0, 1))
        for z_ in (-.18, .10):                             # a white stripe
            p.box(x0 + .9, x1 - .9, y + 1.735, y + 1.765, cz - h2 * .62 + z_ * .0, cz - h2 * .52, "gloss", "#f4f7fa", 0)
        for x, r in ramen_l:
            for ring_ in ((r + .12, .10, "#f4f7fa"), ):
                p.pipe([(x + (r + .05) * math.cos(t), y + 1.76, cz + .22 + (r + .05) * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .085, "gloss", "#f4f7fa", 7, loop=True)
            q = Part()
            upright(q, np.array([(r * math.cos(t), r * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]), (), 0, .02, "darkglass", "#3f5f70")
            p.quad((x, y + 1.775, cz + .22), RIGHT, UP, r * 1.38, r * 1.38, "kamer", (0, 0, 1, 1), (1., 1., 1., rng.uniform(0, 1)))
            p.put(q, [(x, y + 1.765, cz + .22)])
        for x in np.linspace(x0 + 1.0, x1 - 1.0, max(2, int((x1 - x0) / 2.6) + 1)):      # legs with broad feet
            for s in (-1, 1):
                a, b = (x, y + s * 1.0, cz - h2 * .8), (x + .0, y + s * 1.75, -.0)
                p.cyl(a, b, .13, "gloss", "#ffc52e", 10)
                p.cyl((b[0], b[1], -2.6), b, .16, "steel", "#9aa2a8", 10)
                p.lathe([(.48, 0), (.48, .07), (.18, .20), (0, .20)], "gloss", "#ffc52e", 14, (b[0], b[1], -.02))
                g.doos(x - .15, x + .15, y + s * 1.35 - .3, y + s * 1.35 + .3, zf)
        g.doos(x0 + .3, x1 - .3, y - 1.6, y + 1.6, cz + h2 * .93, zf)
    capsule(-7.3, -1.3, -5.6, "#d8302a", ((-5.6, .62), (-3.6, .62)))
    capsule(1.3, 7.3, -5.6, "#1f64b0", ((3.4, .62), (5.6, .62)))
    # the middle: a white drum with the door, over it the dome with a garden
    R = 2.05
    p.lathe([(1.5, zf - .35), (R, zf), (R, zf + 2.9), (R - .1, zf + 3.05), (R - .25, zf + 3.05)], "gloss", "#f4f7fa", 32, (0, -5.4, 0))
    p.lathe([(R + .04, 0), (R + .06, .05), (R + .04, .10)], "gloss", "#ffc52e", 32, (0, -5.4, zf + 2.55))
    zg = zf + 3.05
    p.lathe([(R - .2, 0), (0, 0)], "stuc", "#6f5138", 26, (0, -5.4, zg - .05))
    p.lathe([((R - .15) * math.cos(t), (R - .15) * math.sin(t)) for t in np.linspace(0, PI / 2, 9)], "darkglass", rgb("#cfeef4", .0), 28, (0, -5.4, zg), 80) if False else None
    for k in range(10):
        a = k * PI / 5
        p.pipe([(((R - .12) * math.cos(t)) * math.cos(a), -5.4 + ((R - .12) * math.cos(t)) * math.sin(a), zg + (R - .12) * math.sin(t)) for t in np.linspace(0, PI / 2, 9)], .035, "gloss", "#f4f7fa", 6)
    for t in (.45, .95):
        p.pipe([((R - .12) * math.cos(t) * math.cos(a), -5.4 + (R - .12) * math.cos(t) * math.sin(a), zg + (R - .12) * math.sin(t)) for a in np.linspace(0, 2 * PI, 31)[:-1]], .03, "gloss", "#f4f7fa", 6, loop=True)
    palm_(p, .2, -5.6, zg, 1.35, rng)
    for k in range(9):
        a = k * .7
        x, y = 1.3 * math.cos(a), -5.4 + 1.3 * math.sin(a)
        groen(p, (x - .35, y - .35, zg), (x + .35, y + .35, zg + rng.uniform(.4, .8)), 34, rng, .18, LOOF[k % 3])
        if k % 2:
            p.ball((x, y, zg + .5), .09, "gloss", ("#e8362f", "#ffc52e", "#ff8a2e")[k % 3], 8, 6)
    g.doos(-R, R, -5.4 - R * .9, -5.4 + R * .75, zg + .3, zf)
    # its door, the landing and the stairs
    q = Part()
    slab(q, 1.7, 2.75, "gloss", "#ffc52e", [gat(-.6, .6, .05, 2.1)], dik=.3)
    voordeur(q, 0, 1.2, .05, 2.1, "#d8302a", -.16, licht=False, dubbel=False, trim="#f4f7fa", diep=1.4)
    p.put(q, [(0, -3.18, zf)])
    p.box(-.85, .85, -3.6, -3.2, zf, zf + 2.75, "gloss", "#f4f7fa", .03) if False else None
    for s in (-1, 1):
        p.box(s * .85 - .05, s * .85 + .05, -3.9, -3.18, zf, zf + 2.75, "gloss", "#ffc52e", .02)
    p.box(-.9, .9, -3.9, -3.12, zf + 2.72, zf + 2.84, "gloss", "#ffc52e", .02)
    g.doos(-.9, -.6, -3.7, -3.18, zf + 2.8, zf), g.doos(.6, .9, -3.7, -3.18, zf + 2.8, zf)
    def rooster(x0, x1, y0, y1, z):
        p.box(x0, x1, y0, y1, z - .10, z, "steel", "#9aa2a8", .01)
        for x in np.arange(x0 + .1, x1, .12):
            p.box(x - .012, x + .012, y0 + .03, y1 - .03, z, z + .012, "steel", "#c4ccd2", 0)
    rooster(-1.9, 1.9, -3.2, -1.9, zf)
    g.doos(-1.9, 1.9, -3.25, -1.9, zf, zf - .3, True)
    n = 7
    for k in range(n):
        y = -1.9 + .30 * k
        z = zf - (zf / (n + .0)) * (k + 1) + zf / n * 0
        rooster(-.8, .8, y, y + .32, max(.02, z))
        g.doos(-.8, .8, y, y + .32, max(.02, z), max(.02, z) - .25 if z > .7 else 0, True)
    for s in (-1, 1):
        p.pipe([(s * .84, -1.9, zf + .95), (s * .84, .1, 1.0), (s * .84, .1, 0)], .035, "gloss", "#ffc52e", 8)
        p.sweep([(s * .84, -1.9, zf - .08), (s * .84, .15, .0)], rect(-.03, .03, -.10, .10), "gloss", "#ffc52e", up=(0, 0, 1))
        p.pipe([(s * .84, -1.92, zf + .95), (s * 1.86, -1.92, zf + .95), (s * 1.86, -3.1, zf + .95)], .03, "gloss", "#ffc52e", 7)
        for x, y in ((s * .84, -1.92), (s * 1.86, -1.92), (s * 1.86, -3.1)):
            p.cyl((x, y, zf), (x, y, zf + .95), .025, "gloss", "#ffc52e", 6)
        g.doos(*sorted((s * .86, s * 1.9)), -1.98, -1.88, zf + .95, zf) if s < 0 else None
        for y in (-2.1, ):
            p.cyl((s * 1.7, y, -2.), (s * 1.7, y, zf - .1), .08, "steel", "#9aa2a8", 8)
    g.doos(-1.95, -1.85, -3.2, -1.9, zf + .95, zf)
    # the tube: from the landing on the right down into the snow
    q_ = [(1.75, -2.55, zf + .45), (2.5, -2.45, zf + .22), (3.6, -2.0, 1.75), (4.7, -1.55, .95), (5.7, -1.3, .42), (6.6, -1.2, .22), (7.2, -1.15, .20)]
    l = buig(q_, 60)
    goot(p, l, .58, "#ffc52e", "#d8302a", grond=lambda x, y: 0.)
    glij(g, l, 20)
    for k in range(6, 40, 5):                              # hoops that make a tunnel of it
        c, t = l[k], unit(l[k + 1] - l[k - 1])
        s = unit(np.cross(t, [0, 0, 1.]))
        u = np.cross(s, t)
        p.pipe([tuple(c + u * .58 + s * .64 * math.cos(a) + u * .72 * math.sin(a)) for a in np.linspace(0, PI, 13)], .05, "gloss", ("#d8302a", "#f4f7fa")[k % 2], 7)
    # a dish that listens, a mast with flags, solar panels, a sledge with fuel; penguins that visit
    q = Part()
    q.lathe([(.0, .0), (.5, .10), (.95, .38), (1.0, .40), (.9, .38), (0, .06)], "gloss", "#f4f7fa", 26, hard=60)
    for a in range(3):
        q.cyl((.8 * math.cos(a * 2.1), .8 * math.sin(a * 2.1), .32), (0, 0, .95), .018, "steel", "#9aa2a8", 5)
    q.ball((0, 0, .97), .08, "gloss", "#d8302a", 9, 6)
    zt = cz + h2
    p.put(q, [(-5.4, -5.6, zt + .75)], R=rotz(.5) @ rotx(-.75))
    p.cyl((-5.4, -5.6, zt - .1), (-5.4, -5.6, zt + .85), .12, "steel", "#9aa2a8", 9)
    p.cyl((6.3, -6.2, zt - .1), (6.3, -6.2, zt + 3.4), .05, "steel", "#cfd6da", 7)
    for k, c in enumerate(("#d8302a", "#ffffff", "#1f64b0", "#ffc52e")):
        p.box(6.32, 6.32 + .62 - .06 * k, -6.215, -6.185, zt + 2.95 - k * .36, zt + 3.25 - k * .36, "fabric", c, 0)
    p.ball((6.3, -6.2, zt + 3.45), .08, "glow", rgb("#ff4a3a"), 8, 6)
    for x in (3.0, 4.3):
        q = Part()
        q.box(-.55, .55, -.40, .40, 0, .04, "gloss", "#1f3f70", .01)
        for i in range(1, 4):
            q.box(-.55 + i * .275 - .008, -.55 + i * .275 + .008, -.4, .4, .04, .045, "steel", "#cfd6da", 0)
        p.put(q, [(x, -5.4, zt + .28)], R=rotx(-.5))
    for x, y, yaw, s in ((-2.6, -1.0, -.4, 1.1), (-3.3, -.7, .1, 1.0), (-3.0, -1.7, -.2, .8), (-6.0, -2.3, .9, 1.1)):
        p.put(pinguin(), [(x, y, 0.)], yaw, s)
    for x, y, r in ((-6.8, -1.2, .8), (6.9, -2.7, .9), (-1.7, -.5, .5), (3.2, -.35, .6)):
        p.lathe([(r, -.3), (r * .9, .1), (r * .55, .30), (0, .38)], "stuc", SNEEUW, 16, (x, y, 0), 80, squash=.8)
    for k, c in enumerate(("#ffc52e", "#d8302a", "#1f64b0")):
        p.lathe([(0, 0), (.28, 0), (.29, .3), (.28, .8), (0, .8)], "gloss", c, 14, (-5.6 + .66 * k, -3.0, .0))
    g.doos(-5.9, -3.95, -3.3, -2.7, .8)
    looplicht(p, punten([(-7.0, -3.82, cz + 1.15), (-1.6, -3.82, cz + 1.15)], .5), .05, ("#ffcf7a", "#ff6f6f", "#8fe0a0", "#8fc8ff"), 6)
    looplicht(p, punten([(1.6, -3.82, cz + 1.15), (7.0, -3.82, cz + 1.15)], .5), .05, ("#ffcf7a", "#ff6f6f", "#8fe0a0", "#8fc8ff"), 6)
    g.lamp(0, -2.4, zf + 2.4, 200., "#ffe0b0")
    g.lamp(0, -5.4, zg + 1.1, 200., "#e0ffd0")
    g.lamp(5.5, -1.2, 2.2, 110., "#ffe0b0")
    g.grond = []
    g.deuren = [(0., .2, 1.6, 0.), (6.6, -.6, 1.2, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 11: a round door in a hill
def heuvel1():
    """A green hill with a round door, round windows and a chimney. He can walk over it, and into it, where a fire burns and cake stands ready."""
    w, d = 12.4, 9.6
    g = Gebouw("Heuvel1", w, d, 917)
    g.voet = None
    p, rng = g.p, g.rng
    wit, gr, geel = "#f3e6cb", "#2f7f4a", "#e8b93a"
    Ht, yf = 3.7, -.75                                     # the top; the wall of the front
    cy = -5.2
    def hoogte(x, y):
        u = math.hypot(x / (w / 2 + .1), (y - cy) / (5.1 if y < cy else 9.0))
        return Ht * max(0., 1 - u ** 2.6) ** .8 + .05 * math.sin(x * 1.7) * math.cos(y * 1.3) - (.0 if u < 1 else (u - 1) * 6)
    # the front: a low wall of plaster in the shape of the hill
    X = np.linspace(-w / 2 + .75, w / 2 - .75, 45)
    voor = np.array([(x, max(.05, hoogte(x, yf) - .06)) for x in X])
    R, zd = 1.02, 1.12                                      # the round door
    cirk = lambda x, z, r, n=30: np.array([(x + r * math.cos(t), z + r * math.sin(t)) for t in np.linspace(0, 2 * PI, n + 1)[:-1]])
    rw = [(-3.0, 1.35, .52), (3.0, 1.35, .52), (-4.35, .82, .27), (4.35, .82, .27)]
    q = Part()
    o = np.vstack([[(X[0], -.4), (X[-1], -.4)], voor[::-1]])
    upright(q, o, [cirk(0, zd, R)] + [cirk(*r) for r in rw], yf, .5, "stuc", wit)
    p.put(bak(q))
    p.pipe([(x, yf + .05, z + .02) for x, z in voor], .16, "stone", "#a8a29a", 8)
    for k in range(60):                                    # stones along the edge, grass that hangs over it
        x = X[0] + (X[-1] - X[0]) * (k + .5) / 60
        z = hoogte(x, yf)
        ell(p, (x, yf + .08, z - .05), (.12, .13, .10), tone("#a8a29a", rng.uniform(.82, 1.15)), "stone", 8, 5, R=rotz(rng.uniform(0, 3)))
        groen(p, (x - .12, yf + .0, z - .12), (x + .12, yf + .26, z + .22), 6, rng, .16, GRAS)
    # the ring of the door, bricks round it, the door itself open against the wall
    for k in range(30):
        a = 2 * PI * k / 30
        if math.sin(a) > -.85:
            q = Part()
            q.box(-.105, .105, 0, .20, 0, .24, "baksteen", BRICKS["oranje"] if k % 2 else BRICKS["rood"], .02)
            p.put(bak(q), [(R * 1.02 * math.cos(a), yf - .05, zd + R * 1.02 * math.sin(a))], R=np.array([[math.cos(a - PI / 2), 0, -math.sin(a - PI / 2)], [0, 1, 0], [math.sin(a - PI / 2), 0, math.cos(a - PI / 2)]]))
    q = Part()
    upright(q, cirk(0, 0, R - .03), (), .05, .10, "wood", gr)
    for k in range(7):
        x = -R + .28 + k * (2 * R - .56) / 6
        h_ = math.sqrt(max(0, (R - .06) ** 2 - x * x))
        q.box(x - .012, x + .012, .05, .056, -h_, h_, "wood", tone(gr, .6), 0)
    for s in (-1, 1):
        q.pipe([((R - .06) * math.cos(t), .07 * s if s > 0 else -.06, (R - .06) * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]], .04, "gloss", tone(gr, .8), 6, loop=True)
        q.ball((0, .1 * s if s > 0 else -.12, 0), .085, "gloss", GOLD, 12, 8)
    p.put(q, [(-R - .10, yf + .12 + .35, zd)], PI * .80 - PI) if False else p.put(q, [(-R * 1.0 - .28, yf + .62, zd)], .62)
    # round windows
    for x, z, r in rw:
        p.quad((x, yf - .16, z), RIGHT, UP, 2.1 * r, 2.1 * r, "kamer", (0, 0, 1, 1), (1., 1., 1., rng.uniform(0, 1)))
        p.pipe([(x + r * math.cos(t), yf + .03, z + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .06, "wood", geel, 7, loop=True)
        for a, b in (((x - r, z), (x + r, z)), ((x, z - r), (x, z + r))):
            p.cyl((a[0], yf - .02, a[1]), (b[0], yf - .02, b[1]), .025, "wood", geel, 6)
        if r > .4:
            q = Part()
            bloembak(q, -.55, .55, .06, .30, 0, .2, rng, "#8a5a34", COLS[0 if x < 0 else 3], 1.)
            p.put(q, [(x, yf, z - r - .32)])
    # the hill
    nx, ny = 64, 44
    xs, ys_ = np.linspace(-w / 2 - .5, w / 2 + .5, nx), np.linspace(yf + .02, -d - .9, ny)
    P = np.array([[(x, y, max(hoogte(x, y), -DIEP)) for y in ys_] for x in xs])
    zode(p, P)
    zaai = np.random.default_rng(9171)                     # its own dice: the rest of the house stays as it was
    sprieten(p, [(x, y, hoogte(x, y)) for x, y in zip(zaai.uniform(-w / 2, w / 2, 1500), zaai.uniform(-d + .3, yf - .1, 1500)) if hoogte(x, y) > .1], zaai)
    for k in range(150):
        x, y = rng.uniform(-w / 2, w / 2), rng.uniform(-d + .3, yf - .1)
        z = hoogte(x, y)
        if z < .1:
            continue
        if k % 5 == 0:
            bloesem(p, (x - .12, y - .12, z + .06), (x + .12, y + .12, z + .24), 3, rng, COLS[k % 4], 1.25)
    schoorsteen(p, 2.6, -5.6, 2.4, 4.9, "baksteen", BRICKS["rood"], .75, .62, 2)
    # inside: round, white, warm; a floor of planks, a rug, a fire, a table with cake
    y1, yb, bx, hz = yf - .5, -6.6, 2.5, 2.45
    S = np.linspace(0, PI, 17)
    gew = lambda y: [(bx * np.sign(math.cos(t)) * abs(math.cos(t)) ** .55, y, .10 + hz * math.sin(t) ** .62) for t in S]
    p.sheet(np.array([gew(y1 + .1), gew(yb)]), "glowpaint", rgb("#f8e6c0", .28), None, flip=True)
    p.sheet(np.array([[(v[0], y1 + .08, v[2]) for v in gew(0)], [(R * 1.0 * math.cos(t), y1 + .08, max(.1, zd + R * math.sin(t))) for t in S]]), "glowpaint", rgb("#f8e6c0", .22), None, two=True)
    p.sheet(np.array([gew(yb), [(0, yb, .1)] * 17]), "glowpaint", rgb("#f4d8a0", .3), None, two=True)
    for k in range(4):                                     # ribs of wood
        y = y1 - .4 - k * (y1 - yb - .8) / 3
        p.pipe([(a * .985, b, c * .985 + .0) for a, b, c in gew(y)], .07, "wood", "#8a5a34", 7)
    p.quad((0, (y1 + yb) / 2 + .3, .10), RIGHT, (0, -1, 0), 2 * bx, y1 - yb + .8, "wood", (0, 0, 5, 6), "#c8935a")
    p.sheet(np.array([[(R * math.cos(t), y, zd + R * math.sin(t)) for t in np.linspace(-PI, PI, 33)] for y in (yf + .0, y1 + .08)]), "wood", "#8a5a34", None, two=True)
    p.lathe([(1.25, .115), (0, .115)], "fabric", "#c8302f", 26, (0, -3.6, 0)), p.lathe([(.95, .12), (0, .12)], "fabric", "#ffc52e", 26, (0, -3.6, 0)), p.lathe([(.65, .125), (0, .125)], "fabric", "#2f7f8a", 26, (0, -3.6, 0))
    p.box(-.95, .95, yb + .02, yb + .5, .1, 1.35, "blok", "#b0a898", .04)
    p.box(-.55, .55, yb + .48, yb + .52, .22, .95, "paint", "#2b2320", 0)
    for k in range(6):
        x = -.35 + k * .14
        p.lathe([(0, 0), (.09, .10), (.05, .3), (0, .5 + .1 * (k % 2))], "glow", rgb(("#ff7a1e", "#ffb52e", "#ffe27a")[k % 3]), 7, (x, yb + .56, .24), 80)
    p.box(-1.1, 1.1, yb, yb + .62, 1.35, 1.45, "wood", "#7a4a2c", .02)
    for k, c in enumerate(("#2f7f8a", "#ffc52e", "#c8302f")):
        p.lathe([(.06, 0), (.10, .12), (.05, .2), (.07, .24), (0, .2)], "gloss", c, 10, (-.7 + k * .7, yb + .3, 1.45))
    tx, ty = 1.55, -4.7
    p.lathe([(.12, 0), (.08, .5), (.55, .56), (.58, .60), (0, .60)], "wood", "#a8703c", 20, (tx, ty, .1))
    for r, z0, z1, c in ((.27, .0, .13, "#fff0f4"), (.19, .13, .24, "#ff9fc0"), (.11, .24, .33, "#fff0f4")):
        p.lathe([(r, z0), (r, z1), (0, z1)], "gloss", c, 18, (tx, ty, .70))
    p.ball((tx, ty, 1.07), .045, "gloss", "#e8362f", 8, 6)
    for x, y, c in ((tx - .8, ty + .3, "#c8302f"), (tx - .3, ty - .85, "#2f7f8a"), (-1.6, -5.2, "#ffc52e")):
        zitkussen(p, x, y, .1, c, .32)
    p.box(-2.3, -1.2, -4.3, -2.7, .1, .5, "wood", "#8a5a34", .03)                     # a small bed with a patchwork
    for i in range(3):
        for j in range(4):
            p.box(-2.26 + i * .35, -1.92 + i * .35, -4.26 + j * .36, -3.91 + j * .36, .5, .60, "fabric", ("#c8302f", "#ffc52e", "#2f7f8a", "#fff0d0", "#8a5ad0")[(i * 2 + j) % 5], .02)
    p.box(-2.2, -1.3, -2.95, -2.72, .5, .72, "fabric", "#ffffff", .05)
    lampion(p, 0, -3.6, 2.0, "#ffcf7a", .2, .3)
    # the garden: stepping stones, a fence with a gate, pumpkins, a letter box
    for k in range(3):
        ell(p, (.12 * (-1) ** k, .15 - .30 * k, .02), (.34, .20, .035), "#b8b2a4", "stone", 12, 5)
    for s in (-1, 1):
        for k in range(12):
            x = s * (1.25 + k * .33)
            if abs(x) < w / 2 - .5:
                p.box(x - .055, x + .055, -.03, .02, .05, .72 + .05 * (k % 2), "wood", "#ffffff", .01)
        p.box(*sorted((s * 1.15, s * (w / 2 - .7))), -.055, -.025, .22, .29, "wood", "#ffffff", .005), p.box(*sorted((s * 1.15, s * (w / 2 - .7))), -.055, -.025, .52, .59, "wood", "#ffffff", .005)
        g.doos(*sorted((s * 1.15, s * (w / 2 - .7))), -.08, .04, .72)
        for k in range(7):
            x = s * rng.uniform(1.6, 5.0)
            groen(p, (x - .25, -.55, 0), (x + .25, -.18, .5), 26, rng, .15, LOOF[k % 3])
            bloesem(p, (x - .25, -.5, .25), (x + .25, -.15, .6), 6, rng, COLS[(k + s) % 4], 1.4)
    for x, y, r in ((2.0, -.35, .24), (2.45, -.40, .17), (-1.9, -.38, .2)):
        for k in range(8):
            a = k * PI / 4
            ell(p, (x + r * .45 * math.cos(a), y + r * .45 * math.sin(a), r * .72), (r * .60, r * .42, r * .74), "#ff8a2e", "gloss", 8, 7, R=rotz(a))
        p.cyl((x, y, r * 1.3), (x + .04, y, r * 1.75), .03, "bark", "#5f8f3a", 6)
    # boxes: the hill in layers with the room left hollow
    gang = 1.0
    # A ring every 27 cm, each an oval of seven blocks laid over one another, nowhere above the grass; his shoes get the height of the grass itself
    # (hamlet::Rug in IslandHamlets.cpp). Every ring keeps 29 cm from the second one below it: he steps over two at once, over three he does not,
    # and where three stood closer together than he is wide he was shut in.
    lagen, ringen = [], []
    z = .18
    while z < Ht - .08:
        h = (1 - (z / Ht) ** 1.25) ** (1 / 2.6)
        ring = []
        for n, t in enumerate((8, 20, 32, 44, 56, 68, 80)):
            fx, fy = h * math.cos(math.radians(t)), h * math.sin(math.radians(t))
            a, diep, voor_ = (w / 2 + .1) * fx, 5.1 * fy, 9.0 * fy
            if len(ringen) > 1:
                o = ringen[-2][n]
                a, diep, voor_ = min(a, o[0] - .29), min(diep, o[1] - .29), voor_ if cy + voor_ > yf - .05 else min(voor_, o[2] - .29)   # not at the front: there the hill ends in a wall
            ring.append((a, diep, voor_))
            if a < .15 or diep < .1:
                continue
            b0, b1 = cy - diep, min(yf, cy + voor_)       # up to the face of the front wall: in a slit of 5 cm he sank into it
            for u, v, s, t_ in ((-a, -bx, b0, b1), (bx, a, b0, b1), (-bx, bx, b0, yb)) if a > bx else ((-a, a, b0, yb),):
                if v - u > .1 and t_ - s > .1:
                    lagen.append((u, v, s, t_, 0, z))
            if z > hz + .15 and b1 - max(b0, yb) > .1:
                lagen.append((-min(a, bx), min(a, bx), max(b0, yb), b1, hz + .12, z))
        ringen.append(ring)
        z += .27
    for i, (u, v, s, t, laag, z) in enumerate(lagen):          # what lies wholly inside another is not needed
        if not any(j != i and c[0] <= u + 1e-6 and c[1] >= v - 1e-6 and c[2] <= s + 1e-6 and c[3] >= t - 1e-6 and c[4] <= laag and c[5] >= z - 1e-6 for j, c in enumerate(lagen)):
            g.doos(u, v, s, t, z, laag, True)
    # a path of flat stones that winds up the left flank to the top
    pad, u, t = [], 1.02, 2.72                              # t: the angle round the middle of the hill
    plek = lambda u, t: ((w / 2 + .1) * u * math.cos(t), cy + (5.1 if math.sin(t) < 0 else 9.0) * u * math.sin(t))
    omhoog = .315
    for k in range(12):
        z = omhoog * (k + 1)
        if z > Ht - .02:
            break
        un = min(1., max(0., 1 - (z / Ht) ** (1 / .8)) ** (1 / 2.6))
        a, c = np.array(plek(u, t)), None
        for dt in np.linspace(0, 1.2, 121):                # as far round as makes a step of .56 m
            c = np.array(plek(un, t + dt))
            if np.linalg.norm(c - a) >= .56:
                t += dt
                break
        u = un
        pad.append((float(c[0]), float(c[1]), z))
    for k, (x, y, z) in enumerate(pad):
        ell(p, (x, y, z - .03), (.44, .37, .10), tone("#b8b2a4", rng.uniform(.88, 1.1)), "stone", 14, 5, R=rotz(rng.uniform(0, 3)))
        ell(p, (x, y, z - .22), (.50, .46, .20), GRAS[k % 3], "fabric", 12, 5)
        g.doos(x - .46, x + .46, y - .46, y + .46, z, 0 if math.hypot(x, 0) > bx + .46 or y < yb - .46 else max(0, z - .4) if z > hz + .5 else 0, True)
        if k % 3 == 1:                                     # little lanterns beside it
            lampion(p, x - .62, y - .1, z + .16, "#ffcf7a", .10, 0.)
    g.doos(-bx, -gang, y1, yf, 2.4), g.doos(gang, bx, y1, yf, 2.4)
    for k0, k1, top in ((bx, 4.3, 1.6), (4.3, 4.6, 1.3), (4.6, 4.9, .95), (4.9, 5.2, .55), (5.2, w / 2 - .75, .25)):       # as high as the front wall there, never above the grass
        g.doos(-k1, -k0, yf - .5, yf, top, 0, True), g.doos(k0, k1, yf - .5, yf, top, 0, True)
    g.doos(-bx, bx, yb - .3, yf, hz + .45, hz + .12, True)
    g.binnen += [(-bx, bx, yb, yf + .02, -.6, .11, True), (-1.0, 1.0, yb, yb + .5, 0., 1.4, False), (tx - .5, tx + .5, ty - .5, ty + .5, 0., .7, False), (-2.3, -1.2, -4.3, -2.7, 0., .6, True)]
    g.zalen.append((0., yf - .05, .11, 0., 2 * bx - .2, yf - yb - .3, 2.3, 1.9, 1))
    g.lamp(0, -4.6, 1.5, 240., "#ffb060")
    g.lamp(0, .1, 2.0, 120., "#ffc88a")
    g.top = (0., cy, Ht, 0.)
    stoep(g, -1.5, 1.5, -.95, 1.1)
    g.deuren = [(0., 1.1, 2.6, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 12: the boat that became a house
def boot1():
    """An old ship upside down on low walls: its keel is the ridge, its planks the roof. Nets, floats, a gull, a lamp in the bow."""
    w, d = 8.2, 12.6
    g = Gebouw("Boot1", w, d, 918)
    p, rng = g.p, g.rng
    H, h, L = 1.55, 3.0, 12.0
    blauw, wit, rood = "#1f5f8a", "#fbf4e6", "#d8362e"
    X = 3.35
    y1 = -.6
    # the hull: ribs from the stern (at the street, cut off square) to the bow
    U = np.linspace(0, 1, 27)
    breed = lambda u: X * (1 + .06 * math.sin(PI * min(1, u * 1.6))) * (1 - max(0, (u - .45) / .55) ** 2.3) + .02
    kiel = lambda u: H + h + .15 * u + .55 * max(0, (u - .7) / .3) ** 2
    boord = lambda u: H - .15 + .85 * max(0, (u - .35) / .65) ** 2
    T = np.linspace(0, PI, 25)
    def spant(u, uit=0.):
        b, k, z0 = breed(u) + uit, kiel(u) + uit, boord(u)
        return [(b * np.sign(math.cos(t)) * abs(math.cos(t)) ** .78, y1 - L * u, z0 + (k - z0) * math.sin(t) ** .86) for t in T]
    P = np.array([spant(u) for u in U])
    banden = (blauw, blauw, wit, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, rood, wit, blauw, blauw)
    C = np.array([[rgb(tone(banden[j], 1. + .05 * ((j * 3) % 2) - .03 * (i % 3 == 0))) for j in range(24)] for i in range(26)])
    p.sheet(P, "gloss", C, None, flip=True)
    p.sheet(np.array([spant(u, -.12) for u in U]), "wood", "#8a5a34", None, flip=False)
    for j in range(1, 24):                                 # the seams of the planks
        p.pipe([tuple(v + unit(v - np.array([0, v[1], H])) * .006) for v in P[:, j]], .014, "paint", tone(banden[min(j, 23)], .72), 4)
    p.sweep([(0, y1 + .12, kiel(0) + .08)] + [(0, y1 - L * u, kiel(u) + .08) for u in U] + [(0, y1 - L - .18, boord(1) - .1)], rect(-.09, .09, -.12, .16), "wood", "#6f4a2c", up=(0, 0, 1))
    for j in (0, -1):
        p.pipe([tuple(v) for v in P[:, j]], .085, "wood", "#c8935a", 8)
    # low walls of field stones under it
    y0 = y1 - L * .86
    r_ = raamvak("blok", "#c4bcae", .8, .55, 1.2, soort="kruis", lintel=None, sill=wit, frame=wit, kans=1.)
    bb = X - .22
    for a, b in (((bb, y1 - .2), (bb - .15, y1 - L * .62)), ((-bb + .15, y1 - L * .62), (-bb, y1 - .2))):
        g.wand(a, b, 0, H, [r_, blind("blok", "#c4bcae"), r_])
    g.wand((bb - .15, y1 - L * .62), (1.2, y0), 0, H + .1, [blind("blok", "#c4bcae")])
    g.wand((1.2, y0), (-1.2, y0), 0, H + .3, [blind("blok", "#c4bcae")])
    g.wand((-1.2, y0), (-bb + .15, y1 - L * .62), 0, H + .1, [blind("blok", "#c4bcae")])
    # the front: white boards, a blue door, portholes, a lamp of the ship
    q = Part()
    o = np.array([(-bb, 0), (bb, 0)] + [(v[0] * .965, v[2] - .03) for v in spant(0)])
    ronde = lambda x, z, r: np.array([(x + r * math.cos(t), z + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]])
    upright(q, o, [gat(-.62, .62, .12, 2.05), ronde(-1.95, 1.5, .40), ronde(1.95, 1.5, .40), ronde(0, 3.35, .46)], 0, .25, "wood", wit)
    voordeur(q, 0, 1.24, .12, 2.05, blauw, -.18, licht=False, dubbel=False, trim=wit)
    for x, z, r in ((-1.95, 1.5, .40), (1.95, 1.5, .40), (0, 3.35, .46)):
        q.quad((x, -.12, z), RIGHT, UP, 2.1 * r, 2.1 * r, "kamer", (0, 0, 1, 1), (1., 1., 1., rng.uniform(0, 1)))
        q.pipe([(x + (r + .02) * math.cos(t), .03, z + (r + .02) * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .07, "gloss", GOLD, 8, loop=True)
        for k in range(8):
            a = k * PI / 4
            q.ball((x + (r + .02) * math.cos(a), .095, z + (r + .02) * math.sin(a)), .022, "gloss", "#fff0b0", 6, 4)
    for x in np.arange(-bb + .25, bb, .30):
        ztop = np.interp(abs(x), [abs(v[0]) for v in spant(0)[12:]], [v[2] for v in spant(0)[12:]]) - .12
        for z0, z1 in ([(2.12, ztop)] if abs(x) < .68 else [(.0, ztop)]):
            if all(abs(x - c[0]) > c[2] + .08 for c in ((-1.95, 0, .40), (1.95, 0, .40), (0, 0, .46))):
                q.box(x - .012, x + .012, 0, .012, z0, z1, "wood", tone(wit, .82), 0)
    words(q, "ZEEBONK", 0, .02, 2.42, .30, blauw, .03)
    p.put(q, [(0, y1, 0)])
    reddingsring(p, -1.05 - .2, y1 + .08, 2.55, .30) if False else None
    lampion(p, 1.0, y1 + .28, 2.2, "#ffcf7a", .15, .0)
    p.box(.98, 1.02, y1, y1 + .30, 2.38, 2.42, "gloss", GOLD, 0)
    # what the sea brought: a net with floats, an anchor, a barrel, lobster pots, oars, a figurehead, a gull
    p.lathe([(.05, 0), (0, .02)], "paint", wit, 6, (0, 0, 0)) if False else None
    ax, ay = -2.9, -.25
    p.cyl((ax, ay, .1), (ax + .25, ay - .2, 1.45), .05, "steel", "#4a535a", 8)
    p.pipe(curve([(ax - .45, ay + .05, .55), (ax - .2, ay + .05, .12), (ax + .15, ay, .10), (ax + .5, ay - .05, .42)], 10), .055, "steel", "#4a535a", 8)
    p.cyl((ax - .05, ay - .15, 1.25), (ax + .55, ay - .15, 1.15), .04, "wood", "#8a5a34", 7)
    for x, y, s in ((2.55, -.2, 1.), (3.15, -.35, .85)):
        p.lathe([(.26 * s, 0), (.32 * s, .2 * s), (.32 * s, .5 * s), (.26 * s, .7 * s), (0, .7 * s)], "wood", "#a8703c", 14, (x, y, 0))
        for zz in (.14, .52):
            p.lathe([(.315 * s, 0), (.335 * s, .05)], "steel", "#5a636a", 14, (x, y, zz * s))
    meeuw(p, 2.55, -.2, .72, .4, 1.1), meeuw(p, .0, -3.4, kiel(.25) + .22, -.3, 1.2)
    rows = [[(-3.3 + .16 * i * .9, y1 + .06 + .05 * math.sin(i * 1.3), 1.35 - .07 * i * .4 - .12 * j - .12 * math.sin(i * .7)) for i in range(9)] for j in range(8)]
    for r in rows:
        p.pipe(r, .010, "fabric", "#4f8f7a", 4)
    for i in range(9):
        p.pipe([r[i] for r in rows], .010, "fabric", "#4f8f7a", 4)
    for k in range(4):
        p.ball(rows[0][k * 2 + 1], .075, "gloss", ("#ff7a2e", "#ffd23f")[k % 2], 9, 6)
    for x in (1.35, 1.6):
        peddel(p, (x, y1 + .22, .05), (x + .15, y1 + .06, 1.9), rood)
    schoorsteen(p, 1.1, y1 - 7.2, H + 2.3, H + h + 1.0, "blok", "#a8a29a", .62, .55, 1)
    # a flight of steps up the side to a seat on the keel, with a wheel to steer the house
    n, T_ = 11, .46
    zt = H + h + .20
    xs0 = -X - .95
    ya = -1.2
    p_ = lambda k: (ya - T_ * k, zt * (k + 1) / n)
    for k in range(n):
        y, z = p_(k)
        p.box(xs0 - .02, xs0 + .92, y - T_, y - .02, z - .08, z, "wood", HOUT[k % 4], .01)
        g.doos(xs0, xs0 + .95, y - T_, y, z, z - .3 if k > 3 else 0, True)
        if k % 2 == 0:
            p.cyl((xs0 + .06, y - .23, -DIEP), (xs0 + .06, y - .23, z + .95), .05, "bark", "#7a5636", 7)
            p.cyl((xs0 + .86, y - .23, -DIEP), (xs0 + .86, y - .23, z - .06), .05, "bark", "#7a5636", 7)
    touw(p, (xs0 + .06, ya - .23, p_(0)[1] + .9), (xs0 + .06, ya - T_ * (n - 1) - .23, zt + .9), .05)
    yq = ya - T_ * n
    planken(p, xs0, 1.3, yq - 1.6, yq + .0, zt, rng, "x", .24)
    p.box(xs0, 1.3, yq - 1.6, yq, zt - .18, zt - .06, "wood", "#6f4a2c", .01)
    g.doos(xs0, 1.3, yq - 1.6, yq, zt, zt - .35, True)
    for x in (xs0 + .1, xs0 + .9):
        p.cyl((x, yq - 1.5, -DIEP), (x, yq - 1.5, zt - .1), .07, "bark", "#7a5636", 7)
    touwleuning(p, [(xs0 + 1.0, yq - .05), (1.25, yq - .05), (1.25, yq - 1.55), (xs0 + .05, yq - 1.55), (xs0 + .05, yq - .05)], zt, rng, .95, 1.5, g)
    sx, sy = .55, yq - .55
    p.box(sx - .10, sx + .10, sy - .32, sy - .12, zt, zt + 1.0, "wood", "#8a5a34", .02)
    q = Part()
    q.pipe([(.42 * math.cos(t), 0, .42 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .035, "wood", "#a8602c", 8, loop=True)
    for k in range(8):
        a = k * PI / 4
        q.cyl((.05 * math.cos(a), 0, .05 * math.sin(a)), (.60 * math.cos(a), 0, .60 * math.sin(a)), .024, "wood", "#c8803c", 6)
    q.cyl((0, -.05, 0), (0, .06, 0), .09, "gloss", GOLD, 12)
    p.put(q, [(sx, sy - .04, zt + 1.05)])
    vlaggetje(p, -.9, yq - 1.4, zt, 2.4, (rood, wit, blauw), 1.0)
    g.doos(-X * .86, X, y1 - L * .72, y1, H + .4)
    g.doos(-X, -X * .86, y1 - L * .72, y1, H + 2.5)
    g.doos(-X * .86, X * .86, y1 - L * .72, y1, H + 1.7)
    g.doos(-X * .5, X * .5, y1 - L * .85, y1, H + h - .3)
    g.doos(-1.7, 1.7, y1 - L, y1 - L * .7, H + 1.4)
    g.lamp(0, .35, 2.1, 160., "#ffc88a")
    g.grond = [np.array([(-bb, y1), (bb, y1), (bb - .15, y1 - L * .62), (1.2, y0), (-1.2, y0), (-bb + .15, y1 - L * .62)])]
    g.deuren = [(0., y1, 1.3, 0.), (xs0 + .47, ya, .9, 0.)]
    return g.klaar()


def lijst():
    return [("Leem1", leem1), ("Leem2", leem2), ("Rond1", rond1), ("Turf1", turf1), ("Thee1", thee1), ("Pool1", pool1), ("Heuvel1", heuvel1), ("Boot1", boot1)]
