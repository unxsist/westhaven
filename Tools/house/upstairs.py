"""The other rooms of the first floor: landing with the book wall, bathroom, dressing room, guests, trophies, and the deck outside."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, spline, minus
from plan import *
import shell as S
import furniture as F
import ground as G
import toys as T

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
DARKW = "#2d4a6e"


# ==================================================================== landing
def landing(P):
    k = P.mesh("Landing", True); g = P.mesh("GlassIn", True); z = Z1; col = "#c9a577"; A = S.LIFT_A; LA = (A[0] - 1.1, A[0] + 1.1, A[1] - 1.1, A[1] + 1.1)
    for r in ((-12.95, 6.46, -7.4, -3.4), (-5.4, 6.46, -3.4, -.4), (-2.4, 6.46, -.4, 7.1)):
        S.boards(k, *r, z - .02, "x", .2, 2.6, col, var=.1, holes=[LA])
        for q in minus(r, [LA]):
            k.plane(*q, z - .024, "Plain", "#3a2c20")
    S.holed(k, *LA, *A, 1.0, z - .03, z, "Wood", col)
    for a, b, c, d in ((-4.6, -2.3, -7.7, -7.4), (3.4, 5.7, -7.7, -7.4), (-1.3, 1., 7.1, 7.4), (-10.4, -8., -7.7, -7.4)):
        k.box(a, b, c, d, z - .03, z, "Wood", shade(col, .95), .002)
    F.trim(k, -12.9, 6.46, -7.4, 7.1, z, C1, {"N": [(-12.9, -4.6), (-4.6, -2.3), (3.4, 5.7)], "S": [(-12.9, -2.4), (-1.3, 1.), (1.75, 4.05)], "W": None, "E": None})
    # the wall of books; the middle part is the door to the secret room
    for a, b, c, s in ((-12.66, -10.44, 3, 1), (-7.96, -4.82, 4, 5)):
        with k.at((a + b) / 2, -7.4, z, S_):
            bookwall(k, b - a, c, s)
        P.slab(a, b, -7.4, -7.04, z, z + 3.)
    d = P.part("DoorBook")
    with d.at(0, 1.2, 0, PI):
        bookwall(d, 2.38, 3, 3, True)
    d.box(0, .05, .01, 2.39, .0, 2.88, "Satin", "#20262c", .004)                                           # its back, as seen from the cave
    for a in (.35, .95, 1.45, 2.05):
        d.box(.05, .06, a - .24, a + .24, .25, 2.65, "Metal", "#4a545d", .01)
    d.tube([(.1, 2.1, 1.0), (.1, 2.1, 1.5)], .018, "Chrome", STEEL, 10); [d.tube([(.05, 2.1, q), (.1, 2.1, q)], .012, "Chrome", STEEL, 8) for q in (1.06, 1.44)]; d.box(.05, .062, 1.12, 1.28, 1.2, 1.36, "Neon", (.2, .7, 1.), .004); d.box(-.3, .05, .04, 2.36, .0, .006, "Neon", (.15, .55, 1.), 0)
    P.door("DoorBook", -10.4, -7.4, z, -90, 2.4, 0); P.nook("boekdeur", -9.2, -6.25, z, -90, 1.35)
    # along the railing: globe, reading chair, plants, rug
    k.prism(rounded(-11.9, -6.2, -5.75, -4.55, .06), z, z + .014, "Plush", "#8d3b32", b=.006, bottom=False); k.prism(rounded(-11.8, -6.3, -5.65, -4.65, .04), z + .01, z + .0165, "Plush", "#b4553f", b=.002, bottom=False)
    for i in range(11):
        k.cbox(-11.55 + i * .5, -5.15, z + .017, .3, .3, .003, "Plush", "#e9d3a4" if i % 2 else "#2c4a6a", .001, yaw=PI / 4)
    put(k, "mid_century_lounge_chair", -5.1, -4.4 + .3, z, N_ - .5, .85) if 0 else None
    k.cyl(-12.35, -3.95, z, z + .62, .05, "Wood", WALNUT, 16); T.globe(k, -12.35, -3.95, z + .6, .24); P.slab(-12.7, -12.05, -4.3, -3.65, z, z + 1.1)
    F.framed(k, "art0", .05, -7.4, z + 1.75, S_, 1.5, col=WALNUT); F.framed(k, "sign_trophy", -3.45, -7.4, z + 3.35, S_, .9, mount=0, fw=.015, col="#1b1d20")
    with k.at(.05, -7.4, z, S_):
        F.cabinet(k, 1.5, .74, .42, 3, OAK, "Wood", plinth=0., z=.14); k.boxes([(a, b, .07) for a in (.08, .34) for b in (-.6, .6)], [(.04, .04, .14)], "Metal", "#2a2d30", .004); put(k, "bronze_whale_statue", .22, .35, .74, .5, .32); F.vase(k, .22, -.45, .74, .34, .09, SEA, kind=2); F.stack(k, .22, -.12, .74, 3, 1.6, 4)
    P.slab(-.7, .8, -7.4, -6.95, z, z + .9)
    for x, y, p, sc in ((-1.95, 3.0, "pachira_aquatica_01_d", 1.1), (6.0, -6.9, "pachira_aquatica_01_a", 1.25)):
        F.plant(k, p, x, y, z, .25, .48, sc, "#e9e2d6"); P.slab(x - .28, x + .28, y - .28, y + .28, z, z + 1.4)
    # sitting corner by the window
    F.carpet(k, 1.9, 5.4, -5.95, -2.35, z, "#e6dcc8", "#c9b48f"); 
    with k.at(4.75, -3.0, z, PI - .35):
        put(k, "modern_arm_chair_01", 0, 0, 0)
    with k.at(4.75, -5.3, z, PI + .35):
        put(k, "modern_arm_chair_01", 0, 0, 0)
    put(k, "coffee_table_round_01", 3.0, -4.15, z, 0, .72); P.nook("album", 1.95, -4.15, z, 0, 1.4); P.slab(2.5, 3.5, -4.6, -3.7, z, z + .5); P.slab(4.3, 5.25, -3.45, -2.55, z, z + .9); P.slab(4.3, 5.25, -5.75, -4.85, z, z + .9)
    F.pendant(k, 3.0, -4.15, z + 2.5, C1, .34, "#f4efe2", "drum")
    F.framed(k, "trip7", 1.37, 7.1, z + 1.9, N_, .36, fw=.03, col=WALNUT) if 0 else None
    # stairs to the roof: oak treads between two steel beams
    ax, ay, az, bx, by, bz, half = S.STAIR2; P.stair(*S.STAIR2); n = 28; rise, run = (bz - az) / n, (by - ay) / n; f = lambda y: az + (y - ay) / (by - ay) * (bz - az)
    for i in range(n):
        y = ay + i * run; h = az + (i + 1) * rise; k.box(ax - half + .06, ax + half - .06, y + run - .03, y + .01, h - .06, h, "Wood", shade(OAK, k.rng.uniform(.94, 1.06)), .008, rnd=True); k.box(ax - half + .1, ax + half - .1, y - .012, y - .004, h - .068, h - .06, "Strip", WARMLAMP, .001)
    for s in (-1, 1):
        with k.at(ax + s * (half - .03), 0, 0, PI / 2):                                                     # plate works in (y, z) of the frame
            poly = [(0, 0)]
        pts = [(ay + .05, az), (ay - .32, az), (by, bz - .28), (by, bz + .0), (ay + .05, az + .24)]
        with k.at(ax + s * (half - .03), 0, 0, 0):
            k.plate(pts, .05, "Metal", "#34383c", -.025, .006)
        for i in range(5):
            a, b = ay + (by - ay) * i / 5, ay + (by - ay) * (i + 1) / 5; x = ax + s * (half + .02); za, zb = f(a), f(b)
            g.quad([(x, a, za + .22), (x, b, zb + .22), (x, b, zb + 1.02), (x, a, za + 1.02)], "Glass", normal=(1, 0, 0)); k.box(x - .02, x + .02, min(a, b) - .015 + (.0), min(a, b) + .015, zb - .05, zb + 1.02, "Metal", "#8f9498", .004)
            P.slab(x - .04, x + .04, b, a, max(az, za - .3), zb + 1.0, "rail")
        k.tube([(ax + s * (half + .02), ay + .25, az + 1.0), (ax + s * (half + .02), ay, az + 1.04), (ax + s * (half + .02), by, bz + 1.04)], .024, "Wood", WALNUT, 12)
    for a, b in ((5.4, 4.8), (4.8, 4.1), (4.1, 3.3), (3.3, 2.5)):                                            # what is below the low part
        P.slab(ax - half, ax + half, b, a, z, f(a) - .25, "below stairs")
    k.box(ax - half + .1, ax + half - .1, 2.5, 4.9, z, z + .3, "Wood", WALNUT, .01); k.box(ax - half + .16, ax + half - .16, 2.56, 4.84, z + .28, z + .31, "Rock", "#6b5a48", .0)
    for i, (x, y, p, s) in enumerate(((4.4, 3.0, "calathea_orbifolia_01_a", 1.5), (5.2, 2.9, "fern_02_b", 1.2), (5.95, 3.1, "anthurium_botany_01_b", 1.2), (4.6, 3.9, "fern_02_d", 1.1), (5.6, 3.9, "calathea_orbifolia_01_b", 1.2))):
        put(k, p, x, y, z + .3, i * 1.3, s)
    G.lift(P, k, g, S.LIFT_B, Z1, Z2, PI * .75, PI / 2)
    # his aeroplane above the stairs
    put(k, "toy_Cessna172", -10.5, 2.6, 7.3, -.5, 2.4 / 8.31, pitch=.1, roll=-.16)
    for a, b in ((-.5, 0.), (.45, .5), (.45, -.5)):
        k.rod((-10.5 + a, 2.6 + b, 7.9), (-10.5 + a * .3, 2.6 + b * .3, C1), .003, "Plain", "#dfe3e6", 5)
    S.spots(k, P, [(x, -5.4) for x in (-11.6, -9.2, -6.8, -4.4, -2.)] + [(0., 3.), (0., 5.8), (2.4, 3.), (2.4, 5.8), (1., -5.4)], C1)
    P.lamp(1.2, -2.6, 8.7, 12., 150.)
    P.glide("lift", [(*S.LIFT_A, 0.), (*S.LIFT_A, Z1)], 2.5, True); P.glide("lift_dak", [(*S.LIFT_B, Z1), (*S.LIFT_B, Z2)], 2.5, True)
    c = P.part("LiftCar"); c.lathe([(0, .012), (.95, .012), (.96, .02), (.94, .05), (.0, .05)], "Chrome", "#cfd6da", 48); c.lathe([(.0, .052), (.86, .052), (.86, .05)][::-1], "Neon", "#1d6f9c", 48); c.lathe([(.96, .02), (.99, .03), (.96, .045)], "Neon", "#4fd8ff", 48)
    for at, h in ((S.LIFT_A, 0.), (S.LIFT_B, Z1)):
        P.pieces.append(("LiftCar", True, at[0], at[1], h, 0.))


def bookwall(k, w, cols, seed, secret=False):
    """Book case from wall to wall with a ladder rail, 2.9 m high, back at x 0."""
    h = 2.9; d = .36; W = "#7a5233"; cells = F.shelving(k, w, h - .12, d, cols, 6, "Wood", W, shade(W, .55), light=False, plinth=.1); k.box(0, d + .03, -w / 2, w / 2, h - .12, h, "Wood", W, .01, rnd=True); k.box(0, d + .012, -w / 2, w / 2, 0, .1, "Wood", shade(W, .8), .006)
    k.rod((d + .05, -w / 2, 2.32), (d + .05, w / 2, 2.32), .011, "Metal", BRASS, 10)
    g = np.random.default_rng(seed)
    for i, (a, b, z) in enumerate(cells):
        L = b - a; q = g.uniform(); hh = .28 if i // cols else .3
        if secret and i == 7:                                                     # one book sticks out a little and glows
            F.books(k, a, a + L * .42, z, hh, d * .74, d * .5, seed + i); k.cbox(d * .5 + .06, a + L * .5, z + .14, .25, .05, .27, "Satin", "#c8342b", .004); k.box(d * .5 + .186, d * .5 + .188, a + L * .5 - .016, a + L * .5 + .016, z + .1, z + .18, "Neon", (.3, .8, 1.), 0); F.books(k, a + L * .57, b, z, hh, d * .74, d * .5, seed + i + 50); continue
        if q < .62:
            F.books(k, a, b, z, hh, d * .78, d * .5, seed * 31 + i)
        elif q < .82:
            F.books(k, a, a + L * .6, z, hh, d * .78, d * .5, seed * 31 + i); m = a + L * .8
            [lambda: T.globe(k, d * .5, m, z, .085), lambda: F.vase(k, d * .5, m, z, .24, .07, (SEA, ORANGE, "#e9e2d6")[i % 3], kind=i), lambda: put(k, "carved_wooden_elephant", d * .5, m, z, .4, 1.5)][int(g.integers(3))]()
        elif q < .92:
            F.stack(k, d * .5, a + L * .3, z, 4, PI / 2, seed + i); F.books(k, a + L * .6, b, z, hh, d * .78, d * .5, seed * 31 + i)
        else:
            F.book(k, "book%d" % (i % 8), d * .55, (a + b) / 2, z, 0, min(.2, L * .5), flat=False); F.books(k, a, a + L * .28, z, hh, d * .78, d * .5, seed * 31 + i)


# ==================================================================== bathroom
def wc(k, seat="#fbfbf9", tile="#7fb0b6"):
    """Toilet against a low wall at x 0, front to +x."""
    k.box(0, .16, -.45, .45, 0, 1.12, "Tile", tile, .004); k.box(0, .18, -.47, .47, 1.12, 1.15, "Marble", "#f1ece2", .006); k.box(.16, .168, -.13, .13, .95, 1.07, "Satin", "#f7f7f5", .003)
    k.lathe([(.1, .1), (.13, .12), (.19, .3), (.2, .38), (.205, .4), (.17, .405), (.15, .34), (.08, .24), (0, .22)], "Gloss", "#fbfbf9", 32, 40, .44, 0, 0, sx=1.3); k.box(.16, .4, -.14, .14, .12, .4, "Gloss", "#fbfbf9", .04); k.tube([(.45 + .235 * math.cos(a), .185 * math.sin(a), .42) for a in np.linspace(0, math.tau, 33)[:-1]], .028, "Gloss", seat, 12, closed=True); k.cushion(.235, 0, .62, .04, .36, .42, "Gloss", seat, .018, .004, pitch=.1)


def towel(k, x, y, z, w, h, col):
    """Folded over a rail, front to +x."""
    k.cushion(x + .03, y, z - h / 2, .03, w, h, "Towel", col, .013, .003, n=3); k.box(x + .046, x + .049, y - w / 2 + .01, y + w / 2 - .01, z - h * .86, z - h * .78, "Towel", shade(col, .75), 0)


def bath(P):
    k = P.mesh("Bathroom", True); g = P.mesh("GlassIn", True); z = Z1; x0, x1, y0, y1 = -5.6, 1.4, 7.4, 14.4; TQ = "#4f9fae"
    S.tiles(k, x0, x1, y0, y1, z, .9, .9, "Marble", "#eae4d9", .004, .03, .03, b=.002, bed="#b5aea0"); k.box(1.4, 1.6, 9.5, 11.8, z - .03, z, "Marble", "#d9d2c4", .002)
    cx, cy = -3.35, 10.95
    for ax, n, a0, a1, sg, gap in (("x", y0, x0, x1, 1, (-1.3, 1.)), ("y", x0, y0, y1, 1, None), ("x", y1, x0, x1, -1, None), ("y", x1, y0, y1, -1, (9.5, 11.8))):
        for a, b in ([(a0, a1)] if not gap else [(a0, gap[0] - .1), (gap[1] + .1, a1)]):
            k.ax(ax, a, b, *sorted((n, n + sg * .015)), z, z + 1.35, "Tile", "#f2eee4", .001); k.ax(ax, a, b, *sorted((n, n + sg * .02)), z + 1.35, z + 1.6, "Mosaic", TQ, .001); k.ax(ax, a, b, *sorted((n, n + sg * .03)), z + 1.6, z + 1.63, "Satin", "#f4f1ea", .005)
    # the round tub on its step
    k.prism(circle(cx, cy, 1.95, 72), z, z + .16, "Marble", "#e2dacb", b=.015, bottom=False); k.tube([(cx + 1.955 * math.cos(a), cy + 1.955 * math.sin(a), z + .03) for a in np.linspace(0, math.tau, 73)[:-1]], .012, "Strip", (.55, .85, 1.), 6, closed=True)
    k.lathe([(1.36, .16), (1.4, .62)], "Mosaic", TQ, 64, x=cx, y=cy, z=z); k.lathe([(1.4, .6), (1.45, .61), (1.46, .64), (1.44, .68), (1.24, .68), (1.2, .66), (1.14, .3), (.9, .2), (0, .18)], "Gloss", "#fbfbf9", 72, 40, cx, cy, z); k.lathe([(1.185, .575), (0, .575)], "Satin", "#9fdbe6", 48, x=cx, y=cy, z=z)
    gg = np.random.default_rng(8); n = 0
    while n < 210:                                                                # foam: a wreath with a bite out of it, and a hill
        a, r = gg.uniform(0, math.tau), 1.13 * math.sqrt(gg.uniform(0, 1)); x, y = r * math.cos(a), r * math.sin(a)
        if math.hypot(x - .55, y + .25) < .42:
            continue
        hill = max(0., 1 - math.hypot(x + .45, y - .3) / .75); q = gg.uniform(.06, .15) * (1 + .4 * hill); q = min(q, 1.17 - r + .03)
        if q > .045:
            k.ball(cx + x, cy + y, z + .57 + hill * gg.uniform(0, .34), q, mat="Satin", col=shade("#fbfdff", gg.uniform(.93, 1.)), n=10, m=6); n += 1
    for x, y, s, a in ((.45, -.15, .8, .6), (.72, -.4, .55, 2.2), (-.35, .5, .6, -1.)):
        put(k, "rubber_duck_toy", cx + x, cy + y, z + (.57 if s != .6 else .92), a, s)
    T.toy(k, "Tecnomar", cx + .25, cy - .62, z + .56, .6, .4)
    k.tube([(cx - 1.5, cy + .9, z + .16), (cx - 1.5, cy + .9, z + 1.15), (cx - 1.38, cy + .83, z + 1.3), (cx - 1.1, cy + .67, z + 1.28), (cx - 1.05, cy + .64, z + 1.2)], .025, "Chrome", STEEL, 14, smooth=5); k.lathe([(0, 0), (.06, 0), (.06, .02), (0, .02)], "Chrome", STEEL, 20, x=cx - 1.5, y=cy + .9, z=z + .16)
    with k.at(cx + 1.62, cy - .75, z + .16, .4):
        F.stool(k, .34, "#f4efe2") if 0 else None
    P.slab(cx - 1.4, cx + 1.4, cy - .8, cy + .8, z, z + .68); P.slab(cx - .8, cx + .8, cy - 1.4, cy + 1.4, z, z + .68); P.nook("bad", -1.35, 10.95, z, 180, 1.6)
    for x, y, c in ((-1.15, 12.75, SEA), (-4.9, 9.25, ORANGE)):
        pass
    # shower in the corner
    sx, sy = -3.95, 9.0
    k.box(x0, x0 + .034, y0, sy, z, z + 2.9, "Mosaic", TQ, .001); k.box(x0, sx, y0, y0 + .034, z, z + 2.9, "Mosaic", TQ, .001); k.box(x0 + .02, sx, y0 + .02, sy, z, z + .012, "Mosaic", shade(TQ, .8), .003)
    g.quad([(sx, y0, z), (sx, y0 + .85, z), (sx, y0 + .85, z + 2.2), (sx, y0, z + 2.2)], "Clear", normal=(1, 0, 0)); k.box(sx - .015, sx + .015, y0 + .83, y0 + .86, z, z + 2.2, "Chrome", STEEL, .004); g.quad([(x0, sy, z), (sx, sy, z), (sx, sy, z + 2.2), (x0, sy, z + 2.2)], "Clear", normal=(0, 1, 0)); k.box(x0, sx, sy - .015, sy + .015, z + 2.17, z + 2.2, "Chrome", STEEL, .004)
    k.tube([(x0 + .02, 8.2, z + 2.35), (x0 + .55, 8.2, z + 2.35)], .014, "Chrome", STEEL, 10); k.lathe([(0, 0), (.17, 0), (.17, .012), (.02, .03), (0, .03)], "Chrome", STEEL, 36, x=x0 + .55, y=8.2, z=z + 2.32); k.tube([(x0 + .05, 8.2, z + 1.0), (x0 + .05, 8.2, z + 2.2)], .012, "Chrome", STEEL, 10); k.cbox(x0 + .05, 8.2, z + 1.05, .07, .26, .05, "Chrome", STEEL, .02)
    for i, c in enumerate((ORANGE, SEA, GREEN)):
        k.cyl(x0 + .1, 8.6 + i * .09, z + 1.1, z + 1.28, .03, "Satin", c, 16)
    k.box(x0 + .02, x0 + .16, 8.5, 8.9, z + 1.08, z + 1.1, "Chrome", STEEL, .003); P.slab(sx - .05, sx + .05, y0, y0 + .86, z, z + 2.2); P.slab(x0, sx, sy - .05, sy + .05, z, z + 2.2)
    # two basins, one of them lower
    with k.at(-2.2, y1, z, N_):
        for q, h in ((-.82, .78), (.82, .62)):
            with k.at(0, q, 0):
                F.cabinet(k, 1.6, h, .54, 2, OAK, "Wood", z=.0, plinth=.0 + .12, hc=BRASS, drawers=2); k.box(0, .57, -.82, .82, h, h + .045, "Marble", "#f1ece2", .006); k.lathe([(.06, 0), (.2, .02), (.23, .12), (.22, .125), (.18, .04), (0, .02)], "Gloss", "#fbfbf9", 40, 40, .3, 0, h + .045); k.tube([(.06, 0, h + .04), (.06, 0, h + .33), (.1, 0, h + .38), (.21, 0, h + .36)], .013, "Metal", BRASS, 12, smooth=4)
                with k.at(.032, 0, h + .88):
                    F.mirror(k, 1, 1, 0, .035, BRASS, r=.5)
                k.tube([(.02, .56 * math.cos(a), h + .88 + .56 * math.sin(a)) for a in np.linspace(0, math.tau, 41)[:-1]], .01, "Lamp", (1., .88, .68), 8, closed=True)
                k.cyl(.2, -.55, h + .045, h + .15, .035, "Satin", (SEA, ORANGE)[q > 0], 20)
                for j, c in enumerate((RED, SUN)):
                    k.rod((.2, -.55 + j * .012, h + .07), (.19 + j * .03, -.57 + j * .05, h + .24), .005, "Satin", c, 6)
        put(k, "rubber_duck_toy", .3, 1.4, .665, .4, .5); k.cushion(.3, -1.35, .9, .3, .26, .16, "Towel", "#f4efe2", .05, .01, n=3)
    P.slab(-3.9, -.5, y1 - .58, y1, z, z + .85)
    with k.at(x1, 13.15, z, W_):
        wc(k, SUN, TQ); k.rod((.2, -.62, .62), (.2, -.62, .72), .05, "Plain", "#fbfaf6", 18); k.rod((.0, -.62, .67), (.22, -.62, .67), .01, "Chrome", STEEL, 8)
    P.slab(x1 - .75, x1, 12.65, 13.65, z, z + 1.1); P.nook("wc", x1 - 1.35, 13.15, z, 0, 1.15)
    # towel ladder, linen shelf, plants, mat
    with k.at(x1, 8.45, z, W_):
        for q in (-.35, .35):
            k.rod((.06, q, .5), (.06, q, 1.9), .014, "Chrome", STEEL, 10)
        for i in range(9):
            k.rod((.06, -.35, .6 + i * .15), (.06, .35, .6 + i * .15), .009, "Chrome", STEEL, 8)
        towel(k, .07, 0, 1.82, .56, .55, RED); towel(k, .07, -.02, 1.22, .5, .45, "#f4efe2")
    with k.at(-2.75, y0, z, S_):
        c = F.shelving(k, 1.5, 1.9, .36, 2, 4, "Wood", OAK, "#e9e2d6", light=True)
        for i, (a, b, h) in enumerate(c):
            m = (a + b) / 2
            if i in (2, 5):
                F.plant(k, "fern_02_d", .19, m, h, .09, .14, .5, "#f4efe2") if i == 2 else F.vase(k, .19, m, h, .24, .08, SEA, kind=1)
            else:
                for q in range(3 if i % 2 else 4):
                    k.cushion(.18, m, h + .045 + q * .085, .28, .46, .085, "Towel", ("#f4efe2", SEA, SUN, "#f4efe2", ORANGE)[(i + q) % 5], .035, .004, n=1)
    P.slab(-3.5, -2., y0, y0 + .38, z, z + 1.95); F.plant(k, "pachira_aquatica_01_c", .85, 14.0 - .1, z, .2, .42, .95, "#f4efe2"); P.slab(.6, 1.1, 13.7, 14.2, z, z + 1.2) if 0 else None
    F.carpet(k, -1.75, -.85, 10.2, 11.7, z, "#f4efe2", SEA, "Towel", .12, .07); F.framed(k, "draw4", -4.9, y1, z + 2.3, N_, .7, col="#f4f1ea"); F.framed(k, "art3", .35, y1, z + 2.3, N_, .6, col=OAK)
    for x in (-4.6, -2.1):
        F.pendant(k, x, 10.95, z + 2.75, C1, .17, "#f4efe2", "globe", (1., .86, .64))
    F.trim(k, x0, x1, y0, y1, z, C1, {"N": None, "S": None, "W": None, "E": None}); S.spots(k, P, [(x, y) for x in (-4.6, -2.2, .2) for y in (8.6, 13.2)], C1, [(-2.2, 11.)], 110., 9.)


# ==================================================================== dressing room
def garment(k, y, z, kind, col, d=.3, c2=None):
    """Clothes on a hanger; the rail runs along y, the garment's side is seen."""
    c2 = c2 or shade(col, .7); k.tube([(d, y, z), (d, y, z - .04)], .004, "Chrome", STEEL, 5); k.tube([(d - .17, y, z - .12), (d, y, z - .04), (d + .17, y, z - .12)], .006, "Wood", OAK, 5)
    f = {"shirt": (.17, .6, .22, .36), "stripe": (.17, .6, .22, .36), "coat": (.2, .92, .25, .58), "trousers": (.11, .8, 0., 0.)}[kind]; w, L, sw, sl = f; th = .085 if kind == "coat" else .045
    if sw:
        p = [(d - .05, z - .05), (d - w, z - .12), (d - sw, z - sl), (d - sw + .07, z - sl - .02), (d - w + .02, z - .28), (d - w + .01, z - L), (d + w - .01, z - L), (d + w - .02, z - .28), (d + sw - .07, z - sl - .02), (d + sw, z - sl), (d + w, z - .12), (d + .05, z - .05)]
    else:
        p = [(d - w, z - .11), (d - w + .01, z - L), (d - .012, z - L), (d, z - .34), (d + .012, z - L), (d + w - .01, z - L), (d + w, z - .11)]
    F.upright(k, y - th / 2, p, th, "Fabric", col, .016)
    if kind == "stripe":
        for i in range(3):
            q = d - .1 + i * .1; F.upright(k, y - th / 2 - .002, [(q - .022, z - .12), (q - .022, z - L + .01), (q + .022, z - L + .01), (q + .022, z - .12)], th + .004, "Fabric", c2, .001)
    elif kind == "coat":
        k.box(d + w - .012, d + w - .002, y - .006, y + .006, z - L + .03, z - .16, "Metal", "#d8d8d8", .001)


