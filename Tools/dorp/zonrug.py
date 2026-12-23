"""The backs of the houses round the square of Zonnedorp, the side he drives past: what hangs on them, stands before them and is painted on them. One piece for
each of the six kinds of house (Tools/gevel/berg.py, flank()), made to fit round its own windows. Seen from behind the house: x to the right, y towards whoever
looks, the wall is y = 0. The game puts it 8.4 m behind the front of its house (plan.json)."""
from basis import *
from berg import bougain, pergola, dorpje
from flank import Verf
from kust import TURK, KORAAL, GEEL_, WIT
import lijnen

CREM = "#f3ead6"
RAAM = .5                                                   # half a window; it stands from .9 to 2.3 m above its floor


def ramen(w, h, lagen):
    """(x, floor) of every window at the back: the same sum as flank()."""
    n = max(2, int(w / 2.6))
    return [(-w / 2 + (i + .5) * w / n, k * h / lagen, k) for k in range(lagen) for i in range(n)]


def luiken(p, l, col, b=.40):
    for x, z in l:
        luik(p, x - RAAM, x + RAAM, z + .88, z + 2.32, col, b)


def bakken(p, l, rng, col="#c8643a"):
    for k, (x, z) in enumerate(l):
        bloembak(p, x - .56, x + .56, .06, .27, z + .62, .20, rng, col, COLS[k % 4], 1.1)


def was(p, x0, x1, z, y, wat):
    """A line with the wash on two brackets; wat(q) hangs it up round x = 0. Cloth has two sides here."""
    q = Part()
    wat(q)
    L = (x1 - x0) / 2
    for P, T, N, U, C in q.mats.pop("doek", []):
        n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
        N = np.repeat((n / np.linalg.norm(n, axis=1)[:, None].clip(1e-9))[:, None], 3, 1)
        q.add("fabric", P, T, N, U, C)
        q.add("fabric", P, T[:, ::-1], -N, U if U is None or U.ndim < 3 else U[:, ::-1], C if C.ndim < 3 else C[:, ::-1])
    q.pipe([(x, 0, lijnen.hoogte(x)) for x in np.linspace(-L, L, 17)], .012, "fabric", "#e6dcc4", 5)
    e = lijnen.hoogte(L)
    p.put(q, [((x0 + x1) / 2, y, z - e)])
    for x in (x0, x1):
        p.box(x - .02, x + .02, -.02, y + .05, z - .03, z + .02, "paint", IRON, .006)
        p.pipe([(x, .02, z - .34), (x, y * .8, z - .03)], .014, "paint", IRON, 6)


def scherm(p, x0, x1, z, uit, kl):
    """A striped awning on two arms."""
    n = max(4, int(round((x1 - x0) / .24)))
    b, zak = (x1 - x0) / n, uit * .42
    for k in range(n):
        x = x0 + b * (k + .5)
        p.prism([(x - b / 2, .02), (x + b / 2, .02), (x + b / 2, .05), (x - b / 2, .05)], z - .02, z + .03, "fabric", kl[k % 2])
        p.sweep([(x, .02, z), (x, uit, z - zak)], rect(-b / 2, b / 2, -.012, .012), "fabric", kl[k % 2], up=(0, 0, 1))
        p.box(x - b / 2, x + b / 2, uit - .012, uit + .012, z - zak - .20, z - zak + .01, "fabric", kl[k % 2], 0)
    for x in (x0 + .05, x1 - .05):
        p.pipe([(x, .02, z - zak - .30), (x, uit - .03, z - zak - .02)], .016, "paint", WIT, 6)


