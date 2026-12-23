"""Around the house: front court with gate and fountain, garage and front doors, the pool terrace, the way to the beach."""
import math
import numpy as np
from kit import minus, lin, circle, rounded, put, mix, shade
from plan import *
import shell as S
from green import hedge, bed, ball, grass, pot
import plein

FOUNT = (-35., 0.)
GATE = (-34., -46.)
# terrain along the beach path at y = 2 (from the game's Terrain function, from x = 36 in steps of 4)
SLOPE = [-.08, -.08, -.09, -.16, -.30, -.50, -.74, -1., -1.27, -1.51, -1.72, -1.9, -2.24, -2.75, -3.43, -4.25, -5.15, -6.07, -7.27]


def slope(x):
    return float(np.interp(x, 36 + 4 * np.arange(len(SLOPE)), SLOPE))


def build(P):
    court(P); doors(P); terrace(P); beach(P)


def court(P):
    k = P.mesh("Court")
    fx, fy = FOUNT
    def inside(x, y):                                    # with a round west end
        return np.where(x > -42, np.abs(y) < 27, np.hypot(np.maximum(0., -42 - x), np.maximum(0., np.abs(y) - 13.)) < 14)
    plein.build(P, k, P.mesh("Hedges"), inside)
    k.prism([(x, y) for x, y in rounded(-56., -13.3, -27.2, 27.2, 14)], -.12, -.035, "Concrete", "#8b857a", side_mat="Stone")
    # setts
    C, Z, K, Y = [], [], [], []
    for r0, n, col in ((4.75, 100, "#2b6fb0"), (5.05, 106, "#3fa9c9"), (7.82, 160, "#3fa9c9"), (8.1, 166, "#2b6fb0")):
        for i in range(n):
            a = math.tau * i / n; C.append((fx + r0 * math.cos(a), fy + r0 * math.sin(a), -.03)); Z.append((.26, math.tau * r0 / n - .012, .06)); Y.append(S_rot(a)); f = k.rng.uniform(.75, 1.2); K.append([v * f for v in lin(col)])
    for j in range(9):
        r0 = 5.32 + j * .28; n = int(math.tau * r0 / .42)
        for i in range(n):
            a = math.tau * (i + .5 * (j % 2)) / n; C.append((fx + r0 * math.cos(a), fy + r0 * math.sin(a), -.03)); Z.append((.27, math.tau * r0 / n - .01, .06)); Y.append(S_rot(a)); f = k.rng.uniform(.85, 1.12); K.append([v * f for v in lin("#a99f8e")])
    k.boxes(C, Z, "Stone", np.array(K), 0, Rm=np.array(Y), uvoff=True)
    # drive from the gate
    gx, gy = GATE
    k.box(gx - 4.15, gx + 4.15, gy - 7., -27., -.12, -.035, "Concrete", "#8b857a", 0)
    for s in (-1, 1):
        k.box(gx + s * 4.08 - .1, gx + s * 4.08 + .1, gy - 7., -27., -.12, .05, "Stone", LIME, .015)
    P.slab(gx - 4.2, gx + 4.2, gy - 7., -27., -.5, 0., "drive")
    gate(P, k, gx, gy); fountain(P, k)
    # kerb along the round end
    pts = []
    for i in range(65):
        a = math.pi / 2 + math.pi * i / 64; x, y = -42 + 14.1 * math.cos(a), (13. if math.sin(a) > 0 else -13.) + 14.1 * math.sin(a); pts.append((x, y))
    path = [(-14., 27.1), (-28., 27.1)] + pts + [(gx - 4.1, -27.1)]
    for seg in (path, [(gx + 4.1, -27.1), (-14., -27.1)]):
        q = np.array([(x, y, 0) for x, y in seg]); k.sweep([(-.13, -.5), (-.13, .045), (-.11, .065), (.11, .065), (.13, .045), (.13, -.5)], q, "Stone", LIME)      # deep and wide enough to cover the edge of the slab where the lawn lies lower
    # hedges: along the road, beside the gate and around the court
    h = P.mesh("Hedges")
    for a in ((-62., -42.4, gy - .4, gy + .5), (-25.6, -14., gy - .4, gy + .5), (-14.9, -14., gy + .6, -29.)):
        hedge(h, P, *a, 1.7)
    for a in ((-29.5, -15., -28.3, -27.4), (-29., -15., 27.4, 28.3)):
        hedge(h, P, *a, .75, size=.064, dens=290)
    for i in range(9):                                   # clipped balls along the round end
        a = math.radians(112 + i * 17); r = 15.6; x, y = -42 + r * math.cos(a), (13 if math.sin(a) > .2 else -13 if math.sin(a) < -.2 else 13 * math.sin(a) * 5) + r * math.sin(a)
        ball(h, x, y, .42, .55, seed=i + 2, dens=290, size=.07); P.slab(x - .4, x + .4, y - .4, y + .4, 0, .9, "ball")
    # beds against the house
    bed(h, P, -16.9, -13.7, 4.2, 7.8, 0., 3, ("grass", "ball", "anth", "flower")); P.slab(-16.9, -13.6, 4.2, 7.8, 0, .9, "bed")
    bed(h, P, -16.2, -13.4, -6.9, -4.2, 0., 7, ("ball", "fern", "flower")); P.slab(-16.2, -13.4, -6.9, -4.2, 0, .8, "bed")
    # low posts of light along the edge
    for x, y in ((-17.5, 3.6), (-17.5, -3.6), (-24., 26.2), (-34., 26.2), (-24., -26.2), (-52.5, 8.), (-52.5, -8.), (gx - 3.6, -36.), (gx + 3.6, -36.)):
        post(k, x, y)
    for x, y, reach, power in ((-24., 25.7, 11., 52.), (-34., 25.7, 11., 48.), (-24., -25.7, 11., 48.), (-52., 8., 11., 48.), (-52., -8., 11., 48.), (-18., 3.6, 7., 26.), (-18., -3.6, 7., 26.)):      # what the posts throw on the stones
        P.lamp(x, y, .95, reach, power, (1., .72, .42))
    P.nook("voordeur", -15.4, 0., 0., 0., 2.); P.nook("oprit", -23., 14.5, 0., -90., 3.)
    patio(P)