def wardrobe(k, w, n, seed, special=()):
    """Open wardrobe with light: hanging at his height, drawers below, boxes on top. Back at x 0."""
    h, d = 2.95, .62; c = "#efe9dd"; g = np.random.default_rng(seed); k.box(0, .015, -w / 2, w / 2, 0, h, "Wood", "#b7966c", 0); k.box(0, d, -w / 2, w / 2, 0, .08, "Satin", shade(c, .6), .004); k.box(0, d + .02, -w / 2 - .01, w / 2 + .01, h - .06, h, "Satin", c, .006); f = (w - .03) / n
    cols = ("#c8342b", "#2f5fa8", "#f2b933", "#f4efe2", "#4f8a4b", "#22385c", "#e8822e", "#8fb8c9", "#7b5aa8", "#5a5f66")
    for i in range(n + 1):
        y = -w / 2 + i * f; k.box(0, d, y, y + .03, .08, h - .06, "Satin", c, .004)
    for i in range(n):
        a, b = -w / 2 + i * f + .03, -w / 2 + (i + 1) * f; m = (a + b) / 2; k.box(.0, d - .02, a, b, 2.02, 2.05, "Satin", c, .003); k.box(d - .06, d - .04, a + .02, b - .02, 2.005, 2.02, "Strip", WARMLAMP, .001); k.box(d - .06, d - .04, a + .02, b - .02, h - .075, h - .06, "Strip", WARMLAMP, .001)
        sort = special[i] if i < len(special) else "mix"
        if sort == "shelves":
            for j in range(4):
                z = .08 + .48 * j; k.box(0, d - .02, a, b, z, z + .025, "Satin", c, .003)
                for q in range(2 if j else 3):
                    if j == 0:
                        for s in (-1, 1):
                            G.shoe(k, .34, a + (b - a) * (q + .5) / 3 + s * .06, z + .025, 1.0, cols[(i * 3 + q) % 10])
                    else:
                        for u in range(int(g.integers(2, 5))):
                            k.cushion(.3, a + (b - a) * (q + .5) / 2, z + .06 + u * .07, .36, (b - a) * .4, .07, "Fabric", cols[int(g.integers(10))], .03, .003, n=1)
        else:
            k.rod((.3, a, 1.88), (.3, b, 1.88), .013, "Chrome", STEEL, 10); m_ = 9 if sort != "costume" else 4
            if sort == "costume":
                for q, (kd, cc, c2) in enumerate((("coat", "#c8342b", None), ("coat", "#f4f4f2", None), ("coat", "#1c2230", "#f2b933"), ("stripe", "#15171a", "#f4f4f2"))):
                    garment(k, a + (b - a) * (q + .5) / 4, 1.88, kd, cc, .3, c2)
            else:
                for q in range(m_):
                    garment(k, a + .05 + (b - a - .1) * (q + .5) / m_, 1.88, ("shirt", "shirt", "coat", "trousers", "shirt")[int(g.integers(5))], cols[int(g.integers(10))])
            with k.at(0, m, 0):                                                    # two drawers below
                for j in range(2):
                    z = .09 + j * .3; k.box(.02, d - .03, -(b - a) / 2 + .004, (b - a) / 2 - .004, z, z + .292, "Satin", c, .006); k.box(d - .03, d - .015, -.12, .12, z + .2, z + .215, "Metal", BRASS, .003)
        for q in range(2):                                                         # top shelf
            y = a + (b - a) * (q + .5) / 2
            if (i + q) % 3 == 0:
                k.ball(.32, y, 2.05, .15, .13, .13, "Fabric", cols[(i + q * 4) % 10], 20, 8, z0=0.); k.cbox(.46, y, 2.06, .14, .18, .015, "Fabric", cols[(i + q * 4) % 10], .006)
            else:
                k.box(.1, .5, y - .19, y + .19, 2.05, 2.05 + .24 + .08 * ((i + q) % 2), "Satin", ("#d9c6a5", SEA, "#f4efe2", ORANGE)[(i * 2 + q) % 4], .012)


