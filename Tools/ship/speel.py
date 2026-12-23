"""The arcade on the west side of the promenade (IslandSpeel.cpp, IslandSpeelShow.cpp) and his own cabin with a window in the ship's side.
The arcade: a floor of 6 x 6 tiles of light, two machines with a claw, a photo booth, a tower of light that fills up with every catch.
What moves is modelled around its own origin: the light animals and tiles (z 0, flat), the claw, eight cuddly toys (they sit on z 0 and look along +x)."""
import math
import numpy as np
import atlas
import hutkunst
import koor
import layout as L
from kit import *

Z = L.Z_PROM
H = L.Z_SHOP
NIGHT, VIOLET, TEAL, HOT, SUN = "#1a1c4e", "#5b2fa8", "#19c7d8", "#ff4fa0", "#ffd23a"
RAIN = ["#ff3b3b", "#ff9a1f", "#ffe02e", "#3fdc5a", "#25b7ff", "#7a5cff", "#ff62c6"]
FX, FY, TILE, SIDE = -14.6, -17.8, 1.05, 6                       # as in IslandSpeel.h
BOX, HEAP, RAIL = -19.62, 1.02, 2.02
DONE = {"crate", "claw", "booth", "lighttower", "bunk", "seat", "wardrobe", "desk", "scope", "cabinet", "prizewall"}


def egg(p, at, r, mat="fabric", col="#ffffff", seg=16, rows=9, R=None):
    """A ball with three different radii."""
    q = Part()
    q.ball((0, 0, 0), 1.0, mat, col, seg, rows)
    M = np.diag(np.asarray(r, float))
    p.put(q, [at], R=M if R is None else R @ M)


def star(r, r2, n=5, turn=PI / 2):
    a = turn + np.arange(2 * n) * PI / n
    q = np.where(np.arange(2 * n) % 2 == 0, r, r2)
    return np.column_stack([q * np.cos(a), q * np.sin(a)])


def neon(t, path, col, r=.022, loop=False):
    t.pipe(path, r, "lamp", rgb(col), 8, loop)


# ================================================================== what lies on the floor
def animals(parts):
    """Drawn in light, looking along +x, about a metre long: a pale rim, a bright body."""
    def flat(name, shapes):
        p = parts[name]
        for i, (o, c) in enumerate(shapes):
            o = np.array(o, float)
            p.plate(o if area(o) > 0 else o[::-1], (), .004 + .003 * i, 0, "lamp", rgb(c))

    def oval(x, y, a, b, n=28, turn=0.):
        t = np.arange(n) * 2 * PI / n
        q = np.column_stack([a * np.cos(t), b * np.sin(t)])
        c, s = math.cos(turn), math.sin(turn)
        return q @ np.array([[c, s], [-s, c]]) + [x, y]
    eye = lambda x, y, r=.05: [(oval(x, y, r, r, 14), "#ffffff"), (oval(x + r * .25, y, r * .55, r * .55, 10), "#101a40")]
    t = np.linspace(-.5 * PI * .80, .5 * PI * .80, 13)
    tail = lambda k: [(-.26 * 1, 0), (-.52 - .04 * k, .26 + .04 * k), (-.44, 0), (-.52 - .04 * k, -.26 - .04 * k)]
    flat("Licht0", [(oval(.06, 0, .40, .245), "#ffffff"), (tail(1), "#ffffff"), (oval(.06, 0, .355, .20), "#ff8a1f"), (tail(-.6), "#ff8a1f"),
                    (oval(-.02, 0, .035, .17), "#fff2c8"), (oval(.10, 0, .035, .19), "#fff2c8"), *eye(.27, .09), *eye(.27, -.09)])
    legs = [(oval(-.02 + .10 * k, s * .30, .035, .15, 12, .25 * k * s), "#ff5a4a") for k in (-1, 0, 1) for s in (-1, 1)]
    claw = [(oval(.30, s * .30, .13, .085, 16, s * .7), "#ffffff") for s in (-1, 1)] + [(oval(.30, s * .30, .10, .058, 16, s * .7), "#ff5a4a") for s in (-1, 1)]
    flat("Licht1", [*legs, *claw, (oval(0, 0, .24, .33), "#ffffff"), (oval(0, 0, .20, .285), "#ff3b30"), *eye(.13, .11, .055), *eye(.13, -.11, .055), (oval(-.06, .12, .03, .04), "#ffc0a8"), (oval(-.08, -.10, .035, .045), "#ffc0a8")])
    arm = [(oval(-.33 - .05 * (k % 2), -.15 + .075 * k, .20, .026, 14, (k - 2) * -.16), "#c88cff") for k in range(5)]
    flat("Licht2", [*arm, (oval(.10, 0, .30, .195), "#ffffff"), (oval(.10, 0, .26, .155), "#a04dff"), ([(.18, .10), (.30, .26), (.40, .02)], "#c88cff"), ([(.18, -.10), (.40, -.02), (.30, -.26)], "#c88cff"), *eye(-.03, .085, .05), *eye(-.03, -.085, .05)])
    flat("Licht3", [(star(.46, .22), "#ffffff"), (star(.39, .185), "#ffd21f"), *eye(.06, .085, .048), *eye(.06, -.085, .048), (oval(-.08, 0, .03, .07), "#c8620a")])
    feet = [(oval(x, s * .27, .12, .07, 14, s * .6 * (1 if x > 0 else -1)), "#7be36a") for x in (.20, -.22) for s in (-1, 1)]
    flat("Licht4", [*feet, (oval(.40, 0, .13, .105), "#7be36a"), (oval(0, 0, .33, .28), "#ffffff"), (oval(0, 0, .285, .235), "#1fae5a"), (star(.13, .115, 3, 0), "#bff2a0"),
                    *[(oval(.185 * math.cos(a), .155 * math.sin(a), .055, .045, 10), "#bff2a0") for a in np.arange(6) * PI / 3 + PI / 6], *eye(.43, .05, .032), *eye(.43, -.05, .032)])
    for k, c in enumerate(RAIN):
        p = parts["Tegel%d" % k]
        w = TILE / 2 - .045
        p.plate(rrect(-w, w, -w, w, .07, 4), (), 0, 0, "glowpaint", rgb(c, .62))
        p.plate(rrect(-w * .72, w * .72, -w * .72, w * .72, .10, 4), (), .002, 0, "glowpaint", rgb(tuple(.45 + .55 * v for v in rgb(c)[:3]), .80))