def S_rot(a):
    from kit import rot
    return rot(a)


def post(k, x, y, h=.85):
    k.box(x - .06, x + .06, y - .06, y + .06, 0, h - .2, "Metal", "#2c2f31", .006)
    k.box(x - .052, x + .052, y - .052, y + .052, h - .2, h - .045, "Lamp", WARMLAMP, .004)
    k.box(x - .066, x + .066, y - .066, y + .066, h - .045, h, "Metal", "#2c2f31", .006)
    for dx, dy in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        k.box(x + dx * .052 - .009, x + dx * .052 + .009, y + dy * .052 - .009, y + dy * .052 + .009, h - .21, h - .04, "Metal", "#2c2f31", .002)


def gate(P, k, gx, gy):
    w = k
    for s in (-1, 1):
        x0, x1 = sorted((gx + s * 4.4, gx + s * 8.2))
        k.box(x0 + .08, x1 - .08, gy - .34, gy + .34, 0, 2.7, "Plaster", "#b9ae9c", 0)
        S.ledgestone(w, "x", gy - .34, -1, x0, x1, 0, 2.7, holes=[(x0 + .62, x1 - .62, 1.07, 2.03)]); S.ledgestone(w, "x", gy + .34, 1, x0, x1, 0, 2.7)
        S.ledgestone(w, "y", x0 + .08, -1, gy - .42, gy + .42, 0, 2.7); S.ledgestone(w, "y", x1 - .08, 1, gy - .42, gy + .42, 0, 2.7)
        k.box(x0 - .1, x1 + .1, gy - .55, gy + .55, 2.7, 2.82, "Stone", LIME, .02)
        k.box(x0 + .02, x1 - .02, gy - .43, gy + .43, 2.655, 2.7, "Metal", "#3a3d40", .004)
        S.glowline(k, "x", gy - .5, x0 + .1, x1 - .1, 2.7)
        P.slab(x0, x1, gy - .45, gy + .45, 0, 2.8, "gate pillar")
        # a round lamp on top, warm
        k.cyl((x0 + x1) / 2, gy, 2.82, 2.92, .16, "Metal", "#3a3d40", 24); k.ball((x0 + x1) / 2, gy, 3.12, .21, mat="Lamp", col=WARMLAMP, n=24, m=14)
        # the plain panel: dark bronze frame, light field
        cx = (x0 + x1) / 2
        k.box(cx - 1.29, cx + 1.29, gy - .46, gy - .36, 1.16, 1.94, "Metal", "#4a3c2c", .01); k.box(cx - 1.2, cx + 1.2, gy - .475, gy - .45, 1.2, 1.9, "Plain", "#22385c", .004)          # dark: the game writes his name in white or gold
        # the gate leaf, standing open along the drive
        x = gx + s * 4.28
        k.box(x - .03, x + .03, gy + .5, gy + 4.5, .12, .2, "Metal", "#26292b", .006); k.box(x - .03, x + .03, gy + .5, gy + 4.5, 1.95, 2.03, "Metal", "#26292b", .006)
        for i in range(34):
            y = gy + .55 + i * .118; k.box(x - .018, x + .018, y - .018, y + .018, .16, 2., "Metal", "#26292b", .004)
        for y in (gy + .5, gy + 4.5):
            k.box(x - .045, x + .045, y - .045, y + .045, .02, 2.1, "Metal", "#26292b", .006)
        P.slab(x - .08, x + .08, gy + .45, gy + 4.55, 0, 2., "gate leaf")
    cx = gx - 6.3
    P.nook("naambord", cx, gy - .485, 1.55, -90., 3.); P.lamp(gx, gy - 1.4, 2.6, 11., 80.)
    P.nook("naambord2", -13.22, 0., 3.59, 180., 4.4)
    k.box(-13.21, -13.15, -1.2, 1.2, 3.24, 3.94, "Plain", "#22385c", .004)


