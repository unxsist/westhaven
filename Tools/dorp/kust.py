"""The coast: the beach promenade with its pier, the tipping bucket, the beach bar. Boulevard and Pier lie in the axes of the world, measured from
(BeachX, BeachY, Ground): x east, y south; the bay lies to the south-west."""
from basis import *
from land import vel, balk_
from baan import band, glas_, tafeltje, parasol, schrijf, hoekig, schil
from goudhuis import fles
from bergtop import staaf

TURK, KORAAL, GEEL_, WIT, ROOD_, NAVY, TEAK, ZAND, GRIJS = "#1fb5b0", "#ff7f6a", "#ffd23a", "#f6f3ea", "#d8322b", "#1d4f7a", "#b98a5a", "#e6d2a0", "#8f989e"
# the middle of the boardwalk, eight metres wide, just behind the edge of the sand (tmp/strand.bin)
LOOP = ((-92, -72), (-73, -63), (-55, -52), (-39, -42), (-24, -31), (-10, -21), (5, -11), (17, -1), (29, 10), (41, 22), (54, 35), (65, 47), (76, 60), (87, 76), (96, 95), (102, 117), (107, 142))
PLEIN = (65., 47., 13.)                                    # where the road ends: a round square with a sun in it
PY, PIER0, PIER1, PH = 115., 98., -10., .06                 # the pier runs due west along y=PY
KOP = (-42., -10., 97., 133.)                               # its head: x0, x1, y0, y1
SPRONG = (-26., -44., 3.4, 4.)                              # the jump at its end: x0, x1, high, half wide


def kust_h(naam="strand", mx=2995., my=850., mz=3.):
    b = (DORP / "tmp" / (naam + ".bin")).read_bytes()
    nx, ny = np.frombuffer(b, np.int32, 2)
    x0, y0, s = np.frombuffer(b, np.float64, 3, 8)
    z = np.frombuffer(b, np.float32, nx * ny, 32).reshape(ny, nx)

    def H(x, y):
        u, v = np.clip((np.asarray(x, float) + mx - x0) / s, 0, nx - 1.001), np.clip((np.asarray(y, float) + my - y0) / s, 0, ny - 1.001)
        i, j = u.astype(int), v.astype(int)
        a, b_ = u - i, v - j
        return z[j, i] * (1 - a) * (1 - b_) + z[j, i + 1] * a * (1 - b_) + z[j + 1, i] * (1 - a) * b_ + z[j + 1, i + 1] * a * b_ - mz
    return H


def lijn_(stap, punten=LOOP):
    """Points along the promenade every `stap` metres, with their direction."""
    c = np.array(curve([(x, y, 0.) for x, y in punten], 60))[:, :2]
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(c, axis=0), axis=1))])
    t = np.arange(0, s[-1], stap)
    q = np.column_stack([np.interp(t, s, c[:, k]) for k in (0, 1)])
    d = np.gradient(q, axis=0)
    return q, d / np.linalg.norm(d, axis=1)[:, None], t


def boulevard():
    """Three hundred and seventy metres of teak with a white wave running through it, a seat wall towards the sand, a round square with a sun of stone."""
    p, rng = Part(), np.random.default_rng(995)
    c, d, s = lijn_(.30)
    n = np.column_stack([d[:, 1], -d[:, 0]])               # to the land
    z = PH + rng.uniform(-.004, .004, len(c))
    vrij = np.hypot(c[:, 0] - PLEIN[0], c[:, 1] - PLEIN[1]) > PLEIN[2] - .3
    golf = 1.5 * np.sin(s / 4.1) - .4
    for a, b, kl in ((-4., golf - .55, None), (golf - .54, golf + .54, WIT), (golf + .55, 4., None)):
        a, b = np.broadcast_to(a, len(c)), np.broadcast_to(b, len(c))
        for toon in range(4):                              # four shades of wood
            m = vrij & (rng.integers(0, 4, len(c)) == toon)
            A, B = c + n * a[:, None], c + n * b[:, None]
            balk_(p, np.column_stack([A, z - .03])[m], np.column_stack([B, z - .03])[m], (.285, .06), kl or tone(TEAK, (.86, .95, 1.03, 1.12)[toon]), rng)
    for e in (-4.12, 4.12):                                # beams along both sides
        q = c + n * e
        for k in range(0, len(c) - 10, 10):
            if vrij[k] and vrij[k + 10]:
                balk_(p, [(*q[k], .02)], [(*q[k + 10], .02)], (.22, .20), "#8a6440", rng)
    # the seat wall towards the sand, white with a rounded top, in pieces with openings between them
    c2, d2, s2 = lijn_(1.0)
    n2 = np.column_stack([d2[:, 1], -d2[:, 0]])
    muur = []
    for k in range(4, len(c2) - 12, 14):
        i = np.arange(k, k + 10)
        if (np.hypot(c2[i, 0] - PLEIN[0], c2[i, 1] - PLEIN[1]) < PLEIN[2] + 1.5).any():
            continue
        q = c2[i] - n2[i] * 4.75
        if (np.abs(q[:, 1] - PY) < 6.).any() and q[:, 0].max() > 80:
            continue
        p.sweep(np.column_stack([q, np.zeros(len(q))]), [(-.26, -.5), (.26, -.5), (.24, .36), (.17, .45), (0, .48), (-.17, .45), (-.24, .36)], "stuc", WIT, up=(0, 0, 1))
        p.sweep(np.column_stack([q, np.zeros(len(q))]), [(.255, .10), (.265, .10), (.262, .20), (.252, .20)], "gloss", TURK, up=(0, 0, 1)), p.sweep(np.column_stack([q, np.zeros(len(q))]), [(-.265, .10), (-.255, .10), (-.252, .20), (-.262, .20)], "gloss", TURK, up=(0, 0, 1))
        muur.append([[round(float(v), 2) for v in w] for w in q[::3]])
    # the square: a sun of stone, its rays in four colours
    R, m = PLEIN[2], 32
    ringen = [(0, 2.6, (GEEL_,)), (2.6, 3.1, (WIT,)), (3.1, 8.2, ("#f2b04a", "#f7e3b4", KORAAL, "#f7e3b4")), (8.2, 8.7, (WIT,)), (8.7, 12.2, (TURK, "#2f8fc0")), (12.2, R, (WIT,))]
    for r0, r1, kl in ringen:
        for k in range(m):
            t = np.linspace(2 * PI * k / m, 2 * PI * (k + 1) / m, 5)
            K = np.array([[(PLEIN[0] + r * math.cos(a), PLEIN[1] + r * math.sin(a), .07) for a in t] for r in np.linspace(max(r0, .01), r1 - .02, 3)])
            vel(p, "stone", K, rgb(tone(kl[k % len(kl)], rng.uniform(.93, 1.05))), None, om=True)
    p.lathe([(R + .25, -.2), (R + .25, .05), (R + .1, .09), (R - .03, .07)], "stone", "#d8d2c4", 96, (*PLEIN[:2], 0))
    (UIT / "ruw").mkdir(parents=True, exist_ok=True)
    (UIT / "ruw/boulevard.json").write_text(json.dumps(dict(muur=muur, midden=[[round(float(v), 2) for v in q] for q in c2[::6]])))
    return {"Boulevard": p}


