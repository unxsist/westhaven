"""Zonnedorp: the clock tower with a parade that goes round when somebody turns the handle, and the sunflowers that look at him."""
from basis import *
from land import vel, balk_
from baan import schrijf
from kust import TURK, KORAAL, GEEL_, WIT, ROOD_, NAVY, TEAK, GRIJS

M = (0., -6.2)                                              # the middle of the tower, behind its front
SPOOR_R, SPOOR_Z = 4.75, 8.55                               # where the parade walks
KLOK_R, KLOK_Z = 3.02, 16.6                                 # the four faces of the clock: how far from the middle, how high


def om(n, r, start=0.):
    return [(start + 2 * PI * k / n, M[0] + r * math.cos(start + 2 * PI * k / n), M[1] + r * math.sin(start + 2 * PI * k / n)) for k in range(n)]


def schubben(p, prof, kl, n=48, m=None):
    """A roof of glazed scales, row upon row; prof from below upwards."""
    for i in range(len(prof) - 1):
        r0, z0, r1, z1 = *prof[i], *prof[i + 1]
        p.lathe([(r0 + .035, z0 - .02), (r1, z1)], "gloss", kl[i % len(kl)], n, (*(m or M), 0))


def zonnetoren():
    """Thirty metres: a gate one walks through, a round stage with a canopy like a tent, a clock on four sides, bells, a dome of scales and the sun on top."""
    g = Huis("Zonnetoren", 13., 13., 5101)
    p, rng = g.p, g.rng
    b, h0 = 8.4, 7.6
    creme, roze = "#fbf1dc", "#ff9f86"
    # the foot: four walls with a round gate in each, so one can walk right through both ways
    for k in range(4):
        q = Part()
        for s in (-1, 1):
            q.box(*sorted((s * 1.7, s * b / 2)), -.95, 0., 0, h0, "stuc", creme, 0)
        B = boog(-1.7, 1.7, 2.7, 1.7, 16)
        for (xa, za), (xb, zb) in zip(B[:-1], B[1:]):        # over the arch, in upright strips
            upright(q, np.array([(xa, za), (xb, zb), (xb, h0), (xa, h0)]), (), 0., .95, "stuc", creme)
        lijn(q, [(-1.7, 0), (-1.7, 2.7)] + boog(-1.7, 1.7, 2.7, 1.7, 16)[1:-1] + [(1.7, 2.7), (1.7, 0)], .34, .16, .07, "gloss", (TURK, KORAAL)[k % 2])
        for s in (-1, 1):
            q.box(s * 3.55 - .42, s * 3.55 + .42, -.05, .10, 0, h0 - .5, "stone", "#efe2c4", .03), q.box(s * 3.55 - .5, s * 3.55 + .5, -.05, .16, 0, .7, "stone", "#d9c9a4", .03)
        q.box(-b / 2 - .15, b / 2 + .15, -.05, .22, h0 - .5, h0, "stone", "#efe2c4", .04)
        for j in range(11):                                  # a row of glazed tiles under the edge
            x = -b / 2 + .55 + j * (b - 1.1) / 10
            q.box(x - .27, x + .27, .0, .05, h0 - 1.2, h0 - .66, "gloss", (TURK, GEEL_, "#2f8fc0")[j % 3], .02)
        a = k * PI / 2
        p.put(q, [(M[0] - b / 2 * math.sin(a), M[1] + b / 2 * math.cos(a), 0)], a)
    p.box(M[0] - b / 2 + .3, M[0] + b / 2 - .3, M[1] - b / 2 + .3, M[1] + b / 2 - .3, 5.1, 5.3, "paint", "#2f6fae", 0)
    for k in range(40):                                      # stars on the ceiling of the gate
        x, y = rng.uniform(-2.9, 2.9, 2)
        p.cyl((M[0] + x, M[1] + y, 5.07), (M[0] + x, M[1] + y, 5.10), rng.uniform(.03, .09), "lamp", rgb("#fff0b8"), 7)
    for r0, r1, kl, n in ((0, 1., (GEEL_,), 24), (1., 1.12, (WIT,), 24), (1.12, 2.6, (GEEL_, "#f7e3b4"), 24), (2.6, 2.75, (WIT,), 24), (2.75, 3.6, (TURK, "#2f8fc0"), 24)):
        for k in range(n):
            t = np.linspace(2 * PI * k / n, 2 * PI * (k + 1) / n, 4)
            vel(p, "stone", np.array([[(M[0] + r * math.cos(a), M[1] + r * math.sin(a), .06) for a in t] for r in (max(r0, .01), r1)]), rgb(kl[k % len(kl)]), None, om=False)
    for sx in (-1, 1):                                       # what stands in his way: the four corners
        for sy in (-1, 1):
            x0, x1 = sorted((M[0] + sx * 1.7, M[0] + sx * b / 2))
            y0, y1 = sorted((M[1] + sy * 1.7, M[1] + sy * b / 2))
            for u0, u1, v0, v1 in ((x0, x1, *sorted((M[1] + sy * (b / 2 - .95), M[1] + sy * b / 2))), (*sorted((M[0] + sx * (b / 2 - .95), M[0] + sx * b / 2)), y0, y1)):
                g.doos(u0, u1, v0, v1, h0)
    g.doos(M[0] - b / 2, M[0] + b / 2, M[1] - b / 2, M[1] + b / 2, 12., 5.1)
    # the stage for the parade
    p.lathe([(4.2, 7.2), (5.3, 7.75), (5.95, 8.05), (6.05, 8.2), (6.0, 8.42), (5.7, 8.5), (3.3, 8.5)], "stone", creme, 64, (*M, 0)), p.lathe([(6.03, 8.14), (6.12, 8.2), (6.12, 8.32), (6.02, 8.38)], "gloss", GOLD, 64, (*M, 0))
    p.lathe([(3.4, 8.4), (3.4, 12.3)], "stuc", "#2f8fc0", 48, (*M, 0))
    for k, (a, x, y) in enumerate(om(48, 3.42)):             # stars on the drum behind it
        z = 9.3 + (k * 7 % 5) * .55
        p.ball((x, y, z), .06 + .03 * (k % 3), "gloss", GOLD, 8, 6)
    for k, (a, x, y) in enumerate(om(12, 5.72)):
        p.cyl((x, y, 8.45), (x, y, 12.1), .055, "gloss", GOLD, 9), p.ball((x, y, 8.6), .11, "gloss", GOLD, 10, 7)
        a2 = a + 2 * PI / 12
        p.pipe([(x, y, 9.35), (M[0] + 5.72 * math.cos((a + a2) / 2), M[1] + 5.72 * math.sin((a + a2) / 2), 9.35), (M[0] + 5.72 * math.cos(a2), M[1] + 5.72 * math.sin(a2), 9.35)], .035, "gloss", GOLD, 7)
    n = 24                                                   # its canopy: stripes like a tent, scallops along the edge
    for k in range(n):
        a0, a1, kl = 2 * PI * k / n, 2 * PI * (k + 1) / n, (ROOD_, WIT)[k % 2]
        t = np.linspace(a0, a1, 4)
        vel(p, "fabric", np.array([[(M[0] + r * math.cos(a), M[1] + r * math.sin(a), z) for a in t] for r, z in ((6.35, 11.9), (5.2, 12.35), (4.2, 12.95), (3.1, 13.9))]), rgb(kl), None, om=False)
        r_ = [[(M[0] + 6.35 * math.cos(a), M[1] + 6.35 * math.sin(a), 11.92 - v * (.18 + .34 * math.sin(PI * i / 6))) for i, a in enumerate(np.linspace(a0, a1, 7))] for v in (0, 1)]
        for o in (False, True):
            vel(p, "fabric", np.array(r_), rgb(kl), None, om=o)
    p.lathe([(3.1, 11.85), (6.33, 11.88)], "paint", "#fdf6e4", 64, (*M, 0))
    for k, (a, x, y) in enumerate(om(24, 6.05)):
        p.ball((x, y, 11.84), .07, "lamp", rgb("#ffe0a0"), 8, 6)
    # the shaft with the clock
    acht = [(M[0] + 3.25 * math.cos(PI / 8 + k * PI / 4), M[1] + 3.25 * math.sin(PI / 8 + k * PI / 4)) for k in range(8)]
    p.prism(acht, 12.9, 20.2, "stuc", roze)
    for k, (a, x, y) in enumerate(om(8, 3.2, PI / 8)):
        p.cyl((x, y, 13.), (x, y, 20.2), .16, "stone", creme, 10)
    for k in range(4):
        q = Part()
        klokplaat(q, 0, 0, 1.75, 0), q.lathe([(.16, .0), (.16, .15), (0, .17)], "gloss", GOLD, 14) if False else None
        a = k * PI / 2
        p.put(q, [(M[0] - KLOK_R * math.sin(a), M[1] + KLOK_R * math.cos(a), KLOK_Z)], a)
    p.lathe([(3.3, 20.0), (3.75, 20.3), (3.85, 20.5), (3.8, 20.7), (0, 20.7)], "stone", creme, 48, (*M, 0)), p.lathe([(3.3, 13.0), (3.5, 13.9), (3.3, 14.1)], "stone", creme, 48, (*M, 0))
    # the bells between eight columns
    for k, (a, x, y) in enumerate(om(8, 3.05, PI / 8)):
        p.lathe([(.32, 0), (.32, .2), (.2, .3), (.18, 2.9), (.3, 3.1), (.34, 3.3)], "stone", creme, 14, (x, y, 20.7))
    for k, (a, x, y) in enumerate(om(5, 1.7, PI / 2)):
        s = .62 + .10 * k
        p.lathe([(s * r, 22.9 - s * 1.5 + s * z) for r, z in ((.62, 0), (.60, .05), (.44, .38), (.36, .8), (.30, 1.05), (.14, 1.2), (.0, 1.22))], "gloss", GOLD, 24, (x, y, 0)), p.cyl((x, y, 22.8), (x, y, 24.), .05, "steel", GRIJS, 8)
        p.ball((x, y, 22.9 - s * 1.5), .12 * s + .03, "steel", GRIJS, 10, 7)
    p.lathe([(3.3, 23.9), (3.75, 24.1), (3.85, 24.3), (3.7, 24.5), (0, 24.5)], "stone", creme, 48, (*M, 0)), p.lathe([(0, 23.88), (3.4, 23.9)], "paint", "#2f6fae", 48, (*M, 0))
    prof = np.array(curve([(3.35, 24.4), (3.75, 25.2), (3.7, 26.1), (3.0, 27.3), (1.8, 28.3), (.8, 29.2), (.32, 30.2)], 26))[:, :2]
    schubben(p, prof, (TURK, "#2f8fc0", "#46c8bc", GEEL_, "#2f8fc0", TURK))
    p.lathe([(.34, 30.1), (.45, 30.25), (.3, 30.5), (.10, 30.6), (.09, 31.2)], "gloss", GOLD, 18, (*M, 0))
    q = Part()                                               # the sun: a face with rays, on both sides
    q.lathe([(0, -.14), (.95, -.12), (1.02, 0), (.95, .12), (0, .14)], "glowpaint", rgb("#ffd23a", .6), 36)
    for k in range(16):
        a, l = 2 * PI * k / 16, (.95, .62)[k % 2]
        c, s = math.cos(a), math.sin(a)
        w = .17
        for z, o in ((.05, False), (-.05, True)):
            vel(q, "glowpaint", np.array([[((1.0) * c - w * s * e, (1.0) * s + w * c * e, z), ((1.0 + l) * c - .01 * s * e, (1.0 + l) * s + .01 * c * e, z)] for e in (-1, 1)]), rgb("#ffb52a", .6), None, om=not o)
    for z in (.15, -.15):
        for s in (-1, 1):
            ell(q, (s * .34, .22, z), (.09, .15, .04), "#4a2a1a", "gloss", 12, 9), ell(q, (s * .58, -.12, z), (.14, .09, .03), "#ff8a5a", "gloss", 12, 8)
        q.pipe([(.44 * math.cos(t), .02 + .42 * math.sin(t), z) for t in np.linspace(PI + .35, 2 * PI - .35, 13)], .045, "gloss", "#4a2a1a", 8)
    p.put(q, [(*M, 32.6)], R=STAND)
    # two posts with a handle, one on each side of the gate (the wheels themselves turn: slinger()): one child can do it, two do it better
    for sx in (-1, 1):
        x = sx * 2.8
        p.box(x - .25, x + .25, .55, 1.05, 0, .95, "stone", creme, .04), p.box(x - .3, x + .3, .5, 1.1, .9, 1.0, "gloss", (KORAAL, TURK)[sx > 0], .03), p.cyl((x, .8, 1.), (x, .8, 1.42), .09, "steel", GRIJS, 12)
        g.doos(x - .3, x + .3, .5, 1.1, 1.05)
        for k in range(3):
            a = np.linspace(-.8, .8, 9) + PI / 2
            p.pipe([(x + (.62 + .12 * k) * math.cos(t), .8 + (.62 + .12 * k) * math.sin(t), .05) for t in a], .02, "gloss", GEEL_, 6)
    g.plek.update(Slinger0=(2.8, .8, .02), Slinger1=(-2.8, .8, .02), Draai=(2.8, .8, 1.46), Optocht=(*M, SPOOR_Z), Wijzer=(*M, KLOK_Z), Top=(*M, 32.6))
    g.lamp(M[0], M[1], 4.4, 700, "#ffe0ae", .4), g.lamp(M[0], M[1] + 5.2, 11.4, 520, "#ffdca0", .3), g.lamp(M[0], M[1], 23.2, 420, "#ffd48a", .3)
    return g.klaar()


