"""Things for two, and what moves when he touches it: the hockey table with the robot Bliep, photographs of what they did together,
the big album on the landing, a second racing-car bed, and the loose parts of the fridge, the drums and the football table.
Loose parts have their own middle; IslandTafel.cpp and IslandAlbum.cpp put them in place."""
import math
import numpy as np
from kit import lin, mix, shade, circle, rounded, spline
from plan import *
import furniture as F
import toys as T

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
CYAN = "#58dcff"


# ==================================================================== the hockey table
def hockey(P):
    for i, c in enumerate(("#e0392c", "#2f7fc4")):
        k = P.part("HockeyBat%d" % i)
        k.lathe([(0, 0), (.074, 0), (.082, .006), (.082, .026), (.074, .034), (.046, .037), (.036, .05), (.032, .074), (.038, .092), (.034, .106), (.018, .113), (0, .114)], "Gloss", c, 32, 40)
        k.lathe([(.0815, .013), (.0835, .015), (.0835, .019), (.0815, .021)], "Neon", CYAN, 32)
    k = P.part("HockeySchijf")
    k.lathe([(0, .002), (.054, .002), (.058, .005), (.058, .014), (.054, .018), (.044, .018), (.042, .016), (0, .016)], "Gloss", "#ffd23a", 36, 40)
    for i in range(3):
        a = math.tau * i / 3; k.cbox(.022 * math.cos(a), .022 * math.sin(a), .0165, .026, .008, .002, "Plain", "#1b2430", .0, yaw=a)
    k = P.part("HockeySter")                                                    # one goal: a star that burns, seen from both ends
    for s in (0, PI):
        with k.at(0, 0, 0, s):
            k.plate([(a, b) for a, b in star(.062)], .012, "Neon", "#ffd23a", .0915, .002)


def star(R, r=.45):
    return [((R if i % 2 == 0 else R * r) * math.sin(PI * i / 5), (R if i % 2 == 0 else R * r) * math.cos(PI * i / 5)) for i in range(10)]


def table(k):
    """The table itself; bats, puck and burning stars are loose."""
    L, W = 2.3, 1.2; k.prism(rounded(-L / 2 + .25, L / 2 - .25, -W / 2 + .2, W / 2 - .2, .1), 0, .6, "Satin", "#1c2a5a", b=.01)
    k.prism(rounded(-L / 2, L / 2, -W / 2, W / 2, .2), .6, .78, "Satin", "#1c2a5a", b=.01, top=False); ring = rounded(-L / 2 + .03, L / 2 - .03, -W / 2 + .03, W / 2 - .03, .17, 8)
    k.prism(rounded(-L / 2 + .05, L / 2 - .05, -W / 2 + .05, W / 2 - .05, .15), .7, .74, "Satin", "#f3f7fa", b=0); k.tube([(x, y, .79) for x, y in ring], .035, "Gloss", "#e0392c", 12, closed=True); k.tube([(x * 1.02, y * 1.035, .62) for x, y in ring], .012, "Neon", CYAN, 6, closed=True)
    pts = [(x, y) for x in np.arange(-1.02, 1.03, .06) for y in np.arange(-.48, .49, .06)]                                        # the little holes the air comes from
    k.boxes([(x, y, .7403) for x, y in pts], [(.006, .006, .0006)], "Plain", "#9fb2c0", 0)
    for r in (.17, .16):
        k.prism(circle(0, 0, r, 40), .7395, .7411 + (.17 - r) * .03, "Plain", "#2f7fc4" if r == .17 else "#f3f7fa", bottom=False)
    k.box(-.006, .006, -W / 2 + .07, W / 2 - .07, .739, .7413, "Plain", "#e0392c", 0)
    for s, c in ((-1, "#e0392c"), (1, "#2f7fc4")):
        k.cbox(s * (L / 2 - .045), 0, .765, .075, .40, .056, "Plain", "#0b0c0d", .004); k.box(*sorted((s * (L / 2 - .012), s * (L / 2 + .004))), -.23, .23, .70, .80, "Gloss", c, .004)
        arc = [(s * (1.09 - .27 * math.cos(a)), .27 * math.sin(a), .7404) for a in np.linspace(-PI / 2, PI / 2, 22)]; k.tube(arc, .004, "Plain", c, 4)
    for s in (-1, 1):
        k.rod((0, s * (W / 2 - .01), .78), (0, s * (W / 2 - .01), 1.75), .022, "Metal", "#2a2d30", 12)
    k.box(-.09, .09, -W / 2, W / 2, 1.66, 1.88, "Satin", "#1c2a5a", .015)
    for s in (-1, 1):
        for w, c in ((-1, "#e0392c"), (1, "#2f7fc4")):                          # five dark stars for each: red left for who stands at the red side
            k.cbox(s * .091, w * .315, 1.77, .004, .55, .15, "Gloss", shade(c, .55), .004)
            for i in range(5):
                with k.at(0, w * (.09 + i * .113), 1.77, 0 if s > 0 else PI):
                    k.plate(star(.05), .004, "Plain", "#141c3a", .0935, 0)
    k.box(-.06, .06, -W / 2 + .1, W / 2 - .1, 1.645, 1.66, "Lamp", WARMLAMP, .002)


