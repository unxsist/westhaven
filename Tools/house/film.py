"""His own cinema, in what was the guest room: x 2.6..10.25, y -20.9..-7.7 on the first floor. Red velvet, gold, stars overhead,
a screen as wide as the room behind curtains that open, a chair with a star for him, and a popcorn cart that pops."""
import math
import numpy as np
from kit import lin, mix, shade, circle, rounded, put
from plan import *
import shell as S
import furniture as F
import ground as G

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
X0, X1, Y0, Y1 = 2.6, 10.25, -20.9, -7.7
CX, SY, SW, SH, SZ = 6.42, -20.30, 6.0, 2.53, Z1 + 2.05                     # the screen
VELVET, GOLD, NIGHT = "#a3121c", "#e0ac3c", "#1b2348"
ROWS, SEATS = (-15.6, -13.0), (4.2, 5.3, 6.42, 7.54, 8.64)


def seat(k, big=False):
    """Looks along +x. The big one is his, with a star and a step for his feet."""
    h, w = (.74, .92) if big else (.50, .84); c = VELVET
    k.box(-.36, .34, -w / 2 + .1, w / 2 - .1, .06, h - .16, "Fabric", "#5e0b12", .03); k.cushion(.02, 0, h - .08, .66, w - .20, .17, "Plush", c, .06, .025, piping=GOLD if big else None)
    k.cushion(-.36, 0, h + (.50 if big else .36), .17, w - .06, 1.02 if big else .82, "Plush", c, .07, .03, pitch=.14, piping=GOLD if big else None)
    for s in (-1, 1):
        k.cushion(.0, s * (w / 2 - .05), h * .5 + .10, .74, .12, h + .16, "Plush", shade(c, .8), .05, .01); k.lathe([(.055, 0), (.055, .012), (.042, .012), (.042, -.05), (0, -.05)], "Metal", GOLD, 20, x=.24, y=s * (w / 2 - .05), z=h + .185)
    if big:
        k.box(.40, .72, -.30, .30, 0, .30, "Fabric", "#5e0b12", .03); k.cushion(.56, 0, .33, .34, .60, .10, "Plush", c, .04, .015, piping=GOLD)
        for yw, x in ((0, -.235), (PI, -.50)):
            with k.at(x, 0, h + .62, yw, pitch=.14 if yw == 0 else -.14):
                k.plate([(q[0] * 1.2, q[1] * 1.2) for q in G.starpts(.07, .165, 5)], .03, "Neon", SUN, 0, .004)