# ------------------------------------------------------------------ who walks in the parade: every animal faces the way it goes (+x), the origin between its feet
def poot(p, x, y, h, r, kl, voet=None):
    p.cyl((x, y, 0), (x, y, h), r, "gloss", kl, 12), p.lathe([(0, 0), (r * 1.35, 0), (r * 1.35, r * .5), (r, r * .8)], "gloss", voet or tone(kl, .8), 12, (x, y, 0))


def oog(p, x, y, z, r=.05):
    for s in (-1, 1):
        p.ball((x, y + s * abs(y or .14), z) if y else (x, s * .14, z), r, "gloss", WIT, 10, 7), p.ball((x + r * .7, (y or .14) * s, z), r * .55, "gloss", "#20262c", 8, 6)


def leeuw(p):
    ell(p, (-.05, 0, .72), (.46, .27, .30), "#f2b53a", "gloss", 20, 14)
    for x in (-.32, .24):
        for y in (-.15, .15):
            poot(p, x, y, .6, .075, "#f2b53a")
    for k in range(14):
        t = 2 * PI * k / 14
        ell(p, (.42, .30 * math.cos(t), 1.08 + .30 * math.sin(t)), (.12, .13, .13), "#b8561e", "gloss", 9, 7)
    ell(p, (.50, 0, 1.08), (.25, .27, .27), "#f7c452", "gloss", 18, 13), ell(p, (.74, 0, 1.0), (.10, .13, .09), "#fff0d0", "gloss", 12, 9), p.ball((.84, 0, 1.05), .045, "gloss", "#3a2418", 9, 7), oog(p, .69, .11, 1.17)
    p.pipe(curve([(-.48, 0, .8), (-.72, 0, .95), (-.78, 0, 1.25)], 8), .035, "gloss", "#f2b53a", 7), p.ball((-.78, 0, 1.3), .10, "gloss", "#b8561e", 10, 8)
    p.lathe([(.19, 0), (.21, .06), (.12, .26), (.0, .27)], "gloss", GOLD, 12, (.48, 0, 1.36))


