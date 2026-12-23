"""What moves and grows in his own room: the shelf round the ceiling with the train, the wall with photographs of his trips, the golden stars.
The game drives the train along the same line (IslandThuis.cpp): X0..Y1 and the round corners below."""
import math
import numpy as np
from kit import lin, mix, shade, circle, rounded, put
from plan import *
import furniture as F
import toys as T

PI = math.pi
LX0, LX1, LY0, LY1, LR, LZ = 2.05, 14.05, 7.86, 22.24, 1.1, Z1 + 3.72      # middle of the rails, and the top of the shelf
GREENS = ("#4f9a3c", "#6fb84a", "#3d8236")


def line(n=14, o=0.):
    """The loop, o further in."""
    return np.array(rounded(LX0 + o, LX1 - o, LY0 + o, LY1 - o, LR - o, n))


def tree(k, x, y, z, h=.2, c=0):
    k.cyl(x, y, z, z + h * .35, h * .06, "Wood", "#7a5232", 8, b=0)
    for i in range(3):
        k.lathe([(h * (.30 - i * .07), h * (.22 + i * .22)), (0, h * (.58 + i * .22))], "Satin", GREENS[(c + i) % 3], 12, x=x, y=y, z=z)


def house(k, x, y, z, s, wall, roof, yaw=0.):
    with k.at(x, y, z, yaw):
        k.box(-s * .5, s * .5, -s * .4, s * .4, 0, s * .6, "Satin", wall, .004); k.prism([(-s * .58, -s * .5), (s * .58, -s * .5), (s * .58, s * .5), (-s * .58, s * .5)], s * .6, s * .62, "Satin", roof)
        for q in (-1, 1):
            k.quad([(-s * .58, q * s * .5, s * .6), (s * .58, q * s * .5, s * .6), (s * .58, 0, s * 1.05), (-s * .58, 0, s * 1.05)], "Satin", roof, normal=(0, q * .7, .7), both=True)
        for a in (-s * .5, s * .5):
            k._push("Satin", [(a, -s * .4, s * .6), (a, s * .4, s * .6), (a, 0, s * .98)], np.broadcast_to((math.copysign(1, a), 0, 0), (3, 3)), np.zeros((3, 2)), lin(wall), None, [(0, 1, 2)], None)
        for a in (-.25, .25):
            k.box(s * .5, s * .505, a * s - s * .09, a * s + s * .09, s * .26, s * .46, "Lamp", (1., .8, .42), .001)