def dressing(P):
    k = P.mesh("Dressing", True); z = Z1; x0, x1, y0, y1 = -5.6, 1.4, 14.6, 22.7
    S.boards(k, x0, x1, y0, y1, z - .02, "x", .2, 2.6, "#cfae84", var=.1); k.box(1.4, 1.6, 17.45, 19.75, z - .03, z, "Wood", "#c9a77c", .002)
    F.carpet(k, -4.6, .7, 17.0, 20.2, z, "#e9dfcb", "#c9a36a", r=.15, b=.12)
    for y, yaw, s, sp in ((y0, S_, 3, ("mix", "shelves", "mix", "costume", "shelves", "mix")), (y1, N_, 6, ("mix", "mix", "shelves", "mix", "mix", "shelves"))):
        with k.at(-2.1, y, z, yaw):
            wardrobe(k, 6.9, 6, s, sp)
        P.slab(x0, x1, *sorted((y, y + (.64 if yaw > 0 else -.64))), z, z + 2.95)
    with k.at(x0, 18.65, z, 0):                                                    # the mirror, with lamps all around
        k.box(0, .05, -1.35, 1.35, .05, 2.02, "Satin", "#f4f1ea", .015); F.mirror(k, 2.2, 1.66, .2, .03, BRASS) if 0 else k.box(.05, .058, -1.12, 1.12, .16, 1.9, "Chrome", "#e9eef0", .002)
        for q in np.linspace(.16, 1.9, 8):
            for s in (-1, 1):
                k.ball(.07, s * 1.235, q, .042, mat="Lamp", col=(1., .86, .62), n=14, m=8); k.lathe([(.03, 0), (.03, .012)], "Metal", BRASS, 14, x=0, y=0, z=0) if 0 else None
    P.nook("kleedkast", -3.7, 18.65, z, 180, 1.7)
    put(k, "Ottoman_01", -1.1, 17.2, z, .4, .9) if 0 else None
    k.lathe([(0, 0), (.5, 0), (.55, .06), (.56, .3), (.5, .42), (.3, .45), (0, .44)], "Plush", RED, 48, 40, -.3, 20.75, z) ; P.slab(-.75, .15, 20.3, 21.2, z, z + .45); P.soft(-.75, .15, 20.3, 21.2, z + .45, "pouf")
    # dress-up chest with a pirate hat, cape on a stand
    with k.at(-4.9, 16.2, z, .5):
        put(k, "treasure_chest", 0, 0, 0, 0, .95)
    P.slab(-5.3, -4.5, 15.7, 16.7, z, z + .7); hero(k, -4.85, 21.2, z, -.5, "#2f5fa8", "#c8342b", stand=True); P.slab(-5.1, -4.5, 20.95, 21.5, z, z + 1.3)
    for s in (-1, 1):
        F.framed(k, ("poster6", "poster2")[s > 0], x1, 18.6 + s * 2.3, z + 1.8, W_, .72, None, fw=.03, mount=0, col="#f4f1ea") if s < 0 else None
    F.trim(k, x0, x1, y0, y1, z, C1, {"N": None, "S": None, "E": [(17.45, 19.75)]}); S.spots(k, P, [(x, y) for x in (-4., -1.9, .2) for y in (16.4, 18.65, 20.9)], C1, [(-2., 18.65)], 110., 9.)