# ================================================================== eight friends to win
def toys(parts):
    eyes = lambda p, x, y, z, r=.013: [p.ball((x, s * y, z), r, "gloss", "#16181f", 8, 6) or p.ball((x + r * .62, s * y - .003, z + r * .5), r * .36, "lamp", rgb("#ffffff"), 5, 4) for s in (-1, 1)]
    p = parts["Knuffel0"]                                                    # a dinosaur
    G, B = "#4fc24a", "#d8f3a0"
    egg(p, (0, 0, .085), (.075, .07, .085), "fabric", G); egg(p, (.03, 0, .08), (.055, .052, .068), "fabric", B)
    egg(p, (.03, 0, .195), (.062, .055, .052), "fabric", G); egg(p, (.075, 0, .18), (.045, .044, .032), "fabric", B)
    p.sweep([(-.05, 0, .06), (-.12, 0, .035), (-.18, 0, .05)], circle(0, 0, .042, 10), "fabric", G, scale=[1, .7, .15])
    for k, (x, z) in enumerate(((-.01, .25), (-.045, .215), (-.066, .165), (-.076, .115), (-.10, .075))):
        p.cyl((x, 0, z - .012), (x - .018, 0, z + .024), .017, "fabric", "#ff9a1f", 5, r2=.002)
    for s in (-1, 1):
        egg(p, (.05, s * .05, .022), (.042, .026, .022), "fabric", G); egg(p, (.07, s * .055, .115), (.028, .013, .014), "fabric", G)
    eyes(p, .068, .036, .222)
    p = parts["Knuffel1"]                                                    # a shark that sits up
    S = "#5a9bd8"
    p.sweep([(-.045, 0, .0), (-.01, 0, .06), (.0, 0, .13), (.02, 0, .20), (.035, 0, .265)], circle(0, 0, .072, 14), "fabric", S, scale=[.75, 1.05, 1.1, .92, .10])
    egg(p, (.036, 0, .10), (.05, .055, .095), "fabric", "#f4f8fb")
    p.sheet([[(-.045, .0, .19), (-.03, .0, .13)], [(-.13, .0, .20), (-.075, .0, .125)]], "fabric", S, two=True)
    for s in (-1, 1):
        p.sheet([[(.02, s * .06, .13), (.0, s * .06, .08)], [(.035, s * .145, .085), (.005, s * .125, .055)]], "fabric", S, two=True)
        p.sheet([[(-.05, 0, .03), (-.05, 0, .0)], [(-.12, s * .085, .03), (-.10, s * .06, .005)]], "fabric", S, two=True)
    eyes(p, .070, .042, .205, .014)
    p.pipe([(.082, -.034, .158), (.093, -.016, .148), (.095, .016, .148), (.082, .034, .158)], .0045, "gloss", "#b0303a", 5)
    p = parts["Knuffel2"]                                                    # an octopus with a small hat
    O = "#ff7a3a"
    egg(p, (0, 0, .15), (.085, .085, .088), "fabric", O)
    for k in range(8):
        a = k * PI / 4 + .2; c, s = math.cos(a), math.sin(a)
        p.sweep(curve([(.05 * c, .05 * s, .09), (.095 * c, .095 * s, .035), (.135 * c, .135 * s, .018), (.15 * c, .15 * s, .045)], 4), circle(0, 0, .021, 8), "fabric", O if k % 2 else "#ff9a5a", scale=np.linspace(1, .45, len(curve([(0, 0, 0), (1, 0, 0), (2, 0, 0), (3, 0, 0)], 4))))
    eyes(p, .078, .032, .165, .016); p.pipe([(.082, -.018, .128), (.087, 0, .121), (.082, .018, .128)], .004, "gloss", "#7a2010", 5)
    p.lathe([(.0001, 0), (.055, 0), (.055, .006), (.034, .008), (.032, .05), (.0001, .052)], "fabric", "#2b57c8", 16, (0, .01, .229))
    p = parts["Knuffel3"]                                                    # a unicorn
    W_ = "#fdf6fb"
    egg(p, (-.02, 0, .085), (.085, .066, .07), "fabric", W_)
    p.sweep([(.03, 0, .11), (.055, 0, .165), (.068, 0, .205)], circle(0, 0, .042, 10), "fabric", W_)
    egg(p, (.09, 0, .21), (.066, .042, .042), "fabric", W_); egg(p, (.138, 0, .197), (.026, .032, .028), "fabric", "#ffd0e2")
    p.cyl((.085, 0, .245), (.105, 0, .325), .014, "gloss", "#ffd23a", 8, r2=.001)
    for s in (-1, 1):
        p.cyl((.052, s * .026, .240), (.046, s * .036, .275), .012, "fabric", W_, 6, r2=.002)
        egg(p, (.06, s * .045, .022), (.045, .024, .022), "fabric", W_); egg(p, (-.065, s * .05, .022), (.045, .024, .022), "fabric", W_)
        p.ball((.100, s * .045, .021), .018, "fabric", "#c58cf0", 8, 5)
    for k in range(6):
        p.ball((.050 - .016 * k, 0, .258 - .026 * k), .024, "fabric", RAIN[k], 8, 6); p.ball((-.10 - .012 * k, .0, .105 - .013 * k), .022 - .002 * k, "fabric", RAIN[(k + 2) % 7], 8, 5)
    eyes(p, .116, .036, .222, .011)
    p = parts["Knuffel4"]                                                    # a robot of cloth
    M = "#9fb4c8"
    p.box(-.055, .055, -.065, .065, .045, .145, "fabric", M, .02); p.box(-.045, .055, -.055, .055, .155, .245, "fabric", "#c8d6e4", .022)
    p.cyl((0, 0, .245), (0, 0, .275), .005, "steel", "#c0c8d0", 6); p.ball((0, 0, .285), .014, "lamp", rgb("#ff4a3a"), 8, 6)
    p.box(.052, .060, -.040, .040, .07, .125, "gloss", "#24304a", .004)
    for k, c in enumerate(("#ff4a3a", "#ffd23a", "#3fdc5a")):
        p.ball((.061, -.024 + .024 * k, .098), .008, "lamp", rgb(c), 8, 5)
    for s in (-1, 1):
        p.cyl((0, s * .062, .12), (.045, s * .105, .075), .016, "fabric", "#7f93a8", 8); p.ball((.05, s * .108, .068), .021, "fabric", "#ff9a1f", 8, 6)
        p.box(-.02, .055, s * .032 - .022, s * .032 + .022, 0, .045, "fabric", "#7f93a8", .012); p.ball((.055, s * .024, .208), .016, "lamp", rgb("#7fe8ff"), 10, 6)
    p.box(.054, .058, -.02, .02, .172, .180, "gloss", "#24304a", .001)
    import prom
    p = parts["Knuffel5"]                                                    # a bear
    prom.teddy(p, (0, 0, 0), .27, 0., "#c98a4e")
    p = parts["Knuffel6"]                                                    # a penguin
    K = "#26304a"
    egg(p, (0, 0, .11), (.075, .078, .11), "fabric", K); egg(p, (.028, 0, .10), (.055, .06, .09), "fabric", "#ffffff"); egg(p, (.010, 0, .215), (.060, .058, .052), "fabric", K)
    for s in (-1, 1):
        egg(p, (.040, s * .023, .212), (.028, .026, .03), "fabric", "#ffffff"); egg(p, (.0, s * .082, .115), (.026, .012, .058), "fabric", K); egg(p, (.05, s * .034, .012), (.045, .028, .012), "fabric", "#ff9a1f")
    p.cyl((.062, 0, .200), (.100, 0, .192), .016, "fabric", "#ff9a1f", 8, r2=.002); eyes(p, .063, .023, .220, .010)
    p.lathe([(.050, -.012), (.060, 0), (.050, .012)], "fabric", "#e2262c", 16, (.005, 0, .172)); p.box(.045, .058, .012, .036, .10, .17, "fabric", "#e2262c", .004)
    p = parts["Knuffel7"]                                                    # a dog
    D, E_ = "#e8b26a", "#8a5a30"
    egg(p, (0, 0, .09), (.07, .066, .088), "fabric", D); egg(p, (.030, 0, .085), (.05, .046, .066), "fabric", "#fff0d8")
    egg(p, (.02, 0, .20), (.066, .062, .056), "fabric", D); egg(p, (.078, 0, .185), (.036, .034, .028), "fabric", "#fff0d8"); p.ball((.110, 0, .196), .013, "gloss", "#1c1614", 8, 6)
    for s in (-1, 1):
        egg(p, (.005, s * .066, .195), (.028, .013, .052), "fabric", E_); egg(p, (.055, s * .048, .02), (.044, .026, .021), "fabric", D); egg(p, (.045, s * .05, .085), (.018, .018, .045), "fabric", D)
    p.sweep([(-.06, 0, .05), (-.10, 0, .08), (-.105, 0, .13)], circle(0, 0, .015, 8), "fabric", E_); eyes(p, .070, .028, .222)
    p.lathe([(.052, -.008), (.058, 0), (.052, .008)], "gloss", "#2f8fe8", 16, (.004, 0, .150)); p.ball((.060, 0, .142), .011, "steel", "#f2cf7a", 8, 5)


