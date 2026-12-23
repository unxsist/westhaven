"""The platform at sea (booreiland): a deck of green steel with a red edge and yellow rails on four striped legs, a lower deck with bright
pipes, a red and white drilling tower with a star, a house for the crew with an orange lifeboat, and a big red button.
Metres from the middle of the deck; z 0 is the deck, the sea lies at -27."""
import math
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
PI = math.pi
TOWER, HOUSE, KNOB = (-17.0, -18.0), (-22.0, 18.2), (0.0, 1.5)   # the button: from the middle of the tower, on its floor
FLOOR = 3.0


def plan():
    from schrijf import schrijf
    slabs = []
    s = lambda a, b, c, d, low, top: slabs.append((round((a + b) / 2, 3), round((c + d) / 2, 3), round((b - a) / 2, 3), round((d - c) / 2, 3), low, top))
    x, y = TOWER
    s(x - 4.4, x + 4.4, y - 4.4, y + 4.4, -.1, FLOOR)
    for a, b, c, d in ((-4.4, 4.4, -4.4, -4.2), (-4.4, 4.4, 4.2, 4.4), (-4.4, -4.2, -4.4, 4.4), (4.2, 4.4, -4.4, 1.7)):
        s(x + a, x + b, y + c, y + d, FLOOR - .2, FLOOR + 1.1)
    for a in (-3.4, 3.4):
        for b in (-3.4, 3.4):
            s(x + a - .22, x + a + .22, y + b - .22, y + b + .22, FLOOR, 9)
    s(x - .7, x + .7, y - .7, y + .7, FLOOR, 28)               # the well, the block and its pipe
    s(x + 1.3, x + 4.2, y - 4.2, y - 1.4, FLOOR, FLOOR + 2.7)  # the driller's cabin
    s(x - 3.6, x - 2.7, y - 3.1, y - 2.2, FLOOR, 14)           # the rack with pipes
    s(x + KNOB[0] - .45, x + KNOB[0] + .45, y + KNOB[1] - .4, y + KNOB[1] + .4, FLOOR, FLOOR + .95)
    s(x - 3.0, x + 3.0, y - 3.0, y + 3.0, 9.5, 17)
    s(x - 2.1, x + 2.1, y - 2.1, y + 2.1, 17, 29.4)
    x, y = HOUSE
    s(x - 7.45, x + 7.45, y - 3.65, y + 3.65, -.1, 6.8)
    s(x - 3.4, x + 3.4, y + 6.1, y + 8.7, 1.1, 3.6)            # the lifeboat
    x, y = TOWER
    stairs = [(x + 8.9, y + 2.8, 0, x + 4.3, y + 2.8, FLOOR, 1.0, .3)]
    nooks = [("boordek", 8, -8, 0, 0, 1.2), ("boorknop", x + KNOB[0], y + KNOB[1] + 1.05, FLOOR, -PI / 2, 1.7)]
    lamps = [(x + 6.5, y + 5.2, 3.6, 10, 1, .82, .55, 40), (HOUSE[0] + 1.2, HOUSE[1] - 5, 3.2, 9, 1, .8, .5, 34), (x, y + 1.5, 7.4, 9, 1, .9, .7, 60)]
    pieces = [("SM_PlekODek", False, 0, 0, 0, 0), ("SM_PlekOToren", False, *TOWER, 0, 0), ("SM_PlekOHuis", False, *HOUSE, 0, 0)]
    schrijf("rig.py", "IslandBoor.inl", "The platform at sea.", "boor_", ["inline constexpr double TowerX=%g, TowerY=%g, FloorZ=%g;" % (*TOWER, FLOOR)],
            [("Slab", "Slabs", slabs), ("Stair", "Stairs", stairs), ("Piece", "Pieces", pieces), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            'inline constexpr Inside BoorInside{"booreiland",RigX,RigY,RigDeck,boor_::Slabs,%d,boor_::Stairs,%d,nullptr,0,nullptr,0,boor_::Pieces,%d,nullptr,0,boor_::Lamps,%d,boor_::Nooks,%d};'
            % (len(slabs), len(stairs), len(pieces), len(lamps), len(nooks)))
    print("PLAN %d slabs" % len(slabs))


if "bpy" not in sys.modules and __name__ == "__main__":
    plan()
    raise SystemExit

from basis import *
RED, YELLOW, WHITE_, BLUE, INK, GREEN, ORANGE = "#d9271c", "#ffc21a", "#f2f3ef", "#1f6fd0", "#23262b", "#2f9a5a", "#ff6a13"
STEEL_, DECKS = "#7d8b95", ("#4d7f74", "#457469")
rng = np.random.default_rng(4150)
HX, HY, LX, LY = 33.0, 24.0, 26.0, 18.0


def ring(p, at, r, w, mat, col, axis=None, seg=18):
    q = Part()
    a = np.linspace(0, 2 * PI, seg + 1)[:-1]
    q.pipe([(math.cos(t) * r, 0, math.sin(t) * r) for t in a], w, mat, col, 8, loop=True)
    p.put(q, [at], axis or 0.)


def rail(p, a, b, step=2.0, col=YELLOW):
    a, b = np.array(a, float), np.array(b, float)
    n = max(1, round(np.linalg.norm(b - a) / step))
    t = np.linspace(0, 1, n + 1)[:, None]
    P = a + (b - a) * t
    p.cyls(P, P + [0, 0, 1.1], .045, "staal", col, 8)
    for z, r in ((1.1, .055), (.75, .03), (.4, .03)):
        p.cyl(a + [0, 0, z], b + [0, 0, z], r, "staal", col, 8)
    d = unit(b - a)
    p.box(min(a[0], b[0]) - .02 * abs(d[1]) - .01, max(a[0], b[0]) + .02 * abs(d[1]) + .01, min(a[1], b[1]) - .02 * abs(d[0]) - .01, max(a[1], b[1]) + .02 * abs(d[0]) + .01, a[2] + .01, a[2] + .16, "staal", col, 0)


def dek():
    p = Part()
    # plates of 3 by 3 metres, two greens; a yellow walk round the edge
    p.box(-HX, HX, -HY, HY, -.45, -.03, "staal", STEEL_, 0)
    for i in range(22):
        for k in range(16):
            x, y = -HX + i * 3, -HY + k * 3
            p.box(x + .015, x + 2.985, y + .015, y + 2.985, -.1, .012 if 0 else .0, "staal", tone(DECKS[(i + k) % 2], rng.uniform(.95, 1.05)), 0)
    e = 1.5
    for s in (-1, 1):
        p.box(-HX + e, HX - e, s * (HY - e) - .1, s * (HY - e) + .1, .0, .022, "paint", YELLOW, 0).box(s * (HX - e) - .1, s * (HX - e) + .1, -HY + e, HY - e, .0, .022, "paint", YELLOW, 0)
    # red edge beams with ribs, a white flange above and below
    for s in (-1, 1):
        y = s * HY
        p.box(-HX - .1, HX + .1, y - .12, y + .12, -2.3, -.05, "staal", RED, .02)
        p.box(-HX - .35, HX + .35, y - .35, y + .35, -.32, -.02, "staal", WHITE_, .04).box(-HX - .3, HX + .3, y - .3, y + .3, -2.5, -2.28, "staal", WHITE_, .04)
        for x in np.arange(-HX + 1.5, HX, 3):
            if abs(abs(x)) > 8.5:
                p.box(x - .06, x + .06, y - .3, y + .3, -2.3, -.3, "staal", RED, 0)
        x = s * HX
        p.box(x - .12, x + .12, -HY, HY, -2.3, -.05, "staal", RED, .02)
        p.box(x - .35, x + .35, -HY - .35, HY + .35, -.32, -.02, "staal", WHITE_, .04).box(x - .3, x + .3, -HY - .3, HY + .3, -2.5, -2.28, "staal", WHITE_, .04)
        for y in np.arange(-HY + 1.5, HY, 3):
            if abs(y) > 8.5:
                p.box(x - .3, x + .3, y - .06, y + .06, -2.3, -.3, "staal", RED, 0)
        rail(p, (-HX + .15, s * (HY - .15), 0), (HX - .15, s * (HY - .15), 0))
        if s < 0:
            rail(p, (s * (HX - .15), -HY + .15, 0), (s * (HX - .15), HY - .15, 0))
        else:                                                 # a gate in the east rail for the slide of the lifeboat (Tools/werf/boor.py)
            rail(p, (HX - .15, -HY + .15, 0), (HX - .15, -7.7, 0))
            rail(p, (HX - .15, -3.5, 0), (HX - .15, HY - .15, 0))
        for x in (-25.5, -7.5, 7.5, 22.5):                    # lifebuoys on the rail
            for f in (-1, 1):
                q = Part()
                for j in range(8):
                    a = np.linspace(j, j + 1, 5) * PI / 4
                    q.pipe([(math.cos(t) * .34, 0, math.sin(t) * .34) for t in a], .085, "gloss", ORANGE if j % 2 else "#ffffff", 9)
                p.put(q, [(x + f * .0, s * (HY + .02), .62)]) if f > 0 else None
    # beams under the deck
    for y in np.arange(-HY + 4, HY - 1, 5):
        p.box(-HX + .2, HX - .2, y - .3, y + .3, -2.2, -2.05, "staal", STEEL_, 0).box(-HX + .2, HX - .2, y - .08, y + .08, -2.1, -.4, "staal", STEEL_, 0)
    for x in np.arange(-HX + 5, HX - 1, 7):
        p.box(x - .25, x + .25, -HY + .2, HY - .2, -1.7, -1.55, "staal", STEEL_, 0).box(x - .07, x + .07, -HY + .2, HY - .2, -1.6, -.4, "staal", STEEL_, 0)
    # the lower deck hangs in a white cage
    Z, X, Y = -8.0, 25.0, 17.0
    p.box(-X, X, -Y, Y, Z - .35, Z, "staal", "#93a0a8", .03)
    for s in (-1, 1):
        rail(p, (-X + .1, s * (Y - .1), Z), (X - .1, s * (Y - .1), Z), 2.5)
        rail(p, (s * (X - .1), -Y + .1, Z), (s * (X - .1), Y - .1, Z), 2.5)
        for side in (0, 1):
            L, n = (X, 8) if side == 0 else (Y, 5)
            for i in range(n):
                a, b = -L + 2 * L * i / n, -L + 2 * L * (i + 1) / n
                m = lambda u, z: (u, s * Y, z) if side == 0 else (s * X, u, z)
                p.cyl(m(a, Z), m(b, -2.3) if i % 2 == 0 else m(b, Z), .17, "staal", WHITE_, 10) if 0 else p.cyl(m(a, Z if i % 2 == 0 else -2.3), m(b, -2.3 if i % 2 == 0 else Z), .16, "staal", WHITE_, 10)
                p.cyl(m(a, Z), m(a, -2.3), .13, "staal", WHITE_, 10)
    for k, (c, y, r) in enumerate(((RED, -9, .34), (YELLOW, -7.9, .26), (BLUE, -6.9, .30), (GREEN, -5.8, .34), ("#f2f3ef", 6.4, .42), (RED, 8.0, .24), (BLUE, 9.0, .36))):
        z = -3.7 - .1 * (k % 3)
        p.pipe([(-X - 1.2, y, z - 9), (-X - 1.2, y, z), (X * .6, y, z), (X * .6, y, Z + .2)], r, "staal", c, 14)
        for x in np.arange(-X + 1, X * .6, 4.6):
            p.cyl((x - .08, y, z), (x + .08, y, z), r * 1.45, "staal", c, 16)
    for y in (-1.8, 1.8):                                     # two tanks with a smile of hoops
        p.cyl((-9, y, Z + 1.7), (9, y, Z + 1.7), 1.45, "staal", WHITE_, 28).ball((-9, y, Z + 1.7), 1.45, "staal", WHITE_, 28, 14).ball((9, y, Z + 1.7), 1.45, "staal", WHITE_, 28, 14)
        for x in (-7, 0, 7):
            p.cyl((x - .15, y, Z + 1.7), (x + .15, y, Z + 1.7), 1.49, "staal", BLUE, 28)
    for x in (-20, -10, 0, 10, 20):
        for s in (-1, 1):
            p.ball((x, s * (Y + .1), Z + 2.6), .24, "glow", "#ffe0a0", 12, 8)
    # the legs: yellow, a white and red belt, a number, a ladder, rust and weed at the water
    for j, (s, t) in enumerate(((-1, -1), (1, -1), (1, 1), (-1, 1))):
        x, y = s * LX, t * LY
        q = Part()
        for z0, z1, c in ((-24.2, -14.6, YELLOW), (-14.6, -13.4, WHITE_), (-13.4, -12.2, RED), (-12.2, -11.0, WHITE_), (-11.0, -2.3, YELLOW)):
            q.lathe([(2.3, z0), (2.3, z1)], "staal", c, 36)
        for i in range(8):                                    # the paint gives way to rust, the rust to weed
            z0, z1 = -26.2 + i * .25, -26.2 + (i + 1) * .25
            v = rgb("#caa22a").copy()
            v[3] = 1 - .85 * (1 - i / 8)
            q.lathe([(2.3, z0), (2.3, z1)], "roest", v, 36)
        q.lathe([(2.38, -34), (2.42, -27.4), (2.36, -26.5), (2.3, -26.1)], "staal", "#41684a", 36)
        for z in (-24.0, -10.6, -2.9):
            q.lathe([(2.3, z - .18), (2.62, z - .18), (2.62, z + .18), (2.3, z + .18)], "staal", WHITE_, 36, hard=20)
        p.put(q, [(x, y, 0)])
        d = unit(np.array([s, t, 0.]))
        side = np.array([-d[1], d[0], 0.])
        for f in (-1, 1):
            p.cyl(np.array([x, y, -26.0]) + d * 2.62 + side * f * .32, np.array([x, y, -2.5]) + d * 2.62 + side * f * .32, .05, "staal", WHITE_, 8)
        zz = np.arange(-25.8, -2.6, .5)
        B = np.array([x, y, 0]) + d * 2.62
        p.cyls(np.column_stack([np.full(len(zz), B[0] - side[0] * .32), np.full(len(zz), B[1] - side[1] * .32), zz]), np.column_stack([np.full(len(zz), B[0] + side[0] * .32), np.full(len(zz), B[1] + side[1] * .32), zz]), .03, "staal", WHITE_, 6)
        q = Part().lathe([(1.30, .02), (1.30, .10), (.01, .10)], "gloss", BLUE, 32).lathe([(1.25, 0), (1.38, 0), (1.38, .14), (1.25, .14), (1.25, .08)], "gloss", WHITE_, 32, hard=20)
        a = np.array([[1, 0, 0], [0, 0, t], [0, -t, 0]], float) if t < 0 else np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float)
        words(p, str(j + 1), x, y + t * 2.56, -7.3, 2.1, WHITE_, .1, "gloss", 0., None, UP, -RIGHT if t < 0 else RIGHT)
        p.put(q, [(x, y + t * 2.32, -7.3)], R=np.array([[1, 0, 0], [0, 0, t], [0, -t, 0]], float))
    # braces between the legs
    for t in (-1, 1):
        for a, b in (((-LX, t * LY), (LX, t * LY)), ((t * LX, -LY), (t * LX, LY))):
            A, B = np.array([*a, 0.]), np.array([*b, 0.])
            M = (A + B) / 2
            p.cyl(A + [0, 0, -24], B + [0, 0, -24], .55, "staal", YELLOW, 16)
            for E in (A, B):
                p.cyl(E + [0, 0, -9.5], M + [0, 0, -23.8], .5, "staal", YELLOW, 16)
            p.ball(M + [0, 0, -23.9], .95, "staal", WHITE_, 18, 10)
    # the pipe that goes down to the bottom, in its guides
    x, y = TOWER
    p.cyl((x, y, -36), (x, y, 0), .55, "staal", "#59656d", 20)
    for z in (-2.6, -8.2, -15, -22):
        p.lathe([(.56, z - .25), (.85, z - .25), (.85, z + .25), (.56, z + .25)], "staal", YELLOW, 24, (x, y, 0), hard=20)
    # stairs from the lower deck to a landing just above the sea, round the south-east leg
    x0, y0 = LX - 6.5, LY + 2.2
    lv = [(x0, -8.0), (x0 - 9, -13.0), (x0, -18.0), (x0 - 9, -23.4)]
    for (xa, za), (xb, zb) in zip(lv[:-1], lv[1:]):
        n = 18
        for i in range(n):
            t = (i + .5) / n
            p.box(xa + (xb - xa) * t - .22, xa + (xb - xa) * t + .22, y0 - .5, y0 + .5, za + (zb - za) * t - .02, za + (zb - za) * t + .02, "staal", YELLOW, 0)
        for s in (-.52, .52):
            for h, r in ((0, .07), (.95, .045)):
                p.cyl((xa, y0 + s, za + h), (xb, y0 + s, zb + h), r, "staal", WHITE_, 8)
    for xa, za in lv:
        p.box(xa - 1.0, xa + 1.0, y0 - .9, y0 + .9, za - .12, za, "staal", "#93a0a8", .02)
        p.cyl((xa, y0, za), (xa, LY - 1.2, za + 1.2 if za > -20 else za), .12, "staal", WHITE_, 8)
    p.box(x0 - 14, x0 - 7.6, y0 - 1.4, y0 + 1.6, -23.7, -23.45, "staal", "#93a0a8", .03)
    for i in range(4):
        p.cyl((x0 - 13.4 + i * 1.9, y0 + 1.75, -26.6), (x0 - 13.4 + i * 1.9, y0 + 1.75, -23.0), .22, "rubber", INK, 12)
    return p


