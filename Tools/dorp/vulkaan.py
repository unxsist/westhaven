"""The volcano (plan.json "vuur"): a rack railway from the lay-by up to the rim with a drum of a cabin that always stays level, a deck on the rim with a
balcony of glass over the crater, a needle that feels him jump, and a board of iron for the run of ash (land.py asbaan). The floor of the cabin follows
VuurPunten (lijn.py); the middle of the drum is 1.25 above it, the rack 2.2 below that, square to the slope."""
from basis import *
from bergtop import staaf
from land import Spoor, vel, balk_, naar, STUKKEN, RUW
from schat import dekken
import json

LAVA, ORANJE, BASALT, IJZER, WIT_ = "#d8341c", "#ff8a1e", "#34312f", "#6d6a68", "#f4efe6"
HART, ONDER = 1.25, 2.2                                    # the middle of the drum above its floor; from there to the rails, square to the slope
TROMMEL, BREED = 1.55, 1.22
STAL = 6.5                                                 # so far behind the stop the spare cabin stands in its shed (VuurStal in IslandDorp.h)
GLOEI = (1., .36, .06, 1.)


def hekwerk(g, p, pts, z, bord=False):
    """A rail of iron from point to point with a glowing line in it, and what holds him."""
    for (a, b), (c, d) in zip(pts[:-1], pts[1:]):
        L = math.hypot(c - a, d - b)
        n = max(1, int(round(L / 1.6)))
        for i in range(n + 1):
            u = i / n
            staaf(p, (a + (c - a) * u, b + (d - b) * u, z - .05), (a + (c - a) * u, b + (d - b) * u, z + 1.08), .035, BASALT, "gloss", 8)
        for h, r, col, m in ((1.08, .055, LAVA, "gloss"), (.78, .02, IJZER, "steel"), (.50, .02, IJZER, "steel"), (.22, .02, IJZER, "steel")):
            staaf(p, (a, b, z + h), (c, d, z + h), r, col, m, 8)
        g.doos(min(a, c) - .07, max(a, c) + .07, min(b, d) - .07, max(b, d) + .07, z + 1.12, z - .3)


def boog(r, hoog, n=20):
    """An arch: up from the floor, half a circle, and down (x, z)."""
    a = np.linspace(PI, 0, n)
    return np.array([(-r, 0.), *[(r * math.cos(t), hoog + r * math.sin(t)) for t in a], (r, 0.)])


def loods(g, p, y0, y1, z=0.):
    """The shed in which the spare cabin waits: open to the rails (y0), round window at the back (y1)."""
    bi, bu = boog(2.18, 1.35), boog(2.5, 1.35)
    n = max(2, int((y1 - y0) / 1.1))
    for k in range(n):
        a, b = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n
        K = np.array([[(x, y, z + h) for x, h in bu] for y in (a, b)])
        vel(p, "gloss", K, rgb(LAVA if k % 2 == 0 else WIT_))
        K = np.array([[(x, y, z + h) for x, h in bi] for y in (a, b)])
        vel(p, "gloss", K, rgb("#4a4038"), om=True)
    for y, om in ((y0, False), (y1, True)):                # the thickness of the arch
        K = np.array([[(x, y, z + h) for x, h in q] for q in (bi, bu)])
        vel(p, "gloss", K, rgb(ORANJE), om=om)
    p.pipe([(x, y0 - .02, z + h) for x, h in (bi + bu) / 2], .06, "glowpaint", rgb("#ffb04a", 1.), 8)
    # the wall at the back with its window, a mountain that spits fire
    m = np.array([0., y1 - .16, z + 1.75])
    ring = [(m[0] + 1.05 * math.cos(t), m[1], m[2] + 1.05 * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]]
    X = 2.34 * np.sin(np.linspace(-PI / 2, PI / 2, 41))          # as round as the arch, its rim inside the thickness of the arch
    for kant, om in ((y1 - .05, True), (y1 - .3, False)):
        vel(p, "gloss", np.array([[(x, kant, z) for x in X], [(x, kant, z + 1.35 + math.sqrt(max(0., 2.34 ** 2 - x * x))) for x in X]]), rgb(BASALT), om=om)
    p.pipe(ring + ring[:1], .09, "gloss", ORANJE, 8)
    for kant, om in ((y1 - .04, False), (y1 - .31, True)):
        s = 1 if kant > y1 - .1 else -1
        K = np.array([[(m[0], kant + .02 * s, m[2])] * 25, [(m[0] + 1.0 * math.cos(t), kant + .02 * s, m[2] + 1.0 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)]])
        vel(p, "glowpaint", K, rgb("#ffcf86", .55), om=om)
        B = np.array([[(x, kant + .035 * s, m[2] - .72) for x in np.linspace(-.72, .72, 9)], [(x, kant + .035 * s, m[2] + h) for x, h in zip(np.linspace(-.26, .26, 9), (.16, .20, .14, .19, .12, .2, .15, .21, .16))]])
        vel(p, "gloss", B, rgb(BASALT), om=not om)
        for x, h, w in ((-.34, .55, .10), (0, .86, .13), (.34, .58, .10), (-.17, .40, .08), (.18, .38, .08)):
            K = np.array([[(x * .3, kant + .045 * s, m[2] + .18), (x * .3 + .03, kant + .045 * s, m[2] + .18)], [(x - w, kant + .045 * s, m[2] + h - .1), (x + w, kant + .045 * s, m[2] + h - .1)], [(x - .01, kant + .045 * s, m[2] + h + .14), (x + .01, kant + .045 * s, m[2] + h + .14)]])
            vel(p, "glowpaint", K, rgb("#ff5a1a", 1.), om=not om)
    for s in (-1, 1):
        g.doos(s * 2.34 - .2, s * 2.34 + .2, y0, y1, z + 3.0, z - .3)
    g.doos(-2.5, 2.5, y1 - .32, y1, z + 3.7, z - .3), g.doos(-2.3, 2.3, y0, y1, z + 3.9, z + 3.2)
    g.lamp(0, y0 - .4, z + 3.2, 260, "#ffb46a")


def rails_vlak(p, y0, y1, z):
    """Level rails with their rack, under a floor."""
    for s in (-.75, .75):
        p.box(s - .04, s + .04, y0, y1, z - .14, z, "steel", "#b9bcc0", .01), p.box(s - .16, s + .16, y0, y1, z - .55, z - .14, "steel", BASALT, .02)
    p.box(-.07, .07, y0, y1, z - .10, z + .03, "steel", ORANJE, .01)
    for y in np.arange(y0 + .3, y1, .6):
        p.box(-.95, .95, y - .07, y + .07, z - .22, z - .13, "steel", IJZER, .01)


