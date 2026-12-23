"""The landings on the eleven islands without a bridge: a gate of driftwood with the figure of the island on it, a shelter to wait in, a small light at
the end of the jetty, a ferry bell. x along the jetty (out to sea), y to its right, z up from the ground or the deck."""
from basis import *

WIT, ROOD, BLAUW, GEEL_, HOUT, DRIJF = "#f6f6f3", "#d8322b", "#2c6fd1", "#ffc72e", "#8a5a34", "#b59d7f"
GROEN, ZWART, ORANJE, ROZE, STEEN, IJS = "#4f9a3c", "#1b1d21", "#ff8a1f", "#f29ab8", "#8f8d86", "#bfe6f6"


def poort():
    """Two trunks the sea brought, a crooked beam, a rope with floats and shells, two lanterns. He walks under it: 3.4 m wide, 3.3 m high.
    The figure sits on the beam at z = 3.55."""
    p = Part()
    k = Klei(.10)
    for s in (-1, 1):
        k.buis([(0, s * 1.95, -3.2), (0, s * 1.95, -.4), (.06, s * 1.90, 1.2), (-.05, s * 1.98, 2.4), (.02, s * 1.92, 3.75)], [.27, .25, .19, .17, .13], DRIJF)
        k.buis([(0, s * 1.93, 2.6), (.10, s * 2.35, 3.1), (.05, s * 2.60, 3.55)], [.10, .07, .04], DRIJF, .05)
    k.buis([(0, -2.45, 3.32), (.04, -1., 3.44), (-.03, .6, 3.40), (0, 2.5, 3.52)], [.13, .16, .15, .12], DRIJF)
    k.af(p, .055, ruw=.012, grof=.35)
    a = np.linspace(-1, 1, 25)
    p.pipe(np.stack([np.full(25, -.16), a * 1.75, 2.72 + .42 * a ** 2], 1), .025, "touw", "#d8b47a", 6)
    for i, t in enumerate(np.linspace(-.85, .85, 9)):
        z = 2.72 + .42 * t ** 2 - .10
        p.ball((-.16, t * 1.75, z), (.075, .075, .10), "verf", (ROOD, WIT, ORANJE, WIT, BLAUW)[i % 5], 12, 8)
    for s in (-1, 1):                                       # a lantern on each trunk
        p.cyl((-.10, s * 1.92, 2.25), (-.42, s * 1.92, 2.25), .02, "staal", "#4a4f55", 6)
        p.cyl((-.42, s * 1.92, 1.92), (-.42, s * 1.92, 2.12), .085, "gloei", rgb("#ffd27a", .9), 12)
        for z in (1.90, 2.14):
            p.cyl((-.42, s * 1.92, z - .02), (-.42, s * 1.92, z + .02), .12, "staal", "#4a4f55", 12)
    return p