def track(P, k):
    """The shelf, sleepers, rails, brackets, and a small world in every corner."""
    q = line(); c = np.column_stack([q, np.full(len(q), LZ)]); loop = np.vstack([c, c[:1]])
    k.sweep([(-.17, -.035), (-.17, 0), (.17, 0), (.17, -.035)], loop, "Wood", "#e3bf8c", closed_prof=True, crease=20.)
    k.sweep([(-.176, -.05), (-.176, .012), (-.168, .012), (-.168, -.05)], loop, "Gloss", RED, closed_prof=True, crease=20.)
    k.sweep([(.168, -.05), (.168, .012), (.176, .012), (.176, -.05)], loop, "Gloss", RED, closed_prof=True, crease=20.)
    inner = line(o=.13); k.tube([(x, y, LZ - .052) for x, y in inner], .011, "Strip", (.6, .8, 1.), 6, closed=True)
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(loop, axis=0), axis=1))]); n = int(d[-1] / .095); s = np.linspace(0, d[-1], n, endpoint=False)
    p = np.stack([np.interp(s, d, loop[:, i]) for i in (0, 1)], 1); e = np.roll(p, -1, 0) - np.roll(p, 1, 0); a = np.arctan2(e[:, 1], e[:, 0])
    from kit import rot
    k.boxes([(x, y, LZ + .006) for x, y in p], [(.032, .2, .012)], "Wood", "#6d4a30", 0, Rm=np.array([rot(v) for v in a]))
    for o in (-.062, .062):
        r = line(o=o); r = np.column_stack([r, np.full(len(r), LZ + .021)]); k.sweep([(-.006, -.01), (-.006, .01), (.006, .01), (.006, -.01)], np.vstack([r, r[:1]]), "Metal", "#c9ced3", closed_prof=True, crease=20.)
    for x, y, vx, vy in [(x, LY0, 0, -1) for x in np.arange(3.4, 13.3, 1.65)] + [(x, LY1, 0, 1) for x in np.arange(3.4, 13.3, 1.65)] + [(LX0, y, -1, 0) for y in np.arange(9.2, 21.4, 1.74)] + [(LX1, y, 1, 0) for y in np.arange(9.2, 21.4, 1.74)]:
        if vx > 0:                                                            # the glass side: hung from the ceiling
            for o in (-.13, .13):
                k.rod((x + o, y, LZ - .04), (x + o, y, C1), .006, "Metal", BRASS, 8)
            continue
        l = .46 if vy else .45
        k.box(*sorted((x - .015 if vy else x + .1, x + .015 if vy else x - l)), *sorted((y - .1 * vy if vy else y - .015, y + l * vy if vy else y + .015)), LZ - .085, LZ - .035, "Wood", "#b98a56", .004)
    for i, (cx, cy, sx, sy) in enumerate(((LX0, LY0, -1, -1), (LX1, LY0, 1, -1), (LX1, LY1, 1, 1), (LX0, LY1, -1, 1))):
        ex, ey = cx + sx * (.44 if sx < 0 else .22), cy + sy * .44
        ox, oy = cx - sx * LR, cy - sy * LR; arc = [(ox + sx * (LR + .17) * math.cos(t), oy + sy * (LR + .17) * math.sin(t)) for t in np.linspace(0, PI / 2, 14)]
        k.prism(arc + [(ox, ey), (ex, ey), (ex, oy)], LZ - .035, LZ - .002, "Wood", "#e3bf8c")
        k.prism(arc + [(ox, ey), (ex, ey), (ex, oy)], LZ - .002, LZ + .006, "Turf", "#79b44e" if i != 2 else "#e9d39a")
        u, v = cx - sx * .02, cy - sy * .02                                   # the free corner, outside the bend
        w = lambda a, b: (ex - sx * a, ey - sy * b)
        g = np.random.default_rng(i + 5)
        if i == 0:                                                            # a village
            for (a, b), s_, c1, c2, yw in zip(((.16, .16), (.42, .13), (.13, .44)), (.2, .17, .17), ("#f4e3c2", "#cfe4ee", "#f6d0c0"), (RED, "#2f6fb5", GREEN), (.8, PI / 2, 0.)):
                house(k, *w(a, b), LZ + .006, s_, c1, c2, yw)
            for a, b in ((.62, .10), (.10, .66), (.29, .30)):
                tree(k, *w(a, b), LZ + .006, .16, 1)
        elif i == 1:                                                          # a mountain with the tunnel in it
            t = np.linspace(.12, PI / 2 - .12, 15); R = np.linspace(0, PI, 13); V = []
            for q_, t_ in enumerate(t):
                edge = .10 * math.sin(PI * q_ / 14) ** .5; row = []
                for r in R:
                    f = 1 + .13 * math.sin(r * 5 + q_ * 1.7) + .08 * math.sin(q_ * 2.9 + r * 9); rr = LR + (.20 + edge) * f * math.cos(r); row.append((ox + sx * rr * math.cos(t_), oy + sy * rr * math.sin(t_), LZ + (.40 + edge * 1.6) * f * math.sin(r) ** .8))
                V.append(row)
            V = np.array(V); N = np.cross(np.gradient(V, axis=1), np.gradient(V, axis=0)); N /= np.maximum(1e-9, np.linalg.norm(N, axis=-1))[..., None]; N *= np.where(N[7, 6, 2] > 0, 1, -1)
            C = np.where((V[..., 2] > LZ + .44)[..., None], lin("#ffffff"), np.array(lin("#8a8f8c")) * (.8 + .4 * g.random(V.shape[:2]))[..., None]); k.grid(V, N, V[..., :2], "Rock", C); k.grid(V * (1, 1, .995), -N, V[..., :2], "Rock", C * .25)
            for t_ in (t[0], t[-1]):                                          # stone round both mouths
                k.tube([(ox + sx * (LR + .19 * math.cos(r)) * math.cos(t_), oy + sy * (LR + .19 * math.cos(r)) * math.sin(t_), LZ + .37 * math.sin(r) ** .8) for r in np.linspace(.02, PI - .02, 15)], .025, "Stone", "#d9cdb8", 6)
            for a, b in ((.12, .12), (.3, .1), (.1, .32)):
                tree(k, *w(a, b), LZ + .006, .22, 0)
        elif i == 2:                                                          # the beach with its lighthouse
            x, y = w(.17, .17); k.lathe([(.085, 0), (.055, .36), (.075, .37), (.075, .385), (0, .385)], "Satin", "#ffffff", 20, x=x, y=y, z=LZ + .006)
            for h in (.05, .17, .29):
                k.lathe([(.0875 - h * .083, h), (.0875 - (h + .06) * .083, h + .06)], "Satin", RED, 20, x=x, y=y, z=LZ + .0062)
            k.cyl(x, y, LZ + .39, LZ + .445, .036, "Lamp", (1., .85, .45), 14); k.lathe([(.055, .445), (0, .5)], "Satin", RED, 16, x=x, y=y, z=LZ)
            for j, (a, b) in enumerate(((.48, .12), (.12, .5))):
                x, y = w(a, b); k.lathe([(.075, .17), (.06, .195), (0, .215)], "Satin", (SUN, SEA)[j], 14, x=x, y=y, z=LZ); k.rod((x, y, LZ), (x, y, LZ + .2), .004, "Wood", OAK, 6)
        else:                                                                 # the wood
            for a, b, h in ((.13, .13, .26), (.34, .12, .2), (.12, .36, .22), (.56, .1, .17), (.1, .6, .18), (.28, .28, .16)):
                tree(k, *w(a, b), LZ + .006, h, int(a * 10))
    # a signal and the station, above his bed
    x, y = LX0 - .23, 14.9
    k.box(x - .13, x + .09, y - .8, y + .8, LZ + .0, LZ + .022, "Stone", "#d9cdb8", .004)
    house(k, x - .03, y - .35, LZ + .02, .26, "#f7e2b8", RED); k.rod((x + .02, y + .45, LZ + .02), (x + .02, y + .45, LZ + .3), .006, "Metal", "#2a2d30", 8)
    with k.at(x + .02, y + .45, LZ + .3, 0):
        k.lathe([(0, -.01), (.05, -.01), (.05, .01), (0, .01)], "Satin", "#fffdf4", 20) if 0 else k.ball(0, 0, 0, .045, .02, .045, "Lamp", (1., .92, .7), 16, 10, yaw=PI / 2)