def vuurdal():
    """The station below: front to the lay-by, the rails go away from it (y = 0 is the stop), a shed behind with the round window, steps on both sides."""
    g = Huis("Vuurdal", 12., 12., 7001)
    p, rng = g.p, g.rng
    for x0, x1 in ((-5.2, -2.1), (2.1, 5.2)):
        dekken(g, p, x0, x1, -3.0, 9.2, 0., rng, "y", .10, 3.2)
        for x in (x0 + .25, x1 - .25):
            p.box(x - .16, x + .16, -3., 9.2, -.50, -.11, "steel", BASALT, .02)
            for y in (-2.6, 1.2, 5., 8.8):
                p.box(x - .22, x + .22, y - .22, y + .22, -5., -.45, "concrete", "#8f8a84", .03)
        s = 1 if x0 > 0 else -1                              # the steps down to the lay-by
        for k in range(6):
            z, y = -.36 * (k + 1), 9.2 + .62 * k
            p.box(x0 + .1, x1 - .1, y - .04, y + .64, z - .12, z, "teak", tone("#a87a4a", rng.uniform(.88, 1.1)), .02)
            g.doos(x0 + .1, x1 - .1, y, y + .62, z, z - 2.6, True)
        for x in (x0 + .16, x1 - .16):
            balk_(p, [(x, 9.2, -.32)], [(x, 12.95, -2.50)], (.10, .30), BASALT, rng, "steel")
            Q = [(x, 9.25 + 3.6 * u, -2.10 * u) for u in (0, .33, .66, 1.)]
            for q in Q:
                staaf(p, q, (q[0], q[1], q[2] + 1.0), .035, BASALT, "gloss", 8)
            staaf(p, (x, 9.25, 1.0), (x, 12.85, -1.10), .05, LAVA, "gloss", 8)
        hekwerk(g, p, [(s * 5.15, 9.1), (s * 5.15, -2.95), (s * 2.2, -2.95)], 0.)
    g.doos(-2.1, 2.1, -3., 9.0, 0., -.5, True)
    g.doos(-2.1, 2.1, -3.1, -2.95, 1.1, -.2)
    loods(g, p, 4.6, 9.0)
    rails_vlak(p, -1.6, 9.0, HART - ONDER)
    for y in (0.6, 4.4, 8.4):
        p.box(-1.0, 1.0, y - .3, y + .3, -5., HART - ONDER - .5, "concrete", "#8f8a84", .04)
    # the name over the shed, letters that glow, and flames on both sides
    p.box(-3.4, 3.4, 8.72, 8.9, 4.0, 5.1, "gloss", BASALT, .06), p.box(-3.3, 3.3, 8.88, 8.93, 4.08, 5.02, "gloss", LAVA, .03)
    write_on(p, "VULKAAN", (0, 8.94, 4.24), RIGHT, UP, .82, .05, "glowpaint", rgb("#ffd884", 1.))
    for s in (-1, 1):
        staaf(p, (s * 2.2, 8.75, 2.4), (s * 2.9, 8.75, 4.1), .07, BASALT, "gloss", 8)
        p.box(s * 3.65 - .12, s * 3.65 + .12, 8.63, 8.87, 0., 4.6, "gloss", BASALT, .03)
        p.lathe([(0, 0), (.26, .05), (.34, .30), (.30, .32), (.0, .24)], "gloss", ORANJE, 16, (s * 3.65, 8.75, 4.6))
        g.plek["Vlam%d" % (0 if s < 0 else 1)] = (s * 3.65, 8.75, 4.85)
        g.doos(s * 3.65 - .14, s * 3.65 + .14, 8.6, 8.9, 4.6)
        g.lamp(s * 3.6, 9.3, 5.3, 380, "#ff9a4a")
    # arrows on the boards: in here
    for s in (-1, 1):
        for k in range(2):
            x = s * (4.2 - .75 * k)
            K = np.array([[(x, -.45, .072), (x, .45, .072)], [(x - s * .5, -.02, .072), (x - s * .5, .02, .072)]])
            vel(p, "glowpaint", K, GLOEI, om=s < 0)
    g.plek["Instap"] = (-3.3, 0., 0.)
    return g.klaar()