def bliep(P):
    """The robot of the house, a metre high, rolling on a ball; looks to +x. Body, head (neck in its origin), three faces, an arm that stretches."""
    k = P.part("BliepLijf"); W = "#f7f8f6"; O = ORANGE
    k.ball(0, 0, .13, .13, mat="Gloss", col="#2a2f38", n=32, m=20)
    for a in (0, PI / 2):
        with k.at(0, 0, .13, a, roll=PI / 2):
            k.lathe([(.1305, -.012), (.1325, 0), (.1305, .012)], "Gloss", CYAN, 32)
    k.lathe([(.10, .175), (.165, .185), (.185, .215), (.17, .235), (.12, .24)], "Gloss", "#30363f", 36, 40)
    k.lathe([(.12, .235), (.19, .27), (.225, .36), (.228, .45), (.205, .55), (.155, .625), (.09, .65), (0, .652)], "Gloss", W, 48)
    k.lathe([(.2265, .335), (.2335, .345), (.2345, .375), (.2300, .385)], "Gloss", O, 48, 50)
    k.lathe([(.075, .645), (.065, .66), (.065, .70), (.055, .70)], "Satin", "#30363f", 24)
    with k.at(.196, 0, .48, 0, pitch=-.22):                                       # a small screen on his belly with a heart of light
        k.plate(rounded(-.085, .085, -.06, .06, .022), .02, "Gloss", "#131a24", .0, .004)
        k.plate([(.030 * (16 * math.sin(t) ** 3) / 16, .032 * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 16) for t in np.linspace(0, math.tau, 29)[:-1]], .003, "Neon", "#ff5a7a", .012, 0)
    for s in (-1, 1):
        k.ball(0, s * .222, .52, .05, .03, .05, "Gloss", O, 20, 12)
        for q in range(3):
            k.cbox(.232 * math.cos(.5 + q * .13), s * .232 * math.sin(.5 + q * .13), .43, .006, .022, .022, "Neon", (CYAN, "#ffd23a", "#7dffb8")[q], .003, yaw=s * (.5 + q * .13))
    k = P.part("BliepKop")
    k.lathe([(.06, 0), (.10, .008), (.10, .02), (0, .022)], "Satin", "#30363f", 28)
    k.cushion(0, 0, .15, .30, .42, .27, "Gloss", W, .10, .012); k.cushion(.135, 0, .155, .06, .335, .185, "Gloss", "#10161f", .028, .004)
    for s in (-1, 1):
        with k.at(0, s * .212, .15, 0, roll=-s * PI / 2):
            k.lathe([(.062, -.01), (.062, .018), (.05, .03), (0, .032)], "Gloss", O, 28, 40); k.lathe([(.03, .0325), (.03, .036), (0, .037)], "Neon", CYAN, 20)
    k.tube([(0, 0, .28), (-.012, 0, .34), (-.004, 0, .40)], .007, "Metal", "#9aa2a8", 10, smooth=3); k.ball(-.002, 0, .418, .026, mat="Neon", col="#ff9a3a", n=18, m=12)
    x = .167
    for name in ("BliepGewoon", "BliepBlij", "BliepOh"):
        k = P.part(name)
        for s in (-1, 1):
            if name == "BliepGewoon":
                k.ball(x, s * .072, .175, .005, .024, .036, "Neon", CYAN, 20, 12); k.ball(x + .005, s * .072 + .008, .19, .002, .007, .009, "Plain", "#ffffff", 10, 6)
            elif name == "BliepBlij":                                             # laughing eyes
                k.tube([(x, s * .072 + .032 * math.cos(a), .163 + .032 * math.sin(a)) for a in np.linspace(.15, PI - .15, 11)], .0085, "Neon", CYAN, 8)
            else:                                                                 # oh!
                k.tube([(x, s * .072 + .027 * math.cos(a), .178 + .03 * math.sin(a)) for a in np.linspace(0, math.tau, 19)[:-1]], .0075, "Neon", CYAN, 8, closed=True)
        if name == "BliepGewoon":
            k.tube([(x, .04 * math.cos(a), .115 + .018 * math.sin(a)) for a in np.linspace(PI + .3, math.tau - .3, 9)], .0055, "Neon", CYAN, 8)
        elif name == "BliepBlij":
            a = np.linspace(PI, math.tau, 13); k.plate([(.055 * math.cos(t), .122 + .045 * math.sin(t)) for t in a], .004, "Neon", CYAN, x, 0)
        else:
            k.tube([(x, .018 * math.cos(a), .108 + .018 * math.sin(a)) for a in np.linspace(0, math.tau, 15)[:-1]], .006, "Neon", CYAN, 8, closed=True)
    k = P.part("BliepArm"); n = 26                                               # one metre along +x: the game stretches it
    pts = [(.026 + .007 * (i % 2), i / (2 * n)) for i in range(2 * n + 1)]
    with k.at(0, 0, 0, 0, pitch=PI / 2):
        k.lathe(pts, "Satin", "#3a414c", 18, 20)
    k = P.part("BliepHand"); k.ball(0, 0, 0, .05, mat="Gloss", col=O, n=24, m=14)
    for a in (-.9, 0, .9):
        k.ball(.045 * math.cos(a), .045 * math.sin(a), -.012, .022, None, .026, "Gloss", W, 14, 8)


