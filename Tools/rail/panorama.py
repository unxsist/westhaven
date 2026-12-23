"""The sun train "Zonnetrein": red, cream and gold with a roof of glass, so that his camera above it looks right inside: a carriage that is a
garden, one with an ice cream bar and an aquarium, and one to play in, with a round end to look out behind the train."""
from werk import *
from snel import desk, leaf, under, WHEEL, DOOR
import snel

RED, CRM, GLD, DRK, WOOD = "#c4211d", "#fdf0d0", "#eab63a", "#2b1d18", "#a8662f"
W, ZS, TOP = 1.46, 1.80, 4.05                                   # half width, the sill of the glass, the top of the roof
GX = 8.55                                                       # the glass runs from -GX to GX
DOORX = 9.75


def vault(n=15, off=0., z0=ZS):
    """The outline of the glass from the sill on the right over to the left (y, z): upright first, then round."""
    t = np.linspace(0, PI, n)
    e = 3.2
    c, s = np.cos(t), np.sin(t)
    r = (np.abs(c) ** e + np.abs(s) ** e) ** (-1 / e)
    return np.stack([(W + off) * r * c, z0 + (TOP - z0 + off) * np.maximum(0, r * s)], 1)


def wave(p, x0, x1, s, y, z, a, col, h=.09, mat="lak", n=60):
    """A painted wave along the wall."""
    x = np.linspace(x0, x1, n)
    m = z + a * np.sin((x - x0) / (x1 - x0) * 4 * PI)
    P = np.array([[(q, s * y, v + d) for q, v in zip(x, m)] for d in (-h / 2, h / 2)])
    p.sheet(P, mat, col, None, True, flip=s < 0)


def sun(p, x, s, y, z, r):
    """A gold sun with rays."""
    plaat(p, circle(x, z, r * .52, 32), (), y + .014, s, .014, "messing", WHITE)
    for k in range(14):
        a = k / 14 * 2 * PI
        l = r if k % 2 else r * .82
        d, n = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        c = np.array([x, z])
        plaat(p, [c + d * r * .60 + n * r * .095, c + d * l, c + d * r * .60 - n * r * .095], (), y + .010, s, .01, "messing", WHITE)


def shell(p, g, x0, x1, tail=False):
    zs = .95
    cut = [d for d in (-DOORX, DOORX) if x0 < d < x1]
    for s in (-1, 1):
        edges = [x0] + [v for d in cut for v in (d - DOOR, d + DOOR)] + [x1]
        for a, b in zip(edges[::2], edges[1::2]):
            if b - a < .02:
                continue
            glass = a < 0 < b
            plaat(p, rect(a, b, zs, 1.50), (), W, s, .05, "lak", RED)
            plaat(p, rect(a, b, 1.50, ZS), (), W, s, .05, "lak", CRM)
            plaat(p, rect(a, b, 1.485, 1.52), (), W + .012, s, .02, "messing", WHITE)
            q = Part().plate(rect(a, b, FLOOR, ZS), (), 0, .006, "hout", WOOD)
            p.put(q, [(0, s * (W - .056), 0)], R=side(-s))
            if not glass:
                plaat(p, rect(a, b, ZS, 3.1), (), W, s, .05, "lak", RED)
                q = Part().plate(rect(a, b, ZS, 3.1), (), 0, .006, "lak", CRM)
                p.put(q, [(0, s * (W - .056), 0)], R=side(-s))
        for d in cut:
            plaat(p, rect(d - DOOR, d + DOOR, 2.95, 3.1), (), W, s, .05, "lak", RED)
            plaat(p, rrect(d - DOOR - .05, d + DOOR + .05, FLOOR - .06, 3.0, .10), [rrect(d - DOOR, d + DOOR, FLOOR, 2.95, .06)], W + .012, s, .12, "messing", WHITE)
            p.box(d - .3, d + .3, s * W, s * (W + .03), 3.02, 3.07, "schijn", "#ffb52e", .006)
            p.box(d - DOOR, d + DOOR, min(s * (W - .1), s * (W + .16)), max(s * (W - .1), s * (W + .16)), FLOOR - .05, FLOOR - .005, "plankhout", "#a9743f", .012)
        P = [np.array([(x, s * W, zs), (x, s * (W - .02), .78), (x, s * (W - .10), .52), (x, s * (W - .22), .36)]) for x in (x0, x1)]
        p.sheet(np.array(P), "lak", "#7c1512", None, True, flip=s < 0, two=True)
        wave(p, -8.4, 8.4, s, W + .005, 1.22, .10, GLD, .045, "messing")
        wave(p, -8.4, 8.4, s, W + .005, 1.10, .10, CRM, .05)
        sun(p, 0, s, W + .004, 1.24, .27)
        p.box(-GX, GX, s * (W - .06), s * (W + .03), ZS - .02, ZS + .05, "messing", WHITE, .012)
    p.box(x0, x1, -W + .05, W - .05, .86, FLOOR, "plankhout", "#b5824c", 0)
    # the solid ends of the roof
    r = vault(25, 0, 1.6)
    r = np.array([q for q in r if q[1] >= 3.09])
    r = np.vstack([[(W, 3.09)], r, [(-W, 3.09)]])
    for a, b in ((x0, -GX), (GX, x1)):
        if b - a > .1:
            p.sheet(np.array([[(x, y, z) for y, z in r] for x in (a, b)]), "lak", RED, None, True, flip=True)
            p.sheet(np.array([[(x, y * .96, z - .07) for y, z in r] for x in (a, b)]), "lak", CRM, None, True, flip=False)
            hoop(p, b if a < 0 else a, vault(31, .01, ZS), .16, .05, "messing", WHITE)
            for s in (-1, 1):
                q = [v for v in np.array([(y, z) for y, z in vault(61, .006, 1.6)]) if .3 < s * v[0] < .62]
                p.sheet(np.array([[(x, y, z) for y, z in q] for x in (a, b)]), "lak", CRM, None, True, flip=True)
    # the glass with its slender ribs and a beam along the top that carries the lamps
    v = vault(25)
    g.sheet(np.array([[(x, y, z) for y, z in v] for x in np.linspace(-GX, GX, 7)]), "glas", rgb("#dfeff0"), None, True, flip=True)
    for x in np.linspace(-GX, GX, 8)[1:-1]:
        hoop(p, x, vault(33, -.01), .055, .045, "lak", CRM)
    for s in (-1, 1):
        c = min(v, key=lambda q: abs(q[0] - s * .98))
        p.box(-GX, GX, s * .98 - .025, s * .98 + .025, c[1] - .03, c[1] + .03, "lak", CRM, .01) if False else None
    p.box(-GX, GX, -.06, .06, TOP - .06, TOP + .02, "lak", CRM, .015)
    for x in np.linspace(-GX + 1.2, GX - 1.2, 7):
        p.cyl((x, 0, TOP - .06), (x, 0, TOP - .30), .010, "messing", WHITE, 6)
        turned(p, [(.02, .10), (.10, .06), (.13, 0)][::-1], (x, 0, TOP - .42), "z", "messing", WHITE, 16) if False else None
        p.ball((x, 0, TOP - .36), .085, "schijn", rgb("#ffdf9c"), 14, 8)
    # end walls and bellows
    for k in ((-1, 1) if not tail else (1,)):
        x = k * abs(x1 if k > 0 else x0)
        o = [(-W, .95), (W, .95)] + [tuple(q) for q in r]
        hole = [rrect(-.45, .45, FLOOR, 3.0, .08)]
        plaat(p, o, hole, 0, k, .06, "lak", "#7c1512", None, x)
        plaat(p, [(-W + .06, FLOOR), (W - .06, FLOOR)] + [(y * .96, z - .07) for y, z in r], hole, 0, -k, .02, "lak", CRM, None, x - k * .07)
        for i in range(5):
            d = x + k * (.03 + i * .10)
            plaat(p, rrect(-.62, .62, FLOOR - .12, 3.18, .12), [rrect(-.48, .48, FLOOR, 3.04, .08)], 0, 1, .05, "ijzer", "#2a2d31", None, d + .025)
        p.box(min(x, x + k * .62), max(x, x + k * .62), -.10, .10, .62, .84, "ijzer", INK, .03)
    for k in (-1, 1):
        plaat_wall(p, k * GX, k)
    for x in (-8.75, 8.75):
        bogie(p, x, WHEEL, 2.5, "#3a2a22", GLD)
    under(p, -6.0, 6.0)