def balkon_(g, x0, x1, z, uit, rng, col=IRON, bak=True):
    """A small balcony of stone with an iron railing. It carries whoever lands on it."""
    p = g.p
    p.box(x0, x1, -.05, uit, z - .16, z, "stone", CREM, .02)
    p.box(x0 - .04, x1 + .04, uit - .10, uit + .04, z - .10, z - .02, "stone", WIT, .01)
    for x in (x0 + .25, x1 - .25):
        p.sweep(curve([(x, .02, z - .80), (x, .20, z - .68), (x, uit * .75, z - .17)], 8), rrect(-.06, .06, -.08, .08, .02, 1), "stone", CREM)
    hek(p, x0 + .04, x1 - .04, uit - .05, z, .95, col, sides=uit - .07)
    if bak:
        bloembak(p, x0 + .15, x1 - .15, uit, uit + .20, z + .55, .20, rng, "#c8643a", COLS[rng.integers(0, 4)], 1.2)
    g.doos(x0, x1, 0, uit, z, z - .16, True), g.doos(x0, x1, uit - .09, uit, z + .95, z)
    for a, b in ((x0, x0 + .09), (x1 - .09, x1)):
        g.doos(a, b, 0, uit, z + .95, z)


def luikdeur(p, x, z, col, b=1.10, h=2.15):
    """Louvre doors to a balcony, shut against the sun."""
    p.box(x - b / 2 - .09, x + b / 2 + .09, .0, .035, z, z + h + .10, "paint", WIT, .01)
    for s in (-1, 1):
        a, c = sorted((x + s * .012, x + s * b / 2))
        p.box(a, c, .03, .075, z + .03, z + h, "paint", col, .01)
        zz = np.arange(z + .16, z + h - .12, .085)
        zz = zz[np.abs(zz - z - h * .45) > .09]
        p.boxes(np.column_stack([np.full(len(zz), a + .07), np.full(len(zz), c - .07), np.full(len(zz), .07), np.full(len(zz), .092), zz, zz + .05]), "paint", tone(col, 1.22), 0)
    p.ball((x + .07, .10, z + h * .45), .03, "gloss", GOLD, 8, 6)


def potten(g, x, y, rng, n=3, kl=("#c8643a", "#2fa7b0", "#f2c23a", "#e8e0cc")):
    """A few pots close together."""
    for k in range(n):
        r = .17 + .05 * ((k * 5 + 1) % 3)
        dorpje(g.p, x + (k - (n - 1) / 2) * .48, y + .10 * (k % 2), 0, rng, kl[k % len(kl)], r, .75 + .22 * ((k * 3) % 3))
    g.doos(x - n * .24, x + n * .24, y - .20, y + .32, .42)


def citroen(g, x, y, rng, kl=TURK):
    """A lemon tree in a tub."""
    p = g.p
    p.lathe([(0, 0), (.26, 0), (.34, .50), (.38, .50), (.38, .58), (.31, .58), (0, .52)], "gloss", kl, 18, (x, y, 0))
    boompje(p, x, y, .5, .52, 1.05, rng, ("#2f6f2c", "#4c8f38", "#6fae48"), .045)
    for k in range(16):
        a, u = rng.uniform(0, 2 * PI), rng.uniform(-.25, 1.)
        r = .56 * math.sqrt(max(0., 1. - (u * .75) ** 2))
        c = (x + r * math.cos(a), y + r * math.sin(a), 1.95 + .55 * u)
        p.lathe([(0, -.075), (.045, -.045), (.055, 0), (.045, .045), (0, .075)], "gloss", "#ffd92e", 8, c)
    g.doos(x - .36, x + .36, y - .36, y + .36, .58), g.doos(x - .07, x + .07, y - .07, y + .07, 1.7)


def zitbank(g, x, y, col, b=1.6):
    bank(g.p, x, y, 0, 0., col, b)
    g.doos(x - b / 2, x + b / 2, y - .26, y + .22, .47, 0, True), g.doos(x - b / 2, x + b / 2, y - .30, y - .22, .92)