def hero(k, x, y, z, yaw, col, cape, mask=None, stand=False, s=1.2):
    """A suit on a figure without a face: s metres high."""
    mask = mask or shade(col, .7)
    with k.at(x, y, z, yaw, scale=s):
        k.cyl(0, 0, 0, .03, .22, "Metal", "#3a4046", 36, b=.006)
        for q in (-1, 1):
            k.tube([(0, q * .07, .04), (.005, q * .07, .28), (0, q * .065, .5)], [.04, .05, .062], "Satin", col, 14, smooth=3); k.ball(.03, q * .07, .055, .085, .042, .035, "Satin", cape, 16, 8); k.tube([(0, q * .07, .06), (.004, q * .07, .2)], [.05, .054], "Satin", cape, 14)
            k.tube([(0, q * .15, .79), (.02, q * .205, .64), (.06, q * .2, .5)], [.045, .038, .032], "Satin", col, 12, smooth=4); k.tube([(.025, q * .204, .6), (.06, q * .2, .5)], [.044, .04], "Satin", cape, 12); k.ball(.068, q * .2, .47, .035, mat="Satin", col=cape, n=12, m=8)
        k.ball(0, 0, .67, .085, .14, .2, "Satin", col, 24, 14, e=.75); k.ball(0, 0, .5, .08, .105, .07, "Satin", mask, 20, 10); k.lathe([(.088, .0), (.094, .012), (.088, .03)], "Satin", SUN, 30, x=0, y=0, z=.53, sy=1.25)
        k.ball(0, 0, .935, .082, .076, .1, "Satin", col, 22, 14); k.cbox(.055, 0, .95, .06, .14, .036, "Satin", mask, .015); [k.ball(.085, q * .033, .95, .008, .018, .012, "Neon", "#dff6ff", 10, 6) for q in (-1, 1)]
        with k.at(.087, 0, .72):
            k.plate(circle(0, 0, .055, 28), .006, "Satin", SUN, .0, .001); k.plate([(a * .8, b * .8) for a, b in ((-.012, .05), (.028, .05), (.008, .012), (.03, .012), (-.02, -.05), (-.004, -.006), (-.028, -.006))], .004, "Satin", cape, .007, 0)
        a = np.linspace(-1, 1, 19); zz = np.linspace(.8, .12, 7); P_ = np.array([[(-.075 - .12 * t - .018 * math.cos(q * 11) * (.3 + t), q * (.15 + .12 * t), h) for q in a] for t, h in zip(np.linspace(0, 1, 7), zz)])
        for sg in (1, -1):
            N = np.cross(np.gradient(P_, axis=1), np.gradient(P_, axis=0)); N /= np.linalg.norm(N, axis=-1)[..., None]; N *= np.sign(-N[..., :1]) * sg; k.grid(P_ + N * .003, N, P_[..., 1:], "Fabric", cape)


