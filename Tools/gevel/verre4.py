"""The last set for the hamlets of the islands: a fishing cabin on the fjord, huts in the lagoon, a floating shop, two trees with a rope bridge, a
rescue hut on stilts in the mud flats, bee-hive houses, a tent of the desert, a house on a pillar of rock, a house of gingerbread, an A of snow; and
the jetty they all share."""
import math
from berg import *
from bouw import *
from villa import kapdak, laarzen
from oever import goot, glij, liftbaan
from berg2 import telescoop, kist
from water import meeuw
from verre import GRAS, HOUT, RIET, SNEEUW, balkenmuur, golfdak, hangmat, kano, kegel, lampion, paal, peddel, planken, sneeuwhoop, touw, touwleuning, vacht, vuurpot, zitkussen
from verre2 import bankje, geit, kruik, palm_
from verre3 import GOUD, ROOD, kameel, ringmuur


def zeehond(p, x, y, z, yaw=0., s=1., col="#8f98a4"):
    """A seal that lies on its belly and looks up."""
    q = Part()
    ell(q, (0, 0, .24), (.27, .72, .24), col, "gloss", 18, 11), ell(q, (0, .52, .42), (.19, .24, .27), col, "gloss", 14, 10, R=rotx(-.5)), ell(q, (0, .70, .66), (.165, .19, .165), col, "gloss", 16, 11)
    ell(q, (0, .86, .60), (.10, .09, .075), tone(col, 1.25), "gloss", 12, 8), q.ball((0, .945, .635), .03, "gloss", "#1c1c20", 8, 5)
    for e in (-1, 1):
        q.ball((e * .075, .835, .715), .032, "gloss", "#14161c", 9, 6), q.ball((e * .083, .862, .728), .010, "gloss", "#ffffff", 5, 4)
        ell(q, (e * .30, .30, .07), (.20, .11, .03), tone(col, .85), "gloss", 11, 6, R=rotz(e * .5)), ell(q, (e * .12, -.78, .12), (.08, .20, .03), tone(col, .85), "gloss", 10, 5, R=rotz(-e * .35))
        for k in range(3):
            q.cyl((e * .06, .90, .60 - k * .018), (e * .19, .93, .63 - k * .035), .004, "gloss", "#e8ecf0", 3)
    for k in range(9):
        a = k * 2.4
        ell(q, (.18 * math.cos(a), -.4 + .1 * k, .44 - .03 * abs(math.cos(a))), (.035, .05, .012), tone(col, .72), "gloss", 7, 4)
    p.put(q, [(x, y, z)], yaw, s)


def kabeljauw(q, x, z, s=1., col="#d8c49a"):
    ell(q, (x, 0, z), (.05 * s, .03 * s, .21 * s), col, "gloss", 8, 7)
    q.plate(np.array([(x, 0), (x - .07 * s, .0), (x + .07 * s, 0)]), (), 0, 0, "gloss", col) if False else None
    ell(q, (x, 0, z - .24 * s), (.075 * s, .012, .05 * s), tone(col, .85), "gloss", 7, 4)


def steiger_(g, x0, x1, y0, y1, z, rng, diep=5., langs="x", dik=True):
    """A deck on piles with its box."""
    p = g.p
    planken(p, x0, x1, y0, y1, z, rng, langs)
    p.box(x0, x1, y0, y1, z - .24, z - .07, "wood", "#6f4a2c", .02)
    for x in np.linspace(x0 + .2, x1 - .2, max(2, int((x1 - x0) / 2.6) + 1)):
        for y in np.linspace(y0 + .2, y1 - .2, max(2, int((y1 - y0) / 2.6) + 1)):
            p.cyl((x, y, -diep), (x, y, z - .1), .11, "bark", "#6f5138", 8)
    g.doos(x0, x1, y0, y1, z, z - .3 if z > .8 else -.4, True)


def leun(g, pts, z, rng, h=.95, col="#ffffff", stap=.9):
    """A white wooden rail with its boxes."""
    p = g.p
    pts = [np.asarray(q, float) for q in pts]
    for a, b in zip(pts[:-1], pts[1:]):
        L = float(np.linalg.norm(b - a))
        n = max(1, int(round(L / stap)))
        for k in range(n + 1):
            q = a + (b - a) * k / n
            p.box(q[0] - .04, q[0] + .04, q[1] - .04, q[1] + .04, z, z + h, "wood", col, .008)
        for u in (h, h * .55):
            p.sweep([(*a, z + u), (*b, z + u)], rect(-.04, .04, -.03, .03), "wood", col, up=(0, 0, 1))
        lo, hi = np.minimum(a, b) - .05, np.maximum(a, b) + .05
        g.doos(lo[0], hi[0], lo[1], hi[1], z + h, z)


