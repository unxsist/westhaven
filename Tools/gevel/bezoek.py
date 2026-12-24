"""Who opens when he rings: the leaves of the front doors and everybody who lives behind them. Every part has its foot, its hinge or
its shoulder in the origin and looks along +y, out of the house. IslandGevelBel.cpp moves them."""
from bouw import *
from villa import ell, roty

STEEN_ = "#e9e2d2"


def grijs(v):
    return rgb((v, v, v))


# ------------------------------------------------------------------ leaves: one metre wide, 2.2 high, the hinge in x 0, the same on both sides
def blad1():
    """Panels, a letter slot, a knob in the middle."""
    p = Part()
    p.box(0, 1, -.026, .026, 0, 2.2, "deurverf", grijs(.70), .008)
    for s in (-1, 1):
        for z0, z1 in ((.20, .74), (.86, 1.28), (1.40, 2.02)):
            for x0, x1 in ((.12, .46), (.54, .88)):
                a, b = sorted((s * .026, s * .046))
                p.box(x0, x1, a, b, z0, z1, "deurverf", grijs(.90), .014)
                a, b = sorted((s * .046, s * .058))
                p.box(x0 + .06, x1 - .06, a, b, z0 + .06, z1 - .06, "deurverf", grijs(.80), .008)
        a, b = sorted((s * .026, s * .040))
        p.box(.34, .66, a, b, 1.305, 1.375, "gloss", GOLD, .006)
        p.cyl((.92, s * .02, 1.05), (.92, s * .075, 1.05), .014, "gloss", GOLD, 7)
        p.ball((.92, s * .095, 1.05), .034, "gloss", GOLD, 10, 7)
        p.pipe([(.5 + .055 * math.cos(t), s * .066, 1.66 + .055 * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)[:-1]], .010, "gloss", GOLD, 5, loop=True)
    return p


def blad2():
    """Planks under a round top, two iron bands."""
    p = Part()
    n = 5
    for k in range(n):
        u0, u1 = k / n + .006, (k + 1) / n - .006
        top = 1.7 + .5 * math.sqrt(max(0, 1 - min(abs(u0 - .5), abs(u1 - .5)) ** 2 * 4))
        t0, t1 = (1.7 + .5 * math.sqrt(max(0, 1 - (abs(u - .5) * 2) ** 2)) for u in (u0, u1))
        upright(p, np.array([(u0, 0), (u1, 0), (u1, t1), ((u0 + u1) / 2, max(top, (t0 + t1) / 2)), (u0, t0)]), (), .026, .052, "deurverf", grijs(.74 + .13 * (k % 2)))
    rond = [(u, 1.7 + .5 * math.sqrt(max(0, 1 - (abs(u - .5) * 2) ** 2))) for u in np.linspace(.02, .98, 17)]
    upright(p, np.array([(.004, 0), (.996, 0), (.996, 1.68)] + rond[::-1] + [(.004, 1.68)]), (), .010, .020, "deurverf", grijs(.40))      # behind the seams: the hall shone through them
    for s in (-1, 1):
        for z in (.42, 1.55):
            a, b = sorted((s * .026, s * .042))
            p.box(.03, .86, a, b, z, z + .085, "paint", IRON, .006)
            for x in (.12, .34, .56, .78):
                p.ball((x, s * .046, z + .042), .018, "paint", tone(IRON, 1.5), 7, 5)
        p.cyl((.88, s * .02, 1.05), (.88, s * .07, 1.05), .014, "paint", IRON, 7)
        p.pipe([(.88 + .05 * math.cos(t), s * .078, 1.0 + .05 * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)[:-1]], .012, "paint", IRON, 5, loop=True)
    return p


def blad3():
    """Smooth, with grooves and a tall strip of milk glass."""
    p = Part()
    p.box(0, 1, -.026, .026, 0, 2.2, "deurverf", grijs(.86), .006)
    for s in (-1, 1):
        for k in range(1, 7):
            a, b = sorted((s * .0255, s * .0275))
            p.box(.36, .97, a, b, k * .314 - .006, k * .314 + .006, "deurverf", grijs(.42), 0)
        a, b = sorted((s * .026, s * .032))
        p.box(.12, .28, a, b, .30, 1.98, "steel", "#cfd6da", 0)
        a, b = sorted((s * .032, s * .036))
        p.box(.14, .26, a, b, .32, 1.96, "glowpaint", rgb("#ffeec2", .55), 0)
        p.pipe([(.90, s * .03, .72), (.90, s * .085, .76), (.90, s * .085, 1.44), (.90, s * .03, 1.48)], .016, "steel", "#dfe6ea", 7)
    return p


