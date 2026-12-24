"""Roof terrace: helicopter deck, hot tub, lounge under a pergola, mini golf, planting. And the green roofs of the kitchen and the garage."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, minus
from plan import *
import shell as S
import furniture as F
import green
import hinkel

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
HOLE2 = (3.9, 6.4, -1.8, 5.4); SKY = (-10.85, -5.15, -2.85, 2.45); LB = (S.LIFT_B[0] - 1.1, S.LIFT_B[0] + 1.1, S.LIFT_B[1] - 1.1, S.LIFT_B[1] + 1.1)
TUB = (14.6, 18.3, 1.5)


def build(P):
    k = P.mesh("Roof"); h = P.mesh("RoofGreen"); z = Z2; pav = (-2.46, 6.9, -3.6, 6.9); pad = S.PAD
    low = (TUB[0] - 3.7, TUB[0] + 3.7, TUB[1] - 3.7, TUB[1] + 3.7); golf = (-4.4, 4.6, 16.4, 21.4)
    for r, hs in (((-15.7, 10.7, -24.85, -7.4), [pad[:4]]), ((-14.9, 8.1, -7.4, 7.4), [pav, SKY, HOLE2]), ((-6.5, 19.05, 7.4, 23.55), [low, golf])):
        S.tiles(k, *r, z, .95, .95, "Stone", "#cdc6b8", .007, .03, .05, b=.004, bed="#6f6a61", holes=hs)
    S.boards(k, *pav, z - .02, "y", .145, 2.6, "#b08a5c", var=.14, holes=[HOLE2, LB]); S.holed(k, *LB, *S.LIFT_B, 1.0, z - .03, z, "Wood", "#b08a5c")
    for q in minus(pav, [HOLE2, LB]):
        k.plane(*q, z - .024, "Plain", "#2e231a")
    for r in ((HOLE2[0] - .06, HOLE2[0], HOLE2[2] - .06, HOLE2[3] + .06), (HOLE2[1], HOLE2[1] + .06, HOLE2[2] - .06, HOLE2[3] + .06), (HOLE2[0], HOLE2[1], HOLE2[3], HOLE2[3] + .06), (HOLE2[0], HOLE2[1], HOLE2[2] - .06, HOLE2[2])):
        k.box(*r, C1 - .02, z + .012, "Wood", WALNUT, .004)
    heli(P, k, z); tub(P, k, z, low); lounge(P, k, h, z); golfcourse(P, k, z, golf); hinkel.build(P)
    # pavilion: bar with juice, chairs, plants
    for i, (n, w) in enumerate((("trip4", 1.7), ("trip12", 1.7), ("trip21", 1.7))):    # travel pictures along the stairs
        F.framed(k, n, 6.88, -.6 + i * 2.3, z + 2.0, W_, w, fw=.04, col=WALNUT, mount=.07)
    with k.at(-.6, 4.6, z, 0):
        put(k, "modern_arm_chair_01", 0, 0, 0, N_ + .3); put(k, "side_table_01", 1.0, .2, 0); put(k, "modern_arm_chair_01", 2.0, 0, 0, N_ - .3)
    P.slab(-1.1, -.1, 4.1, 5.1, z, z + .9); P.slab(.1, 2., 4.2, 5.1, z, z + .9)
    for x, y, p, s in ((-2.0, -3.1, "pachira_aquatica_01_a", 1.4), (-2.0, 6.4, "pachira_aquatica_01_c", 1.3)):
        F.plant(k, p, x, y, z, .26, .5, s, "#e2dccf"); P.slab(x - .28, x + .28, y - .28, y + .28, z, z + 1.4)
    # on top of the pavilion: panels that make electricity
    for i in range(4):
        for j in range(5):
            with k.at(-1.8 + i * 2.35, -2.9 + j * 2.1, z + 3.86, 0, pitch=0, roll=0):
                with k.at(0, 0, .16, N_ * -1, pitch=-.2):
                    k.box(-.5, .5, -.98, .98, -.03, 0, "Metal", "#b9bec2", .004); k.box(-.48, .48, -.96, .96, -.005, .004, "Gloss", "#122a55", .001); k.boxes([(-.48 + a * .24, 0, .005) for a in range(1, 4)], [(.006, 1.9, .002)], "Plain", "#8fa3b8", 0); k.boxes([(0, -.96 + b * .32, .005) for b in range(1, 6)], [(.95, .006, .002)], "Plain", "#8fa3b8", 0)
                k.box(-.9, .9, -.45, -.42, -.02, .28, "Metal", "#8a8f93", .004); k.box(-.9, .9, .4, .43, -.02, .08, "Metal", "#8a8f93", .004)
    # green roofs lower down
    for r, sd in (((10.6, 13.45, -21.25, -7.55), 5), ((-13.25, 10.3, -23.25, -21.35), 8)):
        k.box(*r, Z1 - .05, Z1 + .03, "Rock", "#8f877a", 0); q = (r[0] + .35, r[1] - .35, r[2] + .3, r[3] - .3); green.bed(h, P, *q, Z1 + .02, sd, ("grass", "grass", "ball"), 1.0)
    # pots on the western part
    for x, y, p, s in ((-14.2, -6.6, "pachira_aquatica_01_d", 1.1), (-14.2, 2.6, "pachira_aquatica_01_c", 1.4), (-4.0, 6.6, "pachira_aquatica_01_d", 1.), (-11.6, 6.7, "pachira_aquatica_01_a", 1.4), (10., -8.2, "pachira_aquatica_01_d", 1.1)):
        green.pot(h, x, y, z, .34, .6, "#5a5f62", p, s, x); P.slab(x - .34, x + .34, y - .34, y + .34, z, z + 1.5)


def heli(P, k, z):
    """The helicopter deck, 16.5 m square, with lights along the edge."""
    x0, x1, y0, y1, top = S.PAD; cx, cy = (x0 + x1) / 2, (y0 + y1) / 2; P.slab(x0, x1, y0, y1, z - .1, top, "helideck")
    k.prism(rounded(x0, x1, y0, y1, .5, 6), z - .02, top, "Concrete", "#6d747a", b=.03, bottom=False); t = top + .003
    k.prism(rounded(x0 + .25, x1 - .25, y0 + .25, y1 - .25, .4, 6), top - .01, t, "Epoxy", "#4b5359", b=0, bottom=False)
    for a, b, c, d in ((x0 + .5, x1 - .5, y0 + .5, y0 + .68), (x0 + .5, x1 - .5, y1 - .68, y1 - .5), (x0 + .5, x0 + .68, y0 + .68, y1 - .68), (x1 - .68, x1 - .5, y0 + .68, y1 - .68)):
        k.box(a, b, c, d, t - .002, t + .003, "Plain", "#f3f3ee", 0)
    k.lathe([(6.5, t + .003), (5.9, t + .003)], "Plain", SUN, 96, x=cx, y=cy); k.lathe([(5.8, t + .003), (5.7, t + .003)], "Plain", "#f3f3ee", 96, x=cx, y=cy)
    for a in (-1.45, 1.45):
        k.box(cx + a - .42, cx + a + .42, cy - 2.6, cy + 2.6, t - .002, t + .004, "Plain", "#f7f7f2", 0)
    k.box(cx - 1.1, cx + 1.1, cy - .42, cy + .42, t - .002, t + .004, "Plain", "#f7f7f2", 0)
    for i in range(6):                                                              # edge lights, green; corners yellow
        u = i / 6
        for x, y in ((x0 + .12 + (x1 - x0 - .24) * u, y0 + .12), (x1 - .12, y0 + .12 + (y1 - y0 - .24) * u), (x1 - .12 - (x1 - x0 - .24) * u, y1 - .12), (x0 + .12, y1 - .12 - (y1 - y0 - .24) * u)):
            k.cyl(x, y, top, top + .05, .07, "Metal", "#8a8f93", 20); k.ball(x, y, top + .05, .05, mat="Neon", col=SUN if i == 0 else (.2, 1., .45), n=14, m=8, z0=-.2)
    k.tube([(x, y, top - .07) for x, y in rounded(x0 - .012, x1 + .012, y0 - .012, y1 + .012, .51, 6)], .014, "Strip", (.6, .85, 1.), 6, closed=True)
    P.nook("helidek", cx, cy, top, 0, 3.)
    # wind sock and a red cabinet with the fire extinguisher
    x, y = 8.6, -23.6; k.cyl(x, y, z, z + .06, .2, "Metal", "#8a8f93", 24); k.rod((x, y, z), (x, y, z + 3.6), .035, "Metal", "#e7e9ea"); k.ball(x, y, z + 3.62, .05, mat="Neon", col=(1., .2, .1), n=12, m=8)
    with k.at(x, y, z + 3.35, -.5, pitch=.12):
        for i in range(5):
            r0, r1 = .24 - i * .03, .24 - (i + 1) * .03
            for s in (1, -1):
                an = np.linspace(0, math.tau, 21); G = np.array([[(.08 + (i + e) * .36, (r0 if e == 0 else r1) * math.cos(a) + 0., (r0 if e == 0 else r1) * math.sin(a) - .02 * (i + e) ** 2) for a in an] for e in (0, 1)]); k.grid(G, np.array([[(.1, s * math.cos(a), s * math.sin(a)) for a in an]] * 2), G[..., :2], "Fabric", "#e8622e" if i % 2 == 0 else "#f6f4ee")
    with k.at(7.6, -8.2, z, 0):
        k.box(-.2, .2, -.3, .3, 0, 1.1, "Gloss", "#c8281e", .02); k.box(.2, .21, -.22, .22, .2, .95, "Satin", "#f4f4f2", .004)
    P.slab(7.35, 7.85, -8.55, -7.85, z, z + 1.1)
    with k.at(0., -3.9 - .075, z + 2.95, N_):                                      # sign on the glass of the pavilion
        k.box(0, .03, -.95, .95, -.36, .36, "Satin", "#15171a", .01)
        with k.at(.033, 0, 0):
            F.pic(k, "sign_heli", 1.75, None, 0, "PicsGlow")


def tub(P, k, z, low):
    """Hot tub in a wooden platform with two broad steps."""
    x, y, r = TUB; a, b = z + .24, z + .48; up = (x - 2.7, x + 2.7, y - 2.7, y + 2.7); hole = (x - r - .18, x + r + .18, y - r - .18, y + r + .18); lev, bot = b - .06, z + .02
    P.slab(*low, z - .1, a, "tub step"); P.slab(*up, z - .1, b, "tub deck"); P.basins.append((x, y, r, r, lev, lev - bot))
    for q, t in ((low, a), (up, b)):
        for ax, n, u, v in (("x", q[2], q[0], q[1]), ("x", q[3], q[0], q[1]), ("y", q[0], q[2], q[3]), ("y", q[1], q[2], q[3])):
            s = -1 if n in (q[0], q[2]) else 1; k.ax(ax, u, v, *sorted((n, n - s * .03)), t - .24, t - .03, "Wood", shade(TEAK, .85), .004); k.ax(ax, u + .05, v - .05, *sorted((n - s * .004, n + s * .008)), t - .05, t - .036, "Strip", WARMLAMP, .001)
    S.boards(k, *low, a - .03, "y", .145, 2.6, "#b08a5c", th=.03, var=.14, holes=[(up[0] + .03, up[1] - .03, up[2] + .03, up[3] - .03)]); S.boards(k, *up, b - .03, "y", .145, 2.6, "#b08a5c", th=.03, var=.14, holes=[hole])
    i0 = (x - r, x + r, y - r, y + r)
    for q in minus(hole, [i0]):
        k.box(*q, b - .07, b + .012, "Stone", "#e9e4da", .02)
    k.plane(*i0, bot, "Mosaic", "#3f9fb4")
    for ax, n, sg in (("x", i0[2], 1), ("x", i0[3], -1), ("y", i0[0], 1), ("y", i0[1], -1)):
        u, v = (i0[0], i0[1]) if ax == "x" else (i0[2], i0[3]); k.ax(ax, u, v, *sorted((n, n - sg * .05)), bot, b - .07, "Mosaic", "#5cb8c8", 0); k.ax(ax, u + .3, v - .3, *sorted((n, n + sg * .012)), bot + .12, bot + .15, "Neon", (.25, .8, 1.), 0)
        k.ax(ax, u, v, *sorted((n, n + sg * .42)), bot, bot + .14, "Mosaic", "#4aa9bd", .01)
        for t in (-.8, 0, .8):
            p = (x + t, n + sg * .006) if ax == "x" else (n + sg * .006, y + t)
            with k.at(*p, bot + .26, {("x", 1): S_, ("x", -1): N_, ("y", 1): 0., ("y", -1): PI}[(ax, sg)]):
                k.plate(circle(0, 0, .035, 20), .01, "Chrome", STEEL, 0, .003)
    P.lamp(x, y, b + 1.2, 8., 45., (.45, .85, 1.)); P.nook("bubbelbad", x - 2.2, y, b, 0, 1.6)
    # towels, a little table, two loungers looking at the bay
    put(k, "side_table_01", low[0] - .6, 16.2, z, 0); P.slab(low[0] - .9, low[0] - .3, 15.9, 16.5, z, z + .6); put(k, "rubber_duck_toy", low[0] - .6, 16.2, z + .55, 2., .6)
    for yy in (9.6, 11.6):
        with k.at(15.6, yy, z, 0):
            k.box(-1., .95, -.36, .36, .2, .27, "Wood", TEAK, .01); [k.cbox(a_, b_, .1, .05, .05, .2, "Wood", TEAK, .006) for a_ in (-.85, .8) for b_ in (-.3, .3)]; k.cushion(.3, 0, .32, 1.3, .68, .1, "Fabric", "#f4efe2", .04, .008); k.cushion(-.68, 0, .5, .78, .68, .1, "Fabric", "#f4efe2", .04, .008, pitch=.6); k.cushion(-.83, 0, .68, .2, .42, .09, "Fabric", ORANGE, .04, .01, pitch=.6)
        P.slab(14.6, 16.6, yy - .38, yy + .38, z, z + .5)


def lounge(P, k, h, z):
    """Pergola with lights, a big sofa and hanging chairs."""
    x0, x1, y0, y1, H = -3.6, 4.2, 9.2, 14.8, 2.95
    for x in (x0, x1):
        for y in (y0, y1):
            k.cbox(x, y, z + H / 2, .14, .14, H, "Wood", shade(TEAK, .9), .012); k.cbox(x, y, z + .03, .24, .24, .06, "Metal", "#4a4d50", .006); P.slab(x - .1, x + .1, y - .1, y + .1, z, z + 2.6)
        k.cbox(x, (y0 + y1) / 2, z + H + .08, .1, y1 - y0 + .8, .2, "Wood", shade(TEAK, .9), .01)
    for i in range(19):
        k.cbox((x0 + x1) / 2, y0 - .3 + i * (y1 - y0 + .6) / 18, z + H + .24, x1 - x0 + .9, .05, .14, "Wood", TEAK, .006)
    for q in range(4):                                                              # strings of lights
        y = y0 + .5 + q * 1.55; p = [(x0 + (x1 - x0) * t, y + .2 * math.sin(t * 7 + q), z + H - .02 - .22 * 4 * ((t * 3) % 1) * (1 - (t * 3) % 1)) for t in np.linspace(0, 1, 37)]; k.tube(p, .006, "Plain", "#1b1d20", 5)
        for i in range(2, 36, 4):
            k.ball(p[i][0], p[i][1], p[i][2] - .045, .03, mat="Lamp", col=WARMLAMP, n=12, m=8); k.cyl(p[i][0], p[i][1], p[i][2] - .02, p[i][2] + .01, .014, "Plain", "#1b1d20", 8)
    so = "#cfc7b8"; F.carpet(k, -2.6, 3.0, 10.1, 13.9, z, "#d9d2c2", "#3f6f86", "Towel", .08, .12)
    with k.at(.2, 14.1, z, N_):
        F.sofa_unit(k, 4.2, .98, so, split=4); [F.arm(k, s * 2.2, .98, so) for s in (-1, 1)]; [F.pillow(k, -.15, q, .68, .42, c, a, 1.2) for q, c, a in ((-1.7, SEA, .3), (-.6, SUN, -.2), (1.65, ORANGE, -.3))]
    P.couch(-2.2, 2.6, 13.6, 14.6, z, "s")
    with k.at(-2.75, 11.6, z, 0):
        F.sofa_unit(k, 2.2, .98, so, split=2); [F.arm(k, s * 1.2, .98, so) for s in (-1, 1)]; F.pillow(k, -.15, .6, .68, .42, RED, .3, 1.2)
    P.couch(-3.25, -2.25, 10.3, 12.9, z, "w"); put(k, "stone_fire_pit", .3, 11.9, z, 0, .8) if 0 else None
    k.cyl(.3, 11.9, z, z + .34, .55, "Stone", "#b9b1a3", 48, b=.02); k.cyl(.3, 11.9, z + .34, z + .38, .62, "Marble", "#efe9dd", 48, b=.01); put(k, "wooden_bowl_02", .3, 11.9, z + .38, 0, 2.4); put(k, "lemon", .3, 11.88, z + .42, .4, 1.1); put(k, "food_apple_01_01", .42, 12.0, z + .42, 1., 1.); P.slab(-.3, .9, 11.3, 12.5, z, z + .4)
    for y in (10.7, 12.9):                                                          # hanging egg chairs
        x = 3.35; k.rod((x, y, z + H), (x, y, z + 1.75), .008, "Metal", "#3a3d40", 6); n = 20
        for i in range(n):
            a = math.tau * i / n; p = [(x + .48 * math.sin(t) * math.cos(a) * (1. if math.cos(a) > -.35 or t > 1.9 else 1.), y + .46 * math.sin(t) * math.sin(a), z + 1.12 + .66 * math.cos(t)) for t in np.linspace(.05 if abs(a - PI) > .95 else 1.95, 3.0, 12)]; k.tube(p, .009, "Wood", "#c9a577", 6)
        for t in np.linspace(.35, 2.8, 8):
            o = .95 if t < 1.95 else 0.; an = np.linspace(-PI + o, PI - o, 30); k.tube([(x + .48 * math.sin(t) * math.cos(a), y + .46 * math.sin(t) * math.sin(a), z + 1.12 + .66 * math.cos(t)) for a in an], .008, "Wood", "#c9a577", 6)
        k.cushion(x - .02, y, z + .66, .62, .62, .14, "Fabric", "#f4efe2", .06, .02); k.cushion(x + .3, y, z + 1.05, .14, .56, .6, "Fabric", "#f4efe2", .06, .02, pitch=-.15); P.slab(x - .45, x + .45, y - .45, y + .45, z + .3, z + 1.8)
    P.lamp(.3, 12., z + 2.4, 9., 70.)
    # planters around the edge
    for r, sd in (((-6.35, -5.45, 8.0, 23.4), 3), ((-5.3, 10.2, 22.5, 23.4), 6), ((8.7, 14.6, 7.75, 8.45), 9)):
        x0_, x1_, y0_, y1_ = r; k.box(x0_ - .05, x1_ + .05, y0_ - .05, y1_ + .05, z, z + .5, "Plaster", "#e2dccf", .02); k.box(x0_, x1_, y0_, y1_, z + .46, z + .505, "Rock", "#4a3526", 0); green.bed(h, P, *r, z + .46, sd, ("grass", "ball", "flower", "grass", "peri"), .8, curb=False); P.slab(x0_ - .05, x1_ + .05, y0_ - .05, y1_ + .05, z, z + .9, "planter")


def golfcourse(P, k, z, r):
    """Mini golf: three holes."""
    x0, x1, y0, y1 = r; k.box(x0, x1, y0, y1, z - .03, z + .012, "Turf", "#5a9a3f", .004)
    for a in ((x0 - .06, x1 + .06, y0 - .06, y0), (x0 - .06, x1 + .06, y1, y1 + .06), (x0 - .06, x0, y0, y1), (x1, x1 + .06, y0, y1)):
        k.box(*a, z - .03, z + .05, "Wood", TEAK, .006)
    k.prism([(x0 + 2 + 1.1 * math.cos(a) * (1 + .2 * math.sin(2 * a)), y0 + 1.3 + .7 * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], z + .01, z + .016, "Towel", "#e8d7a8", bottom=False)
    for i, (x, y, c) in enumerate(((x0 + 1.0, y1 - 1., RED), (x0 + 4.7, y0 + 1.0, SUN), (x1 - 1., y1 - 1.3, SEA))):
        k.lathe([(.07, z + .014), (0, z + .014)], "Plain", "#0d0f10", 20, x=x, y=y); k.rod((x, y, z), (x, y, z + 1.1), .01, "Satin", "#f4f4f2", 8)
        for s in (1, -1):
            k._push("Fabric", np.array([(x, y + s * .001, z + 1.08), (x, y + s * .001, z + .84), (x + .32, y + s * .001, z + .96)]), np.broadcast_to((0., s, 0.), (3, 3)), [(0, 0), (0, .2), (.3, .1)], lin(c), None, [(0, 1, 2)], None)
    k.box(x0 + 4.6, x0 + 4.9, y0 + 2.6, y0 + 4.0, z + .0, z + .22, "Gloss", RED, .05); k.box(x0 + 4.59, x0 + 4.91, y0 + 3.15, y0 + 3.45, z + .01, z + .12, "Plain", "#0d0f10", .0)
    for i, (x, y, c) in enumerate(((x0 + 2.8, y0 + 2.9, "#ffffff"), (x1 - 2.3, y0 + 3.2, SUN), (x0 + 1.4, y1 - 1.4, "#ffffff"))):
        k.ball(x, y, z + .035, .024, mat="Gloss", col=c, n=12, m=8)
    k.tube([(x1 - 2.2, y0 + 3.4, z + .02), (x1 - 2.75, y0 + 3.9, z + .035)], .009, "Chrome", STEEL, 8); k.cbox(x1 - 2.2, y0 + 3.37, z + .03, .03, .11, .035, "Metal", STEEL, .006)
    P.nook("minigolf", (x0 + x1) / 2, y0 + 2.6, z, 0, 2.)