def plaat_wall(p, x, k):
    """The inner wall between the hall with the doors and the glass room: an open arch."""
    v = vault(31, -.05)
    o = [(-W + .06, FLOOR), (W - .06, FLOOR)] + [tuple(q) for q in v]
    h = np.array([(-.62, FLOOR), (.62, FLOOR), (.62, 2.7)] + [(.62 * math.cos(t), 2.7 + .5 * math.sin(t)) for t in np.linspace(0, PI, 13)[1:-1]] + [(-.62, 2.7)])
    h[:2, 1] += .001
    plaat(p, o, [h], 0, 1, .06, "hout", WOOD, None, x + .03)
    e = np.vstack([h[1:], h[:1]])
    p.sweep([(x, a, b) for a, b in e], [(-.05, -.025), (.05, -.025), (.05, .025), (-.05, .025)], "messing", WHITE, True, up=(1, 0, 0))


# ================================================================== things to put in the carriages
def sofa(p, x, y, w, face, cloth, seats=None, z=FLOOR):
    """A soft low sofa across the carriage, buttoned, on brass feet. x is its front edge."""
    f = -face
    p.box(min(x, x + f * .62), max(x, x + f * .62), y - w / 2, y + w / 2, z + .12, z + .32, "stof", cloth, .05)
    n = max(1, int(round(w / .55)))
    for i in range(n):
        c = y - w / 2 + (i + .5) * w / n
        p.box(min(x - f * .02, x + f * .52), max(x - f * .02, x + f * .52), c - w / n / 2 + .008, c + w / n / 2 - .008, z + .30, z + .45, "stof", cloth, .055)
        p.box(min(x + f * .44, x + f * .66), max(x + f * .44, x + f * .66), c - w / n / 2 + .008, c + w / n / 2 - .008, z + .36, z + .95, "stof", cloth, .07, None)
        if seats is not None:
            seats.append((x + f * .26, c, z + .45, 0. if face > 0 else 180.))
    for e in (-1, 1):
        p.box(min(x + f * .02, x + f * .66), max(x + f * .02, x + f * .66), y + e * (w / 2 + .05) - .055, y + e * (w / 2 + .05) + .055, z + .12, z + .64, "stof", cloth, .05)
        for d in (.08, .56):
            p.cyl((x + f * d, y + e * w * .42, z), (x + f * d, y + e * w * .42, z + .13), .022, "messing", WHITE, 8)


def tafel(p, x, y, r=.30, z=FLOOR, col="#fffaf0"):
    turned(p, [(.17, 0), (.17, .02), (.03, .05), (.025, .66), (r - .02, .69), (r, .70), (r, .725), (.01, .73)], (x, y, z), "z", "lak", col, 28)
    ring_ = [(x + r * math.cos(t), y + r * math.sin(t), z + .713) for t in np.linspace(0, 2 * PI, 29)[:-1]]
    p.pipe(ring_, .014, "messing", WHITE, 6, loop=True)


def plant(p, x, y, h, rng, z=FLOOR, kind=0, pot="#d9633a"):
    """0 a palm, 1 a round lemon tree, 2 a fern with flowers."""
    turned(p, [(.02, 0), (.15, 0), (.19, .26), (.215, .27), (.215, .33), (.18, .33), (.17, .28), (.01, .28)], (x, y, z), "z", "lak", pot, 24)
    b = np.array([x, y, z + .28])
    if kind == 0:
        top = b + [rng.uniform(-.08, .08), rng.uniform(-.05, .05), h - .5]
        p.pipe([b, (b + top) / 2 + [.03, .02, 0], top], [.045, .032, .026] if False else .034, "hout", "#8a6338", 9)
        for k in range(11):
            a = k * 2.399 + rng.uniform(-.2, .2)
            L = rng.uniform(.42, .60)
            frond(p, top, a, L, rng.uniform(.10, .34), "#3f9a3c" if k % 3 else "#64b84a", y)
    elif kind == 1:
        top = b + [0, 0, h - .62]
        p.cyl(b, top, .028, "hout", "#8a6338", 9)
        c = top + [0, 0, .22]
        for k in range(120):
            d = unit(rng.normal(size=3))
            q = c + d * rng.uniform(.20, .30)
            leafs(p, q, d, .10, ("#2f8a37", "#3fa045", "#57b24a")[rng.integers(3)], rng)
        for k in range(9):
            d = unit(rng.normal(size=3))
            p.ball(c + d * .29, .042, "gloss", "#ffd21f", 10, 6)
    else:
        for k in range(26):
            a = rng.uniform(0, 2 * PI)
            frond(p, b, a, rng.uniform(.22, .38), rng.uniform(.18, .40), "#4aa64a", y, 5)
        for k in range(7):
            q = b + [rng.uniform(-.2, .2), rng.uniform(-.2, .2), rng.uniform(.25, .45)]
            p.cyl(b, q, .006, "leaf", "#4aa64a", 4)
            bloem(p, q, ("#ff5d8f", "#ffd23f", "#ffffff", "#a36bff", "#ff7a3a")[rng.integers(5)])


