"""Ground floor: hall, living room, kitchen, game room, garage, toilet. Local frame of the house."""
import math
import numpy as np
from kit import minus, lin, mix, shade, put, circle, rounded, spline
from plan import *
import shell as S
import furniture as F
import samen
import bakken

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.          # yaw of something that looks north, south, west, east


def build(P):
    hall(P); strip(P); living(P); kitchen(P); game(P); garage(P)


def skirt_opens(*o):
    return list(o)


# ==================================================================== hall
def hall(P):
    k = P.mesh("Hall", True); g = P.mesh("GlassIn", True)
    x0, x1, y0, y1 = -12.94, -1.2, -7.4, 7.1
    cx, cy = -7.4, 0.
    star = lambda x, y: math.hypot(x - cx, y - cy) > 2.3
    S.tiles(k, x0, x1, y0, y1, 0., 1.2, 1.2, "Marble", "#ebe5da", .003, .03, .03, b=.002, bed="#b5aea0")
    # compass star in the floor
    for r, h, c, m in ((2.2, .003, "#2c3f5e", "Marble"), (2.08, .004, "#efe9de", "Marble"), (1.42, .005, "#2c3f5e", "Marble"), (1.36, .006, "#efe9de", "Marble")):
        k.prism(circle(cx, cy, r, 72), -.001, h, m, c, bottom=False)
    for i in range(8):
        a = math.tau * i / 8; big = i % 2 == 0; R, q = (1.98, .36) if big else (1.3, .34); tip = (cx + R * math.cos(a), cy + R * math.sin(a))
        for s, c in ((1, "#b98a3e" if big else "#2c3f5e"), (-1, "#dcb463" if big else "#4d6c94")):
            b = a + s * PI / 8; k.prism([(cx, cy), tip, (cx + q * math.cos(b), cy + q * math.sin(b))], .0, .008 + .0006 * big, "Marble", c, bottom=False)
    F.trim(k, -12.7, -1.2, -7.4, 7.1, 0, 0, {"N": [(-10.6, -8.2), (-8.2, -3.4)], "W": None, "S": [(-11., -1.2)], "E": [(-3., 2.2)]}, cove=False)
    S.lining(P.mesh("Trim", True), "y", -1.2, -1., -3., 2.2, 0, 3.5, "#e4ddd0", .12)
    # ------------------------------------------------ the stairs
    ax, ay, az, bx, by, bz, half = S.STAIR1; P.stair(*S.STAIR1); n = 30; rise, run = (bz - az) / n, (bx - ax) / n; Y0, Y1 = ay - half, 7.1
    for i in range(n):
        x, z = ax + i * run, (i + 1) * rise
        k.box(x - .03, x + run + .004, Y0 - .03, Y1, z - .045, z, "Wood", shade(OAK, k.rng.uniform(.94, 1.07)), .008, rnd=True); k.box(x, x + .02, Y0, Y1, z - rise, z - .045, "Satin", "#f4f1ea", .001); k.box(x + .002, x + .008, Y0 + .1, Y1 - .05, z - .062, z - .047, "Strip", WARMLAMP, .001)
    line = lambda x: max(0., (x - ax) / run * rise)
    nx0, nx1, nz = -5.95, -2.75, 2.35                                              # the reading den under the stairs
    poly = [(ax, 0), (nx0, 0), (nx0, nz), (nx1, nz), (nx1, 0), (bx, 0), (bx, bz - .05)] + [q for i in range(n - 1, -1, -1) for q in ((ax + i * run + .012, (i + 1) * rise - .046), (ax + i * run + .012, max(.002, i * rise - .046)))]; F.upright(k, Y0 + .02, poly, .07, "Plaster", WALL, .002)
    k.tube([(ax - .02, Y0 - .02, .06), (bx, Y0 - .02, bz - .04)], .02, "Metal", "#3a3d40", 8)
    k.box(-2.4, -1.2, Y0 - .015, Y0 + .055, 0, C0, "Plaster", WALL, .002); P.slab(-2.4, -1.2, Y0, 7.1, 0, C0)
    import meet; meet.build(P, k)                                                    # the giraffe that measures how high he jumps
    # panels along the side of the stairs
    for x, w, h in ((-9.1, .7, .62), (-8.2, .7, 1.14), (-7.3, .7, 1.68), (-6.45, .6, 2.14)):
        k.boxes([(x, Y0 - .02, .16 + h / 2 + q * (h / 2)) for q in (-1, 1)] + [(x + q * w / 2, Y0 - .02, .16 + h / 2) for q in (-1, 1)], [(w + .04, .02, .04)] * 2 + [(.04, .02, h)] * 2, "Satin", "#f7f4ee", .006)
    d0, d1 = Y0 + .055, 4.75                                                       # den
    k.box(nx0 - .1, nx0, d0, d1, 0, nz + .05, "Plaster", "#f2c46b", 0); k.box(nx1, nx1 + .1, d0, d1, 0, nz + .05, "Plaster", "#f2c46b", 0); k.box(nx0, nx1, d1, d1 + .05, 0, nz + .05, "Plaster", "#f2c46b", 0); k.box(nx0, nx1, d0, d1, nz, nz + .05, "Plaster", "#f7f1e4", 0)
    F.upright(P.mesh("Trim", True), 0, [(0, 0)] and [(nx0 - .09, 0), (nx0, 0), (nx0, nz), (nx1, nz), (nx1, 0), (nx1 + .09, 0), (nx1 + .09, nz + .09), (nx0 - .09, nz + .09)], .03, "Wood", OAK, .004) if 0 else None
    for r in ((nx0 - .09, nx0 + .01, 0, nz + .09), (nx1 - .01, nx1 + .09, 0, nz + .09), (nx0, nx1, nz - .01, nz + .09)):
        k.box(r[0], r[1], Y0 - .03, Y0 + .08, r[2], r[3], "Wood", OAK, .006, rnd=True)
    k.box(nx0, nx1, 3.95, d1, 0, .36, "Wood", OAK, .01); k.cushion((nx0 + nx1) / 2, 4.33, .42, nx1 - nx0 - .06, .78, .15, "Fabric", SEA, .05, .015, piping=shade(SEA, .6))
    for i, c in enumerate((ORANGE, "#f4efe2", SUN, RED)):
        F.pillow(k, -5.55 + i * .78, 4.6, .66, .42, c, N_, 1.2)
    k.box(nx0 + .1, nx1 - .1, d1 - .2, d1, 1.2, 1.235, "Wood", OAK, .005); k.box(nx0 + .1, nx1 - .1, d1 - .2, d1, 1.65, 1.685, "Wood", OAK, .005)
    with k.at(0, d1, 0, N_):
        F.books(k, -4.5, -3.2, 1.235, .27, .17, .18, 3); F.books(k, -5.75, -5., 1.235, .27, .17, .18, 4); F.books(k, -3.9, -2.95, 1.685, .27, .17, .18, 5); F.books(k, -5.6, -4.7, 1.685, .27, .17, .18, 6)
    put(k, "toy_Schoolbus", -4.75, d1 - .1, 1.235, .0, .022); put(k, "carved_wooden_elephant", -4.35, d1 - .1, 1.685, 2., 1.8); put(k, "dirty_football", -3.1, 3.85, 0, 1., 1.)
    pts = [(nx0 + (nx1 - nx0) * t, Y0 + .12, nz - .05 - .1 * math.sin(t * PI * 4) ** 2) for t in np.linspace(0, 1, 49)]; k.tube(pts, .003, "Plain", "#2a2a2a", 5); [k.ball(p[0], p[1], p[2] - .03, .02, mat="Lamp", col=WARMLAMP, n=10, m=6) for p in pts[2::4]]
    F.roundrug(k, -4.35, 2.4, .95, 0, ("#c8342b", "#f4efe2", SEA, "#f4efe2", SUN))
    P.slab(nx0, nx1, 3.95, 7., 0, .5); P.slab(nx0, nx1, d1, 7., 0, nz)
    for i in range(8):                                                             # balustrade and what is below it
        a, b = ax + (bx - ax) * i / 8, ax + (bx - ax) * (i + 1) / 8; za, zb = line(a), line(b)
        P.slab(a, b, Y0 - .06, Y0 + .04, (nz if a > nx0 - .5 and b < nx1 + .6 else -.1), zb + 1.0, "rail")
        if za > .75 and b <= nx0 + .4:
            P.slab(a, min(b, nx0), Y0, 7., -.1, za - .1)
        p = [(a + .01, Y0 + .0, za + .12), (b - .01, Y0, zb + .12), (b - .01, Y0, zb + 1.0), (a + .01, Y0, za + 1.0)]; g.quad(p, "Glass", normal=(0, 1, 0))
        k.boxes([((a if i else a + .03), Y0, za + .52)], [(.03, .04, 1.02)], "Metal", "#8f9498", .004)
    k.tube([(ax - .25, Y0, 1.02), (ax, Y0, 1.04), (bx, Y0, bz + 1.04)], .026, "Wood", WALNUT, 14); k.tube([(ax - .2, Y1 - .09, 1.0), (bx, Y1 - .09, bz + .98)], .022, "Wood", WALNUT, 12)
    for i in range(6):
        x = ax + .6 + i * 1.5; k.rod((x, Y1, line(x) + .98), (x, Y1 - .09, line(x) + 1.0), .008, "Metal", BRASS, 8)
    # portrait wall, climbing with the stairs
    names = [16, 22, 11, 14, 17, 25, 15, 24, 21, 9, 26, 12, 19, 6, 2]; fr = [WALNUT, "#1c1e20", "#f4f1ea", BRASS]
    for i, x in enumerate(np.linspace(-11.6, -3.1, 8)):
        z = line(x) + 1.95; w = (.9, .66, .78, .6)[i % 4]; F.framed(k, "trip%d" % names[i], x, 7.1, z, N_, w, fw=.035, col=fr[i % 4], mat="Metal" if fr[i % 4] == BRASS else "Wood", mount=.06)
        F.framed(k, "trip%d" % names[8 + i % 7] if i % 3 != 1 else "draw%d" % (i % 8), x + .12 * (-1) ** i, 7.1, z + w * .33 + .12 + (.62, .5, .56, .66)[i % 4] * .5, N_, (.62, .5, .56, .7)[i % 4], fw=.03, col=fr[(i + 2) % 4], mat="Metal" if fr[(i + 2) % 4] == BRASS else "Wood", mount=.045)
    # ------------------------------------------------ lift and chandelier
    lift(P, k, g, S.LIFT_A, 0., Z1, PI * .8, -.35)
    chandelier(k, cx, cy, 6.1); P.lamp(cx, cy, 5.6, 13., 190.); P.lamp(-7., -5.3, 4.1, 9., 80.)
    S.spots(k, P, [(x, -5.4) for x in (-11.8, -9.4, -7., -5.8)] + [(x, -3.9) for x in (-11.8, -9.4, -7., -5.)], C0)
    # beside the door: a console, a bench with shoes, plants
    with k.at(-12.5, -2.55, 0, E_):
        pass
    for x, y, p, sc in ((-12.3, 2.75, "pachira_aquatica_01_d", 1.15), (-1.65, -3.55, "pachira_aquatica_01_c", 1.2)):
        F.plant(k, p, x, y, 0, .26, .5, sc, "#e9e2d6"); P.slab(x - .28, x + .28, y - .28, y + .28, 0, 1.4)
    F.carpet(k, -12.75, -10.95, -1.05, 1.05, .0, "#5d5a52", "#3c3a35", r=.03, b=.12)
    P.nook("hal", cx, cy, 0, 0, 2.)
    # alcove beside the living room: a statue that rears up
    k.box(-2.75, -1.85, -6.9, -6., 0, .9, "Marble", "#e6dfd2", .02); put(k, "horse_statue_01", -2.3, -6.45, .9, S_, 5.2); P.slab(-2.75, -1.85, -6.9, -6., 0, 1.9)
    k.box(-2.62, -1.98, -7.385, -7.37, 1.0, 3.2, "Strip", WARMLAMP, .002) if 0 else None
    F.framed(k, "art1", -3.4, -4.6, 1.9, E_, 1.1, col=BRASS, mat="Metal")