def vuurtop():
    """The deck on the rim. The rails lie along its y: the cabin comes up at (0, -10); x points east, and there the run of ash begins (at 19.2, 6.3)."""
    g = Huis("Vuurtop", 26., 26., 7002)
    p, rng = g.p, g.rng
    X0, X1, Y0, Y1 = -13., 17.6, -12., 13.
    for x0, x1, y0, y1 in ((X0, -2.1, Y0, Y1), (2.1, X1, Y0, Y1), (-2.1, 2.1, -1.0, Y1)):
        dekken(g, p, x0, x1, y0, y1, 0., rng, "y", .10, .5)
    g.doos(-2.1, 2.1, Y0, -1.0, 0., -.5, True), g.doos(-2.1, 2.1, Y0 - .1, Y0 + .05, 1.1, -.2)
    for x in (-12.6, -7.4, -2.35, 2.35, 7.2, 12.2, 17.2):
        p.box(x - .16, x + .16, Y0, Y1, -.62, -.11, "steel", BASALT, .02)
        for y in (-11., -4., 4., 12.):
            staaf(p, (x, y, -.4), (x * 1.04, y * 1.04, -26.), .20, IJZER, "steel", 10)
            g.doos(x - .3, x + .3, y - .3, y + .3, -.5, -26.)
    for y in (-11., -4., 4., 12.):
        for a, b in ((-12.6, -7.4), (2.35, 7.2), (7.2, 12.2), (12.2, 17.2)) if y < 0 else ((-12.6, -7.4), (-7.4, -2.35), (2.35, 7.2), (7.2, 12.2), (12.2, 17.2)):
            staaf(p, (a, y, -.5), (b, y, -5.), .07, IJZER, "steel", 8), staaf(p, (b, y, -.5), (a, y, -5.), .07, IJZER, "steel", 8)
    for a, b in (((X0, Y0), (X1, Y0)), ((X1, Y0), (X1, Y1)), ((X1, Y1), (X0, Y1)), ((X0, Y1), (X0, Y0))):     # a glowing band round the edge
        if a[1] == b[1] == Y0:
            for u, v in ((X0, -2.1), (2.1, X1)):
                staaf(p, (u, Y0, -.25), (v, Y0, -.25), .10, GLOEI, "glowpaint", 8)
        else:
            staaf(p, (*a, -.25), (*b, -.25), .10, GLOEI, "glowpaint", 8)
    loods(g, p, -5.4, -1.0), rails_vlak(p, -11.8, -1.1, HART - ONDER)
    # rails: open where the balcony begins, and where the run of ash starts
    hekwerk(g, p, [(-2.2, Y0 + .1), (X0 + .1, Y0 + .1), (X0 + .1, 2.0)], 0.)
    hekwerk(g, p, [(X0 + .1, 6.0), (X0 + .1, Y1 - .1), (X1 - .1, Y1 - .1), (X1 - .1, 8.8)], 0.)
    hekwerk(g, p, [(2.2, Y0 + .1), (X1 - .1, Y0 + .1), (X1 - .1, 1.8)], 0.)
    dekken(g, p, X1, 20.9, 5.9, 8.9, 0., rng, "x", .10, .5), hekwerk(g, p, [(X1 - .1, 8.8), (20.8, 8.8), (20.8, 7.0)], 0.)       # behind the start of the run
    for y in (6.1, 8.7):
        staaf(p, (20.6, y, -.1), (17.4, y, -4.2), .10, IJZER, "steel", 8)
    # ---- the balcony of glass: twenty metres out over the crater, hung from a mast
    A, B, Bx = -13., -31., -34.
    for y in (2.0, 6.0):
        p.box(B - .2, A + .2, y - .10, y + .10, -.45, .0, "steel", LAVA, .02)
    for x in np.arange(A - 2., B - .1, -2.):
        p.box(x - .05, x + .05, 2., 6., -.32, -.06, "steel", BASALT, .01)
    ring = [(Bx + 4.0 * math.cos(t), 4. + 4.0 * math.sin(t)) for t in np.linspace(-.5236, .5236 - 2 * PI, 29)]
    p.pipe([(x, y, -.2) for x, y in ring], .16, "gloss", LAVA, 10), p.pipe([(x, y, -.42) for x, y in ring], .07, "glowpaint", GLOEI, 8)
    for t in np.linspace(0, 2 * PI, 9)[:-1]:
        staaf(p, (Bx, 4., -.2), (Bx + 3.95 * math.cos(t), 4. + 3.95 * math.sin(t), -.2), .07, BASALT, "steel", 8)
    # one can stand on it: a strip, and the round in slices
    g.doos(B - 1., A, 2.0, 6.0, 0., -.4, True)
    for k in range(-5, 5):
        a, b = 4. + k * .8, 4. + (k + 1) * .8
        h = math.sqrt(max(0., 4.05 ** 2 - min(abs(a - 4.), abs(b - 4.)) ** 2))      # as wide as the round is on its widest side of the slice: no gap inside the rail
        if h > .3:
            g.doos(Bx - h, Bx + h, a, b, 0., -.4, True)
    hekwerk(g, p, [(A, 2.0), (B + .5, 2.0)], 0.), hekwerk(g, p, [(A, 6.0), (B + .5, 6.0)], 0.)
    for (a, b), (c, d) in zip(ring[:-1], ring[1:]):
        staaf(p, (a, b, 0), (a, b, 1.08), .035, BASALT, "gloss", 8)
        g.doos(min(a, c) - .06, max(a, c) + .06, min(b, d) - .06, max(b, d) + .06, 1.12, -.3)
    p.pipe([(x, y, 1.08) for x, y in ring], .055, "gloss", LAVA, 8)
    for h in (.78, .50, .22):
        p.pipe([(x, y, h) for x, y in ring], .02, "steel", IJZER, 6)
    for s in (-1, 1):                                       # the mast: two legs like an A, cables to the balcony, and back to the deck
        voet, kop = (-11.8, 4. + s * 5.0, -.1), (-12.6, 4. + s * .7, 13.)
        staaf(p, voet, kop, .22, LAVA, "gloss", 14), p.box(voet[0] - .5, voet[0] + .5, voet[1] - .5, voet[1] + .5, 0., .35, "concrete", "#9a958e", .05)
        g.doos(voet[0] - .45, voet[0] + .45, voet[1] - .45, voet[1] + .45, 3.0)
        for x in (-18., -23.5, -29.5):
            staaf(p, (kop[0], kop[1], 12.6 - .5 * (x + 29.5) / 11.5), (x, 4. + s * 2.05, 0.), .035, "#d9dde0", "steel", 6)
        staaf(p, (kop[0], kop[1], 12.7), (-2.6, 4. + s * 6.5, -.05), .045, "#d9dde0", "steel", 6)
    staaf(p, (-12.6, 3.1, 13.), (-12.6, 4.9, 13.), .26, LAVA, "gloss", 14), staaf(p, (-12.35, 1.6, 8.3), (-12.35, 6.4, 8.3), .13, ORANJE, "gloss", 10)
    p.ball((-12.6, 4., 13.5), .3, "glowpaint", rgb("#ff5a2a", 1.), 14, 10), g.lamp(-12.6, 4., 14., 500, "#ff6a3a")
    # ---- the needle that feels the mountain (the moving parts are models of their own): a cabinet with a roll of paper
    kx, ky = 5.4, 8.6
    p.box(kx - 1.5, kx + 1.5, ky - .75, ky + .55, 0., .85, "gloss", BASALT, .06), p.box(kx - 1.55, kx + 1.55, ky + .45, ky + .62, .10, .75, "gloss", ORANJE, .03)
    p.box(kx - 1.5, kx + 1.5, ky - .75, ky - .60, .85, 3.0, "gloss", LAVA, .05), p.box(kx - 1.65, kx + 1.65, ky - .85, ky + .75, 3.0, 3.14, "gloss", WIT_, .04)
    for s in (-1, 1):
        staaf(p, (kx + s * 1.42, ky + .5, .8), (kx + s * 1.42, ky + .6, 3.05), .05, BASALT, "gloss", 8)
    p.box(kx - 1.25, kx + 1.25, ky - .60, ky - .56, 1.05, 2.8, "paint", "#fffaf0", .01)
    lijn_ = [(kx - 1.2 + 2.4 * u, ky - .545, 1.9 + (.05 + .5 * math.exp(-((u - .62) / .13) ** 2)) * math.sin(u * 95)) for u in np.linspace(0, 1, 120)]
    p.pipe(lijn_, .014, "gloss", LAVA, 5)
    for k, kl in enumerate(("#3fae5a", "#ffc52e", "#ff7a1e", "#e0301c")):       # how wild it is, from calm to fire
        p.box(kx - 1.2 + k * .62, kx - 1.2 + k * .62 + .54, ky + .60, ky + .66, .28, .56, "glowpaint", rgb(kl, .8), .02)
    g.plek["Beving"], g.plek["Naald"] = (kx, ky + 1.7, 0.), (kx, ky - .42, 1.0)
    g.doos(kx - 1.55, kx + 1.55, ky - .85, ky + .66, 3.1)
    for t in np.linspace(0, 2 * PI, 7)[:-1]:                 # footprints round it that ask to be jumped on
        x, y = kx + 1.0 * math.cos(t), ky + 2.6 + .8 * math.sin(t)
        for s in (-1, 1):
            K = np.array([[(x + s * .13 - .07, y - .15, .072), (x + s * .13 + .07, y - .15, .072)], [(x + s * .13 - .08, y + .15, .072), (x + s * .13 + .08, y + .15, .072)]])
            vel(p, "glowpaint", K, GLOEI, om=False)
    # ---- a spyglass on the round of the balcony, benches, a gate over the start of the run
    p.cyl((Bx - 2.6, 4., 0), (Bx - 2.6, 4., 1.25), .07, "gloss", BASALT, 10), p.cyl((Bx - 2.2, 4., 1.52), (Bx - 3.1, 4., 1.36), .11, "gloss", GOLD, 16, .15), p.ball((Bx - 2.6, 4., 1.36), .13, "gloss", BASALT, 12, 8)
    g.doos(Bx - 2.72, Bx - 2.48, 3.88, 4.12, 1.3)
    for x, y in ((-7.5, 11.6), (-1.5, 11.6), (8.5, -10.6)):
        s = 1 if y > 0 else -1
        p.box(x - 1.1, x + 1.1, y - .24, y + .24, .40, .48, "teak", "#b98a5a", .02), p.box(x - 1.1, x + 1.1, y + s * .26, y + s * .32, .62, .98, "teak", "#b98a5a", .02)
        for q in (-.85, .85):
            p.box(x + q - .05, x + q + .05, y - .2, y + .3 if s > 0 else y + .2, 0, .42, "steel", BASALT, .01)
        g.doos(x - 1.1, x + 1.1, y - .28, y + .3, .48, 0., True)
    for a, b in ((X1 - .1, 1.6), (X1 - .1, 9.1)):
        p.box(a - .14, a + .14, b - .14, b + .14, 0., 3.6, "gloss", BASALT, .03), g.doos(a - .15, a + .15, b - .15, b + .15, 3.6)
        g.plek["Fakkel%d" % (0 if b < 5 else 1)] = (a, b, 3.85)
        p.lathe([(0, 0), (.24, .04), (.32, .28), (.28, .30), (.0, .22)], "gloss", ORANJE, 14, (a, b, 3.6)), g.lamp(a - .5, b, 4.2, 300, "#ff9a4a")
    p.box(X1 - .2, X1, 1.75, 8.95, 2.95, 3.45, "gloss", LAVA, .04)
    for k in range(3):                                       # three arrows on it that point out: down the mountain
        for s, x in ((-1, X1 - .215), (1, X1 + .015)):
            y = 3.65 + k * 1.7
            K = np.array([[(x, y - .35, 3.10), (x, y - .35, 3.34)], [(x, y + .35, 3.21), (x, y + .35, 3.23)]])
            vel(p, "glowpaint", K, rgb("#ffe08a", 1.), om=s > 0)
    for k in range(3):
        x = X1 - 3.2 + k * .95
        K = np.array([[(x, 4.9, .072), (x, 5.9, .072)], [(x + .6, 5.38, .072), (x + .6, 5.42, .072)]])
        vel(p, "glowpaint", K, GLOEI, om=True)
    for x, y in ((-9., -8.), (8.5, 1.5), (-5., 8.)):         # lamps that stand on the deck
        staaf(p, (x, y, 0), (x, y, 3.2), .06, BASALT, "gloss", 10), p.ball((x, y, 3.4), .24, "glowpaint", rgb("#ffcf8a", .9), 14, 10), g.lamp(x, y, 3.5, 340, "#ffc07a"), g.doos(x - .08, x + .08, y - .08, y + .08, 3.4)
    g.klaar()
    return g