# ------------------------------------------------------------------ 1: the fishing cabin
def rorbu1():
    """Red and ochre boards on poles over the water, cod that hangs to dry, a crane with a crate, a stair to the loft and the fish chute down."""
    w, d = 13.4, 10.2
    g = Gebouw("Rorbu1", w, d, 931)
    g.voet = None
    p, rng = g.p, g.rng
    z = .30
    wit, rood, oker = "#ffffff", "#c02a28", "#e0a030"
    steiger_(g, -w / 2, w / 2, -d + .2, -.1, z, rng)
    p.box(-3.25, -1.25, -.12, .22, .06, .15, "wood", HOUT[0], .01), g.doos(-3.25, -1.25, -.15, .22, .15, -.4, True)
    def romp(x0, x1, y0, y1, H, h, col, langs_, voor):
        """Four walls of upright boards and a roof of slates with turf on the ridge."""
        W, D = x1 - x0, y1 - y0
        for (a, b), yaw, L, gt in ((((x0, y1), (x1, y1)), 0., W, voor), (((x1, y1), (x1, y0)), -PI / 2, D, [(-.6, .6, .85, 1.95, 0)]), (((x1, y0), (x0, y0)), PI, W, [(-.6, .6, .85, 1.95, 0)]), (((x0, y0), (x0, y1)), PI / 2, D, [(-.6, .6, .85, 1.95, 0)])):
            q = Part()
            slab(q, L, H, "wood", col, [gat(u, v, e, f) for u, v, e, f, s in gt], dik=.18)
            for u, v, e, f, s in gt:
                if s:
                    voordeur(q, (u + v) / 2, v - u, e, f, s, -.18, licht=False, dubbel=False, trim=wit)
                else:
                    raam(q, u, v, e, f, -.18, wit, "roeden" if v - u > 1.3 else "kruis", 0, wit, None, rng, kans=1.)
                    q.box(u - .12, v + .12, .0, .05, f, f + .12, "paint", wit, .01)
            n = int(L / .24)
            for k in range(n + 1):
                x = -L / 2 + L * k / n
                for u0, u1 in ([(0, H)] if not any(u - .10 < x < v + .10 for u, v, e, f, s in gt) else [(0, min(e for u, v, e, f, s in gt if u - .10 < x < v + .10) - .1), (max(f for u, v, e, f, s in gt if u - .10 < x < v + .10) + .14, H)]):
                    if u1 - u0 > .08:
                        q.box(x - .022, x + .022, 0, .022, u0, u1, "wood", tone(col, .86), 0)
            for e in (-L / 2, L / 2):
                q.box(e - .09, e + .09, -.02, .05, 0, H, "paint", wit, .01)
            p.put(bak(q), [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, z)], yaw)
        kapdak(p, x0, x1, y0, y1, z + H, h, langs_, "leisteen", "#59636c", "wood", col, .42, .40, wit, topraam_, rng)
    def topraam_(q, W, h):
        raam(q, -.38, .38, .55, 1.25, -.18, wit, "kruis", 0, wit, None, rng, kans=.5)
        return [gat(-.38, .38, .55, 1.25)]
    # the red one with its gable to the street, the ochre one along it
    ax0, ax1, ay0, ay1, AH, Ah = -5.9, -.7, -8.6, -2.6, 2.75, 2.7
    bx0, bx1, by0, by1, BH, Bh = -.7, 5.0, -8.2, -4.2, 2.45, 1.9
    romp(bx0, bx1, by0, by1, BH, Bh, oker, "x", [(-1.5, -.1, .85, 1.95, 0), (1.0, 2.0, .02, 2.08, "#2f6f8f")])
    romp(ax0, ax1, ay0, ay1, AH, Ah, rood, "y", [(-1.9, -.5, .85, 1.95, 0), (.5, 1.6, .02, 2.10, "#22506f")])
    g.doos(ax0, ax1, ay0, ay1, z + AH), g.doos(ax0 + 1.1, ax1 - 1.1, ay0, ay1, z + AH + Ah * .6, z + AH)
    g.doos(bx0, bx1, by0, by1, z + BH), g.doos(bx0, bx1, by0 + .9, by1 - .9, z + BH + Bh * .55, z + BH)
    schoorsteen(p, -2.2, -6.6, z + AH + .9, z + AH + Ah + .8, "baksteen", BRICKS["rood"], .7, .6, 1)
    # the beam with a pulley, a crate of cod in the ropes
    zt = z + AH + Ah - .35
    p.box(-3.38, -3.22, ay1 - .3, ay1 + 1.55, zt - .10, zt + .06, "wood", "#7a5434", .015)
    p.lathe([(.11, -.04), (.14, -.02), (.14, .02), (.11, .04)], "steel", "#5a636a", 14, (0, 0, 0)) if False else p.cyl((-3.36, ay1 + 1.35, zt - .26), (-3.24, ay1 + 1.35, zt - .26), .13, "steel", "#5a636a", 14)
    p.cyl((-3.30, ay1 + 1.47, zt - .26), (-3.30, ay1 + 1.47, 3.35), .014, "fabric", "#e9dcc0", 5)
    kx, ky = -3.30, ay1 + 1.47
    p.box(kx - .42, kx + .42, ky - .32, ky + .32, 2.55, 2.95, "wood", "#c89a62", .02)
    for e in (-1, 1):
        p.cyl((kx + e * .40, ky, 2.95), (kx, ky, 3.36), .012, "fabric", "#e9dcc0", 4)
        for k in range(3):
            ell(p, (kx + e * .16, ky - .18 + k * .18, 3.0), (.20, .06, .055), ("#9fb8c4", "#c8a27a")[k % 2], "gloss", 9, 6)
    # the rack with cod
    rx0, rx1, ry = 1.0, 6.2, -1.55
    for x in (rx0, (rx0 + rx1) / 2, rx1):
        for e in (-1, 1):
            p.cyl((x, ry + e * .72, z), (x, ry - e * .12, z + 2.45), .055, "bark", "#9a7a56", 7)
        g.doos(x - .10, x + .10, ry - .4, ry + .4, z + 2.2, z)
    for u, zz in ((0, 2.32), (-.40, 1.42), (.40, 1.42)):
        p.cyl((rx0 - .3, ry + u, z + zz), (rx1 + .3, ry + u, z + zz), .04, "bark", "#9a7a56", 7)
        q = Part()
        for k in range(13):
            kabeljauw(q, rx0 + .1 + k * .41 + rng.uniform(-.05, .05), -.27, rng.uniform(.85, 1.1), ("#d8c49a", "#c8b088", "#e4d4b0")[k % 3])
        p.put(q, [(0, ry + u, z + zz)])
    # up: a white stair along the left, over the ridge a small gallery; down: the chute
    n, T, br = 10, .36, 1.0
    zl = z + AH + .15
    sx = ax0 - .12
    y0_ = -2.0
    for k in range(n):
        zz = z + (zl - z) * (k + 1) / n
        a, b = y0_ - T * (k + 1), y0_ - T * k
        p.box(sx - br, sx, a - .03, b, zz - .07, zz, "wood", HOUT[k % 4], .012), g.doos(sx - br, sx + .12, a, b, zz, zz - .3 if zz > 1.2 else 0, True)
    for e in (sx - br + .03,):
        for k in range(0, n + 1, 3):
            p.box(e - .04, e + .04, y0_ - T * k - .22, y0_ - T * k - .14, z, z + (zl - z) * min(n, k + 1) / n + .95, "wood", wit, .01)
        p.cyl((e, y0_ - .15, z + .30 + .92), (e, y0_ - T * n, zl + .92), .035, "wood", wit, 7)
    yl0, yl1 = y0_ - T * n - 1.5, y0_ - T * n
    planken(p, sx - br - .25, sx + .85, yl0, yl1, zl, rng, "x"), p.box(sx - br - .25, sx + .0, yl0, yl1, zl - .22, zl - .07, "wood", "#6f4a2c", .02)
    g.doos(sx - br - .25, sx + .85, yl0, yl1, zl, zl - .3, True)
    for x, y in ((sx - br - .15, yl0 + .1), (sx - br - .15, yl1 - .1)):
        p.box(x - .07, x + .07, y - .07, y + .07, -4., zl - .1, "wood", wit, .01)
    leun(g, [(sx - br - .2, yl1), (sx - br - .2, yl0 + .05), (sx - .05, yl0 + .05)], zl, rng)
    # the chute goes on to the back and round into the water beside the jetty
    P = [(sx - .2, yl0 + .55, zl + .36), (sx - .45, yl0 - .3, zl + .12), (sx - .55, yl0 - 1.2, zl - .55), (sx - .45, -d + .55, zl - 1.35)]
    P = [(sx + .40, yl0 + .75, zl + .40)] if False else [(sx - br - .0, yl1 - .75, zl + .36), (sx - br - .9, yl1 - .70, zl + .14), (sx - br - 1.45, yl1 + .3, zl - .45), (sx - br - 1.5, yl1 + 1.7, zl - 1.35), (sx - br - 1.5, yl1 + 3.1, zl - 2.15), (sx - br - 1.5, yl1 + 4.4, .55), (sx - br - 1.5, yl1 + 5.3, .38)]
    l = buig(P, 60)
    goot(p, l, .52, "#3f8fb8", wit, grond=lambda x, y: -4.), glij(g, l, 20)
    i = [k for k, b in enumerate(g.dozen) if abs(b[0] - (sx - br - .25)) < .01 and b[5 if False else 1] < sx - br][-1:] if False else []
    # the rail opens where the chute begins
    g.dozen = [b for b in g.dozen if not (abs(b[0] - (sx - br - .25)) < .06 and b[1] - b[0] < .12 and b[3] - b[2] > 1.2)]
    # a boat below, nets, floats, a lamp, a cat that waits for fish
    p.put(sloep("#2f9f7a"), [(3.6, 1.25, -1.35)])
    q = Part()
    for k in range(6):
        q.ball((-.6 + k * .24, .02, .9 + .12 * math.sin(k * 1.9)), .11, "gloss", ("#ff7a2e", "#ffd23f", "#ffffff")[k % 3], 10, 7)
    for k in range(9):
        q.pipe([(-.8 + k * .2, 0, 1.5), (-.75 + k * .19, .06, .9), (-.7 + k * .175, .1, .25)], .010, "fabric", "#4f8f7a", 4)
    for k in range(6):
        q.pipe([(-.8, .01, 1.45 - k * .22), (0, .07, 1.36 - k * .22), (.8, .01, 1.45 - k * .22)], .010, "fabric", "#4f8f7a", 4)
    p.put(q, [(2.9, by1 + .04, z + .35)])
    kat(p, -.2, -1.1, z, "#4a4a52", 1.15)
    laarzen(p, -4.9, ay1 + .35, z, "#ffc52e")
    for x, y in ((-6.3, -.35), (6.4, -.35)):
        paal(p, x, y, -5., z + 1.35, .14, "#8a6442"), g.doos(x - .15, x + .15, y - .15, y + .15, z + 1.3, z)
        lampion(p, x, y, z + 1.65, "#ffcf7a", .18, .0), g.lamp(x, y, z + 1.6, 120., "#ffc88a")
    meeuw(p, 6.4 - .9, ry, z + 2.40, .5, 1.1), meeuw(p, -3.3, ay0 + .5, z + AH + Ah + .22, 2.4, 1.1)
    vlaggetje(p, sx - br - .15, yl0 + .1, zl + .9, 2.0, ("#c02a28", "#ffffff", "#22506f"), .95)
    g.lamp(-2.3, ay1 + .5, z + 2.2, 140., "#ffc88a")
    g.top = (sx - .3, yl1 - .8, zl, 0.)
    g.grond = []
    g.deuren = [(-2.25, 0., 1.4, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 2: a round hut high in the lagoon
def paal2():
    """A round hut on high legs: a stair winds up to it, a net to lie in hangs beside it, and the blue slide goes round it into the sea."""
    w, d = 12.4, 11.2
    g = Gebouw("Paal2", w, d, 932)
    g.voet = None
    p, rng = g.p, g.rng
    z = 2.75
    c = np.array([-.4, -5.9])
    R, Rd = 2.5, 4.0
    steiger_(g, -2.0, 2.2, -1.9, -.05, .16, rng)
    n = 18
    for k in range(n):                                     # the round deck, boards like rays
        a, b = 2 * PI * k / n, 2 * PI * (k + 1) / n
        for j in range(3):
            u, v = a + (b - a) * j / 3 + .006, a + (b - a) * (j + 1) / 3 - .006
            o = np.array([c + r * np.array([math.cos(t), math.sin(t)]) for r, t in ((.1, u), (Rd, u), (Rd, v), (.1, v))])
            p.plate(o, (), z, .07, "wood", HOUT[(k + j) % 4])
    p.lathe([(Rd - .02, -.26), (Rd - .02, -.07), (.2, -.07), (.2, -.26)], "wood", "#6f4a2c", 32, (*c, z))
    for k in range(9):
        a = 2 * PI * k / 9 + .2
        for r in (Rd - .35,):
            p.cyl((*(c + (r + .5) * np.array([math.cos(a), math.sin(a)])), -6.), (*(c + r * np.array([math.cos(a), math.sin(a)])), z - .1), .13, "bark", "#6f5138", 8)
    for y0, y1, x in ((c[1] - 2.85, c[1] + 2.85, 2.85), (c[1] - 1.7, c[1] + 1.7, 3.7)):
        g.doos(c[0] - x, c[0] + x, y0, y1, z, z - .3, True)
    g.doos(c[0] - 1.7, c[0] + 1.7, c[1] - 3.7, c[1] + 3.7, z, z - .3, True)
    # the hut: plaited bamboo, an opening wide enough for two
    deur = PI / 2 - .15
    H = 2.25
    half = .85
    hd = math.asin(half / R)
    a = np.linspace(deur + hd, deur - hd + 2 * PI, 40)
    ring = lambda r, zz: [(c[0] + r * math.cos(t), c[1] + r * math.sin(t), zz) for t in a]
    p.sheet(np.array([ring(R, z), ring(R, z + H)]), "wood", np.array([[rgb(tone("#d8b06a", 1.06 if j % 2 else .92)) for j in range(39)]]), None, flip=True)
    p.sheet(np.array([ring(R - .12, z), ring(R - .12, z + H)]), "glowpaint", rgb("#f4dca4", .2), None, flip=False)
    for zz in (.12, .75, 1.5, H - .1):
        p.pipe(ring(R + .03, z + zz), .045, "bark", "#8a5a34", 6)
    for t in np.linspace(deur + hd, deur - hd + 2 * PI, 12):
        p.cyl((c[0] + (R + .03) * math.cos(t), c[1] + (R + .03) * math.sin(t), z), (c[0] + (R + .03) * math.cos(t), c[1] + (R + .03) * math.sin(t), z + H), .06, "bark", "#8a5a34", 7)
    for t in (deur + 1.7, deur - 1.7, deur + PI):          # round windows with a flower box
        q = Part()
        q.quad((0, .10, 0), RIGHT, UP, .85, .85, "kamer", (0, 0, 1, 1), (1., 1., 1., .4))
        q.pipe([(.42 * math.cos(u), .12, .42 * math.sin(u)) for u in np.linspace(0, 2 * PI, 21)[:-1]], .06, "gloss", "#2f9fb0", 7, loop=True)
        bloembak(q, -.42, .42, .10, .30, -.50, .18, rng, "#2f9fb0", COLS[1], 1.2)
        p.put(bak(q), [(c[0] + R * math.cos(t), c[1] + R * math.sin(t), z + 1.32)], t - PI / 2)
    kegel(p, *c, z + H + .1, R + 1.15, 2.7, rng, RIET, 4, 30)
    # inside: a round bed with a net, a hatch of glass with fish, shells
    p.lathe([(0, .36), (1.05, .36), (1.10, .30), (1.10, 0)], "wood", "#a8703c", 26, (c[0], c[1] - 1.05, z)) if False else None
    p.plate(cirkel(c[0], c[1], R - .13, 30), (), z + .012, 0., "fabric", "#e8d8b0")
    p.lathe([(.62, 0), (.72, .06), (.80, .06), (.80, 0)], "wood", "#8a5a34", 24, (c[0] + .1, c[1] + .75, z)), p.lathe([(.64, .02), (0, .02)], "glow", rgb("#2fb8d8", .4), 22, (c[0] + .1, c[1] + .75, z + .01))
    for k, cc in enumerate(("#ff8a2e", "#ffd23f", "#ff5f8f")):
        ell(p, (c[0] + .1 + .33 * math.cos(k * 2.1), c[1] + .75 + .33 * math.sin(k * 2.1), z + .045), (.12, .06, .012), cc, "glowpaint", 9, 4, R=rotz(k * 1.3))
    bx, by = c[0], c[1] - 1.25
    p.box(bx - 1.0, bx + 1.0, by - .72, by + .72, z, z + .34, "wood", "#a8703c", .03), p.box(bx - .95, bx + .95, by - .68, by + .68, z + .34, z + .50, "fabric", "#ffffff", .05)
    p.box(bx - .97, bx + .3, by - .70, by + .70, z + .42, z + .54, "fabric", "#2f9fb0", .04)
    for e in (-.32, .32):
        p.box(bx + .5, bx + .92, by + e - .26, by + e + .26, z + .48, z + .62, "fabric", "#ffe08a", .05)
    lampion(p, c[0], c[1] + .2, z + 2.2, "#ffcf7a", .24, .5)
    ringmuur(g, c[0], c[1], R, deur, half, z + H)
    g.dozen = [(b[0], b[1], b[2], b[3], z if (b[5] == z + H and b[4] == 0.) else b[4], *b[5:]) if b[5] == z + H else b for b in g.dozen]
    g.doos(c[0] - 1.9, c[0] + 1.9, c[1] - 1.9, c[1] + 1.9, z + H + 1.4, z + H)
    g.binnen += [(bx - 1.0, bx + 1.0, by - .72, by + .72, z, z + .50, True)]
    # the stair from the jetty, along the right
    m = 9
    x0, y0 = 2.35, -1.1
    for k in range(m):
        zz = .16 + (z - .16) * (k + 1) / m
        y = y0 - .33 * k
        x = 2.0 + .12 * k * 0
        p.box(x - .1, x + 1.0, y - .35, y, zz - .07, zz, "wood", HOUT[k % 4], .012), g.doos(x - .1, x + 1.0, y - .33, y, zz, zz - .3 if zz > 1. else -.4, True)
        if k % 3 == 0:
            for e in (x - .05, x + .95):
                p.cyl((e, y - .16, -6.), (e, y - .16, zz + .92), .05, "bark", "#8a5a34", 7)
    for e in (1.95, 2.95):
        p.cyl((e, y0 - .1, 1.35), (e, y0 - .33 * m, z + .92), .025, "fabric", "#d9c59a", 5)
    planken(p, 1.7, 3.0, y0 - .33 * m - 1.1, y0 - .33 * m + .02, z, rng, "x"), g.doos(1.7, 3.0, y0 - .33 * m - 1.1, y0 - .33 * m + .05, z, z - .3, True)
    # rope round the deck, open at the stair and at the slide
    rel = lambda t, r=Rd - .08: c + r * np.array([math.cos(t), math.sin(t)])
    ts = PI + .45                                          # the slide begins at the left, behind the front
    touwleuning(p, [rel(t) for t in np.linspace(PI / 2 - .35, ts - .22 - .0, 7)], z, rng, .95, 1.4), touwleuning(p, [rel(t) for t in np.linspace(ts + .22, 2 * PI + .12, 9)], z, rng, .95, 1.4)
    for tt in list(np.linspace(PI / 2 - .3, ts - .30, 9)) + list(np.linspace(ts + .30, 2 * PI + .1, 13)):
        q = rel(tt)
        g.doos(q[0] - .18, q[0] + .18, q[1] - .18, q[1] + .18, z + .95, z)
    P = [(*rel(ts, 3.3), z + .36), (*rel(ts + .02, 4.1), z + .18)]
    for k in range(1, 15):
        P.append((*rel(ts + .11 * k * 1.25, 4.1 + 1.0 * min(1, k / 4)), z + .18 - (z - .05) * (k / 14) ** .95))
    l = buig(P, 80)
    goot(p, l, .55, "#2f9fd8", "#ffd23f", grond=lambda x, y: -6.), glij(g, l, 24)
    # things: a swing under the deck, a parrot, a canoe, flowers, a float
    q = Part()
    for e in (-.4, .4):
        q.cyl((e, 0, 0), (e, 0, -1.75), .014, "fabric", "#e9dcc0", 5)
    q.box(-.5, .5, -.15, .15, -1.80, -1.75, "wood", "#ff8a2e", .015)
    p.put(q, [(c[0] - .6, c[1] + 2.6, z - .25)])
    p.put(kano("#ffc52e"), [(-4.6, -1.6, -.55)], .3), dorpje(p, 1.15, c[1] + 2.75, z, rng, "#c8643a", .22, 1.1), dorpje(p, -2.2, c[1] + 2.6, z, rng, "#2f9fb0", .2, .9)
    ell(p, (3.35, -4.4, z + 1.10), (.09, .10, .17), "#2f9f5a", "fabric", 10, 8), p.ball((3.35, -4.32, z + 1.32), .085, "fabric", "#e8362f", 10, 7), ell(p, (3.35, -4.23, z + 1.30), (.025, .05, .04), "#ffc52e", "gloss", 7, 5)
    g.lamp(c[0], c[1] + .3, z + 1.8, 230., "#ffc070"), g.lamp(0, -1.0, 2.0, 110., "#ffcf8a")
    lampion(p, -1.8, -.3, 1.75, "#ff9ad0", .17, .0), paal(p, -1.8, -.3, 0, 1.6, .05), lampion(p, 1.6, -.3, 1.75, "#8fe0ff", .17, .0), paal(p, 1.6, -.3, 0, 1.6, .05)
    g.top = (float(c[0]) - 2.6, float(c[1]) + 1.8, z, 0.)
    g.grond = []
    g.deuren = [(0., 0., 2.0, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 3: the shop on the water
def paal3():
    """A shop on the water with a pineapple for a roof: fruit in heaps, hats, lamps, and a boat full of melons beside it."""
    w, d = 11.6, 9.0
    g = Gebouw("Paal3", w, d, 933)
    g.voet = None
    p, rng = g.p, g.rng
    z = .16
    steiger_(g, -w / 2, w / 2, -d + .1, -.05, z, rng, 5.5)
    X, y0, y1, H = 3.6, -7.9, -3.2, 2.6
    kl = ("#ff8a2e", "#2f9fb0", "#ffc52e", "#ff6f91")
    # back and sides of coloured boards, open to the front and half open at the sides
    for (a, b), yaw, L, h_ in ((((X, y0), (-X, y0)), PI, 2 * X, H), (((X, y1), (X, y0)), -PI / 2, y1 - y0, 1.0), (((-X, y0), (-X, y1)), PI / 2, y1 - y0, 1.0)):
        q = Part()
        n = int(L / .3)
        for k in range(n):
            q.box(-L / 2 + L * k / n + .006, -L / 2 + L * (k + 1) / n - .006, -.10, 0, 0, h_, "wood", kl[k % 4] if h_ > 2 else tone("#2f9fb0", 1. + .08 * (k % 2)), .008)
        q.box(-L / 2, L / 2, -.16, .06, h_, h_ + .07, "wood", "#fff3d6", .01)
        p.put(bak(q), [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, z)], yaw)
        g.doos(min(a[0], b[0]) - .08, max(a[0], b[0]) + .08, min(a[1], b[1]) - .08, max(a[1], b[1]) + .08, z + h_, z)
    for x in (-X, X):
        for y in (y1, y0, (y0 + y1) / 2):
            p.cyl((x, y, z), (x, y, z + H + .1), .10, "bark", "#8a5a34", 9)
            g.doos(x - .1, x + .1, y - .1, y + .1, z + H, z)
    # the roof: a flat rim of reed and on it the pineapple
    p.plate(rechthoek(-X - .7, X + .7, y1 + .75, y0 - .6), (), z + H + .30, .22, "riet", "#d8b06a")
    p.plate(rechthoek(-X - .5, X + .5, y1 + .55, y0 - .4), (), z + H + .06, .02, "glowpaint", rgb("#fff0c8", .3))
    for k in range(int((2 * X + 1.4) / .28)):              # a fringe
        x = -X - .6 + k * .28
        ell(p, (x, y1 + .72, z + H + .02), (.12, .03, .20), tone(RIET, 1. + .08 * (k % 2)), "riet", 8, 5)
    g.doos(-X - .7, X + .7, y0 - .6, y1 + .75, z + H + .32, z + H, True)
    ax, ay, az = 0., -5.5, z + H + .3
    Ra, Ha = 1.85, 2.45
    ell(p, (ax, ay, az + Ha * .92), (Ra, Ra, Ha), "#f0a02a", "gloss", 30, 20)
    rij = 9
    for k in range(rij):                                   # its diamonds
        v = -1.05 + 2.25 * k / (rij - 1)
        r = Ra * math.cos(v)
        n = max(6, int(2 * PI * r / .72))
        for j in range(n):
            t = 2 * PI * (j + .5 * (k % 2)) / n
            N = unit(np.array([math.cos(v) * math.cos(t) / Ra, math.cos(v) * math.sin(t) / Ra, math.sin(v) / Ha]))
            Pt = np.array([ax + r * math.cos(t), ay + r * math.sin(t), az + Ha * .92 + Ha * math.sin(v)])
            if Pt[2] > az - .1:
                p.cyl(tuple(Pt - N * .05), tuple(Pt + N * .13), .33, "gloss", ("#ffb838", "#ffc64a")[(j + k) % 2], 4, .10)
    for k in range(17):
        t, laag = k * 2.4, k / 17
        e = np.array([math.cos(t), math.sin(t)])
        top = np.array([ax, ay, az + Ha * 1.86])
        hoog, uit = 1.0 + 1.1 * laag, 1.35 * (1 - laag) + .12
        M_ = [tuple(top + [e[0] * uit * f(u), e[1] * uit * f(u), hoog * u - .35 * uit * u * u * u]) for f in (lambda u: u ** .8,) for u in np.linspace(0, 1, 8)]
        s_ = np.array([-e[1], e[0], 0])
        b = [.26 * (1 - u) ** .7 * (.6 + 1.2 * u if u < .33 else 1.) for u in np.linspace(0, 1, 8)]
        p.sheet(np.array([[tuple(np.array(m) + s_ * bb * q) for q in (-1, 0, 1)] for m, bb in zip(M_, b)]), "leaf", ("#3f8f3a", "#5cae46")[k % 2], None, two=True)
    g.doos(ax - 1.6, ax + 1.6, ay - 1.6, ay + 1.6, az + 4.2, az)
    # the counters with fruit in heaps
    def berg_(x, y, zz, r, c, n):
        for k in range(n):
            t, u = k * 2.4, math.sqrt(k / n)
            p.ball((x + r * 2.6 * u * math.cos(t), y + r * 1.7 * u * math.sin(t), zz + r + r * 1.5 * (1 - u)), r, "gloss", tone(c, rng.uniform(.92, 1.08)), 9, 6)
    for k, (x0, x1) in enumerate(((-3.3, -1.15), (1.15, 3.3))):
        p.box(x0, x1, y1 - .95, y1 - .05, z, z + .78, "wood", "#c8935a", .02), p.box(x0 - .05, x1 + .05, y1 - 1.0, y1 + .02, z + .78, z + .84, "wood", "#fff3d6", .015)
        for j in range(6):
            p.box(x0 + .08 + j * .35, x0 + .36 + j * .35, y1 - .05, y1 - .035, z + .12, z + .68, "wood", kl[(j + k) % 4], .01)
        g.binnen += [(x0, x1, y1 - .95, y1 - .05, z, z + .84, False)]
        for j, (c, r, n) in enumerate(((("#ff8a2e", .085, 22), ("#e8362f", .075, 24), ("#8fd04a", .09, 18)), (("#ffd23f", .08, 22), ("#8a3f9a", .07, 24), ("#ff6f91", .085, 20)))[k]):
            berg_(x0 + .36 + j * .71, y1 - .50, z + .84, r, c, n)
    for k in range(5):                                     # melons in the middle at the back, coconuts
        ell(p, (-1.0 + k * .5, y0 + .6, z + .98), (.19, .19, .17), "#3f8f3a", "gloss", 14, 9)
        for j in range(5):
            t = j * 2 * PI / 5
            p.pipe([(-1.0 + k * .5 + .192 * math.sin(u) * math.cos(t), y0 + .6 + .192 * math.sin(u) * math.sin(t), z + .98 + .172 * math.cos(u)) for u in np.linspace(.2, 2.6, 7)], .016, "gloss", "#a8d86a", 4)
    p.box(-1.4, 1.4, y0 + .15, y0 + 1.0, z, z + .80, "wood", "#a8703c", .02), g.doos(-1.4, 1.4, y0 + .1, y0 + 1.0, z + .8, z)
    for k in range(6):                                     # straw hats and lamps on the wall
        x = -2.9 + k * 1.16
        q = Part()
        q.lathe([(.27, 0), (.28, .015), (.14, .03), (.13, .13), (.0, .16)], "fabric", ("#ecd08a", "#e0b868")[k % 2], 18), q.lathe([(.145, .035), (.142, .07)], "fabric", kl[k % 4], 16)
        p.put(q, [(x, y0 + .12, z + 1.75)], R=rotx(-PI / 2 + .1))
    for x, c in ((-2.4, "#ff6a3a"), (-.8, "#ffcf7a"), (.8, "#8fe0ff"), (2.4, "#ff9ad0")):
        lampion(p, x, y1 + .35, z + 2.15, c, .22, .4)
    aap_ = Part()                                          # a monkey hangs from the rim and wants a banana
    ell(aap_, (0, 0, 0), (.13, .11, .18), "#8a5a34", "fabric", 12, 9), aap_.ball((0, .04, -.26), .12, "fabric", "#8a5a34", 12, 8), ell(aap_, (0, .13, -.27), (.08, .04, .075), "#f0c8a0", "fabric", 10, 7)
    for e in (-1, 1):
        aap_.ball((e * .035, .165, -.245), .014, "gloss", "#1c1614", 6, 4), aap_.ball((e * .125, .03, -.26), .042, "fabric", "#f0c8a0", 8, 5)
        aap_.pipe(curve([(e * .08, 0, .12), (e * .16, .02, .34), (e * .06, .0, .56)], 7), .032, "fabric", "#8a5a34", 6)
        aap_.pipe(curve([(e * .10, .02, -.10), (e * .26, .10, -.20), (e * .30, .16, -.42)], 7), .030, "fabric", "#8a5a34", 6)
    p.put(aap_, [(-1.9, y1 + .74, z + 2.05)], .2)
    # the boat with fruit, a place to sit with feet in the water, a duck board
    b_ = sloep("#e8362f")
    for k in range(9):
        ell(b_, (-1.0 + (k % 5) * .42, -.22 + .4 * (k // 5), .72), (.19, .18, .16), ("#3f8f3a", "#ffc52e", "#ff8a2e")[k % 3], "gloss", 11, 8)
    p.put(b_, [(-3.5, .95, -1.25)], .1)
    for x, c in ((-4.9, "#ffc52e"), (4.9, "#2f9fb0"), (4.4, "#ff6f91")):
        zitkussen(p, x, -1.0 - .3 * (x == 4.4) * 3, z, c, .33)
    for x in (-5.5, 5.5):
        paal(p, x, -.35, -5., z + 2.4, .10), g.doos(x - .1, x + .1, -.45, -.25, z + 2., z)
    garland(p, (-5.5, -.35, z + 2.3), (-X, y1 + .7, z + H), .3, .4, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05), garland(p, (X, y1 + .7, z + H), (5.5, -.35, z + 2.3), .3, .4, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    q = Part()                                             # a pair of scales with a watermelon
    q.lathe([(.16, 0), (.12, .06), (.03, .10), (.03, .5), (0, .52)], "gloss", GOUD, 14)
    q.cyl((-.32, 0, .50), (.32, 0, .44), .018, "gloss", GOUD, 6)
    for e, zz in ((-.32, .30), (.32, .22)):
        q.lathe([(.02, 0), (.13, .04), (.14, .07)], "gloss", GOUD, 12, (e, 0, zz - .1))
        q.cyl((e, 0, zz - .04), (e, 0, zz + .2), .008, "gloss", GOUD, 4)
    p.put(q, [(0, y0 + .5, z + .80)]) if False else None
    g.lamp(0, -4.6, z + 2.2, 300., "#ffd9a0"), g.lamp(0, -1.2, z + 2.2, 150., "#ffcf8a")
    g.zalen.append((0., y1 + .05, z, 0., 2 * X - .4, y1 - y0 - .4, H - .1, 2 * X - .6, 1))
    g.grond = []
    g.deuren = [(0., 0., 3.0, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 4: two trees and a bridge of rope
def boom2():
    """Two mighty trunks: on one a hut like an acorn, on the other a look-out; planks on ropes between them, a swing, a straight slide."""
    w, d = 18.0, 10.4
    g = Gebouw("Boom2", w, d, 934)
    g.voet = None
    p, rng = g.p, g.rng
    A, B = np.array([-5.2, -5.6]), np.array([4.6, -6.0])
    z, z2, schors = 3.4, 4.1, "#7a5a3f"
    def stam(M, r0, hoog, seed):
        zs = np.array([-3.8, -.6, 0, .5, 1.3, 3., 6., 9., hoog])
        rs = r0 * np.array([2.1, 1.9, 1.65, 1.35, 1.12, 1., .92, .82, .6])
        t = np.linspace(0, 2 * PI, 37)
        P = np.array([[(M[0] + r * (1 + .07 * math.sin(7 * a + zz * .3 + seed) + .03 * math.sin(15 * a)) * math.cos(a), M[1] + r * (1 + .07 * math.sin(7 * a + zz * .3 + seed) + .03 * math.sin(15 * a)) * math.sin(a), zz) for a in t] for zz, r in zip(zs, rs)])
        p.sheet(P, "bark", schors, np.stack(np.broadcast_arrays(t[None] * r0, zs[:, None]), 2), flip=True)
        for k in range(6):
            a = k * PI / 3 + seed
            e = np.array([math.cos(a), math.sin(a)])
            p.pipe(curve([(*(M + e * r0 * 1.1), 1.2), (*(M + e * r0 * 1.8), .4), (*(M + e * r0 * 2.7), .05), (*(M + e * r0 * 3.3), -.3)], 9), .24, "bark", schors, 7)
        kr = [(0, 0, hoog + 1.0, 3.0)]
        for k in range(5):
            a = k * 2 * PI / 5 + seed * .7
            L = 3.1
            e = np.array([math.cos(a), math.sin(a)])
            p.pipe(curve([(*(M + e * r0 * .5), hoog - 2.6), (*(M + e * L * .5), hoog - 1.7), (*(M + e * L), hoog - .4)], 8), .26, "bark", schors, 7)
            kr.append((e[0] * L, e[1] * L, hoog + .2 + .5 * (k % 2), 2.35))
        for x, y, zz, r in kr:
            groen(p, (M[0] + x - r, M[1] + y - r, zz - r * .6), (M[0] + x + r, M[1] + y + r, zz + r * .75), int(85 * r * r), rng, .5, LOOF[(seed) % 3])
        g.doos(M[0] - r0 * .75, M[0] + r0 * .75, M[1] - r0 * .95, M[1] + r0 * .95, hoog), g.doos(M[0] - r0 * .95, M[0] + r0 * .95, M[1] - r0 * .75, M[1] + r0 * .75, hoog)
    stam(A, 1.15, 11.5, 0), stam(B, 1.0, 10.5, 1)
    def vloer(M, R, zz, r0):
        n = 16
        for k in range(n):
            a, b = 2 * PI * k / n + .01, 2 * PI * (k + 1) / n - .01
            p.plate(np.array([M + r * np.array([math.cos(t), math.sin(t)]) for r, t in ((r0, a), (R, a), (R, b), (r0, b))]), (), zz, .08, "wood", HOUT[k % 4])
        p.pipe([(*(M + (R - .1) * np.array([math.cos(t), math.sin(t)])), zz - .14) for t in np.linspace(0, 2 * PI, 25)[:-1]], .09, "bark", "#6f5138", 7, loop=True)
        for k in range(7):
            a = 2 * PI * k / 7 + .3
            e = np.array([math.cos(a), math.sin(a)])
            p.cyl((*(M + e * r0 * .9), zz - 1.9), (*(M + e * (R - .4)), zz - .12), .10, "bark", schors, 7)
        for f, h in ((.92, .38), (.71, .71), (.38, .92)):
            g.doos(M[0] - R * f, M[0] + R * f, M[1] - R * h, M[1] + R * h, zz, zz - .3, True)
    RA, RB = 3.15, 2.7
    vloer(A, RA, z, 1.0), vloer(B, RB, z2, .9)
    # the acorn: a round hut with a cap of scales
    H = 2.0
    ch = A + [-1.0, -1.55]
    Rh = 1.35
    deur = PI / 2 - .7
    hd = math.asin(.52 / Rh)
    t = np.linspace(deur + hd, deur - hd + 2 * PI, 30)
    vorm = ((Rh * .80, 0), (Rh * .97, .5), (Rh, 1.1), (Rh * .97, H))
    p.sheet(np.array([[(ch[0] + r * math.cos(a), ch[1] + r * math.sin(a), z + zz) for a in t] for r, zz in vorm]), "gloss", "#c8803c", None, flip=True)
    p.sheet(np.array([[(ch[0] + (r - .08) * math.cos(a), ch[1] + (r - .08) * math.sin(a), z + zz) for a in t] for r, zz in vorm]), "glowpaint", rgb("#ffd9a0", .3), None, flip=False)
    for k in range(5):
        r0, zz = (Rh + .32) * math.cos(k * .30), z + H - .1 + 1.35 * math.sin(k * .30)
        n = max(7, int(2 * PI * r0 / .42))
        for j in range(n):
            a = 2 * PI * (j + .5 * (k % 2)) / n
            ell(p, (ch[0] + r0 * math.cos(a), ch[1] + r0 * math.sin(a), zz), (.27, .27, .17), tone("#8a5a34", 1. + .08 * ((j + k) % 2)), "wood", 9, 6)
    ell(p, (ch[0], ch[1], z + H - .05), (Rh + .22, Rh + .22, 1.32), "#7a4a2c", "wood", 18, 10), p.pipe(curve([(ch[0], ch[1], z + H + 1.2), (ch[0] + .05, ch[1], z + H + 1.55), (ch[0] + .25, ch[1], z + H + 1.8)], 6), .11, "bark", "#6f5138", 8)
    for a in (deur - 1.5, deur + 1.6):
        q = Part()
        q.quad((0, .02, 0), RIGHT, UP, .52, .52, "kamer", (0, 0, 1, 1), (1., 1., 1., .3)), q.pipe([(.27 * math.cos(u), .04, .27 * math.sin(u)) for u in np.linspace(0, 2 * PI, 17)[:-1]], .045, "gloss", "#ffc52e", 6, loop=True)
        p.put(bak(q), [(ch[0] + Rh * math.cos(a), ch[1] + Rh * math.sin(a), z + 1.15)], a - PI / 2)
    lampion(p, ch[0], ch[1], z + 1.65, "#ffcf7a", .18, .3), zitkussen(p, ch[0] - .3, ch[1] - .4, z, "#e8362f", .34)
    n0 = len(g.dozen)
    ringmuur(g, ch[0], ch[1], Rh, deur, .52, z + H, 7)
    g.dozen[n0:] = [(*b[:4], z, *b[5:]) for b in g.dozen[n0:]]
    # the look-out on B: a roof like a toadstool
    p.lathe([(2.3, -.10), (2.35, .05), (2.0, .75), (1.2, 1.35), (0, 1.6)], "gloss", "#e8362f", 28, (*B, z2 + 2.5)), p.lathe([(0, -.05), (2.3, -.10)], "glowpaint", rgb("#fff0d8", .25), 28, (*B, z2 + 2.5), 80) if False else p.plate(cirkel(*B, 2.28, 28), (), z2 + 2.42, .02, "glowpaint", rgb("#fff0d8", .25))
    for k in range(9):
        a, r = k * 2.4, 1.0 + .95 * ((k * .37) % 1)
        zz = np.interp(r, [0, 1.2, 2.0, 2.35], [1.6, 1.35, .75, .05])
        ell(p, (B[0] + r * math.cos(a), B[1] + r * math.sin(a), z2 + 2.5 + zz), (.22, .22, .09), "#ffffff", "gloss", 11, 6)
    for k in range(5):
        a = k * 2 * PI / 5 + .35
        e = B + 2.0 * np.array([math.cos(a), math.sin(a)])
        p.cyl((*e, z2), (*e, z2 + 2.45), .06, "bark", schors, 7)
    # the bridge: boards on ropes, a soft hollow in the middle
    u = unit(B - A)
    a_, b_ = A + u * (RA - .15), B - u * (RB - .15)
    L = float(np.linalg.norm(b_ - a_))
    n = int(L / .30)
    s_ = np.array([-u[1], u[0]])
    zv = lambda f: z + (z2 - z) * f - .42 * 4 * f * (1 - f) * .8
    for k in range(n):
        f = (k + .5) / n
        c = a_ + (b_ - a_) * f
        q = Part()
        q.box(-.11, .11, -.55, .55, -.05, 0, "wood", HOUT[k % 4], .01)
        p.put(q, [(*c, zv(f))], math.atan2(u[1], u[0]))
    for e in (-.56, .56):
        for h_ in (0., .92):
            p.pipe([(*(a_ + (b_ - a_) * f + s_ * e), zv(f) + h_) for f in np.linspace(0, 1, 15)], .035 if h_ else .028, "fabric", "#d9c59a", 6)
        for f in np.linspace(.03, .97, 13):
            c = a_ + (b_ - a_) * f + s_ * e
            p.cyl((*c, zv(f)), (*c, zv(f) + .92), .012, "fabric", "#d9c59a", 4)
    m = 11
    for k in range(m):
        f0, f1 = k / m, (k + 1) / m
        c0, c1 = a_ + (b_ - a_) * f0, a_ + (b_ - a_) * f1
        y = (c0[1] + c1[1]) / 2
        g.doos(min(c0[0], c1[0]) - (.45 if k == 0 else 0), max(c0[0], c1[0]) + (.45 if k == m - 1 else .02), y - .6, y + .6, zv((f0 + f1) / 2), zv((f0 + f1) / 2) - .25, True)
        for e in (-.62, .62):
            g.doos(min(c0[0], c1[0]), max(c0[0], c1[0]), y + e - .04, y + e + .04, zv(.5) + 1.2, zv((f0 + f1) / 2) - .1)
    # up: a stair in front of A, straight and wide
    m = 10
    xs, ys = A[0] + 1.35, A[1] + RA - .35
    for k in range(m):
        zz = z * (k + 1) / m
        y = ys + .34 * (m - k)
        p.box(xs - .6, xs + .6, y - .36, y, zz - .08, zz, "wood", HOUT[k % 4], .012), g.doos(xs - .6, xs + .6, y - .34, y, zz, zz - .3 if zz > 1. else 0, True)
    for e in (-.56, .56):
        p.cyl((xs + e, ys + .34 * m, .15), (xs + e, ys, z - .12), .05, "bark", schors, 7), p.cyl((xs + e, ys + .34 * m - .1, 1.2), (xs + e, ys, z + .92), .03, "fabric", "#d9c59a", 5)
        p.cyl((xs + e, ys + .34 * m - .1, -.3), (xs + e, ys + .34 * m - .1, 1.25), .05, "bark", schors, 7)
    # rails
    def rond_(M, R, zz, open_):
        T = np.linspace(0, 2 * PI, 41)
        T = (T + open_[0][1]) % (2 * PI) if False else T
        run = []
        for a in list(T) + [None]:
            vrij = a is None or any(abs((a - o + PI) % (2 * PI) - PI) < h for o, h in open_)
            if vrij:
                if len(run) > 1:
                    touwleuning(p, [M + (R - .08) * np.array([math.cos(x), math.sin(x)]) for x in run], zz, rng, .95, 1.6)
                    for x in run:
                        c = M + (R - .06) * np.array([math.cos(x), math.sin(x)])
                        g.doos(c[0] - .17, c[0] + .17, c[1] - .17, c[1] + .17, zz + .95, zz)
                run = []
            else:
                run.append(a)
    hoek = math.atan2(u[1], u[0])
    rond_(A, RA, z, [(hoek, .30), (math.atan2(RA - .35, 1.35), .32)])
    gl = PI / 2 - .25
    rond_(B, RB, z2, [(hoek + PI, .34), (gl, .32)])
    # the slide, straight down to the front
    e = np.array([math.cos(gl), math.sin(gl)])
    P = [(*(B + e * (RB - .55)), z2 + .36), (*(B + e * (RB + .25)), z2 + .18), (*(B + e * (RB + 1.6)), z2 - .95), (*(B + e * (RB + 3.0)), z2 - 2.35), (*(B + e * (RB + 4.0)), z2 - 3.2) , (*(B + e * (RB + 4.9)), .42), (*(B + e * (RB + 5.7)), .30)]
    l = buig(P, 46)
    goot(p, l, .55, "#ffc52e", "#2f9f5a", grond=lambda x, y: 0.), glij(g, l, 18)
    # below: a swing for two, mushrooms, a ladder of cloth, a sleeping owl
    q = Part()
    for s in (-.75, .75):
        q.cyl((s, 0, 0), (s, 0, -2.55), .018, "fabric", "#e9dcc0", 5)
    q.box(-.9, .9, -.2, .2, -2.62, -2.55, "wood", "#e8362f", .015), q.box(-.9, .9, -.22, -.17, -2.55, -2.05, "wood", "#e8362f", .015)
    c = a_ + (b_ - a_) * .5
    p.put(q, [(float(c[0]), float(c[1]), zv(.5) - .05)])
    for k in range(9):
        a = k * .7 + .2
        x, y, r = B[0] + 2.4 * math.cos(a), B[1] + 2.0 * math.sin(a), .16 + .10 * (k % 3)
        p.lathe([(r * .38, 0), (r * .30, r * 1.2), (0, r * 1.3)], "gloss", "#fff6e2", 10, (x, y, 0)), p.lathe([(r * 1.1, 0), (r * .95, r * .45), (0, r * .85)], "gloss", ("#e8362f", "#ff8a2e")[k % 2], 14, (x, y, r * 1.1))
    q = Part()
    ell(q, (0, 0, .24), (.17, .15, .25), "#a8703c", "fabric", 12, 9), ell(q, (0, .08, .22), (.12, .09, .18), "#f0dcb0", "fabric", 10, 8)
    for s in (-1, 1):
        ell(q, (s * .075, .12, .38), (.075, .03, .075), "#fff6e2", "fabric", 11, 7), ell(q, (s * .075, .15, .372), (.045, .012, .010), "#3a2a20", "gloss", 8, 4), ell(q, (s * .11, .02, .50), (.03, .03, .07), "#a8703c", "fabric", 7, 5), ell(q, (s * .17, -.01, .22), (.04, .11, .17), "#8a5a34", "fabric", 9, 7)
    q.cyl((0, .14, .34), (0, .20, .32), .025, "gloss", "#ffb02e", 6, .004)
    p.put(q, [(float(c[0]) - 1.6, float(c[1]) + .55, zv(.33) + .92)], .3) if False else p.put(q, [(B[0] + .4, B[1] + 2.05, z2 + .98)], .0) if False else p.put(q, [(A[0] + 2.1, A[1] - 2.2, z + .95)], -.5)
    for k in range(8):
        t_ = k * .785 + .2
        for M, R, zz in ((A, RA, z), (B, RB, z2)):
            if k % 2 == 0:
                lampion(p, M[0] + (R - .3) * math.cos(t_), M[1] + (R - .3) * math.sin(t_), zz - .55, ("#ffcf7a", "#ff9ad0", "#a8ecff", "#b8f08a")[k // 2], .16, .3)
    g.lamp(A[0], A[1] + 2.4, z + 1.9, 190., "#ffc070"), g.lamp(B[0], B[1] + 1.4, z2 + 1.9, 190., "#ffc070"), g.lamp(float(ch[0]), float(ch[1]), z + 1.6, 140., "#ffb060")
    g.top = (float(B[0]) - 1.2, float(B[1]) + 1.2, z2, 0.)
    g.grond = []
    stoep(g, float(xs) - 1.1, float(xs) + 1.1, .5, 2.0, "hout")
    g.deuren = [(float(xs), 2.0, 1.8, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 5: the rescue hut in the mud flats
def wad1():
    """High and dry on four legs, for whoever is caught by the tide: a white hut with a red roof, stairs, a bell, a light, and seals below."""
    w, d = 9.6, 10.6
    g = Gebouw("Wad1", w, d, 935)
    g.voet = None
    p, rng = g.p, g.rng
    z = 4.6
    X0, X1, y0, y1 = -3.3, 3.3, -9.4, -4.0
    # legs in red and white rings, crosses between them
    for x in (X0 + .4, X1 - .4):
        for y in (y0 + .4, y1 - .4):
            for k in range(8):
                a, b = -3.4 + k * 1.0, -3.4 + (k + 1) * 1.0
                p.cyl((x, y, a), (x, y, min(b, z - .1)), .19, "gloss", ("#e8362f", "#ffffff")[k % 2] if a > -.6 else "#6f5138", 14)
            g.doos(x - .19, x + .19, y - .19, y + .19, z - .1)
    for (xa, ya), (xb, yb) in (((X0 + .4, y0 + .4), (X1 - .4, y0 + .4)), ((X0 + .4, y0 + .4), (X0 + .4, y1 - .4)), ((X1 - .4, y0 + .4), (X1 - .4, y1 - .4))):
        p.cyl((xa, ya, .6), (xb, yb, z - .6), .06, "gloss", "#ffffff", 7), p.cyl((xb, yb, .6), (xa, ya, z - .6), .06, "gloss", "#ffffff", 7)
    planken(p, X0, X1, y0, y1, z, rng, "x"), p.box(X0, X1, y0, y1, z - .28, z - .07, "wood", "#ffffff", .02), g.doos(X0, X1, y0, y1, z, z - .3, True)
    # the hut
    a0, a1, b0, b1, H = -2.0, 2.0, -8.8, -5.6, 2.3
    for (a, b), yaw, L, gt in ((((a0, b1), (a1, b1)), 0., 4.0, [(-1.55, -.55, .9, 1.85, 0), (.35, 1.35, .02, 2.05, 1)]), (((a1, b1), (a1, b0)), -PI / 2, 3.2, [(-.6, .6, .9, 1.85, 0)]), (((a1, b0), (a0, b0)), PI, 4.0, [(-.6, .6, .9, 1.85, 0)]), (((a0, b0), (a0, b1)), PI / 2, 3.2, [(-.6, .6, .9, 1.85, 0)])):
        q = Part()
        slab(q, L, H, "wood", "#ffffff", [gat(*v[:4]) for v in gt], dik=.16)
        for u, v, e, f, s in gt:
            if s:
                voordeur(q, (u + v) / 2, v - u, e, f, "#e8362f", -.16, licht=False, dubbel=False, trim="#ffd23f")
            else:
                raam(q, u, v, e, f, -.16, "#e8362f", "kruis", 0, "#e8362f", None, rng, kans=1.)
        for zz in np.arange(.2, H, .2):
            vrij = [(-L / 2, L / 2)]
            for u, v, e, f, s in gt:
                if e - .1 < zz < f + .1:
                    vrij = [t for x, y in vrij for t in ((x, min(y, u - .1)), (max(x, v + .1), y)) if t[1] - t[0] > .05]
            for x, y in vrij:
                q.box(x, y, 0, .014, zz - .008, zz + .008, "wood", "#d8dce0", 0)
        p.put(bak(q), [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, z)], yaw)
    n = 4                                                  # a pointed roof on four sides
    m = np.array([(a0 + a1) / 2, (b0 + b1) / 2])
    schilddak(p, rechthoek(a0, a1, b1, b0), z + H, 1.55, .45, "gloss", "#e8362f")
    g.doos(a0, a1, b0, b1, z + H, z), g.doos(a0 + .8, a1 - .8, b0 + .8, b1 - .8, z + H + .9, z + H)
    # the light on top, a vane in the shape of a seal
    p.cyl((m[0], m[1], z + H + 1.2), (m[0], m[1], z + H + 1.9), .28, "gloss", "#ffffff", 16)
    p.lathe([(.36, 0), (.36, .06), (.30, .08), (.30, .48), (.36, .50), (.20, .72), (0, .80)], "gloss", "#e8362f", 18, (m[0], m[1], z + H + 1.86)), p.cyl((m[0], m[1], z + H + 1.96), (m[0], m[1], z + H + 2.32), .315, "glow", rgb("#ffe08a", .15), 18)
    p.cyl((m[0], m[1], z + H + 2.6), (m[0], m[1], z + H + 3.4), .025, "gloss", GOUD, 6)
    ell(p, (m[0] + .05, m[1], z + H + 3.45), (.36, .02, .11), GOUD, "gloss", 12, 6), p.ball((m[0] + .38, m[1], z + H + 3.58), .09, "gloss", GOUD, 9, 6), ell(p, (m[0] - .34, m[1], z + H + 3.50), (.12, .015, .10), GOUD, "gloss", 8, 5)
    # stairs: two flights with a landing half way
    br, T = 1.1, .33
    n1 = 7
    zm = z / 2
    x0_ = X1 + .1 - br
    ys = -.35
    for k in range(n1):
        zz = zm * (k + 1) / n1
        y = ys - T * k
        p.box(-3.2, -3.2 + br, y - T - .03, y, zz - .07, zz, "wood", HOUT[k % 4], .012), g.doos(-3.2, -3.2 + br, y - T, y, zz, zz - .3 if zz > 1. else 0, True)
    ym = ys - T * n1
    planken(p, -3.2, -3.2 + br + .1, ym - 1.2, ym + .02, zm, rng, "x"), g.doos(-3.2, -3.2 + br + .1, ym - 1.2, ym + .02, zm, zm - .3, True)
    n2 = 7
    for k in range(n2):                                    # the second flight goes to the right, along the front of the deck
        zz = zm + (z - zm) * (k + 1) / n2
        x = -3.2 + br + T * k
        p.box(x - .02, x + T + .03, ym - 1.2, ym - .1, zz - .07, zz, "wood", HOUT[k % 4], .012), g.doos(x, x + T, ym - 1.2, ym - .1, zz, zz - .3, True)
    xe = -3.2 + br + T * n2
    planken(p, xe, xe + 1.25, y1 - .02, ym - .1, z, rng, "x") if ym - .1 > y1 else None
    g.doos(xe, xe + 1.25, y1 - .1, ym - .1, z, z - .3, True)
    p.box(xe, xe + 1.25, y1, ym - .1, z - .22, z - .07, "wood", "#ffffff", .02)
    for x, y, zz in ((-3.15, ys - .1, .3 + .95), (-3.2 + br - .05, ys - .1, .3 + .95), (-3.15, ym - 1.1, zm + .95), (-3.15, ym, zm + .95), (-3.2 + br, ym, zm + .95), (xe, ym - .15, z + .95), (xe + 1.2, ym - .15, z + .95)):
        p.box(x - .05, x + .05, y - .05, y + .05, -3.6 if zz < z else z - 1., zz, "wood", "#ffffff", .01)
    for a, b in (((-3.15, ys - .1, 1.2), (-3.15, ym, zm + .92)), ((-3.2 + br - .05, ys - .1, 1.2), (-3.2 + br - .05, ym, zm + .92)), ((-3.15, ym, zm + .92), (-3.15, ym - 1.15, zm + .92)), ((-3.2 + br, ym - .05, zm + .92), (xe, ym - .15, z + .92)), ((xe, ym - .15, z + .92), (xe + 1.2, ym - .15, z + .92)), ((xe + 1.2, ym - .15, z + .92), (xe + 1.2, y1, z + .92))):
        p.cyl(a, b, .035, "wood", "#e8362f", 7)
    g.doos(-3.25, -3.17, ym - 1.2, ym, zm + .95, zm), g.doos(-3.2, -3.2 + br, ym - 1.28, ym - 1.2, zm + .95, zm), g.doos(xe + 1.18, xe + 1.28, y1, ym - .1, z + .95, z), g.doos(xe, xe + 1.25, ym - .16, ym - .08, z + .95, z)
    # the slide on the right of the deck, into soft mud
    gx = 2.55
    P = [(gx, y1 - .45, z + .36), (gx, y1 + .4, z + .16), (gx, y1 + 1.6, z - .75), (gx + .1, y1 + 3.0, z - 2.1), (gx + .1, y1 + 4.3, 1.25), (gx + .1, y1 + 5.4, .5), (gx + .1, y1 + 6.4, .32)]
    l = buig(P, 56)
    goot(p, l, .55, "#ffc52e", "#ffffff", grond=lambda x, y: -3.), glij(g, l, 20)
    e = .06
    for pts in ([(xe + 1.25, y1 - e), (gx - .62, y1 - e)], [(gx + .62, y1 - e), (X1 - e, y1 - e), (X1 - e, y0 + e), (X0 + e, y0 + e), (X0 + e, y1 - e), (xe, y1 - e)]):
        leun(g, pts, z, rng, .95, "#ffffff", 1.0)
    # a bell, a telescope, boots, a flag, a bench, a ladder of life rings
    bx_, by_ = -2.55, -5.1
    p.box(bx_ - .05, bx_ + .05, by_ - .05, by_ + .05, z, z + 2.0, "wood", "#ffffff", .01), p.box(bx_ - .05, bx_ + .55, by_ - .04, by_ + .04, z + 1.92, z + 2.0, "wood", "#ffffff", .01)
    p.lathe([(.20, 0), (.18, .06), (.13, .22), (.05, .30), (0, .31)], "gloss", GOUD, 16, (bx_ + .42, by_, z + 1.55)), p.ball((bx_ + .42, by_, z + 1.55), .045, "gloss", "#8a6a2a", 7, 5), p.cyl((bx_ + .42, by_, z + 1.52), (bx_ + .42, by_, z + 1.10), .012, "fabric", "#e9dcc0", 5)
    telescoop(p, 2.7, -8.8, z, PI * 1.2, 1.), laarzen(p, 1.55, b1 + .3, z, "#ffc52e"), bankje(p, 0., -9.0 + .05, z, 0., "#2f7fd0") if False else None
    vlaggetje(p, X0 + .1, y0 + .1, z + .9, 2.6, ("#ffc52e", "#2f64c0", "#ffc52e"), 1.1)
    q = Part()
    q.pipe([(.30 * math.cos(a), 0, .30 * math.sin(a)) for a in np.linspace(0, 2 * PI, 21)[:-1]], .085, "gloss", "#ffffff", 9, loop=True)
    for k in range(4):
        q.pipe([(.30 * math.cos(a), 0, .30 * math.sin(a)) for a in np.linspace(k * PI / 2 + .2, k * PI / 2 + .75, 5)], .092, "gloss", "#e8362f", 9)
    p.put(q, [(-.05, b1 + .10, z + 1.45)])
    # seals on the sand below, shells, a crab, a stranded float
    zeehond(p, -.4, -3.3, .02, .5, 1.05), zeehond(p, .95, -5.6, .02, 1.9, .85, "#a8a294"), zeehond(p, -1.5, -6.3, .02, -.8, .62, "#e6e2d8")
    g.doos(-1.1, .3, -3.9, -2.7, .45), g.doos(.4, 1.5, -6.2, -5.1, .4)
    for x, y, r in ((-.9, -4.6, 2.3), (.9, -7.2, 1.7)):
        p.plate(cirkel(x, y, r, 26, r * .7), (), .012, 0., "glow", rgb("#7fc4d8", .85))
    for k in range(12):
        ell(p, (rng.uniform(-4, 4), rng.uniform(-9.5, -.8), .02), (.05, .04, .025), ("#ffd9c0", "#fff6ea", "#e8b8a0")[k % 3], "gloss", 7, 4)
    q = Part()
    ell(q, (0, 0, .07), (.13, .09, .05), "#e8502e", "gloss", 12, 7)
    for s in (-1, 1):
        q.ball((s * .04, .07, .15), .018, "gloss", "#1c1c20", 6, 4), ell(q, (s * .18, .09, .09), (.055, .035, .03), "#e8502e", "gloss", 8, 5)
        for k in range(3):
            q.pipe([(s * .10, -.05 + .04 * k, .07), (s * .19, -.07 + .05 * k, .09), (s * .22, -.08 + .06 * k, .0)], .010, "gloss", "#c83a20", 4)
    p.put(q, [(2.2, -2.2, .0)], .7, 1.4) if False else p.put(q, [(-1.6, -1.6, .0)], .7, 1.4)
    g.lamp(m[0], m[1], z + H + 2.2, 380., "#ffe08a"), g.lamp(.9, b1 + .6, z + 2.0, 130., "#ffc88a")
    g.top = (-2.6, -7.0, z, 0.)
    g.grond = []
    stoep(g, -3.6, -1.7, -.36, 1.0, "hout")
    g.deuren = [(-2.65, 1.0, 1.6, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 6: bee-hives of earth
def leem3():
    """Five pointed domes of earth in a row like sugar loaves, painted bands, a carpet in the door, a well with a bucket."""
    w, d = 13.0, 10.2
    g = Gebouw("Leem3", w, d, 936)
    g.voet = None
    p, rng = g.p, g.rng
    kl = ("#d48c58", "#e6b27a", "#c87848", "#dca06a", "#cf8a5c")
    band = ("#ffffff", "#1f8fa8", "#c8302f", "#ffc52e", "#ffffff")
    zet_ = ((-4.5, -4.6, 1.75, 4.6), (-1.0, -5.6, 2.15, 6.0), (2.9, -4.7, 1.85, 5.0), (.9, -8.0, 1.45, 3.9), (5.0, -7.3, 1.35, 3.6))
    for i, (cx, cy, R, H) in enumerate(zet_):
        deur = -PI / 2 - .15 if i == 3 else PI / 2 + (.25 if cx < -2 else -.2 if cx > 2 else 0.)
        open_ = i == 1
        half = .78 if open_ else .55
        prof = lambda zz: R * (1.04 if zz < 1.2 else 1.) * (1 - max(0, zz - .4) / (H - .4)) ** .62 if zz < H else 0.
        zs = [0, .4, .9, 1.4, 1.9, 2.3, 2.8, 3.4, 4.1, 4.8, 5.5]
        zs = [v for v in zs if v < H - .25] + [H - .22, H - .02]
        dh = 2.05
        for a, b in zip(zs[:-1], zs[1:]):                  # rings; below the lintel they leave the door open
            laag = b <= dh + .3
            hd = math.asin(min(.95, half / max(prof(a), .6))) if laag else 0.
            t = np.linspace(deur + hd, deur - hd + 2 * PI, 37)
            c = kl[i]
            P = np.array([[(cx + prof(zz) * (1 + .012 * math.sin(5 * u + i)) * math.cos(u), cy + prof(zz) * (1 + .012 * math.sin(5 * u + i)) * math.sin(u), zz) for u in t] for zz in (a, b)])
            p.sheet(P, "stuc", c, np.stack([np.stack([t * R, np.full(37, a)], 1), np.stack([t * R, np.full(37, b)], 1)]), flip=True)
        t = np.linspace(0, 2 * PI, 37)
        for zz, c in ((2.55, band[i]), (2.72, "#fff3d6"), (H * .72, band[(i + 1) % 5])):
            if zz < H - .4:
                p.sheet(np.array([[(cx + (prof(v) + .018) * math.cos(u), cy + (prof(v) + .018) * math.sin(u), v) for u in t] for v in (zz, zz + .13)]), "paint", c, None, flip=True)
        for k in range(10):                                # stones that stick out: steps for the builders, and he likes to count them
            for zz in (1.75, H * .60):
                u = deur + PI / 10 + k * PI / 5
                r = prof(zz)
                if zz < 2. and abs((u - deur + PI) % (2 * PI) - PI) < .6:
                    continue
                p.box(-.07, .07, 0, .20, -.06, .06, "stone", tone(kl[i], .85), .02, None) if False else p.cyl((cx + (r - .1) * math.cos(u), cy + (r - .1) * math.sin(u), zz), (cx + (r + .16) * math.cos(u), cy + (r + .16) * math.sin(u), zz + .02), .07, "stone", tone(kl[i], .82), 6)
        p.lathe([(.16, 0), (.18, .06), (.07, .16), (.09, .24), (0, .40)], "gloss", GOUD if i == 1 else "#fff3d6", 12, (cx, cy, H - .08))
        m = np.array([cx + prof(.6) * math.cos(deur), cy + prof(.6) * math.sin(deur)])
        q = Part()                                         # the porch of the door
        if not open_:
            slab(q, 1.66, 2.45, "stuc", tone(kl[i], 1.08), [gat(-.5, .5, .04, 1.98)], dik=.5, y=.24)
            voordeur(q, 0, 1.0, .04, 1.98, ("#1f8fa8", "#c8302f", "#2f7f5a", "#8a3f7a", "#e0a030")[i], -.02, licht=False, dubbel=False, trim="#fff3d6")
        else:
            for e in (-1, 1):
                q.box(e * 1.0 - .2, e * 1.0 + .2, -.35, .28, 0, 2.3, "stuc", tone(kl[i], 1.08), .03)
            q.box(-1.2, 1.2, -.35, .28, 2.3, 2.62, "stuc", tone(kl[i], 1.08), .04)
            for k in range(7):
                q.plate(np.array([(0, 0)] * 3), (), 0, 0, "paint", WHITE) if False else upright(q, np.array([(-1.05 + k * .3, 2.36), (-.75 + k * .3, 2.36), (-.90 + k * .3, 2.56)]), (), .295, .012, "paint", band[k % 5])
        p.put(bak(q), [(m[0], m[1], 0)], deur - PI / 2)
        if open_:                                          # the hall inside: light through little holes, cushions, tea
            t = np.linspace(deur + .42, deur - .42 + 2 * PI, 33)
            r = R - .28
            p.sheet(np.array([[(cx + r * f * math.cos(u), cy + r * f * math.sin(u), zz) for u in t] for f, zz in ((1., 0), (1., 1.5), (.85, 2.4), (.5, 3.6), (.1, 4.6))]), "glowpaint", rgb("#ffd9a0", .28), None, flip=False)
            p.plate(cirkel(cx, cy, r, 30), (), .03, 0., "stuc", "#e6c090")
            for rr, c in ((1.45, "#a8302a"), (1.28, "#1f5f8a"), (1.1, "#ffc52e"), (.92, "#a8302a")):
                p.plate(cirkel(cx, cy, rr, 28), (), .034 + .004 * (1.5 - rr) * 4, 0., "fabric", c)
            for k in range(6):
                u = deur + 1.0 + k * (2 * PI - 2.0) / 5
                zitkussen(p, cx + 1.45 * math.cos(u), cy + 1.45 * math.sin(u), .04, ("#c8302f", "#ffc52e", "#1f8fa8", "#8a3f7a")[k % 4], .32)
            p.lathe([(0, .24), (.42, .24), (.45, .28), (0, .29)], "gloss", GOUD, 18, (cx, cy, .04)), p.lathe([(.05, 0), (.14, .08), (.12, .20), (.05, .26), (.05, .31), (0, .33)], "gloss", "#c0c8cc", 12, (cx, cy, .32))
            lampion(p, cx, cy, 2.35, "#ffb04a", .24, .9)
            for k in range(5):
                u = k * 2 * PI / 5
                p.ball((cx + .8 * math.cos(u), cy + .8 * math.sin(u), 2.7 + .25 * (k % 2)), .06, "glow", rgb(("#ff8a5a", "#8fe0ff", "#ffe08a")[k % 3], .1), 8, 6)
            ringmuur(g, cx, cy, R, deur, half, 2.6)
            for f, lo, hi in ((.78, 2.6, 3.4), (.55, 3.4, 4.6)):
                g.doos(cx - R * f, cx + R * f, cy - R * f, cy + R * f, hi, lo)
            g.binnen += [(cx - .3, cx + .3, cy - .3, cy + .3, 0., .3, False)]
        else:
            for f, h_ in ((.92, .5), (.72, .8)):
                pass
            for fx, fy in ((.92, .42), (.70, .70), (.42, .92)):
                g.doos(cx - R * fx, cx + R * fx, cy - R * fy, cy + R * fy, H * .45)
            g.doos(cx - R * .55, cx + R * .55, cy - R * .55, cy + R * .55, H * .75, H * .45)
            q0 = m
            g.doos(q0[0] - .8, q0[0] + .8, q0[1] - (.16 if i == 3 else .5), q0[1] + (.5 if i == 3 else .16), 2.4)
    # a low wall that ties them together, a carpet over it
    for a, b in (((-2.95, -4.5), (-2.7, -4.7)), ((.95, -4.9), (1.2, -4.8))):
        x0, x1, y = min(a[0], b[0]) - .25, max(a[0], b[0]) + .25, (a[1] + b[1]) / 2
        p.box(x0, x1, y - .18, y + .18, -DIEP, 1.35, "stuc", "#dca06a", .08), g.doos(x0, x1, y - .18, y + .18, 1.35)
    # the well, jars, a cactus, a goat
    wx, wy = 4.6, -1.7
    p.lathe([(.72, 0), (.72, .62), (.80, .66), (.80, .76), (.60, .76), (.58, .2)], "blok", "#d8b88a", 20, (wx, wy, 0)), p.lathe([(.59, .35), (0, .35)], "glow", rgb("#2fa8c8", .6), 20, (wx, wy, 0))
    for e in (-.68, .68):
        p.box(wx + e - .06, wx + e + .06, wy - .06, wy + .06, .6, 2.05, "wood", "#8a5a34", .01)
    p.cyl((wx - .85, wy, 1.85), (wx + .95, wy, 1.85), .07, "wood", "#8a5a34", 9), p.cyl((wx, wy, 1.82), (wx, wy, 1.05), .014, "fabric", "#e9dcc0", 5), p.lathe([(.13, 0), (.17, .26), (.15, .26), (0, .04)], "wood", "#c8935a", 12, (wx, wy, .80))
    p.pipe([(wx + .95, wy, 1.85), (wx + 1.05, wy, 1.85), (wx + 1.05, wy, 1.55), (wx + 1.2, wy, 1.55)], .03, "steel", "#5a636a", 6)
    g.doos(wx - .8, wx + .8, wy - .8, wy + .8, .76)
    for x, y, h, c in ((-2.9, -2.6, .85, "#c8643a"), (-2.35, -2.3, .55, "#a8482c"), (1.3, -2.7, .7, "#c8643a")):
        kruik(p, x, y, 0, h, c)
    geit(p, -5.6, -1.7, 0, .8, 1., "#c8a27a"), geit(p, 5.9, -4.4, 0, -2.4, .62)
    from verre2 import cactus_
    cactus_(p, 6.1, -2.6, 0, 1.9, rng), cactus_(p, -6.1, -3.4, 0, 1.2, rng, False)
    cx, cy = zet_[1][:2]
    g.zalen.append((cx, cy + 1.95, .03, 0., 3.4, 3.6, 2.5, 1.5, 1))
    g.lamp(cx, cy, 2.0, 230., "#ffb060"), g.lamp(cx, cy + 2.8, 2.2, 140., "#ffc070"), g.lamp(3.4, -2.2, 2.0, 100., "#ffc070")
    g.grond = []
    stoep(g, -6.5, 6.5, -11.0, -1.5, "leem", "#b98052", .02)
    g.deuren = [(cx, -1.5, 4.0, 0.), (.7, -11.0, 2.0, PI), (6.5, -5.9, 2.0, -PI / 2)]
    return g.klaar()


# ------------------------------------------------------------------ 7: the tent of the desert
def tent2():
    """A long striped cloth over seven poles, lamps of coloured glass, cushions for everybody, tea, and a camel that lies down to listen."""
    w, d = 13.0, 9.4
    g = Gebouw("Tent2", w, d, 937)
    g.voet = None
    p, rng = g.p, g.rng
    X, y0, y1 = 5.4, -8.6, -2.4
    kl = ("#a8302a", "#f4e2b8", "#2b2632", "#f4e2b8")
    palen = [(-3.6, -5.6, 3.0), (0., -5.4, 3.9), (3.6, -5.6, 3.0), (-1.9, -3.0, 2.55), (1.9, -3.0, 2.55)]
    def doek(x, y):
        """The height of the cloth: it hangs between its poles and comes down to the edges."""
        zz = 0.
        for px, py, h in palen:
            zz = max(zz, h - .62 * math.hypot(x - px, (y - py) * 1.05) ** .82)
        rand_ = 1.32 + (.62 if y > y1 - .5 else 0.) + .15 * math.cos(x * 1.4)
        return max(zz, rand_ if y > y0 + .6 else rand_ * .75)
    xs, ys = np.linspace(-X, X, 49), np.linspace(y0, y1 + .5, 27)
    P = np.array([[(x, y, doek(x, y)) for y in ys] for x in xs])
    for _ in range(2):                                     # soften the tops a little
        P[1:-1, 1:-1, 2] = .5 * P[1:-1, 1:-1, 2] + .125 * (P[2:, 1:-1, 2] + P[:-2, 1:-1, 2] + P[1:-1, 2:, 2] + P[1:-1, :-2, 2])
    C = np.array([[rgb(kl[(i // 2) % 4]) for j in range(26)] for i in range(48)])
    p.sheet(P, "fabric", C, None, flip=False), p.sheet(P - [0, 0, .025], "glowpaint", np.array([[rgb(tone(kl[(i // 2) % 4], 1.2), .15) for j in range(26)] for i in range(48)]), None, flip=True)
    for px, py, h in palen:
        zz = float(np.interp(px, xs, [np.interp(py, ys, P[i, :, 2]) for i in range(49)]))
        p.cyl((px, py, 0), (px, py, zz + .28), .065, "wood", "#c8935a", 9), p.ball((px, py, zz + .33), .10, "gloss", GOUD, 10, 7), g.doos(px - .07, px + .07, py - .07, py + .07, 2.4)
    # walls: back and sides hang down to the sand
    for lijn_ in (P[:, 0], P[0], P[-1]):
        q = lijn_.copy()
        n = len(q)
        voet = q.copy()
        voet[:, 2] = 0.
        voet[:, :2] += .10 * np.sin(np.arange(n) * 1.3)[:, None] * [1, 1]
        c = np.array([[rgb(kl[(i // 2) % 4]) for i in range(n - 1)]])
        p.sheet(np.array([q, voet]), "fabric", c, None, two=True)
    g.doos(-X, X, y0 - .06, y0 + .06, 1.5), g.doos(-X - .05, -X + .06, y0, y1 - .2, 1.5), g.doos(X - .06, X + .05, y0, y1 - .2, 1.5)
    for x in np.linspace(-X, X, 7):                        # ropes and pegs in front, a fringe with tassels
        zz = float(np.interp(x, xs, P[:, -1, 2]))
        if abs(x) > 2.4:
            p.cyl((x, y1 + .5, zz), (x * 1.06, y1 + 2.0, .05), .014, "fabric", "#e9dcc0", 4), p.cyl((x * 1.06, y1 + 1.95, -.1), (x * 1.06, y1 + 2.05, .22), .03, "wood", "#8a5a34", 6)
    for i in range(0, 49, 1):
        x, y, zz = P[i, -1]
        ell(p, (x, y + .01, zz - .11), (.035, .03, .11), ("#ffc52e", "#c8302f", "#1f8fa8")[i % 3], "fabric", 6, 5)
    # carpets, cushions in a half circle, a tray with tea, a fire
    p.box(-4.9, 4.9, y0 + .4, y1 + .3, .0, .02, "fabric", "#c8a070", 0)
    for x0, x1, a, b, cc in ((-4.4, -1.6, -7.8, -3.4, ("#a8302a", "#ffc52e", "#22506f")), (-1.4, 1.4, -8.0, -2.6, ("#22506f", "#fff0d0", "#a8302a")), (1.6, 4.4, -7.8, -3.4, ("#7a3f2a", "#ffc52e", "#2f7f5a"))):
        p.box(x0, x1, a, b, .02, .03, "fabric", cc[0], 0), p.box(x0 + .18, x1 - .18, a + .18, b - .18, .03, .034, "fabric", cc[1], 0), p.box(x0 + .28, x1 - .28, a + .28, b - .28, .034, .038, "fabric", cc[2], 0)
        for k in range(3):
            y = a + (b - a) * (k + .5) / 3
            o = np.array([(-.75, 0), (0, -.55), (.75, 0), (0, .55)]) + [(x0 + x1) / 2, y]
            p.plate(o, (), .042, 0., "fabric", cc[1]), p.plate((o - o.mean(0)) * .6 + o.mean(0), (), .046, 0., "fabric", cc[0])
    for k in range(11):
        t = PI + .15 + k * (PI - .3) / 10
        x, y = 4.0 * math.cos(t), -5.0 + 2.7 * math.sin(t)
        zitkussen(p, x, y, .04, ("#c8302f", "#ffc52e", "#1f8fa8", "#8a3f7a", "#ff8a3d")[k % 5], .38)
        if k % 2:
            q = Part()
            q.box(-.32, .32, -.09, .09, 0, .48, "fabric", ("#ffc52e", "#1f8fa8", "#c8302f")[k % 3], .07)
            p.put(q, [(4.45 * math.cos(t), -5.0 + 3.1 * math.sin(t), .05)], t + PI / 2)
    p.lathe([(0, .30), (.62, .30), (.66, .36), (.60, .33)], "gloss", GOUD, 24, (0, -5.0, .04) if False else (0, -4.35, .04)), p.lathe([(.06, 0), (.17, .10), (.15, .24), (.06, .32), (.06, .38), (0, .41)], "gloss", "#c8d0d4", 14, (0, -4.35, .37))
    for k in range(5):
        a = k * 1.25 + .3
        p.lathe([(.035, 0), (.045, .09), (.038, .09), (0, .015)], "gloss", ("#e8362f", "#2f9f5a", "#ffc52e")[k % 3], 9, (.42 * math.cos(a), -4.35 + .42 * math.sin(a), .36))
    g.binnen += [(-.45, .45, -4.8, -3.9, 0., .4, False)]
    for k, (x, y, zz, c) in enumerate(((-2.7, -4.7, 2.05, "#ff6a3a"), (-1.3, -6.4, 2.45, "#8fe06a"), (0, -4.35, 2.7, "#ffcf7a"), (1.3, -6.4, 2.45, "#8fb8ff"), (2.7, -4.7, 2.05, "#ff8ad0"), (-4.0, -6.6, 1.6, "#ffcf7a"), (4.0, -6.6, 1.6, "#8fe0ff"))):
        p.lathe([(.03, .30), (.10, .24), (.03, .20)], "gloss", GOUD, 10, (x, y, zz)), p.lathe([(.05, -.16), (.17, -.05), (.17, .06), (.05, .20)], "glow", rgb(c, .1), 8, (x, y, zz)), p.lathe([(0, -.28), (.05, -.17)], "gloss", GOUD, 8, (x, y, zz)), p.cyl((x, y, zz + .28), (x, y, zz + .9), .008, "gloss", GOUD, 4)
    # outside: a fire in a ring of stones, a drum, jars, the camel lying down
    vuurpot(p, 2.6, -.95, 0, .9), g.doos(2.25, 2.95, -1.3, -.6, .4)
    kameel(p, -4.7, -.95, 0, -1.25, 1.05), g.doos(-5.7, -3.7, -1.5, -.45, 1.7)
    p.lathe([(.22, 0), (.16, .22), (.24, .46), (0, .47)], "gloss", "#1f8fa8", 14, (1.5, -1.6, 0)), p.lathe([(.23, .472), (0, .472)], "fabric", "#fff0d0", 14, (1.5, -1.6, 0))
    for x, y, h, c in ((5.8, -2.2, .85, "#c8643a"), (6.1, -2.9, .55, "#a8482c"), (-5.95, -3.0, .7, "#c8643a")):
        kruik(p, x, y, 0, h, c)
    palm_(p, 6.0, -7.6, 0, 3.6, rng) if False else None
    g.lamp(0, -4.9, 2.3, 280., "#ffb060"), g.lamp(-3.2, -5.2, 1.7, 130., "#ff9a6a"), g.lamp(3.2, -5.2, 1.7, 130., "#ff9ad8"), g.lamp(2.6, -.7, 1.1, 150., "#ff9a4a")
    g.zalen.append((0., y1 + .1, .04, 0., 2 * X - .6, y1 - y0 - .2, 2.4, 4.4, 1))
    g.grond = []
    stoep(g, -5.9, 5.9, -8.9, -.3, "hout", "#c9a06c", .03)
    g.deuren = [(0., -.3, 4.0, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 8: a house on a pillar of rock
def zuil1():
    """A pillar of rock with a white house on top. Steps cut into the stone wind up round it; a lift hangs beside it; the slide goes all the way down."""
    w, d = 21.0, 19.0
    g = Gebouw("Zuil1", w, d, 938)
    g.voet = None
    p, rng = g.p, g.rng
    M = np.array([-1.6, -9.4])
    zt = 13.2
    steen = ("#b8a48c", "#a8927a", "#c8b49a", "#9a846c", "#b89a80")
    # the rock: layers, some hard and some worn away
    Zs = np.concatenate([[-3.8], np.linspace(0, zt - .45, 26), [zt - .02]])
    hard = lambda zz: .16 * math.sin(zz * 2.3) + .12 * math.sin(zz * 4.7 + 1.) + .05 * math.sin(zz * 9.1)
    def straal(t, zz):
        r = 4.35 - .055 * zz * 2.2 + (1.3 * max(0, 1 - zz / 1.8) ** 2) + (.55 * max(0, (zz - zt + 1.8) / 1.8))
        return r + hard(zz) + .22 * math.sin(3 * t + zz * .15) + .13 * math.sin(7 * t - zz * .3) + .06 * math.sin(13 * t + zz)
    T = np.linspace(0, 2 * PI, 61)
    P = np.array([[(M[0] + straal(t, zz) * math.cos(t), M[1] + straal(t, zz) * math.sin(t), zz) for t in T] for zz in Zs])
    C = np.array([[rgb(tone(steen[(i * 2 + i // 3) % 5], 1. + .05 * math.sin(j * 1.3 + i))) for j in range(60)] for i in range(len(Zs) - 1)])
    U = np.stack(np.broadcast_arrays(T[None] * 3.6, Zs[:, None]), 2)
    p.sheet(P, "stone", C, U, flip=True)
    Rt = 4.35
    p.plate(np.array([(M[0] + (straal(t, zt - .02) - .02) * math.cos(t), M[1] + (straal(t, zt - .02) - .02) * math.sin(t)) for t in T[:-1]]), (), zt, .1, "fabric", GRAS[1])
    for k in range(7):                                     # blocks that lie round its foot
        t = 2.9 + k * .62
        r = 6.0 + .5 * (k % 2)
        if not 5.9 < t < 6.9:
            ell(p, (M[0] + r * math.cos(t), M[1] + r * math.sin(t), .1), (rng.uniform(.4, .8), rng.uniform(.35, .7), rng.uniform(.3, .6)), steen[k % 5], "stone", 9, 6, R=rotz(t))
    for f, h in ((1.0, .40), (.90, .60), (.76, .76), (.60, .90), (.40, 1.0)):
        g.doos(M[0] - 3.75 * f, M[0] + 3.75 * f, M[1] - 3.75 * h, M[1] + 3.75 * h, zt, 0, True)
    for f, h in ((1.0, .40), (.74, .74), (.40, 1.0)):
        g.doos(M[0] - Rt * f, M[0] + Rt * f, M[1] - Rt * h, M[1] + Rt * h, zt, zt - .4, True)
    # the steps: one turn and a bit, from the front left up to the front right
    q0 = lambda t, r: M + r * np.array([math.cos(t), math.sin(t)])
    n = 38
    t0, dt = PI / 2 + .30, .165
    R0 = 4.75
    E = []
    for k in range(n):
        zz = zt * (k + 1) / n
        a, b = t0 + dt * k, t0 + dt * (k + 1.1)
        r0, r1 = 3.7, 5.45
        o = np.array([q0(a, r0), q0(a, r1), q0(b, r1), q0(b, r0)])
        p.plate(o, (), zz, .14, "stone", tone("#d8c8ae", 1. - .04 * (k % 2))), p.plate(np.array([q0(a, r0), q0(a, r1 - .3), q0(b, r1 - .3), q0(b, r0)]), (), zz - .13, .35, "stone", steen[k % 5])
        c = q0((a + b) / 2, R0)
        g.doos(c[0] - .62, c[0] + .62, c[1] - .62, c[1] + .62, zz, zz - .3 if zz > 2.6 else 0, True)
        if zz < 3.2:                                       # no gap between the lowest steps and the rock, where he would be stuck
            c = q0((a + b) / 2, 3.75)
            g.doos(c[0] - .42, c[0] + .42, c[1] - .42, c[1] + .42, zz, 0, True)
        E.append((*q0((a + b) / 2, r1 - .10), zz))
    for k in range(2, n, 3):
        x, y, zz = E[k]
        p.cyl((x, y, zz - .05), (x, y, zz + .98), .045, "bark", "#8a6442", 7)
    for h_ in (.92, .5):
        p.pipe([(x, y, zz + h_) for x, y, zz in E[1:]], .025, "fabric", "#d9c59a", 5)
    te = t0 + dt * n                                       # where he arrives
    # the house: white, a blue dome, a bell wall, a terrace with a vine
    hx0, hx1, hy0, hy1, H = M[0] - 2.35, M[0] + 1.25, M[1] - 2.9, M[1] + .2, 2.55
    q = Part()
    W = hx1 - hx0
    slab(q, W, H, "stuc", "#ffffff", [gat(-1.35, -.45, .9, 1.9), gat(.35, 1.35, .04, 1.75, .35)], dik=.3)
    raam(q, -1.35, -.45, .9, 1.9, -.3, "#2f64b8", "kruis", 0, "#ffffff", None, rng, kans=1.), bloembak(q, -1.35, -.45, .1, .3, .66, .2, rng, "#2f64b8", COLS[0], 1.2)
    voordeur(q, .85, 1.0, .04, 1.75, "#2f64b8", -.24, hoog=.35, licht=False, dubbel=False, trim="#ffffff")
    p.put(bak(q), [((hx0 + hx1) / 2, hy1, zt)])
    for (a, b), yaw, L in ((((hx1, hy1), (hx1, hy0)), -PI / 2, hy1 - hy0), (((hx1, hy0), (hx0, hy0)), PI, W), (((hx0, hy0), (hx0, hy1)), PI / 2, hy1 - hy0)):
        q = Part()
        slab(q, L, H, "stuc", "#ffffff", [gat(-.4, .4, .9, 1.9)], dik=.3), raam(q, -.4, .4, .9, 1.9, -.3, "#2f64b8", "kruis", 0, "#ffffff", None, rng, kans=1.)
        p.put(bak(q), [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, zt)], yaw)
    p.plate(rechthoek(hx0 - .08, hx1 + .08, hy1 + .08, hy0 - .08), (), zt + H + .12, .14, "stuc", "#ffffff")
    strook(p, rechthoek(hx0, hx1, hy1, hy0), [(0, 0), (.06, 0), (.06, .34), (-.20, .34), (-.20, .0)], "stuc", "#ffffff", True, z=zt + H + .1) if False else None
    dx, dy = (hx0 + hx1) / 2 - .3, (hy0 + hy1) / 2
    p.lathe([(1.12, 0), (1.12, .42), (1.18, .46)], "stuc", "#ffffff", 26, (dx, dy, zt + H + .1)), p.lathe([(1.15 * math.cos(a), 1.15 * math.sin(a)) for a in np.linspace(0, PI / 2, 9)], "gloss", "#2f74c8", 28, (dx, dy, zt + H + .55), 80), p.lathe([(.07, 0), (.05, .2), (.10, .28), (0, .40)], "gloss", GOUD, 10, (dx, dy, zt + H + 1.68))
    g.doos(hx0, hx1, hy0, hy1, zt + H + .1, zt), g.doos(dx - .9, dx + .9, dy - .9, dy + .9, zt + H + 1.4, zt + H + .1)
    bx, by = hx1 - .45, hy1 - .2                           # the bell wall
    q = Part()
    upright(q, np.array([(-.62, 0), (.62, 0), (.62, 1.05), (.3, 1.45), (0, 1.6), (-.3, 1.45), (-.62, 1.05)]), [gat(-.30, .30, .35, .85, .28)], 0, .3, "stuc", "#ffffff")
    q.lathe([(.20, 0), (.17, .08), (.11, .24), (0, .30)], "gloss", GOUD, 14, (0, -.15, .52)), q.cyl((-.3, -.15, .86), (.3, -.15, .86), .02, "steel", "#5a636a", 5)
    p.put(q, [(bx - .2, by, zt + H + .1)])
    # the terrace: flags of stone, a table, a goat, a fig tree, a rail all round
    for k in range(22):
        t, r = k * 2.4, .6 + 3.2 * math.sqrt((k + .5) / 22)
        x, y = M[0] + r * math.cos(t), M[1] + r * math.sin(t)
        if y > hy1 + .3 or x > hx1 + .3:
            ell(p, (x, y, zt + .005), (rng.uniform(.28, .42), rng.uniform(.22, .34), .03), tone("#e0d4c0", rng.uniform(.92, 1.06)), "stone", 10, 4, R=rotz(t))
    boompje(p, M[0] + 2.7, M[1] - 1.9, zt, 1.0, 1.9, rng, LOOF[1], .10), g.doos(M[0] + 2.55, M[0] + 2.85, M[1] - 2.05, M[1] - 1.75, zt + 1.8, zt)
    geit(p, M[0] + 2.3, M[1] - .2, zt, 2.2, .85), telescoop(p, M[0] - 2.4, M[1] + 2.2, zt, .6, 1.), kat(p, hx0 + .5, hy1 - .3, zt + H + .12, "#ffffff", 1.1)
    vlaggetje(p, M[0] - 3.1, M[1] + 1.3, zt, 3.0, ("#2f74c8", "#ffffff", "#2f74c8"), 1.1)
    # the lift on the right, with a bridge; the slide starts beside the house at the back left
    lx, ly = M[0] + 9.6, M[1] + 1.2
    ym = M[1] - 1.3
    liftbaan(g, lx, ly, zt, ym, 6.6, "#ffffff")
    planken(p, M[0] + 3.7, lx - 1.48, ym, ly - 1.45, zt, rng, "y"), p.box(M[0] + 3.7, lx - 1.5, ym, ly - 1.45, zt - .2, zt - .07, "wood", "#ffffff", .02), g.doos(M[0] + 3.6, lx - 1.45, ym, ly - 1.32, zt, zt - .3, True)
    leun(g, [(M[0] + 4.0, ym + .04), (lx + 1.42, ym + .04), (lx + 1.42, ly - 1.35)], zt, rng), leun(g, [(M[0] + 4.0, ly - 1.45), (lx - 1.5, ly - 1.45)], zt, rng)
    ts = PI + .55
    vrij = [(te % (2 * PI), .34), (.0, .36), (ts, .24)]
    run = []
    for t in list(np.linspace(0, 2 * PI, 49)) + [None]:
        if t is None or any(abs((t - o + PI) % (2 * PI) - PI) < h for o, h in vrij):
            if len(run) > 1:
                touwleuning(p, [q0(x, Rt - .12) for x in run], zt, rng, .95, 1.5)
                for x in run:
                    c = q0(x, Rt - .10)
                    g.doos(c[0] - .22, c[0] + .22, c[1] - .22, c[1] + .22, zt + .95, zt)
            run = []
        else:
            run.append(t)
    N = 60
    P = [(*q0(ts, 3.75), zt + .36), (*q0(ts + .02, 4.7), zt + .20), (*q0(ts + .12, 6.0), zt - .25)]
    turns = 2 * PI * 1.27
    for k in range(1, N + 1):
        u = k / N
        P.append((*q0(ts + .12 + turns * u, 7.0 + .25 * u), zt - .45 - (zt - .45 - .36) * u ** .97))
    l = buig(P, 170)
    goot(p, l, .58, "#ff7a2e", "#ffffff", grond=lambda x, y: 0.), glij(g, l, 50)
    # two doves on the dome, a basket on a rope, birds' nests in the rock
    from berg2 import duif
    duif(p, dx + .5, dy + .6, zt + H + 1.40, .8, 1.), duif(p, hx1 - .1, hy1 - 1.2, zt + H + .12, -1., 1.)
    for k in range(5):
        t, zz = 1.0 + k * 1.3, 3.5 + 1.9 * k
        r = straal(t % (2 * PI), zz)
        x, y = q0(t, r + .05)
        p.lathe([(.24, .0), (.30, .12), (.24, .14), (0, .05)], "bark", "#8a6442", 10, (x, y, zz)), ell(p, (x, y, zz + .16), (.09, .13, .08), "#ffffff", "gloss", 9, 6), p.ball((x + .1 * math.cos(t), y + .1 * math.sin(t), zz + .26), .055, "gloss", "#ffffff", 8, 5)
    c = q0(t0 - .1, 5.0)
    for s in (-.75, .75):
        t = np.array([-math.sin(t0), math.cos(t0)])
    lampion(p, M[0] - 2.9, M[1] + 6.3, 1.75, "#ffcf7a", .2, .0), paal(p, M[0] - 2.9, M[1] + 6.3, 0, 1.55, .08), g.lamp(M[0] - 2.9, M[1] + 6.3, 1.8, 120., "#ffc070")
    g.lamp(hx1 - .6, hy1 + .8, zt + 2.2, 200., "#ffc88a"), g.lamp(M[0] - 2.4, M[1] + 2.4, zt + 1.9, 120., "#ffc88a")
    g.top = (float(M[0]) + .5, float(M[1]) + 2.4, zt, 0.)
    g.grond = []
    c = q0(t0, 5.0)
    stoep(g, -4.4, -1.3, -5.7, -2.6, col="#a99f8f"), stoep(g, 6.4, 9.7, -9.9, -5.8, col="#a99f8f")
    g.deuren = [(float(c[0]) + .2, -2.6, 2.4, 0.), (8., -5.8, 2.6, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 9: gingerbread
def lolly(p, x, y, z, h, r, c, c2):
    p.cyl((x, y, z - .3), (x, y, z + h), .045, "gloss", "#ffffff", 8)
    p.cyl((x, y - .06, z + h + r * .8), (x, y + .06, z + h + r * .8), r, "gloss", c, 26)
    for s in (-1, 1):
        p.pipe([(x + r * .92 * u * math.cos(9.5 * u), y + s * .066, z + h + r * .8 + r * .92 * u * math.sin(9.5 * u)) for u in np.linspace(.02, 1, 30)], .035, "gloss", c2, 5)


def snoep1():
    """A house of gingerbread with icing on its roof, a chocolate door that stands open, posts of candy cane, lollies for trees. Inside it smells of cake."""
    w, d = 11.4, 10.0
    g = Gebouw("Snoep1", w, d, 939)
    g.voet = None
    p, rng = g.p, g.rng
    koek, ijs = "#a8622e", "#fffaf4"
    X, y0, y1, H, h = 3.5, -9.0, -2.6, 2.7, 3.2
    z = .12
    plaat(p, rechthoek(-X - .35, X + .35, y1 + .9, y0 - .35), -DIEP, z, "gloss", "#6a3a1e")
    g.doos(-X - .35, X + .35, y0 - .35, y1 + .9, z, 0, True)
    snoepjes = ("#e8362f", "#ffc52e", "#4fb86a", "#ff6fb0", "#3fa8e8", "#ff8a2e", "#8a5bd0")
    def spikkels(q, lijn_, y, stap=.42, r=.085):
        L = [np.asarray(v, float) for v in lijn_]
        k = 0
        for a, b in zip(L[:-1], L[1:]):
            n = max(1, int(np.linalg.norm(b - a) / stap))
            for i in range(n):
                c = a + (b - a) * (i + .5) / n
                ell(q, (c[0], y, c[1]), (r, r * .8, r), snoepjes[k % 7], "gloss", 10, 7)
                k += 1
    def ijsrand(q, x0, x1, zz, y, r=.09):
        """A border of icing with drops."""
        q.cyl((x0, y, zz), (x1, y, zz), r, "gloss", ijs, 9)
        n = max(2, int((x1 - x0) / .30))
        for k in range(n):
            x = x0 + (x1 - x0) * (k + .5) / n
            ell(q, (x, y, zz - .06 - .07 * ((k * 5) % 3)), (.095, .075, .13 + .05 * ((k * 5) % 3)), ijs, "gloss", 9, 7)
    # the front with its gable
    q = Part()
    o = np.array([(-X, 0), (X, 0), (X, H), (0, H + h), (-X, H)])
    hart = np.array([(.42 * 16 * math.sin(t) ** 3 / 17, 3.95 + .42 * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 15) for t in np.linspace(0, 2 * PI, 25)[:-1]])[::-1]
    upright(q, o, [gat(-.85, .85, .0, 1.95, .55), gat(-2.75, -1.55, .9, 2.0), gat(1.55, 2.75, .9, 2.0)], 0, .28, "gloss", koek)
    for a in (-2.75, 1.55):
        raam(q, a, a + 1.2, .9, 2.0, -.28, ijs, "kruis", 0, ijs, None, rng, kans=1.), ijsrand(q, a - .15, a + 1.35, 2.12, .05), ijsrand(q, a - .15, a + 1.35, .86, .05)
        for e in (a - .32, a + 1.52):                      # shutters like wafers
            q.box(e - .20, e + .20, .02, .08, .88, 2.02, "gloss", "#e8b46a", .015)
            for k in range(5):
                q.box(e - .20, e + .20, .08, .095, 1.0 + k * .22, 1.03 + k * .22, "gloss", "#c88a42", 0)
    q.pipe([(x, .06, zz) for x, zz in [(-.95, 0)] + [(.95 * math.cos(t), 1.95 + .62 * math.sin(t)) for t in np.linspace(PI, 0, 11)] + [(.95, 0)]], .10, "gloss", ijs, 8)
    for k in range(15):
        t = PI * k / 14
        ell(q, (1.18 * math.cos(t), .06, 1.98 + .86 * math.sin(t)), (.10, .08, .10), snoepjes[k % 7], "gloss", 10, 7)
    upright(q, hart, (), .07, .08, "gloss", "#e8362f") if np.sum(hart[:, 0] * np.roll(hart[:, 1], -1) - np.roll(hart[:, 0], -1) * hart[:, 1]) > 0 else upright(q, hart[::-1], (), .07, .08, "gloss", "#e8362f")
    spikkels(q, [(-X + .25, .35), (-X + .25, H - .1), (0, H + h - .55), (X - .25, H - .1), (X - .25, .35)], .05)
    q.cyl((0, -.05, 5.0 + .02), (0, .08, 5.02), .20, "gloss", ijs, 18) if False else None
    p.put(bak(q), [(0, y1, z)])
    q = Part()
    upright(q, o, [gat(-.6, .6, .9, 2.0)], 0, .28, "gloss", koek), raam(q, -.6, .6, .9, 2.0, -.28, ijs, "kruis", 0, ijs, None, rng, kans=1.), ijsrand(q, -.75, .75, 2.12, .05), spikkels(q, [(-X + .25, .35), (-X + .25, H - .1), (0, H + h - .55), (X - .25, H - .1), (X - .25, .35)], .05)
    p.put(bak(q), [(0, y0, z)], PI)
    for s in (-1, 1):
        q = Part()
        L = y1 - y0
        gt = [gat(-2.0, -.8, .9, 2.0), gat(.8, 2.0, .9, 2.0)]
        slab(q, L, H, "gloss", koek, gt, dik=.28)
        for a in (-2.0, .8):
            raam(q, a, a + 1.2, .9, 2.0, -.28, ijs, "kruis", 0, ijs, None, rng, kans=1.), ijsrand(q, a - .15, a + 1.35, 2.12, .05), ijsrand(q, a - .15, a + 1.35, .86, .05)
        spikkels(q, [(-L / 2 + .2, .22), (L / 2 - .2, .22)], .05), ijsrand(q, -L / 2, L / 2, H - .10, .06, .10)
        p.put(bak(q), [(s * X, (y0 + y1) / 2, z)], -PI / 2 * s)
    # the roof: icing in soft waves, tiles of biscuit, gumdrops, chocolate on the ridge
    n = 9
    for s in (-1, 1):
        a, b = np.array([s * (X + .50), z + H - .42]), np.array([0, z + H + h + .10])
        U = np.linspace(0, 1, 15)
        Y = np.linspace(y1 + .50, y0 - .50, 25)
        P = np.array([[(a[0] + (b[0] - a[0]) * u, y, a[1] + (b[1] - a[1]) * u + .07 * abs(math.sin(u * 7 * PI)) + .02 * math.sin(y * 3)) for y in Y] for u in U])
        C = np.array([[rgb(("#ff9ac8", "#fffaf4", "#ffc0dc")[(i // 2) % 3]) for j in range(24)] for i in range(14)])
        p.sheet(P, "gloss", C, None, flip=s < 0), p.sheet(P[::2] - [0, 0, .16], "gloss", "#fff0f6", None, flip=s > 0)
        for i in range(7):
            u = (i * 2 + 1) / 15
            for j in range(8):
                y = y1 + .2 - (y1 - y0 + .4) * (j + .5 * (i % 2) + .25) / 8.3
                ell(p, (a[0] + (b[0] - a[0]) * u, y, a[1] + (b[1] - a[1]) * u + .13), (.17, .17, .15), snoepjes[(i * 3 + j) % 7], "gloss", 11, 8)
        q = Part()                                         # icicles of icing along the eaves
        ijsrand(q, y0 - .5, y1 + .5, 0, 0, .13)
        p.put(q, [(a[0], 0, a[1] - .02)], PI / 2)
        for y in (y1 + .5, y0 - .5):
            c = [(a[0] + (b[0] - a[0]) * u, y, a[1] + (b[1] - a[1]) * u + .02) for u in np.linspace(0, 1, 9)]
            p.pipe(c, .15, "gloss", ijs, 9)
            for k in range(11):
                u = (k + .5) / 11
                ell(p, (a[0] + (b[0] - a[0]) * u, y, a[1] + (b[1] - a[1]) * u - .14 - .06 * (k % 3)), (.10, .08, .16 + .06 * (k % 3)), ijs, "gloss", 9, 7)
    for k in range(9):
        y = y1 + .4 - k * (y1 - y0 + .8) / 8.5
        p.box(-.26, .26, y - .34, y + .34, z + H + h + .02, z + H + h + .24, "gloss", ("#5a2f18", "#6f3c20")[k % 2], .05)
    # a chimney of sugar cubes with smoke of candy floss
    for k in range(10):
        for e in ((-.22, -.22), (.22, -.22), (-.22, .22), (.22, .22)):
            p.box(1.75 + e[0] - .20, 1.75 + e[0] + .20, -6.6 + e[1] - .20, -6.6 + e[1] + .20, z + H + .6 + k * .30, z + H + .88 + k * .30, "stuc", ("#ffffff", "#ffe6f0")[(k + (e[0] > 0)) % 2], .04)
    for k, (dx, dz, r) in enumerate(((0, .25, .36), (.22, .70, .46), (-.05, 1.2, .55), (.35, 1.7, .62))):
        ell(p, (1.75 + dx, -6.6, z + H + 3.6 + dz), (r, r * .9, r * .8), ("#ffc0dc", "#ffd6ea")[k % 2], "fabric", 14, 9)
    # candy canes hold up the little roof over the door
    for s in (-1, 1):
        P = [(s * 1.75, y1 + .62, z)] + [(s * 1.75, y1 + .62, z + 2.5)] + [(s * (1.75 - .42 + .42 * math.cos(t)), y1 + .62, z + 2.5 + .42 * math.sin(t)) for t in np.linspace(.2, PI, 9)]
        l = buig(P, 40)
        p.pipe([tuple(v) for v in l], .13, "gloss", "#ffffff", 10)
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l, axis=0), axis=1))])
        for k in range(int(L[-1] / .30)):                  # red bands
            a, b = .30 * k + .05, .30 * k + .20
            c = [tuple(np.interp(v, L, l[:, j]) for j in range(3)) for v in (a, (a + b) / 2, b)]
            p.pipe(c, .136, "gloss", "#e8362f", 10)
        g.doos(s * 1.75 - .15, s * 1.75 + .15, y1 + .47, y1 + .77, z + 2.6, z)
    # the door of chocolate, open against the wall
    q = Part()
    q.box(0, .95, -.07, .07, .05, 2.3, "gloss", "#4a2412", .03)
    for i in range(2):
        for j in range(4):
            q.box(.10 + i * .40, .44 + i * .40, .07, .115, .18 + j * .52, .60 + j * .52, "gloss", "#6a361c", .035)
    q.ball((.84, .13, 1.1), .075, "gloss", GOUD, 10, 7)
    p.put(q, [(-.88, y1 + .08, z)], PI - .45)
    # inside: an oven with a glow, a table with cakes, a jar of sweets, checked floor
    f = z + .02
    for i in range(6):
        for j in range(6):
            x, y = -X + .35 + i * 1.05, y1 - .35 - j * .98
            p.box(x, min(X - .3, x + 1.05), max(y0 + .3, y - .98), y, z, f, "gloss", ("#fff0f6", "#ff9ac8")[(i + j) % 2], 0)
    for s in (-1, 1):
        p.quad((s * (X - .30), (y0 + y1) / 2, z + H / 2), (0, s, 0), UP, y1 - y0 - .5, H, "glowpaint", (0, 0, 1, 1), rgb("#ffe0b8", .22)) if False else None
    p.quad((0, y0 + .30, z + H / 2), RIGHT, UP, 2 * X - .6, H, "glowpaint", (0, 0, 1, 1), rgb("#ffd6b0", .22))
    p.quad((0, (y0 + y1) / 2, z + H - .02), RIGHT, (0, 1, 0), 2 * X - .6, y1 - y0 - .6, "glowpaint", (0, 0, 1, 1), rgb("#fff0e0", .3))
    p.box(1.3, 2.9, y0 + .32, y0 + 1.35, z, z + 1.1, "baksteen", BRICKS["rood"], 0), p.box(1.2, 3.0, y0 + .32, y0 + 1.42, z + 1.1, z + 1.2, "stone", "#fff0e0", .02), p.box(1.6, 2.6, y0 + .32, y0 + .95, z + 1.2, z + H - .02, "baksteen", BRICKS["rood"], 0)
    p.box(1.75, 2.45, y0 + 1.352, y0 + 1.36, z + .30, z + .82, "glow", rgb("#ff8a2e", .1), 0), p.pipe([(1.70, y0 + 1.38, z + .26), (1.70, y0 + 1.38, z + .86), (2.50, y0 + 1.38, z + .86), (2.50, y0 + 1.38, z + .26)], .04, "steel", "#4a4f58", 6)
    tx, ty = -1.2, -6.4
    p.lathe([(.12, 0), (.12, .70), (.85, .72), (.88, .78), (0, .78)], "gloss", "#fff0f6", 26, (tx, ty, z))
    def taart(x, y, zz, r, lagen, kers=True):
        for k in range(lagen):
            rr = r * (1 - .25 * k)
            p.lathe([(rr, 0), (rr, .16), (rr * .9, .19), (0, .19)], "gloss", ("#ff9ac8", "#fff3d6", "#8a4a2a")[k % 3], 22, (x, y, zz + k * .19))
            for j in range(int(rr * 26)):
                a = j * 2 * PI / int(rr * 26)
                p.ball((x + rr * .95 * math.cos(a), y + rr * .95 * math.sin(a), zz + k * .19 + .185), .035, "gloss", ijs, 7, 5)
        p.ball((x, y, zz + lagen * .19 + .05), .06, "gloss", "#e8362f", 9, 6)
    taart(tx - .05, ty + .1, z + .78, .42, 3), taart(tx + .52, ty - .30, z + .78, .17, 1)
    for k in range(4):
        a = k * PI / 2 + .6
        zitkussen(p, tx + 1.35 * math.cos(a), ty + 1.25 * math.sin(a), f, ("#ff6fb0", "#ffc52e", "#4fb86a", "#3fa8e8")[k], .32)
    g.binnen += [(tx - .7, tx + .7, ty - .7, ty + .7, 0., z + .78, False), (1.2, 3.0, y0 + .3, y0 + 1.4, 0., z + 1.2, False)]
    p.box(-3.1, -1.4, y0 + .32, y0 + .60, z + 1.30, z + 1.36, "gloss", "#fff0f6", .01)
    for k in range(4):                                     # jars full of colour
        x = -2.85 + k * .42
        p.lathe([(.15, 0), (.17, .04), (.17, .26), (.12, .32), (0, .32)], "gloss", snoepjes[k * 2 % 7], 12, (x, y0 + .46, z + 1.36)), p.lathe([(.13, .32), (.13, .37), (.04, .38), (.04, .42), (0, .43)], "gloss", ijs, 12, (x, y0 + .46, z + 1.36))
    lampion(p, 0, -5.4, z + 2.3, "#ffb0d8", .26, .4)
    # the garden: lollies, gumdrops along a path of biscuits, a fence of canes
    for x, y, hh, r, c, c2 in ((-4.7, -1.6, 1.5, .48, "#e8362f", "#ffffff"), (4.7, -1.7, 1.8, .55, "#3fa8e8", "#ffffff"), (-5.0, -5.2, 2.1, .60, "#ffc52e", "#ff8a2e"), (5.0, -6.0, 1.6, .50, "#4fb86a", "#ffffff"), (3.9, -.7, .9, .32, "#ff6fb0", "#ffffff")):
        lolly(p, x, y, 0, hh, r, c, c2), g.doos(x - .08, x + .08, y - .08, y + .08, hh)
    for k in range(4):
        p.cyl((.10 * (-1) ** k, -.25 - .52 * k, -.05), (.10 * (-1) ** k, -.25 - .52 * k, .035), .27, "gloss", "#d89a52", 20)
        for j in range(5):
            p.ball((.10 * (-1) ** k + .15 * math.cos(j * 1.26), -.25 - .52 * k + .15 * math.sin(j * 1.26), .036), .022, "gloss", "#5a2f18", 6, 4)
    for s in (-1, 1):
        for k in range(5):
            x = s * (.95 + k * .98)
            p.lathe([(.20, 0), (.19, .14), (.10, .26), (0, .29)], "gloss", snoepjes[(k + (s > 0) * 2) % 7], 14, (x, -.28, 0))
    # a gingerbread man who waves
    q = Part()
    ell(q, (0, 0, .55), (.24, .07, .30), "#b8703a", "gloss", 14, 9), ell(q, (0, 0, 1.0), (.23, .075, .22), "#b8703a", "gloss", 16, 10)
    for s, (dx, dz) in ((-1, (-.40, .55)), (1, (.40, .92))):
        q.pipe([(s * .15, 0, .72), (dx, 0, dz)], .085, "gloss", "#b8703a", 9), q.ball((dx, 0, dz), .10, "gloss", "#b8703a", 10, 7), q.pipe([(s * .11, 0, .38), (s * .19, 0, .05)], .10, "gloss", "#b8703a", 9), q.ball((s * .19, .0, .06), .115, "gloss", "#b8703a", 10, 7)
        q.ball((s * .085, .075, 1.05), .032, "gloss", "#ffffff", 8, 6), q.ball((s * .085, .10, 1.05), .017, "gloss", "#1c1614", 6, 4)
        q.pipe([(s * .15 + math.cos(PI * k / 6) * .055, .085, .12 + .03 * math.sin(k * 2)) for k in range(7)], .012, "gloss", ijs, 4) if False else None
    q.pipe([(.11 * math.cos(t), .075, .955 + .055 * math.sin(t)) for t in np.linspace(PI + .3, 2 * PI - .3, 7)], .016, "gloss", ijs, 5)
    for k in range(3):
        q.ball((0, .075, .40 + k * .16), .035, "gloss", ("#e8362f", "#4fb86a", "#3fa8e8")[k], 8, 6)
    p.put(q, [(2.55, y1 + .75, z)], -.25, 1.05)
    ringen = [(-X, -X + .28, y0, y1), (X - .28, X, y0, y1), (-X, X, y0, y0 + .28), (-X, -.88, y1 - .28, y1), (.88, X, y1 - .28, y1)]
    for a, b, c, e in ringen:
        g.doos(a, b, c, e, z + H, z)
    g.doos(-X, X, y0, y1, z + H + .9, z + H), g.doos(-X * .5, X * .5, y0, y1, z + H + h * .7, z + H + .9)
    g.zalen.append((0., y1 - .05, z, 0., 2 * X - .6, y1 - y0 - .6, 2.4, 1.7, 1))
    g.lamp(0, -5.4, z + 2.0, 280., "#ffc8a0"), g.lamp(0, y1 + 1.2, 2.3, 160., "#ffd0e0"), g.lamp(2.1, y0 + 1.8, z + .8, 90., "#ff9a4a")
    g.grond = []
    stoep(g, -1.7, 1.7, -1.75, .5, "steen", "#e8b878", .06)
    g.deuren = [(0., .5, 2.6, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 10: an A of snow
def sneeuw2():
    """A roof that comes down to the ground on both sides, its whole front of glass with a fire behind it, a balcony, icicles, sledges."""
    w, d = 9.6, 10.2
    g = Gebouw("Sneeuw2", w, d, 940)
    g.voet = None
    p, rng = g.p, g.rng
    B, H = 3.9, 6.6
    y1, y0 = -2.6, -9.6
    z = .14
    hout = "#a8602c"
    steiger_(g, -4.3, 4.3, y1 - .1, -.5, z, rng, 3.8)
    # the roof with half a metre of snow
    rand_ = lambda s, u, uit=0.: np.array([s * (B + .35) * (1 - u) + 0 * uit, H * u + z])
    for s in (-1, 1):
        N = unit(np.array([s * H, B + .35]))
        a, b = np.array([s * (B + .35), z - .1]), np.array([0, H + z])
        U, Y = np.linspace(.0, 1, 15), np.linspace(y1 + .85, y0 - .5, 15)
        dik = lambda u, y: (.40 + .09 * math.sin(u * 9 + y * .8)) * min(1, (1 - u) * 6 + .55) * min(1., u * 9 + .45)
        P = np.array([[(*(a + (b - a) * u + N * dik(u, y)), 0) for y in Y] for u in U])
        P = np.array([[(v[0], Y[j], v[1]) for j, v in enumerate(r)] for r in P])
        p.sheet(P, "stuc", SNEEUW, None, flip=s < 0)
        onder = np.array([[((a + (b - a) * u)[0], y, (a + (b - a) * u)[1]) for y in (Y[0], Y[-1])] for u in (0, 1)])
        p.sheet(onder, "wood", hout, np.array([[(0, 0), (0, 7)], [(7.5, 0), (7.5, 7)]]), flip=s > 0)          # the boards look down
        for j in (0, -1):
            p.sheet(np.array([P[:, j], [((a + (b - a) * u)[0], Y[j], (a + (b - a) * u)[1]) for u in U]]), "stuc", tone(SNEEUW, .95), None, two=True)
        p.sheet(np.array([P[0], [(a[0], y, a[1]) for y in Y]]), "stuc", SNEEUW, None, two=True)
        for y in (y1 + .85, y1 - .02):
            p.sweep([(a[0], y - .06, a[1]), (0, y - .06, b[1])], rect(-.09, .09, -.16, .04), "wood", "#7a4a24", up=(0, 1, 0))
        for k in range(9):                                 # icicles, short ones, high up
            u = .12 + .8 * k / 9
            v = a + (b - a) * u
            p.cyl((v[0], y1 + .86, v[1] - .02), (v[0], y1 + .86, v[1] - .28 - .16 * (k % 3)), .05, "glowpaint", rgb("#d8f0ff", .15), 7, .004)
    for y in (y1, y0):
        voor = y == y1
        q = Part()
        o = np.array([(-B, 0), (B, 0), (0, H - .28)])
        if voor:                                           # glass in a frame of wood, the door open in the middle
            br = lambda zz: B * (1 - zz / (H - .28))
            for zz in (0, 2.55):
                q.box(-br(zz), br(zz), -.12, .06, zz, zz + .16, "wood", hout, .015)
            for x in (-2.4, -.9, .9, 2.4):
                top = (H - .28) * (1 - abs(x) / B)
                q.box(x - .07, x + .07, -.12, .06, 0, top, "wood", hout, .015)
            for x0, x1, z0, z1 in ((-2.33, -.97, .16, 2.55), (.97, 2.33, .16, 2.55)):
                q.quad(((x0 + x1) / 2, -.10, (z0 + z1) / 2), RIGHT, UP, x1 - x0, z1 - z0, "kamer", (0, 0, 1, 1), rgb("#ffffff", .8)) if False else None
                q.box((x0 + x1) / 2 - .02, (x0 + x1) / 2 + .02, -.08, .02, z0, z1, "wood", hout, 0), q.box(x0, x1, -.08, .02, 1.3, 1.34, "wood", hout, 0)
        else:
            upright(q, o, [gat(-.7, .7, .9, 2.0), gat(-.5, .5, 3.3, 4.3)], 0, .22, "wood", hout), raam(q, -.7, .7, .9, 2.0, -.22, "#ffffff", "kruis", 0, "#ffffff", None, rng, kans=1.), raam(q, -.5, .5, 3.3, 4.3, -.22, "#ffffff", "kruis", 0, "#ffffff", None, rng, kans=1.)
        p.put(bak(q), [(0, y, z)], 0 if voor else PI)
    # inside: a floor, a loft with a bed at the back, a round fireplace in the middle
    p.quad((0, (y0 + y1) / 2, z + .012), RIGHT, (0, -1, 0), 2 * B - .6, y1 - y0 - .3, "wood", (0, 0, 7, 6.5), "#c8935a")
    for s in (-1, 1):                                      # panelling
        a, b = np.array([s * (B - .02), z]), np.array([0, H + z - .3])
        p.sheet(np.array([[(a[0], y, a[1]) for y in (y1 - .05, y0 + .24)], [(b[0], y, b[1]) for y in (y1 - .05, y0 + .24)]]), "glowpaint", rgb("#e8b06a", .16), None, two=True)
    p.quad((0, y0 + .24, z + 2.8), RIGHT, UP, 2 * B - .3, 5.6, "glowpaint", (0, 0, 1, 1), rgb("#d89a58", .12)) if False else None
    zl = z + 2.72
    bl = B * (1 - 2.72 / H) - .1
    p.box(-bl, bl, y0 + .24, y0 + 3.4, zl - .16, zl, "wood", "#8a5a34", .01), leuning(p, np.array([(-bl, y0 + 3.36), (bl, y0 + 3.36)]), zl, .7, "#ffffff", False, .2)
    p.box(-1.0, 1.0, y0 + .5, y0 + 2.4, zl, zl + .3, "wood", "#c8935a", .02), p.box(-.95, .95, y0 + .55, y0 + 2.35, zl + .3, zl + .48, "fabric", "#ffffff", .05), p.box(-.98, .98, y0 + 1.1, y0 + 2.38, zl + .36, zl + .52, "fabric", "#c8302f", .05)
    fx, fy = 1.6, -5.2
    p.lathe([(.62, 0), (.62, .32), (.70, .36), (.70, .44), (.48, .44)], "blok", "#a8a29a", 18, (fx, fy, z))
    for k in range(6):
        a = k * PI / 3
        p.cyl((fx + .32 * math.cos(a), fy + .32 * math.sin(a), z + .42), (fx + .04 * math.cos(a), fy + .04 * math.sin(a), z + .95 + .12 * (k % 2)), .13, "glow", rgb(("#ff8a2e", "#ffc53a")[k % 2], .05), 7, .005)
    p.lathe([(.78, 0), (.80, .06), (.24, .62), (.22, .66)], "steel", "#3a4048", 20, (fx, fy, z + 1.75)), p.cyl((fx, fy, z + 2.35), (fx, fy, z + H * (1 - fx / B) + 1.0), .20, "steel", "#3a4048", 14), p.lathe([(.30, 0), (.10, .20), (0, .21)], "steel", "#3a4048", 14, (fx, fy, z + H * (1 - fx / B) + 1.05))
    g.binnen += [(fx - .6, fx + .6, fy - .6, fy + .6, 0., z + .7, False)]
    vacht(p, -.4, -4.6, z + .02, 1.1, "#efe6d6"), vacht(p, .1, -6.4, z + .02, .9, "#8a6a52", 1.1)
    for x, y, c in ((-1.6, -4.1, "#c8302f"), (-1.9, -5.2, "#2f7fd0"), (.3, -3.7, "#ffc52e")):
        zitkussen(p, x, y, z + .02, c, .36)
    p.box(-2.9, -1.5, -8.6, -6.6, z, z + .42, "fabric", "#22506f", .08) if False else (p.box(-2.6, -1.1, y0 + 1.0, y0 + 1.8, z, z + .42, "fabric", "#2f6f8f", .08), p.box(-2.6, -1.1, y0 + .7, y0 + 1.05, z, z + .85, "fabric", "#2f6f8f", .08))
    g.binnen += [(-2.6, -1.1, y0 + .7, y0 + 1.8, 0., z + .42, True)]
    # the balcony over the front, the porch
    ab = B * (1 - 2.6 / H)
    p.box(-ab + .1, ab - .1, y1, y1 + .95, z + 2.60, z + 2.72, "wood", "#8a5a34", .01), leuning(p, np.array([(-ab + .12, y1 + .9), (ab - .12, y1 + .9)]), z + 2.72, .85, "#ffffff", False, .2)
    p.box(-ab + .15, ab - .15, y1 + .82, y1 + 1.02, z + 3.56, z + 3.68, "stuc", SNEEUW, .05)
    for k in range(5):
        x = -1.4 + k * .7
        ell(p, (x, y1 + .98, z + 2.78), (.26, .10, .14), ("#c8302f", "#fff6e2")[k % 2], "fabric", 10, 7)
    for s in (-1, 1):                                      # skis crossed, sledge, lanterns of ice
        p.sweep(curve([(s * 3.0 - .25, -.62, z - .1), (s * 3.0 + .15, -.62, z + 1.5), (s * 3.0 + .24, -.52, z + 1.85)], 9), rect(-.05, .05, -.012, .012), "gloss", "#e8362f" if s < 0 else "#ffc52e", up=(0, 1, 0)), p.sweep(curve([(s * 3.0 + .25, -.60, z - .1), (s * 3.0 - .15, -.60, z + 1.5), (s * 3.0 - .24, -.50, z + 1.85)], 9), rect(-.05, .05, -.012, .012), "gloss", "#e8362f" if s < 0 else "#ffc52e", up=(0, 1, 0))
        p.lathe([(.17, 0), (.17, .32), (.10, .42), (0, .44)], "glow", rgb("#ffd9a0", .15), 12, (s * 1.35, -.8, z)), p.lathe([(.22, 0), (.20, .10), (.14, .10)], "stuc", SNEEUW, 12, (s * 1.35, -.8, z - .02))
        sneeuwhoop(p, s * (B + .55), y1 - 1.5, 1.0, .7, 0., .8), sneeuwhoop(p, s * (B + .6), y1 - 5.0, 1.2, .9, 0., .9), sneeuwhoop(p, s * 4.3, -.6, .6, .4, 0., .8)
    q = Part()
    for s in (-.26, .26):
        q.pipe(curve([(s, -.85, .04), (s, .75, .04), (s, 1.05, .22), (s, .95, .46)], 12), .03, "gloss", "#c8302f", 6)
        for y in (-.7, -.1, .5):
            q.cyl((s, y, .04), (s, y, .30), .02, "gloss", "#c8302f", 5)
    q.box(-.30, .30, -.85, .70, .30, .34, "wood", "#d8a868", .01), q.box(-.27, .27, -.75, -.25, .34, .62, "fabric", "#2f7fd0", .05), q.box(-.24, .24, -.15, .35, .34, .55, "fabric", "#ffc52e", .05)
    p.put(q, [(-.1, .55, 0)], PI / 2 + .15) if False else p.put(q, [(-3.3, -1.55, z)], .5)
    looplicht(p, punten([(-B - .2, y1 + .92, z + .3), (0, y1 + .92, z + H + .05), (B + .2, y1 + .92, z + .3)], .36), .055, ("#ffcf7a", "#ff6f6f", "#8fe0a0", "#8fc8ff"), 6)
    g.doos(-1., 1., -.5, -.18, .07, 0, True), p.box(-1., 1., -.5, -.18, -.05, .07, "wood", HOUT[1], .01)
    n = 7                                                  # the slanting walls in steps, hollow inside
    for k in range(n):
        z0, z1 = z + H * k / n, z + H * (k + 1) / n
        x1 = (B + .5) * (1 - k / n)
        x0 = B * (1 - (k + 1) / n) - .05
        for s in (-1, 1):
            if k < 4:
                g.doos(min(s * x0, s * x1), max(s * x0, s * x1), y0, y1 + .4 if k > 1 else y1, z1, z0 if k else 0.)
    g.doos(-B, B, y0 - .1, y0 + .24, z + 2.7), g.doos(-1.9, 1.9, y0, y1 + .5, z + H * .85, z + H * 4 / n), g.doos(-bl, bl, y0 + .2, y0 + 3.4, zl + .5, zl - .2)
    for x0, x1 in ((-B, -.9), (.9, B)):
        g.doos(x0, x1, y1 - .1, y1 + .06, z + 2.6, z)
    g.doos(-ab, ab, y1, y1 + .95, z + 3.4, z + 2.55)
    g.zalen.append((0., y1 - .1, z, 0., 4.6, y1 - y0 - .5, 2.5, 1.7, 1))
    g.lamp(fx, fy, z + 1.2, 260., "#ff9a4a"), g.lamp(0, -1.2, z + 2.2, 150., "#ffc88a"), g.lamp(0, y0 + 2.0, zl + 1.4, 110., "#ffc88a")
    g.doos(-3.9, 3.9, -9.6, -2.4, .1, 0., True), p.box(-4.0, 4.0, -9.7, -2.5, -1.9, -.02, "blok", "#a7a29a", .03)
    g.deuren = [(0., -.2, 1.8, 0.)]
    g.grond = []
    return g.klaar()


# ------------------------------------------------------------------ 11: the jetty
def vlonder1():
    """Six metres of jetty, 2.4 wide: its front is the water end or joins the next one. z = 0 is its deck."""
    g = Gebouw("Vlonder1", 2.4, 6.0, 941)
    g.voet = None
    p, rng = g.p, g.rng
    planken(p, -1.2, 1.2, -6.0, 0., 0., rng, "x")
    for s in (-1, 1):
        p.box(s * .95 - .07, s * .95 + .07, -6.0, 0., -.24, -.06, "wood", "#6f4a2c", .01)
        for y in (-.55, -3.5):
            p.cyl((s * 1.12, y, -6.5), (s * 1.12, y, .62 if y > -1 else .02), .12, "bark", "#6f5138", 9)
        p.lathe([(.14, 0), (.15, .04), (.05, .12), (0, .13)], "gloss", "#e8e4d8", 10, (s * 1.12, -.55, .60)), g.doos(s * 1.12 - .12, s * 1.12 + .12, -.67, -.43, .7, 0.)
    p.cyl((-1.05, -3.5, -.5), (1.05, -3.5, -2.4), .05, "bark", "#6f5138", 6), p.cyl((1.05, -3.5, -.5), (-1.05, -3.5, -2.4), .05, "bark", "#6f5138", 6)
    q = Part()
    q.pipe([(.10 * math.cos(t) * (1 + .1 * t / 6), .10 * math.sin(t) * (1 + .1 * t / 6), .02 + .014 * t) for t in np.linspace(0, 6 * PI, 40)], .022, "fabric", "#e9dcc0", 5)
    p.put(q, [(-.8, -1.2, 0)], 0., 1.6)
    g.doos(-1.2, 1.2, -6.0, 0., 0., -.4, True)
    g.grond = []
    return g.klaar()


def lijst():
    return [("Rorbu1", rorbu1), ("Paal2", paal2), ("Paal3", paal3), ("Boom2", boom2), ("Wad1", wad1), ("Leem3", leem3), ("Tent2", tent2), ("Zuil1", zuil1), ("Snoep1", snoep1), ("Sneeuw2", sneeuw2), ("Vlonder1", vlonder1)]
