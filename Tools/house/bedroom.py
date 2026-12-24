"""His bedroom on the first floor, the best room of the house: x 1.6..14.7, y 7.4..22.7."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, spline, minus
from plan import *
import shell as S
import furniture as F
import toys as T
import kamer
import samen

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
NIGHT_ = "#1d3557"


def starprism(k, x, y, z, R, a, col=(.78, 1., .62)):
    """Glow star on the ceiling, seen from below."""
    p = [((R if i % 2 == 0 else R * .45) * math.cos(a + math.tau * i / 10), (R if i % 2 == 0 else R * .45) * math.sin(a + math.tau * i / 10)) for i in range(10)]
    for i in range(10):
        q, r = p[i], p[(i + 1) % 10]; k._push("Stars", [(x, y, z - .012), (x + q[0], y + q[1], z - .001), (x + r[0], y + r[1], z - .001)], np.broadcast_to((0, 0, -1.), (3, 3)), np.zeros((3, 2)), lin(col), None, [(0, 1, 2)], None)


def build(P):
    k = P.mesh("Bedroom", True); t = P.mesh("Toys", True); z = Z1; x0, x1, y0, y1 = 1.6, 14.72, 7.4, 22.7
    S.boards(k, x0 - .2, x1, y0, y1, z - .02, "x", .2, 2.6, "#d3b48c", var=.1); k.box(1.75, 4.05, 7.1, 7.4, z - .03, z, "Wood", "#c9a77c", .002)
    F.trim(k, x0, x1, y0, y1, z, C1, {"N": [(1.75, 4.05)], "W": [(9.5, 11.8), (17.45, 19.75)], "E": None}, cove=True)
    mural(k, x0)
    # the bed
    with k.at(3.06, 14.6, z):
        F.carbed(k)
    P.slab(1.65, 4.4, 13.8, 15.4, z, z + .62); P.soft(1.65, 4.4, 13.8, 15.4, z + .62, "bed"); P.nook("bed", 3.3, 13.0, z, 90, 1.5); T.teddy(t, 2.55, 14.35, z + .6, .15, .44)
    for y in (13.35,):
        k.lathe([(0, 0), (.2, 0), (.215, .02), (.2, .44), (0, .44)], "Satin", "#f4efe2", 36, 40, 1.98, y, z); k.lathe([(0, 0), (.24, 0), (.24, .03), (0, .03)], "Wood", OAK, 36, 40, 1.98, y, z + .44); put(t, "alarm_clock_01", 1.96, y + .08, z + .47, .2, 1.1); F.book(t, "book7", 2.0, y - .1, z + .47, .3, .15)
    P.slab(1.65, 2.2, 13.1, 13.6, z, z + .6)
    with k.at(2.1, 16.25, z):
        F.rocketlamp(k, 1.45)
    P.slab(1.75, 2.45, 15.95, 16.6, z, z + 1.2); P.nook("raketlamp", 3.05, 16.27, z, 180, 1.15)
    # the rug with the town, and the cars that drive there
    a = (5.6, 11.0, 12.25, 16.15); k.prism(rounded(a[0] - .07, a[1] + .07, a[2] - .07, a[3] + .07, .1), z, z + .014, "Plush", NIGHT_, b=.006, bottom=False); k.plane(a[0], a[1], a[2], a[3], z + .0155, "RoadRug", uv=(0, 0, 1, 1))
    for n, x, y, yaw, L in (("LaFerrari", 6.6, 12.95, 0., .25), ("Politie", 7.55, 13.0, .05, .23), ("Brandweer", 9.3, 14.15, PI / 2, .42), ("Schoolbus", 8.1, 15.45, PI, .44), ("Mini", 6.35, 14.5, -1.4, .2), ("RedBullF1", 10.2, 12.95, .3, .28), ("Tractor", 10.35, 15.35, 2.4, .22), ("MonsterTruck", 5.05, 12.1, -.7, .36), ("Ambulance", 7.35, 14.35, PI / 2, .3)):
        T.toy(t, n, x, y, z + .017, L, yaw, n in ("LaFerrari", "Brandweer", "Politie"))
    P.nook("speelgoed", 8.3, 14.2, z, 0, 1.7); put(t, "dirty_football", 11.6, 16.9, z, 0, 1.)
    F.beanbag(k, 11.9, 13.2, z, PI + .3, .5, RED, 3); P.slab(11.5, 12.3, 12.8, 13.6, z, z + .5); P.soft(11.5, 12.3, 12.8, 13.6, z + .5, "pouf")
    P.nook("naambord3", x0 + .095, 14.6, 8.22, 0, 2.)
    kamer.build(P, k); samen.build(P); north(P, k, t, y0, z); south(P, k, t, y1, z); east(P, k, t, x1, z); sky(P, k, t, z)
    P.lamp(8.3, 13.6, 7.7, 12., 130.); P.lamp(5.4, 19.2, 8.3, 9., 70.)


def mural(k, x):
    """Painted wall behind the bed: hills, the sun and a race track that runs up the wall."""
    a0, a1, z = 11.93, 17.3, Z1; top = C1 - .075
    with k.at(x, 0, 0):
        k.plate([(a0, z), (a1, z), (a1, top), (a0, top)], .004, "Plaster", "#27517e", .004, .0); ys = np.linspace(a0, a1, 40)
        for i, (f, c) in enumerate(((lambda y: 7.25 + .55 * np.sin(y * 1.25 + .6) + .22 * np.sin(y * 2.9), "#3d6f9e"), (lambda y: 6.7 + .42 * np.sin(y * 1.1 + 2.6) + .18 * np.sin(y * 2.3 + 1.), "#6fa3c4"), (lambda y: 6.15 + .28 * np.sin(y * 1.5 + 4.2), "#a9cdd9"))):
            k.plate([(a0, z + .12)] + [(a1, z + .12)] + [(y, float(f(y))) for y in ys[::-1]], .002, "Plaster", c, .006 + i * .0022, .0)
        p = spline([(a0 + .02, 5.5), (12.7, 5.62), (13.5, 6.0), (14.6, 6.75), (15.7, 7.0), (16.35, 6.55), (16.15, 5.85), (16.45, 5.4), (a1 - .02, 5.3)], 8); p = np.array(p, float); d = np.gradient(p, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; n = np.stack([-d[:, 1], d[:, 0]], 1); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        def band(lo, hi, i0, i1, xx, col):
            A, B = p[i0:i1 + 1] + n[i0:i1 + 1] * lo, p[i0:i1 + 1] + n[i0:i1 + 1] * hi; A[:, 0] = np.clip(A[:, 0], a0, a1); B[:, 0] = np.clip(B[:, 0], a0, a1); q = np.stack([np.column_stack([np.full(len(A), xx), A]), np.column_stack([np.full(len(B), xx), B])]); k.grid(q, np.broadcast_to((1., 0, 0), q.shape), q[..., 1:], "Plaster", col)
        m = len(p) - 1; band(-.27, .27, 0, m, .0145, "#ffffff"); band(-.22, .22, 0, m, .0155, "#3b4148")
        for i in range(0, m, 2):
            band(-.27, -.22, i, i + 1, .0158, RED); band(.22, .27, i, i + 1, .0158, RED)
            if i % 4 == 0:
                band(-.015, .015, i, i + 2, .0162, "#f6f4ee")
        k.plate(circle(16.35, 8.5, .42, 48), .004, "Plaster", SUN, .006, .001); k.tube([(.02, 16.35 + .47 * math.cos(a), 8.5 + .47 * math.sin(a)) for a in np.linspace(0, math.tau, 49)[:-1]], .012, "Lamp", (1., .75, .35), 8, closed=True)
        for a, b in ((a0, a0 + .05), (a1 - .05, a1)):
            k.box(0, .03, a, b, z, top, "Wood", "#c9a77c", .004)
        # the board for his name, lit from behind
        k.box(.02, .04, 13.3, 15.9, 7.84, 8.6, "Strip", WARMLAMP, .004); k.box(.035, .085, 13.35, 15.85, 7.82, 8.62, "Wood", WALNUT, .012)
        for q in (13.42, 15.78):
            for h in (7.9, 8.54):
                k.ball(.086, q, h, .012, mat="Metal", col=BRASS, n=10, m=6)


def north(P, k, t, y, z):
    """Garage wall: lit shelves with his cars, the loop track, a cork board and his height."""
    with k.at(0, y, z, S_), t.at(0, y, z, S_):                                   # local +y is west here
        k.box(0, .03, -9.75, -4.55, .95, 2.72, "Wood", "#c9a77c", .006)
        for i in range(3):
            h = 1.05 + i * .55; k.box(.03, .3, -9.7, -4.6, h, h + .035, "Wood", OAK, .006, rnd=True); k.box(.032, .05, -9.65, -4.65, h + .035, h + .05, "Strip", (1., .86, .66), .002)
        names = (("Aventador", "Chiron", "McLarenP1", "Porsche911", "LaFerrari"), ("Kever", "GKlasse", "Raptor", "Rally", "Mini"), ("Scania", "Politie", "Ambulance", "Kart", "Brandweer"))
        for i, row in enumerate(names):
            for j, n in enumerate(row):
                T.toy(t, n, .17, -9.2 + j * 1.02, 1.085 + i * .55, (.5, .46, .52)[i] if n != "Kart" else .34, PI / 2 + (.16 if (i + j) % 2 else -.12), i == 0)
    P.slab(4.5, 9.8, y, y + .32, z + .9, z + 2.8); T.looptrack(t, 5.2, y + .62, z); T.toy(t, "Porsche911", 5.35, y + .62, z + .965, .17, .05); T.toy(t, "Kart", 8.75, y + .78, z + .06, .15); P.slab(5.1, 9.5, y, y + .85, z, z + .5)
    F.framed(k, "ruler", 4.3, y, z + 1.1, S_, .15, 1.0, fw=.02, mount=0, col=OAK)
    k.box(9.95, 11.55, y, y + .025, z + 1.05, z + 2.15, "Wood", OAK, .006); k.box(10.0, 11.5, y + .02, y + .03, z + 1.1, z + 2.1, "Rock", "#c79a63", .002)
    for n, a, b, w, r in (("draw0", 10.3, 1.82, .42, .05), ("draw3", 10.82, 1.8, .42, -.06), ("draw5", 11.25, 1.86, .36, .04), ("trip11", 10.26, 1.4, .4, -.05), ("trip2", 10.74, 1.36, .4, .04), ("calendar", 11.26, 1.4, .3, 0.)):
        with k.at(a, y + .034, z + b, S_, roll=r):
            w_, h_ = F.pic(k, n, w); k.ball(.004, 0, h_ / 2 - .02, .011, mat="Gloss", col=T.BRIGHT[int(a * 10) % 5], n=10, m=6)
    T.tipi(k, 12.85, 9.15, z, 2.2, 1.0, 2.6); P.slab(12.3, 13.7, 8.1, 9.6, z, z + 2.)


def flags(k, a, b, sag, n):
    """Bunting between two points."""
    a, b = np.array(a, float), np.array(b, float); q = [a + (b - a) * u + (0, 0, -sag * 4 * u * (1 - u)) for u in np.linspace(0, 1, n * 2 + 1)]; k.tube(q, .006, "Fabric", "#f4efe2", 5)
    for i in range(n):
        p, r = q[i * 2], q[i * 2 + 2]; m = (p + r) / 2; d = (r - p) * .42; pts = [m - d, m + d, m + (0, 0, -.24)]
        for s in (1, -1):
            k._push("Fabric", np.array(pts) + (0, s * .0015, 0), np.broadcast_to((0., s, 0.), (3, 3)), [(0, 0), (.2, 0), (.1, .24)], lin(T.BRIGHT[i % 6]), None, [(0, 1, 2)], None)


def fill(k, t, cells, what, d=.3):
    """Put things in the cells of a shelf: a name of a filler per cell."""
    for (a, b, z), w in zip(cells, what):
        m, L = (a + b) / 2, b - a
        if w is None:
            continue
        if w[0] == "books":
            F.books(k, a, a + L * (w[1] if len(w) > 1 else .8), z, .25, d * .75, d * .55, int(z * 90 + a * 7)); rest = a + L * (w[1] if len(w) > 1 else .8)
            if len(w) > 2 and w[2] == "globe":
                T.globe(t, d * .5, (rest + b) / 2, z, .1)
            elif len(w) > 2 and w[2] == "blocks":
                T.blocks(t, d * .5, (rest + b) / 2, z, .055, 2, 5) if 0 else None
        elif w[0] == "bin":
            T.bin_(k, m, z, L * .88, d * .86, .2, w[1])
        elif w[0] == "toy":
            T.toy(t, w[1], d * .52, m + (w[4] if len(w) > 4 else 0), z, w[2], w[3] if len(w) > 3 else PI / 2)
        elif w[0] == "games":
            T.games(k, m, z, L * .75, d * .8, 4, int(abs(m) * 10) + 1, d * .5)
        elif w[0] == "prop":
            put(t, w[1], d * .5, m, z, w[3] if len(w) > 3 else 0, w[2])
        elif w[0] == "robot":
            T.robot(t, d * .5, m, z, 0, w[1])
        elif w[0] == "teddy":
            T.teddy(t, d * .42, m, z, 0, w[1], w[2])
        elif w[0] == "pics":
            for q, n in enumerate(w[1:]):
                F.book(k, n, d * .5 + q * .03, a + L * (q + .5) / (len(w) - 1), z, 0, min(.2, L * .4), flat=False)


def south(P, k, t, y, z):
    """Window wall: homework desk, low toy shelves, two tall ones."""
    S.lining(k, "x", y - .001, y + .3, 5., 12., z + .9, 2.5, "#f4f1ea", .08) if 0 else None
    k.box(4.92, 12.08, y - .12, y + .12, z + .84, z + .9, "Wood", OAK, .008)
    for r in ((4.9, 5., .9, 3.5), (12., 12.1, .9, 3.5), (4.9, 12.1, 3.4, 3.5)):
        k.box(r[0], r[1], y - .02, y + .01, z + r[2], z + r[3], "Satin", "#f4f1ea", .005)
    for a in (5., 7.35, 9.7):                                                     # striped blinds, half up
        for i in range(8):
            k.box(a + .02 + i * .285, a + .02 + (i + 1) * .285, y + .02, y + .026, z + 2.88, z + 3.36, "Fabric", NAVY if i % 2 else "#f1ede2", 0)
        k.cyl(0, 0, 0, .001, .001, "Plain", "#000", 4) if 0 else k.rod((a + .02, y + .023, z + 2.88), (a + 2.3, y + .023, z + 2.88), .013, "Wood", OAK, 10); k.rod((a + .02, y + .023, z + 3.37), (a + 2.3, y + .023, z + 3.37), .03, "Fabric", "#f1ede2", 14)
    with k.at(6.35, y, z, N_), t.at(6.35, y, z, N_):                                                        # desk; local +y is east
        k.box(0.02, .74, -1.2, 1.2, .64, .68, "Wood", OAK, .01)
        with k.at(.06, .82, 0):
            F.cabinet(k, .7, .63, .6, 1, "#f2b933", "Satin", plinth=.05, drawers=3, handle="knob", hc="#ffffff")
        for x in (.08, .68):
            k.tube([(x, -1.1, 0), (x, -1.1, .64)], .022, "Metal", "#2a2d30", 12)
        put(t, "classic_laptop", .3, .1, .68, 0, .62); put(t, "desk_lamp_arm_01", .2, -.9, .68, .5, .62); F.book(k, "book2", .42, -.48, .68, .25, .17); F.flatpic(k, "draw6", .22, .56, .55, 1.0, .683)
        for x, yy, c in ((.2, .52, RED), (.24, .56, SUN), (.17, .57, SEA), (.22, .6, GREEN)):
            k.rod((x, yy, .69), (x + .012, yy + .01, .9), .0045, "Satin", c, 6)
        k.lathe([(.04, 0), (.045, .1), (.04, .1), (.036, .01), (0, .01)], "Satin", "#f4efe2", 20, 40, .21, .56, .68); T.blocks(t, .3, -.2, .68, .05, 3) if 0 else None
    with k.at(6.25, y - 1.15, z, S_ - .2):
        F.chair(k, RED, OAK)
    P.slab(5.1, 7.6, y - .78, y, z, z + .72); P.slab(6., 6.5, y - 1.4, y - .9, z, z + .6)
    with k.at(9.8, y, z, N_), t.at(9.8, y, z, N_):                                                          # low shelves: w 4.0
        c = F.shelving(k, 4.0, .82, .4, 5, 2, "Satin", "#f4f1ea", "#cfe0e6", plinth=.06)
        fill(k, t, c, [("bin", RED), ("toy", "Schoolbus", .55, PI / 2), ("bin", SUN), ("games",), ("bin", SEA), ("toy", "Tractor", .36, .5), ("bin", GREEN), ("toy", "Scania", .5, PI / 2 - .2), ("bin", ORANGE), ("robot", .27)], .4)
        k.box(0, .42, -2.02, 2.02, .82, .85, "Wood", OAK, .006, rnd=True); T.blocks(t, .22, -1.55, .85, .085, 2); T.globe(t, .22, -.95, .85, .16); T.toy(t, "AW139", .22, -.15, .85, .62, PI / 2 + .3); T.robot(t, .22, .62, .85, .2, .42); F.plant(t, "calathea_orbifolia_01_c", .22, 1.2, .85, .1, .16, .9, SEA); T.toy(t, "MonsterTruck", .22, 1.72, .85, .4, .9)
    P.slab(7.8, 11.8, y - .42, y, z, z + .85)
    with k.at(3.35, y, z, N_), t.at(3.35, y, z, N_):                                                         # tall, books and boats
        c = F.shelving(k, 2.9, 2.75, .38, 4, 6, "Satin", "#f4f1ea", "#31567f", light=True); B = ("books", .95)
        fill(k, t, c, [("bin", SUN), ("bin", SEA), ("bin", RED), ("bin", GREEN), B, ("games",), ("books", .6), ("toy", "Quad", .3, .6), ("books", .7), ("toy", "Waverunner", .42, PI / 2), B, ("pics", "book2", "book5"), ("toy", "Ecureuil", .55, PI / 2), B, ("robot", .27), ("books", .8), B, ("toy", "Kever", .4, PI / 2 + .3), ("pics", "book7", "book3"), B, ("prop", "carved_wooden_elephant", 1.8, 0.), ("books", .7), ("toy", "Rally", .4, PI / 2 - .3), ("games",)], .38)
        for a, n, L in ((-.85, "Tecnomar", .9), (.55, "SeaRay", .95)):
            T.toy(t, n, .2, a, 2.75, L, PI / 2)
    P.slab(1.9, 4.8, y - .4, y, z, z + 2.9)
    with k.at(13.35, y, z, N_), t.at(13.35, y, z, N_):
        c = F.shelving(k, 2.3, 2.2, .38, 3, 5, "Satin", "#f4f1ea", "#31567f", light=True)
        fill(k, t, c, [("bin", RED), ("bin", SUN), ("bin", SEA), ("books", .9), ("toy", "Aventador", .5, PI / 2 + .2), ("books", .6), ("teddy", .3, "#8a5a3a"), ("books", .9), ("toy", "Cessna172", .3, .5), ("games",), ("pics", "book0", "book6"), ("books", .8), ("books", .7), ("toy", "Boeing747", .3, .3), ("robot", .25)], .38)
        put(t, "ship_pinnace", .2, .0, 2.2, PI / 2, .9 / 39.8)
    P.slab(12.2, 14.5, y - .4, y, z, z + 2.3)


def east(P, k, t, x, z):
    """The glass side: window seat, telescope, curtains, a star map."""
    k.box(x - .72, x - .02, 11.0, 14.4, z, z + .4, "Wood", OAK, .01)
    for i in range(4):
        a = 11.03 + i * .8425; k.box(x - .742, x - .72, a, a + .83, z + .06, z + .37, "Satin", "#f4f1ea", .006); k.box(x - .755, x - .742, a + .3, a + .53, z + .3, z + .315, "Metal", BRASS, .003)
    k.cushion(x - .37, 12.7, z + .46, .7, 3.36, .13, "Fabric", SEA, .05, .015, piping=shade(SEA, .6))
    for y, c, a in ((11.35, SUN, .6), (11.85, "#f4efe2", .2), (13.95, ORANGE, -.5), (13.5, NAVY, -.2)):
        F.pillow(k, x - .24, y, z + .74, .42, c, PI + a, 1.2)
    T.teddy(t, x - .45, 12.6, z + .53, PI, .46, "#d9c3a0"); F.book(t, "book4", x - .5, 13.1, z + .53, 2.6, .19); P.slab(x - .74, x + .1, 11., 14.4, z, z + .55); P.nook("kussens", 13.35, 12.55, z, 0, 1.5)
    with k.at(13.75, 16.4, z, -.1):
        F.telescope(k, 1.12, .22)
    P.slab(13.45, 14.1, 16.1, 16.7, z, z + 1.2); P.nook("telescoop", 12.9, 16.4, z, 0, 1.4); F.roundrug(k, 13.4, 16.4, 1.05, z, [NIGHT_, "#2f5fa8", "#f2b933", NIGHT_])
    zr = C1 - .12
    F.rail(k, "y", x - .28, 7.6, 22.5, zr, "#c9a35a", .016)
    for i, (a, b) in enumerate(((7.62, 8.3), (10.15, 10.9), (14.5, 15.35), (17.5, 18.3), (21.35, 22.3))):
        F.drape(k, "y", x - .28, a, b, z + .02, zr - .02, NIGHT_ if i % 1 == 0 else SEA, seed=i + 3, amp=.06)
        for q in np.arange(a + .08, b, .15):
            k.tube([(x - .28 + .022 * math.cos(u), q, zr + .022 * math.sin(u)) for u in np.linspace(0, math.tau, 13)[:-1]], .003, "Metal", BRASS, 5, closed=True)


def sky(P, k, t, z):
    """Dark blue ceiling with glow stars, a moon, the planets and aeroplanes."""
    zc = C1 - .15; R = (3.4, 13.2, 9.2, 20.8); k.prism(rounded(*R, .6, 10), zc, zc + .06, "Plaster", "#16294a", b=.01); k.prism(rounded(R[0] + .15, R[1] - .15, R[2] + .15, R[3] - .15, .5, 10), zc + .06, C1 + .001, "Plaster", "#f4f1ea", top=False, bottom=False)
    k.tube([(x, y, zc + .085) for x, y in rounded(R[0] + .06, R[1] - .06, R[2] + .06, R[3] - .06, .55, 10)], .018, "Strip", (.55, .75, 1.), 8, closed=True)
    g = np.random.default_rng(11)
    for i in range(230):
        x, y = g.uniform(R[0] + .25, R[1] - .25), g.uniform(R[2] + .25, R[3] - .25)
        if math.hypot(x - 11.2, y - 11.2) > .8:
            starprism(k, x, y, zc, g.choice([.03, .045, .07], p=[.6, .28, .12]), g.uniform(0, 6))
    for pts in (((5., 17.6), (5.7, 17.9), (6.3, 17.6), (6.9, 17.75), (7.2, 18.3), (7.95, 18.2), (7.8, 17.55), (6.9, 17.75)), ((10.6, 17.2), (11.1, 17.9), (11.5, 17.3), (12.1, 17.9), (12.5, 17.1)), ((5.2, 10.6), (5.9, 10.2), (6.4, 10.8), (6.0, 11.5), (5.2, 11.3), (5.2, 10.6))):          # plough, w and a crown
        for a, b in zip(pts, pts[1:]):
            k.cbox((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, zc - .001, math.hypot(b[0] - a[0], b[1] - a[1]) - .16, .008, .003, "Stars", (.5, .75, 1.), 0, yaw=math.atan2(b[1] - a[1], b[0] - a[0]))
        for a in pts:
            starprism(k, a[0], a[1], zc, .085, 1., (.85, 1., .7))
    m = [(11.2 + .5 * math.cos(a), 11.2 + .5 * math.sin(a)) for a in np.linspace(.6, 5.1, 26)] + [(11.2 + .16 + .42 * math.cos(a), 11.2 - .08 + .42 * math.sin(a)) for a in np.linspace(4.75, .95, 22)]; k.prism(m, zc - .012, zc, "Stars", (1., .95, .6), top=False)
    T.orrery(k, 8.3, 14.2, 7.95, zc)
    for n, x, y, h, L, yaw, pit, rol in (("Boeing747", 5.4, 18.0, 7.75, 1.7, -.5, .08, .12), ("Cessna172", 12.0, 18.9, 7.7, .95, 2.5, .1, -.2), ("AW139", 5.2, 11.0, 7.75, 1.15, .7, -.08, 0.), ("Gulfstream", 11.2, 10.9, 7.95, 1.15, 3.6, .1, .22)):
        import kit
        m = kit.prop("toy_" + n); s = L / m.size[0]; put(t, "toy_" + n, x, y, h, yaw, s, pitch=pit, roll=rol)
        with k.at(x, y, h, yaw):
            for q in (-.22, .22):
                k.rod((q * L, 0, m.size[2] * s * .5), (q * L * .3, 0, zc - h), .0018, "Plain", "#dfe3e6", 4)