def lift(P, k, g, at, z0, z1, open0, open1):
    """Glass tube with a floating disc of light. open0, open1: which way its doorway looks below and above."""
    x, y = at; r = S.TUBE; n = 40; top = z1 + 3.2
    for z, zt, o in ((z0, z1 - .5, open0), (z1, top, open1)):
        a0, a1 = o + .95, o + math.tau - .95; an = np.linspace(a0, a1, n)
        Pn = np.array([[(x + r * math.cos(a), y + r * math.sin(a), q) for a in an] for q in (z + .06, zt)]); NN = np.array([[(math.cos(a), math.sin(a), 0) for a in an]] * 2); g.grid(Pn, NN, Pn[..., :2], "Clear")
        for a in (a0, a1):
            k.tube([(x + r * math.cos(a), y + r * math.sin(a), z), (x + r * math.cos(a), y + r * math.sin(a), zt)], .022, "Chrome", STEEL, 12)
        for q in (z + .03, zt - .02):
            k.tube([(x + r * math.cos(a), y + r * math.sin(a), q) for a in np.linspace(a0, a1, n)], .03, "Metal", "#8f9498", 10); k.tube([(x + (r - .045) * math.cos(a), y + (r - .045) * math.sin(a), q + .03) for a in np.linspace(a0, a1, n)], .009, "Neon", "#4fd8ff", 6)
        k.lathe([(1.0, z + .012), (r + .07, z + .012), (r + .08, z + .004), (r + .08, z)][::-1], "Metal", "#a9aeb2", 56, x=x, y=y)
        k.lathe([(.0, z + .006), (.97, z + .006)][::-1], "Neon", "#1d6f9c", 48, x=x, y=y); k.lathe([(.99, z - .004), (.99, z + .016), (.9, z + .018), (.9, z + .006)], "Neon", "#4fd8ff", 48, x=x, y=y)
        if z == z1:                                                                # the same disc from below, for who stands in the tube and looks up
            k.lathe([(0, z - .006), (.97, z - .006)], "Neon", "#1d6f9c", 48, x=x, y=y); k.lathe([(.97, z - .006), (r + .08, z - .006)], "Metal", "#a9aeb2", 56, x=x, y=y)
        for i in range(3):                                                         # arrow up or down in the disc
            s = 1 if z == z0 else -1
            for q in (-1, 1):
                with k.at(x, y, 0, o + PI):
                    k.cbox(s * (.28 - i * .26), q * .14, z + .012, .07, .4, .008, "Neon", "#c9f4ff", .002, yaw=q * s * .72)
    k.lathe([(0, top), (r + .1, top), (r + .1, top + .12), (r * .6, top + .2), (0, top + .2)], "Metal", "#d5d8da", 48, x=x, y=y, crease=30); k.lathe([(0, top - .004), (r * .8, top - .004)], "Lamp", (.8, .93, 1.), 40, x=x, y=y)
    for z, o in ((z0, open0), (z1, open1)):                                         # the closed sides stop him
        for a in (o + PI, o + PI * .55, o - PI * .55):
            p, q = x + r * math.cos(a), y + r * math.sin(a); hx, hy = (.07, .4) if abs(math.cos(a)) > .7 else (.4, .07); P.slab(p - hx, p + hx, q - hy, q + hy, z, z + 3., "tube")