def wheels(k, xs, r=.034, col="#23262b", hub=SUN):
    for x in xs:
        for s in (-1, 1):
            with k.at(x, s * .062, r, 0, roll=-s * PI / 2):
                k.lathe([(r + .006, -.006), (r + .006, 0), (r, .002), (r, .014), (r * .55, .016), (0, .013)], "Gloss", col, 20); k.lathe([(r * .32, .0165), (0, .019)], "Gloss", hub, 12)


def train(P):
    """The engine and three wagons, nose along +x, wheels on z = 0."""
    k = P.part("TreinLoc"); B, Y = "#1f6fd0", "#ffc928"
    k.box(-.24, .2, -.062, .062, .035, .058, "Gloss", "#23262b", .005); wheels(k, (-.17, -.06, .05, .15), .036)
    with k.at(.02, 0, .118, 0, pitch=PI / 2):                                 # the boiler lies along x
        k.lathe([(0, -.17), (.052, -.17), (.058, -.16), (.058, .15), (.052, .16), (0, .16)], "Gloss", B, 28)
        for h in (-.09, .0, .09):
            k.lathe([(.0585, h - .008), (.0605, h), (.0585, h + .008)], "Metal", BRASS, 28)
    k.ball(.182, 0, .118, .012, .05, .05, "Gloss", "#23262b", 20, 12)
    for s in (-1, 1):                                                         # it has a face
        k.ball(.19, s * .02, .132, .008, .013, .016, "Gloss", "#ffffff", 12, 8); k.ball(.197, s * .019, .131, .004, .006, .009, "Gloss", "#10141a", 10, 6)
    k.tube([(.193, .024 * math.cos(a), .108 + .018 * math.sin(a)) for a in np.linspace(PI + .4, math.tau - .4, 9)], .0025, "Gloss", "#ffffff", 6)
    k.lathe([(.016, .17), (.018, .215), (.03, .235), (.03, .243), (.02, .24), (0, .238)], "Gloss", RED, 18, x=.12); k.ball(.045, 0, .18, .022, None, .02, "Metal", BRASS, 16, 10); k.ball(-.03, 0, .178, .014, None, .02, "Metal", BRASS, 14, 8)
    k.box(-.24, -.11, -.068, .068, .058, .205, "Gloss", RED, .006); k.box(-.255, -.095, -.078, .078, .205, .222, "Gloss", Y, .007)
    for s in (-1, 1):
        k.box(-.205, -.145, s * .068 - .002, s * .068 + .002, .13, .185, "Lamp", (1., .82, .45), .001); k.rod((-.17, s * .083, .034), (.15, s * .083, .034), .005, "Metal", "#d5dade", 8); k.box(-.24, .2, s * .062 - .008, s * .062 + .008, .052, .062, "Gloss", Y, .002)
    k.boxes([(.215, y, .034) for y in (-.045, -.015, .015, .045)], [(.05, .012, .045)], "Gloss", Y, .003); k.cyl(.205, 0, .165, .167, .001, "Lamp", (1, 1, .8), 6)
    with k.at(.2, 0, .175, 0, pitch=PI / 2):
        k.lathe([(0, -.03), (.014, -.03), (.017, .0), (0, .001)], "Metal", BRASS, 16); k.lathe([(.013, .0015), (0, .0025)], "Lamp", (1., .95, .7), 14)
    for i, (n, c) in enumerate((("Trein1", "#ffc928"), ("Trein2", "#35a84a"), ("Trein3", "#d8432c"))):
        k = P.part(n); k.box(-.17, .17, -.055, .055, .036, .054, "Gloss", "#23262b", .004); wheels(k, (-.11, .11)); k.rod((.17, 0, .045), (.235, 0, .045), .005, "Metal", "#8d949a", 6)
        k.box(-.17, .17, -.078, .078, .054, .068, "Gloss", c, .004)
        for s in (-1, 1):
            k.box(-.17, .17, s * .074 - .005, s * .074 + .005, .068, .115, "Gloss", c, .004); k.box(s * .166 - .005, s * .166 + .005, -.07, .07, .068, .115, "Gloss", c, .004)
        k.boxes([(x, s * .0805, .092) for x in (-.1, 0, .1) for s in (-1, 1)], [(.05, .003, .026)], "Gloss", "#ffffff", .001)
        if i == 0:
            T.teddy(k, -.02, 0, .062, 0., .24)
        elif i == 1:
            for x, y, s, c2 in ((-.09, -.02, .07, RED), (.0, .025, .07, SEA), (.09, -.02, .07, SUN), (-.045, .0, .062, "#8a55cc"), (.05, .01, .062, ORANGE)):
                k.cbox(x, y, .068 + s / 2 + (.07 if c2 in ("#8a55cc", ORANGE) else 0), s, s, s, "Gloss", c2, .006, yaw=x * 5)
        else:
            k.ball(-.085, 0, .125, .058, mat="Gloss", col="#ffffff", n=20, m=12); k.lathe([(.0585, -.012), (.0595, 0), (.0585, .012)], "Gloss", RED, 24, x=-.085, z=.125); k.cbox(.075, 0, .125, .12, .11, .11, "Gloss", SEA, .006); k.cbox(.075, 0, .126, .024, .113, .113, "Gloss", SUN, .003); k.cbox(.075, 0, .126, .123, .024, .113, "Gloss", SUN, .003)


