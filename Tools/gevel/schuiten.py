"""Barges along the quays of both cities, each with a trade of its own: flowers, cats, a steam organ, a tug, pancakes and a garden with a tree house and a
slide into the water. y = 0 is the edge of the quay and z = 0 its top; the water lies 2.4 m (old city) to 3.5 m (new city) lower, so the deck is as high as the
street, the hull goes down to -4.4 and steps at the stern go down to the water: he gets out of the canal there. The gate in the railing is at x = 0."""
import math
from berg import *
from bouw import *
from villa import schaap, laarzen
from oever import glij, goot
from berg2 import telescoop, kist
from water import meeuw
from verre import GRAS, HOUT, lampion, paal, planken, touw, hangmat, zitkussen
from verre3 import GOUD, eend_, reuzenbloem

B = 5.2
Y1, Y0 = -.55, -.55 - B
CY = (Y0 + Y1) / 2
ZD = .06


def romp(g, L, kleur, band, onder="#7a2a22", ramen=True, voorsteven=2.6, hout="#c8935a"):
    """The hull: round at both ends, windows just above the water on the far side, tyres, and the steps to the water at the stern (+x)."""
    p, rng = g.p, g.rng
    xs = np.linspace(-L / 2, L / 2, 37)
    half = lambda x: B / 2 * (1 - max(0, (abs(x) - L / 2 + voorsteven) / voorsteven) ** 2.4) ** .55 if abs(x) < L / 2 else .02
    rand_ = [(x, half(x)) for x in xs]
    o = np.array([(x, CY + h) for x, h in rand_][::-1] + [(x, CY - h) for x, h in rand_[1:-1]])
    m = np.array([0., CY])
    prof = ((.80, -4.4), (.94, -3.05), (.97, -2.75), (1., -.55), (1.015, -.12), (1.02, .10))
    kl = (onder, "#f4f1ea", kleur, band, band)
    lagen = np.array([[(*(m + (q - m) * f), z) for q in np.vstack([o, o[:1]])] for f, z in prof])
    ccw = np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) > 0
    p.sheet(lagen, "gloss", np.array([[rgb(c)] * len(o) for c in kl]), None, flip=ccw)
    p.pipe([(x, y, -.55) for x, y in m + (o - m) * 1.012], .07, "rubber", "#2a2c30", 7, loop=True)
    p.pipe([(x, y, .12) for x, y in m + (o - m) * 1.01], .075, "wood", hout, 7, loop=True)
    p.plate(o if ccw else o[::-1], (), ZD, .1, "wood", hout)
    for k in range(22):
        y = Y0 + B * (k + .5) / 22
        r = [x for x, h in rand_ if h > abs(y - CY) + .06]
        if r:
            p.box(min(r), max(r), y - .008, y + .008, ZD, ZD + .004, "wood", tone(hout, .62), 0)
    g.doos(-L / 2 + 1.1, L / 2 - 1.1, Y0 + .08, Y1, ZD, ZD - 4.4, True), g.doos(-L / 2 + .25, L / 2 - .25, CY - 1.5, CY + 1.5, ZD, ZD - 4.4, True)
    # fat fenders between the boat and the quay: he can walk over them, nobody falls into the slit
    n = int((L - 2.6) / .62)
    for k in range(n):
        x = -L / 2 + 1.3 + (L - 2.6) * (k + .5) / n
        c = ("#f4f1ea", "#2f64c0", "#f4f1ea", "#ff8a2e")[k % 4]
        q = Part()
        ell(q, (0, 0, 0), (.27, .27, .36), c, "gloss", 12, 8), q.cyl((0, 0, .30), (0, 0, .42), .05, "gloss", c, 7), q.cyl((0, 0, .40), (0, -.26, .46), .014, "fabric", "#d9c59a", 4)
        p.put(q, [(x, Y1 / 2, -.42)])
    g.doos(-L / 2 + 1.1, L / 2 - 1.1, Y1, 0., -.10, ZD - 4.4, True)
    for s, y in ((-1, Y0),):                               # tyres over the other side
        for x in np.linspace(-L / 2 + 2.6, L / 2 - 2.6, 5):
            q = Part()
            q.pipe([(.27 * math.cos(a), 0, .27 * math.sin(a)) for a in np.linspace(0, 2 * PI, 17)[:-1]], .10, "rubber", "#22242a", 8, loop=True)
            q.cyl((0, 0, .27), (0, 0, .72), .015, "fabric", "#d9c59a", 5)
            p.put(q, [(x, y + s * .11, -.62)])
    if ramen:                                              # windows of whoever lives below, on the side of the water
        q = Part()
        n = max(2, int((L - 6.4) / 2.3))
        for k in range(n):
            x = (k - (n - 1) / 2) * 2.3
            o_ = rrect(x - .72, x + .72, -1.72, -.98, .22, 5)
            upright(q, o_, (), .015, .06, "gloss", GOUD), ruit(q, x - .60, x + .60, -1.64, -1.06, .03, nr=.4)
            lijn(q, [(x, -1.64), (x, -1.06)], .05, .02, .045, "gloss", GOUD)
        p.put(q, [(0, Y0 * .985 + CY * .015, 0)], PI)
    # the steps down to the water, at the stern
    n, xt = 10, L / 2 - .30
    for k in range(n):
        zz, x = ZD - .36 * (k + 1), xt + .30 * k
        p.box(x, x + .34, CY - .62, CY + .62, zz - .06, zz, "wood", HOUT[k % 4], .012)
        g.doos(x, x + .34, CY - .62, CY + .62, zz, zz - .28, True)
    for e in (-.66, .66):
        p.cyl((xt - .05, CY + e, ZD - .12), (xt + .30 * n + .05, CY + e, ZD - .36 * n - .10), .055, "steel", "#5a626a", 8)
        p.cyl((xt, CY + e, ZD), (xt, CY + e, ZD + .95), .035, "gloss", "#ffffff", 7), p.cyl((xt + 1.5, CY + e, ZD - 1.85), (xt + 1.5, CY + e, ZD - .80), .03, "gloss", "#ffffff", 7)
        p.cyl((xt, CY + e, ZD + .93), (xt + 1.5, CY + e, ZD - .82), .03, "gloss", "#ffffff", 7)
    return half


def loopbrug(g, col="#ffffff", bloem=0, bord="#2f7f6a"):
    """The way on board: planks with a rail, and on the quay what closes the railing on both sides of the gate: boxes full of flowers."""
    p, rng = g.p, g.rng
    q = Part()
    q.box(-.75, .75, Y1 - .35, .62, ZD + .01, ZD + .06, "wood", "#a8703c", .012)
    for k in range(6):
        q.box(-.7, .7, -.72 + k * .24, -.68 + k * .24, ZD + .06, ZD + .075, "wood", "#6f4a2c", 0)
    p.merge(q)
    g.doos(-.8, .8, Y1 - .3, .62, ZD + .07, ZD - .3, True)
    for e in (-1, 1):
        for y in (-.62, .28):
            p.cyl((e * .84, y, 0), (e * .84, y, 1.02), .045, "gloss", col, 8), p.ball((e * .84, y, 1.06), .075, "gloss", GOUD, 10, 6)
        p.cyl((e * .84, -.62, .98), (e * .84, .28, .98), .03, "gloss", col, 7)
        p.pipe(curve([(e * .84, -.62, .6), (e * .84, -.17, .48), (e * .84, .28, .6)], 6), .02, "fabric", "#d9c59a", 6)
        a, b = sorted((e * .95, e * 2.62))
        p.box(a, b, .10, .46, 0, .50, "wood", bord, .02), p.box(a + .04, b - .04, .14, .42, .44, .48, "bark", "#4a3626", 0)
        groen(p, (a + .05, .12, .46), (b - .05, .44, .72), 90, rng, .12)
        bloesem(p, (a + .05, .10, .60), (b - .05, .46, .86), 26, rng, COLS[(bloem + (e > 0)) % len(COLS)], 1.15)
        g.doos(a, b, .10, .46, .78)
        g.doos(e * .84 - .05, e * .84 + .05, -.68, .34, 1.0)
    p.box(-1.34, -1.06, .47, .62, .60, .95, "gloss", "#e8362f", .03), p.cyl((-1.2, .54, 0), (-1.2, .54, .6), .03, "steel", IRON, 7)      # the letter box
    p.box(-1.30, -1.10, .62, .63, .84, .86, "darkglass", "#22262c", 0)
    return p


def reling(g, half, L, open_=(), col="#ffffff", h=.86, stap=1.05):
    """A railing round the deck, open at the gangway, at the stern steps and where open_ (x0, x1, side) says."""
    p = g.p
    xs = np.linspace(-L / 2 + .12, L / 2 - .12, 41)
    for s in (-1, 1):
        rij = []
        def dicht():
            if len(rij) > 1:
                pts = np.array(rij)
                p.pipe([(x, y, ZD + h) for x, y in pts], .035, "wood", "#c8935a", 7), p.pipe([(x, y, ZD + h * .5) for x, y in pts], .014, "steel", "#aab2be", 5)
                loop_ = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
                for u in np.linspace(0, loop_[-1], max(2, int(loop_[-1] / stap) + 1)):
                    x, y = np.interp(u, loop_, pts[:, 0]), np.interp(u, loop_, pts[:, 1])
                    p.cyl((x, y, ZD), (x, y, ZD + h), .028, "gloss", col, 7)
                for a, b in zip(pts[:-1:3], list(pts[3::3]) + [pts[-1]]):
                    g.doos(min(a[0], b[0]) - .05, max(a[0], b[0]) + .05, min(a[1], b[1]) - .05, max(a[1], b[1]) + .05, ZD + h, ZD)
            rij.clear()
        for x in xs:
            y = CY + s * (half(x) - .10)
            if (s > 0 and abs(x) < .95) or (x > L / 2 - 1.2 and abs(y - CY) < .75) or any(a < x < b and s == c for a, b, c in open_):
                dicht()
                continue
            rij.append((x, y))
        dicht()