def olifant(p):
    ell(p, (-.08, 0, .84), (.52, .36, .40), "#7fa6d8", "gloss", 20, 14)
    for x in (-.36, .22):
        for y in (-.2, .2):
            poot(p, x, y, .62, .11, "#7fa6d8")
    ell(p, (.48, 0, 1.14), (.28, .27, .29), "#8fb4e2", "gloss", 18, 13), oog(p, .70, .13, 1.22)
    for s in (-1, 1):
        ell(p, (.34, s * .36, 1.16), (.07, .24, .27), "#a8c8ee", "gloss", 14, 10), p.cyl((.68, s * .12, 1.02), (.84, s * .13, .98), .03, "gloss", WIT, 8, .012)
    p.pipe(curve([(.72, 0, 1.1), (.92, 0, .92), (.98, 0, .72), (1.12, 0, .66), (1.2, 0, .8)], 14), .075, "gloss", "#8fb4e2", 10)
    p.box(-.34, .16, -.30, .30, 1.18, 1.26, "fabric", ROOD_, .03), p.ball((-.09, 0, 1.30), .08, "gloss", GOLD, 10, 8)


def pinguin(p):
    ell(p, (0, 0, .58), (.27, .29, .44), "#2a3a56", "gloss", 18, 14), ell(p, (.09, 0, .54), (.22, .23, .37), WIT, "gloss", 18, 13), ell(p, (.02, 0, 1.08), (.22, .22, .21), "#2a3a56", "gloss", 16, 12), oog(p, .20, .09, 1.13, .045)
    p.cyl((.2, 0, 1.05), (.36, 0, 1.02), .06, "gloss", "#ff9a2a", 9, .01)
    for s in (-1, 1):
        ell(p, (.06, s * .13, .05), (.15, .09, .05), "#ff9a2a", "gloss", 10, 7), ell(p, (-.02, s * .33, .66), (.09, .05, .26), "#2a3a56", "gloss", 10, 8)
    p.lathe([(.20, 0), (.20, .03), (.13, .03), (.13, .25), (0, .25)], "gloss", ROOD_, 16, (.0, 0, 1.25))


def kikker(p):
    ell(p, (0, 0, .36), (.32, .30, .28), "#57b53c", "gloss", 18, 13), ell(p, (.10, 0, .32), (.24, .24, .22), "#d8f0a0", "gloss", 16, 12), ell(p, (.12, 0, .68), (.27, .31, .19), "#66c446", "gloss", 18, 12)
    for s in (-1, 1):
        p.ball((.17, s * .17, .85), .10, "gloss", "#66c446", 12, 9), p.ball((.24, s * .17, .87), .065, "gloss", WIT, 10, 7), p.ball((.29, s * .17, .87), .035, "gloss", "#20262c", 8, 6)
        ell(p, (-.12, s * .32, .20), (.24, .10, .17), "#4aa032", "gloss", 12, 9), ell(p, (.14, s * .36, .04), (.19, .10, .04), "#66c446", "gloss", 10, 7)
    p.pipe([(.36 * math.cos(t) + .02, .27 * math.sin(t) * 1.0, .64) for t in np.linspace(-1.1, 1.1, 11)], .018, "gloss", "#2a5a1e", 6)


def optocht(even):
    """Every other place of the ring; the two rings hop in turn."""
    p = Part()
    wie = (leeuw, pinguin, olifant, kikker)
    for k in range(6):
        q = Part()
        wie[(k * 2 + (0 if even else 1)) % 4](q)
        if k in (1, 4):                                      # a drum, a horn
            p_ = Part()
            p_.cyl((0, 0, 0), (0, 0, .22), .17, "gloss", (ROOD_, TURK)[k == 4], 20), p_.cyl((0, 0, .215), (0, 0, .235), .165, "paint", "#fdf6e4", 20)
            q.put(p_, [(.55, 0, .45)])
        a = 2 * PI * (k + (0 if even else .5)) / 6
        p.put(q, [(SPOOR_R * math.cos(a), SPOOR_R * math.sin(a), 0)], a + PI / 2)
    return p


def stoet():
    return {"Optocht0": optocht(True), "Optocht1": optocht(False)}


def slinger():
    """The wheel of the handle: lies flat, turns round its middle."""
    p = Part()
    p.pipe([(.40 * math.cos(t), .40 * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 33)], .045, "gloss", ROOD_, 10)
    for k in range(4):
        a = k * PI / 2
        p.cyl((0, 0, 0), (.40 * math.cos(a), .40 * math.sin(a), 0), .03, "steel", GRIJS, 8)
    p.lathe([(0, -.05), (.10, -.05), (.10, .05), (0, .08)], "gloss", GOLD, 16), p.cyl((.40, 0, .02), (.40, 0, .22), .035, "wood", TEAK, 10), p.ball((.40, 0, .25), .06, "gloss", GEEL_, 12, 9)
    return {"Slinger": p}


def wijzers():
    """The hands of the clock, pointing up, their axle at the origin, flat towards +y."""
    uit = {}
    for naam, l, b in (("Wijzergroot", 1.45, .10), ("Wijzerklein", .98, .14)):
        p = Part()
        p.box(-b / 2, b / 2, .10, .14, -.28, l - .25, "paint", "#1f2a3a", .01), p.put(Part().prism([(-b * 1.3, 0), (b * 1.3, 0), (0, .38)], 0, .04, "paint", "#1f2a3a"), [(0, .14, l - .30)], R=STAND)
        p.cyl((0, .08, 0), (0, .18, 0), .11, "gloss", GOLD, 16)
        uit[naam] = p
    return uit