def fountain(P, k):
    x, y = FOUNT
    k.lathe([(4.3, -.05), (4.3, .42), (4.22, .46), (4.22, .56), (4.28, .6), (4.28, .64), (3.62, .64), (3.62, .6), (3.68, .56), (3.68, .12), (0, .1)], "Stone", LIME, 96, x=x, y=y, crease=30)
    k.lathe([(3.69, .5), (.4, .5)], "Water", WHITEW, 64, x=x, y=y)
    k.lathe([(.95, .1), (.95, .5), (.62, .62), (.42, .9), (.36, 1.3), (.44, 1.52), (.9, 1.66), (1.62, 1.9), (1.78, 2.02), (1.74, 2.07), (1.6, 2.04), (1.1, 1.9), (0, 1.86)], "Stone", LIME, 64, x=x, y=y, crease=40)
    k.lathe([(1.66, 2.03), (.2, 2.03)], "Water", WHITEW, 48, x=x, y=y)
    k.lathe([(.3, 1.86), (.24, 2.1), (.18, 2.5), (.2, 2.64), (.5, 2.76), (.72, 2.9), (.7, 2.94), (.4, 2.88), (0, 2.86)], "Stone", LIME, 40, x=x, y=y, crease=40)
    k.lathe([(.66, 2.91), (0, 2.91)], "Water", WHITEW, 32, x=x, y=y)
    k.ball(x, y, 3.08, .2, mat="Metal", col=BRASS, n=24, m=14)
    # falling water: many thin strings, some broken up, and foam where they land
    for r0, z0, r1, z1, n in ((1.77, 2.05, 2.1, .5, 84), (.72, 2.92, .97, 2.03, 44)):
        for i in range(n):
            a = math.tau * (i + k.rng.uniform(-.3, .3)) / n; c, s = math.cos(a), math.sin(a); t1 = k.rng.uniform(.6, 1.); q = [(r0 + (r1 - r0) * t ** .8, z0 - (z0 - z1) * t ** 1.7) for t in np.linspace(0, t1, 7)]; w = k.rng.uniform(.007, .019)
            k.tube([(x + r * c, y + r * s, z) for r, z in q], [w * (1 + .5 * math.sin(u * 2.1 + i)) for u in range(7)], "Spray", WHITEW, 5)
            if t1 < .95:
                for u in (t1 + .05, t1 + .13):
                    if u < 1:
                        k.ball(x + (r0 + (r1 - r0) * u ** .8) * c, y + (r0 + (r1 - r0) * u ** .8) * s, z0 - (z0 - z1) * u ** 1.7, w, w, w * 2, "Spray", WHITEW, 7, 5)
            if i % 2 == 0:
                k.ball(x + (r1 + k.rng.uniform(-.06, .1)) * c, y + (r1 + k.rng.uniform(-.06, .1)) * s, z1, k.rng.uniform(.05, .1), None, .025, "Spray", WHITEW, 9, 5)
    for i in range(12):
        a = math.tau * i / 12; c, s = math.cos(a), math.sin(a)
        k.cyl(x + 3.4 * c, y + 3.4 * s, .3, .52, .035, "Metal", BRASS, 12)
        pts = [(x + (3.4 - 1.5 * t) * c, y + (3.4 - 1.5 * t) * s, .52 + 4.4 * t * (1 - t) * .9) for t in np.linspace(0, 1, 14)]
        k.tube(pts, [.014 + .014 * t for t in np.linspace(0, 1, 14)], "Spray", WHITEW, 5); k.ball(pts[-1][0], pts[-1][1], .5, .09, None, .03, "Spray", WHITEW, 10, 5)
        k.cyl(x + 2.8 * c, y + 2.8 * s, .12, .17, .1, "Lamp", (.75, .9, 1.), 14)
    P.slab(x - 4.25, x + 4.25, y - 1.8, y + 1.8, 0, 1.2, "fountain"); P.slab(x - 1.8, x + 1.8, y - 4.25, y + 4.25, 0, 1.2, "fountain"); P.slab(x - 3.1, x + 3.1, y - 3.1, y + 3.1, 0, 1.2, "fountain")
    P.lamp(x, y, 1.3, 12., 60., (.7, .88, 1.)); P.nook("fontein", x + 6., y, 0., 180., 2.5)


WHITEW = (.8, .95, 1.)


def patio(P):
    """Garden under the floating bedroom wing, west of the game room."""
    k = P.mesh("Court"); h = P.mesh("Hedges")
    S.tiles(k, -13.2, -1.35, 7.95, 23., 0., 1.2, 1.2, "Stone", "#cfc7b8", .05, .05, .06, b=.008, bed="#6d6a60", holes=[(-11.6, -6.6, 11., 19.8)])
    # a raised bed around the old tree that grows up past the floor above
    for a in ((-11.6, -6.6, 11., 11.35), (-11.6, -6.6, 19.45, 19.8), (-11.6, -11.25, 11.35, 19.45), (-6.95, -6.6, 11.35, 19.45)):
        k.box(*a, 0, .5, "Stone", LIME, .015)
    bed(h, P, -11.25, -6.95, 11.35, 19.45, .4, 11, ("fern", "cala", "anth", "ball", "fern"), .8, curb=False)
    put(h, "jacaranda_b", -9.1, 15.4, .3, 1.1, .5)
    P.slab(-11.6, -6.6, 11., 19.8, 0, 1.1, "tree bed")
    # bench against the stair wall and stepping lights
    for i in range(5):
        k.box(-12.5 + i * .003, -7.6, 8.05 + i * .1, 8.14 + i * .1, .42, .47, "Wood", TEAK, .004, rnd=True)
    for x in (-12.2, -10., -7.9):
        k.box(x - .05, x + .05, 8.1, 8.5, 0, .42, "Metal", "#33363a", .005)
    P.slab(-12.5, -7.6, 8., 8.55, 0, .47, "bench")
    for x, y in ((-12.2, 12.), (-12.2, 18.), (-5.9, 10.2), (-5.9, 20.6)):
        post(k, x, y, .6)
    P.lamp(-9., 15.4, 1.6, 11., 70.)


