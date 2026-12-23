"""The giraffe by the stairs that measures how high he can reach: he jumps, and his little bird sits down where his hand came (IslandMeet.cpp). A friend has a bird of another colour.
Stands on the strip of wall between the hall and the living room, seen from the hall (looking along +y); u is to the right for whoever stands before it."""
import math
import numpy as np
from kit import shade
from plan import *

PI, TAU = math.pi, 2 * math.pi
X, Y, HALF = -1.8, 3.585, .545                      # the middle of the panel, the wall, half its width
LOW, TOP = .10, 4.02
NOSE = 3.44                                          # who comes as high as this gets a kiss
SPOT, SKIN, DARK = "#c9772a", "#ffcf57", "#5b3417"
BIRDS = ("#e6392e", "#2f8df0")


def oval(u, z, ru, rz, n=28, turn=0., a0=0., a1=TAU):
    c, s = math.cos(turn), math.sin(turn)
    return [(u + ru * math.cos(t) * c - rz * math.sin(t) * s, z + ru * math.cos(t) * s + rz * math.sin(t) * c) for t in np.linspace(a0, a1, n, endpoint=a1 - a0 < TAU - .01)]


def rounded(u0, u1, z0, z1, r, n=7):
    p = []
    for cu, cz, a in ((u1 - r, z1 - r, 0), (u0 + r, z1 - r, PI / 2), (u0 + r, z0 + r, PI), (u1 - r, z0 + r, PI * 1.5)):
        p += [(cu + r * math.cos(a + t), cz + r * math.sin(a + t)) for t in np.linspace(0, PI / 2, n)]
    return p


def neck(z):
    """left and right edge of the neck at a height: broad at the shoulders, a soft bend."""
    t = min(1., max(0., (z - .75) / 2.5)); mid = -.02 + .035 * math.sin(t * PI * 1.6); w = .235 - .125 * t ** .7
    return mid - w, mid + w