def blad4():
    """The door of a shop: a frame in its colour, pale glass with a laughing sun, a bar to push and a little bell on top."""
    p = Part()
    p.box(0, .15, -.028, .028, 0, 2.2, "deurverf", grijs(.85), .008)
    p.box(.85, 1, -.028, .028, 0, 2.2, "deurverf", grijs(.85), .008)
    p.box(.15, .85, -.028, .028, 0, .62, "deurverf", grijs(.85), .008)
    p.box(.15, .85, -.028, .028, 2.04, 2.2, "deurverf", grijs(.85), .008)
    p.box(.15, .85, -.008, .008, .62, 2.04, "darkglass", rgb("#cfe8ee"), 0)
    p.pipe(curve([(.40, .03, 2.12), (.46, .10, 2.16), (.52, .12, 2.10)], 6), .008, "gloss", GOLD, 5)
    p.lathe([(.036, 0), (.030, .02), (.018, .05), (0, .058)], "gloss", GOLD, 9, (.52, .12, 2.045))
    for s in (-1, 1):
        for x0, x1, z0, z1 in ((.24, .76, .12, .50),):
            a, b = sorted((s * .028, s * .044))
            p.box(x0, x1, a, b, z0, z1, "deurverf", grijs(1.), .012)
        a, b = sorted((s * .010, s * .016))
        q = Part()
        c = np.array([(.5 + .13 * math.cos(t), 1.46 + .13 * math.sin(t)) for t in np.linspace(0, 2 * PI, 21)[:-1]])
        upright(q, c, (), b, b - a, "paint", "#ffc52e")
        for k in range(10):
            t = k * PI / 5
            r0, r1, v = .155, .215, .10
            pt = lambda r, w: (.5 + r * math.cos(t + w), 1.46 + r * math.sin(t + w))
            upright(q, np.array([pt(r0, -v), pt(r1 + .02, 0), pt(r0, v)]), (), b, b - a, "paint", "#ff9a2e")
        for e in (-1, 1):
            q.box(.5 + e * .045 - .012, .5 + e * .045 + .012, *sorted((b, b + s * .003)), 1.475, 1.515, "paint", "#5a2f1a", 0)
        q.pipe(curve([(.435, b + s * .002, 1.435), (.47, b + s * .003, 1.40), (.53, b + s * .003, 1.40), (.565, b + s * .002, 1.435)], 7), .007, "paint", "#5a2f1a", 4)
        p.merge(q)
        p.pipe([(.17, s * .03, 1.02), (.17, s * .085, 1.05), (.83, s * .085, 1.05), (.83, s * .03, 1.02)], .017, "gloss", GOLD, 7)
    return p


def blad5():
    """The round door of the house in the hill. One wide and 2.2 high like the others: the game makes a circle of it again."""
    q, r, n = Part(), 1.1, 9
    for k in range(n):
        u0, u1 = -r + 2 * r * k / n + .008, -r + 2 * r * (k + 1) / n - .008
        zs = [(u, math.sqrt(max(0, (r - .10) ** 2 - u * u))) for u in np.linspace(max(u0, -r + .10), min(u1, r - .10), 4)]
        o = np.array([(u, -v) for u, v in zs] + [(u, v) for u, v in zs[::-1]])
        o = o[[i for i in range(len(o)) if np.linalg.norm(o[i] - o[i - 1]) > .004]]
        upright(q, o, (), .035, .07, "deurverf", grijs(.86 + .12 * (k % 2)))
    c = circle(0, 0, r - .06, 36)
    for y in (.05, -.05):
        lijn(q, np.vstack([c, c[:1]]), .12, .05, y, "deurverf", grijs(.62))
    for s in (-1, 1):
        q.ball((0, s * .085, 0), .085, "gloss", GOLD, 14, 9)
        q.lathe([(0, 0), (.16, 0), (.14, .015), (0, .02)], "gloss", GOLD, 18, (0, 0, 0)) if False else None
        q.box(-r + .10, r * .55, *sorted((s * .036, s * .052)), .50, .60, "paint", IRON, .006)
        q.box(-r + .10, r * .55, *sorted((s * .036, s * .052)), -.60, -.50, "paint", IRON, .006)
    p = Part()
    p.merge(q)
    for l in p.mats.values():
        for i, ch in enumerate(l):
            P = np.array(ch[0], float)
            P[:, 0] = P[:, 0] / (2 * r) + .5
            P[:, 2] = P[:, 2] + r
            l[i] = type(ch)((P, *ch[1:])) if isinstance(ch, tuple) else [P, *ch[1:]]
    return p


# ------------------------------------------------------------------ who opens
def ogen(p, x, y, z, r=.03, uit=.07, wit=True, col="#1c1a1e"):
    for s in (-1, 1):
        if wit:
            ell(p, (x + s * uit, y, z), (r * 1.6, r * 1.1, r * 1.9), "#ffffff", "gloss", 12, 8)
        ell(p, (x + s * uit, y + (r * .85 if wit else 0), z), (r, r * .8, r * 1.25), col, "gloss", 10, 7)
        p.ball((x + s * uit - r * .3, y + r * (1.5 if wit else .7), z + r * .5), r * .32, "gloss", "#ffffff", 6, 4)