# ==================================================================== guests
def guest(P):
    import film                                                                # it was the guest room; now it is his cinema
    film.build(P)


# ==================================================================== trophies
def cup(k, x, y, z, h, col=SUN, kind=0, yaw=0.):
    """A cup for the cabinets."""
    col = {"gold": "#e0b04a", "silver": "#cfd4d8", "bronze": "#b87945"}.get(col, col)
    with k.at(x, y, z, yaw, scale=h):
        k.cyl(0, 0, 0, .14, .2, "Gloss", "#1a1c20", 24, b=.015); k.box(.196, .203, -.09, .09, .04, .1, "Metal", col, .002)
        if kind == 0:
            k.lathe([(0, .14), (.13, .14), (.12, .17), (.04, .22), (.035, .34), (.07, .38), (.2, .55), (.25, .78), (.26, 1.), (.24, 1.), (.22, .78), (.1, .5), (0, .48)], "Metal", col, 28, 40)
            for s in (-1, 1):
                k.tube([(0, s * .25, .93), (0, s * .38, .9), (0, s * .4, .76), (0, s * .3, .62), (0, s * .2, .58)], .018, "Metal", col, 8, smooth=3)
        elif kind == 1:
            k.lathe([(0, .14), (.1, .14), (.035, .22), (.03, .5), (0, .5)], "Metal", col, 20, 40); F.upright(k, 0, G.starpts(.27, z=.74), .07, "Metal", col, .012)
        else:
            k.lathe([(0, .14), (.12, .14), (.05, .24), (.04, .46), (.1, .52), (0, .54)], "Metal", col, 20, 40); k.ball(0, 0, .76, .24, mat="Metal", col=col, n=24, m=14)