def knip(l, x0, x1, z0, z1):
    """A shape cut off at the edges of the wall."""
    for as_, grens, teken in ((0, x0, 1), (0, x1, -1), (1, z0, 1), (1, z1, -1)):
        uit = []
        for a, b in zip(l, l[1:] + l[:1]):
            da, db = teken * (a[as_] - grens), teken * (b[as_] - grens)
            if da >= 0:
                uit.append(a)
            if (da >= 0) != (db >= 0):
                t = da / (da - db)
                uit.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
        l = uit
        if len(l) < 3:
            return []
    return l


def lachzon(v, x, z, r):
    """The face of the sun."""
    v.rond(x, z, r * 1.08, "#f28a1e", None, 40), v.rond(x, z, r, "#ffd23a", None, 40), v.rond(x - r * .10, z + r * .12, r * .80, "#ffe06a", None, 36)
    for s in (-1, 1):
        v.rond(x + s * r * .58, z - r * .20, r * .17, "#ff9a5a")
        v.oog(x + s * r * .33, z + r * .20, r * .17, (.10, .05))
        v.lijn([(x + s * r * .20, z + r * .50), (x + s * r * .36, z + r * .57), (x + s * r * .52, z + r * .48)], r * .07, "#c8641a")
    v.lijn([(x - r * .50, z - r * .22), (x - r * .26, z - r * .50), (x, z - r * .58), (x + r * .26, z - r * .50), (x + r * .50, z - r * .22)], r * .10, "#a8401a")


# ------------------------------------------------------------------ the six
def zonrug1():
    """Berg1, 5.6 wide, two storeys: a stair of pots, the wash, a bougainvillea up the corner."""
    g = Huis("Zonrug1", 5.6, 1.2, 5301)
    p, rng = g.p, g.rng
    l = [(x, z) for x, z, k in ramen(5.6, 6.5, 2)]
    luiken(p, l, TURK), bakken(p, l[2:], rng)
    for k in range(3):
        p.box(-.66, .66, .04, .94 - .30 * k, .25 * k, .25 * (k + 1) - .03, "wood", tone("#c89a62", 1. - .06 * k), .012)
        g.doos(-.66, .66, .04, .94 - .30 * k, .25 * (k + 1) - .03, .25 * k, True)
    for k, (x, y, z) in enumerate(((-.42, .80, .22), (.02, .82, .22), (.44, .78, .22), (-.28, .50, .47), (.26, .50, .47), (-.40, .20, .72), (.05, .20, .72), (.44, .20, .72))):
        dorpje(p, x, y, z, rng, ("#c8643a", TURK, "#ffffff", GEEL_, KORAAL)[k % 5], .115 + .02 * (k % 2), .40 + .12 * (k % 3))
    was(p, -2.45, 2.0, 3.98, .55, lambda q: (lijnen.laken(q, -2.05, 1.15, .95, "#ffffff"), lijnen.hemd(q, -.72, .95, "#e8452e", nr="7"), lijnen.hemd(q, .02, .62, "#3f8fd8"),
                                             lijnen.jurk(q, .55, .85, "#ffcf3a", "#ffffff"), lijnen.sok(q, 1.32, .8, ("#4fb06a", "#ffffff")), lijnen.sok(q, 1.50, .8, ("#4fb06a", "#ffffff"))))
    bougain(p, 2.34, 0, 6.05, rng, 2.1, -1)
    g.doos(2.22, 2.46, 0, .22, 2.2)
    return g.klaar()