def doors(P):
    # garage: wood on a steel frame, four sections, a row of small windows. Origin on the floor in the middle, goes up.
    k = P.part("GarageDoor"); W, H = 4.38, 3.18
    with k.at():
        k.box(-.045, .0, -W / 2, W / 2, 0, H, "Metal", "#33363a", .004)
        for i in range(4):
            z0, z1 = i * H / 4 + .012, (i + 1) * H / 4 - .012
            if i == 3:
                n = 6
                for j in range(n):
                    a, b2 = -W / 2 + .05 + j * (W - .1) / n, -W / 2 + .05 + (j + 1) * (W - .1) / n
                    k.box(-.075, .03, a, b2, z0, z0 + .1, "Metal", "#2b2e30", .004); k.box(-.075, .03, a, b2, z1 - .1, z1, "Metal", "#2b2e30", .004)
                    k.box(-.075, .03, a, a + .05, z0, z1, "Metal", "#2b2e30", .004); k.box(-.075, .03, b2 - .05, b2, z0, z1, "Metal", "#2b2e30", .004)
                    k.box(-.052, -.046, a + .05, b2 - .05, z0 + .1, z1 - .1, "Gloss", "#0d1a22", 0); k.box(.0, .006, a + .05, b2 - .05, z0 + .1, z1 - .1, "Gloss", "#0d1a22", 0)
            else:
                m = 8
                for j in range(m):
                    a, b2 = z0 + j * (z1 - z0) / m, z0 + (j + 1) * (z1 - z0) / m
                    k.box(-.07, -.045, -W / 2 + .01, W / 2 - .01, a + .003, b2 - .003, "Wood", shade(TEAK, k.rng.uniform(.85, 1.12)), .003, rnd=True)
                k.box(.0, .02, -W / 2 + .01, W / 2 - .01, z0, z1, "Plain", "#d9d6cf", .004)
        for y in (-1.4, 0, 1.4):
            k.box(.0, .05, y - .02, y + .02, .02, H - .02, "Metal", "#9aa0a4", .004)
        k.box(-.09, .03, -W / 2, W / 2, -.005, .03, "Plain", "#141414", .008); k.box(-.1, -.07, -.3, .3, .5, .54, "Chrome", STEEL, .008)
    f = P.mesh("Frames")
    for i, y in enumerate(S.BAYS):
        P.door("GarageDoor", -12.83, y, 0., 0, 4.4, 2)
        S.lining(f, "y", -13.08, -12.7, y - 2.2, y + 2.2, 0., 3.2, "#2b2e30", .1, "Metal")
        P.nook("garageplek_%d" % (i + 1), -8.2, y, 0., 180., 2.5)
        f.box(-13.5, -13.1, y - 2.3, y + 2.3, -.02, .006, "Metal", "#6a6d70", .003)
    # front door: one big pivoting leaf of walnut battens with a steel bar; origin on the pivot
    k = P.part("FrontDoor"); a, b2, H = -.3, 2.18, 2.98
    k.box(-.035, .035, a, b2, .01, H, "Wood", WALNUT, .006)
    n = 20
    for i in range(n):
        y = a + .05 + (b2 - a - .1) * (i + .5) / n
        for s in (-1, 1):
            k.box(*sorted((s * .035, s * .06)), y - .045, y + .045, .05, H - .04, "Wood", shade(WALNUT, k.rng.uniform(.85, 1.25)), .005, rnd=True)
    for s in (-1, 1):
        k.box(*sorted((s * .03, s * .066)), a, a + .03, .01, H, "Metal", "#8c7346", .004); k.box(*sorted((s * .03, s * .066)), b2 - .03, b2, .01, H, "Metal", "#8c7346", .004)
        k.tube([(s * .13, b2 - .2, .55), (s * .13, b2 - .2, 2.35)], .02, "Metal", BRASS, 16); [k.tube([(s * .06, b2 - .2, z), (s * .13, b2 - .2, z)], .012, "Metal", BRASS, 10) for z in (.75, 2.15)]
    P.door("FrontDoor", -13., -.93, 0., 0, 2.5, 0)
    # all glass sliding doors: 2.8 x 3 m
    k = P.part("DoorGlass"); g = k; H, W = 2.98, 2.84
    for y0, y1 in ((-W / 2, -W / 2 + .07), (W / 2 - .07, W / 2)):
        k.box(-.03, .03, y0, y1, .014, H, "Frame", FRAME, .004)
    for z0, z1 in ((.014, .1), (H - .07, H)):
        k.box(-.03, .03, -W / 2, W / 2, z0, z1, "Frame", FRAME, .004)
    for s in (-1, 1):
        k.tube([(s * .07, W / 2 - .12, .8), (s * .07, W / 2 - .12, 1.5)], .012, "Chrome", STEEL, 10); [k.tube([(s * .03, W / 2 - .12, z), (s * .07, W / 2 - .12, z)], .008, "Chrome", STEEL, 8) for z in (.85, 1.45)]
    g = P.part("DoorGlass"); pane(g, "y", 0., -W / 2 + .06, W / 2 - .06, .09, H - .06)
    # inner doors: oak panel on a black rail, slides along the wall
    k = P.part("DoorOak"); W, H = 2.42, 2.96
    k.box(-.024, .024, -W / 2, W / 2, .012, H, "Wood", OAK, .004)
    for i in range(3):
        for s in (-1, 1):
            k.box(*sorted((s * .022, s * .032)), -W / 2 + .08 + i * (W - .16) / 3 + .01, -W / 2 + .08 + (i + 1) * (W - .16) / 3 - .01, .12, H - .12, "Wood", shade(OAK, .95 + .07 * i), .006, rnd=True)
    for s in (-1, 1):
        k.tube([(s * .075, W / 2 - .18, .9), (s * .075, W / 2 - .18, 1.35)], .014, "Metal", "#26282a", 12); [k.tube([(s * .03, W / 2 - .18, z), (s * .075, W / 2 - .18, z)], .01, "Metal", "#26282a", 8) for z in (.95, 1.3)]
    for y in (-W / 2 + .35, W / 2 - .35):
        k.box(.026, .036, y - .03, y + .03, H - .35, H + .12, "Metal", "#26282a", .003); k.lathe([(0, -.012), (.045, -.012), (.05, 0), (.045, .012), (0, .012)], "Metal", "#26282a", 20) if 0 else None
    # every inner door with its rail and lining
    for axis, n, c, z, yaw, w, n0, n1 in (("x", -7.34, -9.4, 0., 90., 2.3, -7.7, -7.4), ("x", -3.34, -4.675, 0., 90., 2.15, -3.6, -3.4), ("x", -7.34, -3.45, Z1, -90., 2.3, -7.7, -7.4), ("x", -7.34, 4.55, Z1, 90., 2.3, -7.7, -7.4),
                                       ("x", 7.04, -.15, Z1, 90., 2.3, 7.1, 7.4), ("x", 7.04, 2.9, Z1, -90., 2.3, 7.1, 7.4), ("y", 1.665, 18.6, Z1, 0., 2.3, 1.4, 1.6), ("y", 1.665, 10.65, Z1, 180., 2.3, 1.4, 1.6)):
        x, y = (c, n) if axis == "x" else (n, c)
        P.door("DoorOak", x, y, z, yaw, w, 1); S.lining(f, axis, n0, n1, c - w / 2, c + w / 2, z, 2.9, "#e4ddd0")
        sg = {90.: -1, -90.: 1, 0.: 1, 180.: -1}[yaw]; a, b2 = sorted((c - sg * 1.2, c + sg * 3.55))
        if axis == "y" or n < 7:
            b2 = min(b2, 22.6)
        wall = n1 if (n > n1 - .001) else n0; f.ax(axis, a, b2, min(n, wall) - .0, max(n, wall), z + 2.995, z + 3.04, "Metal", "#26282a", .004)