def photos(P, k):
    """Two rows of frames over his cars; the picture of a place comes when he has been there."""
    for i in range(28):
        x, z = spot(i); f, h = .60, .41
        k.boxes([(x, LYW + .012, z)], [(f + .05, .024, h + .05)], "Satin", ("#f4efe2", "#e3bf8c", "#ffffff")[i % 3], .006)
        k.box(x - f / 2, x + f / 2, LYW + .022, LYW + .027, z - h / 2, z + h / 2, "Plain", "#27517e", .001)
        a = [(x + .1 * math.sin(t) * (1 if j % 2 == 0 else .42), z + .1 * math.cos(t) * (1 if j % 2 == 0 else .42)) for j, t in enumerate(np.linspace(0, math.tau, 11)[:-1])]          # a pale star waits in the empty ones
        for j in range(10):
            b, c = a[j], a[(j + 1) % 10]; k._push("Plain", [(x, LYW + .0285, z), (b[0], LYW + .0285, b[1]), (c[0], LYW + .0285, c[1])], np.broadcast_to((0, 1., 0), (3, 3)), np.zeros((3, 2)), lin("#3f73a6"), None, [(0, 1, 2)], None); k._push("Plain", [(x, LYW + .0285, z), (c[0], LYW + .0285, c[1]), (b[0], LYW + .0285, b[1])], np.broadcast_to((0, 1., 0), (3, 3)), np.zeros((3, 2)), lin("#3f73a6"), None, [(0, 1, 2)], None)
        p = P.part("Reis%d" % i); F.pic(p, "trip%d" % i, f, h, 0., "Pics")


LYW = 7.4                                                                    # the wall behind the shelves