# ==================================================================== photographs
WALLX, WALLZ = (-7.76, -6.90), (2.72, 2.14, 1.56); WW, WH = .76, .52             # IslandAlbum.cpp hangs the photographs in these frames


def photographs(P):
    p = P.part("Foto"); p.picture(1., 1., "Foto", (0, 0, 1, 1), 0.)            # one metre by one metre: the game gives it its size


def wall(k):
    """The wall in the hall, the first thing he sees when he comes in: what they did together."""
    k.box(-8.17, -6.48, -3.4, -3.388, 1.22, 3.06, "Satin", "#27517e", .004)
    for i, (z, x) in enumerate((z, x) for z in WALLZ for x in WALLX):
        with k.at(x, -3.388, z, S_):
            k.boxes([(.014, 0, 0)], [(.028, WW + .06, WH + .06)], "Wood" if i % 3 else "Satin", (OAKL, "#f4f1ea", OAK, WALNUT, "#f2c230", OAKL)[i], .006); k.box(.026, .030, -WW / 2, WW / 2, -WH / 2, WH / 2, "Plain", "#dfe7ec", .001)
            k.plate(star(.09), .001, "Plain", "#ffffff", .0315, 0)                 # a white star waits in an empty one
            k.tube([(.05, -.08, WH / 2 + .075), (.05, .08, WH / 2 + .075)], .012, "Metal", BRASS, 10); k.box(.042, .058, -.07, .07, WH / 2 + .058, WH / 2 + .064, "Lamp", WARMLAMP, .001); k.rod((0, 0, WH / 2 + .075), (.05, 0, WH / 2 + .075), .005, "Metal", BRASS, 8)