def zonrug2():
    """Berg2, 6.4 wide, three storeys: a balcony between and before the windows of the first floor under a striped awning, lemon trees and a bench."""
    g = Huis("Zonrug2", 6.4, 1.3, 5302)
    p, rng = g.p, g.rng
    r = ramen(6.4, 9.55, 3)
    sh = 9.55 / 3
    luiken(p, [(x, z) for x, z, k in r], "#e0703a"), bakken(p, [(x, z) for x, z, k in r if k == 2], rng, "#ffffff")
    balkon_(g, -2.75, 2.75, sh + .06, 1.05, rng)
    luikdeur(p, 0, sh + .06, "#e0703a")
    scherm(p, -1.05, 1.05, sh + 2.95, 1.0, (GEEL_, "#ffffff"))
    dorpje(p, -2.35, .55, sh + .06, rng, TURK, .20, 1.0), dorpje(p, 2.38, .50, sh + .06, rng, "#ffffff", .18, .8)
    p.put(chair(TURK), [(1.75, .50, sh + .06)], .5)
    citroen(g, -2.75, .55, rng), citroen(g, 2.75, .55, rng, KORAAL)
    zitbank(g, 0, .42, "#3f8fb0")
    return g.klaar()


def zonrug3():
    """Berg3, 7.2 wide, two storeys and a terrace: one big sun over the whole wall, the windows stand in its rays."""
    g = Huis("Zonrug3", 7.2, 1.2, 5303)
    p, rng = g.p, g.rng
    l = [(x, z) for x, z, k in ramen(7.2, 6.5, 2)]
    v, n, Z = Verf(p), 18, 3.22
    vakken = [(-3.5, 3.5, a, b) for a, b in ((.06, .88), (2.32, 4.13), (5.57, 6.38))] + [(a, b, *z) for z in ((.88, 2.32), (4.13, 5.57)) for a, b in ((-3.5, -2.32), (-1.28, 1.28), (2.32, 3.5))]
    for k in range(n):
        a, b = 2 * PI * (k + .5) / n, PI / n * (.56 if k % 2 else .40)
        straal = [(1.34 * math.cos(a - b), Z + 1.34 * math.sin(a - b)), (6. * math.cos(a - b), Z + 6. * math.sin(a - b)), (6. * math.cos(a + b), Z + 6. * math.sin(a + b)), (1.34 * math.cos(a + b), Z + 1.34 * math.sin(a + b))]
        for vak in vakken:                                  # the glass lies deeper than the paint: a ray stops at a window and goes on behind it
            s = knip(straal, *vak)
            if s:
                v.vlak(s, ("#ffc93a", "#ff9f4a")[k % 2], False)
    lachzon(v, 0, Z, 1.12)
    luiken(p, l, "#2f7fb0", .34), bakken(p, l[2:], rng, "#ffffff")
    zitbank(g, 0, .42, "#2f7fb0"), potten(g, -1.75, .32, rng), potten(g, 1.80, .32, rng)
    return g.klaar()