def zonnebloem():
    """A sunflower taller than he is. The head is a model of its own: it looks at him (+y is its face, the origin where it hangs on its stem)."""
    p, rng = Part(), np.random.default_rng(77)
    p.pipe(curve([(0, 0, -.1), (.03, .0, .8), (-.02, .02, 1.6), (0, 0, 2.3)], 16), .042, "gloss", "#5a9a34", 8)
    for k, (z, a) in enumerate(((.45, .3), (.8, 2.6), (1.15, 4.7), (1.5, 1.2), (1.8, 3.5))):
        l, b, c, s = .62 - .05 * k, .21, math.cos(a), math.sin(a)
        K = np.array([[(l * u * c - b * math.sin(PI * min(1, u * .96 + .02)) * v * s, l * u * s + b * math.sin(PI * min(1, u * .96 + .02)) * v * c, z + .22 * math.sin(u * 2.2) - .16 * u * u + .05 * abs(v)) for u in np.linspace(0, 1, 7)] for v in (-1, 0, 1)])
        for o in (False, True):
            vel(p, "paint", K, rgb(tone("#5fa83a", rng.uniform(.9, 1.1))), None, om=o)
    q = Part()
    for ring, (n, r, l, y, kl) in enumerate(((17, .24, .34, .02, "#ffc41f"), (17, .22, .27, .055, "#ffd84a"))):
        for k in range(n):
            a = 2 * PI * (k + .5 * ring) / n + rng.uniform(-.05, .05)
            c, s, ll = math.cos(a), math.sin(a), l * rng.uniform(.9, 1.1)
            K = np.array([[((r + ll * u) * c - .075 * math.sin(PI * min(1, .14 + u * .86)) * v * s, y + .10 * u * u - .02 * abs(v), (r + ll * u) * s + .075 * math.sin(PI * min(1, .14 + u * .86)) * v * c) for u in np.linspace(0, 1, 5)] for v in (-1, 0, 1)])
            for o in (False, True):
                vel(q, "paint", K, rgb(tone(kl, rng.uniform(.92, 1.06))), None, om=o)
    d = Part()
    d.lathe([(.0, -.10), (.14, -.09), (.27, .0), (.29, .05), (.24, .10), (.12, .125), (0, .13)], "paint", "#6a3d1c", 26)
    for k in range(70):                                      # seeds in a spiral, as in a real one
        r, a = .245 * math.sqrt((k + .5) / 70), k * 2.39996
        d.ball((r * math.cos(a), r * math.sin(a), .115 - .35 * r * r), .016, "paint", ("#8a5426", "#4a2a14")[k % 2], 6, 4)
    for s in (-1, 1):
        d.ball((s * .085, .05, .125), .032, "gloss", WIT, 10, 7), d.ball((s * .085, .05, .15), .018, "gloss", "#20262c", 8, 6)
    d.pipe([(.11 * math.cos(t), .02 + .10 * math.sin(t), .115) for t in np.linspace(PI + .3, 2 * PI - .3, 9)], .012, "gloss", "#20262c", 6)
    q.put(d, [(0, .02, 0)], R=STAND)
    q.cyl((0, -.09, 0), (0, -.22, -.10), .05, "gloss", "#5a9a34", 8)
    return {"Zonnestengel": p, "Zonnekop": q}


def perronklok(p, x, y, z, yaw=0.):
    """A station clock on an arm, two faces."""
    q = Part()
    q.lathe([(0, -.16), (.40, -.16), (.44, -.12), (.44, .12), (.40, .16), (0, .16)], "gloss", NAVY, 28)
    for e in (-1, 1):
        q.lathe([(0, .165), (.37, .165)] if e > 0 else [(.37, -.165), (0, -.165)], "lamp", rgb("#fff6dc"), 24)
        for k in range(12):
            t = k * PI / 6
            q.box(.31 * math.cos(t) - .014, .31 * math.cos(t) + .014, .31 * math.sin(t) - .014, .31 * math.sin(t) + .014, *sorted((e * .166, e * .176)), "paint", "#20262c", 0)
        for t, l in ((2.0, .28), (.6, .20)):
            q.pipe([(0, 0, e * .178), (l * math.cos(t), l * math.sin(t), e * .178)], .014, "paint", "#20262c", 5)
    p.put(q, [(x, y, z)], yaw, R=STAND)