def prize_wall(k, x, ys, z):
    """The prize room: six golden frames over the stands; IslandAlbum.cpp hangs the newest picture of six different things in them."""
    w, h = 1.16, .79
    for y in ys:
        with k.at(x, y, z, 0):
            k.boxes([(.016, 0, 0)], [(.032, w + .10, h + .10)], "Metal", "#e0b04a", .010); k.box(.030, .034, -w / 2, w / 2, -h / 2, h / 2, "Plain", "#27517e", .001)
            k.plate(star(.17), .001, "Plain", "#f2c230", .0355, 0)
            k.tube([(.09, -.16, h / 2 + .13), (.09, .16, h / 2 + .13)], .015, "Metal", BRASS, 10); k.box(.076, .104, -.15, .15, h / 2 + .108, h / 2 + .115, "Lamp", WARMLAMP, .001)
            for s in (-.1, .1): k.rod((0, s, h / 2 + .13), (.09, s, h / 2 + .13), .006, "Metal", BRASS, 8)


def album(P, k):
    """A big book on the round table between the two chairs of the landing. Spine along x of the reader: he stands at -x and looks to +x."""
    b = P.part("AlbumBoek"); L, W = .50, .44                                    # one page: L away from him, W across
    b.prism(rounded(-L / 2 - .015, L / 2 + .015, -W - .02, W + .02, .012), 0, .014, "Leather", "#a3261f", b=.004)
    for s in (-1, 1):
        for i in range(4):
            b.box(-L / 2 + .004 * i, L / 2 - .004 * i, *sorted((s * .004, s * (W - .004 * i))), .014 + i * .006, .02 + i * .006, "Plain", "#f6efe0" if i % 2 else "#e9dfca", .001)
        for q in ((-L / 2 - .008, W + .012), (L / 2 + .008, W + .012)):
            b.cbox(q[0], s * q[1], .008, .05, .05, .019, "Metal", BRASS, .004)
    for q in (-.16, 0, .16):
        b.tube([(q, -.018, .036), (q, 0, .046), (q, .018, .036)], .004, "Metal", BRASS, 8)
    b.tube([(-L / 2 - .02, 0, .03), (-L / 2 - .06, .01, .012), (-L / 2 - .12, .03, .004)], .008, "Plush", SUN, 8, smooth=3)
    g = P.part("AlbumBlad")                                                     # one leaf, turning on x; it lies to +y
    g.box(-L / 2 + .012, L / 2 - .012, .006, W - .016, -.0012, .0012, "Plain", "#faf5e8", .0005)
    s = P.part("AlbumHoek")                                                     # the corners that hold a photograph of one metre by one metre
    for a in (-1, 1):
        for c in (-1, 1):
            s._push("Plain", [(.0, a * .53, c * .53), (.0, a * .53, c * .36), (.0, a * .36, c * .53)], np.broadcast_to((1., 0, 0), (3, 3)), np.zeros((3, 2)), lin(SUN), None, [(0, 1, 2)], None)
            s._push("Plain", [(.0, a * .53, c * .53), (.0, a * .36, c * .53), (.0, a * .53, c * .36)], np.broadcast_to((1., 0, 0), (3, 3)), np.zeros((3, 2)), lin(SUN), None, [(0, 1, 2)], None)


# ==================================================================== a second bed
def second(P, k, t):
    """For who stays the night: the same bed in blue, beside his."""
    x, y, z = 3.06, 20.75, Z1
    with k.at(x, y, z):
        F.carbed(k, "#2466c9")
    P.slab(1.65, 4.4, 19.95, 21.55, z, z + .62); P.soft(1.65, 4.4, 19.95, 21.55, z + .62, "bed"); P.nook("bed", 3.3, 19.3, z, 90, 1.4)
    T.teddy(t, 2.5, 20.45, z + .6, .3, .36)