def curve(P, n):
    """Through the points, smoothly."""
    P = np.asarray(P, float); Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n:
            a, b, c, d = Q[i - 1:i + 3]
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])


# ================================================================== the claw
def claw(parts):
    p = parts["Grijpkar"]                                                    # rides under the roof of the box; the cable leaves it at z 0
    p.box(-.09, .09, -.07, .07, .015, .075, "gloss", "#ffd23a", .012); p.cyl((0, 0, -.004), (0, 0, .03), .035, "steel", "#c9ced4", 12)
    for s in (-1, 1):
        p.cyl((s * .07, -.085, .05), (s * .07, .085, .05), .016, "steel", "#8c949c", 10)
    p = parts["Grijpkabel"]                                                  # one metre down from z 0
    p.cyl((0, 0, -1), (0, 0, 0), .006, "steel", "#e8ecef", 6, caps=False)
    p = parts["Grijpkop"]
    p.lathe([(.0001, .07), (.022, .068), (.03, .045), (.055, .03), (.06, 0), (.05, -.022), (.0001, -.026)][::-1], "steel", "#dfe4e8", 20)
    p.lathe([(.0605, .004), (.0625, .014), (.0605, .024)], "lamp", rgb("#ff4fa0"), 20)
    p = parts["Grijpvinger"]                                                 # hinges at the origin, hangs down and curls inward (towards -x)
    p.sweep(curve([(0, 0, 0), (.045, 0, -.045), (.058, 0, -.115), (.030, 0, -.175), (-.004, 0, -.200)], 5), rrect(-.012, .012, -.006, .006, .004, 2), "steel", "#e9eef2")
    p.ball((0, 0, 0), .014, "steel", "#aab2ba", 8, 6); p.ball((-.004, 0, -.2), .011, "gloss", "#ff4fa0", 8, 6)


def machine(t, g, yc, col, k):
    """The box of one machine. He looks at it towards -x; deep is -x, his left is +y."""
    x0, x1, y0, y1 = BOX - .62, BOX + .54, yc - .66, yc + .66
    t.box(x0, x1, y0, y1, Z, Z + HEAP - .10, "gloss", col, .03)
    t.box(x0, x1, y0, y1, Z + RAIL + .10, Z + 2.46, "gloss", col, .04)
    for x in (x0 + .03, x1 - .03):
        for y in (y0 + .03, y1 - .03):
            t.box(x - .03, x + .03, y - .03, y + .03, Z + HEAP - .10, Z + RAIL + .10, "steel", "#f0f3f5", .008)
            t.cyl((x * 1.0 + (.032 if x > BOX else 0), y, Z + HEAP - .06), (x + (.032 if x > BOX else 0), y, Z + RAIL + .06), .009, "lamp", rgb(RAIN[(k * 3 + 5) % 7]), 6)
    for a, b in (((x1 - .02, y0 + .05), (x1 - .02, y1 - .05)), ((x0 + .05, y0 + .02), (x1 - .05, y0 + .02)), ((x0 + .05, y1 - .02), (x1 - .05, y1 - .02))):
        P = np.array([(*a, Z + HEAP - .1), (*b, Z + HEAP - .1), (*b, Z + RAIL + .1), (*a, Z + RAIL + .1)])
        g.add("glass", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb("#eaf6fb"))
    # inside: a back of stars, a floor of soft balls, the hole with its low wall of glass, light in the roof
    t.box(x0 + .02, x0 + .05, y0 + .05, y1 - .05, Z + HEAP - .1, Z + RAIL + .1, "glowpaint", rgb("#2a1f7a", .25), 0)
    rng = np.random.default_rng(k + 5)
    for _ in range(16):
        s = Part(); s.plate(star(rng.uniform(.03, .06), .02), (), 0, 0, "lamp", rgb(["#ffe9a0", "#ffffff", "#9fe8ff"][int(rng.integers(0, 3))]))
        t.merge(Part().put(s, [(x0 + .054, rng.uniform(y0 + .15, y1 - .15), Z + rng.uniform(HEAP + .3, RAIL))], R=np.array([[0, 0, 1.], [1, 0, 0], [0, 1, 0]])))
    t.box(x0 + .05, x1 - .04, y0 + .05, y1 - .05, Z + HEAP - .12, Z + HEAP - .05, "fabric", "#f3e6ff", .01)
    for i in range(130):
        u, v = rng.uniform(-.56, .56), rng.uniform(-.44, .50)
        if u < -.17 and v < -.10:
            continue
        t.ball((BOX - v, yc - u, Z + HEAP - .045), .034, "gloss", RAIN[i % 7] if i % 3 else "#ffffff", 8, 5)
    hx, hy = BOX + .28, yc + .37
    t.box(hx - .15, hx + .15, hy - .15, hy + .15, Z + HEAP - .048, Z + HEAP - .040, "paint", "#0c0d14", 0)
    for a, b in (((hx - .16, hy - .16), (hx - .16, hy + .2)), ((hx - .16, hy - .16), (hx + .2, hy - .16))):
        P = np.array([(*a, Z + HEAP - .05), (*b, Z + HEAP - .05), (*b, Z + HEAP + .16), (*a, Z + HEAP + .16)])
        g.add("glass", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb("#d8f4ff"))
        t.cyl((*a, Z + HEAP + .16), (*b, Z + HEAP + .16), .008, "lamp", rgb("#7fe8ff"), 6)
    for y in (yc - .3, yc + .3):
        t.box(BOX - .35, BOX + .35, y - .05, y + .05, Z + RAIL + .085, Z + RAIL + .098, "lamp", rgb("#fff4dc"), 0)
    for s in (-1, 1):
        t.cyl((x0 + .08, yc + s * .56, Z + RAIL + .05), (x1 - .08, yc + s * .56, Z + RAIL + .05), .012, "steel", "#c9ced4", 8)
    # in front: the sill with a stick and a big button, the hatch where it comes out, a drawing of a claw in neon on the roof
    t.box(x1 - .02, x1 + .24, yc - .48, yc + .48, Z + .80, Z + .90, "gloss", "#ffffff", .03)
    t.cyl((x1 + .12, yc - .12, Z + .90), (x1 + .12, yc - .12, Z + 1.02), .010, "steel", "#c9ced4", 8); t.ball((x1 + .12, yc - .12, Z + 1.045), .034, "gloss", "#e2262c", 12, 8)
    t.lathe([(.0001, .035), (.04, .030), (.052, .012), (.056, 0)][::-1], "lamp", rgb("#ffd23a"), 18, (x1 + .12, yc + .20, Z + .90)); t.lathe([(.075, 0), (.072, .014), (.056, .016)], "steel", "#dfe4e8", 18, (x1 + .12, yc + .20, Z + .90))
    t.box(x1 - .01, x1 + .02, hy - .22, hy + .17, Z + .18, Z + .60, "steel", "#dfe4e8", .01); t.box(x1 + .005, x1 + .028, hy - .18, hy + .13, Z + .22, Z + .56, "darkglass", "#141a28", .004)
    for j in range(9):                                                        # stripes on the belly
        t.box(x1 + .001, x1 + .006, y0 + .06 + j * .085, y0 + .10 + j * .085, Z + .12, Z + .74, "glowpaint", rgb(RAIN[j % 7], .35), 0)
    x = x1 + .02
    up = lambda pts: [(x, yc - a, Z + 2.28 + b) for a, b in pts]
    neon(t, up([(0, .13), (0, .05)]), "#ffffff", .012)
    for s in (-1, 1):
        neon(t, up([(0, .05), (s * .10, .03), (s * .12, -.05), (s * .04, -.11)]), "#ffd23a", .014)
    for j in range(12):
        t.ball((x1 + .012, y0 + .08 + j * (y1 - y0 - .16) / 11, Z + 2.42), .016, "lamp", rgb("#ffe9b0" if j % 2 else "#ff7ac0"), 8, 5)