def bloem(p, q, col, r=.045):
    q = np.asarray(q, float)
    for k in range(5):
        a = k / 5 * 2 * PI
        p.ball(q + [r * .8 * math.cos(a), r * .8 * math.sin(a), 0], r * .62, "leaf", col, 7, 4)
    p.ball(q + [0, 0, r * .25], r * .45, "leaf", "#ffcf2e", 7, 4)


def frond(p, at, a, L, up, col, ylane=0., n=7):
    """A long leaf that hangs over; it stays inside the glass."""
    t = np.linspace(0, 1, n)
    d = np.array([math.cos(a), math.sin(a), 0])
    sidew = np.array([-d[1], d[0], 0])
    mid = at + d * (L * t)[:, None] + np.array([0, 0, 1.0]) * (up * np.sin(t * PI * .75) - .30 * L * t ** 2.4)[:, None]
    w = .055 * np.sin(PI * np.clip(t * .92 + .06, 0, 1)) ** .7
    P = np.stack([mid - sidew * w[:, None] - [0, 0, .012], mid, mid + sidew * w[:, None] - [0, 0, .012]], 1)
    P[..., 1] = np.clip(P[..., 1], -W + .07, W - .07)
    p.sheet(P, "leaf", col, None, True, two=True)


def leafs(p, q, d, s, col, rng):
    u = unit(np.cross(d, rng.normal(size=3))); v = np.cross(d, u)
    P = np.array([q - u * s * .5, q + v * s * .3, q + u * s * .5, q - v * s * .3])
    p.add("leaf", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, col)


def ijsje(p, x, y, z, s, bollen):
    """An ice cream, s times a real one."""
    turned(p, [(.002, 0), (.03 * s, .13 * s), (.027 * s, .13 * s), (.002, .02 * s)], (x, y, z), "z", "stof", "#d99a4e", 18)
    for k, c in enumerate(bollen):
        p.ball((x + (.004 * s if k % 2 else -.004 * s), y, z + (.145 + k * .034) * s), (.034 - k * .003) * s, "gloss", c, 18, 11)


def garden(p, seats, rng):
    """A path with benches between flower beds, a little fountain, a bird cage, butterflies."""
    p.box(-GX + .1, GX - .1, -.34, .34, FLOOR, FLOOR + .02, "tegel", "#e3d3ae", 0)
    for s in (-1, 1):
        for a, b in ((-8.3, -5.4), (-3.4, -.95), (.95, 3.4), (5.4, 8.3)):
            p.box(a, b, min(s * .62, s * 1.38), max(s * .62, s * 1.38), FLOOR, FLOOR + .34, "hout", WOOD, .02)
            p.box(a + .05, b - .05, min(s * .67, s * 1.33), max(s * .67, s * 1.33), FLOOR + .30, FLOOR + .325, "kool", "#5a3d28", 0)
            for _ in range(int((b - a) * 9)):
                x, y = rng.uniform(a + .12, b - .12), s * rng.uniform(.72, 1.28)
                if rng.random() < .45:
                    for k in range(5):
                        frond(p, np.array([x, y, FLOOR + .32]), rng.uniform(0, 6.28), rng.uniform(.14, .26), rng.uniform(.12, .26), ("#3f9a3c", "#64b84a", "#2f8a45")[rng.integers(3)], y, 4)
                else:
                    h = rng.uniform(.16, .42)
                    p.cyl((x, y, FLOOR + .32), (x, y, FLOOR + .32 + h), .008, "leaf", "#4aa64a", 4)
                    bloem(p, (x, y, FLOOR + .33 + h), ("#ff5d8f", "#ffd23f", "#ffffff", "#a36bff", "#ff7a3a", "#ff3b3b")[rng.integers(6)], rng.uniform(.04, .065))
        for x in (-4.4, 4.4):                                    # benches that look over the aisle... and out
            for f in (-1, 1):
                sofa(p, x - f * .18, s * .92, .70, f, "#2f7d4a", seats)
        for x in (-7.2, 7.0, -2.0, 2.2):
            plant(p, x, s * 1.02, 2.0 + .35 * rng.random(), rng, FLOOR + .10, 0 if (x > 0) == (s > 0) else 1, "#e0713f")
    # the fountain in the middle
    turned(p, [(.02, 0), (.40, 0), (.44, .30), (.50, .34), (.50, .40), (.42, .40), (.38, .30), (.02, .30)], (0, 0, FLOOR), "z", "lak", CRM, 36)
    turned(p, [(.39, .36), (.01, .37)], (0, 0, FLOOR), "z", "gloss", "#58c6e8", 30)
    turned(p, [(.06, .30), (.04, .70), (.20, .78), (.22, .84), (.18, .83), (.03, .80), (.03, .95), (.07, 1.0), (.01, 1.05)], (0, 0, FLOOR), "z", "lak", CRM, 28)
    for k in range(10):
        a = k / 10 * 2 * PI
        p.pipe([(.18 * math.cos(a), .18 * math.sin(a), FLOOR + .84), (.27 * math.cos(a), .27 * math.sin(a), FLOOR + .74), (.31 * math.cos(a), .31 * math.sin(a), FLOOR + .38)], .012, "gloss", "#bfeaf6", 5)
    for x in (-5.6, 5.8):                                        # two cages with a song bird, doors open
        c = np.array([x, 0, 3.02])
        for k in range(14):
            a = k / 14 * 2 * PI
            p.pipe([c + [.17 * math.cos(a), .17 * math.sin(a), 0], c + [.17 * math.cos(a), .17 * math.sin(a), .22], c + [.09 * math.cos(a), .09 * math.sin(a), .34], c + [0, 0, .38]], .004, "messing", WHITE, 4)
        turned(p, [(.18, 0), (.18, .03), (.01, .03)], tuple(c - [0, 0, .02]), "z", "messing", WHITE, 20)
        p.ball(c + [.03, 0, .10], .045, "leaf", "#ffcf2e" if x < 0 else "#4fb3ff", 10, 7); p.ball(c + [.06, 0, .15], .028, "leaf", "#ffcf2e" if x < 0 else "#4fb3ff", 9, 6)
        p.cyl(c + [.085, 0, .15], c + [.105, 0, .148], .008, "leaf", "#ff7a1f", 6, .001)
        p.cyl(c + [0, 0, .38], c + [0, 0, .62], .008, "messing", WHITE, 5)