def lach(p, y, z, w=.08, d=.03, r=.010, col="#7a2f34"):
    p.pipe(curve([(-w, y, z + d), (-w * .5, y + .012, z), (w * .5, y + .012, z), (w, y, z + d)], 9), r, "paint", col, 5)


def stofkat():
    """A cat that sits on a robot vacuum cleaner as if it were a throne."""
    p = Part()
    p.lathe([(0, .02), (.24, .02), (.27, .05), (.27, .085), (.24, .11), (0, .118)], "gloss", "#f4f6f7", 28, hard=30)
    p.lathe([(.272, .05), (.278, .06), (.278, .075), (.272, .085)], "glowpaint", rgb("#5fe0ff", .9), 28)
    p.ball((0, .20, .115), .02, "glow", rgb("#7dffb0"), 8, 5)
    c, w = "#ef8f33", "#fff0dc"
    ell(p, (0, -.02, .30), (.135, .15, .20), c, "fabric", 16, 10)
    ell(p, (0, .065, .28), (.085, .085, .14), w, "fabric", 12, 8)
    ell(p, (0, .05, .55), (.125, .115, .11), c, "fabric", 18, 11)
    ell(p, (0, .145, .52), (.06, .045, .042), w, "fabric", 12, 7)
    ell(p, (0, .188, .535), (.016, .012, .012), "#e86a7a", "gloss", 7, 5)
    ogen(p, 0, .135, .585, .020, .052, False, "#23301c")
    lach(p, .183, .50, .03, .012, .005)
    for s in (-1, 1):
        p.lathe([(.05, 0), (0, .11)], "fabric", c, 7, (s * .075, .03, .625))
        p.lathe([(.026, 0), (0, .07)], "fabric", "#ffb0b8", 5, (s * .075, .055, .63))
        ell(p, (s * .07, .13, .145), (.045, .07, .035), w, "fabric", 10, 6)
        for k in (-1, 0, 1):
            p.cyl((s * .05, .17, .525 + k * .008), (s * .17, .16, .53 + k * .028), .0025, "paint", "#ffffff", 3)
        for z in (.40, .33):
            p.box(s * .085 - .03, s * .085 + .03, -.10, .02, z, z + .022, "fabric", "#c8661f", 0)
    p.pipe(curve([(0, -.14, .16), (.05, -.27, .22), (.02, -.30, .42), (-.05, -.24, .56)], 12), .030, "fabric", c, 8)
    ell(p, (-.055, -.235, .575), (.035, .035, .05), w, "fabric", 8, 6)
    return p


def pinguin():
    """As high as his hip, with a woolly hat."""
    p = Part()
    z, w = "#26303d", "#fbfaf4"
    ell(p, (0, 0, .36), (.21, .19, .32), z, "gloss", 20, 13)
    ell(p, (0, .055, .33), (.165, .155, .26), w, "fabric", 18, 11)
    ell(p, (0, .02, .68), (.145, .14, .135), z, "gloss", 18, 11)
    for s in (-1, 1):
        ell(p, (s * .055, .105, .69), (.058, .045, .068), w, "fabric", 12, 8)
        ell(p, (s * .10, .10, .635), (.03, .03, .022), "#ffb0a0", "fabric", 8, 5)
        ell(p, (s * .10, .09, .025), (.075, .12, .028), "#ff9a2e", "gloss", 12, 6)
    ogen(p, 0, .148, .70, .018, .050, False)
    p.put(Part_kegel(.042, .11, "#ff9a2e"), [(0, .13, .65)], R=[rotx(-1.75)])
    p.lathe([(.150, .0), (.155, .03), (.140, .05), (.120, .10), (.06, .16), (0, .175)], "fabric", "#e8362f", 18, (0, .01, .755))
    p.lathe([(.152, -.012), (.172, .0), (.172, .035), (.150, .045)], "fabric", "#ffffff", 18, (0, .01, .755))
    p.ball((0, .01, .955), .045, "fabric", "#ffffff", 10, 7)
    p.lathe([(.125, -.03), (.165, -.02), (.165, .03), (.12, .04)], "fabric", "#ffc52e", 18, (0, .015, .565))
    p.box(.05, .11, .15, .185, .36, .56, "fabric", "#ffc52e", .01)
    return p


def Part_kegel(r, h, col, mat="gloss", seg=10):
    return Part().put(_kegel(r, h, col, mat, seg), [(0, 0, 0)])


def _kegel(r, h, col, mat, seg):
    q = Part()
    q.lathe([(0, 0), (r, 0), (r * .8, h * .45), (0, h)], mat, col, seg, hard=50)
    return q