def wachthuis():
    """A shelter of planks with a bench and a round window: 3.4 by 1.9 m, open towards -y. Its floor at z = 0."""
    p = Part()
    p.box(-1.8, 1.8, -1.0, 1.0, -.16, .06, "plankdonker", HOUT, .02)
    for x in (-1.6, 0, 1.6):                                # it stands on posts, so that it fits on any slope
        for y in (-.82, .82):
            p.cyl((x, y, -3.0), (x, y, -.10), .11, "stam", HOUT, 10)
    for y in (-.82, .82):
        p.box(-1.75, 1.75, y - .06, y + .06, -.40, -.16, "plankdonker", HOUT, .01)
    n = 9
    for i in range(n):
        x0, x1 = -1.7 + 3.4 * i / n, -1.7 + 3.4 * (i + 1) / n
        c = ("#2f8fa8", "#3a9cb5")[i % 2]
        if i in (3, 4, 5):
            p.box(x0 + .01, x1 - .01, .82, .90, .06, .92, "plank", c, .01).box(x0 + .01, x1 - .01, .82, .90, 1.88, 2.35, "plank", c, .01)
        else:
            p.box(x0 + .01, x1 - .01, .82, .90, .06, 2.35, "plank", c, .01)
    for s in (-1, 1):
        for i in range(4):
            y0, y1 = -.5 + 1.38 * i / 4, -.5 + 1.38 * (i + 1) / 4
            p.box(*sorted((s * 1.70, s * 1.62)), y0 + .01, y1 - .01, .06, 2.30, "plank", ("#2f8fa8", "#3a9cb5")[i % 2], .01)
        p.cyl((s * 1.66, -.85, .06), (s * 1.66, -.85, 2.38), .06, "stam", HOUT, 10)
    p.box(-1.5, 1.5, .30, .78, .44, .52, "plank", "#e9c48d", .02)
    for x in (-1.3, 0, 1.3):
        p.box(x - .05, x + .05, .36, .74, .06, .44, "plankdonker", HOUT, .01)
    a = np.linspace(0, 2 * PI, 49)                           # a sheet with a round hole behind the ring
    rond = np.stack([np.cos(a) * .38, np.full(49, 0.), 1.40 + np.sin(a) * .38], 1)
    m = 1 / np.maximum(np.abs(np.cos(a)) / .58, np.abs(np.sin(a)) / .49)
    kader = np.stack([np.cos(a) * m, np.full(49, 0.), 1.40 + np.sin(a) * m], 1)
    for y in (.83, .89):
        p.sheet(np.stack([rond, kader]) + [0, y, 0], "verf", WIT, None, False, two=True)
    p.put(Part().lathe([(.42, -.05), (.42, .05), (.34, .05), (.34, -.05), (.42, -.05)], "verf", WIT, 28), [(0, .86, 1.40)], R=STAND)
    m = 14                                                  # a roof like a boat turned over
    u = np.linspace(-1, 1, m + 1)
    for i in range(m):
        t = np.linspace(-1, 1, 9)
        P = np.stack([np.stack([t * 2.15, np.full(9, 1.32 * v), 2.42 + .62 * (1 - v ** 2) + .14 * t ** 2], 1) for v in (u[i], u[i + 1])])
        p.sheet(P, "verf", (ROOD, WIT)[0 if i in (0, 1, m - 1, m - 2) else 1], None, True, two=True)
    p.pipe([(-2.3, 0, 3.22), (0, 0, 3.06), (2.3, 0, 3.22)], .06, "stam", HOUT, 8)
    return p


def lichtje():
    """The light at the end of a jetty: a lighthouse he could hold in his arms, 2.6 m high, red and white."""
    p = Part()
    p.cyl((0, 0, -.1), (0, 0, .12), .42, "steenrond", STEEN, 20)
    for i in range(5):
        r0, r1 = .30 - i * .026, .30 - (i + 1) * .026
        p.lathe([(r0, .12 + i * .34), (r1, .12 + (i + 1) * .34)], "verf", (ROOD, WIT)[i % 2], 24)
    p.cyl((0, 0, 1.82), (0, 0, 1.88), .30, "verf", ZWART, 20)
    p.cyl((0, 0, 1.88), (0, 0, 2.20), .14, "gloei", rgb("#ffe07a", 1.), 18)
    for i in range(6):
        a = i * PI / 3
        p.cyl((.18 * math.cos(a), .18 * math.sin(a), 1.88), (.18 * math.cos(a), .18 * math.sin(a), 2.20), .012, "verf", ZWART, 5)
    p.lathe([(.26, 2.20), (.18, 2.36), (.001, 2.46)], "verf", ROOD, 22).ball((0, 0, 2.50), .05, "goud", WHITE, 10, 7)

    return p


# ------------------------------------------------------------------ the figures of the islands, about 0.9 m, looking along -x (towards whoever comes up the jetty is +x: both sides alike)
def figuur(maak, k=.06, cel=.03):
    def f():
        q, r = Part(), Klei(k)
        maak(q, r)
        if r.lumps:
            r.af(q, cel, ruw=.003, grof=.12)
        return q
    return f


def oog(q, x, y, z, r=.05):
    for f in (-1, 1):
        q.ball((f * x, y, z), (r * .5, r, r * 1.1), "gloss", WIT, 12, 8)
        q.ball((f * (x + r * .36), y, z), (r * .3, r * .5, r * .6), "gloss", ZWART, 10, 6)