def balkonglas():
    """The glass of the balcony, a model of its own: glass cannot be in one with the rest."""
    q = Part()
    q.box(-31., -13., 2.1, 5.9, -.055, -.005, "glass", "#cfe8f4", 0)
    q.lathe([(0, -.055), (3.92, -.055), (3.92, -.005), (0, -.005)], "glass", "#cfe8f4", 40, (-34., 4., 0))
    return {"Vuurglas": q}


def vuurbak():
    """The cabin: a drum across the rails, its floor at z = 0. It never leans. And the bogie under it, whose origin is the middle of the drum."""
    p, glas, q = Part(), Part(), Part()
    a = lambda t, r: (r * math.sin(t), HART - r * math.cos(t))          # t = 0 is straight down; along the rails (y), up (z)
    for s in (-1, 1):
        p.pipe([(s * BREED, *a(t, TROMMEL)) for t in np.linspace(0, 2 * PI, 49)], .11, "gloss", LAVA, 10)
        p.pipe([(s * (BREED + .10), *a(t, TROMMEL)) for t in np.linspace(0, 2 * PI, 49)], .035, "glowpaint", rgb("#ffb04a", 1.), 6)
        for k in (-1, 1):                                    # the lower corners closed, a step in the middle
            T = np.linspace(k * .52, k * 1.42, 10)
            K = np.array([[(s * BREED, *a(t, TROMMEL)) for t in T], [(s * BREED, k * .62, a(t, TROMMEL)[1]) for t in T]])
            for om in (False, True):
                vel(p, "gloss", K + [.012 * (1 if om else -1), 0, 0], rgb(ORANJE), om=om)
            staaf(p, (s * BREED, k * .62, .0), (s * BREED, k * .62, 1.02), .04, BASALT, "gloss", 8)
    def mantel(t0, t1, mat, col, r=TROMMEL, n=14, naar_=None):
        T = np.linspace(t0, t1, n)
        for om, d in ((False, -.02), (True, .02)):
            K = np.array([[(x, *a(t, r + d)) for t in T] for x in (-BREED, BREED)])
            vel(naar_ or p, mat, K, rgb(col), om=om)
    mantel(-1.42, 1.42, "gloss", LAVA, n=30), mantel(2.45, 2 * PI - 2.45, "gloss", LAVA, n=16)
    mantel(1.42, 2.45, "glass", "#cfe8f4", naar_=glas), mantel(-2.45, -1.42, "glass", "#cfe8f4", naar_=glas)
    p.box(-BREED, BREED, -.92, .92, -.06, 0., "teak", "#b98a5a", .01)
    for k in (-1, 1):
        p.box(-BREED + .1, BREED - .1, k * 1.18 - .16, k * 1.18 + .16, .36, .44, "fabric", "#f0c060", .03)
        staaf(p, (-BREED, k * 1.36, 1.05), (BREED, k * 1.36, 1.05), .04, GOLD, "gloss", 8)
    p.box(-.5, .5, -.18, .18, HART + TROMMEL - .10, HART + TROMMEL - .05, "glowpaint", rgb("#fff0c8", 1.), .02)
    p.lathe([(.05, 0), (.17, .03), (.20, .16), (.12, .26), (.0, .28)], "gloss", GOLD, 14, (0, 0, HART + TROMMEL + .02))          # a bell on top
    # the bogie: two cheeks that hold the drum, four wheels, a cog
    for s in (-1, 1):
        x = s * .75
        K = [(-1.5, -ONDER + .32), (1.5, -ONDER + .32), (1.62, -1.02), (1.18, -1.22)] + [(1.72 * math.sin(t), -1.72 * math.cos(t)) for t in np.linspace(.55, -.55, 9)] + [(-1.18, -1.22), (-1.62, -1.02)]
        for a_, b_ in zip(K, K[1:] + K[:1]):
            staaf(q, (x, *a_), (x, *b_), .085, BASALT, "gloss", 8)
        for y in (-1.15, 1.15):
            q.cyl((x - .10, y, -ONDER + .30), (x + .10, y, -ONDER + .30), .30, "steel", "#aab0b4", 20), q.cyl((x + s * .10, y, -ONDER + .30), (x + s * .15, y, -ONDER + .30), .13, "gloss", ORANJE, 12)
        for y in (-1.2, 1.2):
            q.cyl((x - .09, y * 1.18, -1.02), (x + .09, y * 1.18, -1.02), .16, "rubber", "#22242a", 16)
    q.cyl((-.09, 0, -ONDER + .30), (.09, 0, -ONDER + .30), .29, "steel", ORANJE, 14)
    for y in (-1.15, 0, 1.15):
        q.cyl((-.75, y, -ONDER + .30), (.75, y, -ONDER + .30), .06, "steel", IJZER, 8)
    return {"Vuurbak": p, "Vuurbakglas": glas, "Vuurbed": q}