def zonnestation():
    """The little station: yellow walls with white corners, a roof of scales with a sun in its gable, a long canopy on turquoise posts over the platform, flower pots, a bell."""
    B, D, H = 16., 6.4, 4.1
    g = Huis("Zonnestation", B, D, 5110)
    p, rng = g.p, g.rng
    vloer, geel, creme = .80, "#ffd566", "#fbf1dc"
    # the platform follows the curve of the rails (the oval of 128 by 104 round the village; this front lies at (-12, -96.4) and looks at them); x to the right of whoever looks at the front is west
    X0, X1 = -24., 21.
    def rand_(x):                                            # how far the platform reaches: 1.8 m from the middle of the rails
        w = -(np.asarray(x, float)) - 12.
        y = 104. * np.sqrt(1 - (w / 128.) ** 2)
        k = np.hypot(w / 128. ** 2, y / 104. ** 2)
        return y - 1.8 * (y / 104. ** 2) / k - 96.4
    xs_ = np.linspace(X0, X1, 46)
    def strook(y0, y1, z0, z1, mat, col, u=None):            # a slab between two lines along the platform
        for i in range(len(xs_) - 1):
            x0, x1 = xs_[i], xs_[i + 1]
            f0, f1, h0, h1 = y0(x0), y0(x1), y1(x0), y1(x1)
            p.prism([(x0, f0), (x1, f1), (x1, h1), (x0, h0)], z0, z1, mat, col[i % len(col)] if isinstance(col, (list, tuple)) and not isinstance(col[0], float) else col)
    nul = lambda x: -.10
    strook(nul, lambda x: rand_(x) - .14, -.6, vloer - .12, "stone", "#cfc4ac"), strook(nul, rand_, vloer - .14, vloer, "stone", ("#e9dfc8", "#e2d6bb"))
    strook(lambda x: rand_(x) - .60, lambda x: rand_(x) - .42, vloer - .01, vloer + .012, "paint", WIT), strook(lambda x: rand_(x) - .34, lambda x: rand_(x) - .08, vloer - .01, vloer + .012, "gloss", (TURK, KORAAL, GEEL_))
    for i in range(0, 45, 3):
        g.doos(xs_[i], xs_[i + 3], -.1, float(min(rand_(xs_[i]), rand_(xs_[i + 3]))), vloer, 0, True)
    for x0, x1 in ((X0, -B / 2 - .3), (B / 2 + .3, X1)):
        p.box(x0, x1, -.62, -.08, -.4, .42, "stone", "#d8ccb2", .03), g.doos(x0, x1, -.62, -.05, .42, 0, True)
    for x, e in ((X0, -1), (X1, 1)):
        a, b = sorted((x, x + e * .55))
        h = float(rand_(x)) - .3
        p.box(a, b, .1, h, -.4, .42, "stone", "#d8ccb2", .03), g.doos(a, b, .1, h, .42, 0, True)
    # the walls: front with three round-topped openings, the middle one is the way through
    gaten = [(-6.1, -4.1, 1.55, 2.7), (-2.6, -.9, 1.55, 2.7), (.9, 2.6, 1.55, 2.7), (4.1, 6.1, 1.55, 2.7)]
    def wand(q, w, openingen, deur):
        """A front of width w with round windows of glass that glow and a door."""
        q.box(-w / 2, w / 2, -.30, 0., vloer - .8, vloer + H, "stuc", geel, 0)
        for x0, x1, z0, z1 in openingen:
            r = (x1 - x0) / 2
            q.prism([(x0, z0 + vloer), (x1, z0 + vloer), (x1, z1 + vloer)] + [(x, z + vloer) for x, z in boog(x0, x1, z1, r * .8, 12)[::-1][1:-1]] + [(x0, z1 + vloer)], .0, .03, "glowpaint", rgb("#ffe6a6", .55)) if False else None
            K = [(x0, z0 + vloer), (x1, z0 + vloer), (x1, z1 + vloer)] + [(x, z + vloer) for x, z in boog(x0, x1, z1, r * .8, 12)[::-1][1:-1]] + [(x0, z1 + vloer)]
            upright(q, np.array(K), (), .0, .03, "glowpaint", rgb("#ffe2a0", .5))
            lijn(q, K + [K[0]], .16, .10, .10, "gloss", WIT)
            q.box((x0 + x1) / 2 - .03, (x0 + x1) / 2 + .03, .03, .08, z0 + vloer, z1 + vloer + r * .8, "gloss", WIT, 0), q.box(x0, x1, .03, .08, vloer + (z0 + z1) / 2 + .3, vloer + (z0 + z1) / 2 + .36, "gloss", WIT, 0)
            q.box(x0 - .12, x1 + .12, .0, .34, z0 + vloer - .34, z0 + vloer - .06, "wood", (TURK, KORAAL)[int(abs(x0 * 3)) % 2], .02)
            for k in range(7):                               # geraniums in the window box
                q.ball((x0 + .1 + k * (x1 - x0 - .2) / 6, .18 + .05 * (k % 2), z0 + vloer + .04 + .05 * (k % 3)), .13, "leaf", tone("#4a9a34", rng.uniform(.85, 1.1)), 7, 5)
                q.ball((x0 + .1 + k * (x1 - x0 - .2) / 6, .27, z0 + vloer + .10 + .05 * (k % 3)), .075, "gloss", (ROOD_, "#ff8ac0", WIT)[k % 3], 7, 5)
        if deur is not None:
            x0, x1 = deur
            K = [(x0, vloer), (x1, vloer), (x1, vloer + 2.2)] + [(x, z + vloer) for x, z in boog(x0, x1, 2.2, .5, 10)[::-1][1:-1]] + [(x0, vloer + 2.2)]
            upright(q, np.array(K), (), .0, .06, "wood", TURK), lijn(q, K[1:] + [K[0]], .16, .12, .12, "gloss", WIT)
            for e in (-1, 1):
                m = (x0 + x1) / 2 + e * (x1 - x0) / 4
                q.box(m - .22, m + .22, .06, .09, vloer + 1.2, vloer + 2.1, "glowpaint", rgb("#ffe2a0", .5), 0), q.box(m - .24, m + .24, .06, .09, vloer + .25, vloer + .95, "wood", tone(TURK, .8), .01), q.ball(((x0 + x1) / 2 + e * .10, .12, vloer + 1.05), .045, "gloss", GOLD, 9, 7)
    v = Part()
    wand(v, B, gaten[:2] + gaten[2:], None)
    p.put(v, [(0, 0, 0)], 0.)
    d_ = Part()
    lijn(d_, [(-.72, vloer), (-.72, vloer + 2.2)] + [(x, z + vloer) for x, z in boog(-.72, .72, 2.2, .5, 10)[1:-1]] + [(.72, vloer + 2.2), (.72, vloer)], .16, .12, .12, "gloss", WIT)
    upright(d_, np.array([(-.72, vloer), (.72, vloer), (.72, vloer + 2.2)] + [(x, z + vloer) for x, z in boog(-.72, .72, 2.2, .5, 10)[::-1][1:-1]] + [(-.72, vloer + 2.2)]), (), .0, .05, "wood", TURK)
    for e in (-1, 1):
        d_.box(e * .36 - .22, e * .36 + .22, .05, .08, vloer + 1.2, vloer + 2.1, "glowpaint", rgb("#ffe2a0", .5), 0), d_.ball((e * .08, .11, vloer + 1.05), .045, "gloss", GOLD, 9, 7)
    p.put(d_, [(0, 0, 0)], 0.)
    a_ = Part()
    wand(a_, B, [(-6.1, -4.1, 1.55, 2.7), (4.1, 6.1, 1.55, 2.7), (-3.3, -1.7, 1.55, 2.7), (1.7, 3.3, 1.55, 2.7)], (-.8, .8))
    p.put(a_, [(0, -D, 0)], PI)
    for e in (-1, 1):
        z_ = Part()
        wand(z_, D - .6, [(-1.9, -.5, 1.55, 2.7), (.5, 1.9, 1.55, 2.7)], None)
        p.put(z_, [(e * B / 2, -D / 2, 0)], -e * PI / 2)
    for sx in (-1, 1):                                       # white corners of blocks
        for yy in (-.02, -D + .02):
            for k in range(7):
                w = (.62, .44)[k % 2]
                x0, x1 = sorted((sx * (B / 2 + .06), sx * (B / 2 - w)))
                y0, y1 = (yy - w + .1, yy + .08) if yy > -1 else (yy - .08, yy + w - .1)
                p.box(x0, x1, y0, y1, vloer - .8 + k * .70 + .01, vloer - .8 + (k + 1) * .70 - .02, "stone", creme, .03)
    p.box(-B / 2 - .22, B / 2 + .22, -D - .22, .22, vloer + H, vloer + H + .22, "stone", creme, .04)
    g.doos(-B / 2, B / 2, -D, 0., vloer + H + .2)
    # the roof: a hip with rows of scales, a gable with a sun over the platform
    z0 = vloer + H + .22
    n = 9
    for k in range(n):
        t0, t1 = k / n, (k + 1) / n
        kl = tone(("#2f8fc0", TURK, "#2f8fc0", "#46c8bc")[k % 4], rng.uniform(.95, 1.04))
        f_ = lambda t: (B / 2 + .55 - 3.6 * t, D / 2 + .55 - 3.6 * t * (D / 2 + .3) / 3.6, z0 + 2.5 * t ** .9)
        (bx, by, bz), (tx, ty, tz) = f_(t0), f_(t1)
        lo = [(-bx, -by), (bx, -by), (bx, by), (-bx, by)]
        hi = [(-tx, -max(ty, .05)), (tx, -max(ty, .05)), (tx, max(ty, .05)), (-tx, max(ty, .05))]
        for i in range(4):
            j = (i + 1) % 4
            m = 2 if i % 2 else 12
            K = np.array([[tuple(np.array(lo[i]) + (np.array(lo[j]) - lo[i]) * u) + (bz + .05,) for u in np.linspace(0, 1, m)], [tuple(np.array(hi[i]) + (np.array(hi[j]) - hi[i]) * u) + (tz,) for u in np.linspace(0, 1, m)]])
            K[..., 1] -= D / 2
            vel(p, "gloss", K, rgb(kl), None, om=False)
            q0, q1 = np.array(lo[i]), np.array(lo[j])       # the lower edge of the row, so it casts a line
            p.pipe([(q0[0], q0[1] - D / 2, bz + .04), (q1[0], q1[1] - D / 2, bz + .04)], .035, "gloss", tone(kl, .8), 6)
    p.pipe([(-B / 2 + 3.05, -D / 2, z0 + 2.52), (B / 2 - 3.05, -D / 2, z0 + 2.52)], .12, "gloss", GOLD, 10)
    for e in (-1, 1):
        p.lathe([(.16, 0), (.2, .1), (.08, .25), (.05, .7), (0, .75)], "gloss", GOLD, 12, (e * (B / 2 - 3.05), -D / 2, z0 + 2.5))
    k_ = Part()                                              # the gable
    top = [(-2.6, z0), (2.6, z0), (2.6, z0 + .8), (1.9, z0 + 1.0), (1.6, z0 + 1.9), (.7, z0 + 2.3), (0, z0 + 2.9), (-.7, z0 + 2.3), (-1.6, z0 + 1.9), (-1.9, z0 + 1.0), (-2.6, z0 + .8)]
    [upright(k_, np.array([(b[0], z0), (a[0], z0), a, b]), (), 0., .42, "stuc", "#ff9f86") for a, b in zip(top[2:-1], top[3:])], lijn(k_, top[2:] + [], .16, .5, .06, "stone", creme)
    p.put(k_, [(0, .16, 0)], 0.)
    s_ = Part()
    s_.lathe([(0, 0), (.62, .0), (.66, .06), (.5, .14), (0, .18)][::-1] if False else [(.66, 0), (.64, .08), (.45, .15), (0, .18)], "glowpaint", rgb("#ffd23a", .5), 30)
    for k in range(16):
        t, l = 2 * PI * k / 16, (.62, .40)[k % 2]
        s_.prism([(.70 * math.cos(t) - .09 * math.sin(t), .70 * math.sin(t) + .09 * math.cos(t)), (.70 * math.cos(t) + .09 * math.sin(t), .70 * math.sin(t) - .09 * math.cos(t)), ((.70 + l) * math.cos(t), (.70 + l) * math.sin(t))][::-1], 0, .05, "glowpaint", rgb("#ffb52a", .4))
    p.put(s_, [(0, .16, z0 + 1.35)], 0., R=STAND)
    # the canopy over the platform: turquoise posts with curls, a roof of glass and white iron, a scalloped edge
    zc = vloer + 3.35
    luif = lambda x: float(rand_(x)) - .55                    # how far the canopy comes
    yp = lambda x: .45 + (luif(x) - .45) * .52
    for x in (-21.5, -16., -10.5, 10.5, 16.):
        p.lathe([(.20, 0), (.20, .14), (.10, .28), (.08, 2.9), (.15, 3.1), (.17, 3.35)], "gloss", TURK, 14, (x, yp(x), vloer)), g.doos(x - .14, x + .14, yp(x) - .15, yp(x) + .15, zc + .3)
        y_, b_ = yp(x), (luif(x) - .45) / 2 - .1
        for e in (-1, 1):
            p.pipe([(x, y_, vloer + 2.45), (x, y_ + e * .35 * b_, vloer + 2.75), (x, y_ + e * .7 * b_, vloer + 3.25), (x, y_ + e * b_, vloer + 3.30)], .035, "gloss", TURK, 7), p.pipe([(x + e * .06, y_, vloer + 2.5), (x + e * .6, y_, vloer + 2.95), (x + e * 1.1, y_, vloer + 3.28)], .03, "gloss", TURK, 7)
    lx = np.arange(X0 + 1., X1 - .4, 1.)
    y0 = .45
    for k in range(len(lx) - 1):
        a, b = lx[k], lx[k + 1]
        t = np.linspace(0, 1, 7)
        K = np.array([[(x, y0 + (luif(x) - y0) * u, zc + .12 + .42 * math.sin(PI * u)) for u in t] for x in (a, b)])
        for o in (False, True):
            vel(p, "fabric", K, rgb((GEEL_, WIT)[k % 2]), None, om=o)
        for zij in (0, 1):
            r_ = np.array([[(a + (b - a) * u, (y0, luif(a + (b - a) * u))[zij], zc + .13 - v * (.14 + .16 * math.sin(PI * u))) for u in np.linspace(0, 1, 6)] for v in (0, 1)])
            for o in (False, True):
                vel(p, "fabric", r_, rgb((GEEL_, WIT)[k % 2]), None, om=o)
    for u, z in ((0., .08), (.5, .50), (1., .08)):
        p.pipe([(x, y0 + (luif(x) - y0) * u, zc + z) for x in lx], .045, "gloss", WIT, 8)
    for x in np.arange(X0 + 2., X1 - 1., 3.):
        p.ball((x, luif(x), zc - .16), .07, "lamp", rgb("#ffe0a0"), 9, 7)
    # on the platform: benches, tubs with orange trees, trunks, the clock, the bell beside the door
    for x in (-18.8, -13.2, 13.2):
        for k in range(4):
            p.box(x - .9, x + .9, .85 + k * .13, .95 + k * .13, vloer + .44, vloer + .49, "wood", KORAAL, .01)
        for k in range(3):
            p.box(x - .9, x + .9, .74, .79, vloer + .58 + k * .15, vloer + .69 + k * .15, "wood", KORAAL, .01)
        for e in (-.75, .75):
            p.box(x + e - .03, x + e + .03, .74, 1.32, vloer, vloer + .44, "gloss", WIT, 0), p.box(x + e - .03, x + e + .03, .70, .76, vloer + .4, vloer + 1.0, "gloss", WIT, 0)
        g.doos(x - .95, x + .95, .7, 1.4, vloer + .5, 0, True)
    for x in (-23., -9.2, 9.2, 18.8):
        p.lathe([(.30, 0), (.42, .5), (.46, .56), (.40, .58), (.38, .5), (0, .5)], "gloss", (TURK, KORAAL)[int(x) % 2], 20, (x, 1.1, vloer)), p.cyl((x, 1.1, vloer + .4), (x, 1.1, vloer + 1.35), .05, "bark", "#7a5a3c", 8)
        for k in range(16):
            u, w_, r_ = rng.uniform(0, 2 * PI), rng.uniform(-1, 1), .42
            p.ball((x + r_ * math.cos(u) * math.sqrt(1 - w_ * w_), 1.1 + r_ * math.sin(u) * math.sqrt(1 - w_ * w_), vloer + 1.75 + r_ * w_), .24, "leaf", tone("#3f8f36", rng.uniform(.82, 1.12)), 8, 6)
        for k in range(9):
            u, w_, r_ = rng.uniform(0, 2 * PI), rng.uniform(-.8, .8), .64
            p.ball((x + r_ * math.cos(u) * math.sqrt(1 - w_ * w_), 1.1 + r_ * math.sin(u) * math.sqrt(1 - w_ * w_), vloer + 1.75 + r_ * w_), .075, "gloss", "#ff9a1e", 9, 7)
        g.doos(x - .42, x + .42, .68, 1.52, vloer + .58)
    perronklok(p, -7.2, 2.35, vloer + 2.65), p.cyl((-7.2, 2.35, vloer + 3.05), (-7.2, 2.35, zc + .4), .03, "gloss", NAVY, 8)
    x = 1.5                                                  # the bell, its cord hangs where he can reach it
    p.pipe([(x, .0, vloer + 2.15), (x, .28, vloer + 2.32), (x, .52, vloer + 2.25)], .03, "gloss", NAVY, 8), p.lathe([(.17, 0), (.165, .02), (.11, .12), (.085, .24), (0, .28)], "gloss", GOLD, 20, (x, .52, vloer + 1.95)), p.ball((x, .52, vloer + 1.95), .035, "steel", GRIJS, 9, 7), p.pipe([(x, .52, vloer + 1.93), (x + .01, .52, vloer + 1.5), (x, .52, vloer + 1.12)], .014, "fabric", "#e8dcc0", 6), p.ball((x, .52, vloer + 1.08), .05, "gloss", ROOD_, 10, 8)
    for cx in (-15.9, 16.2):                                 # the name on both ends of the platform, over the benches
        p.box(cx - 1.6, cx + 1.6, .50, .60, vloer + 1.75, vloer + 2.45, "gloss", NAVY, .03)
        for q_ in (-1.3, 1.3):
            p.box(cx + q_ - .05, cx + q_ + .05, .40, .50, vloer, vloer + 2.5, "gloss", WIT, 0)
        w_ = Part()
        schrijf(w_, "ZONNEDORP", 2.9, .42, WIT)
        p.put(w_, [(cx - 1.45, .60, vloer + 1.89)], 0.)
        g.doos(cx - 1.5, cx + 1.5, .38, .62, vloer + 2.5, vloer + 1.7)
    g.plek.update(Perronbel=(1.5, 1.0, vloer + .02), Perron=(2., 3.2, vloer), Bel=(1.5, .52, vloer + 2.1))
    g.lamp(-16., 2.4, vloer + 3.1, 420, "#ffe0ae", .3), g.lamp(0., 2.4, vloer + 3.1, 520, "#ffe0ae", .3), g.lamp(13.5, 2.4, vloer + 3.1, 380, "#ffe0ae", .3)
    return g.klaar()