def toren():
    """The drilling tower: a raised floor with a little cabin, and a lattice in red and white up to the crown with the star."""
    p = Part()
    F, H, A, B = 3.0, 28.0, 3.4, 1.15
    p.box(-4.4, 4.4, -4.4, 4.4, F - .35, F, "staal", "#93a0a8", .04)
    for s in (-1, 1):
        for t in (-1, 1):
            p.box(s * 3.9 - .3, s * 3.9 + .3, t * 3.9 - .3, t * 3.9 + .3, 0, F - .3, "staal", RED, .03)
        for a, b in (((-3.9, s * 3.9, .2), (3.9, s * 3.9, F - .5)), ((s * 3.9, -3.9, .2), (s * 3.9, 3.9, F - .5))):
            p.cyl(a, b, .10, "staal", WHITE_, 8)
    rail(p, (-4.3, -4.3, F), (4.3, -4.3, F), 1.7)
    rail(p, (-4.3, 4.3, F), (4.3, 4.3, F), 1.7)
    rail(p, (-4.3, -4.3, F), (-4.3, 4.3, F), 1.7)
    rail(p, (4.3, -4.3, F), (4.3, 1.75, F), 1.7)
    for i in range(12):                                       # steps up to it, with a rail on both sides
        p.box(4.35 + (11 - i) * .38, 4.72 + (11 - i) * .38, 1.80, 3.80, .25 * (i + 1) - .05, .25 * (i + 1), "staal", YELLOW, .01)
    for y in (1.78, 3.82):
        p.cyl((8.9, y, .05), (4.35, y, F), .09, "staal", RED, 8).cyl((8.9, y, 1.05), (4.35, y, F + 1.05), .055, "staal", YELLOW, 8)
        for t in (0., .33, .67, 1.):
            p.cyl((8.9 - 4.55 * t, y, F * t), (8.9 - 4.55 * t, y, F * t + 1.05), .045, "staal", YELLOW, 8)
    half = lambda z: A + (B - A) * (z - F) / (H - F)
    lv = F + (H - F) * (1 - (1 - np.linspace(0, 1, 9)) ** 1.0)
    c4 = lambda z: [np.array([s * half(z), t * half(z), z]) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for i in range(8):
        lo, hi, col = c4(lv[i]), c4(lv[i + 1]), (RED, WHITE_)[i % 2]
        for k in range(4):
            p.cyl(lo[k], hi[k], .17, "staal", col, 10)
            a, b, c, d = lo[k], lo[(k + 1) % 4], hi[(k + 1) % 4], hi[k]
            p.cyl(d, c, .09, "staal", col, 8)
            if i > 1 or (i and k != 1) or (not i and k in (0, 3)):
                p.cyl(a, c, .07, "staal", col, 8).cyl(b, d, .07, "staal", col, 8)
    p.box(-1.6, 1.6, -1.6, 1.6, H, H + .3, "staal", YELLOW, .05)
    rail(p, (-1.5, -1.5, H + .3), (1.5, -1.5, H + .3), 1.0)
    rail(p, (-1.5, 1.5, H + .3), (1.5, 1.5, H + .3), 1.0)
    p.box(-.7, .7, -.5, .5, H + .3, H + 1.3, "staal", RED, .06)
    for s in (-1, 1):
        p.cyl((s * .45, -.62, H + .9), (s * .45, .62, H + .9), .42, "staal", YELLOW, 20)
    p.cyl((0, 0, H + 1.3), (0, 0, H + 2.6), .09, "steel", "#dfe4e8", 8)
    for s in (-1, 1):
        q = Part()
        upright(q, ster(1.25), [], 0, .16, "goud", WHITE)
        p.put(q, [(0, 0, H + 3.4)], 0 if s < 0 else PI)
    # guides for the block, a rack with pipes, the driller's cabin with a big window
    for s in (-1, 1):
        p.cyl((s * .62, 0, F), (s * .62, 0, H), .06, "steel", "#cfd4d8", 8)
    for i in range(9):
        p.cyl((-3.5 + (i % 3) * .3, -3.0 + (i // 3) * .3, F), (-1.4 + (i % 3) * .16, -1.2 + (i // 3) * .16, F + 15), .10, "staal", (BLUE, YELLOW, GREEN)[i % 3], 8)
    p.box(1.4, 4.1, -4.1, -1.5, F, F + 2.5, "staal", BLUE, .08).box(1.3, 4.2, -4.2, -1.4, F + 2.5, F + 2.7, "staal", WHITE_, .06)
    p.box(1.34, 1.42, -3.8, -1.8, F + 1.0, F + 2.2, "glowpaint", rgb("#bfe8ff", .7), .02).box(1.7, 3.8, -1.52, -1.42, F + 1.0, F + 2.2, "glowpaint", rgb("#bfe8ff", .7), .02)
    p.lathe([(.45, F - .02), (.75, F), (.75, F + .25), (.45, F + .3)], "staal", YELLOW, 24, hard=20)
    # the console with the big red button, on the floor beside the turning pipe
    x, y = KNOB
    p.box(x - .42, x + .42, y - .34, y + .34, F, F + .74, "gloss", YELLOW, .06)
    q = Part().box(-.5, .5, -.42, .42, -.06, .06, "gloss", INK, .04)
    q.lathe([(.30, .05), (.30, .10), (.26, .12)], "gloss", WHITE_, 28).lathe([(.23, .10), (.23, .20), (.19, .26), (.01, .29)], "glowpaint", rgb("#ff2a1c", .8), 28, hard=60)
    p.put(q, [(x, y, F + .80)], R=rotx(-.35))
    for i in range(4):
        p.box(x - .421 + i * .22, x - .421 + i * .22 + .11, y + .335, y + .35, F + .1, F + .6, "gloss", INK, 0)
    return p


def kop():
    """The block that goes up and down in the tower, with the pipe that turns."""
    p = Part()
    p.box(-.8, .8, -.55, .55, 0, 1.5, "staal", YELLOW, .08).box(-.86, .86, -.6, .6, .5, .75, "staal", INK, .02).cyl((0, 0, 1.5), (0, 0, 2.1), .3, "staal", RED, 16)
    for s in (-1, 1):
        p.box(s * .62 - .16, s * .62 + .16, -.2, .2, .1, 1.4, "staal", RED, .03).cyl((s * .25, 0, 2.0), (s * .25, 0, 2.6), .03, "steel", "#cfd4d8", 6)
    return p


def buis():
    p = Part().cyl((0, 0, -24), (0, 0, 0), .17, "staal", "#dfe4e8", 14)
    for i in range(12):
        z = -1 - i * 2
        p.box(.12, .22, -.05, .05, z - .5, z + .5, "gloss", RED, 0).box(-.22, -.12, -.05, .05, z - .5, z + .5, "gloss", BLUE, 0)
    p.lathe([(.2, -.9), (.34, -.8), (.34, -.2), (.2, -.1)], "staal", BLUE, 18, hard=20)
    return p


def bollen():
    """Lamps up the four corners of the tower, that light up when he comes."""
    p = Part()
    for i in range(15):
        z = 4.2 + i * 1.65
        h = 3.4 + (1.15 - 3.4) * (z - 3) / 25 + .16
        for s in (-1, 1):
            for t in (-1, 1):
                p.ball((s * h, t * h, z), .15, "brugbol", ("#ffd27a", "#ff7a5a", "#8fe0ff")[i % 3], 10, 7)
    return p


def huis():
    """Where the crew lives: white with a blue belt and round windows, a dish on the roof; the lifeboat hangs outside the rail."""
    p = Part()
    a, b = 7.4, 3.6
    p.box(-a, a, -b, b, 0, 6.6, "paint", WHITE_, .18).box(-a - .03, a + .03, -b - .03, b + .03, .0, .9, "paint", BLUE, .06).box(-a - .04, a + .04, -b - .04, b + .04, 3.15, 3.55, "paint", BLUE, .04)
    p.box(-a - .3, a + .3, -b - .3, b + .3, 6.5, 6.8, "paint", RED, .08)
    for z in (2.05, 4.95):
        for i in range(6):
            x = -5.8 + i * 2.32
            if z < 3 and i == 3:
                continue
            q = Part().lathe([(.62, 0), (.62, .12), (.46, .16), (.46, .02)], "gloss", INK, 24, hard=20).lathe([(.01, .04), (.47, .04)], "glowpaint", rgb("#ffe2a8", .8), 24)
            p.put(q, [(x, -b, z)], R=np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float))
            p.put(q, [(x, b, z)], R=np.array([[-1, 0, 0], [0, 0, 1], [0, 1, 0]], float))
    p.box(.66, 1.66, -b - .08, -b + .1, .1, 2.5, "gloss", RED, .05).box(.56, 1.76, -b - .06, -b + .1, 0, 2.62, "paint", WHITE_, .03).cyl((1.45, -b - .15, 1.2), (1.45, -b - .05, 1.2), .06, "steel", "#dfe4e8", 10)
    p.box(.3, 2.0, -b - 1.1, -b, 2.75, 2.88, "paint", BLUE, .04)
    # on the roof: a dish, an aerial with a red lamp, a white dome, a little garden of the cook
    z = 6.8
    p.cyl((-4.6, 0, z), (-4.6, 0, z + 1.5), .16, "steel", "#dfe4e8", 12)
    q = Part().lathe([(.05, 0), (.8, .14), (1.35, .45), (1.7, .85)], "paint", WHITE_, 28).lathe([(1.68, .87), (1.33, .49), (.8, .18), (.05, .04)], "paint", "#dfe4e8", 28).cyl((0, 0, .1), (0, 0, 1.4), .04, "steel", INK, 8).ball((0, 0, 1.4), .14, "gloss", RED, 10, 7)
    p.put(q, [(-4.6, 0, z + 1.6)], R=roty(-.7))
    p.cyl((5.8, 2, z), (5.8, 2, z + 4.5), .06, "steel", "#dfe4e8", 8).ball((5.8, 2, z + 4.5), .16, "glow", "#ff3b2a", 10, 7)
    p.lathe([(1.0, z), (1.15, z + .7), (.9, z + 1.4), (.45, z + 1.75), (.01, z + 1.85)], "paint", WHITE_, 24, (2.0, .6, 0), hard=60)
    for i in range(3):
        p.box(-1.9 + i * 1.0, -1.1 + i * 1.0, -2.6, -1.8, z, z + .4, "paint", ("#b56a2a", "#c97a34", "#a85f25")[i], .03)
        groen(p, (-1.85 + i * 1.0, -2.55, z + .35), (-1.15 + i * 1.0, -1.85, z + .95), 40, rng)
        bloesem(p, (-1.85 + i * 1.0, -2.55, z + .5), (-1.15 + i * 1.0, -1.85, z + 1.0), 9, rng, ("#ff5f5f", "#ffd23f"))
    # the lifeboat, outside the rail, on its arms
    y = 7.4
    t = np.linspace(-1, 1, 23)
    S = []
    for k in t:
        w, h = 1.25 * (1 - abs(k) ** 3.2) + .02, 1.15 * (1 - abs(k) ** 4) + .02
        c = [(k * 3.6, y + math.cos(u) * w * (1. if math.sin(u) > 0 else .9), 2.3 + math.sin(u) * h) for u in np.linspace(0, 2 * PI, 21)]
        S.append(c)
    p.sheet(np.array(S), "gloss", ORANGE, None, True)
    p.box(-3.2, 3.2, y - 1.28, y + 1.28, 2.18, 2.34, "gloss", WHITE_, .05)
    for x in (-1.6, -.5, .6, 1.7):
        for s in (-1, 1):
            ell(p, (x, y + s * .98, 2.85), (.26, .16, .18), INK, "gloss", 12, 8)
    p.box(-.5, .5, y - .45, y + .45, 3.35, 3.75, "gloss", ORANGE, .1)
    for x in (-2.6, 2.6):
        p.pipe([(x, 5.55, 0), (x, 5.55, 3.6), (x, 5.95, 4.5), (x, 6.9, 4.8), (x, y, 4.7)], .14, "staal", YELLOW, 10).cyl((x, y, 4.7), (x, y, 3.2), .03, "steel", "#cfd4d8", 6)
    return p


def alle(parts):
    for name, f in dict(ODek=dek, OToren=toren, OKop=kop, OBuis=buis, OLicht=bollen, OHuis=huis).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, ())
        for n, x, y, z in (("OToren", *TOWER, 0), ("OLicht", *TOWER, 0), ("OKop", *TOWER, 17), ("OBuis", *TOWER, 17), ("OHuis", *HOUSE, 0)):
            obs[n].matrix_world = Matrix.Translation((x, -y, z))
        bpy.context.scene.cycles.samples = 24
        g = Part().box(-200, 200, -200, 200, -27.3, -27, "gloss", "#2f8fb8", 0)
        to_blender(g, "zee", material)
        stage(-27.4)
        shoot(out / "rig1.png", (50, -70, 12), (0, 0, -6), 24, (900, 640), 7)
        shoot(out / "rig2.png", (-8, -8.5, 2.6), (-18, 14, 4), 18, (720, 512), 7)
        shoot(out / "rig3.png", (-12.5, -10.5, 5.6), (-17.3, -18.5, 4.6), 17, (720, 512), 7)
        shoot(out / "rig4.png", (66, 58, -20), (0, 0, -9), 26, (720, 512), 7)
    else:
        export(parts, True, ())