def pier():
    """A pier of a hundred metres on crossed piles, white rails with lamps, and a wide head with a jump for whoever comes on wheels."""
    p, rng, H = Part(), np.random.default_rng(966), kust_h()
    x0, x1, y0, y1 = KOP
    def plank_(xa, xb, ya, yb):                              # boards across the way
        k = int(round((xb - xa) / .30))
        x = xa + (np.arange(k) + .5) * (xb - xa) / k
        z = PH - .035 + rng.uniform(-.004, .004, k)
        soort = rng.integers(0, 4, k)
        for toon in range(4):
            m = soort == toon
            balk_(p, np.column_stack([x[m], np.full(m.sum(), ya), z[m]]), np.column_stack([x[m], np.full(m.sum(), yb), z[m]]), (.285, .07), tone(TEAK, (.84, .94, 1.02, 1.1)[toon]), rng)
    plank_(x1, PIER0, PY - 4., PY + 4.), plank_(x0, x1, y0, y1)
    for y in (PY - 3.6, PY, PY + 3.6):
        balk_(p, [(x1, y, -.28)], [(PIER0, y, -.28)], (.26, .36), "#7a5a3c", rng)
    for y in np.arange(y0 + .4, y1, 4.4):
        balk_(p, [(x0 + .2, y, -.28)], [(x1, y, -.28)], (.26, .36), "#7a5a3c", rng)
    def paal_(x, y, r=.21, boven=-.4):
        g = float(H(x, y)) - 1.2
        if g < boven - .2:
            p.cyl((x, y, g), (x, y, boven), r, "wood", tone("#6a5038", rng.uniform(.88, 1.1)), 9)
            if g < -3.4:                                    # green where the tide comes
                p.cyl((x, y, -3.6), (x, y, -2.7), r + .012, "wood", "#41603a", 9)
        return g
    for x in np.arange(x1 + 3., PIER0 - 3., 5.5):
        g = [paal_(x, y) for y in (PY - 3.6, PY + 3.6)]
        balk_(p, [(x, PY - 4.2, -.52)], [(x, PY + 4.2, -.52)], (.26, .26), "#7a5a3c", rng)
        if min(g) < -2.2:
            lo = max(max(g) + 1.2, -3.0)
            for a, b in ((-3.6, 3.6), (3.6, -3.6)):
                balk_(p, [(x, PY + a, lo)], [(x, PY + b, -.7)], (.10, .20), "#7a5a3c", rng)
    for x in np.linspace(x0 + .8, x1 - .8, 6):
        balk_(p, [(x, y0 + .2, -.52)], [(x, y1 - .2, -.52)], (.26, .26), "#7a5a3c", rng)
        for y in np.linspace(y0 + .8, y1 - .8, 7):
            paal_(x, y)
    # rails: white posts, a red rail to hold, a cord half-way; open where the jump leaves and where one dives
    def hek(l):
        l = [np.array(v, float) for v in l]
        for a, b in zip(l[:-1], l[1:]):
            L = np.linalg.norm(b - a)
            k = max(1, int(round(L / 2.2)))
            for i in range(k + 1):
                q = a + (b - a) * i / k
                p.box(q[0] - .06, q[0] + .06, q[1] - .06, q[1] + .06, PH, PH + 1.02, "paint", WIT, .012), p.ball((*q, PH + 1.07), .075, "gloss", WIT, 9, 7)
            u = (b - a) / L
            p.pipe([(*(a), PH + .98), (*(b), PH + .98)], .05, "gloss", KORAAL, 8)
            for z in (.34, .66):
                p.pipe([(*a, PH + z), (*b, PH + z)], .022, "fabric", "#e8dcc0", 6)
    HEK = [[(PIER0 - 2., PY - 3.9), (x1, PY - 3.9), (x1, y0 + .1), (x0 + .1, y0 + .1), (x0 + .1, PY - SPRONG[3] - .4)], [(PIER0 - 2., PY + 3.9), (x1, PY + 3.9), (x1, y1 - .1), (-15.2, y1 - .1)], [(-19.2, y1 - .1), (x0 + .1, y1 - .1), (x0 + .1, PY + SPRONG[3] + .4)]]
    for l in HEK:
        hek(l)
    # lamps with globes on curls, a string of flags between them
    for k, x in enumerate(np.arange(x1 + 8., PIER0 - 4., 16.)):
        for sg in (-1, 1):
            y = PY + sg * 3.75
            p.cyl((x, y, PH), (x, y, PH + 3.6), .06, "paint", NAVY, 10, .045), p.lathe([(0, 0), (.17, 0), (.15, .12), (.07, .25)], "paint", NAVY, 14, (x, y, PH)), p.ball((x, y, PH + 3.82), .22, "lamp", rgb("#ffe2ae"), 16, 12), p.lathe([(0, 0), (.10, 0), (.13, .08), (.10, .10)], "gloss", GEEL_, 12, (x, y, PH + 3.55))
    # the jump: boards bent up, stripes and arrows on it
    a, b, hoog, hb = SPRONG
    m = 26
    t = np.linspace(0, 1, m + 1)
    X, Z = a + (b - a) * t, PH + .02 + hoog * t
    for k in range(m):
        kl = (KORAAL, WIT)[(k // 2) % 2] if k > m - 7 else tone(TEAK, rng.uniform(.88, 1.1))
        balk_(p, [((X[k] + X[k + 1]) / 2, PY - hb, (Z[k] + Z[k + 1]) / 2 - .05)], [((X[k] + X[k + 1]) / 2, PY + hb, (Z[k] + Z[k + 1]) / 2 - .05)], (abs(X[1] - X[0]) * 1.01, .10), kl, rng, "wood" if k <= m - 7 else "gloss")
    hel = hoog / abs(b - a)
    for k in range(3):                                      # three arrows
        x = a - 3.2 - k * 3.4
        for sg in (-1, 1):
            K = np.array([[(x + u, PY + sg * w, PH + .035 + hel * (a - x - u)) for u in (0., .7)] for w, x_ in ((0., 0), (1.7, 0))])
            K[1, :, 0] += 1.5
            K[1, :, 2] -= hel * 1.5
            vel(p, "gloss", K, rgb(GEEL_), None, om=sg > 0), vel(p, "gloss", K + [0, 0, -.002], rgb(GEEL_), None, om=sg < 0)
    for sg in (-1, 1):
        for x in np.linspace(a - 1.5, b + .5, 7):
            z = PH + hel * (a - x)
            p.cyl((x, PY + sg * (hb - .2), PH if x > x0 else -7.), (x, PY + sg * (hb - .2), z - .06), .10, "wood", "#7a5a3c", 8)
        balk_(p, [(a, PY + sg * hb, PH + .06)], [(b, PY + sg * hb, PH + hoog + .06)], (.12, .20), KORAAL, rng, "gloss")
    # the ladder out of the water
    for y in (y1 + .12,):
        for x in (-18.4, -16.):
            p.cyl((x, y, -4.2), (x, y, PH + 1.1), .06, "gloss", GEEL_, 9)
        for z in np.arange(-3.9, PH, .34):
            p.cyl((-18.4, y, z), (-16., y, z), .035, "gloss", GEEL_, 7)
    # where the slides end: a wall of fender boards with a wide ladder in the middle, so whoever swims back sees where to go
    xw = x0 - .12
    for k, y in enumerate(np.arange(122.7, 131.5, .36)):
        p.box(xw - .09, xw + .09, y - .165, y + .165, -4.3, -.06, "gloss" if 124.4 < y < 129.6 else "wood", (KORAAL, WIT)[(k // 2) % 2] if 124.4 < y < 129.6 else tone(TEAK, rng.uniform(.86, 1.08)), .02)
        p.box(xw - .1, xw + .1, y - .17, y + .17, -3.6, -2.75, "wood", "#41603a", .02)
    for z in (-.35, -1.9):
        p.box(xw - .16, xw + .16, 122.5, 131.6, z - .12, z + .12, "wood", "#7a5a3c", .02)
    for y in (125.2, 127., 128.8):
        p.cyl((xw - .34, y, -4.2), (xw - .34, y, PH + .95), .06, "gloss", GEEL_, 9), p.pipe([(xw - .34, y, PH + .95), (xw - .1, y, PH + 1.12), (xw + .35, y, PH + .95), (xw + .42, y, PH)], .06, "gloss", GEEL_, 9)
    for z in np.arange(-3.9, PH, .34):
        p.cyl((xw - .34, 125.2, z), (xw - .34, 128.8, z), .035, "gloss", GEEL_, 7)
    (UIT / "ruw/pier.json").write_text(json.dumps(dict(hek=[[list(map(float, q)) for q in l] for l in HEK])))
    return {"Pier": p}


GOLFGLIJ = ((0., 6.6), (1.2, 6.55), (3.2, 5.0), (5.4, 3.9), (7.2, 3.6), (9.4, 2.2), (11.6, 1.1), (13.4, .85), (15.6, -.6), (17.8, -1.55), (19.6, -1.75), (21.0, -1.55))      # metres out of the tower, height


def duiktoren():
    """A tower on the head of the pier with two waves of slides into the sea beside each other: who is first in the water? Front: where the stairs begin."""
    g = Huis("Duiktoren", 6.4, 16., 5010)
    p, rng = g.p, g.rng
    T, hb = 6.6, 2.5                                        # the floor, half its width; the tower stands at y -9.6 .. -13.6
    y0, y1 = -13.4, -9.4
    n = 22
    for k in range(n):                                      # the stairs, from the front backwards
        y, z = -.2 - k * .42, (k + 1) * T / n
        p.box(-1.1, 1.1, y - .44, y, z - .07, z, "wood", tone(TEAK, rng.uniform(.9, 1.1)), .01), g.doos(-1.1, 1.1, y - .43, y, z, max(0., z - .5), True)
    for s in (-1, 1):
        p.sweep([(s * 1.16, -.1, .1), (s * 1.16, y1, T - .12)], rect(-.05, .05, -.16, .10), "gloss", WIT, up=(0, 0, 1))
        p.pipe([(s * 1.16, -.1, 1.15), (s * 1.16, y1, T + 1.05)], .05, "gloss", KORAAL, 9)
        for k in range(0, n + 1, 3):
            y, z = -.1 - k * .42, .15 + k * T / n
            p.cyl((s * 1.16, y, z), (s * 1.16, y, z + 1.05), .035, "gloss", WIT, 8)
        for a, b in ((-.1, -3.2), (-3.2, -6.3), (-6.3, y1)):
            g.doos(s * 1.16 - .07, s * 1.16 + .07, b, a, T * -b / -y1 + 1.0, 0)
    for x in (-hb, hb):
        for y in (y0, y1):
            p.cyl((x, y, 0), (x, y, T + 3.1), .14, "gloss", WIT, 14), p.lathe([(0, 0), (.30, 0), (.30, .06), (.16, .14)], "steel", GRIJS, 16, (x, y, 0)), g.doos(x - .16, x + .16, y - .16, y + .16, T + 3.)
        for a, b in ((y0, y1), (y1, y0)):
            p.cyl((x, a, .3), (x, b, T - .4), .05, "gloss", TURK, 8)
    planken(p, -hb - .2, hb + .2, y0 - .2, y1 + .2, T, rng, "y", .22, TEAK, .1)
    g.doos(-hb - .2, hb + .2, y0 - .2, y1 + .2, T, T - .3, True)
    for a, b in (((-hb, y1), (-1.16, y1)), ((1.16, y1), (hb, y1)), ((-hb, y0), (-hb, y1)), ((hb, y0), (hb, y1)), ((-.24, y0), (.24, y0))):
        p.pipe([(*a, T + 1.05), (*b, T + 1.05)], .05, "gloss", KORAAL, 9), p.pipe([(*a, T + .55), (*b, T + .55)], .03, "gloss", WIT, 7)
        g.doos(min(a[0], b[0]) - .06, max(a[0], b[0]) + .06, min(a[1], b[1]) - .06, max(a[1], b[1]) + .06, T + 1.05, T)
    # the roof: a sail in two colours, a pennant
    for s in (-1, 1):
        K = np.array([[(s * hb * u, y0 + (y1 - y0) * v, T + 4.2 - 1.15 * u ** .8 - .35 * math.sin(PI * v) * u) for u in np.linspace(0, 1.12, 8)] for v in np.linspace(-.12, 1.12, 9)])
        for om in (False, True):
            vel(p, "fabric", K, rgb((TURK, GEEL_)[s > 0]), None, om=om)
    m = (0, (y0 + y1) / 2)
    p.cyl((*m, T + 4.1), (*m, T + 6.4), .04, "gloss", WIT, 8), p.ball((*m, T + 6.45), .11, "gloss", GEEL_, 10, 8)
    K = np.array([[(m[0], m[1] + .05 + 1.7 * u, T + 6.3 - v * .8 * (1 - u) - .4 * u + .06 * math.sin(u * 7)) for u in np.linspace(0, 1, 9)] for v in (0, .5, 1)])
    for om in (False, True):
        vel(p, "fabric", K, rgb(ROOD_), None, om=om)
    # two gutters full of waves
    G = np.array(curve([(0., y0 - a, z) for a, z in GOLFGLIJ], 44))
    pr = [(.62, .58), (.55, .58), (.48, .14), (.30, .0), (-.30, .0), (-.48, .14), (-.55, .58), (-.62, .58), (-.55, .06), (-.34, -.09), (.34, -.09), (.55, .06)]
    for s, kl in ((-1, ROOD_), (1, "#2f8fd8")):
        L = G + [s * 1.32, 0, 0]
        p.sweep(L, pr, "gloss", kl, up=(0, 0, 1), caps=False)
        for e in (-1, 1):
            p.pipe(L + [e * .585, 0, .60], .055, "gloss", WIT, 8)
        for k in (12, 22, 32):
            x, y, z = L[k]
            p.cyl((x, y, -9. if y < y0 - 5.4 else 0.), (x, y, z - .08), .09, "gloss", WIT, 10)
        p.box(s * 1.32 - .62, s * 1.32 + .62, y0 - .16, y0 - .06, T + 1.9, T + 2.35, "gloss", kl, .03)
        for i in range(1 if s < 0 else 2):
            p.box(s * 1.32 - .05 + (i - .5 * (s > 0)) * .22, s * 1.32 + .05 + (i - .5 * (s > 0)) * .22, y0 - .06, y0 - .04, T + 1.98, T + 2.27, "gloss", WIT, .01), p.box(s * 1.32 - .05 + (i - .5 * (s > 0)) * .22, s * 1.32 + .05 + (i - .5 * (s > 0)) * .22, y0 - .18, y0 - .16, T + 1.98, T + 2.27, "gloss", WIT, .01)
    g.plek.update(Glij1=(-1.32, y0, T), Glij2=(1.32, y0, T))
    g.lamp(0., (y0 + y1) / 2, T + 2.9, 500, "#ffe2ae", .3)
    return g.klaar()


def zeeprieel():
    """A round pavilion with an onion roof of glazed tiles at the end of the pier: ice cream inside, benches round it."""
    g = Huis("Zeeprieel", 11.6, 11.6, 5020)
    p, rng = g.p, g.rng
    c, R = (0., -5.8), 4.6
    p.lathe([(5.3, 0), (5.3, .16), (0, .16)], "stone", "#efe6d2", 48, (*c, 0)), g.doos(-5.2, 5.2, c[1] - 2.2, c[1] + 2.2, .16, 0, True), g.doos(-2.2, 2.2, c[1] - 5.2, c[1] + 5.2, .16, 0, True), g.doos(-3.8, 3.8, c[1] - 3.8, c[1] + 3.8, .16, 0, True)
    for k in range(8):
        t = 2 * PI * (k + .5) / 8
        x, y = c[0] + R * math.cos(t), c[1] + R * math.sin(t)
        p.lathe([(.24, 0), (.24, .12), (.15, .2), (.13, 2.7), (.2, 2.85), (.24, 3.0)], "gloss", WIT, 16, (x, y, .16)), g.doos(x - .17, x + .17, y - .17, y + .17, 3.1)
        t2 = 2 * PI * (k + 1.5) / 8                         # a curled arch from post to post
        A = np.array([(c[0] + (R - .0) * math.cos(t + (t2 - t) * u), c[1] + R * math.sin(t + (t2 - t) * u), 2.35 + .72 * math.sin(PI * u) ** .7) for u in np.linspace(0, 1, 13)])
        p.pipe(A, .045, "gloss", TURK, 8)
        if k not in (1, 5):                                 # benches between the posts, open to the front and to the sea
            a, b = t + .10, t2 - .10
            Q = np.array([(c[0] + (R - .35) * math.cos(v), c[1] + (R - .35) * math.sin(v), .16) for v in np.linspace(a, b, 7)])
            p.sweep(Q, rect(-.24, .24, .38, .46), "wood", TEAK, up=(0, 0, 1)), p.sweep(Q + [0, 0, 0], rect(-.05, .05, 0, .38), "gloss", WIT, up=(0, 0, 1))
            for q in Q[1::2]:
                g.doos(q[0] - .3, q[0] + .3, q[1] - .3, q[1] + .3, .62, 0, True)
    # the roof: rows of scales, turquoise, blue and gold
    prof = np.array(curve([(5.5, 3.05), (5.0, 3.42), (4.3, 3.95), (3.9, 4.7), (3.7, 5.4), (3.0, 6.2), (1.8, 6.9), (.8, 7.6), (.3, 8.6)], 27))[:, :2]
    kl = (TURK, "#2f8fc0", TURK, "#46c8bc", "#f2c84a", "#2f8fc0")
    for i in range(len(prof) - 1):
        r0, z0, r1, z1 = *prof[i], *prof[i + 1]
        p.lathe([(r0 + .035, z0 - .02), (r1, z1)], "gloss", kl[i % 6], 48, (*c, 0))
    p.lathe([(0, 3.02), (5.5, 3.05)], "paint", "#fdf6e4", 48, (*c, 0)), p.lathe([(5.5, 3.02), (5.58, 3.08), (5.5, 3.16)], "gloss", GEEL_, 48, (*c, 0))
    p.lathe([(.3, 8.55), (.42, 8.65), (.3, 8.8), (.12, 8.95), (.08, 9.6), (.0, 9.9)], "gloss", GOLD, 18, (*c, 0)), p.ball((*c, 9.35), .26, "gloss", GOLD, 16, 12)
    for k in range(24):                                     # lights along the eaves
        t = 2 * PI * k / 24
        p.ball((c[0] + 5.45 * math.cos(t), c[1] + 5.45 * math.sin(t), 2.93), .06, "lamp", rgb("#ffd9a0"), 8, 6)
    # the counter in the middle: tubs of ice, cones on top as tall as he is
    p.lathe([(1.35, .16), (1.35, 1.12)], "gloss", KORAAL, 32, (*c, 0)), p.lathe([(1.36, .3), (1.40, .34), (1.36, .38)], "gloss", WIT, 32, (*c, 0)), p.lathe([(1.5, 1.12), (1.52, 1.17), (1.5, 1.20), (.85, 1.20)], "gloss", WIT, 32, (*c, 0))
    p.lathe([(.85, 1.20), (.85, .3), (0, .3)][::-1], "gloss", "#fdf6e4", 28, (*c, 0)), g.doos(-1.4, 1.4, c[1] - 1., c[1] + 1., 1.2), g.doos(-1., 1., c[1] - 1.4, c[1] + 1.4, 1.2)
    for k, kleur in enumerate(("#ff9ec4", "#fff6d8", "#8a5230", "#a8e0a0", "#ffcf5a", "#9fd6f4", "#ff7f6a", "#c9a0ec")):
        t = 2 * PI * k / 8
        p.lathe([(.0, 0), (.17, .0), (.16, .07), (.08, .14), (0, .16)][::1], "gloss", kleur, 14, (c[0] + 1.16 * math.cos(t), c[1] + 1.16 * math.sin(t), 1.2))
    p.cyl((*c, .3), (*c, 1.5), .07, "gloss", WIT, 10)
    p.lathe([(.02, 1.5), (.34, 2.25), (.36, 2.28)], "wood", "#dca45c", 20, (*c, 0)), p.ball((c[0], c[1], 2.42), .36, "gloss", "#ff9ec4", 20, 14), p.ball((c[0], c[1], 2.80), .27, "gloss", "#fff6d8", 18, 12), p.ball((c[0], c[1], 3.0), .08, "gloss", ROOD_, 10, 8)
    g.plek.update(IJs=(0., c[1] + 2.1, .18))
    g.lamp(0., c[1], 2.8, 900, "#ffdca4", .5)
    return g.klaar()


def kiepemmer():
    """The tipping bucket: a splashing floor with flowers that rain, an arch of pipes, and high up a bucket as big as a car (its own model, IslandDorpShow.cpp)."""
    g = Huis("Kiepemmer", 14., 14., 5030)
    p, rng = g.p, g.rng
    c = (0., -7.)
    for r0, r1, kl in ((0, 1.6, "#ffffff"), (1.6, 2.9, "#8fd6ee"), (2.9, 4.3, "#4ab4dc"), (4.3, 5.6, "#2f8fc8"), (5.6, 6.6, WIT)):
        n = 44
        K = np.array([[(c[0] + (r + (.22 * math.sin(6 * a) if 0 < r < 6.5 else 0)) * math.cos(a), c[1] + (r + (.22 * math.sin(6 * a) if 0 < r < 6.5 else 0)) * math.sin(a), .045) for a in np.linspace(0, 2 * PI, n + 1)] for r in (max(r0, .01), (r0 + r1) / 2, r1)])
        vel(p, "gloss", K, rgb(kl), None, om=True)
    p.lathe([(6.85, -.1), (6.85, .05), (6.7, .08), (6.55, .045)], "stone", "#d8d2c4", 64, (*c, 0))
    # two arches of pipe that carry the axle at 6.4 m
    for s in (-1, 1):
        A = curve([(s * 2.35, c[1] - 2.6, 0), (s * 2.2, c[1] - 1.9, 3.4), (s * 2.05, c[1] - .3, 6.25), (s * 2.05, c[1] + .3, 6.25), (s * 2.2, c[1] + 1.9, 3.4), (s * 2.35, c[1] + 2.6, 0)], 40)
        p.pipe(A, .17, "gloss", (ROOD_, "#2f7fd0")[s > 0], 14)
        for y in (-2.6, 2.6):
            p.lathe([(0, 0), (.36, 0), (.36, .05), (.2, .12)], "steel", GRIJS, 18, (s * 2.35, c[1] + y, .045)), g.doos(s * 2.3 - .2, s * 2.3 + .2, c[1] + y - .2 - (y > 0) * .3, c[1] + y + .2 + (y < 0) * .3, 3.)
        p.cyl((s * 2.05 - .2, c[1], 6.4), (s * 2.05 + .2, c[1], 6.4), .26, "gloss", GEEL_, 20)
    p.pipe(curve([(3.2, c[1] - 3.4, 0), (3.2, c[1] - 3.0, 5.4), (2.4, c[1] - 1.7, 8.3), (.5, c[1] - .35, 8.6), (0, c[1] - .1, 8.25)], 30), .13, "gloss", "#35a24a", 12), g.doos(3.0, 3.4, c[1] - 3.6, c[1] - 2.9, 5.)      # the tap that fills it
    p.lathe([(.30, 7.98), (.16, 8.22), (.0, 8.24)], "gloss", GEEL_, 16, (0, c[1] - .1, 0))
    # flowers that rain, a frog, a gate of hoops
    for k, (x, y, h, kl) in enumerate(((-4.4, 1.6, 2.7, "#ff8ac0"), (4.3, 2.2, 3.1, GEEL_), (-3.6, -3.6, 3.4, KORAAL))):
        y += c[1]
        p.pipe(curve([(x, y, 0), (x + .1, y, h * .6), (x + .25, y + .3, h), (x + .3, y + .8, h - .1)], 14), .07, "gloss", "#35a24a", 10), g.doos(x - .15, x + .2, y - .15, y + .2, 2.2)
        q = Part()
        for i in range(7):
            t = 2 * PI * i / 7
            q.ball((.34 * math.cos(t), .34 * math.sin(t), 0), .21, "gloss", kl, 12, 8)
        q.ball((0, 0, .03), .22, "gloss", WIT, 14, 9)
        p.put(q, [(x + .3, y + .85, h - .22)], 0)
    for k in range(4):
        y = c[1] + 4.4 - k * .0
        A = [(-4.9 + k * .55 + 1.3 * math.cos(t) * 0, y - 1.3 * math.cos(t) - k * .3, .05 + 1.75 * math.sin(t)) for t in np.linspace(0, PI, 17)]
        p.pipe(A, .05, "gloss", (ROOD_, GEEL_, "#35a24a", "#2f7fd0")[k], 9)
    # the rope he pulls, on a post like a palm
    p.cyl((3.1, c[1] + 5.0, 0), (3.1, c[1] + 5.0, 3.3), .11, "gloss", TURK, 12), p.pipe([(3.1, c[1] + 5.0, 3.25), (2.5, c[1] + 4.6, 3.25)], .05, "gloss", TURK, 8), g.doos(2.98, 3.22, c[1] + 4.9, c[1] + 5.1, 3.2)
    p.cyl((2.5, c[1] + 4.6, 1.35), (2.5, c[1] + 4.6, 3.2), .025, "fabric", "#e8dcc0", 7), p.ball((2.5, c[1] + 4.6, 1.3), .11, "gloss", ROOD_, 12, 9), p.pipe([(2.5, c[1] + 4.6, 3.2), (.9, c[1] + .6, 6.2)], .02, "fabric", "#e8dcc0", 6)
    for a in np.linspace(.3, 2 * PI - .3, 9):
        p.lathe([(.11, .045), (.09, .10), (.03, .12)], "steel", GRIJS, 12, (c[0] + 5. * math.cos(a), c[1] + 5. * math.sin(a), 0))
    g.plek.update(Emmer=(2.3, c[1] + 5.2, .05), As=(0., c[1], 6.4))
    g.lamp(0., c[1] - .1, 7.92, 700, "#e4f2ff", .4)      # in the mouth of the tap
    return g.klaar()


def emmer():
    """The bucket itself: hangs on its axle (the origin, along x); its bottom is heavier, so it hangs upright until it is full."""
    p = Part()
    R, h = 1.55, 2.3
    p.lathe([(0, -1.35), (R * .70, -1.35), (R * .74, -1.30), (R, h - 1.35), (R * 1.05, h - 1.33), (R * 1.05, h - 1.24), (R * .97, h - 1.24), (R * .70, -1.24), (0, -1.24)], "gloss", ROOD_, 40)
    for z, k in ((-.75, .84), (.35, .965)):
        p.lathe([(R * k * .985 + .01, z - .10), (R * k + .035, z - .06), (R * (k + .02) + .035, z + .06), (R * (k + .02), z + .10)], "gloss", GEEL_, 40)
    q = Part()                                              # a laughing face on the front
    for s in (-1, 1):
        ell(q, (s * .45, 0, .35), (.20, .10, .22), WIT, "gloss", 16, 12), ell(q, (s * .43, .09, .33), (.10, .05, .11), "#20262c", "gloss", 12, 9)
    q.pipe([(.62 * math.cos(t), .02, .02 + .42 * math.sin(t)) for t in np.linspace(PI + .25, 2 * PI - .25, 15)], .055, "gloss", "#20262c", 9)
    p.put(q, [(0, R * .93, -.20)], 0)
    for s in (-1, 1):
        p.cyl((s * R * .8, 0, 0), (s * 2.05, 0, 0), .10, "steel", GRIJS, 14), p.lathe([(0, 0), (.24, 0), (.24, .08), (0, .08)], "steel", GRIJS, 18, (0, 0, 0)) if False else None
    p.lathe([(R * .92, .72), (0, .72)], "ijs", "#5ac4ea", 36)       # the water in it
    return {"Emmer": p}


def rieten(p, c, R, z, h, rng, lagen=5, col="#cda567"):
    """A round roof of reed in layers, ragged along every edge."""
    for k in range(lagen):
        u0, u1 = k / lagen, (k + 1) / lagen
        r0, r1 = R * (1 - u0) + .25, R * (1 - u1) * .98 + .05
        z0, z1 = z + h * u0 ** .9 - .12, z + h * u1 ** .9 + .04
        n = 72
        t = np.linspace(0, 2 * PI, n + 1)
        rr = r0 + rng.uniform(-.07, .07, n + 1)
        rr[-1] = rr[0]
        K = np.stack([np.column_stack([c[0] + r * np.cos(t), c[1] + r * np.sin(t), np.full(n + 1, zz)]) for r, zz in ((rr, z0), ((r0 + r1) / 2 + .06, (z0 + z1) / 2 + .06), (np.full(n + 1, r1), z1))])
        C = np.ones((3, n + 1, 4)) * rgb(tone(col, .92 + .05 * k))
        C[0, :, :3] *= rng.uniform(.72, .95, (n + 1, 1))
        vel(p, "riet", K, C, None, om=False)
        vel(p, "riet", np.stack([K[0], K[0] * [1, 1, 0] + [0, 0, z0 + .14] - np.column_stack([.45 * np.cos(t), .45 * np.sin(t), 0 * t])]), rgb(tone(col, .55)), None, om=True)
    return p


def strandbar():
    """A round bar of bamboo under a roof of reed, on trunks of palms; stools, coconuts, coloured lights, two steel drums in front."""
    g = Huis("Strandbar", 11., 13., 5040)
    p, rng = g.p, g.rng
    c, R = (0., -7.), 4.7
    planken(p, -4.9, 4.9, c[1] - 4.9, c[1] + 4.9, .10, rng, "y", .26, "#c79a66", .1) if False else p.lathe([(5.0, -.3), (5.0, .10), (0, .10)], "wood", "#c79a66", 40, (*c, 0))
    g.doos(-4.9, 4.9, c[1] - 2., c[1] + 2., .10, 0, True), g.doos(-2., 2., c[1] - 4.9, c[1] + 4.9, .10, 0, True), g.doos(-3.6, 3.6, c[1] - 3.6, c[1] + 3.6, .10, 0, True)
    for k in range(8):                                      # trunks of palms, each a little crooked
        t = 2 * PI * (k + .5) / 8
        a = np.array([c[0] + 4.1 * math.cos(t), c[1] + 4.1 * math.sin(t), .0])
        b = a + [rng.uniform(-.2, .2), rng.uniform(-.2, .2), 3.05]
        p.cyl(tuple(a), tuple(b), .15, "bark", "#8a6a48", 11, .12), g.doos(a[0] - .17, a[0] + .17, a[1] - .17, a[1] + .17, 3.)
        t2 = 2 * PI * (k + 1.5) / 8
        p.cyl((c[0] + 4.1 * math.cos(t), c[1] + 4.1 * math.sin(t), 2.95), (c[0] + 4.1 * math.cos(t2), c[1] + 4.1 * math.sin(t2), 2.95), .09, "bark", "#9a7a54", 9)
        p.cyl((c[0] + 5.1 * math.cos(t), c[1] + 5.1 * math.sin(t), 2.75), (c[0] + .15 * math.cos(t), c[1] + .15 * math.sin(t), 5.55), .06, "bark", "#9a7a54", 8)
    rieten(p, c, 5.7, 2.75, 3.1, rng)
    p.lathe([(.5, 5.7), (.62, 5.85), (.45, 6.1), (.0, 6.45)], "riet", "#b88f54", 18, (*c, 0))
    # the bar: bamboo upright, a top of one slab, open at the back
    n = 54
    for k in range(n):
        t = PI / 2 + (k + .5 - n / 2) * (2 * PI - .9) / n
        p.cyl((c[0] + 2.2 * math.cos(t), c[1] + 2.2 * math.sin(t), .10), (c[0] + 2.2 * math.cos(t), c[1] + 2.2 * math.sin(t), 1.12), .105, "wood", tone("#d8b46a", rng.uniform(.86, 1.1)), 8)
    T_ = np.array([(c[0] + 2.25 * math.cos(t), c[1] + 2.25 * math.sin(t), 1.12) for t in np.linspace(PI / 2 - (2 * PI - .9) / 2, PI / 2 + (2 * PI - .9) / 2, 46)])
    p.sweep(T_, [(-.36, 0), (.36, 0), (.40, .04), (.36, .08), (-.36, .08), (-.40, .04)], "gloss", "#a8703c", up=(0, 0, 1))
    for q in T_[1::4]:
        g.doos(q[0] - .32, q[0] + .32, q[1] - .32, q[1] + .32, 1.2)
    for k in range(9):                                      # stools like slices of fruit
        t = PI / 2 + (k - 4) * .56
        x, y = c[0] + 3.15 * math.cos(t), c[1] + 3.15 * math.sin(t)
        kl, bin_ = (("#e8432f", "#35a24a"), ("#ffd23a", "#f2b52a"), ("#a4d43a", "#5aa02c"), ("#ff9a3a", "#f07818"))[k % 4]
        p.cyl((x, y, .1), (x, y, .74), .045, "gloss", WIT, 8), p.lathe([(0, .72), (.24, .72), (.27, .76), (.27, .82), (.22, .84)], "gloss", bin_, 20, (x, y, 0)), p.lathe([(.22, .84), (0, .845)], "gloss", kl, 20, (x, y, 0)), g.doos(x - .2, x + .2, y - .2, y + .2, .84, 0, True)
    p.lathe([(.55, .1), (.55, 1.0), (.42, 1.02), (.42, 1.7), (.30, 1.72), (.30, 2.3), (0, 2.3)], "wood", "#b88a54", 20, (*c, 0)), g.doos(-.5, .5, c[1] - .5, c[1] + .5, 2.2)
    for r, z, n in ((.48, 1.02, 10), (.36, 1.72, 8), (.2, 2.3, 5)):
        for k in range(n):
            t = 2 * PI * k / n
            fles(p, c[0] + r * math.cos(t), c[1] + r * math.sin(t), z, rng)
    for k in range(6):                                      # coconuts with a straw and a little parasol
        t = PI / 2 + (k - 2.5) * .8
        x, y = c[0] + 2.28 * math.cos(t), c[1] + 2.28 * math.sin(t)
        p.lathe([(0, 0), (.07, .01), (.115, .07), (.12, .12), (.09, .17)], "bark", "#6b4a2c", 14, (x, y, 1.2)), p.lathe([(.088, .168), (0, .16)], "gloss", "#fffaf0", 12, (x, y, 1.2)), p.cyl((x, y, 1.3), (x + .06, y, 1.52), .01, "gloss", KORAAL, 5)
        p.lathe([(.11, .27), (0, .33)], "fabric", ("#ff8ac0", GEEL_, TURK)[k % 3], 8, (x - .04, y, 1.2)), p.cyl((x - .04, y, 1.3), (x - .04, y, 1.53), .006, "wood", "#d8b46a", 4)
    for k in range(22):                                     # coloured lights under the edge
        t = 2 * PI * k / 22
        p.ball((c[0] + 5.35 * math.cos(t), c[1] + 5.35 * math.sin(t), 2.52 + .10 * math.cos(6 * t)), .075, "lamp", rgb(("#ffd9a0", "#ff9a8a", "#a8e8d8", "#ffe27a")[k % 4]), 9, 7)
    # the steel drums on their stands
    for s in (-1, 1):
        x, y = s * .95, -.55
        p.lathe([(.46, .62), (.46, .98), (.48, 1.0), (.46, 1.0)], "steel", (KORAAL, TURK)[s > 0], 28, (x, y, 0)), p.lathe([(.0, .84), (.2, .86), (.38, .93), (.455, .995)][::-1], "steel", "#d2dade", 28, (x, y, 0))
        for i in range(7):
            t = 2 * PI * i / 7
            p.lathe([(.0, .012), (.07, .008), (.075, 0)][::-1], "steel", "#eef4f6", 12, (x + .30 * math.cos(t), y + .30 * math.sin(t), .892))
        for i in range(3):
            t = 2 * PI * i / 3 + .5
            p.cyl((x + .62 * math.cos(t), y + .62 * math.sin(t), 0), (x + .44 * math.cos(t), y + .44 * math.sin(t), .78), .022, "steel", GRIJS, 7)
        for e in (-1, 1):
            p.cyl((x + e * .08, y + .16, 1.02), (x + e * .16, y - .22, 1.03), .012, "wood", "#d8b46a", 6), p.ball((x + e * .16, y - .22, 1.03), .03, "rubber", ROOD_, 8, 6)
        g.doos(x - .42, x + .42, y - .42, y + .42, 1.0)
    schrijf_ = Part()
    p.box(-1.9, 1.9, c[1] + 5.80, c[1] + 5.88, 2.62, 3.32, "wood", "#8a5a34", .03)
    for e in (-1.5, 1.5):
        p.cyl((e, c[1] + 5.2, 3.15), (e, c[1] + 5.82, 3.2), .035, "bark", "#9a7a54", 7)
    schrijf(schrijf_, "ZONNEBAR", 3.2, .42, GEEL_)
    p.put(schrijf_, [(-1.6, c[1] + 5.88, 2.76)], 0)
    g.plek.update(Trom=(0., .55, .02), Bar=(0., c[1] + 3.4, .12))
    g.lamp(0., c[1], 2.6, 900, "#ffcf8a", .4), g.lamp(0., c[1] + 5.84, 2.36, 300, "#ffb27a", .3), hanglamp(p, 0., c[1] + 5.84, 2.36, 2.64, KORAAL)
    return g.klaar()


GEBOUWEN = (duiktoren, zeeprieel, kiepemmer, strandbar)
DINGEN = (boulevard, pier, emmer)