def bloem(q, k):
    for i in range(8):
        a = i * PI / 4
        k.bol((0, math.cos(a) * .32, .46 + math.sin(a) * .32), (.07, .17, .17), ROZE if i % 2 else "#ff6fa5", .02)
    k.bol((0, 0, .46), (.13, .21, .21), GEEL_, .02)
    for s in (-1, 1):
        oog(q, .11, s * .075, .50, .04)


def zuil(q, k):
    for y, h, r in ((-.24, .62, .16), (.02, .95, .19), (.29, .74, .15)):
        k.buis([(0, y, 0), (.02, y + .02, h * .5), (-.01, y, h)], [r, r * .78, r * .9], "#9a7f6a", .03)
        k.bol((0, y, h + .02), (r, r * 1.1, .09), GROEN, .03)


def papegaaiduiker(q, k):
    k.bol((0, 0, .40), (.23, .24, .34), "#22242a")
    for f in (-1, 1):
        k.bol((f * .12, 0, .36), (.16, .18, .27), WIT, .03)
        k.bol((f * .08, 0, .78), (.13, .15, .14), WIT, .03)
    k.bol((0, 0, .88), (.17, .15, .10), "#22242a", .03)
    for f in (-1, 1):
        q.put(Part().lathe([(.10, 0), (.075, .12), (.03, .22), (.001, .24)], "gloss", ORANJE, 16), [(f * .17, 0, .76)], R=np.array([[0, 0, f], [0, 1, 0], [-f, 0, 0]], float) if f > 0 else np.array([[0, 0, -1], [0, 1, 0], [1, 0, 0]], float))
        for s in (-1, 1):
            q.ball((f * .17, s * .085, .84), .022, "gloss", ZWART, 8, 6)
    for s in (-1, 1):
        k.buis([(0, s * .22, .52), (0, s * .34, .34), (0, s * .33, .20)], [.07, .06, .03], "#22242a", .03)
        k.bol((.0, s * .11, .05), (.16, .08, .05), ORANJE, .02)


def pinguin(q, k):
    k.bol((0, 0, .44), (.25, .28, .40), "#26303d")
    for f in (-1, 1):
        k.bol((f * .13, 0, .40), (.16, .21, .32), WIT, .03)
        k.bol((f * .13, 0, .78), (.09, .12, .09), WIT, .03)
        q.put(Part().lathe([(.045, 0), (.001, .13)], "gloss", ORANJE, 12), [(f * .22, 0, .74)], R=np.array([[0, 0, f], [0, 1, 0], [-f, 0, 0]], float) if f > 0 else np.array([[0, 0, -1], [0, 1, 0], [1, 0, 0]], float))
        for s in (-1, 1):
            q.ball((f * .205, s * .06, .81), .022, "gloss", ZWART, 8, 6)
    for s in (-1, 1):
        k.buis([(0, s * .26, .60), (0, s * .44, .46), (0, s * .50, .36)], [.06, .05, .02], "#26303d", .03)
        k.bol((0, s * .12, .03), (.18, .09, .05), ORANJE, .02)
    k.bol((0, 0, .64), (.22, .24, .05), ROOD, .02, only=True)


def ijsberg(q, k):
    rng = np.random.default_rng(8)
    for y, h, r in ((-.2, .62, .24), (.10, .98, .30), (.34, .48, .18)):
        o = Part().lathe([(r, 0), (r * .86, h * .35), (r * .45, h * .8), (.001, h)], "ijs", IJS, 6)
        q.put(o, [(0, y, 0)], yaw=float(rng.uniform(0, 1)))
    oog(q, .23, .03, .36, .045)
    oog(q, .23, .17, .36, .045)


def ring(q, k):
    a = np.linspace(0, 2 * PI, 25)
    k.buis(np.stack([np.zeros(25), np.cos(a) * .36, .42 + np.sin(a) * .36], 1), .085, "#f0dca4", .02, fine=1)
    k.bol((0, 0, .42), (.03, .30, .30), "#35b6c4", .02)
    for s in (-1, 1):
        k.bol((0, s * .33, .60), (.10, .09, .10), GROEN, .02)
    k.bol((0, 0, .80), (.10, .13, .09), GROEN, .02)