def build(P):
    k = P.mesh("Guest", True); z = Z1
    # floor: night blue carpet with stars, and a way of light to the screen
    k.box(X0, X1, Y0, Y1, z - .03, z, "Plush", NIGHT, 0); g = np.random.default_rng(5)
    for i in range(86):
        x, y, a, r = g.uniform(X0 + .2, X1 - .2), g.uniform(Y0 + 1.6, Y1 - .2), g.uniform(0, 6), g.choice((.05, .08, .12))
        p = [(x + (r if j % 2 == 0 else r * .45) * math.cos(a + PI * j / 5), y + (r if j % 2 == 0 else r * .45) * math.sin(a + PI * j / 5)) for j in range(10)]
        for j in range(10):
            b, c = p[j], p[(j + 1) % 10]; k._push("Plush", [(x, y, z + .002), (*b, z + .002), (*c, z + .002)], np.broadcast_to((0, 0, 1.), (3, 3)), np.zeros((3, 2)), lin((GOLD, "#d9e2ff", "#5f78d8")[i % 3]), None, [(0, 1, 2)], None)
    for x in (3.72, 9.12):
        k.box(x - .012, x + .012, Y0 + 1.4, -12.3, z, z + .008, "Neon", (1., .35, .12), 0)
    # walls: panels of red cloth between golden battens, with shells of light
    def panels(axis, n, side, a0, a1, count, gaps=()):
        w = (a1 - a0) / count
        for i in range(count):
            a, b = a0 + i * w, a0 + (i + 1) * w
            if any(a < q[1] and b > q[0] for q in gaps):
                continue
            k.ax(axis, a + .03, b - .03, *sorted((n, n + side * .07)), z + .5, C1 - .5, "Fabric", VELVET if i % 2 else shade(VELVET, .82), .03); k.ax(axis, a - .02, a + .02, *sorted((n, n + side * .09)), z, C1 - .3, "Metal", GOLD, .006)
        k.ax(axis, a0, a1, *sorted((n, n + side * .05)), z, z + .46, "Wood", "#4a2417", .004) if not gaps else [k.ax(axis, a, b, *sorted((n, n + side * .05)), z, z + .46, "Wood", "#4a2417", .004) for a, b in ((a0, gaps[0][0]), (gaps[0][1], a1))]
        k.ax(axis, a0, a1, *sorted((n, n + side * .10)), C1 - .48, C1 - .40, "Metal", GOLD, .01)
    panels("y", X0, 1, Y0 + .7, Y1, 9); panels("x", Y1, -1, X0, X1, 6, [(3.2, 5.9)])
    for y in (-18.6, -15.7, -12.8, -9.9):
        with k.at(X0 + .09, y, z + 2.2, 0):
            k.lathe([(.02, -.13), (.13, .02), (.16, .13), (.15, .13), (.12, .03), (0, -.10)], "Metal", GOLD, 24, 40, a0=-PI / 2, a1=PI / 2); k.lathe([(.145, .10), (0, .10)], "Lamp", (1., .72, .34), 20, a0=-PI / 2, a1=PI / 2)
            for i in range(7):
                a = -PI / 2 + PI * i / 6; k.tube([(.02 * math.cos(a), .02 * math.sin(a), -.13), (.135 * math.cos(a), .135 * math.sin(a), .02), (.162 * math.cos(a), .162 * math.sin(a), .13)], .008, "Metal", GOLD, 6)
        P.lamp(X0 + .5, y, z + 2.7, 6., 26., (1., .62, .34)) if y in (-15.7, -9.9) else None
    # the glass side: heavy curtains from end to end; and behind the screen the window is dark
    zr = C1 - .12; F.rail(k, "y", X1 - .2, Y0 + .7, Y1 - .1, zr, GOLD, .018)
    for i in range(6):
        a = Y0 + .75 + i * 2.05; F.drape(k, "y", X1 - .2, a, a + 2.06, z - .03, zr - .02, VELVET, seed=i + 60, amp=.07)
    k.box(X0, X1, Y0 + .02, Y0 + .10, z, C1, "Fabric", "#3b0a10", 0)
    # ceiling: night with golden stars and a line of light round it
    k.box(X0, X1, Y0, Y1, C1 - .05, C1 - .002, "Plaster", "#10173a", 0)
    k.tube([(x, y, C1 - .16) for x, y in rounded(X0 + .16, X1 - .4, Y0 + 1.2, Y1 - .16, .3, 8)], .016, "Strip", (1., .62, .3), 8, closed=True)
    import bedroom
    for i in range(170):
        bedroom.starprism(k, g.uniform(X0 + .4, X1 - .5), g.uniform(Y0 + 1.4, Y1 - .3), C1 - .05, g.choice((.025, .04, .07), p=(.6, .28, .12)), g.uniform(0, 6), (1., .9, .6))
    # the stage: frame, golden arch, valance in scallops, footlights
    a, b, t = CX - SW / 2, CX + SW / 2, SZ + SH / 2
    k.box(a - .06, b + .06, Y0 + .1, SY - .02, SZ - SH / 2 - .06, t + .06, "Plain", "#08090b", .01)
    k.box(X0 + .05, X1 - .32, Y0 + .1, Y0 + 1.45, z, z + .28, "Wood", "#6b3a22", .02); k.box(X0 + .05, X1 - .32, Y0 + 1.44, Y0 + 1.48, z + .02, z + .30, "Metal", GOLD, .01)
    for i in range(13):
        with k.at(X0 + .45 + i * .55, Y0 + 1.32, z + .28, 0):
            k.lathe([(.07, 0), (.075, .05), (.06, .055), (0, .03)], "Metal", GOLD, 14); k.ball(0, 0, .045, .035, mat="Lamp", col=(1., .82, .45), n=12, m=7)
    for x in (a - .42, b + .42):
        with k.at(x, Y0 + .75, z + .28):
            k.lathe([(.24, 0), (.24, .08), (.18, .12), (.17, .2), (.155, 2.9), (.18, 2.96), (.26, 3.1), (.26, 3.2), (0, 3.2)], "Metal", GOLD, 28, 30)
            for i in range(12):
                q = math.tau * i / 12; k.rod((.162 * math.cos(q), .162 * math.sin(q), .22), (.150 * math.cos(q), .150 * math.sin(q), 2.88), .014, "Plush", VELVET, 6)
    k.box(a - .72, b + .72, Y0 + .42, Y0 + 1.05, z + 3.48, z + 3.72, "Metal", GOLD, .03)
    for i in range(9):
        q = a - .60 + i * (SW + 1.2) / 8.; w = (SW + 1.2) / 8.
        if i < 8:
            V = [(q + w * u, Y0 + 1.06 + .05 * math.sin(u * PI * 6), z + 3.5 - (.18 + .34 * math.sin(PI * u)) * v) for v in (0, .5, 1.) for u in np.linspace(0, 1, 19)]; V = np.array(V).reshape(3, 19, 3)
            N = np.zeros_like(V); N[..., 1] = 1.; N[..., 0] = -.8 * np.cos(np.linspace(0, 1, 19) * PI * 6)[None]; N /= np.linalg.norm(N, axis=-1)[..., None]; k.grid(V, N, V[..., [0, 2]], "Plush", VELVET); k.tube(list(V[2]), .018, "Metal", GOLD, 6)
        k.lathe([(0, 0), (.05, .03), (.04, .10), (.0, .12)], "Metal", GOLD, 12, x=q, y=Y0 + 1.1, z=z + 3.22)
    with k.at(CX, Y0 + 1.17, z + 3.62, S_):
        k.plate(circle(0, 0, .34, 40), .05, "Metal", GOLD, 0, .01); k.plate([(q[0] * 2., q[1] * 2.) for q in G.starpts(.065, .15, 5)], .05, "Neon", SUN, .05, .006)
    d = P.part("Doek"); d.picture(SW, SH, "Screen", (0, 0, 1, 1), 0.)
    c = P.part("Gordijn"); F.drape(c, "x", 0., 0., SW / 2 + .28, 0., 3.16, "#b5141f", mat="Plush", seed=71, amp=.085, fold=.26); c.tube([(x, .0, .03) for x in np.linspace(.02, SW / 2 + .26, 12)], .022, "Metal", GOLD, 6)
    # chairs
    for r, y in enumerate(ROWS):
        for i, x in enumerate(SEATS):
            with k.at(x, y, z, N_):
                seat(k, r == 0 and i == 2)
        P.slab(SEATS[0] - .5, SEATS[-1] + .5, y - (.34 if r else .42), y + .52, z, z + 1.1)
    P.nook("bioscoop", CX, ROWS[0] - 1.15, z, -90, 1.7)
    popcorn(P, k, 8.75, -8.35)
    for x, n in ((6.45, "poster0"), (7.45, "poster4")):
        k.box(x - .36, x + .36, Y1 - .13, Y1 - .07, z + 1.25, z + 2.28, "Neon", (1., .62, .25), .02); F.framed(k, n, x, Y1 - .13, z + 1.76, N_, .60, None, fw=.03, d=.03, mount=0, col="#1b1d20")
    # projector
    k.box(CX - .22, CX + .22, -8.75, -8.15, z + 3.42, z + 3.72, "Metal", "#2a2d30", .03); k.rod((CX, -8.45, z + 3.72), (CX, -8.45, C1), .03, "Metal", "#2a2d30", 10)
    with k.at(CX, -8.76, z + 3.57, N_, pitch=PI / 2):
        k.lathe([(.09, 0), (.10, .09), (.085, .09), (.075, .02), (0, .02)], "Chrome", STEEL, 24); k.lathe([(.075, .03), (0, .045)], "Lamp", (.75, .88, 1.), 20)
    S.spots(k, P, [(x, y) for x in (4.2, 8.6) for y in (-17.6, -11.6)], C1 - .05); P.lamp(6.4, -11.0, z + 3.1, 9., 70., (1., .74, .5)); P.lamp(6.4, -18.2, z + 3.2, 8., 55., (1., .6, .4))
    # over the door on the landing: a reel of film in light
    with k.at(4.55, -7.4 + .01, z + 3.45, S_):
        k.plate(circle(0, 0, .40, 48), .05, "Metal", "#20242c", 0, .01)
        k.tube([(.055, .40 * math.cos(t), .40 * math.sin(t)) for t in np.linspace(0, math.tau, 49)[:-1]], .02, "Neon", SUN, 8, closed=True)
        for i in range(5):
            t = math.tau * i / 5 + .3; k.tube([(.055, .22 * math.cos(t) + .09 * math.cos(u), .22 * math.sin(t) + .09 * math.sin(u)) for u in np.linspace(0, math.tau, 21)[:-1]], .012, "Neon", (1., .3, .25), 6, closed=True)
        for s in (-1, 1):
            for i in range(5):
                k.box(.0, .04, s * (.50 + i * .17) - .07, s * (.50 + i * .17) + .07, -.12, .12, "Metal", "#20242c", .005); k.box(.04, .045, s * (.50 + i * .17) - .05, s * (.50 + i * .17) + .05, -.07, .07, "Neon", ((.3, .8, 1.), (1., .75, .2))[i % 2], .001)