def zomerwagen():
    """The open summer carriage behind the steam train: five rows of benches under a striped roof, flower boxes along the sides, a sun on its tail. Front to +x, z=0 on the rail head;
    bogies and wheels are those of the library (they turn)."""
    p, rng = Part(), np.random.default_rng(5120)
    L, W, vl = 5.35, 1.36, 1.14
    p.box(-L, L, -W, W, vl - .26, vl - .06, "gloss", ROOD_, .04), p.box(-L + .02, L - .02, -W + .02, W - .02, vl - .06, vl, "wood", TEAK, .01)
    for k in range(18):
        x = -L + .3 + k * (2 * L - .6) / 17
        p.box(x - .005, x + .005, -W + .04, W - .04, vl, vl + .004, "wood", "#7a5a3c", 0)
    for s in (-1, 1):                                        # gold line, footboard, frame
        p.box(-L, L, *sorted((s * W, s * (W + .015))), vl - .19, vl - .14, "gloss", GOLD, 0), p.box(-L + .5, L - .5, *sorted((s * (W - .06), s * (W + .30))), vl - .56, vl - .51, "wood", TEAK, .01)
        for x in np.linspace(-L + .9, L - .9, 6):
            p.pipe([(x, s * (W - .05), vl - .26), (x, s * (W + .02), vl - .5), (x, s * (W + .28), vl - .53)], .018, "steel", NAVY, 6)
        p.box(-L + .3, L - .3, *sorted((s * .52, s * .62)), vl - .52, vl - .26, "steel", NAVY, .01)
    # sides: low panels with suns between the seats, boxes full of flowers on top; open where one gets in
    xs = np.linspace(-3.7, 3.7, 5)
    for s in (-1, 1):
        for i, x in enumerate(xs):
            q = Part()
            q.box(-.52, .52, -.05, .0, 0, .56, "gloss", (GEEL_, TURK)[i % 2], .015), q.box(-.56, .56, -.07, .02, .54, .60, "gloss", WIT, .01), q.box(-.56, .56, -.07, .02, 0, .05, "gloss", WIT, .01)
            q.lathe([(.15, 0), (.13, .02), (0, .03)], "gloss", (ROOD_, GEEL_)[i % 2], 18, (0, 0, 0)) if False else None
            z_ = Part()
            z_.lathe([(.14, 0), (.12, .02), (0, .03)], "gloss", (ROOD_, GEEL_)[i % 2], 18)
            for k in range(10):
                t = 2 * PI * k / 10
                z_.box(.17, .23, -.018, .018, 0, .014, "gloss", (ROOD_, GEEL_)[i % 2], 0) if k == 0 else z_.pipe([(.17 * math.cos(t), .17 * math.sin(t), .008), (.23 * math.cos(t), .23 * math.sin(t), .008)], .015, "gloss", (ROOD_, GEEL_)[i % 2], 5)
            q.put(z_, [(0, .0, .30)], 0., R=STAND)
            q.box(-.50, .50, .02, .26, .30, .52, "wood", "#8a5a34", .02)
            for k in range(9):
                q.ball((-.42 + k * .105, .14 + .05 * (k % 2), .54 + .04 * (k % 3)), .095, "leaf", tone("#4a9a34", rng.uniform(.85, 1.1)), 7, 5)
                q.ball((-.42 + k * .105, .20 - .08 * (k % 2), .62 + .04 * (k % 3)), .055, "gloss", ("#ff8ac0", GEEL_, WIT, ROOD_)[k % 4], 7, 5)
            p.put(q, [(x + .62, s * W, vl)], 0. if s > 0 else PI)
    # benches across with curved backs, facing ahead; cushions in turn coral and turquoise
    for i, x in enumerate(xs):
        for s in (-1, 1):
            y0, y1 = sorted((s * .20, s * 1.22))
            p.box(x - .24, x + .24, y0, y1, vl + .36, vl + .42, "wood", TEAK, .015), p.box(x - .22, x + .23, y0 + .02, y1 - .02, vl + .42, vl + .50, "fabric", (KORAAL, TURK)[i % 2], .03)
            for k in range(5):
                u = k / 4
                p.box(x - .27 - .10 * u, x - .235 - .10 * u, y0, y1, vl + .52 + .115 * k, vl + .61 + .115 * k, "wood", TEAK, .01)
            for y in (y0 + .05, y1 - .05):
                p.pipe([(x + .18, y, vl), (x + .2, y, vl + .36)], .022, "gloss", WIT, 6), p.pipe([(x - .18, y, vl), (x - .22, y, vl + .42), (x - .36, y, vl + 1.08)], .022, "gloss", WIT, 6)
    # posts, the roof in stripes with its scallops, little lamps, flags
    for x in (-L + .12, -2.75, 0., 2.75, L - .12):
        for s in (-1, 1):
            p.cyl((x, s * (W - .07), vl), (x, s * (W - .07), vl + 2.12), .035, "gloss", WIT, 9), p.ball((x, s * (W - .07), vl + 1.0), .055, "gloss", GOLD, 9, 7)
            p.pipe([(x, s * (W - .07), vl + 1.75), (x, s * (W - .30), vl + 2.02), (x, s * (W - .62), vl + 2.16)], .02, "gloss", WIT, 6)
    m, zd = 22, vl + 2.10
    for k in range(m):
        a, b = -L - .25 + (2 * L + .5) * k / m, -L - .25 + (2 * L + .5) * (k + 1) / m
        K = np.array([[(x, (W + .26) * math.sin(u), zd + .52 * math.cos(u) ** .8) for u in np.linspace(-PI / 2 + 1e-3, PI / 2 - 1e-3, 15)] for x in (a, b)])
        for o in (False, True):
            vel(p, "fabric", K - (np.array([0, 0, .012]) if o else 0), rgb((ROOD_, WIT)[k % 2]), None, om=o)
        for s in (-1, 1):
            r_ = np.array([[(a + (b - a) * u, s * (W + .262), zd + .01 - v * (.10 + .15 * math.sin(PI * u))) for u in np.linspace(0, 1, 6)] for v in (0, 1)])
            for o in (False, True):
                vel(p, "fabric", r_, rgb((ROOD_, WIT)[k % 2]), None, om=o)
    for s in (-1, 1):
        p.pipe([(-L - .25, s * (W + .26), zd + .01), (L + .25, s * (W + .26), zd + .01)], .022, "gloss", GOLD, 7)
        for k in range(11):
            p.ball((-L + .1 + k * (2 * L - .2) / 10, s * (W + .1), zd - .10), .045, "lamp", rgb(("#ffe0a0", "#ff9a8a", "#a8e8d8")[k % 3]), 8, 6)
    for e in (-1, 1):                                        # the ends: a rail, buffers, the sun on the tail
        x = e * L
        for z in (.35, .65, .95):
            p.pipe([(x - e * .03, -W + .1, vl + z), (x - e * .03, W - .1, vl + z)], .022, "gloss", WIT, 7)
        for y in np.linspace(-W + .1, W - .1, 9):
            p.cyl((x - e * .03, y, vl), (x - e * .03, y, vl + .95), .014, "gloss", WIT, 6)
        for s in (-1, 1):
            p.cyl((x, s * .85, vl - .16), (x + e * .30, s * .85, vl - .16), .05, "steel", GRIJS, 9), p.cyl((x + e * .28, s * .85, vl - .16), (x + e * .33, s * .85, vl - .16), .16, "steel", NAVY, 18)
        p.cyl((x, 0, vl - .18), (x + e * .45, 0, vl - .18), .05, "steel", NAVY, 8)
    z_ = Part()
    z_.lathe([(.40, 0), (.38, .06), (.26, .11), (0, .13)], "glowpaint", rgb("#ffd23a", .55), 28)
    for k in range(14):
        t, l = 2 * PI * k / 14, (.32, .20)[k % 2]
        z_.prism([(.42 * math.cos(t) - .06 * math.sin(t), .42 * math.sin(t) + .06 * math.cos(t)), (.42 * math.cos(t) + .06 * math.sin(t), .42 * math.sin(t) - .06 * math.cos(t)), ((.42 + l) * math.cos(t), (.42 + l) * math.sin(t))][::-1], 0, .04, "glowpaint", rgb("#ffb52a", .4))
    p.put(z_, [(-L - .02, 0, vl + .52)], PI / 2, R=STAND)
    for s in (-1, 1):
        p.cyl((L - .1, s * 1.1, zd + .1), (L - .1, s * 1.1, zd + 1.0), .016, "gloss", GOLD, 7), p.ball((L - .1, s * 1.1, zd + 1.02), .035, "gloss", GOLD, 8, 6)
    return {"Zomerwagen": p}