# ==================================================================== loose parts
def fridgeparts(P):
    """The two upper doors, hinged at y 0, front to +x; the handle is on the free side. The right one reaches to +y, the left one to -y."""
    w = .742
    for s, n in ((-1, "KoelDeurL"), (1, "KoelDeurR")):
        k = P.part(n); c = "#cdd2d5"; pic_magnets(k, s)
        if s > 0:                                                                # the tap for water and ice
            k.box(-.002, .006, .22, .50, .50, .94, "Plain", "#15171a", .004); k.box(.004, .009, .26, .46, .82, .90, "Neon", "#4fd8ff", .001)
        k.box(-.045, 0, *sorted((s * .004, s * (w - .004))), 0, 1.37, "Metal", c, .012); k.box(-.052, -.045, *sorted((s * .03, s * (w - .03))), .03, 1.34, "Satin", "#f2f5f6", .004)
        yy = s * (w - .056); k.tube([(.045, yy, .22), (.045, yy, 1.12)], .014, "Metal", "#8f9498", 12); [k.rod((0, yy, q), (.045, yy, q), .009, "Metal", "#8f9498", 8) for q in (.26, 1.08)]
        for q in (.18, .62):                                                      # bottles in the door
            k.box(-.14, -.05, *sorted((s * .05, s * (w - .05))), q, q + .02, "Satin", "#e8f1f4", .003); k.box(-.145, -.14, *sorted((s * .05, s * (w - .05))), q, q + .09, "Satin", "#dbe9ee", .002)
            for j, c2 in enumerate((("#f4f4f0", "#ffb52e", "#7ec24a") if s > 0 else ("#e0392c", "#f4f4f0", "#ffd23a"))):
                k.lathe([(0, 0), (.036, 0), (.036, .15), (.014, .20), (.014, .23), (0, .23)], "Gloss", c2, 16, 40, -.095, s * (.14 + j * .16), q + .02)


def pic_magnets(k, s):
    for i, (n, yy, zz, r, ww) in enumerate((("draw5", .30, 1.16, .04, .24), ("trip10", .20, .28, -.05, .2), ("draw7", .46, .26, .1, .2)) if s > 0 else (("draw3", -.32, 1.08, .05, .27), ("trip16", -.42, .70, -.04, .2), ("draw0", -.20, .36, .06, .27), ("draw1", -.48, .34, -.08, .25))):
        with k.at(.004, yy, zz, roll=r):
            F.pic(k, n, ww); k.ball(.004, 0, ww * .31, .013, mat="Gloss", col=(RED, SUN, SEA)[i % 3], n=12, m=6)


def drumparts(P):
    for i, r in enumerate((.2, .22)):
        k = P.part("Bekken%d" % i); k.lathe([(0, .03), (.04, .028), (r, 0), (r, -.002), (0, .0)][::-1], "Metal", BRASS, 40, 60); k.cyl(0, 0, .026, .05, .008, "Chrome", STEEL, 10)
    k = P.part("Trommelstok"); k.tube([(0, 0, 0), (.34, 0, 0)], .008, "Wood", OAKL, 10, r1=.005); k.ball(.345, 0, 0, .011, mat="Wood", col=OAKL, n=12, m=8)


def stick(n, k, t, off):
    """One rod of the football table: men on it, the rod along y, its middle in the origin."""
    s = 1 if t else -1; c = ("#c8342b", "#2f5fa8")[t]; W = .76
    k.rod((0, -W / 2 - .22, 0), (0, W / 2 + .22, 0), .007, "Chrome", STEEL, 10); k.tube([(0, s * (W / 2 + .12), 0), (0, s * (W / 2 + .24), 0)], .017, "Plain", "#15171a", 12)
    for j in range(n):
        y = (j - (n - 1) / 2) * (.11 if n == 5 else .2 if n == 3 else .26) + off
        k.cbox(0, y, -.015, .022, .032, .07, "Gloss", c, .008); k.ball(0, y, .04, .014, mat="Gloss", col="#f2c29b", n=10, m=6); k.cbox(0, y, -.08, .016, .024, .06, "Gloss", "#f4f4f4" if t else "#1b2430", .004); k.cbox(.004 * (1 if t else -1) * -1, y, -.118, .03, .024, .022, "Gloss", "#15171a", .005)


RODS = ((1, 0), (2, 0), (3, 1), (5, 0), (5, 1), (3, 0), (2, 1), (1, 1))


def rods(P):
    for n, t in sorted(set(RODS)):
        stick(n, P.part("Stang%d%s" % (n, "RB"[t])), t, 0.)
    k = P.part("Voetbalbal"); k.ball(0, 0, 0, .019, mat="Gloss", col="#ffffff", n=14, m=10)


def build(P):
    k = P.mesh("Bedroom", True); t = P.mesh("Toys", True)
    hockey(P); bliep(P); photographs(P); album(P, k); second(P, k, t); fridgeparts(P); drumparts(P); rods(P); kogelvis(P)