def popcorn(P, k, x, y):
    """A cart with a glass box: he looks at it from the north side."""
    z = Z1
    with k.at(x, y, z, N_):
        k.box(-.34, .34, -.5, .5, .24, .92, "Gloss", RED, .03); k.box(-.38, .38, -.54, .54, .92, .97, "Metal", GOLD, .012)
        for i in range(5):
            k.box(.341, .346, -.44 + i * .2, -.36 + i * .2, .28, .88, "Gloss", "#fff6e6", .001)
        for s in (-1, 1):
            with k.at(.0, s * .53, .26, 0, roll=PI / 2):
                k.tube([(.24 * math.cos(t), .24 * math.sin(t), 0) for t in np.linspace(0, math.tau, 33)[:-1]], .02, "Metal", GOLD, 8, closed=True); [k.rod((0, 0, 0), (.23 * math.cos(t), .23 * math.sin(t), 0), .009, "Metal", GOLD, 6) for t in np.linspace(0, math.tau, 9)[:-1]]
            for a in (-.33, .33):
                k.rod((a, s * .48, .97), (a, s * .48, 1.72), .016, "Metal", GOLD, 10)
        k.box(-.33, .33, -.48, .48, .97, .99, "Lamp", (1., .66, .28), 0); g = np.random.default_rng(12)
        for i in range(420):                                                 # the heap
            a, r = g.uniform(0, math.tau), math.sqrt(g.uniform(0, 1)); X, Y = .29 * r * math.cos(a), .44 * r * math.sin(a); h = 1.0 + .26 * (1 - r ** 2) * g.uniform(.6, 1.)
            k.ball(X, Y, h, .021, mat="Satin", col=("#fff7dc", "#ffe9ae", "#fffdf2")[i % 3], n=6, m=4)
        k.lathe([(.11, 0), (.15, .07), (.15, .14), (.14, .14), (.13, .07), (0, .02)], "Chrome", "#d9a45a", 24, x=0, y=0, z=1.46); k.rod((0, 0, 1.5), (0, 0, 1.74), .01, "Chrome", STEEL, 8)
        k.box(-.38, .38, -.54, .54, 1.72, 1.78, "Metal", GOLD, .012)
        for i in range(8):                                                    # striped roof
            a, b = -.56 + i * .14, -.42 + i * .14; q = [(-.42, a, 1.78), (.42, a, 1.78), (.42, b, 1.78), (-.42, b, 1.78)]; c = RED if i % 2 else "#fff6e6"
            k.quad([(.42, a, 1.78), (.42, b, 1.78), (.0, b * .5, 2.08), (.0, a * .5, 2.08)], "Fabric", c, normal=(.6, 0, .8), both=True); k.quad([(-.42, a, 1.78), (-.42, b, 1.78), (.0, b * .5, 2.08), (.0, a * .5, 2.08)], "Fabric", c, normal=(-.6, 0, .8), both=True)
            k.box(.42, .43, a, b, 1.66, 1.79, "Fabric", c, 0)
        for i in range(3):                                                    # bags that are ready
            with k.at(.24, -.62 + i * .0, .0) if 0 else k.at(.26, -.30 + i * .3, .97):
                pass
    P.slab(x - .56, x + .56, y - .42, y + .42, z, z + 1.8); P.nook("popcorn", x, y - 1.15, z, 90, 1.3)
    b = P.part("Popcornbak"); b.lathe([(.055, 0), (.075, .17), (.071, .17), (.052, .01), (0, .01)], "Gloss", "#fff6e6", 20, 40)
    for i in range(8):
        t = math.tau * i / 8; b.quad([(.0556 * math.cos(t), .0556 * math.sin(t), .003), (.0556 * math.cos(t + .39), .0556 * math.sin(t + .39), .003), (.0756 * math.cos(t + .39), .0756 * math.sin(t + .39), .165), (.0756 * math.cos(t), .0756 * math.sin(t), .165)], "Gloss", RED, normal=(math.cos(t + .2), math.sin(t + .2), 0))
    g = np.random.default_rng(3)
    for i in range(46):
        a, r = g.uniform(0, math.tau), math.sqrt(g.uniform(0, 1)) * .066; b.ball(r * math.cos(a), r * math.sin(a), .165 + .035 * (1 - (r / .066) ** 2) * g.uniform(.5, 1.2), .014, mat="Satin", col=("#fff7dc", "#ffe9ae", "#fffdf2")[i % 3], n=7, m=5)