def trophy(P):
    k = P.mesh("Trophies", True); g = P.mesh("GlassIn", True); z = Z1; x0, x1, y0, y1 = -5.4, 2.4, -20.9, -7.7
    S.boards(k, x0, x1, y0, y1, z - .02, "y", .16, 2.2, "#8a5f3e", var=.14); F.trim(k, x0, x1, y0, y1, z, C1, {"S": [(-4.6, -2.3)]}, col="#c9a35a")
    for ax, n, a0, a1, sg, gap in (("y", x0, y0, y1, 1, ()), ("y", x1, y0, y1, -1, ()), ("x", y0, x0, x1, 1, ((-4.6, .1, z + .9, z + 3.3),)), ("x", y1, x0, x1, -1, ((-4.7, -2.2, z, z + 3.),))):
        for r in minus((a0, a1, z + .12, C1 - .08), gap):
            k.ax(ax, r[0], r[1], *sorted((n, n + sg * .012)), r[2], r[3], "Plaster", DARKW, 0)
    k.box(-4.7, .2, y0 - .2, y0 + .06, z + .84, z + .9, "Wood", WALNUT, .008)
    k.prism(rounded(-3.95, -2.95, -18.6, -7.9, .05), z, z + .014, "Plush", "#c9a35a", b=.005, bottom=False); k.prism(rounded(-3.88, -3.02, -18.53, -7.97, .03), z + .01, z + .0165, "Plush", "#a3261f", b=.002, bottom=False)
    # places for the stars he finds
    def stand(x, y, i):
        R = .24; hx = lambda r, a0=0.: [(x + r * math.cos(a0 + math.tau * q / 6), y + r * math.sin(a0 + math.tau * q / 6)) for q in range(6)]
        k.prism(hx(R + .05), z, z + .06, "Gloss", "#15171b", b=.008, bottom=False); k.prism(hx(R), z + .06, z + .82, "Satin", "#f1ece1", b=.01, bottom=False); k.prism(hx(R + .03), z + .82, z + .9, "Wood", WALNUT, b=.008)
        k.lathe([(.0, .0), (.13, .0), (.135, -.004)], "Neon", (1., .72, .2), 28, x=x, y=y, z=z + .903); k.lathe([(.17, -.002), (.17, .008), (.15, .012), (.135, .004)], "Metal", BRASS, 32, x=x, y=y, z=z + .902); k.lathe([(R + .06, z + .004), (R + .13, z + .004)][::-1], "Neon", (1., .62, .2), 6, x=x, y=y) if 0 else None
        F.downlight(k, x, y, C1); P.slab(x - .24, x + .24, y - .24, y + .24, z, z + .92); P.nook("ster_%d" % i, x, y, z + .9, 0, 1.6)
        with k.at(x + (R * .866), y, z + .5, 0):
            F.upright(k, 0, [(a, b) for a, b in G.starpts(.075)], .0, "Metal", BRASS) if 0 else k.plate([(a, b) for a, b in G.starpts(.085)], .006, "Metal", BRASS, 0, .001) if 0 else None
    for i in range(6):
        stand(-4.85, -11. - i * 1.6, i + 1)
    for i in range(7):
        stand(-1.4, -9.6 - i * 1.5, i + 7)
    # winners' stage for the cups
    for i, (x, h, c) in enumerate(((-4.0, .42, "#b87945"), (-2.9, .62, "#cfd4d8"), (-1.8, .84, "#e0b04a"), (-.7, .62, "#cfd4d8"), (.4, .42, "#b87945"))):
        k.box(x - .5, x + .5, -20.7, -19.75, z, z + h, "Satin", "#f1ece1", .012); k.box(x - .5, x + .5, -19.752, -19.742, z + h - .07, z + h - .02, "Metal", c, .003); k.box(x - .505, x + .505, -20.705, -19.745, z, z + .05, "Gloss", "#15171b", .006); k.box(x - .5, x + .5, -19.76, -19.735, z + .05, z + .062, "Strip", WARMLAMP, .002)
        k.lathe([(0, 0), (.3, 0), (.3, -.003)], "Metal", c, 40, x=x, y=-20.22, z=z + h + .004); P.slab(x - .5, x + .5, -20.8, -19.75, z, z + h); P.nook("beker_%d" % (3, 2, 1, 4, 5)[i] if 0 else "beker_%d" % (i + 1), x, -20.22, z + h, 90, 1.9); F.downlight(k, x, -20.1, C1)
        with k.at(x, -19.74, z + h * .5 + .02, S_):
            k.plate([(a, b) for a, b in G.starpts(.12 if h > .5 else .09)], .008, "Metal", c, 0, .002)
    # lit cabinets
    gg = np.random.default_rng(6); kinds = ("gold", "silver", "bronze", "gold")
    P.slab(x1 - .5, x1, -19.95, -8.65, z, z + 2.95)
    for j, yc in enumerate((-18.15, -14.3, -10.45)):
        with k.at(x1, yc, z, W_), g.at(x1, yc, z, W_):
            w = 3.5; c = F.shelving(k, w, 2.9, .46, 4, 5, "Wood", WALNUT, "#12304f", light=True, plinth=.12); k.box(0, .5, -w / 2 - .02, w / 2 + .02, 2.9, 2.96, "Wood", WALNUT, .01)
            for i in range(4):
                a, b = -w / 2 + i * w / 4, -w / 2 + (i + 1) * w / 4; g.quad([(.475, a + .01, .13), (.475, b - .01, .13), (.475, b - .01, 2.88), (.475, a + .01, 2.88)], "Clear", normal=(1, 0, 0)); k.box(.465, .485, a - .012, a + .012, .12, 2.9, "Metal", BRASS, .003); k.ball(.49, b - .07 if i % 2 == 0 else a + .07, 1.3, .012, mat="Metal", col=BRASS, n=10, m=6)
            k.box(.465, .485, w / 2 - .012, w / 2 + .012, .12, 2.9, "Metal", BRASS, .003)
            for i, (a, b, h) in enumerate(c):
                q = gg.uniform(); L = b - a; m = (a + b) / 2
                if q < .62:
                    for u in range(2):
                        cup(k, .23, a + L * (u + .5) / 2, h, gg.uniform(.26, .4), kinds[int(gg.integers(4))], int(gg.integers(3)))
                elif q < .78:
                    T.toy(k, ("RedBullF1", "LaFerrari", "Chiron", "SeaRay", "Cessna172", "Rally")[i % 6], .23, m, h, .46, PI / 2 + .25)
                elif q < .9:                                                        # medals on a stand
                    k.box(.1, .13, m - .25, m + .25, h, h + .36, "Plush", "#22385c", .006)
                    for u in range(3):
                        yy = m - .16 + u * .16; k.box(.131, .134, yy - .018, yy + .018, h + .16, h + .34, "Fabric", (RED, SUN, SEA)[u], 0)
                        with k.at(.135, yy, h + .13):
                            k.plate(circle(0, 0, .045, 24), .008, "Metal", ("#e0b04a", "#cfd4d8", "#b87945")[u], .002, .002)
                else:
                    F.framed(k, "draw%d" % (i % 8), .1, m, h + .2, 0, .38, fw=.018, d=.02, mount=.015, col=BRASS, mat="Metal")
    P.nook("prijzenkast", .7, -14.3, z, 0, 1.6)
    F.framed(k, "poster7", x0, -9.2, z + 1.9, 0, .9, None, mount=.04, col=BRASS, mat="Metal"); F.framed(k, "trip23", .95, y1, z + 1.9, N_, 1.3, mount=.06, col=BRASS, mat="Metal")
    import samen; samen.prize_wall(k, x0 + .012, [-11. - i * 1.6 for i in range(6)], z + 1.72)
    with k.at(x0 + .02, -15., z + 3.1):                                               # a big golden star with rays of light
        k.plate(G.starpts(.62), .05, "Metal", "#e0b04a", .03, .012); k.tube([(.03, .78 * math.cos(a), .78 * math.sin(a)) for a in np.linspace(0, math.tau, 49)[:-1]], .014, "Lamp", (1., .78, .4), 8, closed=True)
        for s in (-1, 1):
            for i in range(3):
                k.plate([(s * (1.1 + i * .62) + a * .5, b * .5) for a, b in G.starpts(.4 - i * .08)], .03, "Metal", ("#e0b04a", "#cfd4d8", "#b87945")[i], .01, .006)
    P.lamp(-1.6, -14., 8.6, 12., 190.); S.spots(k, P, [(.9, y) for y in (-18.2, -14.3, -10.4)], C1)