def spoorbaan():
    """Rails, a rack between them, sleepers, two girders under it, and pairs of columns down to the rock."""
    S, uit, rng = Spoor("Vuur", "vuur"), {}, np.random.default_rng(6)
    n = 4
    grens = np.linspace(0, S.lang, n + 1)
    for k in range(n):
        a = np.linspace(grens[k], grens[k + 1], int((grens[k + 1] - grens[k]) / 1.0) + 1)
        c, f, r, u = S.op(a)
        t = c + [0, 0, HART] - u * ONDER
        mid = np.array([*t[len(t) // 2][:2], t[:, 2].min()]).round(2)
        p = Part()
        def balkje(x, y0, y1, breed, mat, col):
            K = np.stack([t + r * (x + dx) + u * y for dx, y in ((-breed, y0), (breed, y0), (breed, y1), (-breed, y1))], 1)
            K = np.concatenate([K, K[:, :1]], 1)
            for j in range(4):                               # each side flat
                vel(p, mat, naar(K[:, j:j + 2], mid), rgb(col))
            for e, om in ((0, True), (-1, False)):
                vel(p, mat, naar(np.array([K[e][[0, 1]], K[e][[3, 2]]]), mid), rgb(col), om=om)
        for s in (-1, 1):
            balkje(s * .75, -.14, 0., .04, "steel", "#b9bcc0"), balkje(s * .75, -.78, -.16, .15, "steel", LAVA)
        balkje(0, -.12, .03, .06, "steel", ORANJE)
        b = np.arange(grens[k] + .3, grens[k + 1], .75)
        c2, f2, r2, u2 = S.op(b)
        t2 = c2 + [0, 0, HART] - u2 * ONDER
        balk_(p, naar(t2 - r2 * .98 - u2 * .19, mid), naar(t2 + r2 * .98 - u2 * .19, mid), (.16, .10), IJZER, rng, "steel")
        for x in np.arange(max(6., math.ceil(grens[k] / 16.) * 16.), grens[k + 1] - .5, 16.):
            c3, f3, r3, u3 = (v[0] for v in S.op([x]))
            v = c3 + [0, 0, HART] - u3 * ONDER - u3 * .75
            hoog = v[2] - S.H(v[:1], v[1:2])[0]
            if hoog < .5:
                continue
            uitst = min(3.2, hoog * .07)
            for s in (-1, 1):
                kop, voet = v + r3 * s * .75, v + r3 * s * (.95 + uitst) - [0, 0, hoog]
                voet[2] = S.H(voet[:1], voet[1:2])[0] - .6
                staaf(p, naar(kop + [0, 0, .1], mid), naar(voet, mid), .19 + .006 * hoog, "#cfcac2", "concrete", 12)
                w = naar(voet + [0, 0, .6], mid)
                p.box(w[0] - .7, w[0] + .7, w[1] - .7, w[1] + .7, w[2] - 1.0, w[2] + .3, "concrete", "#8f8a84", .05)
            for h in np.arange(6., hoog - 2., 7.):
                q_ = h / hoog
                L, R = v - r3 * (.75 + (.20 + uitst) * q_) - [0, 0, h], v + r3 * (.75 + (.20 + uitst) * q_) - [0, 0, h]
                staaf(p, naar(L, mid), naar(R, mid), .11, "#cfcac2", "concrete", 8)
        naam = "Vuurspoor%d" % k
        uit[naam] = p
        STUKKEN[naam] = [float(v) for v in mid]
    oud = json.loads((RUW / "stukken.json").read_text()) if (RUW / "stukken.json").exists() else {}
    (RUW / "stukken.json").write_text(json.dumps({**oud, **STUKKEN}))
    return uit


def asplank():
    """What he sits on in the run of ash: a board of iron with a turned-up nose, two seats of leather, a rope to hold; sparks come from its runners."""
    p = Part()
    R = np.array([(-1.02, .10), (-.9, .055), (.75, .055), (1.05, .13), (1.25, .30), (1.33, .52)])
    Q = np.array([(np.interp(u, np.linspace(0, 1, len(R)), R[:, 0]), np.interp(u, np.linspace(0, 1, len(R)), R[:, 1])) for u in np.linspace(0, 1, 22)])
    for d, om in ((0., True), (.05, False)):
        K = np.array([[(x * (1. - .35 * max(0., (y - .7) / .7) ** 2), y, z + d + .05 * abs(x / .36) ** 3) for x in np.linspace(-.36, .36, 7)] for y, z in Q])
        vel(p, "gloss" if d else "steel", K, rgb(LAVA if d else "#8a8d90"), om=om)
    for s in (-1, 1):
        p.pipe([(s * .37 * (1. - .35 * max(0., (y - .7) / .7) ** 2), y, z + .08) for y, z in Q], .035, "gloss", ORANJE, 7)
        p.box(s * .22 - .02, s * .22 + .02, -.95, .8, .0, .07, "steel", "#c9ccd0", .005)
        p.pipe(curve([(s * .22, 1.12, .36), (s * .26, .75, .50), (s * .20, .42, .52)], 8), .018, "fabric", "#ffd884", 6)
    for y in (-.62, .10):
        p.box(-.26, .26, y - .26, y + .26, .11, .19, "fabric", "#5a3a28", .04)
    K = np.array([[(x, .95 + .22 * v, .245 + .17 * v + .002) for x in (-.12 * (1 - v) - .01, .12 * (1 - v) + .01)] for v in (0, 1)])
    vel(p, "glowpaint", K, rgb("#ffd884", 1.), om=False)
    return {"Asplank": p}


def naald():
    """The needle of the mountain (its pin is the origin, it points up) and the pen at its end."""
    p = Part()
    p.cyl((0, -.03, 0), (0, .05, 0), .10, "gloss", BASALT, 16)
    staaf(p, (0, .02, -.18), (0, .02, 1.45), .028, BASALT, "gloss", 8), p.ball((0, .02, 1.48), .07, "glowpaint", rgb("#ff5a1a", 1.), 12, 8), p.ball((0, .02, -.2), .07, "gloss", LAVA, 10, 8)
    return {"Naald": p}


def geiserbron():
    """A pipe in a ring of stones, and a bucket on a hook beside it: pour water in, step back, and up it goes. As on Lanzarote."""
    g = Huis("Geiserbron", 3., 3., 7003)
    p, rng = g.p, g.rng
    for k in range(15):
        t = 2 * PI * k / 15
        r, m = 1.75 + rng.uniform(-.1, .1), rng.uniform(.20, .34)
        q = Part()
        q.ball((0, 0, 0), 1., "rock", tone("#4a403c", rng.uniform(.8, 1.25)), 10, 7)
        p.put(q, [(r * math.cos(t), r * math.sin(t), .10)], rng.uniform(0, 6), np.array([[m * 1.25, m, m * .9]]))
    p.lathe([(1.6, -.2), (1.6, .05), (1.1, .07), (.42, .16), (.40, .5)], "grond", (.13, .115, .11, 1.), 28), p.lathe([(.30, .1), (.40, .1), (.42, .62), (.46, .66), (.40, .72), (.30, .68), (.30, .1)], "steel", "#b8643a", 24)
    p.cyl((0, 0, .15), (0, 0, .30), .29, "glowpaint", rgb("#ff5a1a", 1.), 20)
    x, y = 1.9, 1.5
    p.box(x - .09, x + .09, y - .09, y + .09, -.4, 1.5, "wood", "#7a5232", .02), staaf(p, (x, y, 1.35), (x - .55, y - .30, 1.35), .035, BASALT, "steel", 8)
    p.lathe([(0, .0), (.13, .0), (.185, .32), (.165, .32), (.115, .03), (0, .03)], "steel", "#6fb0d8", 18, (x - .55, y - .30, .84))
    p.pipe([(x - .55 + .175 * math.cos(t), y - .30, 1.15 + .2 * math.sin(t)) for t in np.linspace(0, PI, 12)], .012, "steel", IJZER, 5)
    g.doos(-.42, .42, -.42, .42, .55), g.doos(x - .12, x + .12, y - .12, y + .12, 1.5)
    g.plek["Geiser"] = (0., 1.55, 0.)
    g.plek["Pijp"] = (0., 0., .7)
    return g.klaar()


GEBOUWEN = (vuurdal, vuurtop, geiserbron)
DINGEN = (balkonglas, vuurbak, spoorbaan, asplank, naald)


# ------------------------------------------------------------------ the filling station along a country road
def tankplek():
    """Front to the road. A wing of a roof on two masts over two lanes that run along the road, four pumps with a round face, a little shop behind it, and a
    great drop with a smile that turns on its mast (Tankdruppel). He stops beside a pump and it fills by itself."""
    g = Huis("Tankplek", 40., 26., 7101)
    p, rng = g.p, g.rng
    GEEL_, TEER = "#ffc52e", "#3c4046"
    p.box(-20., 20., -13., 13., -.35, .03, "concrete", "#8d8f90", .02), g.doos(-20., 20., -13., 13., .03, -.35, True)
    p.box(-19.4, 19.4, -3.6, 12.6, .03, .036, "concrete", TEER, 0)
    for x in (-13.5, 13.5):                                   # over the verge on to the road
        p.box(x - 4.6, x + 4.6, 12.4, 16.2, -.3, .022, "concrete", TEER, 0)
    for y in (-.2, 9.2):                                      # the edges of the lanes, and arrows in them
        p.box(-14., 14., y - .07, y + .07, .036, .042, "paint", WIT_, 0)
    for y, s in ((2.1, 1), (6.9, -1)):
        for x in (-12., 11.):
            K = np.array([[(x - s * 1., y - .12, .045), (x - s * 1., y + .12, .045)], [(x + s * .2, y - .12, .045), (x + s * .2, y + .12, .045)]])
            vel(p, "paint", K, rgb(WIT_), om=s > 0)
            K = np.array([[(x + s * .2, y - .45, .045), (x + s * .2, y + .45, .045)], [(x + s * 1.1, y - .01, .045), (x + s * 1.1, y + .01, .045)]])
            vel(p, "paint", K, rgb(WIT_), om=s > 0)
    # the island in the middle with the pumps and the two masts
    p.box(-8.4, 8.4, 3.85, 5.15, 0., .20, "concrete", "#d9d6cf", .06), g.doos(-8.4, 8.4, 3.85, 5.15, .20, 0., True)
    for k in range(17):
        x = -8.4 + k * 1.05
        for y in (3.84, 5.16):
            p.box(x - .26, x + .26, y - .012, y + .012, .02, .19, "paint", LAVA if k % 2 else WIT_, 0)
    for i, x in enumerate((-5.2, 5.2)):
        p.box(x - .48, x + .48, 4.12, 4.88, .20, 1.55, "gloss", LAVA, .08), p.box(x - .50, x + .50, 4.10, 4.90, .20, .42, "gloss", WIT_, .03), p.box(x - .42, x + .42, 4.09, 4.91, .82, 1.32, "gloss", WIT_, .03)
        p.cyl((x, 4.24, 1.98), (x, 4.76, 1.98), .52, "gloss", GEEL_, 32), p.box(x - .16, x + .16, 4.38, 4.62, 1.5, 1.6, "gloss", WIT_, .02)
        for y, s in ((4.23, -1), (4.77, 1)):                   # the face: a dial with two eyes and a smile
            p.cyl((x, y, 1.98), (x, y + s * .012, 1.98), .44, "glowpaint", rgb("#fff6dc", .7), 32)
            for q in (-.15, .15):
                p.ball((x + q, y + s * .02, 2.08), .055, "gloss", "#2a2420", 10, 7)
            p.pipe([(x + .24 * math.sin(t), y + s * .02, 2.0 - .24 * math.cos(t)) for t in np.linspace(-1.05, 1.05, 12)], .022, "gloss", LAVA, 6)
            g.plek["Tank%d" % (i * 2 + (0 if s < 0 else 1))] = (x, 4.5 + s * 2.4, .05)
        for s in (-1, 1):                                      # hose and nozzle on both sides
            p.pipe(curve([(x + s * .48, 4.5, 1.30), (x + s * .78, 4.5, 1.05), (x + s * .80, 4.5, .55), (x + s * .62, 4.5, .50), (x + s * .56, 4.5, .92)], 14), .035, "rubber", "#22242a", 7)
            p.box(x + s * .52 - .05, x + s * .52 + .05, 4.44, 4.56, .88, 1.12, "gloss", GEEL_, .02)
        g.doos(x - .52, x + .52, 4.08, 4.92, 2.4)
    for x in (-1.9, 1.9):
        p.cyl((x, 4.5, .1), (x * 1.5, 4.5, 4.7), .19, "gloss", WIT_, 18), g.doos(min(x, x * 1.5) - .15, max(x, x * 1.5) + .15, 4.3, 4.7, 4.6)
    # the wing: thin at its edges, turned up on both sides, light under it
    X = np.linspace(-10.5, 10.5, 25)
    hoogte = lambda x: 4.75 + .95 * (abs(x) / 10.5) ** 2.1
    B = np.array([[(x, y, hoogte(x) + .32 * max(0., 1 - ((y - 4.5) / 5.2) ** 2) ** .6 + .10) for y in np.linspace(-.7, 9.7, 13)] for x in X])
    O = np.array([[(x, y, hoogte(x)) for y in np.linspace(-.7, 9.7, 13)] for x in X])
    vel(p, "gloss", B, rgb(LAVA), om=True), vel(p, "gloss", O, rgb(WIT_))
    for K, om in ((np.array([O[:, 0], B[:, 0]]), False), (np.array([O[:, -1], B[:, -1]]), True), (np.array([O[0], B[0]]), True), (np.array([O[-1], B[-1]]), False)):
        vel(p, "gloss", K, rgb(GEEL_), om=om)
    for y in (-.74, 9.74):
        p.pipe([(x, y, hoogte(x) + .05) for x in X], .05, "glowpaint", rgb("#ffe6a0", 1.), 7)
    for x in (-6.5, 0., 6.5):
        for y in (2.0, 7.0):
            p.box(x - .9, x + .9, y - .12, y + .12, hoogte(x) - .09, hoogte(x) - .02, "glowpaint", rgb("#fff3d0", 1.), .02)
        g.lamp(x, 4.5, 4.1, 420, "#ffe2b0"), hanglamp(p, x, 4.5, 4.1, hoogte(x) - .01, GEEL_, .22)
    g.doos(-10.5, 10.5, -.7, 9.7, 5.2, 4.7, True)
    # ---- the shop: round corners, one large window that shines, a striped awning
    p.box(-9., 3., -12., -5.6, 0., 3.5, "gloss", WIT_, .35), p.box(-9.1, 3.1, -12.1, -5.5, 3.3, 3.75, "gloss", LAVA, .16), p.box(-9.06, 3.06, -12.06, -5.54, .03, .50, "gloss", LAVA, .10)
    g.doos(-9., 3., -12., -5.6, 3.75, 0., True)
    p.box(-8.2, -1.6, -5.62, -5.56, .75, 2.75, "darkglass", "#22303a", .02)
    for x in (-8.2, -6.0, -3.8, -1.6):
        p.box(x - .05, x + .05, -5.62, -5.50, .70, 2.80, "gloss", WIT_, .01)
    for k in range(3):                                       # what is for sale: bottles, balls and boxes on a shelf behind the window
        for i in range(9):
            x, z = -7.9 + i * .72, .92 + k * .62
            kl = ("#e8482e", GEEL_, "#3fae5a", "#2f7fd0", "#ff8ac0")[(i + 2 * k) % 5]
            if k == 1:
                p.ball((x, -5.545, z + .16), .13, "glowpaint", rgb(kl, .5), 10, 7)
            else:
                p.box(x - .12, x + .12, -5.56, -5.53, z, z + .34, "glowpaint", rgb(kl, .5), .01)
    p.box(-.9, .5, -5.62, -5.54, .04, 2.45, "darkglass", "#2a3a44", .02), p.box(-1.0, -.9, -5.64, -5.48, 0., 2.55, "gloss", GEEL_, .01), p.box(.5, .6, -5.64, -5.48, 0., 2.55, "gloss", GEEL_, .01), p.box(-1.0, .6, -5.64, -5.48, 2.45, 2.58, "gloss", GEEL_, .01), p.box(.28, .34, -5.5, -5.42, .95, 1.45, "steel", "#c9ccd0", .01)
    for k in range(14):
        x0 = -8.6 + k * .7
        K = np.array([[(x, y, z) for x in (x0, x0 + .7)] for y, z in ((-5.55, 3.02), (-4.95, 2.86), (-4.45, 2.62), (-4.42, 2.44))])
        vel(p, "fabric", K, rgb(LAVA if k % 2 else WIT_)), vel(p, "fabric", K - [0, 0, .015], rgb("#b8a898"), om=True)
    write_on(p, "TANKEN", (-3., -5.47, 3.38), RIGHT, UP, .34, .03, "glowpaint", rgb("#fff0c0", 1.))
    g.lamp(-3., -4.6, 2.9, 260, "#ffd9a0"), g.lamp(1.8, -5.0, 2.8, 180, "#ffd9a0")
    # in front of it: ice, crates of oranges, a bench, a rack with balls
    p.box(1.1, 2.6, -5.5, -4.7, .03, 1.05, "gloss", "#4aa8e0", .08), p.box(1.15, 2.55, -5.45, -4.75, 1.05, 1.12, "darkglass", "#bfe4f4", .02), g.doos(1.1, 2.6, -5.5, -4.7, 1.1)
    p.lathe([(0, .0), (.17, .42), (.19, .44), (.0, .44)], "gloss", "#d99a4a", 14, (1.85, -4.68, 1.2)), p.ball((1.85, -4.68, 1.74), .2, "gloss", "#ff9ec4", 14, 9), p.ball((1.85, -4.68, 1.96), .15, "gloss", WIT_, 12, 8)
    for i, x in enumerate((-8.3, -7.4)):
        p.box(x - .38, x + .38, -5.35, -4.75, .03, .42, "wood", "#c89a5a", .02)
        for q in range(9):
            p.ball((x - .25 + .25 * (q % 3), -5.25 + .2 * (q // 3), .48), .11, "gloss", ("#ff8a1e", "#e0302c")[i], 9, 6)
        g.doos(x - .38, x + .38, -5.35, -4.75, .5)
    # air and water for the wheels, a bin
    p.box(6.2, 6.8, -6.0, -5.4, .03, 1.35, "gloss", "#2f7fd0", .06), p.cyl((6.5, -5.4, 1.0), (6.5, -5.36, 1.0), .2, "glowpaint", rgb("#fff6dc", .6), 20), p.pipe(curve([(6.8, -5.7, .9), (7.2, -5.6, .5), (7.0, -5.3, .2), (6.6, -5.1, .1)], 10), .03, "rubber", "#22242a", 6), g.doos(6.2, 6.8, -6., -5.4, 1.35)
    p.cyl((4.2, -5.6, .03), (4.2, -5.6, .85), .26, "gloss", GEEL_, 18), p.ball((4.2, -5.6, .85), .26, "gloss", WIT_, 16, 8), g.doos(3.95, 4.45, -5.85, -5.35, 1.0)
    # the mast of the drop
    p.cyl((-16.5, 9.6, 0), (-16.5, 9.6, 7.4), .17, "gloss", WIT_, 16, .13), p.box(-17.2, -15.8, 8.9, 10.3, 0., .45, "concrete", "#d9d6cf", .10), g.doos(-17.2, -15.8, 8.9, 10.3, .45, 0., True), g.doos(-16.7, -16.3, 9.4, 9.8, 7.4)
    g.plek["Druppel"] = (-16.5, 9.6, 7.4)
    g.plek["Wassen"] = (12.5, -7.5, .03)
    return g.klaar()


def tankdruppel():
    """The drop that turns over the filling station: golden, with a smile on both sides and a crown of light."""
    p = Part()
    prof = [(0, .0), (.55, .12), (1.0, .50), (1.22, 1.05), (1.12, 1.62), (.78, 2.20), (.40, 2.75), (.12, 3.25), (0, 3.45)]
    p.lathe(prof, "gloss", "#ffb21e", 40, (0, 0, .15))
    for s in (-1, 1):
        for x in (-.38, .38):
            y = s * 1.10
            p.ball((x, y, 1.55), .17, "gloss", WIT_, 14, 9), p.ball((x, y + s * .12, 1.55), .09, "gloss", "#2a2420", 12, 8)
        p.pipe([(.55 * math.sin(t), s * (1.24 - .10 * abs(math.sin(t))), 1.22 - .36 * math.cos(t)) for t in np.linspace(-1.1, 1.1, 14)], .055, "gloss", LAVA, 8)
    p.pipe([(1.55 * math.cos(t), 1.55 * math.sin(t), 1.2) for t in np.linspace(0, 2 * PI, 41)], .05, "glowpaint", rgb("#fff0b0", 1.), 7)
    for t in np.linspace(0, 2 * PI, 9)[:-1]:
        p.ball((1.55 * math.cos(t), 1.55 * math.sin(t), 1.2), .10, "glowpaint", rgb("#ffcf5a", 1.), 10, 7)
    return {"Tankdruppel": p}


GEBOUWEN += (tankplek,)
DINGEN += (tankdruppel,)


# ---- the signs that laugh, beside the country roads
def lachpaal():
    """The post of a sign that laughs: rubber, with red and white rings, in a round foot."""
    p = Part()
    p.lathe([(0, -.3), (.30, -.3), (.30, .06), (.24, .12), (.12, .16), (0, .16)], "concrete", "#d9d6cf", 20)
    for k in range(8):
        a, b = .12 + k * .25, .12 + (k + 1) * .25
        p.cyl((0, 0, a), (0, 0, b), .075, "gloss", LAVA if k % 2 else WIT_, 14)
    p.cyl((0, 0, 2.10), (0, 0, 2.16), .10, "gloss", "#ffc52e", 14)
    return {"Lachpaal": p}


def lachgezicht():
    """The faces, the middle of the round is the origin, they look along +y: asleep, awake, laughing, beside itself. The same on the back."""
    uit = {}
    GEEL_, INKT = "#ffd02a", "#3a2418"
    rand = ("#6f86c8", "#3fae5a", "#ff8a1e", "#ff3f7f")
    for n in range(4):
        p = Part()
        R = .70
        q = Part()
        q.ball((0, 0, 0), 1., "glowpaint", rgb(GEEL_, .22), 40, 16)
        p.put(q, [(0, 0, 0)], 0., np.array([[R, .115, R]]))
        p.pipe([(R * 1.02 * math.sin(t), 0., R * 1.02 * math.cos(t)) for t in np.linspace(0, 2 * PI, 49)], .062, "gloss", rand[n], 10)
        p.cyl((0, 0, -R - .55), (0, 0, -R + .02), .07, "gloss", rand[n], 12)
        diep = lambda x, z: .115 * math.sqrt(max(0., 1. - (x * x + z * z) / (R * R)))
        for s in (-1, 1):
            op = lambda x, z, u=.012: (x, s * (diep(x, z) + u), z)
            for e in (-.24, .24):
                if n == 0:                                      # closed: two soft bows
                    p.pipe([op(e + .13 * math.sin(t), .13 - .07 * math.cos(t)) for t in np.linspace(-1.3, 1.3, 10)], .026, "gloss", INKT, 7)
                elif n == 1:
                    p.ball(op(e, .16, .0), .105, "gloss", INKT, 14, 9), p.ball(op(e + .035, .205, .085), .032, "glowpaint", rgb("#ffffff", .8), 8, 6)
                elif n == 2:                                    # squeezed with laughing
                    p.pipe([op(e + .15 * math.sin(t), .07 + .13 * math.cos(t)) for t in np.linspace(-1.25, 1.25, 10)], .034, "gloss", INKT, 7)
                else:                                           # great round eyes with a star in them
                    p.ball(op(e, .20, -.03), .175, "gloss", WIT_, 18, 11), p.ball(op(e, .20, .09), .105, "gloss", INKT, 14, 9)
                    for k in range(5):
                        t = 2 * PI * k / 5
                        p.pipe([op(e, .20, .19), op(e + .075 * math.sin(t), .20 + .075 * math.cos(t), .175)], .018, "glowpaint", rgb("#fff2a0", 1.), 6)
                if n:                                           # cheeks
                    q = Part()
                    q.ball((0, 0, 0), 1., "gloss", "#ff9a6a", 12, 8)
                    p.put(q, [op(e * 1.95, -.06, -.01)], 0., np.array([[.085, .022, .065]]))
            if n < 2:
                wijd = .17 if n == 0 else .32
                p.pipe([op(wijd * math.sin(t), -.10 - (.10 if n == 0 else .22) * math.cos(t) + (.0 if n == 0 else .06)) for t in np.linspace(-1.2, 1.2, 14)], .028, "gloss", INKT, 7)
            else:                                               # a mouth wide open, a tongue in it, and teeth above
                w, h, z0 = (.38, .36, -.05) if n == 2 else (.42, .46, -.08)
                U = np.linspace(-1., 1., 23)
                rand_ = lambda u: math.sqrt(max(0., 1. - abs(u) ** 2.3))
                boven = lambda u: z0 + .035 * u * u
                def lap(van, tot, breed, uit_, kl):               # a sheet that follows the cushion, from height to height
                    K = np.array([[op(w * breed * u, van(u) + (tot(u) - van(u)) * v, uit_) for v in np.linspace(0, 1, 6)] for u in U])
                    vel(p, "gloss", K, rgb(kl), om=s > 0)
                lap(boven, lambda u: boven(u) - h * rand_(u) - .004, 1., .008, INKT)
                lap(lambda u: boven(u) - .004, lambda u: boven(u) - .004 - .085 * min(1., 2.2 * rand_(u * .97)), .86, .014, WIT_)
                lap(lambda u: z0 - h * (.60 - .10 * (1 - u * u)), lambda u: z0 - h * (.60 + .33 * rand_(u)), .60, .013, "#ff5a6e")
        if n == 0:                                              # a night cap with a ball of wool
            M = [(0., .0, .62), (.10, .0, .84), (.30, .0, .96), (.52, .0, .90), (.64, .0, .70)]
            K = curve(M, 16)
            for i, (a, b) in enumerate(zip(K[:-1], K[1:])):
                u = i / (len(K) - 1)
                p.cyl(tuple(a), tuple(b), .30 * (1 - u) + .03, "gloss", ("#4f6fd0", "#e8ecf8")[i % 4 // 2], 18, .30 * (1 - (i + 1) / (len(K) - 1)) + .03)
            p.pipe([(.36 * math.sin(t), .13 * math.cos(t), .60 - .02 * abs(math.sin(t))) for t in np.linspace(0, 2 * PI, 25)], .055, "gloss", WIT_, 8), p.ball((.66, 0., .63), .10, "gloss", WIT_, 14, 9)
        if n == 3:                                              # a crown
            for k in range(5):
                x = (k - 2) * .17
                p.cyl((x, 0., .68 - .05 * abs(k - 2)), (x * 1.25, 0., 1.02 - .06 * abs(k - 2)), .085, "gloss", "#ffb21e", 12, .01), p.ball((x * 1.25, 0., 1.04 - .06 * abs(k - 2)), .045, "glowpaint", rgb(("#ff3f7f", "#4aa8ff", "#5fe07a", "#4aa8ff", "#ff3f7f")[k], 1.), 10, 7)
            p.pipe([(.46 * math.sin(t), 0., .10 + .60 * math.cos(t)) for t in np.linspace(-.95, .95, 16)], .06, "gloss", "#ffb21e", 9)
        uit["Lach%d" % n] = p
    return uit


DINGEN += (lachpaal, lachgezicht)