def zonrug4():
    """Berg4, 5.2 wide, four storeys: a sunflower as tall as the house, painted; somebody waters its foot with a real can."""
    g = Huis("Zonrug4", 5.2, 1.2, 5304)
    p, rng = g.p, g.rng
    l = [(x, z) for x, z, k in ramen(5.2, 12.6, 4)]
    v, sh, B = Verf(p), 12.6 / 4, 3 * 12.6 / 4 + .02
    v.lijn([(.0, .02), (.10, 2.0), (-.12, 4.6), (.10, 7.0), (.0, B)], .26, "#3f8a3a"), v.lijn([(-.05, .02), (.05, 2.0), (-.17, 4.6), (.05, 7.0), (-.05, B)], .08, "#7cbf4a")
    for z, s, m in ((2.95, 1, 1.0), (3.35, -1, .9), (6.05, -1, 1.0), (6.50, 1, .9)):        # a leaf in every band between the windows
        v.vlak([(0, z), (s * .7 * m, z + .52), (s * 1.6 * m, z + .50), (s * 2.25 * m, z + .05), (s * 1.5 * m, z - .22), (s * .6 * m, z - .20)], "#4f9f42")
        v.lijn([(0, z), (s * 1.1 * m, z + .16), (s * 2.1 * m, z + .06)], .05, "#2f6f2c", True, True)
    for ring, (nn, r0, kl) in enumerate(((16, 1.42, "#f29a1e"), (16, 1.26, "#ffcf2e"))):
        for k in range(nn):
            a = 2 * PI * (k + .5 * ring) / nn
            c, s = math.cos(a), math.sin(a) * .62                                        # lower than wide: it fits between two rows of windows
            t = (-math.sin(a), math.cos(a) * .62)
            v.vlak([(.5 * c, B + .5 * s), (.95 * c * r0 / 1.3 + .17 * t[0], B + .95 * s * r0 / 1.3 + .17 * t[1]), (r0 * c, B + r0 * s), (.95 * c * r0 / 1.3 - .17 * t[0], B + .95 * s * r0 / 1.3 - .17 * t[1])], kl)
    v.rond(0, B, .74, "#7a4424", .50, 32), v.rond(0, B, .60, "#965a30", .40, 30)
    for s in (-1, 1):
        v.oog(s * .22, B + .08, .11, (.0, -.3))
    v.lijn([(-.26, B - .14), (0, B - .25), (.26, B - .14)], .06, "#ffe6c0")
    for x, z, e in ((-.42, 5.05, .3), (.40, 8.3, -.4)):                                        # two ladybirds climb it
        v.rond(x, z, .17, "#e8352a", .13, 20, e), v.rond(x + .17 * math.cos(e), z + .17 * math.sin(e), .07, "#1c1c20"), v.rond(x - .03, z + .04, .035, "#1c1c20", None, 10), v.rond(x - .02, z - .05, .035, "#1c1c20", None, 10)
    for x, z in ((-1.9, 9.35), (1.95, 9.75)):                                                  # bees on their way
        v.rond(x, z, .15, "#ffcf2e", .11, 18), v.lijn([(x - .03, z - .10), (x - .03, z + .10)], .05, "#1c1c20", False), v.rond(x - .02, z + .15, .09, "#dff2ff", .07, 14, .6), v.rond(x + .10, z + .13, .08, "#dff2ff", .06, 14, -.4)
    bakken(p, l[2:], rng, "#3f8a3a")
    # the can on a stool, tipped towards the foot of the painting
    q = Part()
    q.lathe([(0, 0), (.17, 0), (.17, .30), (.14, .34), (.13, .34), (.13, .30), (0, .30)], "gloss", "#e8452e", 20)
    q.pipe([(-.16, 0, .06), (-.34, 0, .20), (-.46, 0, .40)], .026, "gloss", "#e8452e", 8), q.cyl((-.45, 0, .38), (-.51, 0, .47), .03, "gloss", "#ffcf2e", 14, .075)
    q.pipe([(.14, 0, .06), (.30, 0, .12), (.30, 0, .32), (.12, 0, .36), (-.08, 0, .44), (-.13, 0, .33)], .016, "gloss", "#e8452e", 8)
    p.box(.52, .98, .22, .62, .40, .45, "wood", "#c89a62", .01)
    for x in (.56, .94):
        for y in (.26, .58):
            p.box(x - .025, x + .025, y - .025, y + .025, 0, .41, "wood", "#a87a4a", .006)
    p.put(q, [(.74, .42, .45)])
    g.doos(.52, .98, .22, .62, .45), g.doos(.58, .90, .26, .58, .80, .45)
    potten(g, -1.45, .34, rng, 4)
    return g.klaar()