PLEIN = 26.                                                  # the square: how far from the tower


def zonneplein():
    """The square: a sun of stone round the tower. Its rays run to the edge, waves of blue tiles lie round it, and a hopscotch and a snail to jump on."""
    p, rng = Part(), np.random.default_rng(5130)
    m = 96
    ringen = [(5.9, 6.5, (WIT,)), (6.5, 8.2, (TURK, "#2f8fc0")), (8.2, 8.7, (WIT,))] + [(8.7 + 1.35 * k, 8.7 + 1.35 * (k + 1), None) for k in range(8)] + [(19.5, 20.0, (WIT,)), (20.0, 21.6, (TURK, "#46c8bc", "#2f8fc0")), (21.6, 22.0, (WIT,)), (22.0, 23.3, ("#e9d3a2", "#dcc08a")), (23.3, 24.6, ("#dcc08a", "#e9d3a2")), (24.6, PLEIN, ("#e9d3a2", "#d2b47c"))]
    for i, (r0, r1, kl) in enumerate(ringen):
        for k in range(m):
            t = np.linspace(2 * PI * k / m, 2 * PI * (k + 1) / m, 3)
            if kl is None:                                   # rays that get narrower outwards: sixteen of them
                r, u = (r0 + r1) / 2, abs(((k + .5) / m * 16) % 1 - .5) * 2
                straal = u > .12 + .80 * (r - 8.7) / 10.8
                c = ("#ffc83a", "#f6a93a")[int((k + .5) / m * 16 + .5) % 2] if straal else ("#f8ecd0", "#f3e2bd")[(k + i) % 2]
            else:
                c = kl[(k + (i % 2)) % len(kl)] if len(kl) > 1 else kl[0]
            K = np.array([[(r * math.cos(a), r * math.sin(a), .055) for a in t] for r in (r0, r1 - .015)])
            vel(p, "stone", K, rgb(tone(c, rng.uniform(.93, 1.05))), None, om=False)
    p.lathe([(PLEIN + .35, -.25), (PLEIN + .35, .05), (PLEIN + .2, .085), (PLEIN - .02, .055)], "stone", "#d8ccb0", 128)
    # a hopscotch on the south side, a snail of coloured stones in the south-east
    for k in range(9):
        dubbel = k in (3, 6)
        for e in ((-.42, .42) if dubbel else (0,)):
            p.box(-9. + e - .38, -9. + e + .38, 10.2 + k * .82 - .36, 10.2 + k * .82 + .36, .04, .064, "paint", (KORAAL, GEEL_, TURK, "#ff8ac0")[k % 4], 0)
    for k in range(34):
        t = .55 * math.sqrt(k + 1) * 2.1
        r = .42 * t * .55
        x, y = 13. + r * math.cos(t), 9.5 + r * math.sin(t)
        p.lathe([(.27, .04), (.26, .066), (0, .068)], "paint", (KORAAL, GEEL_, TURK, "#ff8ac0", "#a78ae0")[k % 5], 10, (x, y, 0))
    return {"Zonneplein": p}