def panel(P, k):
    layer = [0.]

    def flat(poly, col, th=.010, up=None, mat="Satin"):
        """one cut-out on top of the last ones"""
        d = layer[0] + (.006 if up is None else up); y = Y - d - th / 2
        with k.at(0, y, 0, PI / 2):
            k.plate([(-(X - u), z) for u, z in poly], th, mat, col, b=.0025)
        return d

    k.box(X - HALF - .035, X + HALF + .035, Y - .030, Y + .02, LOW - .035, TOP + .035, "Wood", OAK, .008, rnd=True)
    layer[0] = .030
    flat(rounded(-HALF, HALF, LOW, TOP, .05), "#bfe7f2", .006, 0.)
    layer[0] = .037
    flat(oval(.33, 3.72, .15, .15, 40), "#ffe27a", .006); flat(oval(.33, 3.72, .105, .105, 40), "#ffd23e", .010)
    for u, z, s in ((-.36, 3.80, 1.), (.36, 2.55, .85), (-.38, 1.95, .7)):              # clouds
        for du, dz, r in ((-.085, 0, .055), (0, .03, .075), (.085, 0, .055)):
            flat(oval(u + du * s, z + dz * s, r * s, r * s, 26), "#ffffff", .006 + .001 * (du == 0))
    flat([(-HALF, LOW)] + [(u, .52 + .09 * math.sin(u * 5 + 1.)) for u in np.linspace(-HALF, HALF, 15)] + [(HALF, LOW)], "#8fd06a", .006)
    layer[0] = .044
    flat([(-HALF, LOW)] + [(u, .30 + .06 * math.sin(u * 7 + 3.)) for u in np.linspace(-HALF, HALF, 15)] + [(HALF, LOW)], "#5fb84a", .018)
    # the ladder of notches on both sides: small ones, and a broad one every half metre in the colours of the rainbow
    rain = ("#e6392e", "#ff8a1f", "#ffc928", "#5fbf3f", "#18b3a6", "#2f8df0", "#7a55d8")
    layer[0] = .037
    for i in range(5, 37):
        z = i * .1; big = i % 5 == 0; w = .15 if big else .07; c = rain[(i // 5 - 1) % 7]
        for s in (-1, 1):
            u0, u1 = sorted((s * HALF, s * (HALF - w)))
            flat([(u0, z - .011 - .006 * big), (u1, z - .011 - .006 * big), (u1, z + .011 + .006 * big), (u0, z + .011 + .006 * big)], c if big else "#ffffff", .008)
    # ---- the giraffe: legs behind the grass, body, neck
    layer[0] = .040
    for u in (-.25, -.14, .10, .21):
        flat([(u - .045, .16), (u + .045, .16), (u + .05, .85), (u - .05, .85)], shade(SKIN, .86 if u in (-.14, .21) else 1.), .012 if u in (-.14, .21) else .018)
    flat(oval(-.02, .84, .33, .235, 40), SKIN, .024)
    zs = np.linspace(.75, 3.3, 24)
    flat([(neck(z)[1], z) for z in zs] + [(neck(z)[0], z) for z in zs[::-1]], SKIN, .026)
    flat([(neck(z)[0] - .028 - .012 * (i % 2), z) for i, z in enumerate(np.linspace(1.15, 3.2, 40))] + [(neck(z)[0] + .02, z) for z in np.linspace(3.2, 1.15, 12)], DARK, .020)      # mane
    # tail
    flat([(.27, .93), (.31, .95), (.40, .70), (.375, .68)], SKIN, .014); flat(oval(.392, .655, .03, .055, 16, .3), DARK, .018)
    # spots: they lie on the neck like tiles, never over its edge
    g = np.random.default_rng(12); layer[0] = .066
    z = .92; n = 0
    while z < 3.12:
        a, b = neck(z); w = b - a; two = w > .30
        for q in ((.30, .72) if two else (.5 + .12 * (-1) ** n,)):
            r = w * (.17 if two else .27); u = a + w * q; m = 6
            flat([(u + r * g.uniform(.85, 1.1) * math.cos(t), z + .02 * (q > .5) * two + r * g.uniform(.95, 1.25) * math.sin(t)) for t in np.linspace(0, TAU, m, endpoint=False) + g.uniform(0, .5)], SPOT, .006)
        z += .155 if two else .165; n += 1
    for u, z, r in ((-.24, .84, .055), (-.12, .74, .05), (.02, .70, .055), (.15, .75, .05), (.235, .87, .045)):
        flat([(u + r * math.cos(t), z + r * 1.05 * math.sin(t)) for t in np.linspace(0, TAU, 6, endpoint=False) + g.uniform(0, .5)], SPOT, .006, .005)
    # ---- the head, looking down at him
    hz = 3.44; layer[0] = .060
    for s in (-1, 1):                                                                    # ears, horns
        flat(oval(s * .205, hz + .115, .105, .045, 24, s * .28), SKIN, .012); flat(oval(s * .205, hz + .115, .070, .025, 24, s * .28), "#ffb3a0", .016)
        flat([(s * .055 - .017, hz + .15), (s * .055 + .017, hz + .15), (s * .068 + .014, hz + .29), (s * .068 - .014, hz + .29)], shade(SKIN, .9), .014); flat(oval(s * .068, hz + .30, .034, .034, 22), DARK, .020)
    flat(oval(0, hz + .06, .150, .150, 40), SKIN, .024)
    flat(oval(0, hz - .085, .168, .118, 40), "#ffe6b0", .032)                              # the soft nose
    layer[0] = .092
    for s in (-1, 1):
        flat(oval(s * .066, hz - .055, .014, .020, 16), DARK, .005, 0.)
        flat(oval(s * .118, hz - .100, .034, .024, 20), "#ffab97", .004, 0.)
        layer[0] = .086
        flat(oval(s * .077, hz + .078, .040, .052, 28), "#ffffff", .006, 0.); flat(oval(s * .072, hz + .070, .027, .036, 24), "#20160f", .010, 0.); flat(oval(s * .064, hz + .086, .010, .012, 14), "#ffffff", .013, 0.)
        layer[0] = .092
    m = [(u, hz - .115 - .042 * math.cos(u / .085 * PI / 2)) for u in np.linspace(-.085, .085, 13)]
    k.tube([(X - u, Y - .098, z) for u, z in m], .0075, "Satin", DARK, 8)


def bird(k, col):
    """A round little bird on its feet at the origin; it looks at whoever stands before the wall (-y)."""
    k.ball(0, 0, .075, .078, .070, .075, mat="Satin", col=col, n=28, m=18)
    k.ball(0, -.030, .062, .056, .050, .052, mat="Satin", col="#fff3de", n=24, m=14)
    for s in (-1, 1):
        k.ball(s * .029, -.062, .098, .016, .012, .019, mat="Gloss", col="#1b1714", n=16, m=10); k.ball(s * .025, -.072, .105, .005, .004, .006, mat="Satin", col="#ffffff", n=8, m=6)
        k.ball(s * .076, .004, .070, .016, .044, .040, mat="Satin", col=shade(col, .78), n=18, m=10, pitch=.0)
        k.tube([(s * .022, -.01, .010), (s * .022, -.045, .004)], .006, "Satin", "#ff9d2e", 8)
    k.lathe([(0, .034), (.010, .018), (.017, 0)], "Satin", "#ff9d2e", 14, 40) if 0 else k.ball(0, -.080, .080, .016, .024, .011, mat="Satin", col="#ff9d2e", n=14, m=8)
    k.ball(0, .082, .078, .024, .050, .010, mat="Satin", col=shade(col, .78), n=14, m=8, pitch=.0)
    for a in (-.5, 0, .5):
        k.tube([(0, 0, .145), (.030 * math.sin(a), .004, .178 - .006 * abs(a))], .006, "Satin", shade(col, .85), 8)


def build(P, k):
    panel(P, k)
    for i, c in enumerate(BIRDS):
        bird(P.part("Meetvogel%d" % i), c)
    P.nook("giraf", X, Y - .85, 0., 90, 1.3)