# ================================================================== the booth
def booth(t, parts):
    x0, x1, y0, y1 = L.BOOTH
    y0 = L.ARCADE[2]
    top = Z + 2.35
    col = "#ffce2e"
    t.box(x0, x0 + .10, y0, y1, Z, top, "gloss", col, .02); t.box(-13.35, x1, y0, y1, Z, top, "gloss", col, .02); t.box(x0, x1, y0, y0 + .08, Z, top, "paint", "#fff1cf", 0)
    t.box(x0 - .02, x1 + .02, y0, y1 + .02, top, top + .12, "gloss", col, .03); t.box(x0, x1, y1 - .06, y1, top - .32, top, "gloss", col, .01)
    t.box(x0 + .1, -13.35, y0, y1, Z + .001, Z + .008, "fabric", "#7a2fc0", 0); t.box(x0 + .1, -13.35, y0 + .08, y1 - .06, top - .03, top - .01, "lamp", rgb("#fff0dc"), 0)
    # a curtain of stripes behind them, and one that is drawn aside at the front
    n = 60
    ys = np.linspace(y0 + .1, y1 - .08, n); w = .035 * np.sin((ys - y0) * 28)
    c = np.array([[rgb("#ff4f8e" if (j // 6) % 2 else "#fff3e0") for j in range(n - 1)]])
    t.sheet([np.column_stack([x0 + .17 + w, ys, np.full(n, Z + .02)]), np.column_stack([x0 + .17 + w, ys, np.full(n, top - .05)])], "fabric", c, two=True)
    xs = np.linspace(x0 + .12, x0 + .72, 40); w = .045 * np.sin((xs - x0) * 42)
    t.sheet([np.column_stack([xs, y1 - .07 + w, np.full(40, Z + .10)]), np.column_stack([xs, y1 - .07 + w, np.full(40, top - .10)])], "fabric", "#7a2fc0", two=True)
    t.cyl((x0 + .1, y1 - .07, top - .09), (-13.35, y1 - .07, top - .09), .014, "steel", "#d8dde2", 8)
    # the eye: glass, a ring of light, three lamps that count down, two smiling faces to say where to look
    x = -13.352
    t.box(x - .015, x, y0 + .35, y1 - .30, Z + .80, Z + 1.62, "darkglass", "#10131c", .01)
    cy, cz = L.CLAWS[0] * 0 + (-22.30), Z + 1.12
    R = np.array([[0, 0, -1.], [1, 0, 0], [0, 1, 0]])                           # a lathe that looks at -x
    q = Part(); q.lathe([(.0001, .02), (.055, .025), (.075, .05), (.085, .05), (.095, 0)][::-1], "steel", "#dfe4e8", 24); q.lathe([(.05, .028), (.0001, .029)], "darkglass", "#1b2a55", 24); q.lathe([(.15, .012), (.135, .02), (.12, .012)], "lamp", rgb("#fff4e0"), 28)
    t.put(q, [(x - .015, cy, cz)], R=R)
    for k in range(3):
        q = Part(); q.lathe([(.0001, .012), (.026, .010), (.032, 0)][::-1], "paint", ["#7a1a14", "#7a5a10", "#1c5a24"][k], 16); t.put(q, [(x - .015, cy - .12 + .12 * k, cz + .34)], R=R)
    # outside: a camera in neon above the way in, bulbs along the edge, a slot for the strip with pictures on both sides
    xm, y = (x0 - 13.35) / 2, y1 + .03
    fr = lambda pts: [(xm + a, y, top - .10 + b) for a, b in pts]
    neon(t, fr([(-.26, -.10), (.26, -.10), (.26, .20), (.12, .20), (.07, .27), (-.07, .27), (-.12, .20), (-.26, .20)]), "#ffffff", .014, True)
    neon(t, fr([(.11 * math.cos(a), .05 + .11 * math.sin(a)) for a in np.arange(20) * PI / 10]), "#ff4f8e", .014, True)
    for k in range(22):
        t.ball((x0 + .08 + k * (x1 - x0 - .16) / 21, y1 + .025, top + .06), .022, "lamp", rgb("#fff0c0" if k % 2 else "#ff6aa8"), 8, 5)
    t.box(-13.33, -12.92, y1 - .002, y1 + .012, Z + .55, Z + 1.78, "paint", "#fff7e6", .004); t.box(-13.26, -12.99, y1 + .01, y1 + .03, Z + 1.74, Z + 1.78, "steel", "#4a5058", .004)


def tower(t, parts):
    """Eight rings: every catch lights one. The lit ones are parts of their own, in their place."""
    x, y = -14.6, -12.65
    t.lathe([(.0001, 0), (.42, 0), (.42, .10), (.34, .16), (.0001, .16)], "gloss", "#ffffff", 32, (x, y, Z)); t.cyl((x, y, Z + .16), (x, y, Z + 3.25), .10, "steel", "#c9ced4", 16)
    for k in range(8):
        z = Z + .34 + k * .36
        ring = [(.12, -.13), (.27, -.13), (.31, -.08), (.31, .08), (.27, .13), (.12, .13)]
        t.lathe([(r * .985, h * .96) for r, h in ring], "gloss", tone(RAIN[k % 7], .22), 32, (x, y, z))
        parts["Toren%d" % k].lathe(ring, "lamp", rgb(RAIN[k % 7]), 32, (x, y, z))
    t.merge(Part().put(_star(.34, "#ffd23a"), [(x, y + .02, Z + 3.52)]))


def tone(c, k):
    r = rgb(c)
    return (min(1, r[0] * k), min(1, r[1] * k), min(1, r[2] * k), 1)


def _star(r, col):
    s = Part(); o = star(r, r * .46)
    s.plate(o, (), 0, .08, "gloss", col); g = Part().put(s, [(0, 0, 0)], R=np.array([[-1., 0, 0], [0, 0, -1], [0, 1, 0]]))
    return g


def arcade(parts):
    t, g = parts["Speelhal"], parts["HutGlas"]
    x0, x1, y0, y1 = L.ARCADE
    rng = np.random.default_rng(31)
    # the shell: night blue, with a wave of light round the room
    for P in ([(x0, y0), (x0, y1)], [(x0, y1), (x1, y1)], [(x1, y0), (x0, y0)]):
        (ax, ay), (bx, by) = P
        q = [np.array([(ax, ay, z), (bx, by, z)]) for z in (Z, Z + 1.1, Z + 1.12, H)]
        inward = np.array([-(by - ay), bx - ax]) * 1.0; mid = np.array([(x0 + x1) / 2 - ax, (y0 + y1) / 2 - ay]); f = float(inward @ mid) > 0
        t.sheet(q, "paint", np.array([[rgb("#3a2388")], [rgb("#3a2388")], [rgb(NIGHT)]]), smooth=False, two=True)
    t.box(x0, x1, y0, y1, H - .06, H, "paint", "#0e1030", 0)
    for k, (z, c, a) in enumerate(((Z + 2.85, HOT, .16), (Z + 3.02, TEAL, .13), (Z + 3.19, SUN, .10))):
        for path in ([(x0 + .04, y, z + a * math.sin(y * 1.9 + k)) for y in np.linspace(y0 + .1, y1 - .1, 60)],
                     [(x, y1 - .04, z + a * math.sin(x * 1.9 + k)) for x in np.linspace(x0 + .1, x1 - .4, 60)], [(x, y0 + .04, z + a * math.sin(x * 1.9 + k)) for x in np.linspace(x0 + .1, x1 - .4, 60)]):
            neon(t, path, c, .020)
    # planets and stars on the ceiling
    for k in range(70):
        t.ball((rng.uniform(x0 + .3, x1 - .5), rng.uniform(y0 + .3, y1 - .3), H - .065), rng.choice([.012, .02, .035], p=[.5, .35, .15]), "lamp", rgb(["#ffffff", "#ffe9a8", "#a8e4ff"][k % 3]), 6, 4)
    for x, y, r, c in ((-17.4, -21.0, .42, "#ff9a3c"), (-11.4, -20.0, .30, "#7fe0b0"), (-12.4, -14.2, .48, "#c08cff"), (-18.6, -14.0, .34, "#ff7a9a")):
        egg(t, (x, y, H - .62), (r, r, r), "glowpaint", rgb(c, .35), 22, 12); t.lathe([(r * 1.35, -.01), (r * 1.75, 0), (r * 1.35, .01)], "glowpaint", rgb("#ffe9c0", .4), 32, (x, y, H - .62)); t.cyl((x, y, H - .62 + r * .95), (x, y, H), .006, "steel", "#8890a0", 4)
    # carpet: night with stars, comets and rings; the floor of light lies in it, flush
    t.box(x0, x1, y0, y1, Z - .02, Z + .006, "fabric", "#1b1f5c", 0)
    h = SIDE * TILE / 2
    for k in range(120):
        x, y = rng.uniform(x0 + .3, x1 - .3), rng.uniform(y0 + .3, y1 - .3)
        if abs(x - FX) < h + .35 and abs(y - FY) < h + .35:
            continue
        s = Part()
        if k % 4 == 3:
            s.plate(circle(0, 0, .10, 18), (circle(0, 0, .065, 14)[::-1],), 0, 0, "fabric", rgb(RAIN[k % 7]))
        else:
            r = rng.uniform(.05, .14); s.plate(star(r, r * .45), (), 0, 0, "fabric", rgb(["#ffd23a", "#ff6ab0", "#5adcf0", "#ffffff"][k % 4]))
        t.put(s, [(x, y, Z + .0075 + .0002 * (k % 5))], rng.uniform(0, 6))
    t.box(FX - h - .16, FX + h + .16, FY - h - .16, FY + h + .16, Z, Z + .010, "steel", "#aab4bf", 0)
    t.box(FX - h, FX + h, FY - h, FY + h, Z + .002, Z + .012, "paint", "#090b1c", 0)
    for i in range(SIDE):
        for j in range(SIDE):
            x, y, w = FX - h + (i + .5) * TILE, FY - h + (j + .5) * TILE, TILE / 2 - .035
            s = Part(); s.plate(rrect(-w, w, -w, w, .08, 4), (), 0, 0, "gloss", tone(RAIN[(i + j) % 7], .24)); t.put(s, [(x, y, Z + .0135)])
    c = h + .11
    neon(t, [(FX - c, FY - c, Z + .016), (FX + c, FY - c, Z + .016), (FX + c, FY + c, Z + .016), (FX - c, FY + c, Z + .016)], "#7fe8ff", .012, True)
    for k, yc in enumerate(L.CLAWS):
        machine(t, g, yc, ("#e8357a", "#1f8fe0")[k], k)
    booth(t, parts); hutkunst.booth_side(t); hutkunst.booth_back(t); tower(t, parts)
    # the wall with prizes: large friends on lit shelves
    a, b, y = -19.9, -16.2, y1
    t.box(a, b, y - .55, y, Z, Z + .45, "gloss", "#ff62c6", .02); t.box(a, b, y - .06, y, Z + .45, Z + 2.6, "paint", "#ffe3f3", 0)
    for x in (a, b - .08):
        t.box(x, x + .08, y - .55, y, Z + .45, Z + 2.6, "gloss", "#ff62c6", .01)
    t.box(a, b, y - .55, y, Z + 2.52, Z + 2.62, "gloss", "#ff62c6", .02)
    for r in range(3):
        z = Z + .45 + r * .68
        if r:
            t.box(a + .08, b - .08, y - .50, y, z - .04, z, "gloss", "#ffffff", .008)
        t.box(a + .1, b - .1, y - .5, y - .47, z + .60, z + .62, "lamp", rgb("#ffe9c8"), 0)
        for k in range(5):
            p = Part(); p.merge(parts["Knuffel%d" % ((r * 3 + k * 2 + r) % 8)]); t.put(p, [(a + .48 + k * .68, y - .26, z)], -PI / 2 + rng.uniform(-.25, .25), 1.9)
    # two old game boxes with their picture on
    for k, (x, c, pic) in enumerate(((-12.05, "#ff8a1f", "v_radar"), (-10.55, "#2fb457", "v_film"))):
        o = np.array([(0, 0), (.80, 0), (.80, .86), (.92, 1.0), (.62, 1.18), (.50, 1.55), (.74, 1.66), (.74, 1.88), (0, 1.88)])
        for s in (-1, 1):
            q = Part(); q.plate(o, (), 0, .05, "gloss", c)
            t.put(q, [(x + s * .40 - (.0 if s < 0 else .05), y1 - .02, Z)], R=np.array([[0, 0, 1.], [-1, 0, 0], [0, 1, 0]]))
        t.box(x - .36, x + .36, y1 - .74, y1, Z + .02, Z + .84, "paint", "#1a1d28", 0)
        t.box(x - .36, x + .36, y1 - .88, y1 - .5, Z + .86, Z + 1.0, "gloss", "#2a2e3e", .02)
        for j in range(4):
            t.ball((x - .02 + .10 * j, y1 - .74, Z + 1.0), .026, "lamp", rgb(RAIN[(j * 2 + k) % 7]), 8, 5)
        t.cyl((x - .22, y1 - .74, Z + 1.0), (x - .22, y1 - .74, Z + 1.09), .009, "steel", "#c9ced4", 6); t.ball((x - .22, y1 - .74, Z + 1.11), .028, "gloss", "#e2262c", 10, 6)
        t.box(x - .36, x + .36, y1 - .50, y1, Z + 1.0, Z + 1.62, "paint", "#0c0e16", 0)
        atlas.panel(t, pic, (x, y1 - .52, Z + 1.32), (-1, 0, 0), w=.66, h=.50, depth=.01, edge=.01, col="#0c0e16", mat="screen")
        t.box(x - .36, x + .36, y1 - .74, y1, Z + 1.68, Z + 1.86, "lamp", rgb(RAIN[(k * 3 + 1) % 7]), .01)
    # the front: a round-cornered portal of light, and above it what there is to do, drawn in neon
    for y, s in ((y0, 1), (y1, -1)):
        t.box(-9.3, -8.66, *sorted((y - s * .05, y + s * .42)), Z, Z + 4.2, "gloss", VIOLET, .06)
        neon(t, [(-8.63, y + s * .36, Z + .1), (-8.63, y + s * .36, Z + 3.0), (-8.63, y + s * .62, Z + 3.26)], HOT, .03)
    t.box(-9.3, -8.70, y0, y1, Z + 3.32, Z + 4.12, "gloss", VIOLET, .06)
    neon(t, [(-8.63, y0 + .6, Z + 3.26), (-8.63, y1 - .6, Z + 3.26)], HOT, .03)
    sx = -8.66
    at = lambda yc, pts: [(sx, yc - a, Z + 3.72 + b) for a, b in pts]                                # read from the east: right is -y
    o = np.arange(26) * 2 * PI / 26
    for yc, c in ((-20.6, "#ff9a1f"), (-15.0, "#5adcf0")):
        neon(t, at(yc, [(.34 * math.cos(v) + .05, .20 * math.sin(v)) for v in o]), c, .018, True); neon(t, at(yc, [(-.28, .0), (-.52, .17), (-.44, 0), (-.52, -.17)]), c, .018, True); t.ball((sx - .02, yc - .24, Z + 3.77), .03, "lamp", rgb("#ffffff"), 8, 5)
    for yc in (-22.3, -13.3):
        q = star(.26, .12); neon(t, at(yc, [tuple(v) for v in q]), "#ffd23a", .018, True)
    for k in range(int((y1 - y0 - .9) / .3)):
        t.ball((sx - .03, y0 + .5 + k * .3, Z + 4.04), .024, "lamp", rgb(RAIN[k % 7]), 8, 5)


# ================================================================== his cabin
def bed(t, z, rng, cols):
    x0, x1, y0, y1 = -22.95, -20.75, -5.6, -4.45
    t.box(x0, x1, y0, y1, z - .16, z, "wood", "#e9b777", .02)
    t.box(x0 + .05, x1 - .05, y0 + .05, y1 - .06, z, z + .15, "fabric", "#ffffff", .05)
    t.box(x0 + .62, x1 - .04, y0 + .03, y1 - .03, z + .06, z + .19, "fabric", cols[0], .06)
    for k in range(4):
        t.box(x0 + .74 + k * .36, x0 + .90 + k * .36, y0 + .028, y1 - .026, z + .058, z + .1925, "fabric", cols[1], .06)
    egg(t, (x0 + .34, (y0 + y1) / 2, z + .21), (.20, .38, .085), "fabric", "#fdfdff")
    t.box(x0, x0 + .06, y0, y1, z - .16, z + .42, "wood", "#d99f5c", .02); t.box(x1 - .06, x1, y0, y1, z - .16, z + .30, "wood", "#d99f5c", .02)


def hut(parts):
    t, g = parts["Hut"], parts["HutGlas"]
    x0, x1, y0, y1 = L.HUT
    a, b = L.HUTWAY[2], L.HUTWAY[3]
    rng = np.random.default_rng(8)
    BLUE, CREAM_, WOOD = "#2f6fb0", "#fff4dc", "#c98a4c"
    wy0, wy1, wz0, wz1 = L.HUTWIN
    # floor of planks, wainscot of blue boards, cream above, beams
    n = int((L.HUTWAY[1] - x0) / .22)
    for k in range(n):
        x = x0 + k * (L.HUTWAY[1] - x0) / n; q = rng.uniform(.9, 1.08); w = (L.HUTWAY[1] - x0) / n
        lo, hi = (y0, y1) if x + w <= x1 + .02 else (a, b)
        t.box(x + .003, x + w - .003, lo, hi, Z - .02, Z + .006, "wood", (.66 * q, .40 * q, .19 * q, 1), 0)
    def wall(p, q, low=True):
        (ax, ay), (bx, by) = p, q
        for z0_, z1_, c in ((Z, Z + 1.15, BLUE), (Z + 1.15, H, CREAM_)):
            t.sheet([[(ax, ay, z0_), (bx, by, z0_)], [(ax, ay, z1_), (bx, by, z1_)]], "paint", c, two=True)
        d = np.array([bx - ax, by - ay]); ln = np.hypot(*d); d = d / ln
        t.box(min(ax, bx) - .02, max(ax, bx) + .02, min(ay, by) - .02, max(ay, by) + .02, Z + 1.13, Z + 1.20, "wood", WOOD, .008)
        t.box(min(ax, bx) - .02, max(ax, bx) + .02, min(ay, by) - .02, max(ay, by) + .02, Z, Z + .12, "wood", WOOD, .008)
        for s in np.arange(.2, ln, .2):
            t.box(ax + d[0] * s - .006, ax + d[0] * s + .006, ay + d[1] * s - .006, ay + d[1] * s + .006, Z + .12, Z + 1.13, "paint", "#265c94", 0)
    wall((x0, y0), (x1, y0)); wall((x0, y1), (x1, y1)); wall((x1, y0), (x1, a)); wall((x1, b), (x1, y1)); wall((x1, a), (-9, a)); wall((x1, b), (-9, b))
    # the end wall with the great window: round corners, a thick frame with bolts, glass, and the sea behind it
    for box in ((y0, wy0, Z, H), (wy1, y1, Z, H), (wy0, wy1, Z, wz0), (wy0, wy1, wz1, H)):
        P = np.array([(x0, box[0], box[2]), (x0, box[1], box[2]), (x0, box[1], box[3]), (x0, box[0], box[3])])
        t.add("paint", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb(CREAM_))
    hb = -L.HB
    o = rrect(wy0, wy1, wz0, wz1, .55, 7)
    for x_, r in ((x0 + .02, .10), (hb - .02, .11)):
        t.pipe([(x_, y, z) for y, z in o], r, "gloss" if x_ > hb else "plate", "#f2cf7a" if x_ > hb else "#e9edf0", 10, True)
    t.sheet([[(x0, y, z) for y, z in np.vstack([o, o[:1]])], [(hb, y, z) for y, z in np.vstack([o, o[:1]])]], "paint", "#ffffff", two=True)
    for c, y_, z_ in ((k, y, z) for k, (y, z) in enumerate(((wy0, wz0), (wy1, wz0), (wy1, wz1), (wy0, wz1)))):     # the corners outside the rounding
        cy, cz = y_ + (.55 if y_ == wy0 else -.55), z_ + (.55 if z_ == wz0 else -.55)
        arc = [(cy + .55 * math.cos(v) * (-1 if y_ == wy0 else 1), cz + .55 * math.sin(v) * (-1 if z_ == wz0 else 1)) for v in np.linspace(0, PI / 2, 8)]
        for x_ in (x0 + .004, hb + .004):
            P = np.array([(x_, y_, z_)] + [(x_, u, v) for u, v in arc]); T = np.array([(0, i, i + 1) for i in range(1, 8)])
            t.add("paint", P, np.vstack([T, T[:, ::-1]]), None, None, rgb(CREAM_ if x_ > hb + .1 else "#1c4fa8"))
    P = np.array([(x0 - .12, wy0, wz0), (x0 - .12, wy1, wz0), (x0 - .12, wy1, wz1), (x0 - .12, wy0, wz1)])
    g.add("glass", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb("#e6f7ff"))
    for k in range(18):
        i = k * len(o) // 18; t.ball((x0 + .11, *o[i]), .022, "steel", "#c9a24a", 8, 5)
    # ceiling with beams, and little lamps on a string
    t.box(x0, x1, y0, y1, H - .04, H, "paint", CREAM_, 0); t.box(x1, -9, a, b, H - .04, H, "paint", CREAM_, 0)
    for x in np.arange(x0 + 1.2, -9.4, 1.9):
        lo, hi = (y0, y1) if x < x1 - .15 else (a, b)
        t.box(x - .09, x + .09, lo, hi, H - .22, H - .02, "wood", WOOD, .02)
    path = [(x, (a + b) / 2 + 1.25 * math.sin((x - x0) * 1.1), H - .30 - .10 * abs(math.sin((x - x0) * 1.65))) for x in np.linspace(x0 + .5, x1 - .4, 50)]
    t.pipe(path, .006, "paint", "#3a4048", 5)
    for i in range(2, 49, 4):
        t.ball((path[i][0], path[i][1], path[i][2] - .04), .036, "lamp", rgb(["#ffd98a", "#ff9ac0", "#9fe8ff", "#c8f58a"][(i // 4) % 4]), 10, 6)
    # two beds, one above the other, with a ladder; a lamp in each
    bed(t, Z + .46, rng, ("#e2383c", "#ffffff")); bed(t, Z + 1.86, rng, ("#2f8fe0", "#ffd23a"))
    for x in (-22.92, -20.78):
        for y in (-5.57, -4.48):
            t.box(x - .04, x + .04, y - .04, y + .04, Z, Z + 2.42, "wood", "#d99f5c", .012)
    t.box(-22.9, -21.55, -4.50, -4.46, Z + 2.12, Z + 2.26, "wood", "#d99f5c", .012)
    for x in (-21.40, -20.98):
        t.cyl((x, -4.38, Z), (x, -4.44, Z + 2.30), .024, "wood", "#e9b777", 8)
    for k in range(7):
        t.cyl((-21.40, -4.385 - .008 * k, Z + .28 + k * .28), (-20.98, -4.385 - .008 * k, Z + .28 + k * .28), .018, "wood", "#e9b777", 8)
    for z in (Z + 1.35, Z + 2.75):
        t.lathe([(.07, 0), (.05, .05), (.0001, .06)], "gloss", "#ffd23a", 14, (-22.75, -5.45, z)); t.ball((-22.75, -5.45, z), .036, "lamp", rgb("#ffe2a8"), 10, 6)
    p = Part(); p.merge(parts["Knuffel1"]); t.put(p, [(-22.64, -5.36, Z + 2.05)], .45, 1.35); p = Part(); p.merge(parts["Knuffel5"]); t.put(p, [(-22.62, -5.37, Z + .65)], .45, 1.25)
    # the seat under the window
    t.box(x0, -23.15, -4.75, y1, Z, Z + .40, "wood", WOOD, .02); t.box(x0 + .02, -23.13, -4.73, y1 - .02, Z + .40, Z + .54, "fabric", "#2f8fe0", .05)
    for k, (y, c) in enumerate(((-4.35, "#ffd23a"), (-3.0, "#ff6a5a"), (-.75, "#ffffff"))):
        egg(t, (-23.62, y, Z + .74), (.10, .23, .21), "fabric", c, R=roty(-.25))
    # a wardrobe with two captain's caps on it, hooks with two life jackets in the way in
    t.box(-16.0, -14.2, y0, -5.02, Z, Z + 2.2, "wood", "#e2a964", .02)
    for x in (-15.57, -14.63):
        t.box(x - .41, x + .41, -5.03, -4.99, Z + .1, Z + 2.1, "gloss", "#2f8fe0" if x < -15 else "#ffc928", .02); q = Part(); q.lathe([(.24, -.01), (.20, .02), (.16, -.01)], "gloss", "#f2cf7a", 24); q.plate(circle(0, 0, .17, 24), (), .004, 0, "darkglass", "#8fd0ea"); t.put(q, [(x, -4.985, Z + 1.5)], R=np.array([[1., 0, 0], [0, 0, 1], [0, -1, 0]]))
        t.ball((x + (.30 if x < -15 else -.30), -4.96, Z + 1.0), .028, "steel", "#f2cf7a", 8, 6)
        t.lathe([(.0001, .13), (.17, .125), (.18, .08), (.13, .05), (.13, 0), (.0001, 0)][::-1], "fabric", "#ffffff", 20, (x, -5.3, Z + 2.2)); t.lathe([(.133, 0), (.135, .045)], "fabric", "#16244a", 20, (x, -5.3, Z + 2.2)); t.ball((x, -5.16, Z + 2.225), .022, "steel", "#f2cf7a", 8, 5)
    for k, x in enumerate((-13.2, -12.5)):
        s = (1.0, .78)[k]; z = Z + 1.62
        t.cyl((x, b - .02, z + .12), (x, b - .12, z + .14), .012, "steel", "#f2cf7a", 6)
        for e in (-1, 1):
            t.box(x + e * .13 * s - .10 * s, x + e * .13 * s + .10 * s, b - .16, b - .04, z - .62 * s, z, "fabric", "#ff7a1f", .04)
            t.box(x + e * .13 * s - .105 * s, x + e * .13 * s + .105 * s, b - .165, b - .035, z - .34 * s, z - .27 * s, "fabric", "#e8eef2", .02)
    # desk with a chart on the wall, a ship in a bottle, a globe; a rug like a compass; a lifebuoy
    t.box(-19.6, -18.2, -1.05, y1, Z + .70, Z + .77, "wood", "#e2a964", .015)
    for x in (-19.55, -18.29):
        t.box(x, x + .06, -1.02, y1, Z, Z + .70, "wood", "#c98a4c", .01)
    atlas.panel(t, "v_kaart", (-18.9, y1 - .05, Z + 1.95), (-1, 0, 0), h=1.0, col="#c98a4c"); atlas.panel(t, "v_schip", (-15.6, y1 - .05, Z + 1.95), (-1, 0, 0), h=.9, col="#c98a4c")
    egg(t, (-18.55, -.62, Z + 1.0), (.14, .14, .14), "gloss", "#2f8fe0", 20, 12); t.lathe([(.0001, 0), (.09, 0), (.08, .02), (.015, .03), (.015, .09)], "steel", "#f2cf7a", 16, (-18.55, -.62, Z + .77))
    for v, w, r in ((.5, .6, .05), (1.9, .2, .06), (3.4, .5, .055), (4.6, -.1, .045), (2.6, -.5, .04)):
        egg(t, (-18.55 + .125 * math.cos(v) * math.cos(w), -.62 + .125 * math.sin(v) * math.cos(w), Z + 1.0 + .125 * math.sin(w)), (r, r, r * .8), "gloss", "#5ac25a", 8, 6)
    q = Part(); prom_toy(q, 2, (0, 0, 0), "#e2262c"); t.put(q, [(-19.2, -.66, Z + .77)], .4, 1.1)
    t.lathe([(.0001, 0), (.17, 0), (.18, .03), (.03, .05), (.03, .40), (.0001, .40)], "wood", "#c98a4c", 18, (-18.9, -1.45, Z)); t.lathe([(.0001, .52), (.17, .50), (.19, .46), (.17, .40), (.0001, .40)][::-1], "fabric", "#e2383c", 20, (-18.9, -1.45, Z))
    s = Part(); s.plate(circle(0, 0, 1.18, 48), (), .008, 0, "fabric", "#fff2d8"); s.plate(circle(0, 0, 1.08, 48), (), .010, 0, "fabric", "#2f6fb0"); s.plate(star(1.0, .26, 4, 0), (), .012, 0, "fabric", "#fff2d8"); s.plate(star(.66, .22, 4, PI / 4), (), .0115, 0, "fabric", "#ffd23a"); s.plate(circle(0, 0, .16, 24), (), .0135, 0, "fabric", "#e2383c")
    t.put(s, [(-19.4, -2.95, Z)])
    q = Part(); q.lathe([(.30 + .085 * math.cos(v), .085 * math.sin(v)) for v in np.linspace(0, 2 * PI, 13)], "gloss", "#ffffff", 32)
    for k in range(4):
        q.lathe([(.30 + .088 * math.cos(v), .088 * math.sin(v)) for v in np.linspace(0, 2 * PI, 13)], "gloss", "#e2383c", 6, turn=(k * PI / 2 - .22, k * PI / 2 + .22))
    t.put(q, [(-20.0, y1 - .10, Z + 1.95)], R=np.array([[1., 0, 0], [0, 0, -1], [0, 1, 0]]))
    # the periscope: brass, comes out of the ceiling, two handles that fold down
    x, y = L.SCOPE
    t.lathe([(.26, H - .05), (.26, H - .10), (.16, H - .14), (.105, H - .16), (.105, Z + 1.62), (.13, Z + 1.60), (.13, Z + 1.30), (.09, Z + 1.24), (.0001, Z + 1.24)][::-1], "steel", "#e0b04a", 24, (x, y, 0))
    for z in (Z + 1.62, Z + 2.2, Z + 2.9):
        t.lathe([(.106, -.03), (.122, 0), (.106, .03)], "steel", "#f2d488", 24, (x, y, z))
    for s in (-1, 1):
        t.cyl((x + s * .10, y, Z + 1.36), (x + s * .36, y, Z + 1.36), .018, "steel", "#e0b04a", 8); t.cyl((x + s * .24, y, Z + 1.36), (x + s * .40, y, Z + 1.36), .028, "rubber", "#1c1f26", 10)
    t.box(x - .10, x + .10, y - .17, y - .10, Z + 1.36, Z + 1.54, "rubber", "#1c1f26", .02)
    for s in (-1, 1):
        q = Part(); q.lathe([(.036, 0), (.028, .006), (.0001, .004)], "lamp", rgb("#8fe8ff"), 12); t.put(q, [(x + s * .045, y - .17, Z + 1.46)], R=np.array([[1., 0, 0], [0, 0, -1], [0, 1, 0]]))
    # the way in from the promenade: a round hatch of wood with a lit star, and beside it small round windows
    for y, s in ((y0, 1), (y1, -1)):
        t.box(-9.3, -8.92, *sorted((y, a if s > 0 else b)), Z, H + .1, "gloss", BLUE, .03)
    t.box(-9.3, -8.92, a, b, Z + 2.75, H + .1, "gloss", BLUE, .03)
    ring = [(-8.90, a, Z + .02), (-8.90, a, Z + 1.7)] + [(-8.90, (a + b) / 2 - 1.5 * math.cos(v), Z + 1.7 + 1.12 * math.sin(v)) for v in np.linspace(.15, PI - .15, 14)] + [(-8.90, b, Z + 1.7), (-8.90, b, Z + .02)]
    t.pipe(ring, .075, "wood", "#e9b777", 10)
    for s in (0, 1):                                                          # what is square above the round of the hatch
        yy = [(a + b) / 2 - 1.5 * math.cos(v) for v in np.linspace(0, PI / 2, 10)]; zz = [Z + 1.7 + 1.12 * math.sin(v) for v in np.linspace(0, PI / 2, 10)]
        if s:
            yy = [a + b - v for v in yy]
        P = np.array([(-8.95, a if not s else b, Z + 2.86)] + [(-8.95, u, v) for u, v in zip(yy, zz)]); T = np.array([(0, i, i + 1) for i in range(1, 10)])
        t.add("gloss", P, np.vstack([T, T[:, ::-1]]), None, None, rgb(BLUE))
    t.merge(Part().put(_star(.36, "#ffd23a"), [(0, 0, 0)], R=rotz(-PI / 2)).moved((-8.86, (a + b) / 2, Z + 3.42)))
    for k in range(9):
        t.ball((-8.90, (a + b) / 2 - 1.2 + k * .3, Z + 3.0 + .06 * math.sin(k * PI / 8)), .03, "lamp", rgb("#ffe2a8"), 8, 5)
    for yc in ((y0 + a) / 2, (b + y1) / 2):
        for z in (Z + 1.5, Z + 2.5):
            q = Part(); q.lathe([(.38, 0), (.36, .05), (.30, .05), (.27, .0)], "gloss", "#f2cf7a", 28); q.plate(circle(0, 0, .28, 28), (), .012, 0, "lamp", rgb("#7fc8f0")); t.put(q, [(-8.92, yc, z)], R=np.array([[0, 0, 1.], [1, 0, 0], [0, 1, 0]]))

    hutkunst.cabin(t, parts, egg)


def prom_toy(p, k, at, c):
    import prom
    prom.toy(p, at, k, c, np.random.default_rng(3))


def make(parts, origins):
    animals(parts); toys(parts); claw(parts); hutkunst.penguin(parts["HapBak"], parts["HapKop"], egg)
    parts["Kastbeeld"].quad((0, 0, 0), (-1, 0, 0), (0, 0, 1), .655, .491, "screen")                      # the picture of a game box: IslandKastShow.cpp draws it
    arcade(parts); hut(parts); koor.figures(parts)