def emmer(p, x, y, z, rng, cols, r=.15, h=.26, vol=1., blik="#aab7bf"):
    """A bucket of flowers of one kind."""
    p.lathe([(r * .78, 0), (r, h), (r * .9, h), (0, h * .8)], "steel", blik, 12, (x, y, z))
    groen(p, (x - r * .9, y - r * .9, z + h * .9), (x + r * .9, y + r * .9, z + h + .16), 14, rng, .11)
    bloesem(p, (x - r * 1.15, y - r * 1.15, z + h + .10), (x + r * 1.15, y + r * 1.15, z + h + .30), int(15 * vol), rng, cols, 1.35)


REGENBOOG = [("#e8262f", "#ff5a52"), ("#ff7a1e", "#ffa04a"), ("#ffc81e", "#ffe27a"), ("#ffffff", "#ffeef4"), ("#ff8fc0", "#ffb8d8"), ("#b05ad8", "#d08cf0"), ("#4a6ae0", "#8aa4ff")]


def schuit1():
    """The flower barge: a glass house in which he walks between seven colours of flowers, and three flowers as high as a house on the bow."""
    L = 16.6
    g = Gebouw("Schuit1", L, B + .6, 1301)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#2f7f5a", "#f4f1ea")
    loopbrug(g, "#ffffff", 0, "#2f7f5a")
    reling(g, half, L)
    X0, X1, Ya, Yb, H = -5.2, 4.6, Y0 + .55, Y1 - 1.05, 1.75     # the glass house; its long side is open to the quay under an awning
    cy, w = (Ya + Yb) / 2, Yb - Ya
    boogp = [(math.cos(t) * w / 2, H + math.sin(t) * 1.25) for t in np.linspace(0, PI, 15)]
    for k in range(7):
        x = X0 + (X1 - X0) * k / 6
        p.sweep([(x, cy + u, ZD + z) for u, z in [(w / 2, 0)] + boogp + [(-w / 2, 0)]], rrect(-.035, .035, -.045, .045, .01, 1), "paint", "#ffffff", up=(1, 0, 0))
    for u, z in boogp[::2] + [(-w / 2, .9), (-w / 2, .1)]:
        p.box(X0, X1, cy + u - .02, cy + u + .02, ZD + z - .02, ZD + z + .02, "paint", "#ffffff", 0)
    p.box(X0, X1, cy - .04, cy + .04, ZD + H + 1.24, ZD + H + 1.34, "gloss", "#ffffff", .02)
    for k in range(11):                                    # the crest on the ridge
        x = X0 + .4 + (X1 - X0 - .8) * k / 10
        p.ball((x, cy, ZD + H + 1.46), .07 if k % 5 else .14, "gloss", GOUD, 10, 6)
    # the racks: three steps along the far wall, two along the front, a path between them
    for j, (d, z) in enumerate(((.05, .78), (.42, .52), (.79, .26))):
        p.box(X0 + .15, X1 - .15, Ya + d, Ya + d + .37, ZD + z - .05, ZD + z, "wood", HOUT[j % 4], .01)
        for k in range(28):
            x = X0 + .34 + (X1 - X0 - .68) * k / 27
            emmer(p, x, Ya + d + .19, ZD + z, rng, REGENBOOG[int(k / 4)], .145, .24, 1., ("#aab7bf", "#e8e2d2", "#7fb8a8")[(k + j) % 3])
    g.doos(X0 + .1, X1 - .1, Ya - .05, Ya + 1.2, ZD + 1.15)
    for a, b in ((X0 + .15, -1.05), (1.05, X1 - .15)):     # the front racks, on both sides of the way in
        for j, (d, z) in enumerate(((-.42, .55), (-.05, .28), (.32, .55))):
            p.box(a, b, Yb + d - .02, Yb + d + .34, ZD + z - .05, ZD + z, "wood", HOUT[(j + 1) % 4], .01)
            n = int((b - a) / .36)
            for k in range(n):
                x = a + .18 + (b - a - .36) * k / max(1, n - 1)
                emmer(p, x, Yb + d + .16, ZD + z, rng, REGENBOOG[int((x - X0) / (X1 - X0) * 6.99)] if j != 1 else REGENBOOG[(k * 3 + j) % 7], .14, .22, .9)
        g.doos(a, b, Yb - .45, Yb + .68, ZD + .9)
    g.doos(X0 - .06, X0 + .06, Yb - .4, Yb + .05, ZD + H), g.doos(X1 - .06, X1 + .06, Yb - .4, Yb + .05, ZD + H)
    # the awning in stripes over the front
    n = 28
    for k in range(n):
        a, b = X0 + (X1 - X0) * k / n, X0 + (X1 - X0) * (k + 1) / n
        c = "#2f9f6a" if k % 2 else "#fffdf4"
        p.sheet(np.array([[(a, Yb + .02, ZD + H + .42), (b, Yb + .02, ZD + H + .42)], [(a, Yb + .92, ZD + H + .02), (b, Yb + .92, ZD + H + .02)], [(a, Yb + .94, ZD + H - .20), ((a + b) / 2 + .001, Yb + .94, ZD + H - .27)]]), "fabric", c, None, two=True)
    for x in (X0 + .1, -1.02, 1.02, X1 - .1):
        p.cyl((x, Yb + .9, ZD), (x, Yb + .9, ZD + H + .02), .03, "gloss", "#ffffff", 7)
    # three flowers that are far too big, watering cans, and the gardener's boots
    for x, dy, h, r, c, hart in ((-6.2, .55, 4.6, 1.25, "#ff6f91", "#ffd23f"), (-6.75, -.75, 3.5, 1.0, "#ffc81e", "#8a4a1e"), (-5.75, -1.2, 5.5, 1.1, "#8a5bd0", "#ffe27a")):
        reuzenbloem(p, x, CY + dy, ZD, h, r, c, hart, rng)
        g.doos(x - .14, x + .14, CY + dy - .14, CY + dy + .14, ZD + h - .4, ZD)
    p.lathe([(.55, 0), (.72, .5), (.62, .5), (0, .44)], "wood", "#8a5a34", 18, (-6.2, CY - .45, ZD))
    for x, c in ((5.2, "#e8362f"), (5.55, "#2f9fb0")):
        p.lathe([(.12, 0), (.14, .26), (.10, .28), (0, .27)], "gloss", c, 14, (x, Y1 - .75, ZD)), p.cyl((x + .12, Y1 - .75, ZD + .10), (x + .32, Y1 - .75, ZD + .32), .025, "gloss", c, 7)
    # a sitting corner at the stern with a bee as a weather vane
    zitkussen(p, 5.9, CY + 1.4, ZD, "#ffc52e", .32), zitkussen(p, 5.4, CY - 1.5, ZD, "#ff6f91", .32)
    p.cyl((5.0, Ya + .1, ZD), (5.0, Ya + .1, ZD + 4.1), .04, "gloss", "#ffffff", 8)
    ell(p, (5.0, Ya + .1, ZD + 4.3), (.42, .26, .26), "#ffc81e", "fabric", 18, 10)
    for x in (-.14, .12):
        ell(p, (5.0 + x, Ya + .1, ZD + 4.3), (.05, .272, .272), "#22222a", "fabric", 16, 10)
    for e in (-1, 1):
        ell(p, (5.0 + .02, Ya + .1 + e * .20, ZD + 4.56), (.16, .20, .03), "#ffffff", "gloss", 12, 5, R=rotx(e * .5))
        p.ball((5.36, Ya + .1 + e * .10, ZD + 4.38), .045, "gloss", "#14161c", 8, 6)
    garland(p, (X0, Yb + .95, ZD + H + .05), (X1, Yb + .95, ZD + H + .05), .16, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    g.lamp(-2.2, cy, ZD + 2.3, 190.), g.lamp(2.2, cy, ZD + 2.3, 190.)
    g.grond, g.deuren = [], [(0., 0., 1.6, 0.)]
    return g.klaar()


def poesje(p, x, y, z, yaw, c, s=1., buik="#fff2e0"):
    """A cat that sits up straight, bigger and rounder than kat()."""
    q = Part()
    ell(q, (0, 0, .24), (.19, .20, .26), c, "fabric", 16, 10), ell(q, (0, .11, .22), (.12, .11, .18), buik, "fabric", 12, 8)
    ell(q, (0, .06, .58), (.19, .165, .155), c, "fabric", 16, 10), ell(q, (0, .19, .54), (.085, .06, .055), buik, "fabric", 10, 6)
    q.ball((0, .245, .565), .02, "gloss", "#e8788a", 7, 5)
    for e in (-1, 1):
        q.lathe([(.07, 0), (0, .15)], "fabric", c, 8, (e * .115, .04, .68)), q.ball((e * .072, .205, .61), .026, "gloss", "#2f7f3e", 8, 6), q.ball((e * .072, .227, .612), .012, "gloss", "#14161c", 6, 4)
        ell(q, (e * .09, .17, .05), (.06, .09, .05), buik, "fabric", 9, 6)
        for k in (-1, 1):
            q.cyl((e * .05, .235, .545 + k * .01), (e * .24, .22, .55 + k * .035), .005, "paint", "#ffffff", 4)
    q.pipe(curve([(.05, -.16, .06), (.28, -.18, .08), (.36, -.02, .14), (.28, .10, .24)], 8), .042, "fabric", c, 7)
    p.put(q, [(x, y, z)], yaw, s)


def schuit2():
    """The cats' barge: a house that is a cat itself, with ears on its roof, round eyes and a tail of four metres, and thirteen cats on board."""
    L = 15.6
    g = Gebouw("Schuit2", L, B + .6, 1302)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#d8722a", "#fff2e0")
    loopbrug(g, "#fff2e0", 3, "#d8722a")
    reling(g, half, L, (), "#fff2e0")
    K, D, W_ = "#f09a4a", "#c8662a", "#fff2e0"
    X0, X1, Ya, Yb, H = -5.2, 3.0, Y0 + .5, Y1 - 1.25, 2.7
    w, d = X1 - X0, Yb - Ya
    mx = (X0 + X1) / 2
    q = Part()
    dx = -mx                                               # the door is where the gangway is
    ogen = (dx - 4.30, dx - 1.60)                           # and the face on the left of it
    slab(q, w, H, "stuc", K, [np.array([(e + .62 * math.cos(t), 1.68 + .62 * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]]) for e in ogen] + [gat(dx - .55, dx + .55, .02, 2.12), gat(dx + 1.2, dx + 2.5, .8, 2.0)], dik=.2)
    for e in ogen:                                         # round windows: green eyes with somebody behind them
        q.sweep([(e + .66 * math.cos(t), .02, 1.68 + .66 * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]], rrect(-.08, .08, -.09, .09, .03, 2), "gloss", W_, up=(0, 1, 0), loop=True)
        upright(q, circle(e, 1.68, .64, 32), (), -.16, .02, "glowpaint", rgb("#8fe05a", .35))
        upright(q, np.array([(e, 1.10), (e + .16, 1.45), (e + .18, 1.68), (e + .16, 1.91), (e, 2.26), (e - .16, 1.91), (e - .18, 1.68), (e - .16, 1.45)]), (), -.13, .03, "gloss", "#16181e")
        upright(q, circle(e + .22, 1.92, .10, 14), (), -.10, .02, "gloss", "#ffffff")
    n_ = (ogen[0] + ogen[1]) / 2                            # nose, mouth and whiskers
    ell(q, (n_, .04, 1.02), (.62, .30, .34), W_, "stuc", 22, 12), ell(q, (n_, .30, 1.22), (.20, .13, .14), "#ff8aa0", "gloss", 16, 9)
    q.pipe(curve([(n_ - .42, .26, .92), (n_ - .22, .35, .80), (n_, .36, .98), (n_ + .22, .35, .80), (n_ + .42, .26, .92)], 7), .028, "gloss", "#7a3a22", 7)
    for e in (-1, 1):
        for k in range(3):
            q.cyl((n_ + e * .55, .22, 1.10 - .10 * k), (n_ + e * 1.75, .42, 1.26 - .28 * k), .016, "gloss", "#ffffff", 6)
    raam(q, dx + 1.2, dx + 2.5, .8, 2.0, -.16, W_, "kruis", 0, W_, None, rng, kans=1.)
    bloembak(q, dx + 1.15, dx + 2.55, .06, .28, .66, .2, rng, W_, COLS[3], 1.)
    voordeur(q, dx, 1.1, .02, 2.12, "#3f8a7a", -.2, licht=False, dubbel=False, trim=W_)
    for u in (dx + .85, dx + 2.85):                        # stripes of a tiger
        for z in (.4, 1.1, 1.8, 2.4):
            upright(q, np.array([(u - .18, z), (u + .18, z + .05), (u + .16, z + .16), (u - .16, z + .11)]), (), .012, .012, "stuc", D)
    p.put(bak(q), [(mx, Yb, ZD)])
    for (a, b_), yaw, Lw in ((((X0, Ya), (X0, Yb)), PI / 2, d), (((X1, Yb), (X1, Ya)), -PI / 2, d), (((X1, Ya), (X0, Ya)), PI, w)):
        q = Part()
        wn = [(-.6, .6)] if Lw < 5 else [(-3.0, -1.7), (-.65, .65), (1.7, 3.0)]
        slab(q, Lw, H, "stuc", K, [gat(u, v, .8, 2.0) for u, v in wn], dik=.2)
        for u, v in wn:
            raam(q, u, v, .8, 2.0, -.16, W_, "kruis", 0, W_, None, rng, kans=1.)
        p.put(bak(q), [((a[0] + b_[0]) / 2, (a[1] + b_[1]) / 2, ZD)], yaw)
    zr = ZD + H
    p.box(X0 - .22, X1 + .22, Ya - .22, Yb + .22, zr, zr + .16, "stuc", D, .05)
    planken(p, X0 - .1, X1 + .1, Ya - .1, Yb + .1, zr + .20, rng, "x")
    g.doos(X0, X1, Ya, Yb, zr), g.doos(X0 - .22, X1 + .22, Ya - .22, Yb + .22, zr + .20, zr - .02, True)
    for e in (X0 + .95, X0 + 4.05):                        # the ears
        for r, h, y, c in ((.95, 1.55, Yb - .30, K), (.58, 1.05, Yb - .16, "#ff9aa8")):
            o = np.array([(e - r, zr + .14), (e + r, zr + .14), (e + r * .30, zr + h * .82), (e, zr + h), (e - r * .30, zr + h * .82)])
            upright(p, o, (), y, .34 if r > .8 else .18, "stuc", c)
        g.doos(e - .8, e + .8, Yb - .66, Yb - .28, zr + 1.0, zr)
    # the tail: over the stern, in rings
    T = np.array(curve([(X1 + .1, CY - .3, ZD + .5), (X1 + 1.2, CY - .5, ZD + .55), (X1 + 2.0, CY - .55, ZD + 1.5), (X1 + 1.8, CY - .5, ZD + 3.0), (X1 + 1.0, CY - .4, ZD + 4.2), (X1 + 1.3, CY - .35, ZD + 5.2), (X1 + 2.1, CY - .3, ZD + 5.1)], 9))
    n = len(T)
    for k in range(0, n - 1, 3):
        s_ = T[k:min(n, k + 4)]
        p.pipe(s_, .30 - .05 * k / n, "fabric", (K, D)[(k // 3) % 2] if k < n - 5 else W_, 14)
    p.ball(tuple(T[-1]), .27, "fabric", W_, 14, 9)
    g.doos(X1 + .0, X1 + 1.6, CY - .85, CY - .05, ZD + 1.0), g.doos(X1 + 1.5, X1 + 2.35, CY - .9, CY - .1, ZD + 3.)
    # stairs to the roof along the bow side, for cats and for him
    n = 8
    for k in range(n):
        zz, x = ZD + (H + .20) * (k + 1) / n, X0 - .30 - .28 * (n - 1 - k)
        p.box(x - .16, x + .16, CY - .05, CY + 1.0, zz - .07, zz, "wood", HOUT[k % 4], .012)
        g.doos(x - .16, x + .16, CY - .05, CY + 1.0, zz, zz - .28 if zz > 1. else ZD - .05, True)
    for e in (-.08, 1.03):
        p.cyl((X0 - .30 - .28 * n, CY + e, ZD + .18), (X0 - .14, CY + e, zr + .10), .045, "wood", "#8a5a34", 7), p.cyl((X0 - .30 - .28 * n + .1, CY + e, ZD + 1.15), (X0 - .14, CY + e, zr + 1.05), .03, "gloss", W_, 6)
    leuning(p, np.array([(X0 + .1, Ya - .1), (X1 + .1, Ya - .1), (X1 + .1, Yb + .1), (X0 + 5.1, Yb + .1)]), zr + .20, .8, W_, False, .5, "gloss")
    g.doos(X0 + .05, X1 + .15, Ya - .15, Ya - .05, zr + 1.0, zr), g.doos(X1 + .05, X1 + .15, Ya - .1, Yb + .1, zr + 1.0, zr), g.doos(X0 + 5.05, X1 + .1, Yb + .05, Yb + .15, zr + 1.0, zr)
    # a scratching post with floors, a ball of wool as high as his knees
    bx = -L / 2 + 1.35
    p.cyl((bx, CY - 1.0, ZD), (bx, CY - 1.0, ZD + 3.3), .13, "fabric", "#d8b888", 12)
    for z, a in ((1.1, .4), (2.1, 2.6), (3.2, 4.6)):
        p.lathe([(0, 0), (.46, 0), (.48, .06), (.44, .12), (0, .10)], "fabric", ("#8fc8d8", "#ff9ab0", "#ffd23f")[int(z)  - 1], 18, (bx + .30 * math.cos(a), CY - 1.0 + .30 * math.sin(a), ZD + z))
    g.doos(bx - .2, bx + .2, CY - 1.2, CY - .8, ZD + 3.2)
    wol = (5.6, CY + 1.50, ZD + .42)
    p.ball(wol, .42, "fabric", "#e84a6a", 20, 12)
    for k in range(9):
        R = rotx(k * .7) @ rotz(k * 1.3)
        p.pipe([tuple(np.array(wol) + R @ np.array([.425 * math.cos(t), .425 * math.sin(t), 0])) for t in np.linspace(0, 2 * PI, 21)[:-1]], .022, "fabric", tone("#e84a6a", 1.25 if k % 2 else .8), 5, loop=True)
    p.pipe(curve([(5.9, CY + 1.3, ZD + .03), (6.4, CY + .9, ZD + .03), (6.0, CY + .4, ZD + .03), (6.7, CY - .1, ZD + .03)], 9), .022, "fabric", "#e84a6a", 5)
    g.doos(5.2, 6.0, CY + 1.10, CY + 1.90, ZD + .8)
    G, S_, Z_, C_ = "#8f949c", "#e8923a", "#26262c", "#f4efe4"
    for x, y, z, a, c, s in ((X0 + 2.5, Yb - .3, zr + .22, 0., S_, 1.1), (X0 + 6.2, CY, zr + .22, .6, G, 1.), (X0 + 7.4, Yb - .2, zr + .22, -.3, C_, .9), (X0 + .5, Ya + .5, zr + .22, 2.6, Z_, 1.), (bx + .27, CY - .88, ZD + 1.22, .2, Z_, .8),
                             (bx - .26, CY - .84, ZD + 2.22, .3, C_, .8), (bx, CY - 1.3, ZD + 3.32, .1, S_, .95), (1.4, Y1 - .55, ZD, .3, G, .95), (2.1, Y1 - .5, ZD, -.4, S_, .6), (2.5, Y1 - .55, ZD, .1, S_, .55), (4.6, CY + 1.5, ZD, 1.4, C_, 1.),
                             (-6.3, CY + 1.25, ZD, .5, "#c8a27a", 1.), (5.5, CY - 1.35, ZD, 2.8, Z_, 1.05)):
        poesje(p, x, y, z, a, c, s, W_ if c != C_ else "#ffffff")
    for x, c in ((-1.6, "#4fb8d8"), (-2.0, "#ffd23f")):    # bowls
        p.lathe([(.16, 0), (.20, .09), (.15, .09), (0, .05)], "gloss", c, 14, (x, Y1 - .55, ZD))
    lampion(p, X1 + .5, Yb + .1, ZD + 2.4, "#ffcf7a", .15, .0)
    g.lamp(0, Yb + .7, ZD + 2.2, 150.), g.lamp(X0 + 1.5, Yb + .9, ZD + 1.7, 90., "#b8f08a")
    g.top = (X0 + 5.2, float(CY), zr + .20, 0.)
    g.grond, g.deuren = [], [(0., 0., 1.6, 0.)]
    return g.klaar()


def schuit3():
    """The organ barge: a front with golden pipes and dancing figures; on the deck eight planks to dance a tune on, and a big drum (the game's own toys)."""
    L = 17.0
    g = Gebouw("Schuit3", L, B + .6, 1303)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#8a2f6a", "#ffd23f")
    loopbrug(g, "#ffd23f", 1, "#8a2f6a")
    reling(g, half, L, (), "#ffd23f")
    C, R_, G_ = "#fff4dc", "#c8302f", GOUD
    x0, x1, yb, z0 = -4.6, 4.6, Y0 + .35, ZD                 # the front of the organ looks at the quay
    yv = yb + 1.05
    p.box(x0, x1, yb, yv, z0, z0 + .95, "wood", "#a8602c", .03), g.doos(x0, x1, yb, yv, z0 + 3.2)
    for k in range(6):
        a = x0 + (x1 - x0) * k / 6
        p.box(a + .10, a + (x1 - x0) / 6 - .10, yv, yv + .03, z0 + .14, z0 + .82, "wood", ("#2f7fa8", "#c8302f")[k % 2], .02)
        ell(p, (a + (x1 - x0) / 12, yv + .04, z0 + .48), (.24, .035, .24), G_, "gloss", 16, 7)
    # the wall behind the pipes, with a wavy top: three towers and two valleys
    top = lambda x: 2.5 + 1.15 * math.exp(-(x / 1.0) ** 2) + .75 * (math.exp(-((x - 3.5) / .8) ** 2) + math.exp(-((x + 3.5) / .8) ** 2))
    xs = np.linspace(x0, x1, 49)
    upright(p, np.array([(x0, z0 + .95), (x1, z0 + .95)] + [(x, z0 + 1.35 + top(x)) for x in xs[::-1]]), (), yb + .45, .40, "paint", R_)
    p.sweep([(x, yb + .30, z0 + 1.35 + top(x)) for x in xs], rrect(-.09, .09, -.30, .30, .03, 2), "gloss", G_, up=(0, 1, 0))
    p.box(x0 - .1, x1 + .1, yb - .02, yv + .10, z0 + .92, z0 + 1.04, "gloss", G_, .03)
    n = 31
    for k in range(n):                                     # the pipes
        x = x0 + .32 + (x1 - x0 - .64) * k / (n - 1)
        h = top(x) - .10 + .10 * math.sin(k * 2.1)
        r = .105 + .025 * math.cos(x * 1.8)
        p.cyl((x, yb + .62, z0 + 1.04), (x, yb + .62, z0 + 1.30), r * .55, "gloss", G_, 12, r2=r), p.cyl((x, yb + .62, z0 + 1.30), (x, yb + .62, z0 + 1.04 + h), r, "gloss", G_ if k % 2 else "#e8edf2", 14)
        p.box(x - r * .6, x + r * .6, yb + .62 + r * .80, yb + .62 + r + .012, z0 + 1.40, z0 + 1.50, "darkglass", "#22262c", 0)
    for x in (-2.35, 2.35):                                # pillars with a spiral
        p.cyl((x, yb + .85, z0 + 1.04), (x, yb + .85, z0 + 3.3), .11, "gloss", C, 14)
        p.pipe([(x + .12 * math.cos(t), yb + .85 + .12 * math.sin(t), z0 + 1.1 + .115 * t) for t in np.linspace(0, 6 * PI, 60)], .035, "gloss", R_, 6)
        p.lathe([(.12, 0), (.24, .10), (.24, .16), (0, .16)], "gloss", G_, 14, (x, yb + .85, z0 + 3.28)), p.ball((x, yb + .85, z0 + 3.62), .18, "glow", rgb("#ffe0a0", .5), 14, 9)
    # three figures that play along: a bell ringer, a conductor and a dancer
    for x, jas, rok, arm in ((-1.25, "#2f64c0", "#ffffff", .5), (0, "#22262c", "#c8302f", 1.2), (1.25, "#2f9f6a", "#ffd23f", .2)):
        q = Part()
        q.lathe([(.26, 0), (.13, .48), (.17, .74), (.07, .82), (0, .82)], "gloss", rok if x else jas, 16), q.lathe([(.13, .46), (.175, .74), (.07, .84), (0, .84)], "gloss", jas, 16)
        q.ball((0, 0, .98), .13, "gloss", "#f2c49a", 14, 9), q.lathe([(.145, 0), (.13, .10), (.10, .12), (.10, .30), (0, .30)], "gloss", R_ if x else "#22262c", 14, (0, 0, 1.05))
        for e in (-1, 1):
            q.cyl((e * .15, 0, .72), (e * (.36 + .06 * arm), .12, .72 + .26 * arm * e), .035, "gloss", jas, 7), q.ball((e * (.36 + .06 * arm), .12, .72 + .26 * arm * e), .05, "gloss", "#f2c49a", 8, 6)
            q.ball((e * .045, .118, 1.0), .016, "gloss", "#14161c", 6, 4)
        q.cyl((.42, .12, .72 + .26 * arm), (.60, .20, .95 + .30 * arm), .014, "gloss", G_, 6)
        p.put(q, [(x, yv - .16, z0 + 1.04)], 0., 1.08)
    # flags, bulbs that run along the top, and a boiler with a chimney that steams
    looplicht(p, punten([(x, yv - .28, z0 + 1.47 + top(x)) for x in xs], .24), .055, ("#ffe9b8", "#ff9ad0", "#8fe0ff"))
    looplicht(p, punten([(x0, yv + .13, z0 + .98), (x1, yv + .13, z0 + .98)], .30), .045, ("#ffd97a", "#ffffff"))
    kx = 5.75
    p.lathe([(.62, 0), (.62, 1.5), (.46, 1.85), (.20, 1.95), (.20, 3.6), (.30, 3.75), (.16, 3.75), (0, 3.6)], "gloss", "#2f7f6a", 24, (kx, CY - .85, z0))
    for z in (.18, .8, 1.42):
        p.lathe([(.63, 0), (.66, .03), (.66, .09), (.63, .12)], "gloss", G_, 24, (kx, CY - .85, z0 + z))
    upright(p, circle(kx, z0 + 1.1, .17, 20), (), CY - .85 + .66, .05, "gloss", "#ffffff"), upright(p, circle(kx, z0 + .5, .20, 20), (), CY - .85 + .655, .03, "glow", rgb("#ff8a2e", .6))
    p.pipe(curve([(kx - .55, CY - .85, z0 + 1.3), (kx - .95, CY - 1.0, z0 + 1.4), (x1 - .02, yb + .5, z0 + .7)], 8), .07, "gloss", "#c87a3a", 9)
    g.doos(kx - .62, kx + .62, CY - 1.47, CY - .23, z0 + 1.9), g.doos(kx - .25, kx + .25, CY - 1.1, CY - .6, z0 + 3.7, z0 + 1.8)
    for x in (-6.4, 6.9):
        vlaggetje(p, x, CY + .2, ZD, 4.4, ("#ffd23f", "#c8302f", "#2f7fa8"), 1.3)
    garland(p, (-6.4, CY + .2, ZD + 4.0), (x0, yv, z0 + 3.4), .5, .45, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .06), garland(p, (x1, yv, z0 + 3.4), (6.9, CY + .2, ZD + 4.0), .4, .45, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .06)
    # notes on the deck, where he can stand
    q = Part()
    for x, y, a, c in ((-1.2, Y1 - .55, .3, "#c8302f"), (3.4, Y1 - .6, -.4, "#2f7fa8"), (5.2, CY + 1.4, .8, "#2f9f6a")):
        for u in (0, .34):
            ell(q, (x + u, y, ZD + .008), (.13, .10, .004), c, "gloss", 14, 4), q.box(x + u + .09, x + u + .12, y, y + .5, ZD, ZD + .012, "gloss", c, 0)
        q.box(x + .09, x + .46, y + .42, y + .5, ZD, ZD + .012, "gloss", c, 0)
    p.merge(q)
    g.lamp(-2.4, yv + .8, z0 + 2.6, 170.), g.lamp(2.4, yv + .8, z0 + 2.6, 170., "#ffb8e0")
    g.grond, g.deuren = [], [(0., 0., 1.6, 0.)]
    return g.klaar()


def schuit4():
    """The tug: red and black, a wheelhouse with windows all round, a fat funnel, tyres everywhere, and a roof from which he sees the whole harbour."""
    L = 15.0
    g = Gebouw("Schuit4", L, B + .6, 1304)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#c8302f", "#22262c", "#3a4048", voorsteven=3.2, hout="#b8bec4")
    loopbrug(g, "#ffffff", 2, "#22262c")
    reling(g, half, L)
    for k in range(9):                                     # a bow full of tyres
        t = PI / 2 + .35 + (PI - .7) * k / 8
        q = Part()
        q.pipe([(.36 * math.cos(a), 0, .36 * math.sin(a)) for a in np.linspace(0, 2 * PI, 17)[:-1]], .14, "rubber", "#1e2026", 8, loop=True)
        x = -L / 2 + .55 + 2.2 * (1 - abs(math.cos(t - PI)) ** .8)
        y = CY + (half(x) + .10) * (1 if t < PI else -1) * (1 if k != 4 else 0)
        if k == 4:
            x = -L / 2 - .12
        n_ = math.atan2(y - CY, x + L / 2 - 2.6)
        p.put(q, [(x, y, -.35)], n_ + PI / 2)
    # the house, and on it the wheelhouse
    X0, X1, Ya, Yb, H = -3.4, 1.9, Y0 + .85, Y1 - 1.2, 2.3
    w, d, mx = X1 - X0, Yb - Ya, (X0 + X1) / 2
    WW = "#f7f5ef"
    q = Part()
    slab(q, w, H, "paint", WW, [gat(-mx - .5, -mx + .5, .10, 2.02, 0)] + [np.array([(u + .34 * math.cos(t), 1.42 + .34 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]) for u in (-1.9, -.6, 2.2)], dik=.16)
    for u in (-1.9, -.6, 2.2):
        q.sweep([(u + .37 * math.cos(t), .02, 1.42 + .37 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], rrect(-.05, .05, -.06, .06, .02, 1), "gloss", GOUD, up=(0, 1, 0), loop=True), ruit(q, u - .34, u + .34, 1.08, 1.76, -.12, "kamer", nr=.3)
    voordeur(q, -mx, 1.0, .10, 2.02, "#c8302f", -.16, licht=False, dubbel=False, trim="#22262c")
    p.put(bak(q), [(mx, Yb, ZD)])
    for (a, b_), yaw, Lw in ((((X0, Ya), (X0, Yb)), PI / 2, d), (((X1, Yb), (X1, Ya)), -PI / 2, d), (((X1, Ya), (X0, Ya)), PI, w)):
        q = Part()
        wn = [0.] if Lw < 4 else [-1.6, 0, 1.6]
        slab(q, Lw, H, "paint", WW, [np.array([(u + .34 * math.cos(t), 1.42 + .34 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]]) for u in wn], dik=.16)
        for u in wn:
            q.sweep([(u + .37 * math.cos(t), .02, 1.42 + .37 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], rrect(-.05, .05, -.06, .06, .02, 1), "gloss", GOUD, up=(0, 1, 0), loop=True), ruit(q, u - .34, u + .34, 1.08, 1.76, -.12, "kamer", nr=.3)
        p.put(bak(q), [((a[0] + b_[0]) / 2, (a[1] + b_[1]) / 2, ZD)], yaw)
    zr = ZD + H + .12
    p.box(X0 - .35, X1 + .35, Ya - .35, Yb + .45, ZD + H, zr, "gloss", "#c8302f", .03)
    p.box(X0 - .02, X1 + .02, Ya - .02, Yb + .02, ZD, ZD + .28, "gloss", "#22262c", .02)
    g.doos(X0, X1, Ya, Yb, ZD + H), g.doos(X0 - .35, X1 + .35, Ya - .35, Yb + .45, zr, zr - .12, True)
    # the wheelhouse: windows that lean out, a wheel, and the man at it
    a0, a1, b0, b1, h = X0 + .2, X0 + 2.7, CY - 1.25, CY + 1.15, 2.25
    q = np.array([(a0, b1), (a1, b1), (a1, b0), (a0, b0)])
    for (u, v), yaw, Lw in (((( a0 + a1) / 2, b1), 0., a1 - a0), ((a1, (b0 + b1) / 2), -PI / 2, b1 - b0), (((a0 + a1) / 2, b0), PI, a1 - a0), ((a0, (b0 + b1) / 2), PI / 2, b1 - b0)):
        q = Part()
        n = 2
        g_ = [(-Lw / 2 + .12 + (Lw - .24) * k / n + .05, -Lw / 2 + .12 + (Lw - .24) * (k + 1) / n - .05) for k in range(n)]
        slab(q, Lw, h, "paint", WW, [gat(s, t, .92, 1.92) for s, t in g_], dik=.10)
        for s, t in g_:
            ruit(q, s, t, .92, 1.92, -.07, "kamer", nr=.3)
            for pts in ([(s, .92), (t, .92)], [(s, 1.92), (t, 1.92)], [(s, .92), (s, 1.92)], [(t, .92), (t, 1.92)]):
                lijn(q, pts, .06, .05, .02, "paint", "#c8302f")
        q.box(-Lw / 2, Lw / 2, .0, .02, .48, .62, "gloss", "#22262c", 0)
        p.put(bak(q), [(u, v, zr)], yaw)
    mens(p, a0 + .8, b1 - .5, zr + .95, rng, True, 1.0, "#2f64c0", "#22262c")
    zt = zr + h
    p.box(a0 - .3, a1 + .3, b0 - .3, b1 + .3, zt, zt + .14, "gloss", "#c8302f", .04)
    g.doos(a0, a1, b0, b1, zt, zr), g.doos(a0 - .3, a1 + .3, b0 - .3, b1 + .3, zt + .14, zt, True)
    for e in (-1, 1):                                      # two brass horns, a search light, the mast with a radar
        q = Part()
        q.lathe([(.05, 0), (.06, .6), (.10, .95), (.22, 1.15), (.19, 1.15), (.05, .85), (0, .8)], "gloss", GOUD, 18)
        p.put(q, [(a0 + 1.1, CY + e * .55, zt + .40)], R=roty(-PI / 2 - .10))
        p.cyl((a0 + .7, CY + e * .55, zt + .14), (a0 + .7, CY + e * .55, zt + .42), .04, "steel", IRON, 7)
    mx_ = a1 - .35
    p.cyl((mx_, CY, zt), (mx_, CY, zt + 2.6), .06, "gloss", "#ffffff", 9), p.box(mx_ - .5, mx_ + .5, CY - .05, CY + .05, zt + 1.5, zt + 1.6, "gloss", "#22262c", .02)
    p.ball((mx_, CY, zt + 2.66), .11, "glow", rgb("#ff5a3a", .9), 12, 8), p.ball((mx_ - .02, CY + .5, zt + 1.0), .09, "glow", rgb("#5aff8a", .7), 10, 7), p.cyl((mx_, CY, zt + 1.0), (mx_, CY + .5, zt + 1.0), .025, "steel", IRON, 6)
    # the funnel behind it, a stair to the roof, the winch with its cable at the stern
    fx = X1 - .75
    p.lathe([(.68, 0), (.66, .5), (.60, 2.3), (.66, 2.4), (.66, 2.6), (.48, 2.6), (.46, 2.2), (0, 2.1)], "gloss", "#22262c", 28, (fx, CY - .05, zr))
    p.lathe([(.655, .70), (.665, .72), (.645, 1.45), (.63, 1.47)], "gloss", "#ffd23f", 28, (fx, CY - .05, zr))
    ster = np.array([((.26 if k % 2 == 0 else .115) * math.sin(k * PI / 5), (.26 if k % 2 == 0 else .115) * math.cos(k * PI / 5)) for k in range(10)])
    for yaw, dy in ((0, 1), (PI, -1)):
        q = Part()
        upright(q, (ster + [0, 1.08])[::-1], (), .68, .03, "gloss", "#c8302f")
        p.put(q, [(fx, CY - .05, zr)], yaw)
    g.doos(fx - .62, fx + .62, CY - .67, CY + .57, zr + 2.6, zr)
    n = 8
    for k in range(n):
        zz, x = ZD + (zr - ZD) * (k + 1) / n, X1 + .50 + .28 * (n - 1 - k)
        p.box(x - .16, x + .16, Ya + .0, Ya + 1.0, zz - .06, zz, "steel", "#8a939b", .01)
        g.doos(x - .16, x + .16, Ya, Ya + 1.0, zz, zz - .28 if zz > 1. else ZD - .05, True)
    for e in (-.04, 1.04):
        p.cyl((X1 + .50 + .28 * n, Ya + e, ZD + .12), (X1 + .34, Ya + e, zr - .06), .04, "gloss", "#ffffff", 7), p.cyl((X1 + .50 + .28 * n - .1, Ya + e, ZD + 1.1), (X1 + .34, Ya + e, zr + .95), .03, "gloss", "#ffffff", 6)
    rl = [(X0 - .3, Yb + .4), (X1 + .3, Yb + .4), (X1 + .3, Ya + 1.1)], [(X0 - .3, Yb + .4), (X0 - .3, Ya - .3), (X1 + .3, Ya - .3)]
    for pts in rl:
        leuning(p, np.array(pts), zr, .85, "#ffffff", False, .55, "gloss")
        for a, b_ in zip(pts[:-1], pts[1:]):
            g.doos(min(a[0], b_[0]) - .05, max(a[0], b_[0]) + .05, min(a[1], b_[1]) - .05, max(a[1], b_[1]) + .05, zr + .9, zr)
    telescoop(p, X1 - .35, Yb - .1, zr, .4, .9)
    wx = L / 2 - 2.0
    q = Part()
    q.cyl((0, -.42, .5), (0, .42, .5), .24, "steel", "#6a727a", 16)
    for k in range(9):
        q.pipe([(.27 * math.cos(t), -.36 + .09 * k, .5 + .27 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]], .045, "fabric", "#d9c59a", 6, loop=True)
    for e in (-.5, .5):
        q.cyl((0, e, .5), (0, e * 1.12, .5), .42, "gloss", "#ffd23f", 20), q.box(-.3, .3, e * 1.0 - .04, e * 1.0 + .04, 0, .5, "gloss", "#22262c", .02)
    p.put(q, [(wx, CY + 1.25, ZD)], .0), g.doos(wx - .45, wx + .45, CY + .65, CY + 1.85, ZD + .95)
    for x, y in ((wx + .7, CY - 1.55), (-L / 2 + 2.0, CY + .6), (-L / 2 + 2.0, CY - .6)):        # bollards
        p.lathe([(.12, 0), (.12, .4), (.19, .44), (.19, .52), (0, .54)], "gloss", "#22262c", 14, (x, y, ZD))
    q = Part()
    q.pipe([((.42 + .012 * t) * math.cos(t), (.42 + .012 * t) * math.sin(t), .05 + .012 * t) for t in np.linspace(0, 6 * PI, 70)], .055, "fabric", "#d9c59a", 6)
    p.put(q, [(-L / 2 + 3.1, CY, ZD)])
    pass
    meeuw(p, a0 + .3, CY - .9, zt + .14, .4), meeuw(p, wx, CY + 1.25, ZD + .95, 1.2)
    g.lamp(0, Yb + .7, ZD + 2.0, 150.), g.lamp(a0 + 1.2, CY, zr + 1.6, 150.)
    g.top = (X1 + .0, float(Ya) + .6, zr, 0.)
    g.grond, g.deuren = [], [(0., 0., 1.6, 0.)]
    return g.klaar()


def pannenkoek(p, x, y, z, r, rng, dik=.30, seed=0):
    """One pancake, a little lopsided, brown on its flat side and pale round its edge."""
    n = 40
    f = lambda t: r * (1 + .025 * math.sin(3 * t + seed) + .018 * math.sin(5 * t + 2 * seed))
    prof = ((.0, dik), (.55, dik), (.90, dik * .98), (.985, dik * .80), (1.0, dik * .5), (.98, dik * .18), (.88, 0))
    T = np.linspace(0, 2 * PI, n + 1)
    P = np.array([[(x + f(t) * u * math.cos(t), y + f(t) * u * math.sin(t), z + h) for t in T] for u, h in prof])
    K = ("#b8702c", "#a8622a", "#c88a44", "#f0cf8a", "#f0cf8a", "#d8a458")
    p.sheet(P, "stuc", np.array([[rgb(tone(K[i], 1 + .08 * math.sin(j * 1.7 + i + seed))) for j in range(n)] for i in range(len(prof) - 1)]))


def schuit5():
    """The pancake barge: a round house with a stack of pancakes for a roof, syrup running down, butter on top, and a kitchen that is open to the quay."""
    L = 16.4
    g = Gebouw("Schuit5", L, B + .6, 1305)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#2f7fa8", "#ffc52e")
    loopbrug(g, "#ffffff", 4, "#2f7fa8")
    reling(g, half, L)
    cx, cy, R, H = -.0, CY - .25, 2.0, 2.35
    N = 16
    col, wit = "#ffe9b8", "#ffffff"
    for k in range(N):                                     # the round house: a door at the gangway, windows, and a counter left and right of it
        a = PI / 2 - k * 2 * PI / N
        b = 2 * R * math.tan(PI / N) + .01
        q = Part()
        if k == 0:
            slab(q, b, H, "stuc", col, [gat(-.36, .36, .02, 2.05)], dik=.14)
        elif k in (2, 3, 13, 14):
            slab(q, b, H, "stuc", col, [gat(-b / 2 + .03, b / 2 - .03, .95, 2.0)], dik=.14)
            q.box(-b / 2 - .04, b / 2 + .04, -.25, .34, .87, .95, "wood", "#c8935a", .015)
            q.box(-b / 2, b / 2, -.9, -.86, .1, 2.2, "glowpaint", rgb("#fff0d0", .28), 0)
        else:
            slab(q, b, H, "stuc", col, [gat(-.27, .27, .85, 2.0, .27)], dik=.14)
            raam(q, -.27, .27, .85, 2.0, -.12, wit, "strak", .27, wit, None, rng, kans=.8)
        q.box(-b / 2, b / 2, .0, .025, .0, .55, "wood", ("#2f7fa8", "#ffffff")[k % 2], .008) if k else None
        p.put(bak(q), [(cx + R * math.cos(a), cy + R * math.sin(a), ZD)], a - PI / 2)
    g.doos(cx - R, cx + R, cy - .85, cy + .85, ZD + H), g.doos(cx - .85, cx + .85, cy - R, cy + R - .9, ZD + H), g.doos(cx - 1.45, cx + 1.45, cy - 1.45, cy + 1.45, ZD + H)
    # the stack: four pancakes, each bigger than a car
    z = ZD + H
    for k, (r, dx, dy) in enumerate(((2.62, .0, .0), (2.48, .08, -.05), (2.52, -.06, .04), (2.34, .03, .05))):
        pannenkoek(p, cx + dx, cy + dy, z, r, rng, .40, k * 1.7)
        z += .38
    st = "#7a3410"                                        # syrup
    n = 48
    lop = [max(0., math.sin(k * 1.9) * .7 + math.sin(k * .83) * .5) for k in range(n)]
    P = []
    for u in (0, .5, .9):
        P.append([(cx + 2.1 * u * math.cos(t), cy + 2.1 * u * math.sin(t), z + .05 - .03 * u) for t in np.linspace(0, 2 * PI, n + 1)])
    for h in (0, .33, .66, 1.):
        P.append([(cx + (2.42 + .22 * math.sin(h * PI) * .3) * math.cos(t) * (1.0 if lop[k % n] > .1 or h == 0 else .985), cy + 2.42 * math.sin(t), z - .06 - h * (.12 + 1.05 * lop[k % n])) for k, t in enumerate(np.linspace(0, 2 * PI, n + 1))])
    p.sheet(np.array(P), "gloss", st, None, two=True)
    q = Part()
    q.box(-.55, .55, -.45, .45, 0, .38, "gloss", "#ffe87a", .09)
    p.put(q, [(cx + .1, cy, z + .03)], .45)
    ell(p, (cx + .15, cy + .05, z + .74), (.36, .36, .42), "#e8262f", "gloss", 20, 12)                       # a strawberry
    for k in range(6):
        a = k * PI / 3
        ell(p, (cx + .15 + .17 * math.cos(a), cy + .05 + .17 * math.sin(a), z + 1.12), (.17, .07, .02), "#3f9a3a", "leaf", 9, 4, R=rotz(a) @ roty(.35))
    for k in range(26):
        a, h = k * 2.4, .45 + .55 * ((k * 7) % 11) / 11
        r = .365 * math.sqrt(max(0., 1 - ((h - .74) / .42) ** 2))
        p.ball((cx + .15 + r * math.cos(a), cy + .05 + r * math.sin(a), z + h), .018, "gloss", "#ffe27a", 5, 4)
    g.doos(cx - 1.75, cx + 1.75, cy - 1.75, cy + 1.75, z, ZD + H, True), g.doos(cx - 2.45, cx + 2.45, cy - .95, cy + .95, z - .1, ZD + H, True), g.doos(cx - .95, cx + .95, cy - 2.45, cy + 2.45, z - .1, ZD + H, True)
    g.doos(cx - .5, cx + .7, cy - .5, cy + .5, z + .95, z)
    # the cook at the counter, a frying pan with a pancake in the air
    mens(p, cx + 1.05, cy + 1.05, ZD + .98, rng, True, 1.0, "#ffffff", "#ffffff"), mens(p, cx - 1.15, cy + 1.0, ZD + .98, rng, False, 1.0, "#2f9f6a", "#ffffff")
    for s in (-1, 1):
        x, y = cx + s * 1.75, cy + 1.62
        p.lathe([(.0, 0), (.26, 0), (.31, .07), (.29, .07), (.24, .02), (0, .02)], "steel", "#33383f", 20, (x, y, ZD + 1.0)), p.cyl((x + s * .28, y, ZD + 1.05), (x + s * .72, y + .1, ZD + 1.12), .025, "wood", "#3a2517", 7)
        for k in range(4 if s < 0 else 1):
            p.lathe([(0, .0), (.22, 0), (.235, .02), (.22, .04), (0, .04)], "stuc", "#d89a4a", 18, (x, y, ZD + 1.02 + .042 * k + (.55 if s > 0 else 0)))
    # sign: a plate, a knife and a fork high on a pole
    px = -5.0
    p.cyl((px, CY - .9, ZD), (px, CY - .9, ZD + 4.6), .07, "gloss", "#ffffff", 10), g.doos(px - .15, px + .15, CY - 1.05, CY - .75, ZD + 4.2)
    q = Part()
    upright(q, circle(0, 0, .95, 40), (), .07, .14, "gloss", "#ffffff"), upright(q, circle(0, 0, .70, 36), (), .085, .17, "gloss", "#ffc52e"), upright(q, circle(0, 0, .60, 36), (), .10, .20, "stuc", "#d89a4a")
    for s in (-1, 1):
        q.box(s * 1.28 - .06, s * 1.28 + .06, -.05, .05, -.85, .05, "gloss", "#dfe5ea", .02)
    q.box(1.17, 1.39, -.045, .045, .05, .85, "gloss", "#dfe5ea", .04), q.box(-1.42, -1.14, -.045, .045, .05, .25, "gloss", "#dfe5ea", .02)
    for u in (-1.39, -1.28, -1.17):
        q.box(u - .03, u + .03, -.04, .04, .2, .82, "gloss", "#dfe5ea", .01)
    p.put(q, [(px, CY - .9, ZD + 4.9)])
    # tables with parasols on both ends; the game puts two puddings between them to jump on
    for x, y, c in ((-6.0, CY + .9, "#e8362f"), (5.7, CY + 1.2, "#2f9f6a")):
        p.lathe([(.42, .72), (.44, .74), (.42, .78), (0, .78)], "wood", "#c8935a", 20, (x, y, ZD)), p.cyl((x, y, ZD), (x, y, ZD + 2.35), .035, "gloss", "#ffffff", 8)
        A = np.linspace(0, 2 * PI, 17)
        p.sheet(np.array([[(x + r * math.cos(a), y + r * math.sin(a), ZD + zz) for a in A] for r, zz in ((1.15, 1.95), (.65, 2.22), (.03, 2.40))]), "fabric", np.array([[rgb("#fff6e2" if j % 4 < 2 else c) for j in range(16)] for i in range(2)]), None, two=True)
        for a in (.3, 2.4, 4.4):
            zitkussen(p, x + .78 * math.cos(a), y + .78 * math.sin(a), ZD, ("#ffc52e", "#ff6f91", "#4fb8d8")[int(a)% 3], .24)
        g.doos(x - .3, x + .3, y - .3, y + .3, ZD + .78)
        p.lathe([(0, 0), (.15, 0), (.17, .015), (0, .015)], "gloss", "#ffffff", 16, (x + .16, y + .1, ZD + .78)), p.lathe([(0, 0), (.11, 0), (.11, .05), (0, .05)], "stuc", "#d89a4a", 14, (x + .16, y + .1, ZD + .795))
    garland(p, (px, CY - .9, ZD + 3.6), (cx - 2.5, cy, ZD + H + .9), .3, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05), garland(p, (cx + 2.5, cy, ZD + H + .9), (5.7, CY + 1.2, ZD + 2.4), .3, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    meeuw(p, cx - 1.4, cy + .9, z, .8)
    g.lamp(cx, cy + R + .7, ZD + 2.0, 200.), g.lamp(cx - 5.2, CY, ZD + 1.9, 110.)
    g.grond, g.deuren = [], [(0., 0., 1.2, 0.)]
    return g.klaar()


def schuit6():
    """The garden barge: grass, a pond, two sheep and a big tree with a hut in it; from the hut a slide goes down into the water."""
    L = 17.2
    g = Gebouw("Schuit6", L, B + .6, 1306)
    g.voet = None
    p, rng = g.p, g.rng
    half = romp(g, L, "#5a8a3a", "#c8935a", "#4a3626")
    loopbrug(g, "#c8935a", 5, "#8a5a34")
    gx = -4.1                                             # the tree
    reling(g, half, L, ((-1.9, .4, -1),), "#c8935a")
    xs = np.linspace(-L / 2 + .5, L / 2 - 1.5, 33)
    o = np.array([(x, CY + half(x) - .28) for x in xs] + [(x, CY - half(x) + .28) for x in xs[::-1]])
    o = np.array([(x, min(y, Y1 - .45)) for x, y in o])
    if np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) < 0:
        o = o[::-1]
    p.plate(o, (), ZD + .10, .10, "turf", "#7ab648")
    g.doos(-L / 2 + 1.2, L / 2 - 1.5, Y0 + .35, Y1 - .45, ZD + .10, ZD - .2, True)
    groen(p, (-L / 2 + 1.4, Y0 + .4, ZD + .08), (L / 2 - 1.7, Y1 - .55, ZD + .20), 620, rng, .11, ("#5c9a38", "#79b548", "#8fc85a"))
    bloesem(p, (-L / 2 + 1.4, Y0 + .4, ZD + .14), (L / 2 - 1.7, Y1 - .55, ZD + .24), 80, rng, ("#ffffff", "#ffd23f", "#ff8fc0"), .9)
    # stepping stones from the gangway to the tree and to the stern
    for k, (x, y) in enumerate(((-.2, Y1 - .85), (-1.0, Y1 - 1.35), (-1.8, Y1 - 1.7), (1.0, Y1 - 1.3), (2.0, Y1 - 1.6), (3.1, Y1 - 1.9), (4.3, CY + .3), (5.5, CY))):
        ell(p, (x, y, ZD + .10), (.34 + .03 * (k % 2), .28, .035), tone("#c8c0b0", 1 + .05 * (k % 3)), "stone", 14, 5)
    # the tree: a trunk with roots, big boughs, a crown in clouds
    ty = CY - .35
    p.lathe([(.85, -.02), (.52, .35), (.40, 1.1), (.36, 2.4), (.34, 3.6), (.22, 4.6), (0, 4.9)], "bark", "#7a5636", 16, (gx, ty, ZD + .08))
    for a in np.arange(6) * PI / 3 + .3:
        p.pipe(curve([(gx + .30 * math.cos(a), ty + .30 * math.sin(a), ZD + .5), (gx + .72 * math.cos(a), ty + .72 * math.sin(a), ZD + .18), (gx + 1.15 * math.cos(a), ty + 1.15 * math.sin(a), ZD + .06)], 6), .12, "bark", "#7a5636", 8)
    for a, r, zz in ((.4, 1.7, 5.3), (1.9, 1.5, 5.7), (3.3, 1.8, 5.2), (4.9, 1.5, 5.6)):
        p.pipe(curve([(gx, ty, ZD + 3.5), (gx + r * .5 * math.cos(a), ty + r * .5 * math.sin(a), ZD + 4.6), (gx + r * math.cos(a), ty + r * math.sin(a), ZD + zz)], 7), .13, "bark", "#7a5636", 8)
        groen(p, (gx + r * math.cos(a) - 1.15, ty + r * math.sin(a) - 1.05, ZD + zz - .35), (gx + r * math.cos(a) + 1.15, ty + r * math.sin(a) + 1.05, ZD + zz + 1.15), 620, rng, .26)
        bloesem(p, (gx + r * math.cos(a) - 1.2, ty + r * math.sin(a) - 1.1, ZD + zz - .3), (gx + r * math.cos(a) + 1.2, ty + r * math.sin(a) + 1.1, ZD + zz + 1.2), 60, rng, ("#ffffff", "#ffd8e8"), 1.5)
    groen(p, (gx - 1.3, ty - 1.2, ZD + 5.7), (gx + 1.3, ty + 1.2, ZD + 7.3), 760, rng, .28)
    g.doos(gx - .42, gx + .42, ty - .42, ty + .42, ZD + 5.0)
    # the hut: a round floor at 2.9 m with a railing and half a roof
    zh, Rh = ZD + 2.9, 1.75
    p.plate(circle(gx, ty, Rh, 28), (), zh, .14, "wood", "#c8935a")
    for k in range(13):
        y = ty - Rh + 2 * Rh * (k + .5) / 13
        e = math.sqrt(max(0, Rh ** 2 - (y - ty) ** 2)) - .03
        p.box(gx - e, gx + e, y - .008, y + .008, zh, zh + .004, "wood", "#7a5434", 0)
    g.doos(gx - Rh * .92, gx + Rh * .92, ty - Rh * .40, ty + Rh * .40, zh, zh - .2, True), g.doos(gx - Rh * .40, gx + Rh * .40, ty - Rh * .92, ty + Rh * .92, zh, zh - .2, True), g.doos(gx - Rh * .71, gx + Rh * .71, ty - Rh * .71, ty + Rh * .71, zh, zh - .2, True)
    for k in range(8):
        a = k * PI / 4 + .2
        p.cyl((gx + .3 * math.cos(a), ty + .3 * math.sin(a), zh - 1.1), (gx + 1.45 * math.cos(a), ty + 1.45 * math.sin(a), zh - .14), .06, "bark", "#8a6442", 7)
    trap_a, glij_a = PI * .5 - .15, -.62                    # where the stairs come up, and where the slide begins
    T = [t for t in np.linspace(0, 2 * PI, 41)]
    rij = []
    for t in T + [None]:
        vrij = t is not None and all(abs((t - q + PI) % (2 * PI) - PI) > b for q, b in ((trap_a, .42), (glij_a, .40)))
        if vrij:
            rij.append((gx + (Rh - .07) * math.cos(t), ty + (Rh - .07) * math.sin(t)))
            continue
        if len(rij) > 1:
            p.pipe([(x, y, zh + .82) for x, y in rij], .04, "wood", "#a8703c", 7), p.pipe([(x, y, zh + .42) for x, y in rij], .025, "fabric", "#d9c59a", 6)
            for x, y in rij[::3] + [rij[-1]]:
                p.cyl((x, y, zh), (x, y, zh + .82), .045, "bark", "#8a6442", 7)
            for a, b in zip(rij[:-1:2], rij[2::2] + ([rij[-1]] if len(rij) % 2 == 0 else [])):
                g.doos(min(a[0], b[0]) - .05, max(a[0], b[0]) + .05, min(a[1], b[1]) - .05, max(a[1], b[1]) + .05, zh + .8, zh)
        rij = []
    for a, h in ((2.5, 1.95), (3.9, 1.95), (PI * 1.02 + .0, 1.95)):
        p.cyl((gx + 1.55 * math.cos(a), ty + 1.55 * math.sin(a), zh), (gx + 1.55 * math.cos(a), ty + 1.55 * math.sin(a), zh + h), .055, "bark", "#8a6442", 7)
    A = np.linspace(2.1, 4.4, 15)                          # half a roof of cloth in stripes
    p.sheet(np.array([[(gx + r * math.cos(a), ty + r * math.sin(a), zh + zz) for a in A] for r, zz in ((1.85, 1.80), (1.0, 2.15), (.36, 2.5))]), "fabric", np.array([[rgb("#fff6e2" if j % 2 else "#e8362f") for j in range(14)] for i in range(2)]), None, two=True)
    zitkussen(p, gx - 1.0, ty - .4, zh, "#ffc52e", .28), zitkussen(p, gx - .75, ty + .75, zh, "#4fb8d8", .28), lampion(p, gx - 1.1, ty + .1, zh + 1.75, "#ffcf7a", .15, .15)
    # the stairs: from the gangway side up to the floor
    n = 9
    sx, sy = gx + Rh * math.cos(trap_a), ty + Rh * math.sin(trap_a)
    for k in range(n):
        zz, x = ZD + .10 + (zh - ZD - .10) * (k + 1) / n, sx - .35 + .30 * (n - 1 - k)
        y0, y1 = sy - .15, sy + .70
        p.box(x - .17, x + .17, y0, y1, zz - .07, zz, "wood", HOUT[k % 4], .012)
        g.doos(x - .17, x + .17, y0 - (.35 if k > n - 3 else 0), y1, zz, zz - .28 if zz > 1. else ZD, True)
    for e in (-.17, .72):
        p.cyl((sx - .35 + .30 * n, sy + e, ZD + .20), (sx - .45, sy + e, zh - .06), .05, "bark", "#8a6442", 7)
    p.cyl((sx - .35 + .30 * n - .1, sy + .72, ZD + 1.2), (sx - .45, sy + .72, zh + .95), .035, "wood", "#a8703c", 7)
    # the slide: along the far side of the deck and over the edge
    s0 = np.array([gx + (Rh - .25) * math.cos(glij_a), ty + (Rh - .25) * math.sin(glij_a), zh + .06])
    l = np.array(curve([tuple(s0), (s0[0] + .7, s0[1] - .45, zh - .15), (gx + 2.75, Y0 + .72, zh - .95), (gx + 3.6, Y0 - .25, zh - 1.85), (gx + 4.2, Y0 - 1.35, zh - 2.9), (gx + 4.7, Y0 - 2.3, ZD - 1.62), (gx + 5.0, Y0 - 2.95, ZD - 1.78)], 11))
    goot(p, l, .56, "#ffc52e", "#e8362f")
    glij(g, l, 20)
    for (x, y, z) in (l[len(l) // 3], l[len(l) // 2]):
        p.cyl((x, max(y, Y0 + .25), ZD), (x, y, z - .02), .07, "gloss", "#e8362f", 8)
    p.cyl((l[-9][0], Y0 + .1, -1.7), (l[-9][0], l[-9][1], l[-9][2] - .04), .06, "gloss", "#e8362f", 8)
    # a pond with ducks, two sheep, a row of kitchen garden, a hammock between posts
    px, py = 2.9, Y0 + 1.35
    ell(p, (px, py, ZD + .12), (1.15, .78, .02), "#4fb8d8", "gloss", 30, 4)
    for k in range(15):
        a = k * 2 * PI / 15
        ell(p, (px + 1.2 * math.cos(a), py + .83 * math.sin(a), ZD + .13), (.19, .15, .09), tone("#b8b2a6", 1 + .10 * math.sin(k * 2.3)), "stone", 10, 6)
    q = eend_(1.)
    for x, y, a, s in ((px - .3, py + .1, .6, 1.3), (px + .3, py - .1, 1.0, .75), (px + .6, py + .2, 1.2, .7)):
        p.put(q, [(x, y, ZD + .12)], a, s)
    schaap(p, 4.7, CY + 1.0, ZD + .10, 2.6, .8), schaap(p, -6.6, CY + .7, ZD + .10, .5, .6)
    g.doos(4.3, 5.1, CY + .6, CY + 1.4, ZD + .8), g.doos(-6.9, -6.3, CY + .45, CY + .95, ZD + .6)
    for k in range(4):
        x = 4.7 + .42 * k
        p.box(x - .16, x + .16, Y0 + .75, Y0 + 1.75, ZD + .10, ZD + .20, "bark", "#5a3d28", .02)
        for j in range(4):
            y = Y0 + .9 + .23 * j
            if k == 0:
                ell(p, (x, y, ZD + .26), (.10, .10, .08), "#7ac05a", "leaf", 10, 6)
            elif k == 1:
                p.lathe([(.0, -.06), (.05, .02), (0, .03)], "gloss", "#ff7a1e", 8, (x, y, ZD + .20)), groen(p, (x - .05, y - .05, ZD + .22), (x + .05, y + .05, ZD + .38), 6, rng, .09)
            elif k == 2:
                ell(p, (x, y, ZD + .26), (.12, .12, .09), "#ff8a1e", "gloss", 12, 7)
            else:
                p.cyl((x, y, ZD + .1), (x, y, ZD + .85), .012, "wood", "#c8935a", 5), p.ball((x + .03, y, ZD + .6), .05, "gloss", "#e8262f", 8, 6), p.ball((x - .03, y + .03, ZD + .42), .05, "gloss", "#e8262f", 8, 6)
    paal(p, 1.7, Y0 + .7, ZD, ZD + 1.9, .07)
    vlaggetje(p, -L / 2 + 1.0, CY, ZD, 3.6, ("#5a8a3a", "#ffffff", "#ffc52e"), 1.1)
    garland(p, (gx + 1.6, ty + .8, ZD + 4.6), (L / 2 - 1.4, CY, ZD + 2.6), .7, .5, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .06), p.cyl((L / 2 - 1.4, CY - .9, ZD), (L / 2 - 1.4, CY, ZD + 2.6), .05, "bark", "#8a6442", 7)
    g.lamp(gx + .5, ty + 1.0, zh + 1.5, 150.), g.lamp(3.0, CY, ZD + 1.9, 130.)
    g.top = (gx + .9, float(ty) + .7, zh, 0.)
    g.grond, g.deuren = [], [(0., 0., 1.6, 0.)]
    return g.klaar()


def lijst():
    return [("Schuit1", schuit1), ("Schuit2", schuit2), ("Schuit3", schuit3), ("Schuit4", schuit4), ("Schuit5", schuit5), ("Schuit6", schuit6)]