def rotx(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([(1, 0, 0), (0, c, -s), (0, s, c)])


def vlerk():
    """A wing of the penguin, hanging from its shoulder."""
    p = Part()
    ell(p, (0, 0, -.13), (.028, .075, .16), "#26303d", "gloss", 12, 8)
    return p


def schuim():
    """A heap of bath foam that fills a doorway; its back in y 0."""
    p, rng = Part(), np.random.default_rng(5)
    for k in range(64):
        z = rng.uniform(0, 1.25)
        r = (.52 - .20 * (z / 1.25) ** 2)
        a = rng.uniform(0, PI)
        q = rng.uniform(.5, 1.)
        p.ball((r * q * math.cos(a), .05 + .52 * (1.15 - z * .55) * q * math.sin(a), .04 + z), rng.uniform(.13, .23), "glowpaint", rgb(tone("#f7fbff", rng.uniform(.95, 1.))[:3], .16), 10, 7)
    for k in range(26):
        a, u = rng.uniform(.2, PI - .2), rng.uniform(.1, 1.1)
        p.ball((.55 * math.cos(a), .10 + .66 * math.sin(a) * (1.1 - u * .5), u), rng.uniform(.03, .07), "glowpaint", rgb(("#e8f6ff", "#fff0fa")[k % 2], .2), 7, 5)
    return p


def eend():
    """A rubber duck with a shower cap."""
    p = Part()
    g = "#ffcf24"
    ell(p, (0, 0, .15), (.17, .23, .14), g, "gloss", 18, 11)
    ell(p, (0, -.20, .23), (.07, .10, .06), g, "gloss", 10, 7)
    ell(p, (0, .12, .36), (.125, .12, .12), g, "gloss", 18, 11)
    ell(p, (0, .245, .335), (.065, .07, .025), "#ff7a1e", "gloss", 12, 6)
    ogen(p, 0, .215, .395, .020, .052, False)
    for s in (-1, 1):
        ell(p, (s * .155, -.02, .18), (.035, .12, .075), tone(g, .93), "gloss", 10, 7)
    p.lathe([(.135, 0), (.145, .02), (.125, .07), (.06, .115), (0, .12)], "gloss", "#7ad0ff", 16, (0, .10, .40))
    for a in np.arange(8) * PI / 4:
        p.ball((.137 * math.cos(a), .10 + .137 * math.sin(a), .408), .028, "gloss", "#ffffff", 7, 5)
    return p


def spook():
    """A bed sheet with two holes, a smile and a pair of sneakers under it."""
    p = Part()
    n, m = 40, 12
    a = np.arange(n) / n * 2 * PI
    P = np.zeros((m + 1, n + 1, 3))
    for i in range(m + 1):
        t = i / m
        z = 1.18 - 1.08 * (1 - math.cos(t * PI / 2)) ** .82
        r = .19 * math.sin(min(1., t * 2.6) * PI / 2) + .16 * t ** 1.5
        w = 1 + .16 * t ** 2 * np.cos(a * 7 + .6) + .06 * t * np.cos(a * 3)
        P[i, :n] = np.stack([np.cos(a) * r * w, np.sin(a) * r * w * .86, np.full(n, z) + .035 * t ** 3 * np.cos(a * 7)], 1)
        P[i, n] = P[i, 0]
    p.sheet(P, "fabric", "#fbfaf6", two=True)
    for s in (-1, 1):
        ell(p, (s * .068, .152, .985), (.030, .022, .046), "#20242c", "gloss", 12, 8)
        p.ball((s * .068 - .01, .172, 1.003), .009, "gloss", "#ffffff", 6, 4)
        ell(p, (s * .12, .135, .915), (.030, .012, .018), "#ffb3b8", "fabric", 8, 5)
        ell(p, (s * .095, .10, .045), (.060, .115, .045), "#e8362f", "fabric", 12, 7)
        p.box(s * .095 - .062, s * .095 + .062, -.02, .215, 0, .022, "rubber", "#ffffff", .01)
        p.box(s * .095 - .035, s * .095 + .035, .10, .15, .075, .090, "fabric", "#ffffff", .004)
    lach(p, .172, .885, .055, .028, .010, "#8a3a44")
    # two bumps where he holds his arms up under it
    for s in (-1, 1):
        ell(p, (s * .235, .10, .70), (.075, .085, .10), "#fbfaf6", "fabric", 12, 8)
    return p


def slurf():
    """One ring of an elephant's trunk: 1 long along +y, radius 1 at y 0; the game puts fourteen after each other, smaller and smaller."""
    p = Part()
    q = Part()
    q.lathe([(1.0, -.12), (1.03, .10), (.97, .40), (1.0, .60), (.94, .92), (.93, 1.08)], "fabric", "#8fa3b4", 20, hard=60)
    p.put(q, [(0, 0, 0)], R=[rotx(-PI / 2)])
    return p


def slurftip():
    p = Part()
    q = Part()
    q.lathe([(0, .34), (.55, .30), (.80, .36), (1.05, .30), (1.04, .10), (.96, -.1)], "fabric", "#8fa3b4", 20, hard=60)
    for s in (-1, 1):
        ell(q, (s * .34, 0, .345), (.22, .30, .06), "#4a3a48", "fabric", 12, 6)
    ell(q, (0, .95, .42), (.35, .30, .28), "#9fb2c2", "fabric", 12, 8)
    p.put(q, [(0, 0, 0)], R=[rotx(-PI / 2)])
    return p


def ballonnen():
    """Nine balloons on one knot, the knot in the origin."""
    p, rng = Part(), np.random.default_rng(8)
    kl = ("#ff4f5e", "#ffc52e", "#3f9fe8", "#5fc86a", "#b06ae0", "#ff8a2e", "#ff8ac0", "#2fc0c0", "#f4f6f7")
    pl = [(0, 0, 1.75), (.30, .05, 1.52), (-.30, .02, 1.55), (.12, .28, 1.42), (-.16, -.26, 1.40), (.42, -.16, 1.18), (-.44, .14, 1.16), (.16, -.34, 1.08), (-.12, .36, 1.02)]
    for k, (x, y, z) in enumerate(pl):
        ell(p, (x, y, z), (.205, .205, .25), kl[k], "gloss", 18, 12)
        p.lathe([(0, -.01), (.03, -.01), (0, .03)], "gloss", kl[k], 7, (x, y, z - .262))
        p.pipe(curve([(x, y, z - .26), (x * .7, y * .7, z * .55), (0, 0, 0)], 8), .004, "paint", "#ffffff", 3)
        ell(p, (x - .075, y + .13, z + .10), (.035, .02, .055), "#ffffff", "gloss", 7, 5)
    return p


def bal():
    """A play ball of 40 cm; the game gives it its colour."""
    p = Part()
    p.ball((0, 0, 0), .20, "deurverf", grijs(.86), 20, 13)
    for s in (-1, 1):
        q = Part()
        o = []
        for k in range(10):
            r = .10 if k % 2 == 0 else .045
            o.append((r * math.sin(k * PI / 5), r * math.cos(k * PI / 5)))
        for i in range(10):
            a, b = np.array(o[i]), np.array(o[(i + 1) % 10])
            op = lambda c: np.array([c[0], c[1], math.sqrt(.2015 ** 2 - c[0] ** 2 - c[1] ** 2)])
            P = np.array([op((0, 0)), op(a), op(b)])
            q.add("gloss", P, np.array([(0, 2, 1)]), None, None, rgb("#ffffff"))
        p.put(q, [(0, 0, 0)], R=[np.eye(3) if s > 0 else rotx(PI)])
    return p


SCHUB = "#4fae5a"


def oog():
    """An eye of 1.3 metres; it looks along +y, its middle in the origin."""
    p = Part()
    ell(p, (0, 0, 0), (.66, .66, .66), "#fbf6e4", "gloss", 36, 24)
    q = Part()
    ring = lambda r0, r1, col, d, mat="gloss": q.lathe([(r, math.sqrt(max(0, (.66 + d) ** 2 - r * r))) for r in np.linspace(r0, r1, 6)][::-1], mat, col, 36, hard=80)
    ring(0, .36, "#c86a12", .004)
    ring(0, .32, "#ffb52e", .007)
    ring(0, .19, "#ffe27a", .010)
    ell(q, (0, 0, .655), (.075, .235, .030), "#14100e", "gloss", 20, 10)
    ell(q, (-.11, .13, .665), (.055, .065, .018), "#ffffff", "gloss", 12, 7)
    ell(q, (.09, -.12, .670), (.026, .030, .012), "#ffffff", "gloss", 9, 5)
    p.put(q, [(0, 0, 0)], R=[rotx(-PI / 2)])
    return p


def ooglid():
    """Half a shell round the eye: the upper lid; turned over it is the lower one. It turns about x."""
    p = Part()
    n, m = 28, 9
    P = np.zeros((m + 1, n + 1, 3))
    for i in range(m + 1):
        e = i / m * PI * .5
        for k in range(n + 1):
            a = k / n * PI
            P[i, k] = (.70 * math.cos(a), .70 * math.sin(a) * math.cos(e), .70 * math.sin(a) * math.sin(e))
    p.sheet(P, "fabric", SCHUB, two=True)
    p.pipe([(.71 * math.cos(a), .71 * math.sin(a), 0) for a in np.linspace(0, PI, 25)], .035, "fabric", tone(SCHUB, .72), 7)
    for a in np.linspace(.35, PI - .35, 9):
        d = np.array([math.cos(a), math.sin(a), .25])
        c = np.array([.70 * math.cos(a), .70 * math.sin(a), 0])
        p.cyl(c, c + d * .17, .022, "fabric", "#2c5a34", 5, r2=.004)
    return p


def oogvel():
    """What fills the doorway round the eye: warm green skin with scales and freckles. 2.6 wide, 3.4 high, the eye at z 0."""
    p, rng = Part(), np.random.default_rng(12)
    hole = [(.60 * math.cos(a), .60 * math.sin(a)) for a in np.linspace(0, 2 * PI, 33)[:-1]]
    upright(p, rect(-1.3, 1.3, -1.7, 1.7), [hole], -.30, .1, "fabric", SCHUB)
    for iz in range(26):
        for ix in range(19):
            x, z = -1.26 + ix * .14 + (iz % 2) * .07, -1.64 + iz * .13
            r = math.hypot(x, z)
            if r < .68:
                continue
            ell(p, (x + rng.normal(0, .008), -.29, z), (.075, .05 + .03 * min(1, (r - .68)), .075), tone(SCHUB, rng.uniform(.84, 1.16)), "fabric", 7, 4)
    for a in np.linspace(.5, PI - .5, 5):
        ell(p, (.86 * math.cos(a), -.20, .86 * math.sin(a)), (.10, .10, .10), "#ffcf4a", "fabric", 10, 7)
    return p


def deurmuur():
    """A wall of 1 by 2.2 with a smaller door in it: opening .60 by 1.32, the threshold on the floor."""
    p = Part()
    upright(p, np.array([(-.75, 0), (-.30, 0), (-.30, 1.32), (.30, 1.32), (.30, 0), (.75, 0), (.75, 2.6), (-.75, 2.6)]), (), 0, .08, "glowpaint", rgb("#ffd98a", .30))
    p.box(-.36, -.30, -.06, .03, 0, 1.38, "gloss", WHITE, .008)
    p.box(.30, .36, -.06, .03, 0, 1.38, "gloss", WHITE, .008)
    p.box(-.36, .36, -.06, .03, 1.32, 1.38, "gloss", WHITE, .008)
    for x in (-.56, .56):
        ell(p, (x, .0, 1.62), (.055, .03, .09), "#ffe2ad", "glow", 9, 6)
    ruitjes = ("#e8362f", "#3f9fe8", "#5fc86a", "#ffc52e")
    for ix in range(6):
        for iz in range(9):
            x, z = -.66 + ix * .264, .14 + iz * .28
            if abs(x) < .42 and z < 1.5:
                continue
            q = Part()
            q.box(-.035, .035, 0, .006, -.035, .035, "paint", ruitjes[(ix + iz) % 4], 0)
            p.put(q, [(x, 0, z)], R=[roty(PI / 4)])
    return p


def muis():
    """A mouse of 34 cm with a piece of cheese."""
    p = Part()
    c = "#a89c9a"
    ell(p, (0, 0, .11), (.075, .070, .11), c, "fabric", 14, 9)
    ell(p, (0, .045, .10), (.050, .045, .08), "#f3e6dc", "fabric", 10, 7)
    ell(p, (0, .02, .255), (.068, .075, .062), c, "fabric", 14, 9)
    ell(p, (0, .092, .238), (.030, .040, .026), "#f3e6dc", "fabric", 10, 6)
    p.ball((0, .132, .245), .013, "gloss", "#e8627a", 8, 5)
    ogen(p, 0, .075, .280, .013, .032, False)
    for s in (-1, 1):
        ell(p, (s * .072, -.005, .325), (.055, .014, .055), c, "fabric", 12, 7)
        ell(p, (s * .072, .008, .325), (.038, .010, .038), "#ffb8bc", "fabric", 10, 6)
        ell(p, (s * .045, .05, .012), (.026, .050, .014), "#ffb8bc", "fabric", 8, 5)
        p.pipe([(s * .065, .02, .17), (s * .07, .085, .145), (s * .035, .125, .15)], .012, "fabric", c, 6)
    p.pipe(curve([(0, -.06, .04), (.08, -.14, .02), (.02, -.22, .05), (.06, -.27, .14)], 12), .007, "fabric", "#ffb8bc", 5)
    q = Part()
    q.prism(np.array([(-.055, 0), (.055, 0), (0, .10)]), 0, .05, "gloss", "#ffc93a")
    p.put(q, [(0, .105, .135)])
    p.lathe([(.05, 0), (.052, .012), (.03, .02), (.03, .055), (0, .06)], "fabric", "#c8362f", 12, (0, .005, .315))
    return p


def kuiken():
    p = Part()
    g = "#ffd84a"
    ell(p, (0, 0, .11), (.075, .09, .075), g, "fabric", 14, 9)
    ell(p, (0, .045, .215), (.058, .055, .055), g, "fabric", 12, 8)
    p.put(Part_kegel(.018, .035, "#ff8a1e"), [(0, .092, .21)], R=[rotx(-PI / 2)])
    ogen(p, 0, .088, .230, .009, .027, False)
    for s in (-1, 1):
        ell(p, (s * .072, -.01, .115), (.016, .05, .035), tone(g, .92), "fabric", 8, 5)
        p.cyl((s * .03, 0, .0), (s * .03, 0, .05), .007, "gloss", "#ff8a1e", 5)
        ell(p, (s * .03, .018, .006), (.022, .032, .007), "#ff8a1e", "gloss", 7, 4)
    for k in (-1, 0, 1):
        p.cyl((0, .03, .262), (k * .018, .02, .295), .005, "fabric", g, 4)
    return p


TEK, TEK2 = "#9a4f24", "#e3a765"


def teckelkop():
    """The front of a very long dachshund: chest, head, ears. It looks along +y; the origin on the ground under the chest."""
    p = Part()
    ell(p, (0, 0, .30), (.145, .19, .15), TEK, "gloss", 18, 11)
    ell(p, (0, .12, .25), (.10, .10, .10), TEK2, "gloss", 12, 8)
    p.sweep(curve([(0, .06, .34), (0, .17, .46), (0, .22, .56)], 7), circle(0, 0, 1, 12), "gloss", TEK, scale=np.linspace(.115, .09, len(curve([(0, .06, .34), (0, .17, .46), (0, .22, .56)], 7))), up=(1, 0, 0), hard=60)
    ell(p, (0, .26, .62), (.105, .13, .10), TEK, "gloss", 18, 11)
    ell(p, (0, .42, .585), (.058, .15, .052), TEK, "gloss", 14, 9)
    ell(p, (0, .43, .560), (.050, .13, .036), TEK2, "gloss", 12, 7)
    p.ball((0, .565, .600), .030, "gloss", "#1c1614", 10, 7)
    ogen(p, 0, .355, .670, .019, .055, False)
    lach(p, .515, .535, .035, .02, .006, "#4a201c")
    ell(p, (0, .50, .515), (.024, .05, .010), "#ff7a8a", "gloss", 8, 5)
    for s in (-1, 1):
        ell(p, (s * .118, .235, .545), (.026, .070, .125), tone(TEK, .72), "fabric", 12, 8, R=roty(s * .16))
        ell(p, (s * .05, .345, .715), (.022, .02, .012), TEK2, "gloss", 7, 5)
    p.lathe([(.105, -.02), (.118, -.01), (.118, .03), (.100, .04)], "gloss", "#e8362f", 16, (0, .15, .44))
    p.ball((0, .275, .425), .025, "gloss", GOLD, 8, 6)
    return p


def teckellijf():
    """One piece of its body, .30 long, middle in the origin on the ground."""
    p = Part()
    q = Part()
    q.lathe([(.135, -.20), (.138, 0), (.135, .20)], "gloss", TEK, 16, hard=60)
    p.put(q, [(0, 0, .295)], R=[rotx(-PI / 2)])
    ell(p, (0, 0, .235), (.095, .21, .085), TEK2, "gloss", 12, 7)
    return p


def teckelkont():
    p = Part()
    ell(p, (0, 0, .295), (.142, .20, .145), TEK, "gloss", 18, 11)
    p.pipe(curve([(0, -.17, .36), (0, -.27, .46), (0, -.30, .62)], 9), .022, "gloss", TEK, 7)
    for s in (-1, 1):
        ell(p, (s * .10, -.05, .23), (.055, .10, .115), TEK, "gloss", 12, 8)
    return p


def poot():
    """A leg: hangs from its hip in the origin."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, -.17), .036, "gloss", TEK, 9, r2=.028)
    ell(p, (0, .022, -.178), (.036, .058, .024), TEK2, "gloss", 10, 6)
    return p


def pluis(p, c, r, n, col, rng, l=.10, onder=-1., mat="fabric"):
    """Fur: tufts that point outwards from an ellipsoid."""
    A, B = [], []
    while len(A) < n:
        v = unit(rng.normal(0, 1, 3))
        if v[2] < onder:
            continue
        a = np.asarray(c) + v * np.asarray(r) * .96
        A.append(a)
        B.append(a + unit(v / np.asarray(r)) * l * rng.uniform(.7, 1.3) + [0, 0, -l * .55])
    for g in range(3):
        p.cyls(np.array(A[g::3]), np.array(B[g::3]), .034, mat, tone(col, (.86, 1., 1.1)[g]), 4, r2=.003, caps=False)


def yeti():
    """Big, white and very soft, just out of bed: striped trousers, slippers, a teddy under his arm, his hair on end."""
    p, rng = Part(), np.random.default_rng(21)
    w, h = "#dff0fb", "#7fb4e8"
    ell(p, (0, 0, 1.05), (.44, .34, .52), w, "fabric", 20, 13)
    ell(p, (0, .08, 1.62), (.34, .29, .30), w, "fabric", 20, 13)
    pluis(p, (0, 0, 1.08), (.44, .34, .52), 330, w, rng, .13, -.75)
    pluis(p, (0, .04, 1.64), (.35, .28, .32), 240, w, rng, .12, -.6)
    for k in range(9):
        p.cyl((rng.uniform(-.12, .12), .05, 1.88), (rng.uniform(-.2, .2), rng.uniform(-.05, .15), 2.10), .03, "fabric", w, 5, r2=.004)
    ell(p, (0, .30, 1.60), (.235, .10, .20), h, "fabric", 18, 11)
    ogen(p, 0, .375, 1.665, .030, .085)
    ell(p, (0, .41, 1.585), (.05, .035, .035), "#4a5f8a", "gloss", 10, 7)
    lach(p, .385, 1.48, .10, .045, .014)
    for s in (-1, 1):
        p.lathe([(.022, 0), (0, -.05)], "gloss", "#ffffff", 6, (s * .05, .398, 1.485))
        p.cyl((s * .15, 0, .62), (s * .17, .02, .13), .165, "fabric", "#5f8fd8", 16, r2=.15)
        for z in (.20, .32, .44, .56):
            p.lathe([(.158, 0), (.170, .02), (.158, .04)], "fabric", "#ffffff", 16, (s * .165, .01, z))
        ell(p, (s * .17, .12, .07), (.13, .23, .085), "#ff8ab0", "fabric", 16, 9)
        for e in (-1, 1):
            ell(p, (s * .17 + e * .05, .24, .19), (.022, .02, .075), "#ff8ab0", "fabric", 8, 6)
        p.ball((s * .17, .35, .085), .025, "gloss", "#3a2a3a", 8, 5)
    # the left arm with the teddy
    p.pipe([(-.40, .02, 1.32), (-.54, .12, 1.10), (-.38, .32, 1.00)], .105, "fabric", w, 10)
    pluis(p, (-.50, .14, 1.12), (.12, .14, .20), 70, w, rng, .09)
    ell(p, (-.32, .40, 1.0), (.10, .08, .13), "#b8743a", "fabric", 12, 8)
    ell(p, (-.32, .43, 1.17), (.085, .075, .075), "#b8743a", "fabric", 12, 8)
    for s in (-1, 1):
        p.ball((-.32 + s * .065, .42, 1.235), .03, "fabric", "#b8743a", 8, 6)
        p.ball((-.32 + s * .03, .50, 1.185), .010, "gloss", "#1c1614", 6, 4)
        ell(p, (-.32 + s * .07, .46, .90), (.035, .06, .035), "#b8743a", "fabric", 8, 6)
    ell(p, (-.32, .495, 1.15), (.035, .025, .025), "#f0d2a4", "fabric", 8, 6)
    return p


def yetiarm():
    """His right arm, up in the air: it waves about its shoulder."""
    p, rng = Part(), np.random.default_rng(22)
    w = "#dff0fb"
    p.pipe([(0, 0, 0), (.10, .03, .26), (.08, .06, .52)], .10, "fabric", w, 10)
    ell(p, (.08, .07, .62), (.12, .07, .13), "#7fb4e8", "fabric", 14, 9)
    for k in range(4):
        a = -.65 + k * .42
        ell(p, (.08 + .13 * math.sin(a), .08, .66 + .13 * math.cos(a)), (.035, .035, .06), "#7fb4e8", "fabric", 8, 6)
    pluis(p, (.07, .03, .28), (.12, .11, .30), 110, w, rng, .10)
    return p


def lijst():
    return [("Bel" + n, (lambda n=n, f=f: [(n, f())])) for n, f in (
        ("Blad1", blad1), ("Blad2", blad2), ("Blad3", blad3), ("Blad4", blad4), ("Blad5", blad5), ("Stofkat", stofkat), ("Pinguin", pinguin), ("Vlerk", vlerk), ("Schuim", schuim), ("Eend", eend),
        ("Spook", spook), ("Slurf", slurf), ("Slurftip", slurftip), ("Ballonnen", ballonnen), ("Bal", bal), ("Oog", oog), ("Ooglid", ooglid), ("Oogvel", oogvel),
        ("Deurmuur", deurmuur), ("Muis", muis), ("Kuiken", kuiken), ("Teckelkop", teckelkop), ("Teckellijf", teckellijf), ("Teckelkont", teckelkont), ("Poot", poot),
        ("Yeti", yeti), ("Yetiarm", yetiarm))]