def zonrug5():
    """Berg5, 8 m wide, three storeys: a pergola with a vine and a table that is laid, a small balcony above it, roses up the corner."""
    g = Huis("Zonrug5", 8., 2.9, 5305)
    p, rng = g.p, g.rng
    r = ramen(8., 9.7, 3)
    sh = 9.7 / 3
    luiken(p, [(x, z) for x, z, k in r], "#5a8a4a"), bakken(p, [(x, z) for x, z, k in r if k == 1], rng), bakken(p, [(x, z) for x, z, k in r if k == 2 and abs(x) > 1], rng)
    p.prism([(-3.2, .0), (3.2, .0), (3.2, 2.9), (-3.2, 2.9)], -.12, .04, "stone", "#e2d2b0")
    pergola(p, -3.0, 3.0, .28, 2.55, .04, rng)
    g.doos(-3.2, 3.2, 0, 2.9, .04, 0, True)
    for x in (-3.0, 3.0):
        for y in (.28, 2.55):
            g.doos(x - .07, x + .07, y - .07, y + .07, 2.4)
    g.doos(-3.1, 3.1, 0, 2.9, 2.62, 2.40, True)
    g.doos(-.45, .45, 1.415 - .45, 1.415 + .45, .78), g.doos(-1.08, -.62, 1.19, 1.64, .48), g.doos(.62, 1.08, 1.19, 1.64, .48), g.doos(-.23, .23, .34, .79, .48)
    ell(p, (0, 1.415, .86), (.16, .16, .07), KORAAL, "gloss", 18, 8)                               # a bowl of lemons
    for k in range(5):
        ell(p, (.08 * math.cos(k * 1.4), 1.415 + .08 * math.sin(k * 1.4), .93 + .02 * (k % 2)), (.055, .045, .045), "#ffd92e", "gloss", 9, 6)
    v = Verf(p)                                                                                      # the window in the middle of the top is a sun
    z = 2 * sh + 1.6
    for k in range(14):
        a = 2 * PI * (k + .5) / 14
        c, s = math.cos(a), math.sin(a)
        v.vlak([(1.16 * c - .17 * s, z + 1.16 * s + .17 * c), (1.58 * c, z + 1.46 * s), (1.16 * c + .17 * s, z + 1.16 * s - .17 * c)], ("#ffc93a", "#ff9f4a")[k % 2], False)
    for k in range(24):                                     # a ring: in the middle is the glass
        a, b = 2 * PI * k / 24, 2 * PI * (k + 1) / 24
        v.vlak([(.90 * math.cos(a), z + .90 * math.sin(a)), (1.12 * math.cos(a), z + 1.12 * math.sin(a)), (1.12 * math.cos(b), z + 1.12 * math.sin(b)), (.90 * math.cos(b), z + .90 * math.sin(b))], "#ffd23a", False)
    bougain(p, 3.45, 0, 7.4, rng, .5, -1, ("#e8362f", "#ff5f6f", "#ffb0b8"))
    g.doos(3.33, 3.57, 0, .22, 2.2)
    return g.klaar()