# ==================================================================== deck and balcony
def upper(P):
    k = P.mesh("Upper"); z = Z1
    S.boards(k, 6.62, 13.4, -7.35, 7.08, z - .03, "y", .145, 2.6, "#b08a5c", th=.03, var=.14); S.boards(k, 15.02, 18.4, 7.45, 22.65, z - .03, "y", .145, 2.6, "#b08a5c", th=.03, var=.14)
    with k.at(12.4, 2.0, z, PI):                                                    # lounge, looking at the water over the rail
        pass
    so = "#d8d0c0"
    with k.at(8.1, 3.6, z, 0):
        F.sofa_unit(k, 2.4, .95, so, split=3); [F.arm(k, s * 1.3, .95, so) for s in (-1, 1)]; [F.pillow(k, -.15, q, .68, .42, c, a, 1.2) for q, c, a in ((-.8, SEA, .3), (.8, ORANGE, -.3))]
    P.couch(7.6, 8.6, 2.1, 5.1, z, "w")
    with k.at(10.4, 5.9, z, N_):
        F.sofa_unit(k, 2.2, .95, so, split=3); [F.arm(k, s * 1.2, .95, so) for s in (-1, 1)]; F.pillow(k, -.15, .7, .68, .42, SUN, .3, 1.2)
    P.couch(9., 11.8, 5.4, 6.4, z, "s")
    with k.at(10.2, 3.6, z):
        F.table(k, 1.3, .8, .36, "Wood", TEAK)
    put(k, "wooden_bowl_02", 10.2, 3.6, z + .36, 0, 2.4); put(k, "food_apple_01_01", 10.2, 3.6, z + .4, 0, 1.); P.slab(9.55, 10.85, 3.2, 4., z, z + .4)
    for x, y, p, s in ((12.8, 6.4, "pachira_aquatica_01_d", 1.1), (7.2, -2.6, "pachira_aquatica_01_a", 1.4), (12.75, -6.6, "pachira_aquatica_01_d", 1.0), (12.8, .2, "pachira_aquatica_01_c", 1.2)):
        k.box(x - .34, x + .34, y - .34, y + .34, z, z + .6, "Plaster", "#e2dccf", .02); k.box(x - .3, x + .3, y - .3, y + .3, z + .55, z + .605, "Rock", "#4a3a2c", 0); put(k, p, x, y, z + .58, x, s); P.slab(x - .34, x + .34, y - .34, y + .34, z, z + 1.6)
    for y in (-5.6, -3.4):                                                          # two loungers with a view of the bay
        with k.at(11.0, y, z, 0):
            k.box(-1., .95, -.36, .36, .2, .27, "Wood", TEAK, .01); [k.cbox(a, b, .1, .05, .05, .2, "Wood", TEAK, .006) for a in (-.85, .8) for b in (-.3, .3)]; k.cushion(.3, 0, .32, 1.3, .68, .1, "Fabric", "#f4efe2", .04, .008); k.cushion(-.68, 0, .5, .78, .68, .1, "Fabric", "#f4efe2", .04, .008, pitch=.6); k.cushion(-.83, 0, .68, .2, .42, .09, "Fabric", SEA, .04, .01, pitch=.6)
        P.slab(10., 12., y - .38, y + .38, z, z + .5)
    # balcony
    for x, y, p, s in ((17.95, 8.1, "pachira_aquatica_01_d", 1.), (17.95, 22.1, "pachira_aquatica_01_c", 1.2)):
        k.cyl(x, y, z, z + .5, .27, "Plaster", "#e2dccf", 36, b=.02); k.cyl(x, y, z + .46, z + .505, .24, "Rock", "#4a3a2c", 24); put(k, p, x, y, z + .48, y, s); P.slab(x - .27, x + .27, y - .27, y + .27, z, z + 1.5)
    put(k, "outdoor_table_chair_set_01_table", 16.9, 12.0, z, .2); put(k, "outdoor_table_chair_set_01_01", 16.9, 11.1, z, S_ + .2); put(k, "outdoor_table_chair_set_01_02", 16.9, 12.9, z, N_ + .1); P.slab(16.5, 17.3, 10.7, 13.3, z, z + .8)


def build(P):
    landing(P); bath(P); dressing(P); guest(P); trophy(P); upper(P)
