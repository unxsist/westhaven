"""Baking in the kitchen: a toy of an oven on the island, a bowl with a whisk, and five cakes to surprise him."""
import math
import numpy as np
from kit import lin, mix, shade, circle, put
from plan import *

PI = math.pi
OX, OY, OZ = 3.45, -15.62, .93                                              # the oven on the island: middle of its foot
STANDS = [(1.95 + i * .82, -14.93) for i in range(5)]                        # where the cakes stay
PINK, MINT, CREAM, CHOC = "#ff9cc6", "#8fe0c4", "#fff3dc", "#5b3420"


def oven(P, k):
    """Round and red, with a big window; its door is a part of its own."""
    w, d, h, t = .84, .62, .60, .05; c = "#e23b2e"
    with k.at(OX, OY, OZ, -PI / 2):                                         # local +x looks at him (north)
        for y in (-w / 2 + t / 2, w / 2 - t / 2):
            k.cbox(0, y, .05 + h / 2, d, t, h, "Gloss", c, .03, rnd=False)
        k.cbox(0, 0, .05 + h - t / 2, d, w, t, "Gloss", c, .03, rnd=False); k.cbox(0, 0, .05 + t / 2, d, w, t, "Gloss", c, .02, rnd=False); k.cbox(-d / 2 + .02, 0, .05 + h / 2, .03, w - .06, h - .06, "Gloss", c, .005, rnd=False)
        k.box(-d / 2 + .036, -d / 2 + .04, -w / 2 + t, w / 2 - t, .10, h, "Lamp", (.55, .20, .05), 0)                       # glows inside
        for y in (-w / 2 + t + .002, w / 2 - t - .002):
            k.box(-d / 2 + .04, d / 2 - .03, y - .002, y + .002, .1, h, "Plain", "#7a2a16", 0)
        k.box(-d / 2 + .04, d / 2 - .03, -w / 2 + t, w / 2 - t, .1, .104, "Metal", "#30343a", 0)
        for y in np.linspace(-.3, .3, 9):
            k.rod((-d / 2 + .05, y, .17), (d / 2 - .06, y, .17), .004, "Chrome", STEEL, 6)
        for x in (-.22, .22):
            for y in (-.33, .33):
                k.lathe([(.035, 0), (.045, .05), (0, .05)], "Metal", "#d9b45a", 14, x=x, y=y)
        k.cbox(0, 0, h + .11, .26, .5, .12, "Gloss", "#ffc928", .04, rnd=False)                                              # the clock hood
        for i, y in enumerate((-.17, .17)):
            with k.at(.14, y, h + .11, 0, pitch=PI / 2):
                k.lathe([(0, .012), (.03, .012), (.034, .0), (0, 0)][::-1], "Gloss", (SEA, "#53b848")[i], 18)
        k.ball(.135, 0, h + .11, .012, .05, .05, "Lamp", (1., .93, .75), 20, 12); k.rod((.148, 0, h + .11), (.148, .0, h + .148), .004, "Plain", "#23262b", 6); k.rod((.148, 0, h + .11), (.148, .025, h + .10), .004, "Plain", "#23262b", 6)
        k.lathe([(.05, 0), (.04, .1), (.06, .16), (.045, .17), (0, .15)], "Metal", "#d9b45a", 18, x=-.12, y=.2, z=h + .16)       # chimney
    m = P.part("BakDeur")                                                    # hinge at the bottom, local +x outside, up +z
    W, H = w - .10, h - .08
    for y in (-W / 2 + .05, W / 2 - .05):
        m.cbox(.0, y, H / 2, .045, .10, H, "Gloss", "#ffc928", .012, rnd=False)
    for z in (.05, H - .05):
        m.cbox(.0, 0, z, .045, W, .10, "Gloss", "#ffc928", .012, rnd=False)
    m.rod((.055, -.22, H - .05), (.055, .22, H - .05), .012, "Chrome", STEEL, 12); [m.rod((.02, y, H - .05), (.055, y, H - .05), .009, "Chrome", STEEL, 8) for y in (-.2, .2)]
    P.nook("bakken", OX, -16.62, 0, 90., 1.5); P.nook("pannenkoek", 1.83, -16.62, 0, 90., 1.2)