def terrace(P):
    k = P.mesh("Terrace"); f = P.mesh("Frames"); g = P.mesh("Glass"); po = P.mesh("Pool"); h = P.mesh("Hedges")
    X0, X1, Y0, Y1 = S.POOL; B = S.BUBBLE
    deck = (28.6, 35.7, -9., 11.)
    holes = [(X0 - .45, X1 + .45, Y0 - .45, Y1 + .45), (B[0] - .45, B[1] + .45, B[2] - .45, B[3] + .45), deck]
    S.tiles(k, 13.05, 36., -24., 30., 0., 1.2, .9, "Stone", "#d3cbbc", .006, .05, .05, off=.5, b=.004, bed="#a9a293", holes=holes)
    for a in ((13., 36.1, 30., 30.12), (36., 36.12, -24., 30.12), (13., 36.1, -24.12, -24.)):
        k.box(*a, -.3, .012, "Stone", LIME, .015)
    S.boards(k, *deck[:2], *deck[2:], .0, "y", .145, 3., "#b98d62", up=True, gap=.007, th=.04, var=.14, b=.004); k.box(*deck, -.16, -.045, "Plain", "#2d241c", 0)
    # coping and the two basins
    for x0, x1, y0, y1, level, depth in ((X0, X1, Y0, Y1, -.1, 2.2), (*B, -.1, .5)):
        for r in minus((x0 - .45, x1 + .45, y0 - .45, y1 + .45), [(x0, x1, y0, y1)]):
            lx, ly = r[1] - r[0], r[3] - r[2]; n = max(1, round(max(lx, ly) / 1.2))
            for i in range(n):
                q = (r[0] + lx * i / n, r[0] + lx * (i + 1) / n, r[2], r[3]) if lx > ly else (r[0], r[1], r[2] + ly * i / n, r[2] + ly * (i + 1) / n)
                k.box(q[0] + .002, q[1] - .002, q[2] + .002, q[3] - .002, -.05, .018, "Stone", shade("#e6e0d4", k.rng.uniform(.94, 1.05)), .012, rnd=True)
        zb = level - depth; t = .2
        po.plane(x0, x1, y0, y1, zb, "Mosaic", "#3f93b5" if depth > 1 else "#4fb0c4")
        W = "#4a9fbe" if depth > 1 else "#5ab8c8"
        po.quad([(x0, y1, zb), (x0, y0, zb), (x0, y0, 0), (x0, y1, 0)], "Mosaic", W, uv=[(y1, zb), (y0, zb), (y0, 0), (y1, 0)], normal=(1, 0, 0)); po.quad([(x1, y0, zb), (x1, y1, zb), (x1, y1, 0), (x1, y0, 0)], "Mosaic", W, uv=[(y0, zb), (y1, zb), (y1, 0), (y0, 0)], normal=(-1, 0, 0))
        po.quad([(x0, y0, zb), (x1, y0, zb), (x1, y0, 0), (x0, y0, 0)], "Mosaic", W, uv=[(x0, zb), (x1, zb), (x1, 0), (x0, 0)], normal=(0, 1, 0)); po.quad([(x1, y1, zb), (x0, y1, zb), (x0, y1, 0), (x1, y1, 0)], "Mosaic", W, uv=[(x1, zb), (x0, zb), (x0, 0), (x1, 0)], normal=(0, -1, 0))
        # a lighter band at the water line and lamps under water
        for r in ((x0, x1, y0, y0 + .012), (x0, x1, y1 - .012, y1), (x0, x0 + .012, y0, y1), (x1 - .012, x1, y0, y1)):
            po.box(*r, level - .12, level + .1, "Mosaic", "#e9f2f2", 0)
        zl = level - min(.9, depth * .55)
        if depth > 1:
            for y in np.linspace(y0 + 2, y1 - 2, 5):
                for x, s in ((x0, 1), (x1, -1)):
                    with po.at(x, y, zl, 0 if s > 0 else math.pi):
                        with po.at(0, 0, 0, 0, math.pi / 2):
                            po.lathe([(.0, .02), (.12, .02), (.14, .03), (.16, .0)][::-1], "Chrome", STEEL, 24); po.lathe([(.125, -.028), (0, -.032)], "Strip", (.62, .9, 1.), 20)
            P.lamp((x0 + x1) / 2, (y0 + y1) / 2, -1., 13., 130., (.45, .85, 1.))
            # broad steps in the north corner
            for i in range(7):
                z = level - .3 - i * .29
                if z > zb + .05:
                    po.box(x0, x0 + 3.2, y0, y0 + .4 + i * .38, zb, z, "Mosaic", shade(W, 1.12), .015)
                    po.box(x0, x0 + 3.2, y0 + .3 + i * .38, y0 + .41 + i * .38, z - .001, z + .004, "Mosaic", "#dff0f2", 0)
            rail = [(x0 + 3.4, y0 - .3, 0), (x0 + 3.4, y0 - .3, .8), (x0 + 3.4, y0 + .1, .88), (x0 + 3.4, y0 + 1.2, .45), (x0 + 3.4, y0 + 1.9, -.2), (x0 + 3.4, y0 + 2., -1.2)]
            k.tube(rail, .022, "Chrome", STEEL, 14, smooth=8)
        else:
            po.box(x0, x1, y0, y0 + .4, zb, level - .2, "Mosaic", shade(W, 1.15), .02); po.box(x0, x1, y1 - .4, y1, zb, level - .2, "Mosaic", shade(W, 1.15), .02); po.box(x0, x0 + .4, y0 + .4, y1 - .4, zb, level - .2, "Mosaic", shade(W, 1.15), .02); po.box(x1 - .4, x1, y0 + .4, y1 - .4, zb, level - .2, "Mosaic", shade(W, 1.15), .02)
            for i in range(8):
                a = math.tau * i / 8; po.cyl((x0 + x1) / 2 + 1.5 * math.cos(a), (y0 + y1) / 2 + 1.5 * math.sin(a), zb, zb + .02, .09, "Chrome", STEEL, 16)
            # a little mushroom that rains
            cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
            po.cyl(cx, cy, zb, 1.75, .07, "Gloss", SUN, 20); po.lathe([(.0, 2.15), (.35, 2.1), (.75, 1.9), (.95, 1.66), (.93, 1.62), (.7, 1.72), (.1, 1.78)][::-1], "Gloss", RED, 40, x=cx, y=cy)
            for i in range(9):
                a = math.tau * i / 9; r = .45 if i % 2 else .68; z = 2.06 if i % 2 else 1.955
                po.ball(cx + r * math.cos(a), cy + r * math.sin(a), z - .03, .11, .11, .05, "Gloss", "#f6f3ea", 14, 7)
            for i in range(26):
                a = math.tau * i / 26; po.tube([(cx + .93 * math.cos(a), cy + .93 * math.sin(a), 1.62), (cx + .97 * math.cos(a), cy + .97 * math.sin(a), 1.1), (cx + .99 * math.cos(a), cy + .99 * math.sin(a), level)], [.007, .009, .012], "Water", WHITEW, 5)
            P.slab(cx - .1, cx + .1, cy - .1, cy + .1, -.6, 1.7, "mushroom")
        P.basins.append(((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, level, depth))
    P.nook("zwembad", 18.6, 0., 0., 0., 2.); P.nook("pierenbad", 19.2, -14.5, 0., 0., 2.)
    # loungers and parasols on the deck
    for i, y in enumerate((-7.2, -3.4, .4, 4.2, 8.)):
        lounger(k, 32.4, y, math.pi if 0 else 0., (SEA, "#f2efe8", ORANGE, "#f2efe8", SEA)[i]); P.slab(31.4, 33.4, y - .38, y + .38, 0, .42, "lounger"); P.soft(31.4, 33.4, y - .38, y + .38, .42, "sofa")
    for y, c in ((-5.3, "#f4f1ea"), (2.3, "#2f6f94"), (6.1, "#f4f1ea")):
        parasol(k, 33.9, y, c); P.slab(33.75, 34.05, y - .15, y + .15, 0, 2., "parasol")
        with k.at(32.2, y, 0):
            k.cyl(0, 0, 0, .4, .2, "Wood", TEAK, 24); k.cyl(0, 0, .4, .43, .26, "Stone", "#e9e4d9", 28)
    with k.at(32.2, 2.3, .43):
        k.lathe([(0, 0), (.03, 0), (.036, .13), (.034, .135), (.03, .01), (0, .01)], "Clear", WHITE_, 16); k.cyl(0, 0, .012, .1, .03, "Gloss", "#f0932b", 14); k.tube([(.01, 0, .02), (.03, .0, .2), (.06, 0, .22)], .004, "Gloss", RED, 8)
    # bathing things
    with k.at(29.6, -8.2, .16, .4):
        pts = [(.42 * math.cos(a), .42 * math.sin(a), 0) for a in np.linspace(0, math.tau, 33)[:-1]]; k.tube(pts, .15, "Gloss", "#f3c23a", 20, closed=True)
    put(k, "rubber_duck_toy", 29.5, 10.2, .0, 2.6, 3.4); P.slab(29., 30., 9.7, 10.7, 0, .9, "duck")
    with k.at(19.1, 11.3, .0):
        for i, c in enumerate((SEA, "#f4f1ea", SEA, ORANGE)):
            k.cushion(0, 0, .045 + i * .085, .62, .42, .085, "Towel", c, .035, .004)
    kitchen(P, k); firepit(P, k)
    # under the balcony: big table and a hanging chair
    with k.at(15.6, 12.4, 0):
        k.box(-.55, .55, -1.5, 1.5, .7, .76, "Wood", TEAK, .012, rnd=True)
        for sx in (-.42, .42):
            for sy in (-1.3, 1.3):
                k.box(sx - .04, sx + .04, sy - .04, sy + .04, 0, .7, "Metal", "#2c2f31", .006)
        for sy in (-.95, 0, .95):
            for s in (-1, 1):
                put(k, "outdoor_table_chair_set_01_01", s * .95, sy, 0, math.pi if s > 0 else 0, 1.02)
        put(k, "wooden_bowl_02", 0, 0, .76, 0, 2.6); put(k, "lemon", .03, .05, .85, 0, 1.); put(k, "lemon", -.05, -.04, .85, 2, 1.)
    P.slab(14.5, 16.7, 10.8, 14., 0, .76, "table")
    for x, y, sc, p in ((13.9, 8.4, 1.5, "pachira_aquatica_01_d"), (13.9, 21.9, 1.5, "pachira_aquatica_01_c"), (18., 24.3, 1.35, "pachira_aquatica_01_a"), (13.9, -7.4, 1.35, "pachira_aquatica_01_d"), (35.2, 12.3, 1.4, "pachira_aquatica_01_c"), (35.2, -10.2, 1.4, "pachira_aquatica_01_d")):
        pot(k, x, y, 0., .38, .62, "#e9e5dc", p, sc, yaw=x + y); P.slab(x - .33, x + .33, y - .33, y + .33, 0, 1.6, "pot")
    # planting along the edges of the terrace
    bed(h, P, 13.6, 35.6, 28.4, 29.7, 0., 21, ("grass", "ball", "peri", "grass", "flower"), .8); P.slab(13.6, 35.6, 28.4, 29.7, 0, .75, "bed")
    bed(h, P, 18.5, 35.6, -23.7, -22.4, 0., 22, ("grass", "ball", "peri", "grass"), .8); P.slab(18.5, 35.6, -23.7, -22.4, 0, .75, "bed")
    for x, y in ((35.5, -18.), (35.5, -12.), (35.5, -1.5), (35.5, 5.5), (35.5, 17.), (35.5, 25.), (19.3, 25.5), (14.2, 27.6)):
        post(k, x, y, .6)


WHITE_ = (1., 1., 1.)


def lounger(k, x, y, yaw, col):
    """Sunbed, head end at +x."""
    with k.at(x, y, 0, yaw):
        for s in (-1, 1):
            k.box(-1., 1., s * .34 - .025, s * .34 + .025, .24, .31, "Wood", TEAK, .006, rnd=True)
            for px in (-.85, .75):
                k.box(px - .03, px + .03, s * .34 - .025, s * .34 + .025, 0, .25, "Wood", TEAK, .005, rnd=True)
        for i in range(13):
            k.box(-.98 + i * .098, -.91 + i * .098, -.32, .32, .3, .32, "Wood", TEAK, .004, rnd=True)
        k.cushion(-.36, 0, .37, 1.24, .6, .1, "Fabric", "#f2efe8", .04, .01, piping="#c9c3b6")
        k.cushion(.6, 0, .6, .78, .6, .1, "Fabric", "#f2efe8", .04, .01, pitch=.72, piping="#c9c3b6")
        k.cushion(.72, 0, .8, .24, .46, .1, "Fabric", col, .045, .02, pitch=.72)
        k.cushion(-.75, 0, .435, .42, .62, .03, "Towel", col, .012, .0)
        k.box(.3, .34, -.3, .3, .3, .62, "Wood", TEAK, .005)


def parasol(k, x, y, col):
    k.cyl(x, y, 0, .08, .34, "Stone", "#8f9193", 32); k.cyl(x, y, .05, 2.75, .026, "Wood", TEAK, 16)
    n = 8; r, z0, z1 = 1.65, 2.3, 2.78
    for i in range(n):
        a, b2 = math.tau * i / n, math.tau * (i + 1) / n; seg = 8
        A = np.array([x + r * math.cos(a), y + r * math.sin(a), z0]); B = np.array([x + r * math.cos(b2), y + r * math.sin(b2), z0]); T = np.array([x, y, z1])
        G = np.zeros((seg + 1, seg + 1, 3)); N = np.zeros_like(G)
        for p in range(seg + 1):
            for q in range(seg + 1):
                u, v = p / seg, q / seg; e = A * (1 - v) + B * v; G[p, q] = T * (1 - u) + e * u + np.array([0, 0, .07 * math.sin(math.pi * u) - .05 * u * math.sin(math.pi * v)])
        m = (a + b2) / 2; N[:] = np.array([math.cos(m) * .28, math.sin(m) * .28, 1.]) / 1.04
        UV = np.stack(np.meshgrid(np.linspace(0, 1.6, seg + 1), np.linspace(0, 1.2, seg + 1), indexing="ij"), -1)
        k.grid(G, N, UV, "Fabric", col); k.grid(G - np.array([0, 0, .006]), -N, UV, "Fabric", shade(col, .85))
        # valance
        k.quad([A - [0, 0, .16], B - [0, 0, .16], B, A], "Fabric", shade(col, .95), both=True)
        k.tube([T - [0, 0, .04], A + [0, 0, -.01]], .009, "Wood", TEAK, 6)
    k.ball(x, y, 2.83, .04, mat="Metal", col=BRASS, n=14, m=8)


def kitchen(P, k):
    """Outdoor kitchen under a pergola, beside the kitchen door."""
    x0, x1, y0, y1 = 13.5, 18., -22., -15.6
    for x in (x1 - .2,):
        for y in (y0 + .1, y1 - .1):
            k.box(x - .08, x + .08, y - .08, y + .08, 0, 3.1, "Metal", "#2c2f31", .008); P.slab(x - .1, x + .1, y - .1, y + .1, 0, 3., "post")
    for y in (y0 + .1, y1 - .1):
        k.box(x0 - .4, x1, y - .06, y + .06, 3.1, 3.3, "Metal", "#2c2f31", .008)
    for x in (x0 - .3, x1 - .2):
        k.box(x - .06, x + .06, y0, y1, 3.1, 3.3, "Metal", "#2c2f31", .008)
    for i in range(28):
        y = y0 + .3 + i * (y1 - y0 - .6) / 27; k.cbox((x0 + x1) / 2 - .2, y, 3.22, x1 - x0, .16, .022, "Wood", TEAK, .005, roll=.6)
    # counter in stone with an oak front
    c0, c1, d0, d1 = 13.15, 13.95, -21.9, -16.
    k.box(c0, c1, d0, d1, .1, .86, "Plaster", "#8e8270", 0); S.ledgestone(k, "y", c1, 1, d0, d1, .1, .86); S.ledgestone(k, "x", d1, 1, c0, c1 + .07, .1, .86)
    k.box(c0, c1 + .04, d0, d1, 0, .1, "Plain", "#1e2022", .004)
    k.box(c0 - .02, c1 + .13, d0 - .03, d1 + .1, .86, .92, "Granite", "#4a4c4e", .008)
    P.slab(c0, c1 + .1, d0, d1 + .1, 0, .92, "outdoor kitchen")
    with k.at(13.58, -20.5, .92):                                   # barbecue
        k.box(-.3, .3, -.5, .5, 0, .12, "Metal", "#7c8083", .01); k.box(.3, .33, -.5, .5, .0, .12, "Metal", "#aeb3b6", .006)
        for i in range(17):
            k.tube([(-.27, -.45 + i * .056, .135), (.27, -.45 + i * .056, .135)], .005, "Metal", "#4a4d50", 6)
        with k.at(-.3, 0, .14, 0, 0):
            k.tube([(.02, -.5, .3), (.02, .5, .3)], .02, "Metal", STEEL, 12); k.cushion(-.0, 0, .2, .06, 1., .5, "Metal", "#8f9498", .028, .0)
        for i in range(4):
            k.tube([(.33, -.36 + i * .24, .06), (.365, -.36 + i * .24, .06)], .024, "Chrome", STEEL, 14)
        for i in range(5):
            k.tube([(-.12 + .05 * (i % 2), -.34 + i * .15, .152), (.02 + .05 * (i % 2), -.31 + i * .15, .152)], .017, "Plain", "#8a3f22", 10)
        for i in range(3):
            k.cyl(.17, -.3 + i * .22, .14, .165, .05, "Plain", "#5b3019", 16)
    with k.at(13.55, -18.6, .92):                                   # pizza oven
        k.ball(0, 0, .0, .46, .5, .5, "Plaster", "#e6dfd0", 28, 14, z0=0.); k.box(.3, .48, -.22, .22, 0, .3, "Plaster", "#e6dfd0", .02)
        k.box(.47, .49, -.15, .15, .03, .22, "Plain", "#140d09", .004); k.box(.44, .485, -.1, .1, .035, .06, "Lamp", (1., .42, .08), .004); k.cyl(-.1, 0, .45, .8, .07, "Metal", "#3c3f42", 18)
    with k.at(13.55, -17.1, .92):                                   # sink and tap, towel, melon
        k.box(-.2, .22, -.28, .28, -.005, .006, "Chrome", STEEL, .004); k.box(-.16, .18, -.24, .24, .0, .008, "Metal", "#5b5f62", .002); k.tube([(-.22, 0, 0), (-.22, 0, .3), (-.1, 0, .36), (-.04, 0, .28)], .014, "Chrome", STEEL, 12, smooth=6)
        k.ball(.1, .65, .13, .17, .14, .13, "Gloss", "#3f7a35", 24, 12)
    for i in range(3):                                               # stools
        x, y = 14.75, -20.6 + i * 1.5
        k.cyl(x, y, .66, .72, .19, "Wood", TEAK, 28); k.cyl(x, y, 0, .02, .2, "Metal", "#2c2f31", 24); k.cyl(x, y, .02, .66, .025, "Metal", "#2c2f31", 14); k.tube([(x + .16 * math.cos(a), y + .16 * math.sin(a), .25) for a in np.linspace(0, math.tau, 25)[:-1]], .009, "Metal", "#2c2f31", 8, closed=True)
    P.slab(14.55, 14.95, -20.85, -17.4, 0, .7, "stools")
    for y in (-20., -17.6):
        k.tube([(15.8, y, 3.1), (15.8, y, 2.55)], .006, "Plain", "#111111", 6); k.lathe([(.19, 2.3), (.2, 2.32), (.07, 2.5), (.03, 2.56), (0, 2.56)], "Metal", "#2c2f31", 28, x=15.8, y=y); k.ball(15.8, y, 2.36, .06, mat="Lamp", col=WARMLAMP, n=16, m=8)
    P.lamp(15.8, -18.8, 2.2, 9., 60.); P.nook("bbq", 15.4, -19.8, 0., 180., 1.6)


def firepit(P, k):
    """Round sofa with a fire, south of the pool."""
    x, y = 29.5, 21.5
    put(k, "stone_fire_pit", x, y, 0., 0, 1.1); P.slab(x - .75, x + .75, y - .75, y + .75, 0, .7, "fire")
    for i in range(7):
        a = i * .9; r = .12 + .18 * (i % 3) / 2; h = .5 + .25 * ((i * 7) % 3) / 2
        k.lathe([(0, .25), (.09, .3), (.12, .42), (.07, .28 + h * .6), (.0, .28 + h)], "Lamp", (1., .38 + .12 * (i % 2), .06), 10, x=x + r * math.cos(a), y=y + r * math.sin(a))
    for j in range(5):
        with k.at(x, y, .2, j * 1.26, .25):
            k.tube([(-.38, 0, 0), (.38, 0, 0)], .05, "Rock", "#4a3322", 10)
    n = 7
    for i in range(n):
        a = math.radians(-75 + i * 25) + .0; r = 2.75
        with k.at(x + r * math.cos(a), y + r * math.sin(a), 0, a + math.pi):
            w = 2 * r * math.tan(math.radians(12.5)) + .1
            k.box(-.38, .38, -w / 2, w / 2, .06, .24, "Wood", TEAK, .01, rnd=True); k.cushion(.02, 0, .34, .72, w, .2, "Fabric", "#e4ded1", .06, .02, piping="#b8b0a0"); k.cushion(-.32, 0, .62, .2, w, .5, "Fabric", "#e4ded1", .07, .02, pitch=-.12)
            if i % 2:
                k.cushion(-.12, .1, .6, .14, .44, .4, "Fabric", (ORANGE, SEA, SUN)[i // 2], .06, .03, pitch=-.25)
    P.couch(x + 1.95, x + 3.15, y - 2.2, y + 2.2, 0, "e", .45, .8); P.couch(x - .2, x + 2.2, y - 3.1, y - 2.2, 0, "n", .45, .8); P.couch(x - .2, x + 2.2, y + 2.2, y + 3.1, 0, "s", .45, .8)
    P.lamp(x, y, 1., 8., 55., (1., .5, .18)); P.nook("kampvuur", x - 1.7, y, 0., 0., 1.8)


def beach(P):
    """Timber path down to the sand, with rope posts and small lamps; it follows the ground."""
    k = P.mesh("Path"); y = 2.; x = 36.2; w = 1.5
    while x < 93.5:
        z = slope(x + .15); z = math.ceil(z / .08) * .08 + .03
        k.box(x, x + .285, y - w, y + w, z - .05, z, "Wood", shade("#a98a66", k.rng.uniform(.75, 1.15)), .006, rnd=True); x += .3
    for s in (-1, 1):
        xs = np.arange(36.5, 93.6, 3.8); top = []
        for x in xs:
            z = slope(x); k.cyl(x, y + s * (w + .12), z - .3, z + .95, .06, "Wood", "#8d7152", 14, b=.02); top.append((x, y + s * (w + .12), z + .82))
        for a, b2 in zip(top, top[1:]):
            q = [np.array(a) * (1 - t) + np.array(b2) * t - np.array([0, 0, .22 * math.sin(math.pi * t)]) for t in np.linspace(0, 1, 9)]; k.tube(q, .016, "Fabric", "#cdb88f", 8)
        for i in range(0, len(xs), 2):
            a = top[i]; k.cyl(a[0], a[1], a[2] + .13, a[2] + .24, .045, "Lamp", WARMLAMP, 12); k.cyl(a[0], a[1], a[2] + .24, a[2] + .26, .06, "Metal", "#33363a", 14)
        k.box(36.2, 93.4, y + s * (w - .25) - .05, y + s * (w - .25) + .05, -9, -8.9, "Plain", "#000000", 0) if 0 else None
    P.nook("strand", 93., 2., slope(93.), 0., 2.5)