def zonnespoor():
    """The track of the little train: an oval of 128 by 104 m round the village, a bed of stones, wooden sleepers that do not lie quite straight, two rails with a shiny head."""
    p, rng = Part(), np.random.default_rng(5140)
    t = np.linspace(0, 2 * PI, 721)
    fijn = np.concatenate([[0], np.cumsum(np.hypot(np.diff(128. * np.cos(t)), np.diff(104. * np.sin(t))))])
    def op(s):
        a = np.interp(np.asarray(s) % fijn[-1], fijn, t)
        n = np.column_stack([np.cos(a) / 128., np.sin(a) / 104.])
        return np.column_stack([128. * np.cos(a), 104. * np.sin(a)]), n / np.linalg.norm(n, axis=1)[:, None]
    L = fijn[-1]
    k = int(round(L / 1.6))                                  # the bed: a low bank with a soft, uneven foot
    c, n = op(np.arange(k + 1) * L / k)
    dw = np.array([-2.35, -1.95, -1.55, -.9, 0, .9, 1.55, 1.95, 2.35])
    dz = np.array([-.12, .03, .10, .115, .105, .115, .10, .03, -.12])
    K = np.zeros((k + 1, len(dw), 3))
    for j in range(len(dw)):
        w = dw[j] + (rng.uniform(-.14, .14, k + 1) if j in (0, 1, 7, 8) else 0)
        z = dz[j] + (rng.uniform(-.015, .02, k + 1) if 0 < j < 8 else 0)
        w, z = np.broadcast_to(w, k + 1).copy(), np.broadcast_to(z, k + 1).copy()
        w[-1], z[-1] = w[0], z[0]
        K[:, j, :2], K[:, j, 2] = c + n * w[:, None], z
    vel(p, "stone", K, rgb("#a79c8b"), None, om=True)
    m = 5200                                                 # loose stones on it
    c2, n2 = op(rng.uniform(0, L, m))
    w = rng.uniform(-1.9, 1.9, m)
    q = c2 + n2 * w[:, None]
    r = rng.uniform(.035, .085, m)
    z = np.interp(np.abs(w), [0, 1.55, 1.95], [.11, .10, .03])
    a = rng.uniform(0, PI, m)
    d = np.column_stack([np.cos(a), np.sin(a)]) * r[:, None]
    for toon in range(4):
        i = (np.arange(m) % 4) == toon
        balk_(p, np.column_stack([q - d, z])[i], np.column_stack([q + d, z])[i], (.09, .09), tone("#b0a593", (.72, .88, 1.0, 1.14)[toon]), rng, "stone")
    k = int(round(L / .74))                                  # sleepers
    c, n = op(np.arange(k) * L / k)
    b = 1.26 + rng.uniform(-.05, .05, k)
    schuin = np.column_stack([-n[:, 1], n[:, 0]]) * rng.uniform(-.03, .03, k)[:, None]
    soort = rng.integers(0, 4, k)
    for toon in range(4):
        i = soort == toon
        balk_(p, np.column_stack([c - n * b[:, None] - schuin, np.full(k, .115)])[i], np.column_stack([c + n * b[:, None] + schuin, np.full(k, .115)])[i], (.25, .13), tone("#6f4d31", (.78, .92, 1.05, 1.2)[toon]), rng)
    k = 480                                                  # the rails: foot, web and head; chairs on every third sleeper would not be seen from where he looks
    c, n = op(np.arange(k + 1) * L / k)
    for e in (-.72, .72):
        for i in range(0, k, 20):                            # in lengths, as real ones are
            P = np.column_stack([(c + n * e)[i:i + 21], np.zeros(21)])
            p.sweep(P, [(-.065, .175), (.065, .175), (.065, .19), (.016, .20), (.016, .25), (.034, .26), (.034, .285), (-.034, .285), (-.034, .26), (-.016, .25), (-.016, .20), (-.065, .19)], "steel", "#7d5a44", up=(0, 0, 1), hard=20)
            p.sweep(P, [(-.030, .284), (.030, .284), (.026, .291), (-.026, .291)], "steel", "#dfe6ea", up=(0, 0, 1), hard=20)
    return {"Zonnespoor": p}


GEBOUWEN = (zonnetoren, zonnestation)
DINGEN = (stoet, slinger, wijzers, zonnebloem, zomerwagen, zonneplein, zonnespoor)