def tools(P):
    k = P.part("BakKom")
    k.lathe([(0, 0), (.07, 0), (.10, .02), (.155, .10), (.17, .16), (.178, .165), (.172, .172), (.16, .165), (.145, .10), (.09, .035), (0, .025)], "Gloss", "#2f7fd6", 40, 40)
    k.lathe([(.156, .115), (.08, .125), (0, .13)], "Satin", "#f7dfa2", 32); k.lathe([(.1735, .12), (.1755, .13), (.1735, .14)], "Gloss", "#ffffff", 40)
    k = P.part("BakGarde")
    for i in range(5):
        a = PI * i / 5; k.tube([(.045 * math.sin(t) * math.cos(a), .045 * math.sin(t) * math.sin(a), .10 - .10 * math.cos(t)) for t in np.linspace(.0, PI, 13)], .0026, "Chrome", STEEL, 6)
    k.rod((0, 0, .19), (0, 0, .26), .008, "Chrome", STEEL, 10); k.rod((0, 0, .25), (0, 0, .42), .016, "Gloss", RED, 14)
    k = P.part("BakVorm")                                                   # the tin with batter that rises
    k.lathe([(0, 0), (.15, 0), (.165, .07), (.172, .072), (.158, .064), (.145, .004), (0, .004)], "Chrome", "#c9ced2", 36, 40)
    k = P.part("BakDeeg"); k.lathe([(.160, .0), (.158, .04), (.13, .075), (.07, .092), (0, .096)], "Satin", "#e9b765", 32, 60)
    k = P.part("Taartstandaard"); k.lathe([(.11, 0), (.035, .02), (.028, .10), (.20, .112), (.205, .128), (0, .128)], "Gloss", "#ffffff", 40, 50)
    k.lathe([(.206, .114), (.212, .121), (.206, .128)], "Gloss", "#ff9cc6", 40)


def tier(k, z, r, h, col, ice, drip=True, seed=1, mat="Satin"):
    g = np.random.default_rng(seed)
    k.lathe([(0, z), (r, z), (r, z + h * .30), (r * 1.004, z + h * .31), (r * 1.004, z + h * .39), (r, z + h * .40), (r, z + h - .012), (r - .012, z + h), (0, z + h)], mat, col, 48, 30)
    k.lathe([(r * 1.006, z + h * .31), (r * 1.012, z + h * .35), (r * 1.006, z + h * .39)], "Satin", "#fff8ea", 48)
    if drip:
        k.lathe([(r + .005, z + h - .02), (r + .009, z + h - .006), (r - .008, z + h + .010), (0, z + h + .012)], "Gloss", ice, 48, 60)
        n = int(r * 2 * PI / .042)
        for i in range(n):
            a = math.tau * i / n; l = g.uniform(.02, h * .62); k.tube([(( r + .004) * math.cos(a), (r + .004) * math.sin(a), z + h - .004), ((r + .006) * math.cos(a), (r + .006) * math.sin(a), z + h - l * .6), ((r + .006) * math.cos(a), (r + .006) * math.sin(a), z + h - l)], [.013, .011, .013], "Gloss", ice, 8)
    return z + h


def dots(k, z, r, n, rad, cols, seed=2, mat="Gloss"):
    g = np.random.default_rng(seed)
    for i in range(n):
        a, q = g.uniform(0, math.tau), r * math.sqrt(g.uniform(0, 1)); k.ball(q * math.cos(a), q * math.sin(a), z, rad, None, rad * .8, mat, cols[i % len(cols)], 8, 5)


def cream(k, x, y, z, r=.022, col="#fffaf0"):
    k.lathe([(r, 0), (r * 1.05, r * .4), (r * .75, r * .8), (r * .8, r * 1.0), (r * .45, r * 1.5), (0, r * 2.1)], "Satin", col, 14, 60, x, y, z)