def spot(i):
    """Middle of photograph i on the wall: 14 beside each other, two rows."""
    return 2.55 + (i % 14) * .72, Z1 + 3.40 - (i // 14) * .45


def stars(P):
    k = P.part("Plafondster"); R = .17
    p = [((R if i % 2 == 0 else R * .46) * math.cos(PI / 2 + PI * i / 5), (R if i % 2 == 0 else R * .46) * math.sin(PI / 2 + PI * i / 5)) for i in range(10)]
    for i in range(10):
        q, r = p[i], p[(i + 1) % 10]
        for a, b in ((q, r), (r, q)):
            n = np.cross((a[0], a[1], .035), (b[0], b[1], .035)); n = n / np.linalg.norm(n); n = n * (-1 if n[2] > 0 else 1); k._push("Neon", [(0, 0, -.035), (*a, 0), (*b, 0)], np.broadcast_to(n, (3, 3)), np.zeros((3, 2)), lin(SUN), None, [(0, 1, 2)], None)


def bowls(P, k):
    """The corner of his dog, by its basket: a mat with a paw on it, water and food, a bone and a paw on the wall."""
    x, y = 1.98, 12.42
    k.cushion(x, y, Z1 + .008, .62, .98, .012, "Fabric", "#2f7fa8", .05, .0)
    for cx, cy, r, c in ((x + .17, y, .055, "#f4efe2"),):
        k.cyl(cx - .03, cy, Z1 + .014, Z1 + .0165, r, "Plain", c, 20)
        for a in (-.75, -.25, .25, .75):
            k.cyl(cx + .055 * math.cos(a) + .012, cy + .10 * math.sin(a), Z1 + .014, Z1 + .0165, .021, "Plain", c, 14)
    for s, c, full in ((-1, RED, "#7a4a26"), (1, SUN, "#5fb8dc")):
        cy = y + s * .27
        k.lathe([(0, .012), (.165, .012), (.175, .02), (.145, .10), (.15, .112), (.137, .114), (.125, .10), (.12, .06), (0, .055)], "Gloss", c, 32, 40, x - .03, cy, Z1)
        if s > 0:
            k.cyl(x - .03, cy, Z1 + .085, Z1 + .09, .125, "Gloss", full, 28)
        else:
            g = np.random.default_rng(3)
            for _ in range(46):
                a, q = g.uniform(0, math.tau), .105 * math.sqrt(g.uniform(0, 1)); k.ball(x - .03 + q * math.cos(a), cy + q * math.sin(a), Z1 + .085 + .03 * (1 - q / .11), .016, .013, .010, "Satin", shade(full, g.uniform(.8, 1.25)), 8, 5)
    with k.at(x + .12, y - .62, Z1 + .03, .5):                                    # a bone
        k.rod((-.075, 0, 0), (.075, 0, 0), .014, "Satin", "#f7f1e2", 10)
        for a in (-1, 1):
            for b in (-1, 1):
                k.ball(a * .083, b * .016, 0, .021, mat="Satin", col="#f7f1e2", n=12, m=8)
    with k.at(1.615, y, Z1 + 1.35, 0):                                           # a paw on the wall, as big as a plate
        k.ball(0, 0, -.05, .014, .13, .105, "Gloss", ORANGE, 24, 12)
        for a, h in ((-.155, .055), (-.055, .13), (.055, .13), (.155, .055)):
            k.ball(0, a, h, .014, .045, .06, "Gloss", ORANGE, 16, 10)
    P.nook("hondenbak", x + .66, y, Z1, 180., 1.15)


def build(P, k):
    track(P, k); photos(P, k); train(P); stars(P); bowls(P, k)
    P.nook("treintje", 5.35, 15.62, Z1, 180., 1.2)
    with k.at(4.72, 15.62, Z1):                                               # the red lever for the train, at the foot of his bed
        k.lathe([(0, 0), (.17, 0), (.18, .02), (.15, .05), (.06, .08), (.05, .78), (0, .78)], "Gloss", "#1f6fd0", 28, 40)
        k.box(-.16, .16, -.13, .13, .78, .86, "Gloss", SUN, .015); k.box(-.1, .1, -.012, .012, .86, .864, "Plain", "#23262b", 0)
        k.rod((0, 0, .86), (.05, 0, 1.05), .013, "Chrome", STEEL, 12); k.ball(.055, 0, 1.07, .04, mat="Gloss", col=RED, n=20, m=12)
        for s, c in ((-1, "#3ecb5a"), (1, "#ff4a3a")):
            k.ball(-.09, s * .085, .865, .02, mat="Neon", col=c, n=12, m=7)
    P.slab(4.54, 4.9, 15.44, 15.8, Z1, Z1 + .95)
