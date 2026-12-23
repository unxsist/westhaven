"""The secret room behind the book wall: x -12.3..-5.6, y -20.9..-7.7 on the first floor."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, spline, minus
from plan import *
import shell as S
import furniture as F
import ground as G
import toys as T
import upstairs as U

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
BLUE = (.05, .34, 1.); ICE = (.2, .68, 1.)
X0, X1, Y0, Y1 = -12.3, -5.6, -20.9, -7.7


def rock(k, axis, n, sg, a0, a1, z0, z1, col="#59636e", depth=.3, seed=1, step=.16, edge0=0., edge1=0.):
    """Rough cave wall: facets that lean into the room."""
    g = np.random.default_rng(seed); na, nz = max(2, round((a1 - a0) / step)), max(2, round((z1 - z0) / step)); A, Z = np.meshgrid(np.linspace(a0, a1, na + 1), np.linspace(z0, z1, nz + 1)); H = np.zeros_like(A)
    pts = g.uniform((a0 - .5, z0 - .5), (a1 + .5, z1 + .5), (max(4, int((a1 - a0) * (z1 - z0) * 1.1)), 2)); hh = g.uniform(.25, 1., len(pts)); sl = g.normal(0, .35, (len(pts), 2))
    D = np.hypot(A[..., None] - pts[:, 0], (Z[..., None] - pts[:, 1]) * .8); i = D.argmin(-1); H = hh[i] + sl[i, 0] * (A - pts[i, 0]) + sl[i, 1] * (Z - pts[i, 1]); s = np.sort(D, -1); H = np.clip(H, .12, 1.15) * np.clip((s[..., 1] - s[..., 0]) / .16, .35, 1.)
    H = np.maximum(.035, depth * H + g.normal(0, .008, H.shape)); P = np.stack([A, np.full_like(A, n) + sg * H, Z] if axis == "x" else [np.full_like(A, n) + sg * H, A, Z], -1)
    N = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0)); ax = 1 if axis == "x" else 0; N *= np.sign(N[..., ax:ax + 1]) * sg; N /= np.linalg.norm(N, axis=-1)[..., None]; c = np.array(lin(col)) * (.7 + .5 * (H / depth))[..., None]
    k.grid(P, N, np.stack([A, Z], -1), "Rock", np.clip(c, 0, 1))


def screen(k, name, x, z, w, h=None, tilt=0., y=Y0 + .34, yaw=S_, part=None):
    with k.at(x, y, z, yaw, pitch=tilt):
        a, b = F.pic(k, name, w, h, .0, "PicsGlow", part=part); k.box(-.07, -.004, -a / 2 - .035, a / 2 + .035, -b / 2 - .035, b / 2 + .035, "Plain", "#0c0e11", .01); k.boxes([(0, 0, b / 2 + .018), (0, 0, -b / 2 - .018), (0, a / 2 + .018, 0), (0, -a / 2 - .018, 0)], [(.02, a + .07, .035), (.02, a + .07, .035), (.02, .035, b), (.02, .035, b)], "Metal", "#262b31", .004)


def build(P):
    k = P.mesh("Cave", True); g = P.mesh("GlassIn", True); z = Z1; c = S.POLE; hole = (c[0] - .6, c[0] + .6, c[1] - .6, c[1] + .6)
    # floor: dark plates with lines of light that lead to the screens
    S.tiles(k, X0, X1, Y0, Y1, z, 1.12, 1.1, "Epoxy", "#39424c", .012, .03, .12, b=.004, bed="#10161c", holes=[hole]); S.holed(k, *hole, *c, .56, z - .03, z, "Metal", "#8d959c")
    for r, m, col in ((.6, "Neon", BLUE), (.68, "Plain", SUN), (.62, "Plain", "#14171b")):
        k.lathe([(r, z + .004), (r + (.05 if m == "Neon" else .12), z + .004)][::-1], m, col, 56, x=c[0], y=c[1]) if r != .68 else None
    for i in range(16):
        a = math.tau * i / 16; k.cbox(c[0] + .8 * math.cos(a), c[1] + .8 * math.sin(a), z + .004, .12, .14, .004, "Plain", SUN if i % 2 else "#14171b", 0, yaw=a)
    k.lathe([(.56, z + .006), (.56, C0 - .01)], "Chrome", "#b8c0c6", 48, x=c[0], y=c[1])
    for pts in (((-9.2, -7.9), (-9.2, -11.4)), ((-9.2, -15.1), (-9.2, -16.4)), ((-7.3, -13.3), (-7.3, -19.5)), ((-11.5, -13.3), (-11.5, -19.5))):
        (a, b), (u, v) = pts; k.box(min(a, u) - .025, max(a, u) + .025, min(b, v), max(b, v), z - .002, z + .003, "Neon", BLUE, 0)
    k.tube([(-9.2 + 1.9 * math.cos(a), -13.3 + 1.9 * math.sin(a), z - .01) for a in np.linspace(0, math.tau, 61)[:-1]], .016, "Neon", BLUE, 6, closed=True)
    # walls
    for r in minus((Y0, Y1, z, C1), []):
        rock(k, "y", X0, 1, *r, depth=.26, seed=2); rock(k, "y", X1, -1, *r, depth=.2, seed=3)
    for i, r in enumerate(minus((X0, X1, z, C1), [(-10.55, -7.85, z, z + 3.05)])):
        rock(k, "x", Y1, -1, *r, depth=.22, seed=5 + i)
    k.box(X0, X1, Y0, Y0 + .04, z, C1, "Metal", "#1c2229", .004)
    for r in ((-10.56, -10.4, z, z + 3.06), (-8., -7.84, z, z + 3.06), (-10.4, -8., z + 2.9, z + 3.06)):
        k.box(r[0], r[1], Y1 - .3, Y1 + .005, r[2], r[3], "Metal", "#39424c", .012)
    for x in (-10.42, -7.98):
        k.box(x - .012, x + .012, Y1 - .305, Y1 - .29, z + .1, z + 2.9, "Neon", BLUE, .002)
    # ceiling: dark, with hexagons of light
    k.box(X0, X1, Y0, Y1, C1 - .06, C1 - .001, "Satin", "#12161c", 0)
    R = .95
    for i, (a, b, lit) in enumerate(((-9.2, -13.3, 1), (-9.2, -13.3 - R * 1.76, 1), (-9.2, -13.3 + R * 1.76, 1), (-9.2 + R * 1.53, -13.3 - R * .88, 1), (-9.2 - R * 1.53, -13.3 + R * .88, 1), (-9.2 + R * 1.53, -13.3 + R * .88, 0), (-9.2 - R * 1.53, -13.3 - R * .88, 0))):
        p = [(a + (R - .04) * math.cos(math.tau * q / 6), b + (R - .04) * math.sin(math.tau * q / 6), C1 - .09) for q in range(6)]; k.tube(p, .022, "Neon" if lit else "Metal", ICE if lit else "#39424c", 6, closed=True)
    for x in (-11.9, -6.1):
        k.tube([(x, Y0 + .1, C1 - .2), (x, Y1 - .3, C1 - .2)], .05, "Metal", "#4a545d", 10); k.tube([(x + .14, Y0 + .1, C1 - .16), (x + .14, Y1 - .3, C1 - .16)], .03, "Satin", "#c8342b", 8)
    screens(P, k, z); capsules(P, k, g, z); west(P, k, z); table(P, k, g, z); chest(P, k, z)
    P.lamp(-9., -13.4, 8.5, 12., 170., (.34, .62, 1.)); P.nook("geheim", -9.2, -11.1, z, -90, 2.2)
    P.glide("brandpaal", [(c[0], c[1], z), (c[0], c[1], 3.5), (c[0], c[1], 1.9), (c[0], c[1], .15)], 4., False)


def screens(P, k, z):
    xm = -8.95
    screen(k, "cavemap", xm, z + 2.3, 2.5); screen(k, "radar", xm + 1.98, z + 2.35, 1.2); screen(k, "graph", xm - 2.02, z + 2.75, 1.3); screen(k, "ready", xm - 2.02, z + 1.8, 1.3); screen(k, "plan", xm + 2.95, z + 2.3, .62, .84) if 0 else None
    for i, n in enumerate((0, 9, 16, 21, 24, 13)):
        screen(k, "trip%d" % n, X0 + .72 + i * 1.05, z + 3.72, .92, None, .12, Y0 + .26)
    k.box(xm - 2.9, xm + 2.9, Y0 + .04, Y0 + .2, z + 1.2, z + 3.4, "Metal", "#2a3139", .02); k.box(xm - 2.9, xm + 2.9, Y0 + .18, Y0 + .21, z + 1.16, z + 1.19, "Neon", BLUE, .003)
    # console with sloping panels, three wings
    for q, x, y, yaw in ((0, xm, Y0 + .85, S_), (1, xm - 1.98, Y0 + .98, S_ - .32), (2, xm + 1.98, Y0 + .98, S_ + .32)):
        with k.at(x, y, z, yaw):
            F.upright(k, 0, [(-.42, 0), (.3, 0), (.3, .12), (.22, .2), (.22, .62), (.5, .72), (.5, .76), (.02, .98), (-.42, .98)], 2.0, "Metal", "#2d353e", .015); k.box(.222, .228, -.95, .95, .56, .575, "Neon", BLUE, .001); k.box(.29, .31, -.95, .95, .02, .035, "Neon", BLUE, .001)
            with k.at(.26, 0, .872, pitch=-math.atan2(.22, .48)):                                          # sloping top
                k.box(-.23, .23, -.95, .95, .0, .012, "Plain", "#0e1115", .003); gg = np.random.default_rng(q + 2); cols = [lin(v) for v in ("#ff5a3a", "#ffc93a", "#5cf29a", "#4fd8ff", "#ffffff", "#b58aff")]; C, K = [], []
                for i in range(4):
                    for j in range(26):
                        if abs(j - 12.5) < 4 or gg.uniform() < .25:
                            continue
                        C.append((-.16 + i * .065, -.88 + j * .0705, .016)); K.append(cols[int(gg.integers(6))])
                k.boxes(C, [(.036, .045, .012)], "Neon", np.array(K), .003)
                if q == 0:
                    k.cyl(0, 0, .01, .03, .11, "Plain", SUN, 32); k.cyl(0, 0, .03, .07, .08, "Gloss", "#e0281c", 32, b=.02)
                elif q == 1:
                    with k.at(0, 0, .016):
                        F.flatpic(k, "dials", -.13, .13, -.21, .21, 0, "PicsGlow") if 0 else k.lathe([(0, .001), (.15, .001)][::-1], "Neon", (.1, .5, .3), 32); [k.lathe([(r, .003), (r + .006, .003)][::-1], "Neon", (.4, 1., .6), 32) for r in (.05, .1, .144)]
                else:
                    for s in (-.12, .12):
                        k.cyl(0, s, .01, .03, .05, "Plain", "#20262c", 20); k.rod((0, s, .02), (.02, s, .15), .012, "Metal", STEEL, 8); k.ball(.02, s, .16, .026, mat="Gloss", col="#e0281c", n=12, m=8)
    P.slab(X0, X1, Y0, Y0 + 1.35, z, z + 1.)
    with k.at(-7.45, Y0 + 2.15, z, N_ + .5):                                                                 # the captain's chair
        k.cyl(0, 0, 0, .05, .3, "Metal", "#39424c", 36, b=.01); k.cyl(0, 0, .05, .3, .05, "Chrome", STEEL, 20); k.cushion(0, 0, .38, .52, .5, .14, "Leather", "#1b2027", .05, .015); k.cushion(-.25, 0, .78, .13, .5, .8, "Leather", "#1b2027", .055, .02, pitch=.14); k.cushion(-.2, 0, .74, .08, .22, .66, "Leather", "#2f7fa8", .035, .015, pitch=.14)
        for s in (-1, 1):
            k.cushion(.02, s * .3, .56, .4, .09, .07, "Leather", "#1b2027", .03, .006); k.rod((-.05, s * .3, .36), (-.05, s * .3, .54), .02, "Metal", STEEL, 10); k.box(.12, .2, s * .3 - .025, s * .3 + .025, .595, .602, "Neon", ICE, .001)


def capsules(P, k, g, z):
    """Three suits, just his size, in lit glass tubes along the east wall."""
    for i, (y, a, b) in enumerate(((-10.1, "#27406e", "#c8342b"), (-12.4, "#b3282a", "#f2b933"), (-14.7, "#1f6f5c", "#e8822e"))):
        x = X1 - .78; r = .52
        k.lathe([(0, 0), (r + .1, 0), (r + .1, .1), (r + .04, .14), (r - .03, .14), (r - .05, .12), (0, .12)], "Metal", "#39424c", 48, 30, x, y, z); k.lathe([(r - .06, .124), (r - .14, .124)], "Neon", ICE, 40, x=x, y=y, z=z); k.lathe([(0, 2.1), (r - .05, 2.1), (r + .04, 2.06), (r + .1, 2.12), (r + .1, 2.3), (r * .7, 2.42), (0, 2.42)], "Metal", "#39424c", 48, 30, x, y, z); k.lathe([(0, 2.095), (r * .6, 2.095)], "Lamp", (.75, .9, 1.), 32, x=x, y=y, z=z)
        k.lathe([(r + .105, .04), (r + .115, .05), (r + .105, .06)], "Neon", BLUE, 48, x=x, y=y, z=z)
        an = np.linspace(0, math.tau, 41); Q = np.array([[(x + r * math.cos(u), y + r * math.sin(u), h) for u in an] for h in (z + .14, z + 2.08)]); g.grid(Q, np.array([[(math.cos(u), math.sin(u), 0.) for u in an]] * 2), Q[..., :2], "Clear")
        for u in (PI * .25, PI * .75, -PI * .25, -PI * .75):
            k.rod((x + r * math.cos(u), y + r * math.sin(u), z + .12), (x + r * math.cos(u), y + r * math.sin(u), z + 2.1), .014, "Chrome", STEEL, 8)
        k.tube([(x, y, z + 2.4), (x, y, C1 - .25), (X1 - .1, y, C1 - .25)], .07, "Metal", "#4a545d", 12, smooth=3); U.hero(k, x - .02, y, z + .13, PI + (.25, 0., -.25)[i], a, b, s=1.28); P.slab(x - .5, x + .5, y - .5, y + .5, z, z + 2.4)


def west(P, k, z):
    """Computers, and the wall with gadgets."""
    gg = np.random.default_rng(4); cols = [lin(v) for v in ("#4fd8ff", "#5cf29a", "#ffc93a", "#ff5a3a")]
    for i in range(4):
        y = -8.75 - i * .86
        with k.at(X0 + .28, y, z):
            k.box(0, .62, -.42, .42, 0, 2.25, "Metal", "#20262d", .015); k.box(.62, .63, -.37, .37, .1, 2.17, "Plain", "#0c0f13", .003); C, K = [], []
            for j in range(13):
                h = .18 + j * .15; k.box(.63, .645, -.35, .35, h, h + .125, "Metal", "#2f3841", .004)
                for q in range(9):
                    if gg.uniform() < .62:
                        C.append((.647, -.3 + q * .052, h + .065)); K.append(cols[int(gg.choice(4, p=[.5, .3, .14, .06]))])
            k.boxes(C, [(.006, .026, .016)], "Neon", np.array(K), 0); k.box(.632, .65, .385, .4, .1, 2.17, "Neon", BLUE, .002)
    P.slab(X0, X0 + .95, -11.8, -8.3, z, z + 2.3)
    with k.at(X0 + .3, -14.6, z):                                                                             # gadgets, local +y is south
        k.box(0, .05, -1.9, 1.9, .95, 2.55, "Metal", "#262d35", .012); [k.tube([(.055, a, b) for a, b in ((-1.86, .99), (1.86, .99), (1.86, 2.51), (-1.86, 2.51))], .012, "Neon", BLUE, 6, closed=True)]
        k.box(0, .62, -1.95, 1.95, .8, .86, "Metal", "#4a545d", .012); [k.box(.03, .56, a - .03, a + .03, 0, .8, "Metal", "#262d35", .008) for a in (-1.85, -.6, .6, 1.85)]
        with k.at(.02, -1.22, 0):
            F.cabinet(k, 1.16, .78, .52, 1, "#2f7fa8", "Satin", drawers=4, plinth=.06, hc=STEEL)
        for a in (-1.35, -.75):                                                                                # throwing stars
            with k.at(.075, a, 2.12):
                k.plate(G.starpts(.2, .38, 4), .02, "Chrome", "#cfd6da", 0, .006); k.plate(circle(0, 0, .05, 20), .004, "Neon", ICE, .02, 0)
        k.tube([(.1, -.2 + .16 * math.cos(a), 2.1 + .16 * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], .028, "Fabric", "#d9a441", 8, closed=True); k.tube([(.12, -.2 + .12 * math.cos(a), 2.1 + .12 * math.sin(a)) for a in np.linspace(0, math.tau, 33)[:-1]], .024, "Fabric", "#c8943a", 8, closed=True)      # rope
        for s in (-1, 1):                                                                                      # jet pack
            k.lathe([(0, 0), (.06, .0), (.045, .06), (.1, .12), (.11, .5), (.07, .62), (0, .66)], "Gloss", RED, 24, 40, .18, .55 + s * .12, 1.55); k.lathe([(0, .0), (.05, -.04), (.065, -.1)], "Metal", STEEL, 20, 40, .18, .55 + s * .12, 1.55); k.lathe([(.112, .3), (.115, .32), (.112, .34)], "Metal", SUN, 24, x=.18, y=.55 + s * .12, z=1.55)
        k.box(.06, .16, .45, .65, 1.7, 2.1, "Metal", "#39424c", .01); k.cbox(.12, 1.3, 2.2, .06, .42, .16, "Gloss", "#15181c", .04); [k.cbox(.152, 1.3 + s * .1, 2.2, .01, .15, .1, "Neon", (.2, .9, .5), .03) for s in (-1, 1)]; [k.tube([(.1, 1.3 + s * .2, 2.2), (.07, 1.3 + s * .27, 2.1)], .012, "Fabric", "#15181c", 6) for s in (-1, 1)]
        for q, c in enumerate((SUN, RED)):                                                                     # walkie-talkies
            k.cbox(.12, 1.05 + q * .3, 1.68, .05, .11, .24, "Satin", c, .015); k.rod((.12, 1.02 + q * .3, 1.79), (.12, 1.02 + q * .3, 2.0), .008, "Plain", "#15181c", 8); k.box(.145, .15, 1.02 + q * .3, 1.08 + q * .3, 1.7, 1.76, "Neon", (.4, 1., .6), .001)
        k.rod((.12, -1.5, 1.5), (.12, -1.1, 1.5), .035, "Satin", "#15181c", 16); k.lathe([(0, 0), (.035, 0), (.06, .06), (.06, .1), (0, .09)], "Satin", "#15181c", 20) if 0 else None
        put(k, "binoculars", .3, -.35, .86, .3, 1.1); put(k, "Drill_01", .3, .15, .86, .4, 1.1); put(k, "Camera_01", .32, 1.6, .86, .2, 1.); T.robot(k, .3, 1.1, .86, 0, .4); k.rod((.1, -1.75, .9), (.1, -1.75, .9), .0, "Plain") if 0 else None
    P.slab(X0, X0 + .95, -16.6, -12.6, z, z + 2.4)
    with k.at(X0 + .34, -13.6 + .0, z + 3.35):                                                                 # the sign of the hero
        k.plate(circle(0, 0, .52, 56), .04, "Metal", "#262d35", 0, .01); k.tube([(.05, .52 * math.cos(a), .52 * math.sin(a)) for a in np.linspace(0, math.tau, 57)[:-1]], .022, "Neon", SUN, 8, closed=True)
        k.plate([(a * 5.6, b * 5.6) for a, b in ((-.012, .07), (.034, .07), (.01, .014), (.036, .014), (-.026, -.07), (-.006, -.01), (-.034, -.01))], .03, "Neon", (1., .78, .15), .045, 0)
    P.slab(X0, X0 + .3, Y0, Y1, z, z + 4.2); P.slab(X1 - .25, X1, Y0, Y1, z, z + 4.2)


def table(P, k, g, z):
    """Round table with a hologram of the earth."""
    x, y = -9.2, -13.3; r = .82
    k.lathe([(0, 0), (.5, 0), (.52, .04), (.34, .16), (.3, .5), (.42, .66), (r, .78), (r + .03, .82), (r, .86), (r - .1, .87), (r - .12, .85), (0, .85)], "Metal", "#39424c", 56, 34, x, y, z); k.lathe([(r - .12, .856), (0, .856)], "Neon", (.04, .2, .42), 48, x=x, y=y, z=z)
    for q in (.2, .42, .62):
        k.lathe([(q, .86), (q - .012, .86)], "Neon", ICE, 48, x=x, y=y, z=z)
    k.lathe([(r + .03, .8), (r + .042, .82), (r + .03, .84)], "Neon", BLUE, 56, x=x, y=y, z=z); cz = z + 1.4; R = .36
    for i in range(6):
        a = PI * i / 6; k.tube([(x + R * math.cos(t) * math.cos(a), y + R * math.cos(t) * math.sin(a), cz + R * math.sin(t)) for t in np.linspace(0, math.tau, 41)[:-1]], .0035, "Neon", ICE, 4, closed=True)
    for e in (-.9, -.45, 0, .45, .9):
        k.tube([(x + R * math.cos(e) * math.cos(t), y + R * math.cos(e) * math.sin(t), cz + R * math.sin(e)) for t in np.linspace(0, math.tau, 41)[:-1]], .0035, "Neon", ICE, 4, closed=True)
    gg = np.random.default_rng(9)
    for i in range(5):
        a, e = gg.uniform(0, 6.3), gg.uniform(-.8, .9); o = np.array([math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)]); k.ball(*(np.array([x, y, cz]) + o * R), .022, mat="Neon", col=(1., .4, .2), n=10, m=6)
    k.tube([(x + R * 1.35 * math.cos(t), y + R * 1.35 * math.sin(t) * .94, cz + R * .45 * math.sin(t)) for t in np.linspace(0, math.tau, 49)[:-1]], .004, "Neon", SUN, 5, closed=True); T.toy(k, "AW139", x + R * 1.35, y, cz - .02, .2, PI / 2)
    an = np.linspace(0, math.tau, 33); Q = np.array([[(x + q * math.cos(u), y + q * math.sin(u), h) for u in an] for q, h in ((.28, z + .87), (.45, z + 1.8))]); g.grid(Q, np.array([[(math.cos(u), math.sin(u), 0.) for u in an]] * 2), Q[..., :2], "Clear", "#7fc8ff")
    P.slab(x - .6, x + .6, y - .6, y + .6, z, z + .9)


def chest(P, k, z):
    """Treasure on a rock by the east wall."""
    x, y = -6.45, -17.4; g = np.random.default_rng(7); k.prism([(x + .75 * math.cos(a) * u, y + .95 * math.sin(a) * u) for a, u in zip(np.linspace(0, math.tau, 15)[:-1], g.uniform(.9, 1.08, 14))], z, z + .22, "Rock", "#6a747e", b=.04, bottom=False)
    with k.at(x + .05, y, z + .22, PI + .12):
        put(k, "treasure_chest", 0, 0, 0, 0, 1.12)
    for i in range(110):                                                                                        # coins that fell out
        a, r = g.uniform(PI * .5, PI * 1.5), abs(g.normal(0, .25)); px, py = x - .3 + r * math.cos(a) * 1.2, y + g.normal(0, .3); h = z + (.222 if math.hypot((px - x) / .75, (py - y) / .95) < .92 else .004)
        with k.at(px, py, h + g.uniform(0, .03), g.uniform(0, 6), pitch=g.uniform(-.35, .35) if i % 2 else 0):
            k.lathe([(0, .005), (.028, .005), (.03, .003), (.03, 0)], "Metal", "#e9b43c", 12, 40)
    for i, c in enumerate(("#e0281c", "#2f8fe0", "#2fb46a", "#b04fe0", "#e0281c")):
        with k.at(x - .42 + .05 * i, y - .42 + i * .2, z + .235, i):
            k.lathe([(0, 0), (.035, .03), (.03, .045), (.0, .045)], "Gloss", c, 6, 10)
    P.slab(x - .65, x + .75, y - .85, y + .85, z, z + .9)
    k.box(X1 - .3, X1 - .22, y - .9, y + .9, z + 2.35, z + 2.4, "Neon", (1., .72, .25), .01)