def cakes(P):
    # strawberries and cream
    k = P.part("Taart1"); z = tier(k, 0, .155, .13, "#f6d79a", "#ffd1e2", seed=1)
    for i in range(8):
        a = math.tau * i / 8; x, y = .115 * math.cos(a), .115 * math.sin(a); cream(k, x, y, z + .008, .027)
        k.lathe([(0, -.002), (.017, .006), (.020, .018), (.012, .036), (0, .044)], "Gloss", "#e5262c", 14, 60, x, y, z + .045); k.lathe([(.013, .0), (.004, .006), (0, .004)], "Satin", "#3f9a3a", 6, x=x, y=y, z=z + .046)
    k.ball(0, 0, z + .03, .036, mat="Gloss", col="#e5262c", n=18, m=12); cream(k, 0, 0, z + .0, .05)
    # a racing car on chocolate
    k = P.part("Taart2"); z = tier(k, 0, .16, .12, CHOC, "#3a2015", seed=2); k.lathe([(.12, z + .013), (.075, z + .013)][::-1], "Satin", "#8d949c", 40)
    for i in range(12):
        a = math.tau * i / 12; k.cbox(.098 * math.cos(a), .098 * math.sin(a), z + .0145, .02, .004, .002, "Satin", "#ffffff", 0, yaw=a + PI / 2)
    with k.at(0, -.098, z + .014, 0):
        k.cbox(0, 0, .022, .12, .055, .022, "Gloss", RED, .009); k.cbox(-.008, 0, .042, .055, .045, .022, "Gloss", "#bfe4f7", .009)
        for x in (-.036, .038):
            for y in (-.028, .028):
                with k.at(x, y, .014, 0, roll=PI / 2):
                    k.lathe([(0, -.006), (.014, -.006), (.014, .006), (0, .006)], "Gloss", "#16181c", 14)
    k.rod((0, 0, z), (0, 0, z + .15), .004, "Wood", OAK, 6)
    for i in range(4):
        for j in range(3):
            k.box(.004 + i * .022, .004 + (i + 1) * .022, -.001, .001, z + .085 + j * .022, z + .085 + (j + 1) * .022, "Satin", "#ffffff" if (i + j) % 2 else "#16181c", 0)
    # the rainbow, three storeys high
    k = P.part("Taart3"); z = 0
    for i, (r, c, ic) in enumerate(((.165, "#8fd0f2", "#ffffff"), (.12, "#ff9cc6", "#fff2a8"), (.078, "#c3a2f0", "#8fe0c4"))):
        z = tier(k, z, r, .10, c, ic, seed=3 + i); dots(k, z + .012, r * .95, 26 - i * 6, .006, ("#ff5a4a", "#ffc928", "#53b848", "#2f7fd6", "#8a55cc"), i)
    for i, c in enumerate(("#e8402f", "#f5821f", "#ffcf2e", "#53b848", "#2f7fd6", "#8a55cc")):
        r = .085 - i * .010; k.tube([(r * math.cos(a), 0, z + .01 + r * math.sin(a)) for a in np.linspace(0, PI, 21)], .0056, "Gloss", c, 8)
    for x in (-.065, .065):
        [k.ball(x + dx, 0, z + .018 + dz, .02, mat="Satin", col="#ffffff", n=12, m=8) for dx, dz in ((-.015, 0), (.015, 0), (0, .012))]
    # a green dinosaur
    k = P.part("Taart4"); z = tier(k, 0, .16, .11, "#7a4a2a", "#7ecb54", seed=6); c = "#53b848"
    k.ball(0, 0, z + .055, .075, .06, .055, "Satin", c, 24, 14); k.ball(.075, 0, z + .125, .042, .036, .034, "Satin", c, 20, 12); k.tube([(.045, 0, z + .08), (.066, 0, z + .115)], [.034, .028], "Satin", c, 14); k.tube([(-.05, 0, z + .05), (-.11, .01, z + .03), (-.145, .03, z + .045)], [.036, .02, .006], "Satin", c, 12)
    for s in (-1, 1):
        k.ball(.092, s * .022, z + .143, .011, mat="Gloss", col="#ffffff", n=12, m=8); k.ball(.100, s * .023, z + .144, .006, mat="Gloss", col="#14181f", n=8, m=6); k.ball(.02, s * .05, z + .02, .022, .02, .024, "Satin", c, 12, 8); k.ball(-.04, s * .05, z + .02, .022, .02, .024, "Satin", c, 12, 8)
    for i in range(6):
        k.lathe([(.013, 0), (0, .026)], "Gloss", "#ff8a2a", 5, x=.045 - i * .028, z=z + .104 - abs(i - 1.5) * .007)
    # a rocket on the moon
    k = P.part("Taart5"); z = tier(k, 0, .16, .11, "#2d3f86", "#e9edf4", seed=8); dots(k, .06, .0, 1, .001, ("#ffffff",))
    g = np.random.default_rng(4)
    for i in range(22):
        a = g.uniform(0, math.tau); k.ball(.161 * math.cos(a), .161 * math.sin(a), g.uniform(.015, .05), .006, mat="Neon", col="#ffe27a", n=6, m=4)
    for a, r, q in ((.6, .1, .022), (2.4, .11, .018), (4.2, .1, .026)):
        k.lathe([(q * .7, .0125), (q, .017), (q * 1.25, .0125)], "Satin", "#cfd6e2", 16, x=r * math.cos(a), y=r * math.sin(a), z=z)
    k.lathe([(.022, .02), (.034, .06), (.034, .11), (.02, .16), (0, .19)], "Gloss", "#ffffff", 24, 40, z=z); k.lathe([(.0215, .155), (0, .192)], "Gloss", RED, 20, z=z + .0008); k.ball(.033, 0, z + .105, .006, .014, .014, "Gloss", "#3fa9e8", 14, 8)
    for i in range(3):
        a = math.tau * i / 3 + .5; k.tube([(.028 * math.cos(a), .028 * math.sin(a), z + .06), (.052 * math.cos(a), .052 * math.sin(a), z + .035), (.055 * math.cos(a), .055 * math.sin(a), z + .012)], [.009, .010, .007], "Gloss", RED, 8)
    k.lathe([(.02, .02), (.024, .012), (0, -.0)], "Neon", ORANGE, 16, z=z + .012)


def build(P, k):
    oven(P, k); tools(P); cakes(P)