def icebar(p, seats, rng):
    """The ice cream bar with a cone as tall as he is, stools, tables with sofas, an aquarium with fish."""
    p.box(-GX + .1, GX - .1, -W + .08, W - .08, FLOOR, FLOOR + .008, "tegel", "#fff6e6", 0)
    for i, x in enumerate(np.arange(-GX + .3, GX - .3, .5)):                     # a chequered floor in the aisle
        for j, y in enumerate((-.25, .25)):
            if (i + j) % 2:
                p.box(x - .25, x + .25, y - .25, y + .25, FLOOR + .008, FLOOR + .012, "gloss", "#ef6f8d", 0)
    # the counter on the left, five metres long
    a, b, y0, y1 = -2.6, 2.6, -1.02, -.52
    p.box(a, b, y0, y1, FLOOR, FLOOR + .92, "hout", WOOD, .03)
    for x in np.arange(a + .3, b, .6):
        plaat(p, rrect(x - .24, x + .24, FLOOR + .12, FLOOR + .78, .06), (), y1 + .006, 1, .01, "lak", "#ff9db4" if int(round((x - a) / .6)) % 2 else "#a6e3e0")
    p.box(a - .05, b + .05, y0 - .04, y1 + .06, FLOOR + .92, FLOOR + .97, "lak", "#fffaf0", .02)
    p.pipe([(a, y1 + .10, FLOOR + .16), (b, y1 + .10, FLOOR + .16)], .022, "messing", WHITE, 8)
    cols = ("#ff9ec2", "#fff3c4", "#8a5230", "#a7e58f", "#ff6a4a", "#b48cff", "#6fd0ff", "#ffb23f")
    for i in range(8):                                           # tubs of ice cream behind glass
        x = a + .75 + i * .30
        p.box(x - .135, x + .135, -.95, -.62, FLOOR + .97, FLOOR + 1.06, "chroom", WHITE, .01)
        p.ball((x, -.785, FLOOR + 1.06), .13, "gloss", cols[i], 14, 8, None) if False else p.put(Part().ball((0, 0, 0), 1., "gloss", cols[i], 16, 10), [(x, -.785, FLOOR + 1.05)], scale=np.array([[.12, .15, .07]]))
    P = np.array([[(x, y1 + .0, FLOOR + .97), (x, y1 + .02, FLOOR + 1.20), (x, y1 - .16, FLOOR + 1.30)] for x in (a + .55, a + 3.05)])
    p.sheet(P, "gloss", "#e6f7fa", None, True, two=True) if False else None
    p.pipe([(a + .55, y1, FLOOR + 1.0), (a + .55, y1 + .02, FLOOR + 1.22), (a + 3.05, y1 + .02, FLOOR + 1.22), (a + 3.05, y1, FLOOR + 1.0)], .012, "messing", WHITE, 6)
    ijsje(p, 1.35, -.80, FLOOR + .98, 5.2, ("#ff9ec2", "#fff3c4", "#8a5230"))
    for i in range(5):
        turned(p, [(.03, 0), (.045, .11), (.04, .11), (.028, .01)], (1.75 + (i % 3) * .13, -.70 - .13 * (i // 3), FLOOR + .97), "z", "gloss", cols[i + 2], 12)
    for x in (-2.1, -1.2, -.3, .6, 1.5, 2.3):                     # stools
        turned(p, [(.16, 0), (.16, .02), (.03, .04), (.026, .60), (.17, .63), (.18, .66), (.17, .70), (.01, .715)], (x, -.12, FLOOR), "z", "messing", WHITE, 22)
        p.cyl((x, -.12, FLOOR + .66), (x, -.12, FLOOR + .73), .175, "stof", "#e2445f", 22)
    seats.append((-1.2, -.12, FLOOR + .73, -90.)); seats.append((.6, -.12, FLOOR + .73, -90.)); seats.append((-2.1, -.12, FLOOR + .73, -90.))
    # shelves with bottles behind it, below the glass
    p.box(a, b, -1.38, -1.20, FLOOR + .55, FLOOR + .58, "hout", WOOD, .006)
    for x in np.arange(a + .1, b, .16):
        turned(p, [(.035, 0), (.035, .13), (.012, .18), (.012, .23)], (x, -1.29, FLOOR + .58), "z", "gloss", cols[rng.integers(8)], 10)
    # opposite: tables with sofas
    for x in (-7.2, -5.2, 5.2, 7.2):
        for s in (-1, 1):
            tafel(p, x, s * 1.02, .29, col="#ffffff")
            for f in (-1, 1):
                sofa(p, x - f * .30, s * .89, .74, f, "#e2445f" if s > 0 else "#1f8f94", seats)
            ijsje(p, x + .08, s * 1.0, FLOOR + .73, 1.5, [cols[k] for k in rng.integers(0, 8, 2)])
            turned(p, [(.03, 0), (.04, .12), (.034, .12), (.026, .01)], (x - .1, s * .92, FLOOR + .73), "z", "gloss", cols[rng.integers(8)], 12)
    for x in (-2.0, 0., 2.0):
        tafel(p, x, 1.04, .27, col="#ffffff")
        turned(p, [(.05, 0), (.03, .05), (.055, .14), (.04, .18)], (x, 1.06, FLOOR + .73), "z", "gloss", "#6fd0ff", 14)
        for k in range(5):
            q = np.array([x + rng.uniform(-.08, .08), 1.06 + rng.uniform(-.08, .08), FLOOR + 1.05 + rng.uniform(0, .1)])
            p.cyl((x, 1.06, FLOOR + .88), q, .005, "leaf", "#4aa64a", 4); bloem(p, q, ("#ff5d8f", "#ffd23f", "#ffffff")[rng.integers(3)], .035)
        for f in (-1, 1):
            chair(p, x - f * .34, 1.05, f, "#1f8f94", CRM, arm=False, high=.95)
            seats.append((x - f * .60, 1.05, FLOOR + .45, 0. if f > 0 else 180.))
    # the aquarium on a chest at the end of the bar
    p.box(3.05, 4.2, -1.38, -.80, FLOOR, FLOOR + .62, "hout", WOOD, .02)
    p.box(3.08, 4.17, -1.35, -.83, FLOOR + .64, FLOOR + 1.22, "schijn", "#2a93c9", .01)
    for k in range(9):
        q = np.array([rng.uniform(3.2, 4.05), rng.uniform(-1.2, -.9), FLOOR + rng.uniform(.8, 1.12)])
        c = ("#ff7a1f", "#ffd21f", "#ff4f86")[k % 3]
        for (y, zz) in ((-.822, q[2]), ):
            fish(p, (q[0], y, zz), c, 1 if k % 2 else -1)
        p.put(Part().ball((0, 0, 0), 1., "schijn", c, 10, 6), [(q[0], q[1], FLOOR + 1.222)], scale=np.array([[.06, .022, .004]]))
    for x in (3.07, 4.18):
        for y in (-1.36, -.82):
            p.box(x - .015, x + .015, y - .015, y + .015, FLOOR + .62, FLOOR + 1.24, "messing", WHITE, .003)


def fish(p, q, col, f):
    q = np.asarray(q, float)
    b = np.array([(.07 * math.cos(t), .034 * math.sin(t)) for t in np.linspace(0, 2 * PI, 15)[:-1]])
    b = np.vstack([b, []]) if False else b
    plaat(p, b * [f, 1] + [q[0], q[2]], (), q[1] + .006, 1, .004, "schijn", col)
    plaat(p, np.array([(-.055, 0), (-.105, .035), (-.105, -.035)]) * [f, 1] + [q[0], q[2]], (), q[1] + .006, 1, .004, "schijn", col)
    plaat(p, circle(q[0] + f * .04, q[2] + .010, .007, 8), (), q[1] + .009, 1, .003, "schijn", "#111111")


def play(p, seats, rng):
    """A slide into a bath of balls, a climbing frame, a rocking horse, building blocks, a telescope at the round end."""
    for i, x in enumerate(np.arange(-GX + .35, GX - .1, .7)):                       # a floor like a rainbow
        c = ("#ff8f8f", "#ffc27a", "#ffe98a", "#a8e39a", "#93d6ff", "#c7a9ff")[i % 6]
        p.box(x - .35, x + .35, -W + .08, W - .08, FLOOR, FLOOR + .014, "stof", c, 0)
    # the bath of balls: in the front half of the carriage, right of the aisle
    a, b = 4.9, 8.2
    p.box(a, b, .20, 1.40, FLOOR, FLOOR + .10, "lak", "#3aa3e8", 0)
    for q in ((a, a + .09, .20, 1.40), (b - .09, b, .20, 1.40), (a, b, .20, .29), (a, b, 1.31, 1.40)):
        p.box(*q, FLOOR, FLOOR + .56, "stof", "#ffd23f", .04)
    n = 520
    q = np.stack([rng.uniform(a + .15, b - .15, n), rng.uniform(.36, 1.25, n), FLOOR + .36 + rng.uniform(-.1, .10, n)], 1)
    ball = Part().ball((0, 0, 0), .058, "gloss", WHITE, 9, 6)
    cols = np.array([rgb(c) for c in ("#ff4438", "#ffc91f", "#2fa8ff", "#42c84f", "#ff7fc0")])[rng.integers(0, 5, n)]
    p.put(ball, q, tint={"gloss": cols[:, :3]})
    # the slide comes down into it from a small tower
    tx = 3.2
    for x in (tx - .55, tx + .45):
        for y in (.35, 1.25):
            p.cyl((x, y, FLOOR), (x, y, FLOOR + 1.95), .035, "lak", "#e2342c", 12)
    p.box(tx - .58, tx + .48, .30, 1.30, FLOOR + 1.05, FLOOR + 1.11, "plankhout", "#e0a95e", .01)
    for y in (.35, 1.25):
        p.cyl((tx - .55, y, FLOOR + 1.62), (tx + .45, y, FLOOR + 1.62), .022, "messing", WHITE, 8)
    roofp = [(tx - .68, FLOOR + 1.92), (tx - .05, FLOOR + 2.40), (tx + .58, FLOOR + 1.92), (tx + .58, FLOOR + 1.97), (tx - .05, FLOOR + 2.46), (tx - .68, FLOOR + 1.97)]
    q_ = Part().plate(roofp, (), 0, 1.06, "stof", "#2f74d0"); p.put(q_, [(0, 1.33, 0)], R=side(1))
    t = np.linspace(0, 1, 16)
    px = tx + .48 + 1.95 * t
    pz = FLOOR + .58 + .52 * (1 - t) ** 1.4 * (1 + .2 * np.sin(t * 6.0))
    p.sweep([(x, .80, z) for x, z in zip(px, pz)], [(-.30, .16), (-.26, .16), (-.24, .03), (-.15, .0), (.15, .0), (.24, .03), (.26, .16), (.30, .16), (.28, -.02), (.15, -.04), (-.15, -.04), (-.28, -.02)][::-1], "gloss", "#ff9a1f", True, up=(0, 0, 1))
    for k in range(4):                                           # the ladder
        p.box(tx - .62, tx - .56, .45, 1.15, FLOOR + .2 + k * .25, FLOOR + .24 + k * .25, "hout", WOOD, .008)
    # left: building blocks and a rocking horse, soft cubes
    for k in range(26):
        s = rng.choice([.16, .22, .28])
        x, y = rng.uniform(4.4, 8.0), rng.uniform(-1.25, -.55)
        p.box(x - s / 2, x + s / 2, y - s / 2, y + s / 2, FLOOR + .014, FLOOR + .014 + s, "gloss", ("#ff4438", "#ffc91f", "#2fa8ff", "#42c84f", "#a36bff")[rng.integers(5)], .02, rotz(rng.uniform(0, 1.5)))
    for i, (w, col) in enumerate(((.42, "#ff4438"), (.34, "#ffc91f"), (.26, "#2fa8ff"), (.18, "#42c84f"))):              # a tower of them
        z = FLOOR + .014 + sum((.42, .34, .26, .18)[:i])
        p.box(3.4 - w / 2, 3.4 + w / 2, -.95 - w / 2, -.95 + w / 2, z, z + w, "gloss", col, .03, rotz(.3 * i))
    horse(p, 1.4, -.86)
    # benches to look out of the windows, books on a shelf
    for x in (-.6, -2.4, -4.2):
        for s in (-1, 1):
            sofa(p, x + .30, s * .92, .70, -1 if s > 0 else 1, ("#7d54c9", "#1f8f94", "#e2342c")[int(abs(x)) % 3], seats)
    for s in (-1, 1):
        p.box(-6.3, -5.0, min(s * 1.12, s * 1.38), max(s * 1.12, s * 1.38), FLOOR, FLOOR + .74, "hout", WOOD, .015)
        for z in (.06, .40):
            x = -6.22
            while x < -5.15:
                w = rng.uniform(.03, .06)
                h = rng.uniform(.20, .29)
                p.box(x, x + w, min(s * 1.09, s * 1.3), max(s * 1.09, s * 1.3), FLOOR + z, FLOOR + z + h, "lak", ("#e2342c", "#2f74d0", "#ffc91f", "#42a84f", "#7d54c9", "#ff8a3a")[rng.integers(6)], .004)
                x += w + .004
        teddy(p, -5.4, s * 1.25, FLOOR + .74, "#b5793f" if s > 0 else "#f0e2c8")
    # the round end: a sofa in a half circle, a telescope
    for k, a in enumerate(np.linspace(-1.05, 1.05, 7)):
        c = np.array([-GX - .35 - 1.0 * math.cos(a), 1.02 * math.sin(a), FLOOR])
        q = Part(); q.box(-.24, .24, -.24, .24, .10, .44, "stof", "#e2342c", .06); q.box(-.30, -.16, -.25, .25, .40, .82, "stof", "#e2342c", .05)
        p.put(q, [c], yaw=a)
        if k in (1, 5):
            seats.append((c[0], c[1], FLOOR + .45, math.degrees(a)))
    c = np.array([-GX - .5, 0, FLOOR])
    for a in (0, 2.1, 4.2):
        p.cyl(c + [0, 0, .95], c + [.30 * math.cos(a), .30 * math.sin(a), 0], .016, "hout", WOOD, 8)
    q = Part(); turned(q, [(.03, -.38), (.045, -.36), (.045, -.10), (.055, -.09), (.055, .20), (.07, .21), (.07, .42), (.055, .43), (.055, .38), (.01, .37)], (0, 0, 0), "x", "messing", WHITE, 20)
    p.put(q, [c + [0, 0, 1.04]], R=rotz(PI) @ roty(-.25))


def horse(p, x, y):
    c, d = "#f2e3c6", "#c9502c"
    b = Part()
    b.put(Part().ball((0, 0, 0), 1., "lak", c, 18, 11), [(0, 0, .52)], scale=np.array([[.34, .13, .15]]))
    b.sweep([(.24, 0, .56), (.36, 0, .78), (.42, 0, .92)], [(.07 * math.cos(t), .09 * math.sin(t)) for t in np.linspace(0, 2 * PI, 11)[:-1]], "lak", c, True, up=(0, 1, 0))
    b.put(Part().ball((0, 0, 0), 1., "lak", c, 14, 9), [(.50, 0, .92)], scale=np.array([[.15, .065, .075]]))
    b.put(Part().ball((0, 0, 0), 1., "stof", d, 12, 7), [(.30, 0, .82)], R=roty(-.9), scale=np.array([[.20, .03, .06]]))
    b.pipe([(-.32, 0, .56), (-.46, 0, .50), (-.50, 0, .30)], .03, "stof", d, 8)
    for s in (-1, 1):
        for q in (-.22, .22):
            b.cyl((q, s * .09, .48), (q * 1.7, s * .15, .12), .032, "lak", c, 9)
        b.pipe([(-.62, s * .15, .20), (-.4, s * .15, .08), (0, s * .15, .035), (.4, s * .15, .08), (.62, s * .15, .20)], .026, "lak", d, 8)
        b.cyl((.44, s * .055, .98), (.43, s * .065, 1.04), .016, "lak", c, 6, .002)
        b.ball((.52, s * .062, .94), .012, "gloss", INK, 6, 4)
    b.box(-.12, .12, -.12, .12, .62, .68, "stof", "#2f74d0", .02)
    p.put(b, [(x, y, FLOOR + .014)])


def teddy(p, x, y, z, col):
    for q, r in (((0, 0, .11), .11), ((0, 0, .27), .085)):
        p.ball((x + q[0], y + q[1], z + q[2]), r, "stof", col, 14, 9)
    for e in (-1, 1):
        p.ball((x + e * .065, y, z + .345), .032, "stof", col, 8, 6)
        p.ball((x + e * .11, y - .04 * math.copysign(1, y), z + .05), .045, "stof", col, 9, 6)
        p.ball((x + e * .12, y - .02 * math.copysign(1, y), z + .17), .038, "stof", col, 9, 6)
        p.ball((x + e * .03, y - .075 * math.copysign(1, y), z + .285), .010, "gloss", INK, 6, 4)
    p.ball((x, y - .08 * math.copysign(1, y), z + .26), .022, "gloss", INK, 7, 5)


# ================================================================== the engine and the round end
def nose(**kw):
    S = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))
    return Nose(6.3, 11.0, W + .012, 3.92, .40, 4.0, wide=lambda u: (1 - u ** 3.2) ** .5, high=lambda u: 1 - .47 * S((u - .10) / .34) - .53 * np.clip((u - .30) / .70, 0, 1) ** 3.4, tip=1.40, tipbot=.66)


def engine(parts, seats):
    p, g = parts["Zon"], parts["ZonGlas"]
    x0, x1 = -11.0, 6.3
    n = nose()
    q = n.at(np.zeros(121), np.linspace(-.62, PI + .62, 121))[:, 1:]
    mir = [(a, b) for a, b in q]
    p.sheet(np.array([[(x, a, b) for a, b in mir] for x in (x0, x1)]), "lak", RED, None, True, flip=True)
    for s in (-1, 1):                                            # painted bands: cream along the middle with gold edges, and over the roof
        for z0, z1, m, c, o in ((1.62, 2.72, "lak", CRM, .006), (1.585, 1.625, "messing", WHITE, .010), (2.715, 2.755, "messing", WHITE, .010)):
            r = [(a + (o if a > 0 else -o), b) for a, b in q if z0 - .02 <= b <= z1 + .02 and s * a > 1]
            zz = np.linspace(z0, z1, 6)
            r = np.array(sorted(r, key=lambda v: v[1]))
            yy = np.interp(zz, r[:, 1], r[:, 0]) if len(r) > 1 else np.full(6, s * (W + .018))
            p.sheet(np.array([[(x, a, b) for a, b in zip(yy, zz)] for x in (x0, x1)]), m, c, None, True, flip=s > 0)
        for x in (-8.6, -6.2, -3.8, -1.4, 1.0):                    # portholes, lit from inside
            ring_p(p, x, s, W + .02, 2.17, .36)
        write_on(p, "ZONNETREIN", (-3.8, s * (W + .016), 1.17), (s, 0, 0), (0, 0, 1), .30, .012, "messing", rgb(WHITE), FONT, spacing=1.2)
        sun(p, 3.0, s, W + .012, 2.17, .46)
        rail(p, [(4.4, s * (W + .07), 1.2), (4.4, s * (W + .07), 2.8)], .018, (0, 1), (0, -s * .08, 0))
        rail(p, [(5.5, s * (W + .07), 1.2), (5.5, s * (W + .07), 2.8)], .018, (0, 1), (0, -s * .08, 0))
        plaat(p, rrect(4.52, 5.38, 1.12, 3.02, .12), [rrect(4.56, 5.34, 1.16, 2.98, .09)], W + .03, s, .04, "messing", WHITE)
        plaat(p, rrect(4.70, 5.20, 2.0, 2.72, .10), (), W + .028, s, .02, "darkglass", "#33434d")
        for k in range(3):
            z = .42 + k * .24
            p.box(4.6, 5.3, min(s * 1.1, s * (W + .06)), max(s * 1.1, s * (W + .06)), z, z + .03, "ijzer", "#c9a227", .006)
    # its back wall
    plaat(p, [(a, b) for a, b in mir], (), 0, -1, .06, "lak", "#7c1512", None, x0)
    for i in range(5):
        plaat(p, rrect(-.62, .62, FLOOR - .12, 3.18, .12), [rrect(-.48, .48, FLOOR, 3.04, .08)], 0, 1, .05, "ijzer", "#2a2d31", None, x0 - .03 - i * .10)
    p.box(x0, x1, -1.2, 1.2, .5, .9, "ijzer", "#3a2a22", 0)
    # the roof as he sees it: fans that turn in the game, a gold sun, horns, exhaust
    for x in (-8.4, -5.6):
        turned(p, [(.62, -.05), (.66, .06), (.60, .08), (.58, .02), (.02, .02)], (x, 0, 3.92), "z", "lak", CRM, 40)
        for t in range(9):
            a = t / 9 * 2 * PI
            p.box(-.52, .52, -.018, .018, 0, .02, "messing", WHITE, 0, None) if False else p.cyl((x, 0, 3.985), (x + .6 * math.cos(a), .6 * math.sin(a), 3.985), .010, "messing", WHITE, 5)
    roofsun(p, 1.6, 3.93)
    for y in (-.32, .32):
        p.box(-2.6, -1.6, y - .12, y + .12, 3.80, 4.08, "lak", "#7c1512", .05); p.box(-2.5, -1.7, y - .07, y + .07, 4.075, 4.09, "kool", "#141414", 0)
    for y in (-.22, .22):
        q_ = Part(); turned(q_, [(.03, -.30), (.035, 0), (.05, .14), (.09, .26), (.095, .28), (.03, .12)], (0, 0, 0), "x", "messing", WHITE, 20)
        p.put(q_, [(5.6, y, 4.03)]); p.cyl((5.5, y, 3.86), (5.5, y, 4.02), .03, "messing", WHITE, 10)
    # the nose
    ws = [(.285, PI / 2, .172, .797, 4.0)]                       # one pane from side to side (a post in the middle stood before the view); high and deep: from his place he sees the rails from twelve metres on
    n.skin(p, "lak", RED, ws, nu=72, nv=144, two="both")
    u = 1 - (1 - np.linspace(0, 1, 44)) ** 1.8
    side_ = lambda s, v: v if s > 0 else PI - v
    def ang(z, u_=0.):                                           # the angle at which the skin stands at height z, at the start of the nose
        v = np.linspace(-1.2, 1.4, 400); return np.interp(z, n.at(np.full(400, u_), v)[:, 2], v)
    lo, hi = ang(1.62), ang(2.72)
    for s in (-1, 1):
        k = u ** 1.6
        a, b = lo + (-.10 - lo) * k, hi + (.42 - hi) * k
        for m, c, e0, e1, o in (("lak", CRM, a, b, .006), ("messing", WHITE, a - .02, a + .012, .012), ("messing", WHITE, b - .012, b + .02, .012)):
            v0, v1 = side_(s, e0), side_(s, e1)
            n.ribbon(p, m, c, u, v0 if s > 0 else v1, v1 if s > 0 else v0, o, 9 if m == "lak" else 3)
        n.patch(p, "messing", WHITE, .865, side_(s, .16), .062, .30, 2., .012, 15)                      # two round lamps
        n.patch(p, "lamp", rgb("#fff3cf"), .866, side_(s, .16), .046, .22, 2., .026, 13)
        n.patch(p, "lamp", rgb("#ff3524"), .955, side_(s, -.42), .018, .07, 2., .016, 9)
    for w in ws:
        n.frame(p, "messing", WHITE, *w[:4], w[4], .016, .94, 1.06, 160, sv=.372)
        n.rim(p, "messing", WHITE, *w, k=160, sv=.372)
        n.patch(g, "glas", rgb("#cfe0e4"), *w[:4], w[4], .004, 41)
    c = n.at(.80, PI / 2); lp = Part()                           # the lamp on the bonnet, low enough to look over
    turned(lp, [(.05, -.42), (.20, -.36), (.255, -.20), (.27, .10), (.31, .12), (.31, .19), (.27, .20), (.25, .16)], (0, 0, 0), "x", "messing", WHITE, 36)
    turned(lp, [(.26, .17), (.16, .21), (.01, .225)], (0, 0, 0), "x", "lamp", rgb("#fff3cf"), 30)
    p.put(lp, [(c[0] + .08, 0, c[2] + .06)], scale=.78)
    p.box(9.7, 10.9, -.75, .75, .34, .66, "messing", WHITE, .08)
    for y in np.linspace(-.6, .6, 7):
        p.box(10.88, 10.93, y - .03, y + .03, .28, .70, "lak", RED, .01)
    # inside the cab
    p.plate([(4.0, -1.38), (7.6, -1.36), (8.9, -1.16), (9.6, -.9), (9.6, .9), (8.9, 1.16), (7.6, 1.36), (4.0, 1.38)], (), FLOOR + .62, .10, "plankhout", "#a9743f")
    k = Part(); desk(k, 0, 0, None, "#5c2f1a", GLD, WOOD, "#c4211d"); p.put(k, [(7.30, 0, .60)], scale=.92)
    xs = np.linspace(7.95, 9.0, 12)                               # the shelf between the desk and the glass, of wood, with a gold edge; a sunflower stands on it
    def half(x, z):
        v = np.linspace(-.3, PI / 2, 200); q = n.at(np.full(200, (x - 6.3) / 4.7), v); return float(np.interp(z, q[:, 2], q[:, 1])) - .07
    p.sheet(np.array([[(x, f * max(.05, half(x, 2.50)), 2.50 - .06 * f * f) for f in np.linspace(-1, 1, 15)] for x in xs]), "hout", WOOD, None, True, flip=False, two=True)
    p.sheet(np.array([[(7.95, f * half(7.95, 2.50), z - .06 * f * f) for f in np.linspace(-1, 1, 15)] for z in (2.30, 2.505)]), "messing", WHITE, None, True, two=True)
    turned(p, [(.055, 0), (.075, .10), (.065, .10), (.05, .02)], (8.12, .78, 2.46), "z", "gloss", "#ffffff", 18)
    p.cyl((8.12, .78, 2.55), (8.12, .78, 2.73), .008, "lak", "#3f9a3c", 7)
    for k in range(12):
        a_ = k / 12 * 2 * PI; p.ball((8.105, .78 + .062 * math.cos(a_), 2.77 + .062 * math.sin(a_)), .024, "lak", "#ffc62e", 9, 6)
    p.ball((8.10, .78, 2.77), .045, "lak", "#6b3d1e", 12, 8)
    plaat(p, [(a * .97, b - .05) for a, b in mir if b > FLOOR + .2], [rrect(-.40, .40, FLOOR + .32, 3.1, .06)], 0, 1, .05, "hout", WOOD, None, 4.1)
    p.sheet(np.array([[(x, a * .97, b - .05) for a, b in mir if b > 1.2] for x in (4.1, 6.4)]), "lak", CRM, None, True, flip=False)
    for x in (-8.5, 8.5):
        bogie(p, x, WHEEL, 2.5, "#3a2a22", GLD)
    under(p, -6.2, 6.2)


def ring_p(p, x, s, y, z, r):
    plaat(p, circle(x, z, r * 1.22, 36), [circle(x, z, r, 36)], y + .02, s, .04, "messing", WHITE)
    plaat(p, circle(x, z, r * 1.02, 32), (), y, s, .01, "glowpaint", rgb("#8fb7c4", .55))
    rivets(p, [(x + r * 1.11 * math.cos(t), s * (y + .02), z + r * 1.11 * math.sin(t)) for t in np.arange(10) / 10 * 2 * PI], (0, s, 0), .02, "messing", WHITE)


def roofsun(p, x, z, r=1.05):
    """The same gold sun, large, on top of the roof."""
    q = Part()
    q.plate(circle(0, 0, r * .50, 36), (), .035, .06, "messing", WHITE)
    for k in range(16):
        a = k / 16 * 2 * PI
        l = r if k % 2 else r * .8
        d, m = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        q.plate(np.array([d * r * .58 + m * r * .085, d * l, d * r * .58 - m * r * .085])[::-1], (), .03, .05, "messing", WHITE)
    p.put(q, [(x, 0, z)])


def roundend(p, g):
    """The last carriage ends in a half circle of windows with a brass railing."""
    x0 = -9.0
    R = W
    a = np.linspace(-PI / 2, PI / 2, 25)
    ring_ = lambda k, z: np.array([(x0 - k * 1.95 * math.cos(t), -k * R * math.sin(t), z) for t in a])
    for z0, z1, m, c in ((.95, 1.50, "lak", RED), (1.50, ZS, "lak", CRM)):
        p.sheet(np.array([ring_(1, z0), ring_(1, z1)]), m, c, None, True, two=False, flip=True)
        p.sheet(np.array([ring_(.965, z0), ring_(.965, z1)]), "hout", WOOD, None, True, flip=False)
    p.sheet(np.array([ring_(1.0, .95), ring_(.97, .78), ring_(.90, .52), ring_(.82, .36)]), "lak", "#7c1512", None, True, two=True)
    p.plate([(q[0], q[1]) for q in ring_(.97, 0)], (), FLOOR, .15, "plankhout", "#b5824c")
    for z, w in ((ZS + .02, .045), (1.503, .02)):
        p.pipe(ring_(1.008, z), w, "messing", WHITE, 8)
    prof = [(1.0, ZS), (1.0, 2.6), (.965, 3.1), (.86, 3.5), (.66, 3.80), (.36, 3.98), (.02, TOP)]
    g.sheet(np.array([ring_(k, z) for k, z in prof]), "glas", rgb("#dfeff0"), None, True, flip=True)
    for t in np.linspace(-PI / 2, PI / 2, 9)[1:-1]:
        p.pipe([(x0 - k * 1.95 * math.cos(t), -k * R * math.sin(t), z) for k, z in prof], .026, "lak", CRM, 7)
    p.pipe(ring_(.90, 3.42), .02, "messing", WHITE, 7)
    q = [(x, y) for x, y in ((x0 - 1.95, .95),)]
    for s in (-1, 1):
        c = np.array([x0 - 1.95 * math.cos(.62), s * R * math.sin(.62), 1.22])
        p.ball(c, .10, "lamp", rgb("#ff3524"), 16, 10); p.pipe([c + [0, 0, 0] + np.array([0, .12 * math.cos(t), .12 * math.sin(t)]) for t in np.linspace(0, 2 * PI, 17)[:-1]], .02, "messing", WHITE, 6, loop=True)
    P = Part(); sun(P, 0, 1, .02, 0, .30)
    p.put(P, [(x0 - 1.95, 0, 1.24)], R=np.array([[0, -1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]) @ np.diag([1.0, 1, 1]))
    p.box(x0 - 2.3, x0 - 1.8, -.08, .08, .62, .84, "ijzer", INK, .02)


def make(parts, seats):
    rng = np.random.default_rng(21)
    engine(parts, [])
    for name, fill in (("ZonTuin", garden), ("ZonIJs", icebar), ("ZonSpeel", play)):
        q = []
        tail = name == "ZonSpeel"
        shell(parts[name], parts[name + "Glas"], -9.0 if tail else -11.25, 11.25, tail)
        if tail:
            roundend(parts[name], parts[name + "Glas"])
        fill(parts[name], q, rng)
        seats["Panorama" + name[3:]] = q
    snel_blu, snel.BLU = snel.BLU, RED
    leaf(parts["ZonDeur"])
    snel.BLU = snel_blu


def views(parts, out):
    def dressed(name, doors, bog=(-8.75, 8.75)):
        it = [(parts[name], (0, 0, 0)), (parts[name + "Glas"], (0, 0, 0))] + [(parts["Wiel"], (x + d, 0, WHEEL)) for x in bog for d in (-1.25, 1.25)]
        for d in doors:
            for s in (-1, 1):
                for k in (-1, 1):
                    it.append((parts["ZonDeur"], (d + k * DOOR / 2, s * (W + .02), FLOOR), 0. if s > 0 else PI))
        return it
    axle(parts["Wiel"], WHEEL, "disc", brake=True)
    look_at(scene(dressed("Zon", (), (-8.5, 8.5))), {"zon_a": ((20, 8.5, 3.0), (6.0, 0, 1.9), 48), "zon_b": ((-13, 7, 9.0), (3, 0, 2.2), 60), "zon_c": ((6.35, 0.34, 3.45), (16.35, 0.34, 2.04), 88)}, out, ground=-.2)
    look_at(scene(dressed("ZonTuin", (-DOORX, DOORX))), {"tuin_a": ((13, 8.0, 7.5), (1, 0, 1.6), 55), "tuin_b": ((-7.4, 0, 2.75), (3, 0, 2.0), 80)}, out, ground=-.2)
    look_at(scene(dressed("ZonIJs", (-DOORX, DOORX))), {"ijs_a": ((6, 7.0, 7.5), (0, 0, 1.6), 65), "ijs_b": ((-4.6, .4, 2.75), (3, -.5, 2.0), 80)}, out, ground=-.2)
    look_at(scene(dressed("ZonSpeel", (DOORX,))), {"speel_a": ((8, 7.0, 7.5), (2, 0, 1.6), 65), "speel_b": ((-18, 5.0, 4.5), (-7, 0, 2.0), 50)}, out, ground=-.2)
    del parts["Wiel"]