def chandelier(k, x, y, z):
    """Three brass rings of light with golden stars and little planets hanging in them."""
    hang = [(x + dx, y + dy, Z2 + .44) for dx, dy in ((.27, -1.6), (.27, 1.6), (-1.47, 0.))]
    for j, (r, h, t, w) in enumerate(((1.75, 0., .1, .07), (1.25, .75, -.16, .06), (.75, 1.4, .2, .05))):
        with k.at(x, y, z + h, yaw=j * 2.1, pitch=t):
            n = 96; an = np.linspace(0, math.tau, n + 1); ring = lambda q, hh: [(q * math.cos(a), q * math.sin(a), hh) for a in an]
            k.lathe([(r - .03, 0), (r + .03, 0), (r + .03, w), (r - .03, w), (r - .03, 0)], "Metal", BRASS, 96, 30); k.lathe([(r + .022, -.004), (r - .022, -.004)][::-1], "Lamp", WARMLAMP, 96); k.lathe([(r - .032, w * .85), (r - .032, w * .15)], "Lamp", WARMLAMP, 96)
            for i in range(3):
                a = math.tau * i / 3 + .4; k.rod((r * math.cos(a), r * math.sin(a), w), (r * .25 * math.cos(a), r * .25 * math.sin(a), 1.2), .0035, "Metal", BRASS, 5)
    k.rod((x, y, z + 1.2), (x, y, Z2 + .44), .012, "Metal", BRASS); k.cyl(x, y, Z2 + .36, Z2 + .44, .09, "Metal", BRASS, 20); k.box(x - 2., x + 2., y - .03, y + .03, Z2 + .4, Z2 + .46, "Metal", "#33363a", .006)
    g = np.random.default_rng(4)
    for i in range(22):
        a, r = g.uniform(0, 6.3), g.uniform(.2, 1.5); h = g.uniform(-1.0, 1.1); p = (x + r * math.cos(a), y + r * math.sin(a), z + h); k.rod(p, (p[0], p[1], z + 1.6), .0018, "Metal", BRASS, 4)
        if i % 4 == 3:
            c = (RED, SEA, ORANGE, "#e9d9b0", "#7b5aa8")[i // 4 % 5]; R = g.uniform(.07, .12); k.ball(*p, R, mat="Gloss", col=c, n=24, m=14)
            if i % 8 == 3:
                k.lathe([(R * 1.35, -.003), (R * 1.9, -.003), (R * 1.9, .003), (R * 1.35, .003)], "Metal", BRASS, 40, x=p[0], y=p[1], z=p[2])
        else:
            R = g.uniform(.06, .12)
            with k.at(*p, a * 2):
                F.upright(k, 0, starpts(R), .02, "Lamp", (1., .8, .42), .004)


def starpts(R, r=.42, n=5, z=0.):
    return [((R if i % 2 == 0 else R * r) * math.cos(PI / 2 + math.tau * i / (2 * n)), z + (R if i % 2 == 0 else R * r) * math.sin(PI / 2 + math.tau * i / (2 * n))) for i in range(2 * n)]


# ==================================================================== cloakroom and toilet
def strip(P):
    k = P.mesh("Hall", True)
    # coats on the wall of the toilet, shoes below
    with k.at(-8.2, -5.1, 0, W_):
        k.box(0, .025, -1.45, 1.45, .95, 2.3, "Wood", OAK, .004); S_rows = [k.box(.02, .035, -1.45 + i * .29 + .004, -1.45 + (i + 1) * .29 - .004, .96, 2.29, "Wood", shade(OAK, k.rng.uniform(.88, 1.1)), .004, rnd=True) for i in range(10)]
        k.box(0, .42, -1.45, 1.45, .38, .44, "Wood", OAK, .01, rnd=True); [k.box(.02, .4, y - .02, y + .02, 0, .38, "Wood", OAK, .004, rnd=True) for y in (-1.43, -.48, .48, 1.43)]; k.box(.02, .4, -1.43, 1.43, .02, .05, "Wood", shade(OAK, .8), .004)
        k.cushion(.21, -.75, .47, .4, 1.3, .07, "Fabric", "#3f6f86", .03, .008); k.cushion(.21, .75, .47, .4, 1.3, .07, "Fabric", "#3f6f86", .03, .008)
        for i in range(7):
            y = -1.2 + i * .4; k.rod((.03, y, 1.9), (.11, y, 1.93), .008, "Metal", BRASS, 8); k.ball(.115, y, 1.935, .016, mat="Metal", col=BRASS, n=10, m=6)
        for i, (c, h) in enumerate(((RED, .62), (SUN, .6), (NAVY, .95), ("#b9a88c", 1.))):
            coat(k, .12, -1.2 + i * .4 * 1.33, 1.9, h, c)
        for i, (y, c, sc) in enumerate(((-1.2, RED, 1.), (-.85, "#f4f4f4", 1.), (-.2, "#2f7fa8", .85), (.15, SUN, .85), (.75, "#3a2a20", 1.25), (1.15, "#2a2d31", 1.2))):
            for s in (-1, 1):
                shoe(k, .2, y + s * .065, .05, sc, c)
        put(k, "rubber_boots_l", .56, 1.15, 0, .3, .8)
        for s, c in ((-1, SEA), (1, ORANGE)):                                        # schoolbag
            pass
        k.cushion(.22, 1.2, .66, .16, .3, .36, "Fabric", ORANGE, .06, .02); k.cushion(.31, 1.2, .6, .06, .22, .2, "Fabric", shade(ORANGE, .7), .025, .01); k.box(.0, .3, -1.45, 1.45, 2.36, 2.4, "Wood", OAK, .006)
        for i, c in enumerate((SUN, SEA)):                                           # cycling helmet and cap on the shelf
            k.ball(.17, -.9 + i * .5, 2.4, .13, .1, .11, "Gloss" if i == 0 else "Fabric", c, 20, 10, z0=0.)
        put(k, "wicker_basket_01", .16, .5, 2.4, 0, .9); put(k, "vintage_suitcase_top", .16, 0, 0, 0, .0001) if 0 else None
    P.slab(-8.68, -8.2, -6.6, -3.65, 0, 1.2)
    F.framed(k, "trip10", -11.7, -7.4, 1.9, S_, 1.0, col=WALNUT); F.framed(k, "sign_garage", -9.4, -7.4, 3.3, S_, .7, mount=0, fw=.015, col="#1b1d20")
    with k.at(-5.85, -3.6, 1.6, S_):
        pass
    F.framed(k, "sign_wc", -5.98, -3.4, 1.75, S_, .3, mount=0, fw=.012, col="#f4f1ea")
    samen.wall(k)
    # ---------------------------------------------- toilet
    w = P.mesh("Toilet", True); x0, x1, y0, y1 = -8., -3.6, -7.4, -3.6
    for ax, n, a0, a1, sg in (("x", y0, x0, x1, 1), ("y", x0, y0, y1, 1), ("y", x1, y0, y1, -1)):
        w.ax(ax, a0, a1, *sorted((n, n + sg * .015)), 0, 1.45, "Tile", "#7fb0b6", .001); w.ax(ax, a0, a1, *sorted((n, n + sg * .03)), 1.45, 1.485, "Satin", "#f4f1ea", .006)
    with w.at(-5.8, y0, 0, S_):                                                      # toilet on the north wall
        w.box(0, .16, -.3, .3, 0, 1.12, "Tile", "#7fb0b6", .004); w.box(0, .18, -.32, .32, 1.12, 1.15, "Marble", "#f1ece2", .006); w.box(.16, .168, -.13, .13, .95, 1.07, "Satin", "#f7f7f5", .003)
        w.lathe([(.1, .1), (.13, .12), (.19, .3), (.2, .38), (.205, .4), (.17, .405), (.15, .34), (.08, .24), (0, .22)], "Gloss", "#fbfbf9", 32, 40, .44, 0, 0, sx=1.3); w.box(.16, .4, -.14, .14, .12, .4, "Gloss", "#fbfbf9", .04); w.tube([(.45 + .235 * math.cos(a), .185 * math.sin(a), .42) for a in np.linspace(0, math.tau, 33)[:-1]], .028, "Gloss", RED, 12, closed=True); w.cushion(.235, 0, .62, .04, .36, .42, "Gloss", RED, .018, .004, pitch=.1)
    w.cyl(-6.35, -7.2, .55, .65, .055, "Plain", "#fbfaf6", 20) ; w.rod((-6.35, -7.39, .6), (-6.35, -7.1, .6), .01, "Chrome", STEEL)
    with w.at(x0, -5.4, 0, E_):                                                      # basin
        F.cabinet(w, 1.2, .78, .5, 2, OAK, "Wood", z=.0, plinth=.12); w.box(0, .52, -.62, .62, .78, .82, "Marble", "#f1ece2", .006); w.lathe([(.06, 0), (.19, .02), (.21, .12), (.2, .125), (.17, .04), (0, .02)], "Gloss", "#fbfbf9", 36, 40, .28, 0, .82); w.tube([(.06, 0, .82), (.06, 0, 1.12), (.1, 0, 1.17), (.2, 0, 1.15)], .013, "Chrome", STEEL, 12, smooth=4)
        [F.mirror(w, 1, 1, 1.55, .035, BRASS, r=.42) for _ in (0,)] if 0 else w.cyl(0, 0, 0, .001, .001, "Plain", "#000") if 0 else mirror_at(w, 1.6); put(w, "rubber_duck_toy", .3, .42, .82, .4, .5); w.cyl(.3, -.42, .82, .95, .035, "Satin", SEA, 20); w.box(.0, .03, -.75, -.72, .9, 1.2, "Metal", BRASS, .004) if 0 else None
    w.box(x0 + .02, x0 + .08, -4.4, -3.95, 1.1, 1.16, "Chrome", STEEL, .01); w.cushion(x0 + .07, -4.17, .9, .05, .36, .5, "Towel", ORANGE, .02, .004)
    k2 = w; F.framed(k2, "draw2", -4.6, y0, 2.15, S_, .6, col="#f4f1ea"); F.framed(k2, "draw6", -7., y0, 2.15, S_, .6, col="#f4f1ea"); F.plant(k2, "calathea_orbifolia_01_a", -4.05, -6.95, 0, .18, .34, 1.4, SUN); put(k2, "wicker_basket_01", -4.1, -5.6, 0, 1., 1.2); F.stack(k2, -4.1, -5.6, .06, 5, 1., 8)
    F.pendant(k2, -5.8, -5.5, 2.7, C0, .2, SUN, "globe", (1., .8, .55)); F.trim(k2, x0, x1, y0, y1, 0, C0, {"S": [(-5.75, -3.6)]}, skirt=.1); P.slab(-6.15, -5.45, -7.4, -6.6, 0, .9); P.nook("wc", -5.8, -6.05, 0, -90, 1.15); P.slab(-8., -7.45, -6.05, -4.75, 0, .9)


def mirror_at(w, z):
    with w.at(.032, 0, 0):
        F.mirror(w, 1, 1, z, .035, BRASS, r=.42)


def coat(k, x, y, z, h, col):
    """Jacket on a hook, facing +x."""
    w = .36 if h < .8 else .46
    k.cushion(x, y, z - .06 - h / 2, .13, w, h, "Fabric", col, .06, .02); k.tube([(x, y - .07, z - .07), (x + .03, y, z - .02), (x, y + .07, z - .07)], .03, "Fabric", shade(col, .8), 8, smooth=3); k.box(x + .075, x + .092, y - .006, y + .006, z - h * .95, z - .12, "Metal", "#d8d8d8", .002)
    for s in (-1, 1):
        k.tube([(x, y + s * w * .42, z - .13), (x + .02, y + s * (w * .56), z - .13 - h * .3), (x + .04, y + s * w * .52, z - .13 - h * .55)], [.055, .05, .042], "Fabric", shade(col, .92), 10, smooth=3) if 0 else k.tube(spline([(x, y + s * w * .42, z - .13), (x + .02, y + s * (w * .56), z - .13 - h * .3), (x + .04, y + s * w * .52, z - .13 - h * .55)], 4), .05, "Fabric", shade(col, .92), 10)
        k.cushion(x + .075, y + s * w * .24, z - h * .72, .02, w * .3, .13, "Fabric", shade(col, .85), .009, .004)


def shoe(k, x, y, z, s, col):
    with k.at(x, y, z, 0, scale=s):
        k.prism([(-.1, -.035), (.02, -.04), (.09, -.036), (.12, 0), (.09, .036), (.02, .04), (-.1, .035), (-.115, 0)], 0, .022, "Plain", "#f4f4f4", b=.004); k.ball(.04, 0, .03, .075, .036, .045, "Fabric", col, 16, 8, z0=-.2); k.ball(-.055, 0, .035, .055, .035, .07, "Fabric", col, 16, 8, z0=-.2); k.boxes([(.015 + i * .02, 0, .07 - i * .004) for i in range(3)], [(.007, .05, .006)], "Plain", "#ffffff", .002)


# ==================================================================== living room
def living(P):
    k = P.mesh("Living", True); g = P.mesh("GlassIn", True); x0, x1, y0, y1 = -1., 12.8, -7.1, 7.1
    S.boards(k, -1.2, 12.93, -7.4, 7.1, 0., "x", .19, 2.6, "#c79c6c", up=True, gap=.0025, th=.02, var=.13, b=.0015); k.plane(-1.2, 12.93, -7.4, 7.1, -.004, "Plain", "#3a2a1c")
    F.trim(k, x0, 12.7, y0, y1, 0, C0, {"N": [(1.8, 9.8)], "S": [(-.2, 2.6)], "W": [(-3., 2.2), (2.2, 7.1)], "E": None})
    t = P.mesh("Trim", True); S.lining(t, "x", -7.4, -7.1, 1.8, 9.8, 0, 3.5, "#e4ddd0", .12); S.lining(t, "x", 7.1, 7.4, -.2, 2.6, 0, 3., "#e4ddd0", .12)
    # ---------------------------------------------- wall with fire and screen
    a0, a1 = 2.45, 6.95; c = (a0 + a1) / 2; X = x0
    S.slats(k, "y", X + .02, 1, a0, a1, 1.06, C0 - .02, .085, .05, .045, WALNUT, "#1d1813"); fire = (3.35, 6.05, .34, .84)
    for r in minus((a0, a1, 0, 1.0), [(fire[0], fire[1], fire[2], fire[3])]):
        k.box(X, X + .55, r[0], r[1], r[2], r[3], "Stone", "#8c857b", .006)
    k.box(X, X + .62, a0 - .04, a1 + .04, 1.0, 1.07, "Marble", "#f0ebe1", .01); k.box(X, X + .7, a0, a1, 0, .06, "Marble", "#3d3f42", .008)
    k.box(X + .02, X + .06, fire[0], fire[1], fire[2], fire[3], "Concrete", "#2a2725", 0); k.box(X + .5, X + .56, fire[0] - .03, fire[1] + .03, fire[2] - .03, fire[2], "Metal", "#1c1e20", .004); k.box(X + .5, X + .56, fire[0] - .03, fire[1] + .03, fire[3], fire[3] + .03, "Metal", "#1c1e20", .004)
    for q in (fire[0] - .03, fire[1]):
        k.box(X + .5, X + .56, q, q + .03, fire[2], fire[3], "Metal", "#1c1e20", .004)
    gg = np.random.default_rng(2)
    for i in range(26):                                                              # pebbles, logs, flames
        k.ball(X + .28 + gg.uniform(-.12, .12), fire[0] + .1 + i * .1, fire[2] + .03, gg.uniform(.04, .07), gg.uniform(.04, .07), .035, "Rock", "#6d675f", 10, 6)
    for y, r in ((3.9, .4), (4.5, -.3), (5.1, .25), (5.6, -.4)):
        k.tube([(X + .18, y - .22, fire[2] + .09), (X + .38, y + .22, fire[2] + .1 + r * .05)], .045, "Rock", "#4b3526", 10)
    flames(k, X + .28, fire[0] + .25, fire[1] - .25, fire[2] + .06, 15, .34); pane_(g, "y", X + .53, fire[0], fire[1], fire[2], fire[3], "Clear")
    k.box(X + .06, X + .1, c - 1.78, c + 1.78, 1.42, 3.42, "Strip", (1., .82, .58), .01); k.box(X + .1, X + .155, c - 1.74, c + 1.74, 1.46, 3.38, "Plain", "#0c0d0f", .01)   # 3.4 m screen with a glow behind it
    with k.at(X + .158, c, 2.42, E_):
        k.picture(3.4, 1.86, "Screen", (0, 0, 1, 1), 0.)
    k.box(X + .25, X + .4, c - .55, c + .55, 1.07, 1.15, "Plain", "#17191c", .012); put(k, "gamepad", X + .42, c + 1.2, 1.07, .4, .5); put(k, "ceramic_vase_01", X + .3, a0 + .3, 1.07, 0, 1.2); put(k, "bronze_whale_statue", X + .32, a1 - .35, 1.07, .4, .42)
    P.slab(X, X + .62, a0 - .04, a1 + .04, 0, 1.1); P.nook("tv", 2.2, c, 0, 180, 2.2)
    # ---------------------------------------------- corner sofa
    col = "#d2c6b2"; sx = 6.1
    for i in range(4):
        with k.at(sx, 2.02 + i * .95, 0, W_):
            F.sofa_unit(k, .95, 1.06, col)
    with k.at(sx - .47, 1.07, 0, W_):                                                 # chaise
        k.cushion(0, 0, .21, 1.98, .95, .2, "Fabric", col, .04, .004); k.cushion(.1, 0, .38, 1.76, .93, .19, "Fabric", shade(col, 1.04), .06, .028, piping=shade(col, .72)); k.cushion(-.89, 0, .46, .2, .95, .64, "Fabric", col, .06, .008); k.cushion(-.71, 0, .68, .2, .92, .44, "Fabric", shade(col, 1.05), .075, .035, pitch=.2, piping=shade(col, .72)); k.boxes([(a, b, .055) for a in (-.85, .85) for b in (-.38, .38)], [(.05, .05, .11)], "Wood", WALNUT, .006)
    with k.at(sx, 5.45, 0, W_):
        F.arm(k, 0, 1.06, col, .22)
    with k.at(sx - .47, .48, 0, W_):
        F.arm(k, 0, 1.98, col, .22, .6)
    for y, cl, r, yw in ((4.95, SEA, .1, 0), (4.6, "#f4efe4", -.15, .2), (3.2, ORANGE, .05, 0), (2.2, SUN, -.1, 0), (1.25, SEA, .12, .3), (.9, "#e8dcc6", -.1, -.2)):
        F.pillow(k, sx + .06, y, .74, .46, cl, W_ + yw, 1.22, r, piping=shade(cl, .7))
    blanket(k, 4.75, 1.07, .5); P.couch(5.56, 6.66, .36, 5.57, 0, "e"); P.couch(4.62, 5.56, .36, 1.56, 0, "n")
    F.carpet(k, 1.9, 6.3, .55, 6.3, 0, "#e6dcc9", "#d3c5ab", r=.04, b=.1)
    for x, y, r, h, c2 in ((3.85, 3.5, .52, .4, "#efe9dd"), (3.35, 2.55, .36, .5, "#54606a")):
        k.cyl(x, y, h - .035, h, r, "Marble", c2, 56, b=.008); k.lathe([(r * .62, .02), (r * .3, h * .45), (r * .62, h - .035)], "Metal", BRASS, 40, 80, x, y); k.tube([(x + r * .62 * math.cos(a), y + r * .62 * math.sin(a), .02) for a in np.linspace(0, math.tau, 33)[:-1]], .01, "Metal", BRASS, 8, closed=True)
    F.book(k, "book0", 3.75, 3.75, .4, 2.8); F.book(k, "book2", 3.9, 3.35, .4, 3.5); put(k, "wooden_bowl_02", 4.12, 3.6, .4, 0, 2.2); [put(k, "food_apple_01_01", 4.1 + a, 3.58 + b, .5, a * 9, .9) for a, b in ((0, 0), (.07, .04), (-.03, .08))]; put(k, "toy_Chiron", 3.35, 2.5, .5, 1., .06); put(k, "chess_set", 0, 0, -50., 0, 1) if 0 else None
    P.slab(3.3, 4.4, 2.95, 4.05, 0, .5); P.slab(3., 3.75, 2.2, 2.95, 0, .5)
    for x, y, cl in ((2.75, 5.55, ORANGE), (3.6, 5.75, NAVY)):                         # poufs
        k.lathe([(.2, 0), (.3, .06), (.33, .2), (.3, .34), (.2, .39), (0, .4)], "Fabric", cl, 32, 60, x, y); k.cyl(x, y, .39, .405, .03, "Fabric", shade(cl, .6), 14); P.slab(x - .3, x + .3, y - .3, y + .3, 0, .4); P.soft(x - .3, x + .3, y - .3, y + .3, .4, "pouf")
    # behind the sofa: a low bookcase with a model ship
    with k.at(6.7, 3.2, 0, E_):
        cells = F.shelving(k, 4.2, .82, .36, 5, 2, "Wood", WALNUT, "#2a211a")
        for i, (a, b, z) in enumerate(cells):
            if i % 3 != 2:
                F.books(k, a, a + (b - a) * (.95 if i % 2 else .65), z, .3, .24, .3, seed=i)
            elif i % 2:
                put(k, "wicker_basket_01", .18, (a + b) / 2, z, 0, 1.1)
            else:
                F.vase(k, .2, (a + b) / 2, z, .24, .09, (SEA, ORANGE, "#efe6d4")[i % 3], kind=i)
        put(k, "ship_pinnace", .19, 0., .82, S_, .026); F.vase(k, .18, -1.75, .82, .36, .12, "#e9e2d6"); put(k, "book_encyclopedia_set_01", .2, 1.0, .82, 0, .9); put(k, "potted_plant_02", .2, 1.75, .82, 1., .62)
    P.slab(6.66, 7.08, 1.1, 5.3, 0, .9)
    # ---------------------------------------------- grand piano by the window
    with k.at(10.05, -4.7, 0, W_):
        F.piano(k)
    with k.at(9.05, -4.7, 0, W_):
        F.bench(k)
    F.roundrug(k, 10.6, -4.7, 2.25, 0, ("#31506b", "#e6dcc9", "#31506b")); P.slab(9.6, 11.9, -5.5, -3.9, 0, 1.05); P.slab(8.87, 9.23, -5.1, -4.3, 0, .5); P.nook("piano", 8.1, -4.7, 0, 0, 1.8)
    # ---------------------------------------------- reading corner, sideboard, plants, curtains
    put(k, "mid_century_lounge_chair", 11.35, 4.35, 0, 2.6); put(k, "Ottoman_01", 10.35, 3.6, 0, 2.6, .85); F.roundrug(k, 11., 4.1, 1.35, 0, ("#c9b591", "#efe6d4")); F.floorlamp(k, 12.2, 5.1, 0, 1.75); put(k, "side_table_01", 12.1, 3.35, 0, 2.2, .95); F.stack(k, 12.1, 3.35, .52, 3, 1., 3)
    P.slab(10.75, 12.45, 3.6, 5.3, 0, 1.); P.slab(10., 10.7, 3.2, 4., 0, .5); P.slab(11.8, 12.4, 3.05, 3.65, 0, .55)
    put(k, "modern_wooden_cabinet", -.72, -5.05, 0, E_); P.slab(-1., -.45, -6.3, -3.8, 0, .75); F.framed(k, "art2", -1., -5.05, 1.95, E_, 1.7, col=OAK, fw=.04); put(k, "ceramic_vase_04", -.72, -5.9, .68, 0, 1.1); put(k, "Camera_01", -.7, -5.45, .68, .5, .9); F.stack(k, -.72, -4.6, .68, 4, 1.5, 5); put(k, "potted_plant_04", -.72, -4.15, .68, 0, 1.2)
    F.framed(k, "art4", 11.25, -7.1, 2., S_, 1.5, col="#1c1e20")
    for x, y, p, sc in ((12.25, -6.6, "pachira_aquatica_01_d", 1.2), (12.3, 6.55, "pachira_aquatica_01_d", 1.05), (-.45, -6.75, "pachira_aquatica_01_c", 1.1), (3.4, 6.75, "pachira_aquatica_01_b", 1.3)):
        F.plant(k, p, x, y, 0, .26, .46, sc, "#4a4f52" if x > 5 else "#e9e2d6"); P.slab(x - .27, x + .27, y - .27, y + .27, 0, 1.2)
    F.rail(k, "y", 12.55, -6.55, 6.55, 4.3); [F.drape(k, "y", 12.55, a, b, .02, 4.28, "#e9e1d2", seed=i) for i, (a, b) in enumerate(((-6.5, -5.6), (-2.4, -1.75), (1.75, 2.4), (5.7, 6.5)))]
    # ceiling: a floating panel of wood with light around it
    cx0, cx1, cy0, cy1 = .6, 7.4, .5, 6.5; S.boards(k, cx0, cx1, cy0, cy1, 4.3, "x", .14, 2.4, OAK, gap=.006, th=.02); k.box(cx0 + .06, cx1 - .06, cy0 + .06, cy1 - .06, 4.32, 4.4, "Plain", "#26211c", .0)
    for a in (("x", cy0 + .03, cx0, cx1), ("x", cy1 - .03, cx0, cx1), ("y", cx0 + .03, cy0, cy1), ("y", cx1 - .03, cy0, cy1)):
        k.ax(a[0], a[2], a[3], a[1] - .02, a[1] + .02, 4.4, 4.425, "Strip", WARMLAMP, .002)
    for x, y, z, r in ((3.6, 3.1, 2.95, .2), (4.15, 3.55, 2.65, .15), (3.45, 3.75, 3.3, .12)):
        F.pendant(k, x, y, z, 4.3, r, BRASS, "globe", (1., .84, .62))
    S.spots(k, P, [(x, y) for x in (1.2, 4.2, 7.2) for y in (-6., -3.6, -1.2)] + [(9.6, y) for y in (-6., -1.2, 1.8, 5.)], C0); P.lamp(4., 3.2, 3.2, 10., 120.); P.lamp(8.6, -3.4, 3.9, 10., 110.)
    aquarium(P, k, g)


def pane_(g, *a):
    from plan import pane
    pane(g, *a)


def flames(k, x, y0, y1, z, n, h, seed=1):
    g = np.random.default_rng(seed)
    for i in range(n):
        y = y0 + (y1 - y0) * (i + .5) / n + g.uniform(-.04, .04); H = h * g.uniform(.55, 1.15); w = g.uniform(.035, .07); t = np.linspace(0, 1, 9); p = np.stack([x + .03 * np.sin(t * 5 + i), y + .05 * H / h * np.sin(t * 6 + i * 2) * t, z + t * H], 1)
        k.tube(p, np.maximum(.002, w * np.sin(np.clip(t * .86 + .14, 0, 1) * PI) ** .8), "Lamp", (1., .3, .04), 9); k.tube(p * (1, 1, 1) + (.012, 0, -.1 * H * t).__class__((.012, 0, 0)), np.maximum(.002, w * .6 * np.sin(np.clip(t * .86 + .14, 0, 1) * PI)) * (t < .75) + .002, "Lamp", (1., .68, .18), 8)


def blanket(k, x, y, z):
    """Knitted throw over the end of the chaise."""
    u = np.linspace(-.62, .62, 30); v = np.linspace(-.35, .35, 12); X, Y = np.meshgrid(v, u, indexing="ij"); Z = z + .012 + .008 * np.sin(X * 22 + Y * 4) - np.clip(np.abs(Y) - .48, 0, 1) * 2.2; Yc = np.clip(Y, -.5, .5) + np.sign(Y) * .012 * (np.abs(Y) > .49); Pn = np.stack([x + X, y + Yc, Z], -1); N = np.stack([0 * X, np.where(np.abs(Y) > .49, np.sign(Y), 0), np.where(np.abs(Y) > .49, .2, 1.)], -1); N /= np.linalg.norm(N, axis=-1)[..., None]; k.grid(Pn, N, np.stack([X, Y], -1), "Plush", "#3f6f86")


def aquarium(P, k, g):
    """Reef behind glass between the living room and the game room: 6 x 2.7 m."""
    x0, x1, z0, z1 = 4.4, 10.4, .62, 3.3; yf, yb = 7.16, 8.25
    for r in minus((x0 - .16, x1 + .16, z0 - .16, z1 + .16), [(x0, x1, z0, z1)]):
        k.box(r[0], r[1], 7.06, 7.2, r[2], r[3], "Metal", "#2a2e33", .012)
    k.box(x0 - .02, x1 + .02, 7.04, 7.08, z0 - .03, z0 - .005, "Neon", "#4fd8ff", .003); k.box(x0 - .02, x1 + .02, 7.04, 7.08, z1 + .005, z1 + .03, "Neon", "#4fd8ff", .003)
    S.ledgestone(k, "x", 7.1, -1, x0 - .16, x1 + .16, .12, z0 - .16, "#8d8a84")
    pane_(g, "x", yf, x0, x1, z0, z1, "Clear")
    k.quad([(x0, yb, z0), (x1, yb, z0), (x1, yb, z1), (x0, yb, z1)], "Aquarium", uv=[(0, 0), (1, 0), (1, 1), (0, 1)], normal=(0, -1, 0)); k.quad([(x0, yf, z0), (x0, yb, z0), (x0, yb, z1), (x0, yf, z1)], "Aquarium", uv=[(.15, 0), (0, 0), (0, 1), (.15, 1)], normal=(1, 0, 0)); k.quad([(x1, yb, z0), (x1, yf, z0), (x1, yf, z1), (x1, yb, z1)], "Aquarium", uv=[(1, 0), (.85, 0), (.85, 1), (1, 1)], normal=(-1, 0, 0))
    k.box(x0, x1, yf, yb, z1, z1 + .05, "Plain", "#0b2b45", 0); k.box(x0 + .1, x1 - .1, yf + .25, yb - .25, z1 - .03, z1, "Strip", (.62, .9, 1.), .004)
    q = P.mesh("Reef", True); g_ = np.random.default_rng(6); n, m = 60, 14; X, Y = np.meshgrid(np.linspace(x0, x1, n), np.linspace(yf + .01, yb, m), indexing="ij"); Z = z0 + .12 + .06 * np.sin(X * 1.7) + .05 * np.sin(X * 4.1 + Y * 3) + .22 * (Y - yf) / (yb - yf); Pn = np.stack([X, Y, Z], -1); gx = np.gradient(Z, axis=0) / np.gradient(X, axis=0); gy = np.gradient(Z, axis=1) / np.gradient(Y, axis=1); NN = np.stack([-gx, -gy, np.ones_like(Z)], -1); NN /= np.linalg.norm(NN, axis=-1)[..., None]; q.grid(Pn, NN, np.stack([X, Y], -1), "Turf", "#e9d6a6"); fr = np.stack([np.stack([X[:, 0], X[:, 0] * 0 + yf + .011, X[:, 0] * 0 + z0 - .02], -1), np.stack([X[:, 0], X[:, 0] * 0 + yf + .011, Z[:, 0] + .002], -1)]); q.grid(fr, np.broadcast_to((0, -1., 0), fr.shape), fr[..., [0, 2]], "Turf", "#dcc893")
    ground = lambda x, y: z0 + .12 + .06 * math.sin(x * 1.7) + .05 * math.sin(x * 4.1 + y * 3) + .22 * (y - yf) / (yb - yf)
    for x, y, r, h in ((5.1, 7.95, .42, .5), (5.6, 8.05, .3, .34), (7.9, 8.0, .5, .75), (8.45, 7.95, .35, .4), (9.9, 7.95, .4, .95), (9.5, 7.8, .22, .26), (6.6, 8.0, .26, .3)):
        P2 = np.random.default_rng(int(x * 100)); q.ball(x, y, ground(x, y) + h * .25, r, r * .7, h * .8, "Rock", shade("#7d7668", P2.uniform(.8, 1.2)), 14, 9, e=.82, yaw=P2.uniform(0, 3))
    for i, (x, y, h, kd, c) in enumerate(((4.75, 7.75, .55, 0, "#ef6a5a"), (5.15, 7.55, .3, 1, "#e8b04a"), (5.45, 7.85, .75, 0, "#f08ab0"), (6.0, 7.6, .4, 2, "#8a5cd6"), (6.35, 7.95, 1.5, 3, "#3f9a4b"), (6.6, 7.6, .26, 1, "#4fb59a"), (7.3, 7.9, .6, 0, "#f2a03a"), (7.65, 7.55, .34, 2, "#ef6a5a"), (8.1, 7.6, .3, 1, "#d06a9a"), (8.55, 7.65, .6, 0, "#5ab0e8"), (8.95, 7.95, 1.7, 3, "#4f9a3a"), (9.25, 7.6, .4, 2, "#f2c33a"), (9.75, 7.6, .55, 0, "#ef5a6a"), (10.1, 7.85, 1.3, 3, "#3f8a5b"), (4.6, 8.05, 1.6, 3, "#4f9a4b"), (7.05, 8.05, 1.2, 3, "#5aa03a"))):
        F.coral(q, x, y, ground(x, y) - .03, h, kd, c, i + 1)
    put(q, "treasure_chest", 6.95, 7.62, ground(6.95, 7.6) - .03, -1.3, .5); put(q, "ship_pinnace", 8.9, 7.78, ground(8.9, 7.7) - .12, .25, .022, pitch=.1, roll=.35)
    for x in (6.98, 9.3):                                                            # bubbles
        for i in range(16):
            q.ball(x + .03 * math.sin(i * 1.7), 7.62 + .03 * math.cos(i * 2.3), z0 + .5 + i * .13, .008 + .011 * ((i * 7) % 5) / 5, mat="Neon", col=(.55, .8, .95), n=8, m=5)
    fi = P.mesh("Fish", True); cols = [(ORANGE, "#ffffff"), (SUN, "#1b2430"), ("#2f7fe0", "#f2d23a"), ("#e0392c", "#ffd9c9"), ("#b06ad6", "#f2d23a"), ("#3fb8a8", "#ffffff")]
    for i in range(22):
        c = cols[i % 6]; r = g_.uniform(.5, 1.15); F.fish(fi, g_.uniform(x0 + r + .2, x1 - r - .2), 7.7, g_.uniform(1.15, 3.05), r, g_.uniform(0, 6.28), g_.uniform(.13, .3), c[0], c[1], tall=g_.uniform(.36, .62), flatten=.3)
    P.slab(x0 - .2, x1 + .2, 7.1, 8.4, 0, C0, "aquarium"); P.nook("aquarium", 8.2, 5.75, 0, 90, 1.8)


# ==================================================================== kitchen
SAGE = "#86a393"


def kitchen(P):
    k = P.mesh("Kitchen", True); x0, x1, y0, y1 = -2.4, 12.8, -20.7, -7.4
    S.tiles(k, x0, 12.93, y0, y1, 0., 1.2, .6, "Stone", "#cfc6b6", .004, .03, .05, off=.33, b=.002, bed="#a59d90"); F.trim(k, x0, 12.7, y0, y1, 0, C0, {"S": [(1.8, 9.8)], "W": [(-20.7, -11.9)], "N": [(-2.4, 10.6)], "E": None})
    top = ("Marble", "#f3efe7")
    # north run below the window
    with k.at(0, y0, 0, S_):                                                           # local +y is -x here
        for a, b, d, dr in ((1.7, 1.0, 1, 3), (.68, -.35, 2, 0), (-.4, -1.6, 2, 0), (-1.62, -3.4, 2, 2), (-3.42, -4.6, 2, 0), (-4.62, -5.8, 2, 0), (-5.82, -6.45, 1, 4), (-6.47, -7.65, 2, 0), (-7.67, -9.4, 3, 2)):
            with k.at(0, (a + b) / 2, 0):
                F.cabinet(k, abs(a - b), .88, .62, d, SAGE, "Satin", drawers=dr, hc=BRASS)
        k.box(0, .66, -9.42, 1.72, .88, .92, *top, .008); k.box(0, .012, -9.42, 1.72, .92, 1.1, "Tile", "#f4f0e6", .0)
        k.box(0, .012, -1.15, 1.72, 1.1, 2.75, "Tile", "#f4f0e6", 0)
        for a, b in ((1.72, .72), (.7, -.35), (-.37, -1.1)):                             # wall cabinets
            with k.at(0, (a + b) / 2, 1.62):
                F.cabinet(k, abs(a - b), 1.15, .36, 2, "#f4f1ea", "Satin", plinth=0, hc=BRASS)
        k.box(0, .34, -1.12, 1.72, 1.6, 1.615, "Strip", WARMLAMP, .002)
        with k.at(0, -9.95, 0):
            F.cabinet(k, 1.02, 2.9, .64, 2, OAK, "Wood", hc=BRASS)
        with k.at(.34, -5.2, .92):                                                       # sink and tap
            k.box(-.22, .22, -.4, .4, -.02, .004, "Metal", "#8f9498", .01); k.box(-.19, .19, -.37, .37, -.018, .0055, "Metal", "#5d6164", .006); k.tube(spline([(-.2, 0, 0), (-.2, 0, .3), (-.15, 0, .39), (-.02, 0, .4), (.04, 0, .3)], 5), .015, "Metal", BRASS, 12); k.rod((-.2, -.08, .0), (-.2, -.08, .1), .012, "Metal", BRASS)
            k.cyl(-.2, .5, 0, .16, .035, "Satin", ORANGE, 20); k.cushion(.0, .62, .02, .12, .09, .035, "Plush", SUN, .015, .004)
        for y, p, s_, c in ((-2.2, "potted_plant_04", 1.1, "#c9772e"), (-3.4, "calathea_orbifolia_01_c", 1.1, "#f4f1ea"), (-7.2, "periwinkle_plant_05", 1.5, SUN), (-8.3, "potted_plant_04", 1.1, "#c9772e")):
            if p.startswith("potted"):
                put(k, p, .2, y, .92, y, s_)
            else:
                F.plant(k, p, .2, y, .92, .08, .13, s_, c)
        toaster(k, .34, .95, .92); kettle(k, .34, .35, .92); [k.cyl(.2, -.1 - i * .17, .92, 1.12 - i * .03, .06 - i * .004, "Gloss", c, 24) for i, c in enumerate((SEA, "#f4f1ea", ORANGE))]; put(k, "bananas_bunch", .36, -.85, .92, .5, 1.1)
        k.cyl(.2, -8.9, .92, 1.08, .06, "Satin", "#efe6d4", 20); [k.rod((.2 + .02 * math.cos(i), -8.9 + .02 * math.sin(i), 1.), (.2 + .06 * math.cos(i * 1.3), -8.9 + .06 * math.sin(i * 1.3), 1.3), .007, "Wood", OAK, 8) for i in range(6)]
    P.slab(-1.75, 10.5, y0, y0 + .66, 0, .92); P.slab(9.4, 10.5, y0, y0 + .66, 0, 2.9); P.slab(-1.75, 1.15, y0, y0 + .4, 1.6, 2.8)
    S.lining(P.mesh("Trim", True), "x", -20.72, -20.7, 1.2, 9.2, 1.02, 1.68, "#f4f1ea", .08) if 0 else None
    k.box(1.15, 9.25, -20.72, -20.52, 1.1, 1.135, *top, .006)
    # west wall: tall oak units with fridge and ovens
    with k.at(x0, 0, 0, E_):
        k.box(0, .7, -20.04, -11.95, 2.9, C0, "Plaster", WALL, .004)
        for a, b, d in ((-20.02, -18.9, 2), (-18.88, -17.76, 2), (-17.74, -16.62, 2), (-12.72, -11.97, 1)):
            with k.at(0, (a + b) / 2, 0):
                F.cabinet(k, b - a, 2.9, .68, d, OAK, "Wood", hc=BRASS)
        with k.at(0, -15.95, 0):                                                          # ovens
            F.cabinet(k, 1.3, .62, .68, 1, OAK, "Wood", drawers=1, hc=BRASS)
            k.box(0, .66, -.65, .65, .62, 2.1, "Wood", OAK, .003)
            for z, h in ((.68, .62), (1.36, .62)):
                k.box(.66, .69, -.58, .58, z, z + h, "Gloss", "#15171a", .008); k.box(.69, .693, -.44, .44, z + .07, z + h - .18, "Lamp", (.16, .07, .025), .001); k.rod((.73, -.48, z + h - .1), (.73, .48, z + h - .1), .011, "Metal", STEEL); k.box(.69, .694, -.12, .12, z + h - .07, z + h - .03, "Neon", "#4fd8ff", .001)
            with k.at(0, 0, 2.1):
                F.cabinet(k, 1.3, .8, .68, 2, OAK, "Wood", plinth=0, hc=BRASS)
        fridge(k, .0, -14.0 + .0, 1.5)
        k.box(.0, .66, -15.28, -14.78, 0, 2.9, "Wood", OAK, .004); k.box(.0, .66, -13.22, -12.72, 0, 2.9, "Wood", OAK, .004)
        for i in range(5):                                                                # open niches beside the fridge
            z = .25 + i * .52; k.box(.3, .665, -13.17, -12.77, z, z + .46, "Plain", "#2a241d", .0); k.box(.3, .67, -13.17, -12.77, z - .02, z, "Wood", OAK, .002)
        F.books(k, -13.15, -12.8, 1.29, .28, .22, .64, 3); F.vase(k, .5, -12.97, 1.81, .26, .09, SEA); put(k, "ceramic_vase_02", .5, -12.97, .77, 0, .85); put(k, "wooden_bowl_02", .5, -12.97, 2.33, 0, 1.6); put(k, "wicker_basket_01", .5, -12.97, .25, 0, 1.)
    P.slab(x0, x0 + .72, -20.04, -11.95, 0, C0); P.nook("koelkast", -.6, -14., 0, 180, 1.7)
    # island
    ix0, ix1, iy0, iy1 = 1.2, 5.6, -16.1, -14.8; cx, cy = (ix0 + ix1) / 2, (iy0 + iy1) / 2
    k.box(ix0 - .02, ix1 + .02, iy0 - .03, iy1 + .28, .88, .93, *top, .008); [k.box(a, a + .05, iy0 - .03, iy1 + .28, 0, .88, *top, .006) for a in (ix0 - .02, ix1 - .03)]
    for i in range(4):
        with k.at(ix0 + .05 + (i + .5) * (ix1 - ix0 - .1) / 4, iy0 + .62, 0, N_):
            F.cabinet(k, (ix1 - ix0 - .1) / 4 - .006, .88, .62, 1 if i % 3 == 0 else 2, "#3f5f63", "Satin", drawers=3 if i % 3 == 0 else 0, hc=BRASS)
    k.box(ix0 + .03, ix1 - .03, iy0 + .6, iy1, .02, .88, "Satin", "#3f5f63", .004); S.slats(k, "x", iy1, 1, ix0 + .04, ix1 - .04, .05, .87, .07, .042, .03, OAK, "#2a2620")
    k.box(1.6, 2.5, iy0 + .12, iy0 + .7, .93, .936, "Gloss", "#15171a", .002); [k.tube([(1.83 + .44 * (i % 2) + .09 * math.cos(a), iy0 + .27 + .28 * (i // 2) + .09 * math.sin(a), .937) for a in np.linspace(0, math.tau, 25)[:-1]], .0015, "Plain", "#c9ced1", 4, closed=True) for i in range(4)]
    bakken.build(P, k)                                                                   # the oven, the bowl and the cakes he bakes
    for i in range(4):
        with k.at(ix0 + .65 + i * 1.03, iy1 + .52, 0, N_ + .12 * (-1) ** i):
            F.stool(k, .68, (ORANGE, SEA, SUN, RED)[i])
    P.slab(ix0, ix1, iy0 - .03, iy1 + .28, 0, .93); P.slab(ix0 + .4, ix1 - .4, iy1 + .28, iy1 + .75, 0, .7)
    for i in range(3):
        F.pendant(k, 1.95 + i * 1.45, cy + .1, 2.15, C0, .24, ("#c9772e", "#3f5f63", "#c9772e")[i], "dome")
    # dining table
    tx, ty = 8.35, -11.6
    with k.at(tx, ty, 0, 0):
        F.table(k, 3.4, 1.2, .75, "Wood", OAK, style="trestle", th=.05, r=.08); F.carpet(k, -2.35, 2.35, -1.75, 1.75, 0, "#d9cdb6", "#8fa89b", r=.05, b=.14)
        for i in range(3):
            for s in (-1, 1):
                with k.at(-1.1 + i * 1.1, s * .78, .018, N_ if s > 0 else S_):
                    F.chair(k, (SEA, "#e9dfcc", ORANGE, SAGE, SUN, "#e9dfcc")[i + (3 if s > 0 else 0)])
                plate(k, -1.1 + i * 1.1, s * .4, .75, (SEA, ORANGE, SUN)[i])
        for s in (-1, 1):
            with k.at(s * 1.98, 0, .018, W_ if s > 0 else E_):
                F.chair(k, RED if s > 0 else SEA)
            plate(k, s * 1.42, 0, .75, RED)
        F.vase(k, 0, 0, .75, .24, .09, "#f4f1ea", kind=1); [put(k, "flower_gazania_" + "eghf"[i % 4], .05 * math.cos(i * 1.2), .05 * math.sin(i * 1.2), .93, i * 1.1, 1.4) for i in range(6)]; put(k, "carrot_cake", .5, .02, .75, 0, 1.1); k.lathe([(0, 0), (.06, 0), (.075, .02), (.07, .2), (.062, .205), (.066, .02), (0, .015)], "BlueGlass", "#ffffff", 24, 40, -.5, 0, .75) if 0 else None; k.cyl(-.5, 0, .75, .97, .055, "Gloss", "#f4f1ea", 24, r1=.045)
    P.slab(tx - 2.2, tx + 2.2, ty - .95, ty + .95, 0, .8)
    for s in (-1, 0, 1):
        F.pendant(k, tx + s * 1.05, ty, 2.2, C0, .2, "#efe6d4", "globe" if s else "globe", (1., .82, .58))
    # craft corner
    with k.at(-.2, -9.4, 0):
        F.carpet(k, -1.5, 1.3, -1.4, 1.5, 0, SUN, "#f4efe2", r=1., b=.12) if 0 else F.roundrug(k, 0, 0, 1.35, 0, ("#f4efe2", SEA, "#f4efe2", SUN)); k.cyl(0, 0, .5, .54, .55, "Satin", "#f6f2e8", 48); [k.tube([(.4 * math.cos(a), .4 * math.sin(a), .02), (.3 * math.cos(a), .3 * math.sin(a), .5)], .02, "Wood", OAK, 10) for a in (.6, 2.2, 3.8, 5.4)]
        for i, (a, c) in enumerate(((.2, RED), (1.9, SEA), (3.5, SUN), (5., GREEN))):
            x, y = .86 * math.cos(a), .86 * math.sin(a); k.cyl(x, y, .28, .32, .17, "Satin", c, 28); [k.tube([(x + .12 * math.cos(b), y + .12 * math.sin(b), .018), (x + .08 * math.cos(b), y + .08 * math.sin(b), .28)], .013, "Wood", OAK, 8) for b in (0, 2.1, 4.2)]
        for i, (n, a, r) in enumerate((("draw1", .4, .28), ("draw5", 2.4, .25), ("draw3", 4.3, .26))):
            flatdraw(k, n, r * math.cos(a), r * math.sin(a), .541 + i * .0008, a + PI / 2)
        for i in range(12):
            a = i * 2.39; r = .1 + .03 * (i % 4); k.rod((r * math.cos(a), r * math.sin(a), .552), (r * math.cos(a) + .07 * math.cos(a * 3), r * math.sin(a) + .07 * math.sin(a * 3), .552), .005, "Plain", F.BOOKS[i % 12], 7)
        k.cyl(.0, .0, .54, .63, .04, "Satin", ORANGE, 20); [k.rod((.015 * math.cos(i), .015 * math.sin(i), .56), (.04 * math.cos(i), .04 * math.sin(i), .71), .005, "Plain", F.BOOKS[i + 2], 7) for i in range(7)]
    P.slab(-.75, .35, -9.95, -8.85, 0, .55)
    with k.at(x0, -9.5, 1.75, E_):                                                        # pinboard with drawings
        k.box(0, .02, -1.5, 1.5, -.75, .75, "Fabric", "#c9a06a", .003); k.boxes([(.012, 0, .77), (.012, 0, -.77), (.012, 1.52, 0), (.012, -1.52, 0)], [(.04, 3.08, .05), (.04, 3.08, .05), (.04, .05, 1.5), (.04, .05, 1.5)], "Wood", OAK, .005)
        for i, (n, y, z, r) in enumerate((("draw0", -1.05, .32, .05), ("draw4", -.3, .36, -.04), ("draw7", .48, .3, .03), ("draw2", 1.12, .36, -.06), ("draw6", -1.0, -.34, -.03), ("draw5", -.2, -.32, .05), ("draw3", .55, -.36, -.04), ("calendar", 1.2, -.3, .02))):
            with k.at(.022, y, z, roll=r):
                F.pic(k, n, .62 if n != "calendar" else .42); k.ball(.006, 0, .2, .012, mat="Gloss", col=F.BOOKS[i % 6], n=10, m=6)
    with k.at(x0, -11.35, 0, E_):                                                         # how tall is he: ruler
        k.cbox(.012, 0, 1.12, .022, .19, 1.06, "Wood", OAK, .004)
        with k.at(.024, 0, 1.1):
            F.pic(k, "ruler", .15, 1.0)
    put(k, "wall_clock", 11.3, -7.43, 2.6, N_, 1.3); F.framed(k, "art3", 11.3, -7.4, 1.6, N_, .9, col=OAK)
    for x, y, p, sc in ((12.2, -20.2, "pachira_aquatica_01_d", 1.1), (12.25, -8.3, "pachira_aquatica_01_c", 1.2), (.9, -7.95, "pachira_aquatica_01_d", 1.1)):
        F.plant(k, p, x, y, 0, .25, .45, sc, "#c9772e"); P.slab(x - .27, x + .27, y - .27, y + .27, 0, 1.2)
    S.spots(k, P, [(x, y) for x in (-.6, 2., 4.6, 7.2, 9.8) for y in (-18.4, -13., -9.2)], C0); P.lamp(3.4, -15.2, 2.9, 10., 130.); P.lamp(8.3, -11.2, 3.1, 10., 120.)
    F.rail(k, "y", 12.55, -20.1, -8., 4.3); [F.drape(k, "y", 12.55, a, b, .02, 4.28, "#e9e1d2", seed=i + 9) for i, (a, b) in enumerate(((-20.05, -19.4), (-15.6, -14.9), (-11.3, -10.6), (-8.75, -8.05)))]


def flatdraw(k, n, x, y, z, yaw, w=.3):
    u = F.rect(n); h = w * u[5] / u[4]
    with k.at(x, y, z, yaw):
        k._push("Pics", [(h / 2, -w / 2, 0), (h / 2, w / 2, 0), (-h / 2, w / 2, 0), (-h / 2, -w / 2, 0)], np.broadcast_to((0, 0, 1.), (4, 3)), [(u[2], u[1]), (u[0], u[1]), (u[0], u[3]), (u[2], u[3])], (1., 1., 1.), [(0, 1, 2, 3)], None)


def plate(k, x, y, z, col):
    k.lathe([(0, .004), (.08, .004), (.125, .018), (.13, .016), (.085, -.0), (0, 0)][::-1], "Gloss", "#fbfaf6", 36, 60, x, y, z); k.tube([(x + .122 * math.cos(a), y + .122 * math.sin(a), z + .018) for a in np.linspace(0, math.tau, 37)[:-1]], .003, "Gloss", col, 5, closed=True)
    s = -1 if y > 0 else 1; k.lathe([(0, 0), (.03, 0), (.036, .09), (.033, .09), (.028, .006), (0, .006)], "Gloss", col, 20, 40, x + .2, y + s * .12, z)


def toaster(k, x, y, z):
    k.cushion(x, y, z + .1, .18, .3, .18, "Gloss", RED, .05, .005); [k.cbox(x + s * .035, y, z + .192, .025, .2, .012, "Plain", "#15171a", .002) for s in (-1, 1)]; k.cbox(x + .1, y, z + .1, .015, .1, .03, "Metal", STEEL, .004)


def kettle(k, x, y, z):
    k.lathe([(0, 0), (.09, 0), (.1, .02), (.085, .16), (.06, .21), (0, .22)], "Metal", "#d5d9dc", 32, 40, x, y, z); k.tube(spline([(x - .06, y, z + .2), (x - .13, y, z + .18), (x - .13, y, z + .06), (x - .09, y, z + .03)], 4), .012, "Plain", "#15171a", 10); k.tube([(x + .08, y, z + .12), (x + .13, y, z + .19)], .018, "Metal", "#d5d9dc", 12, r1=.01); k.ball(x, y, z + .23, .014, mat="Plain", col="#15171a", n=10, m=6)


def fridge(k, x, y, w):
    """Big double-door fridge. The two upper doors are loose (samen.py): behind them are light, shelves and everything he likes."""
    d, h = .74, 2.15; e = d - .05; W = "#eef3f5"
    k.box(x, x + e, y - w / 2 + .01, y + w / 2 - .01, .05, .78, "Metal", "#85898c", .006); k.box(x, x + .7, y - w / 2 - .01, y + w / 2 + .01, h + .02, 2.9, "Wood", OAK, .004)
    for r in ((x, x + .05, y - w / 2 + .01, y + w / 2 - .01, .78, h), (x, x + e, y - w / 2 + .01, y - w / 2 + .05, .78, h), (x, x + e, y + w / 2 - .05, y + w / 2 - .01, .78, h), (x, x + e, y - w / 2 + .01, y + w / 2 - .01, h - .05, h)):
        k.box(*r, "Metal", "#85898c", .003)
    k.box(x + .05, x + .054, y - w / 2 + .05, y + w / 2 - .05, .78, h - .05, "Satin", W, 0); k.box(x + .05, x + e, y - w / 2 + .05, y - w / 2 + .054, .78, h - .05, "Satin", W, 0); k.box(x + .05, x + e, y + w / 2 - .054, y + w / 2 - .05, .78, h - .05, "Satin", W, 0); k.box(x + .05, x + e, y - w / 2 + .05, y + w / 2 - .05, .78, .785, "Satin", W, 0)
    k.box(x + .1, x + e - .1, y - .5, y + .5, h - .062, h - .05, "Strip", (.85, .95, 1.), .002)
    for z in (1.10, 1.42, 1.74):
        k.box(x + .06, x + e - .07, y - w / 2 + .055, y + w / 2 - .055, z - .012, z, "Satin", "#d5e6ec", .002); k.box(x + e - .075, x + e - .065, y - w / 2 + .055, y + w / 2 - .055, z - .014, z + .008, "Chrome", STEEL, .001)
    g = np.random.default_rng(12); cols = (RED, SUN, "#7ec24a", ORANGE, SEA, "#f4f4f0")
    for i in range(6):                                                              # yoghurt and juice
        k.lathe([(0, 0), (.036, 0), (.044, .10), (.046, .102), (.046, .108), (0, .110)], "Satin", cols[i], 18, 40, x + .45, y - .60 + i * .1, 1.74)
    for i in range(4):
        k.lathe([(0, 0), (.04, 0), (.04, .17), (.017, .22), (.017, .25), (0, .25)], "Gloss", ("#ffb52e", "#f4f4f0", "#e0392c", "#7ec24a")[i], 18, 40, x + .46, y + .12 + i * .13, 1.74)
    put(k, "strawberry_chocolate_cake", x + .40, y - .38, 1.42, 0, 1.15); k.cyl(x + .40, y - .38, 1.421, 1.428, .16, "Gloss", "#fbfbf7", 28)
    for i in range(3):
        put(k, "lemon", x + .42 + .07 * (i % 2), y + .18 + i * .09, 1.42, i * 1.3, 1.1); put(k, "food_apple_01_01", x + .46, y + .46 + i * .075, 1.42, i, .95)
    k.box(x + .22, x + .52, y - .62, y - .30, 1.10, 1.19, "Satin", "#f2c230", .01); [k.cyl(x + .29 + .07 * (i % 3), y - .57 + .08 * (i // 3), 1.19, 1.194, .012, "Plain", "#c9961c", 10) for i in range(9)]      # cheese
    k.ball(x + .40, y + .02, 1.21, .11, mat="Satin", col="#4f9a3c", n=22, m=14); k.boxes([(x + .42, y + .30 + i * .12, 1.15) for i in range(3)], [(.2, .09, .1)], "Satin", "#ffffff", .008)
    for i in range(8):                                                              # carrots and tomatoes at the bottom
        k.ball(x + .34 + .09 * (i % 3), y - .55 + .11 * (i // 3), .83, .042, mat="Gloss", col=RED, n=14, m=8) if i < 5 else k.tube([(x + .25, y + .05 + i * .06, .81), (x + .5, y + .05 + i * .06, .815)], .024, "Satin", ORANGE, 10, r1=.006)
    c = "#cdd2d5"
    for i in range(2):
        z = .08 + i * .345; k.box(x + d - .045, x + d, y - w / 2 + .008, y + w / 2 - .008, z, z + .34, "Metal", c, .012); k.tube([(x + d + .045, y - .5, z + .28), (x + d + .045, y + .5, z + .28)], .013, "Metal", "#8f9498", 12); [k.rod((x + d, y + q, z + .28), (x + d + .045, y + q, z + .28), .009, "Metal", "#8f9498", 8) for q in (-.46, .46)]



# ==================================================================== game room
def game(P):
    k = P.mesh("Game", True); x0, x1, y0, y1 = -1., 12.8, 7.4, 20.7
    S.boards(k, -1.15, 12.93, 7.1, 20.7, 0., "x", .22, 2.2, "#7f5d43", up=True, gap=.003, th=.02, var=.15, b=.0015); k.plane(-1.15, 12.93, 7.1, 20.7, -.004, "Plain", "#2a1e16"); F.trim(k, x0, 12.7, y0, y1, 0, C0, {"N": [(-.2, 2.6), (4.2, 10.6)], "W": [(9.2, 18.8)], "E": None})
    NV = "#26334d"
    k.box(-1., 12.7, 20.66, 20.7, .12, C0 - .08, "Plaster", NV, 0)                       # dark wall with neon behind the cabinets
    for i in range(22):
        x = -.7 + i * .62; k.box(x, x + .03, 20.64, 20.67, .12, 1.15, "Satin", "#33456a", .004)
    k.box(-1., 12.7, 20.63, 20.67, 1.15, 1.2, "Satin", "#33456a", .006)
    cab = (("#22204a", "#ff5ad1"), ("#0e2350", "#4fd8ff"), ("#0f5a40", "#7dffb8"), ("#c9571c", "#ffd23a"))
    for i in range(4):
        with k.at(1.5 + i * 1.08, 20.2, 0, N_):
            F.arcade(k, i, *cab[i])
    with k.at(.1, 19.85, 0, N_):
        F.pinball(k)
    for i in (0, 2):
        with k.at(1.5 + i * 1.08 + .1, 19.2, 0, N_ + .3 * (1 - i)):
            F.stool(k, .56, (RED, SUN)[i // 2])
    P.slab(1.1, 5.15, 19.75, 20.7, 0, 1.9); P.slab(-.3, .5, 19.1, 20.7, 0, 1.7); P.nook("arcade", 3.1, 18.55, 0, 90, 1.8)
    neon_game(k, 3.2, 20.62, 2.95)
    # race seat
    with k.at(8.9, 18.3, 0, S_):
        F.racesim(k)
    F.carpet(k, 7.5, 10.3, 17.2, 20.3, 0, "#2b2f36", "#c8342b", r=.06, b=.08); k.box(8.1, 9.7, 20.58, 20.66, 2.3, 3.3, "Satin", "#15171a", .01) if 0 else None
    F.framed(k, "poster7", 11.6, 20.64, 2.05, N_, None, 1.3, col="#15171a", mount=0); F.framed(k, "poster6", 7.0, 20.64, 2.05, N_, None, 1.3, col="#15171a", mount=0); F.framed(k, "poster4", 8.9, 20.64, 2.9, N_, None, 1.2, col="#15171a", mount=0) if 0 else None
    P.slab(8.35, 9.45, 17.65, 19.65, 0, 1.); P.slab(7.9, 9.9, 19.2, 19.7, 0, 1.5); P.nook("racestoel", 8.9, 16.9, 0, 90, 1.7)
    put(k, "old_tyre", 11.6, 20.35, 0, S_, 1.05); put(k, "old_tyre", 11.05, 20.35, 0, S_, 1.05); put(k, "old_tyre", 11.32, 20.35, .52, S_, 1.05); P.slab(10.7, 11.95, 20.1, 20.7, 0, 1.1)
    # tables in the middle
    with k.at(2.6, 14.4, 0, 0):
        F.footballtable(k, loose=True)
    with k.at(7.4, 14.2, 0, 0):
        samen.table(k)
    F.carpet(k, .9, 4.3, 13.2, 15.6, 0, "#3f7f55", "#f4efe2", r=.05, b=.08); P.slab(1.85, 3.35, 13.75, 15.05, 0, 1.); P.slab(6.2, 8.6, 13.55, 14.85, 0, .85); P.nook("tafelvoetbal", 2.6, 16.1, 0, -90, 1.6); P.nook("airhockey", 5.4, 14.2, 0, 0, 1.6); P.nook("airhockey", 9.4, 14.2, 0, 180, 1.6); P.slab(4.42, 4.98, 12.32, 12.88, 0, 1.); P.nook("bliep", 4.7, 13.6, 0, -90, 1.1)
    F.pendant(k, 2.6, 14.4, 2.35, C0, .34, GREEN, "dome"); F.pendant(k, 7.4, 14.2, 2.45, C0, .34, "#c8342b", "dome")
    # juice bar against the back of the aquarium
    [k.box(*r, "Plaster", NV, .003) for r in ((4.2, 4.38, 7.4, 8.4, 0, C0), (10.42, 10.6, 7.4, 8.4, 0, C0), (4.38, 10.42, 8.28, 8.4, 0, C0))]; k.box(4.6, 10.2, 8.4, 8.5, .1, .9, "Satin", "#1b2436", .0)
    with k.at(0, 8.4, 0, S_):
        for i in range(5):
            with k.at(0, -5.16 - i * 1.12, 0):
                F.cabinet(k, 1.1, .92, .46, 2, "#e8a03a", "Satin", hc="#fff6df")
        k.box(0, .5, -10.2, -4.6, .92, .96, "Marble", "#f3efe7", .006)
        for z in (1.75, 2.35):
            k.box(0, .24, -10.0, -4.8, z, z + .04, "Wood", OAK, .006); k.box(.02, .05, -9.95, -4.85, z - .012, z - .001, "Strip", (1., .62, .3), .002)
        g = np.random.default_rng(8)
        for j, z in enumerate((1.79, 2.39)):
            for i in range(17):
                y = -9.8 + i * .3; c = ((1., .45, .1), (.95, .15, .12), (.4, .75, .2), (.98, .78, .15), (.65, .25, .7), (.2, .6, .9))[int(g.integers(6))]
                if (i + j) % 5 == 4:
                    put(k, ("potted_plant_04", "lemon", "food_apple_01_01", "wooden_bowl_02")[(i + j) % 4], .13, y, z, i, 1.2)
                else:                                                                  # juice in bottles and jars
                    h = g.uniform(.16, .26); k.lathe([(0, 0), (.04, 0), (.045, .01), (.045, h * .6), (.018, h * .82), (.018, h), (0, h)], "Gloss", c, 18, 40, .13, y, z); k.cyl(.13, y, z + h, z + h + .02, .021, "Wood", OAK, 12, b=.002)
        kettle(k, .26, -5.0, .96); blender(k, .26, -6.2, .96); popcorn(k, .26, -9.5, .96); put(k, "bananas_bunch", .26, -7., .96, 1., 1.2); put(k, "wooden_bowl_02", .26, -7.6, .96, 0, 2.2); [put(k, "food_apple_01_01", .26 + .06 * math.cos(i * 2), -7.6 + .06 * math.sin(i * 2), 1.04, i, .9) for i in range(4)]
    cx0, cx1, cy0 = 5.2, 9.6, 10.7
    k.box(cx0, cx1, cy0, cy0 + .5, 0, 1.02, "Satin", "#1b2436", .006); S.slats(k, "x", cy0 + .5, 1, cx0, cx1, .08, 1.0, .08, .05, .03, "#e8a03a", "#1b2436"); k.box(cx0 - .06, cx1 + .06, cy0 - .06, cy0 + .72, 1.02, 1.08, "Marble", "#f3efe7", .01); k.box(cx0, cx1, cy0 + .66, cy0 + .69, 1.0, 1.018, "Strip", (1., .62, .3), .002); k.box(cx0 - .02, cx1 + .02, cy0 + .48, cy0 + .54, 0, .08, "Metal", STEEL, .006)
    for i in range(4):
        with k.at(cx0 + .6 + i * 1.07, cy0 + 1., 0, N_ - .1 * (-1) ** i):
            F.stool(k, .74, (SEA, ORANGE, RED, SUN)[i])
        if i % 2 == 0:
            glass_drink(k, cx0 + .6 + i * 1.07, cy0 + .4, 1.08, (1., .45, .1) if i else (.95, .2, .3))
    put(k, "strawberry_chocolate_cake", 8.0, cy0 + .3, 1.1, 0, 1.2); k.cyl(8., cy0 + .3, 1.08, 1.1, .17, "Gloss", "#fbfbf7", 32); P.slab(cx0, cx1, cy0, cy0 + .72, 0, 1.08); P.slab(cx0 + .3, cx1 - .3, cy0 + .72, cy0 + 1.25, 0, .8); P.slab(4.6, 10.2, 8.4, 8.9, 0, .96)
    for i in range(3):
        F.pendant(k, cx0 + .9 + i * 1.3, cy0 + .3, 2.3, C0, .13, (ORANGE, SEA, SUN)[i], "globe", ((1., .55, .2), (.35, .75, 1.), (1., .8, .3))[i])
    # lounge corner by the patio window
    F.roundrug(k, .7, 11., 1.5, 0, (SEA, "#f4efe2", ORANGE, "#f4efe2")); F.beanbag(k, .0, 10.2, .02, .9, .5, ORANGE, 2); F.beanbag(k, .35, 11.9, .02, -.7, .5, "#7b5aa8", 3); F.beanbag(k, 1.6, 10.4, .02, 2.4, .46, GREEN, 4); k.cyl(.95, 11.1, .3, .34, .34, "Satin", "#f6f2e8", 40); k.cyl(.95, 11.1, .018, .3, .05, "Metal", "#2a2d30", 16); F.book(k, "book7", .85, 11.05, .34, 1.); F.book(k, "book3", 1.1, 11.2, .34, 2.)
    for box in ((-.5, .5, 9.75, 10.7), (-.1, .8, 11.45, 12.35), (1.15, 2.05, 9.95, 10.85)):
        P.slab(*box, 0, .5); P.soft(*box, .5, "pouf")
    put(k, "dartboard", -1., 8.35, 1.6, E_, 1.4); put(k, "boombox", .2, 8.1, -50, 0, 1) if 0 else None; F.framed(k, "sign_game", 1.2, 7.4, 3.35, S_, .95, mount=0, fw=.02, col="#15171a")
    for x, y in ((12.2, 20.1), (12.2, 8.3)):
        F.plant(k, "pachira_aquatica_01_d", x, y, 0, .26, .46, 1.1, "#e8a03a"); P.slab(x - .27, x + .27, y - .27, y + .27, 0, 1.2)
    with k.at(11.2, 11.4, 0, W_ + .5):                                                    # drum kit for the neighbours
        drums(k)
    P.slab(10.55, 12., 10.7, 12.2, 0, .8); P.nook("drumstel", 10.9, 13.2, 0, -70, 1.6)
    for a in (("x", 7.9, -.4, 12.), ("x", 20.2, -.4, 12.), ("y", -.5, 8., 20.1), ("y", 12.2, 8., 20.1)):  # coloured light line on the ceiling
        k.ax(a[0], a[2], a[3], a[1] - .02, a[1] + .02, C0 - .02, C0, "Neon", "#7a5cff" if a[0] == "x" else "#4fd8ff", .002)
    S.spots(k, P, [(x, y) for x in (1., 5., 9., 11.6) for y in (9.8, 12.6, 16.6)], C0); P.lamp(5., 13.8, 3.6, 12., 150., (1., .78, .6))


def neon_game(k, x, y, z):
    """A neon rocket with stars."""
    with k.at(x, y, z, N_):
        rk = [(0, -.55, 0), (0, -.1, .26), (0, .32, .2), (0, .5, 0), (0, .32, -.2), (0, -.1, -.26)]
        k.tube(spline([(.02, -.6 + .0, -.18), (.02, -.6, .18), (.02, .1, .24), (.02, .55, .0), (.02, .1, -.24)], 8, True), .013, "Neon", "#ff5ad1", 8, closed=True); k.tube([(.02, .12 + .1 * math.cos(a), .1 * math.sin(a)) for a in np.linspace(0, math.tau, 21)[:-1]], .011, "Neon", "#4fd8ff", 8, closed=True)
        for s in (-1, 1):
            k.tube(spline([(.02, -.35, s * .2), (.02, -.72, s * .42), (.02, -.6, s * .18)], 6), .012, "Neon", "#4fd8ff", 8)
        for i, s in enumerate((-.1, 0, .1)):
            k.tube([(.02, -.66, s), (.02, -.95 + .12 * abs(i - 1), s * 1.3)], .012, "Neon", "#ffb03a", 8)
        for a, b, r in ((.95, .3, .13), (-1.25, .35, .1), (1.25, -.2, .09), (-1.35, -.25, .13)):
            p = [(0.02, a + (r if i % 2 == 0 else r * .42) * math.sin(math.tau * i / 10), b + (r if i % 2 == 0 else r * .42) * math.cos(math.tau * i / 10)) for i in range(10)]; k.tube(p, .009, "Neon", "#ffd23a", 7, closed=True)


def blender(k, x, y, z):
    k.lathe([(0, 0), (.08, 0), (.085, .02), (.06, .11), (0, .12)], "Gloss", RED, 24, 40, x, y, z); k.lathe([(.045, .12), (.06, .16), (.075, .34), (0, .34)], "Gloss", (.95, .35, .45), 24, 40, x, y, z); k.cyl(x, y, z + .34, z + .37, .072, "Plain", "#15171a", 24)


def glass_drink(k, x, y, z, c):
    k.lathe([(0, 0), (.028, 0), (.036, .11), (0, .11)], "Gloss", c, 20, 40, x, y, z); k.lathe([(.037, .1), (.039, .135), (.037, .135)], "Gloss", "#e9f2f4", 20, 40, x, y, z); k.tube([(x, y, z + .05), (x + .03, y + .01, z + .19), (x + .06, y + .015, z + .2)], .0035, "Gloss", RED, 7)


def popcorn(k, x, y, z):
    k.box(x - .2, x + .2, y - .22, y + .22, z, z + .14, "Gloss", RED, .01); k.box(x - .2, x + .2, y - .22, y + .22, z + .52, z + .62, "Gloss", RED, .01); [k.box(x + a * .19 - .01, x + a * .19 + .01, y + b * .21 - .01, y + b * .21 + .01, z + .14, z + .52, "Metal", BRASS, .002) for a in (-1, 1) for b in (-1, 1)]; g = np.random.default_rng(3)
    for i in range(130):
        k.ball(x + g.uniform(-.17, .17), y + g.uniform(-.19, .19), z + .15 + g.uniform(0, .13), g.uniform(.012, .02), mat="Plain", col=("#fff6dc", "#ffe9a8")[i % 2], n=6, m=4)
    k.box(x - .15, x + .15, y - .17, y + .17, z + .5, z + .515, "Lamp", WARMLAMP, .002); [k.cbox(x + .202, y + q, z + .57, .004, .05, .1, "Gloss", "#fbfbf7", .001) for q in (-.16, -.05, .06, .17)]


def drums(k):
    def drum(x, y, z, r, h, c=RED, pitch=0., roll=0.):
        with k.at(x, y, z, 0, pitch, roll):
            k.lathe([(r, 0), (r, h)], "Gloss", c, 32); k.lathe([(0, h + .004), (r - .01, h + .004)][::-1], "Plain", "#f6f3ea", 32); k.lathe([(r - .01, .0), (0, .0)], "Plain", "#f6f3ea", 32); [k.lathe([(r + .001, q), (r + .012, q + .004), (r + .012, q + .02), (r + .001, q + .024)], "Chrome", STEEL, 32) for q in (0, h - .02)]
    drum(.22, 0, .28, .28, .4, pitch=-PI / 2) if 0 else None
    with k.at(.38, 0, .28, 0, pitch=-PI / 2):
        k.lathe([(0, -.2), (.28, -.2), (.28, .2), (0, .2)], "Gloss", RED, 40, 30); [k.lathe([(.281, q), (.295, q + .005), (.295, q + .03), (.281, q + .035)], "Chrome", STEEL, 40) for q in (-.2, .165)]; k.lathe([(0, .203), (.262, .203)][::-1], "Plain", "#f6f3ea", 40)
    with k.at(.585, 0, .28):
        F.pic(k, "seven", .3, .3, 0., part=(.12, .12, .88, .88)) if 0 else F.upright(k, 0, [(0, 0), (.001, 0), (.001, .001)], .001, "Plain", RED) if 0 else None
    drum(.28, -.2, .62, .15, .18, pitch=-.3); drum(.28, .2, .62, .16, .2, pitch=-.3); drum(-.3, .48, .3, .2, .28); drum(-.2, -.45, .45, .18, .13)
    for y, z, r in ((-.62, .95, .2), (.62, 1.05, .22)):
        k.rod((.15, y, 0), (.15, y, z), .01, "Chrome", STEEL); [k.rod((.15, y, .25), (.15 + .25 * math.cos(a), y + .25 * math.sin(a), 0), .008, "Chrome", STEEL) for a in (0, 2.1, 4.2)]
    k.cyl(-.72, 0, .42, .48, .16, "Leather", "#15171a", 28); k.cyl(-.72, 0, 0, .42, .02, "Chrome", STEEL); [k.rod((-.72, 0, .2), (-.72 + .2 * math.cos(a), .2 * math.sin(a), 0), .009, "Chrome", STEEL) for a in (0, 2.1, 4.2)]


# ==================================================================== garage
def garage(P):
    k = P.mesh("Garage", True); x0, x1, y0, y1 = -12.7, -2.7, -22.7, -7.7
    S.tiles(k, -12.97, x1, y0, y1, 0., 2.5, 2.5, "Epoxy", "#9da3a6", .002, .03, .03, b=.001, bed="#70757a"); F.trim(k, x0, x1, y0, y1, 0, 0, {"W": None, "S": [(-10.55, -8.25)]}, cove=False, col="#c8342b")
    for i, b in enumerate(S.BAYS):                                                      # bays
        for s in (-1, 1):
            k.box(x0 + .3, x1 - 1.9, b + s * 2.0 - .05, b + s * 2.0 + .05, -.001, .0025, "Plain", "#f2b933", 0)
        k.box(x1 - 2., x1 - 1.9, b - 1.95, b + 1.95, -.001, .0025, "Plain", "#f2b933", 0)
        with k.at(x1 - 2.8, b, .004, 0):
            for q in range(4):
                pass
            number(k, i + 1)
        for q in range(7):
            k.cbox(x0 + .35 + .0, b - 1.8 + q * .6, .002, .35, .3, .003, "Plain", "#1b1d20" if q % 2 else "#f2b933", 0)
        P.slab(x1 - 1.55, x1 - 1.35, b - .9, b + .9, 0, .12) if 0 else None
        k.cbox(x1 - 1.95, b, .06, .16, 1.7, .12, "Plain", "#1b1d20", .03); [k.cbox(x1 - 1.95, b - .7 + q * .35, .06, .164, .12, .122, "Plain", "#f2b933", .03) for q in range(5)]
    # hexagons of light on the ceiling
    R = 1.0; h = C0 - .1; lit = set()
    for i in range(6):
        for j in range(9):
            cx, cy = x0 + 1.1 + i * 1.5 * R, y0 + 1. + j * math.sqrt(3) * R + (i % 2) * math.sqrt(3) / 2 * R
            if cx > x1 - .9 or cy > y1 - .8 or (math.hypot(cx - S.POLE[0], cy - S.POLE[1]) < 1.6):
                continue
            for q in range(6):
                a, b = math.tau * q / 6, math.tau * (q + 1) / 6; A, B = (cx + R * math.cos(a), cy + R * math.sin(a)), (cx + R * math.cos(b), cy + R * math.sin(b)); key = tuple(sorted((tuple(np.round(A, 1)), tuple(np.round(B, 1)))))
                if key in lit:
                    continue
                lit.add(key); L = R * .9; k.cbox((A[0] + B[0]) / 2, (A[1] + B[1]) / 2, h, L, .04, .03, "Strip", (.9, .96, 1.), .004, yaw=math.atan2(B[1] - A[1], B[0] - A[0]))
    # tool wall on the east side
    with k.at(x1, -15.2, 0, W_):
        k.box(0, .02, -5.2, 5.2, .95, 2.65, "Metal", "#3b4046", .003); C = [(.022, -5.1 + i * .1, 1. + j * .1) for i in range(103) for j in range(17)]; k.boxes(C, [(.004, .028, .028)], "Plain", "#15171a", 0) if 0 else None
        for a, b, c, dr in ((-5.2, -4.0, RED, 5), (-3.98, -2.78, RED, 5), (-2.76, -.96, "#22272b", 0), (-.94, .86, "#22272b", 0), (.88, 2.08, RED, 5), (2.1, 3.9, "#22272b", 0), (3.92, 5.2, RED, 6)):
            with k.at(0, (a + b) / 2, 0):
                F.cabinet(k, b - a, .88, .62, 2 if dr == 0 else 1, c, "Gloss", drawers=dr, hc=STEEL)
        k.box(0, .66, -5.22, 5.22, .88, .93, "Wood", OAK, .008, rnd=True); k.box(.0, .05, -5.2, 5.2, 2.65, 2.7, "Metal", "#8f9498", .006); k.box(.03, .09, -5.1, 5.1, 2.6, 2.63, "Strip", (.92, .97, 1.), .002)
        tools(k); put(k, "Drill_01", .35, -1.4, .93, .5, 1.2); put(k, "metal_tool_chest", .33, 1.45, .93, 0, .9); put(k, "boombox", .2, 4.5, .93, .0, .9)
        with k.at(.03, 0, 3.25):
            k.box(0, .03, -.95, .95, -.3, .3, "Satin", "#15171a", .008)
            with k.at(.032, 0, 0):
                F.pic(k, "sign_garage", 1.8, .56, 0, "PicsGlow")
        F.framed(k, "poster2", .0, -4.1, 3.4, 0, None, 1.1, col="#15171a", mount=0); F.framed(k, "poster0", 0, 4.1, 3.4, 0, None, 1.1, col="#15171a", mount=0); F.framed(k, "poster5", 0, -2.6, 3.4, 0, None, 1.1, col="#15171a", mount=0); F.framed(k, "poster8", 0, 2.6, 3.4, 0, None, 1.1, col="#15171a", mount=0)
    P.slab(x1 - .7, x1, -20.45, -9.95, 0, 1.2); P.nook("garage", -4.6, -12.7, 0, 0, 2.)
    # tyres, bicycle, cart
    for i in range(4):
        with k.at(-11. + i * .36, -22.45, 1.9, S_ if 0 else 0.):
            put(k, "old_tyre", 0, 0, -.3, 0, 1.05)
    k.rod((-11.4, -22.45, 1.62), (-9.6, -22.45, 1.62), .02, "Metal", STEEL); [k.rod((x, -22.7, 1.62), (x, -22.4, 1.62), .02, "Metal", STEEL) for x in (-11.35, -9.65)]
    with k.at(-6.6, -22.2, 0, .12):
        F.bike(k)
    with k.at(-4.9, -22.15, 0, -.1):
        F.bike(k, .28, RED)
    put(k, "tool_cart", -3.4, -8.6, 0, N_); P.slab(-4.1, -2.75, -9., -8.2, 0, 1.); P.slab(-7.4, -4.1, -22.7, -21.9, 0, .9); F.framed(k, "plate", -5.4, -7.7, 1.8, N_, .8, mount=0, fw=.012, col="#15171a"); F.framed(k, "poster6", -7.0, -7.7, 2.0, N_, None, 1.3, col="#15171a", mount=0); F.framed(k, "poster9", -3.6, -7.7, 2.1, N_, None, 1.2, col="#15171a", mount=0); put(k, "wall_clock", -11.6, -7.73, 2.6, N_, 1.5)
    # the fire pole
    x, y = S.POLE; k.cyl(x, y, 0, Z1 + 3.6, .055, "Chrome", "#e4d3a0", 24); k.cyl(x, y, 0, .06, .16, "Chrome", "#e4d3a0", 28); k.cyl(x, y, .0, .09, .75, "Plush", RED, 48, b=.04); k.lathe([(.75, .092), (.5, .094), (.5, .093)], "Plush", "#f4efe2", 48, x=x, y=y); k.lathe([(.55, C0 - .01), (.62, C0 - .01), (.64, C0 - .03), (.64, C0 + .02)], "Metal", STEEL, 48, x=x, y=y)
    P.lamp(-7.6, -15.2, 3.9, 13., 190., (.92, .96, 1.))


def number(k, n):
    """Painted number on the floor, readable for who drives in (looking to +x)."""
    S7 = {1: "bc", 2: "abged", 3: "abgcd"}; g = dict(a=(.5, 0, 1), b=(.25, .5, 0), c=(-.25, .5, 0), d=(-.5, 0, 1), e=(-.25, -.5, 0), f=(.25, -.5, 0), g=(0, 0, 1)); h, w, t = 1.1, .6, .13
    for q in S7[n]:
        a, b, hz = g[q]; k.cbox(a * h, b * w, 0, t if hz else h * .5 - t, w + t if hz else t, .004, "Plain", "#f4f4f0", 0)


def tools(k):
    """Shiny tools on the pegboard; local frame of the wall."""
    g = np.random.default_rng(5); z = 1.72
    for i in range(9):                                                                  # spanners, big to small
        s = 1 - i * .075; y = -4.9 + i * .16; k.cbox(.04, y, z, .012, .022 * s, .34 * s, "Chrome", STEEL, .004); k.tube([(.04, y + .026 * s * math.cos(a), z + .18 * s + .026 * s * math.sin(a)) for a in np.linspace(-.9, PI + .9, 14)], .009 * s, "Chrome", STEEL, 8); k.tube([(.04, y + .022 * s * math.cos(a), z - .18 * s + .022 * s * math.sin(a)) for a in np.linspace(0, math.tau, 17)[:-1]], .008 * s, "Chrome", STEEL, 8, closed=True)
    for i in range(8):                                                                  # screwdrivers
        y = -3.1 + i * .12; c = (RED, SUN, SEA, GREEN)[i % 4]; k.cyl(.05, y, z + .02, z + .13, .016, "Gloss", c, 14); k.rod((.05, y, z + .02), (.05, y, z - .14 + .01 * i), .004, "Chrome", STEEL, 8)
    for i in range(3):                                                                  # hammers
        y = -1.8 + i * .28; k.cbox(.05, y, z - .06, .022, .026, .32, "Wood", OAK, .008); k.cbox(.05, y, z + .11, .035, .13, .04, "Chrome", STEEL, .008)
    for i in range(2):                                                                  # saws
        y = -.6 + i * .62
        with k.at(.04, y, z):
            k.plate([(-.22, .05), (.2, -.02), (.2, -.05), (-.22, -.06)], .004, "Chrome", STEEL, 0, 0); k.plate([(-.36, .07), (-.2, .07), (-.2, -.08), (-.33, -.1)], .022, "Wood", (OAK, RED)[i], 0, .004)
    for i in range(5):                                                                  # rings of sockets
        k.tube([(.045, 1.1 + i * .26 + (.1 - .012 * i) * math.cos(a), z + (.1 - .012 * i) * math.sin(a)) for a in np.linspace(0, math.tau, 29)[:-1]], .013, "Chrome", STEEL, 10, closed=True)
    for i in range(6):                                                                  # pliers
        y = 2.7 + i * .2; [k.tube([(.045, y, z + .06), (.045, y + s * .03, z - .02), (.045, y + s * .02, z - .16)], .009, "Gloss", (RED, SEA, SUN)[i % 3], 8) for s in (-1, 1)]; k.cbox(.045, y, z + .1, .014, .035, .09, "Chrome", STEEL, .005)
    k.tube([(.07 + .02 * math.sin(i * .8), 4.4 + .22 * math.cos(i * .42), z - .05 + .22 * math.sin(i * .42)) for i in range(62)], .014, "Gloss", ORANGE, 8)                     # rolled hose
    k.box(.02, .24, -4.95, 4.95, 2.26, 2.285, "Metal", "#8f9498", .004)                             # bins with screws and bits
    for i in range(26):
        c = (RED, SUN, SEA, "#e9e4d9")[(i * 7) % 4]; y = -4.75 + i * .38
        if i in (6, 7, 15, 16):
            continue
        k.boxes([(.05, y, 2.37), (.13, y - .15, 2.35), (.13, y + .15, 2.35), (.14, y, 2.293), (.222, y, 2.335)], [(.012, .31, .17), (.17, .012, .13), (.17, .012, .13), (.17, .3, .012), (.012, .31, .09)], "Gloss", c, .003)
    for i, (y, p_) in enumerate(((-2.35, "toy_Tractor"), (1.15, "toy_Kever"))):
        put(k, p_, .13, y, 2.285, PI / 2, .085)
    for i, c in enumerate((RED, SUN, SEA, "#f4f4f4", GREEN, ORANGE, NAVY)):                     # spray cans and polish
        y = -.5 + i * .13; k.cyl(.2, y, .93, 1.12, .032, "Gloss", c, 18); k.cyl(.2, y, 1.12, 1.15, .014, "Plain", "#f4f4f4", 10)