def kogelvis(P):
    """The puffer fish of the aquarium that swims along with him (IslandThuis.cpp, AnimateBol). Origin in its middle, it looks along +x, radius .17."""
    import numpy as np
    R = .17; Y, C = np.array(lin("#ffc21f")), np.array(lin("#fff4d8")); D = np.array(lin("#d9731a"))
    k = P.part("Bolvis"); r, c = 25, 41; ph = np.linspace(-math.pi / 2, math.pi / 2, r); th = np.linspace(0, math.tau, c)
    U = np.stack([np.outer(np.cos(ph), np.cos(th)), np.outer(np.cos(ph), np.sin(th)), np.repeat(np.sin(ph)[:, None], c, 1)], -1)
    V = U * (R, R * .94, R * .92); V[..., 0] -= .035 * np.clip(-U[..., 0], 0, 1) ** 2                    # a little drawn out to the tail
    t = np.clip((U[..., 2] + .18 + .10 * U[..., 0]) / .22, 0, 1)[..., None]; col = C * (1 - t) + Y * t
    for a, b, q in ((.9, .5, .20), (2.2, .6, .24), (3.9, .5, .22), (5.2, .65, .19), (3.1, 1.0, .26), (.2, 1.15, .2), (1.6, .95, .16), (4.6, 1.0, .17)):   # spots on its back
        m = np.array([math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b)]); w = np.clip((U @ m - math.cos(q)) / .012, 0, 1)[..., None]; col = col * (1 - w) + D * w
    k.grid(V, U, np.zeros((r, c, 2)), "Gloss", col)
    for s in (-1, 1):
        k.ball(.118, s * .118, -.028, .022, .012, .018, mat="Gloss", col="#ff8f7a", n=14, m=8)            # cheeks
    k = P.part("BolOog"); k.ball(0, 0, 0, .056, mat="Gloss", col="#ffffff", n=22, m=14); k.ball(.034, 0, 0, .027, .034, .038, mat="Gloss", col="#14171b", n=18, m=10); k.ball(.055, -.012, .016, .0085, mat="Neon", col="#ffffff", n=8, m=6)
    k = P.part("BolMond"); k.tube([(0, .030 * math.cos(q), .022 * math.sin(q)) for q in np.linspace(0, math.tau, 21)[:-1]], .011, "Gloss", "#ff8a5c", 10, closed=True); k.ball(-.004, 0, 0, .006, .028, .020, mat="Plain", col="#6b1f1a", n=14, m=8)
    fan = lambda n, a0, a1, l, x0=0.: [(x0 - l * math.cos(a) * (1 + .10 * math.cos(a * 9)), 0., l * math.sin(a)) for a in np.linspace(a0, a1, n)]
    for name, l, a in (("BolVin", .115, .75), ("BolStaart", .135, .62)):                                  # fins with ribs: root at the origin, they point to -x
        k = P.part(name); f = fan(15, -a, a, l)
        for s in (-1, 1):
            g = np.array([[(0., s * .006, z * .22) for _, _, z in f], [(x * .55, s * .007, z * .62) for x, _, z in f], [(x, s * .0015, z) for x, _, z in f]])
            k.grid(g if s > 0 else g[:, ::-1], np.broadcast_to((0., float(s), 0.), g.shape), np.zeros((3, 15, 2)), "Gloss", np.broadcast_to(np.stack([D, D * .5 + Y * .5, Y])[:, None], g.shape))
    k = P.part("BolStekels"); n = 74                                                                        # spines on a ball of the same size; pulled in they are inside the body
    for i in range(n):
        z = 1 - 2 * (i + .5) / n; a = i * 2.39996; q = math.sqrt(1 - z * z); d = np.array([q * math.cos(a), q * math.sin(a), z])
        if d[0] > .72: continue
        k.rod(tuple(d * R * .80), tuple(d * R * 1.20), .0095, "Gloss", "#fff0c2" if z < -.1 else "#ff9d2b", 7, r1=.001) if "r1" in k.rod.__code__.co_varnames else k.rod(tuple(d * R * .80), tuple(d * R * 1.20), .005, "Gloss", "#ff9d2b", 7)
    k = P.part("BolVlok"); k.ball(0, 0, 0, .021, .017, .006, mat="Gloss", col="#e8552d", n=9, m=5)
