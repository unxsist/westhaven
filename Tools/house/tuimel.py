"""The penguin that always gets up again, and the pillow (IslandKussenShow.cpp). The penguin stands on its origin and looks along +x; its round foot is a ball of
.40 (IslandKussen.h). The pillow lies about its origin, long along x."""
import math
import numpy as np
from kit import lin, shade, spline
from plan import *

PI = math.pi
BLUE, SNOW, BEAK = "#1f3f7a", "#fbf8f2", "#ff9420"


def penguin(k):
    prof = [(0, 0), (.16, .034), (.28, .115), (.365, .24), (.40, .40), (.385, .55), (.345, .70), (.305, .82), (.285, .90), (.275, .98), (.235, 1.08), (.15, 1.165), (.06, 1.20), (0, 1.205)]
    p = spline([(r, 0, z) for r, z in prof], 4); k.lathe([(max(0., float(q[0])), float(q[2])) for q in p], "Gloss", BLUE, 52, 60)
    # belly and face, a skin of its own just over the body
    k.ball(.075, 0, .47, .348, .315, .375, mat="Gloss", col=SNOW, n=36, m=22); k.ball(.085, 0, 1.005, .205, .20, .145, mat="Gloss", col=SNOW, n=30, m=16)
    k.ball(.31, 0, .965, .105, .075, .042, mat="Gloss", col=BEAK, n=20, m=11, pitch=.06); k.ball(.30, 0, .935, .08, .058, .026, mat="Gloss", col=shade(BEAK, .8), n=18, m=9, pitch=-.12)
    for s in (-1, 1):
        k.ball(.262, s * .088, 1.055, .030, .034, .048, mat="Gloss", col="#15181c", n=18, m=11); k.ball(.288, s * .080, 1.075, .009, .011, .013, mat="Satin", col="#ffffff", n=9, m=6)
        k.ball(.235, s * .155, .975, .026, .036, .024, mat="Gloss", col="#ff9ab8", n=14, m=8)
        k.ball(-.02, s * .385, .56, .105, .040, .235, mat="Gloss", col=shade(BLUE, .9), n=22, m=12, roll=s * .34)                          # wings
        k.ball(.27, s * .155, .085, .135, .085, .040, mat="Gloss", col=BEAK, n=20, m=9, yaw=s * .25, pitch=.30)                       # feet, painted on its foot
    # a red scarf with one end blown over his shoulder, and a woollen hat with a bobble
    k.tube([(.292 * math.cos(a), .292 * math.sin(a), .845 + .012 * math.sin(3 * a)) for a in np.linspace(0, math.tau, 41)[:-1]], .046, "Fabric", RED, 12, closed=True)
    k.tube(spline([(.20, .21, .83), (.27, .27, .74), (.31, .29, .62), (.33, .27, .52)], 5), .040, "Fabric", RED, 10)
    for i in range(3): k.ball(.317 + .006 * i, .283 - .006 * i, .60 - .045 * i, .045, .045, .010, mat="Fabric", col=SNOW, n=14, m=6)
    k.lathe([(.246, 1.075), (.262, 1.10), (.252, 1.135), (.243, 1.14), (.215, 1.215), (.14, 1.29), (.05, 1.325), (0, 1.33)], "Fabric", SUN, 36, 60); k.lathe([(.250, 1.070), (.270, 1.10), (.258, 1.145)], "Fabric", SNOW, 36, 60)
    k.ball(0, 0, 1.365, .062, mat="Fabric", col=RED, n=18, m=12)


def pillow(k):
    k.cushion(0, 0, 0, .66, .46, .13, "Fabric", "#f7fbff", r=.055, puff=.062, piping="#3aa0f0")
    g = np.random.default_rng(3)
    for s in (-1, 1):
        for x, y, r in ((-.17, .07, .05), (.02, -.08, .062), (.19, .06, .046), (-.05, .14, .032), (-.21, -.12, .034), (.16, -.14, .036)):
            z = .062 + .058 * (1 - (x / .33) ** 2) * (1 - (y / .23) ** 2); k.ball(x, y * s, s * z, r, r, .010, mat="Fabric", col=("#3aa0f0", SUN, RED)[int(g.integers(3))], n=16, m=6)


def build(P):
    penguin(P.part("Tuimel")); pillow(P.part("Kussen"))