def palmpjes(q, k):
    for y, h, w in ((-.22, .62, -.10), (.02, .86, .05), (.26, .58, .14)):
        t = np.linspace(0, 1, 7)
        q.pipe(np.stack([0 * t, y + w * t ** 2, h * t], 1), .045, "stam", "#a97c50", 9)
        for i in range(7):
            b = i * 2 * PI / 7 + y
            u = np.linspace(0, 1, 7)
            c = np.stack([np.cos(b) * u * .26, y + w + np.sin(b) * u * .30, h + .10 * np.sin(u * 2.5) - .20 * u ** 2], 1)
            d = np.array([-math.sin(b), math.cos(b), 0])
            v = (.055 * np.sin(np.clip(u + .08, 0, 1) * PI))[:, None]
            q.sheet(np.stack([c - d * v, c + (0, 0, .015), c + d * v], 1), "verf", GROEN, None, True, two=True)


def schildpad(q, k):
    k.bol((0, 0, .34), (.27, .36, .25), "#4d8b3b", .03)
    k.bol((0, 0, .20), (.24, .33, .09), "#e9d9a0", .03)
    for s in (-1, 1):
        k.bol((.0, s * .34, .16), (.10, .14, .07), "#8fc06a", .04)
        for f in (-1, 1):
            k.bol((f * .22, s * .20, .12), (.10, .08, .06), "#8fc06a", .04)
    k.bol((0, 0, .68), (.13, .15, .14), "#8fc06a", .06)
    for s in (-1, 1):
        oog(q, .11, s * .065, .72, .035)
    for y, z in ((-.18, .46), (.18, .46), (0, .54), (-.10, .32), (.12, .31)):
        k.bol((.0, y, z), (.30, .075, .065), "#2f6326", .01, only=True)


def kristal(q, k):
    for y, h, r, w in ((-.22, .55, .11, -.3), (0, .98, .16, .02), (.22, .66, .12, .28), (.08, .42, .09, .55)):
        o = Part().lathe([(r * .8, 0), (r, h * .3), (r * .92, h * .74), (.001, h)], "ijs", IJS, 6)
        c, s = math.cos(w), math.sin(w)
        q.put(o, [(0, y, 0)], R=np.array([[1, 0, 0], [0, c, s], [0, -s, c]], float))


def reus(q, k):
    k.blok((0, 0, .38), (.20, .27, .38), STEEN, .08)
    k.blok((0, 0, .86), (.22, .24, .10), "#7d7b74", .05)
    for f in (-1, 1):
        k.buis([(f * .20, 0, .60), (f * .28, 0, .42)], [.05, .08], STEEN, .05)
        k.blok((f * .20, 0, .64), (.05, .22, .04), STEEN, .03)
        k.blok((f * .20, 0, .24), (.03, .13, .025), "#6b6962", .02)
        for s in (-1, 1):
            q.ball((f * .205, s * .11, .55), (.02, .045, .05), "gloei", rgb("#ffe07a", .4), 10, 7)
    k.bol((0, 0, .97), (.17, .20, .06), GROEN, .04)


def rotsboog(q, k):
    k.buis([(0, -.34, 0), (0, -.32, .42), (0, 0, .70), (0, .32, .44), (0, .36, 0)], [.16, .13, .13, .14, .18], "#c9b9a0", .05)
    k.bol((0, 0, .84), (.15, .24, .08), GROEN, .04)
    k.bol((0, -.36, .50), (.10, .10, .06), GROEN, .04)


DELEN = dict(LandPoort=poort, Wachthuis=wachthuis, SteigerLicht=lichtje,
             Eiland0=figuur(bloem), Eiland1=figuur(zuil), Eiland2=figuur(papegaaiduiker), Eiland3=figuur(pinguin), Eiland4=figuur(ijsberg), Eiland5=figuur(ring),
             Eiland6=figuur(palmpjes), Eiland7=figuur(schildpad), Eiland8=figuur(kristal), Eiland9=figuur(reus), Eiland10=figuur(rotsboog))
LOOSE = tuple(DELEN)