def zonrug6():
    """Berg6, 6.8 wide, three storeys: the little train of the village runs over the wall, its smoke rises between the windows."""
    g = Huis("Zonrug6", 6.8, 1.2, 5306)
    p, rng = g.p, g.rng
    r = ramen(6.8, 9.7, 3)
    sh = 9.7 / 3
    luiken(p, [(x, z) for x, z, k in r], KORAAL), bakken(p, [(x, z) for x, z, k in r if k == 2], rng, "#ffffff")
    v, Z = Verf(p), 2.62
    for z, b in ((Z - .02, .06), (Z - .14, .03)):                                                  # the rail and what it lies on
        v.lijn([(-3.32, z), (3.32, z)], b, "#7a5a3a", False)
    for k in range(17):
        v.vlak(rect(-3.24 + k * .4, -3.06 + k * .4, Z - .20, Z - .06), "#a87a4a", False)
    def wiel(x, rr, kl="#c8302f"):
        v.rond(x, Z + rr, rr, "#22262c", None, 22), v.rond(x, Z + rr, rr * .72, kl, None, 20), v.rond(x, Z + rr, rr * .22, "#ffd23a", None, 12)
    G = "#2f7a4a"                                                                                    # the engine looks to the left
    v.vlak([(-2.95, Z + .30), (-1.15, Z + .30), (-1.15, Z + .92), (-2.95, Z + .92)], G, False), v.rond(-2.95, Z + .61, .31, "#22262c", None, 24), v.rond(-2.97, Z + .61, .22, "#ffe06a", None, 20)
    v.vlak(rect(-1.45, -.62, Z + .26, Z + 1.28), G, False), v.vlak(rect(-1.55, -.52, Z + 1.26, Z + 1.38), "#c8302f", False), v.vlak(rect(-1.30, -.80, Z + .78, Z + 1.14), "#dff2ff", False)
    v.vlak([(-2.72, Z + .90), (-2.42, Z + .90), (-2.34, Z + 1.36), (-2.80, Z + 1.36)], "#22262c", False), v.rond(-1.95, Z + .95, .15, "#ffd23a", .17)
    for x in (-2.35, -1.75):
        v.vlak(rect(x - .035, x + .035, Z + .31, Z + .91), "#ffd23a", False)
    v.rond(-1.05, Z + .96, .13, "#f2c49a"), v.lijn([(-1.18, Z + 1.05), (-.92, Z + 1.05)], .06, "#22262c", False)                              # the driver
    v.vlak([(-3.30, Z + .06), (-2.95, Z + .30), (-2.95, Z + .06)], "#c8302f", False)
    for x, rr in ((-2.72, .17), (-2.25, .25), (-1.65, .25), (-.95, .20)):
        wiel(x, rr)
    for i, (x0, kl) in enumerate(((-.38, "#ffb52e"), (1.50, "#3f8fd8"))):
        x1 = x0 + 1.66
        v.vlak(rect(x0, x1, Z + .24, Z + .80), kl, False), v.vlak(rect(x0 - .06, x1 + .06, Z + 1.26, Z + 1.36), "#ffffff", False), v.lijn([(x0 - .24, Z + .32), (x0 + .02, Z + .32)], .07, "#22262c", False)
        for k in range(4):
            v.vlak(rect(x0 + .02 + k * .53, x0 + .07 + k * .53, Z + .78, Z + 1.28), "#ffffff", False)
        for k, (h_, t) in enumerate((("#6b4226", "#e8452e"), ("#e8b84a", "#4fb06a"), ("#22262c", "#f2f2f2")) if i == 0 else (("#c86a2a", "#ffcf2e"), ("#3a2a1e", "#d85a9a"), ("#e8d8a0", "#e8452e"))):
            x = x0 + .32 + k * .53
            v.rond(x, Z + .84, .15, t, .12), v.rond(x, Z + 1.05, .115, ("#f2c49a", "#a8683c", "#f7d8b8")[(k + i) % 3]), v.vlak([(x - .12, Z + 1.07), (x - .08, Z + 1.18), (x + .08, Z + 1.18), (x + .12, Z + 1.07), (x, Z + 1.11)], h_)
        wiel(x0 + .36, .17, "#ffffff"), wiel(x1 - .36, .17, "#ffffff")
    for k, (x, z, s) in enumerate(((-3.02, 4.22, .15), (-.35, 4.72, .27), (.12, 5.30, .34), (-.10, 6.05, .42), (.14, 6.95, .50), (-.05, 7.95, .56))):          # smoke
        if k == 0:
            v.lijn([(-2.57, 4.0), (-1.7, 4.03), (-.95, 4.06), (-.45, 4.55)], .11, "#f4f6f8")
        v.wolk(x, z, s, "#f4f6f8")
    scherm(p, -2.55, -.85, 2.55, .62, (KORAAL, "#ffffff")), scherm(p, .85, 2.55, 2.55, .62, (KORAAL, "#ffffff"))
    zitbank(g, 0, .42, KORAAL, 1.3), potten(g, -2.6, .30, rng, 2), potten(g, 2.6, .30, rng, 2)
    return g.klaar()


GEBOUWEN = (zonrug1, zonrug2, zonrug3, zonrug4, zonrug5, zonrug6)
