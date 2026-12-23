"""What drives and stands on the airfield: tug, carts, belt loader, stairs, fuel lorry, pushback, cases, signs, fence, lamps, windsock, the bridge to the plane,
the scales with animals. Every vehicle looks along +x, z 0 is the ground."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from terminal import koffer
import hal as H
loose("Hek", "HekPoort", "Windzak", "BrugVast", "BrugSchuif", "KarLeeg", "KarHalf", "KarVol")
OWNC = OWNPAINT
SEA, SUN, RED2 = "#0f8f9c", "#ffb21e", "#e4572e"


def cabine(p, x0, x1, half, z0, z1, mat="laknieuw", col=OWNC, rake=.28, roofcol="#f4f5f3"):
    """A little cab: posts, roof, dark panes, a seat and a wheel."""
    for s in (-1, 1):
        p.cyl((x1, s * half, z0), (x1 - rake, s * half, z1), .035, mat, col, 8)
        p.cyl((x0, s * half, z0), (x0, s * half, z1), .035, mat, col, 8)
    p.box(x0 - .08, x1 - rake + .10, -half - .06, half + .06, z1, z1 + .07, mat, roofcol, .03)
    a, b = np.array([x1 - .01, 0, z0]), np.array([x1 - rake, 0, z1])
    m = (a + b) / 2
    p.boxes([[m[0] - .01, m[0] + .01, -half + .03, half - .03, m[2] - np.linalg.norm(b - a) / 2, m[2] + np.linalg.norm(b - a) / 2]], "darkglass", "#8fb4c0", 0, roty(-math.atan2(rake, z1 - z0)))


def stoel(p, x, y, z, col="#2f353b"):
    p.box(x - .20, x + .22, y - .21, y + .21, z, z + .11, "rubber", col, .03)
    p.boxes([[x - .29, x - .19, y - .21, y + .21, z + .06, z + .56]], "rubber", col, .03, roty(-.12))


def stuur(p, x, y, z, r=.17):
    a = np.linspace(0, 2 * PI, 15)[:-1]
    n = unit([-.75, 0, .66])
    u = np.array([0, 1.0, 0])
    v = np.cross(n, u)
    c = np.array([x, y, z])
    p.pipe(c + np.outer(np.cos(a), u) * r + np.outer(np.sin(a), v) * r, .016, "rubber", INK, 7, True)
    p.cyl(c, c - n * .32, .02, "rubber", INK, 8)
    p.cyls([c, c, c], [c + u * r, c - u * r, c - v * r], .010, "rubber", INK, 5)


def lampen(p, x, y, z, front=True, r=.075):
    for s in (-1, 1):
        q = Part().lathe([(r * 1.2, 0), (r * 1.15, .03), (r, .045)], "steel", ALU, 14)
        q.lathe([(r, .04), (r * .6, .055), (.001, .06)], "bordlicht", "#fff3d2" if front else "#ff2a1c", 14)
        p.put(q, [(x, s * y, z)], R=along((0, 0, 0), (1 if front else -1, 0, 0)))


def zwaai(p, x, y, z):
    p.lathe([(.07, 0), (.07, .02), (.055, .10), (.03, .135), (.001, .14)], "knipper", "#ffa41a", 14, (x, y, z))


def poppetje(p, x, y, z, vest="#ff8a1e", helm="#ffd21e", trousers="#2b4a78"):
    """Somebody at the wheel: he sits at (x, y), z is the seat, and looks along +x. Hands on the wheel, a helmet, an orange jacket."""
    bal = lambda at, r, c, m="paint": p.put(Part().ball((0, 0, 0), 1.0, m, c, 14, 9), [at], scale=np.array([r]))
    skin = "#d9a07a"
    p.sweep([(x - .03, y, z + .02), (x - .05, y, z + .22), (x - .03, y, z + .46)], rrect(-.12, .12, -.18, .18, .09), "fabric", vest, up=(1, 0, 0), scale=np.array([.92, 1.0, .82]))
    p.box(x - .16, x + .10, y - .19, y + .19, z + .20, z + .235, "bordlicht", "#d9f5c0", .01)
    bal((x - .01, y, z + .62), (.105, .095, .125), skin)
    p.lathe([(.145, 0), (.135, .015), (.12, .07), (.075, .125), (.001, .14)], "gloss", helm, 16, (x - .012, y, z + .665))
    p.box(x + .10, x + .175, y - .08, y + .08, z + .665, z + .68, "gloss", helm, .006)
    for s in (-1, 1):
        p.pipe([(x - .03, y + s * .19, z + .42), (x + .13, y + s * .25, z + .24), (x + .40, y + s * .13, z + .33)], .048, "fabric", vest, 9)
        bal((x + .43, y + s * .12, z + .34), (.05, .04, .05), "#3a4147")
        p.pipe([(x + .0, y + s * .10, z + .06), (x + .36, y + s * .12, z + .08), (x + .42, y + s * .12, z - .30)], .070, "fabric", trousers, 9)
        p.box(x + .36, x + .60, y + s * .12 - .05, y + s * .12 + .05, z - .40, z - .28, "rubber", "#3a2c20", .03)


def trekker():
    """The tug that pulls the baggage train; its body in the colour of the copy."""
    p = Part()
    p.box(-1.25, 1.35, -.62, .62, .32, .78, "laknieuw", OWNC, .07)
    p.box(.25, 1.42, -.58, .58, .70, 1.12, "laknieuw", OWNC, .10)
    p.box(1.36, 1.46, -.46, .46, .62, 1.0, "rubber", INK, .02)
    for k in range(5):
        p.box(1.45, 1.475, -.40, .40, .66 + k * .066, .69 + k * .066, "steel", ALU, .004)
    p.box(1.30, 1.56, -.66, .66, .30, .50, "rubber", "#22262a", .05)
    p.box(-1.42, -1.20, -.50, .50, .30, .52, "rubber", "#22262a", .04)
    p.box(-1.62, -1.38, -.05, .05, .38, .44, "steel", "#767f85", .01)
    p.box(-1.2, -.7, -.60, .60, .76, 1.02, "laknieuw", OWNC, .06)
    stoel(p, -.38, -.27, .80)
    stoel(p, -.38, .27, .80)
    stuur(p, .12, -.27, 1.24)
    poppetje(p, -.38, -.27, .90)
    cabine(p, -.72, .34, .56, 1.0, 1.95)
    lampen(p, 1.44, .46, .84)
    lampen(p, -1.42, .42, .62, False, .05)
    for k in range(9):
        p.box(-1.0 + k * .26, -.87 + k * .26, .621, .628, .36, .48, "laknieuw", INK if k % 2 else SUN, 0)
        p.box(-1.0 + k * .26, -.87 + k * .26, -.628, -.621, .36, .48, "laknieuw", INK if k % 2 else SUN, 0)
    for x in (-.80, .92):
        for s in (-1, 1):
            wiel(p, x, s * .56, .31, .20, "#e9ecee")
    zwaai(p, -.2, 0, 2.02)
    return p


def kar(vol=0):
    """A baggage cart: a deck with a roof on four posts and curtains tied up; `vol`: how it is loaded."""
    p = Part()
    p.box(-1.55, 1.55, -.78, .78, .44, .56, "lak", OWNC, .03)
    p.box(-1.5, 1.5, -.72, .72, .555, .575, "traanplaat", "#ffffff", 0)
    for x in (-1.48, 1.48):
        for s in (-1, 1):
            p.cyl((x, s * .72, .5), (x, s * .72, 1.86), .032, "steel", ALU, 8)
    y = np.linspace(-.84, .84, 13)
    z = 1.86 + .14 * np.cos(y / .84 * PI / 2)
    p.sweep([(-1.66, 0, 0), (1.66, 0, 0)], np.r_[np.column_stack([y, z + .03]), np.column_stack([y[::-1], z[::-1]])], "fabric", OWNC[:3].tolist() + [1.0] if False else rgb("#e9e5da"), up=UP)
    for x in (-1.46, 1.46):
        for s in (-1, 1):
            p.lathe([(.05, 1.15), (.085, 1.35), (.06, 1.5), (.09, 1.7), (.10, 1.86)], "fabric", "#e9e5da", 12, (x - .06 * np.sign(x), s * .70, 0))
    p.pipe([(-1.55, 0, .5), (-1.9, 0, .46), (-2.0, 0, .42)], .03, "steel", "#767f85", 8)
    p.pipe([(1.55, -.3, .5), (2.15, 0, .42), (1.55, .3, .5)], .028, "steel", "#767f85", 8)
    for x in (-1.0, 1.0):
        for s in (-1, 1):
            wiel(p, x, s * .60, .22, .13, "#e9ecee")
    p.box(-1.57, -1.55, -.5, .5, .46, .54, "bordlicht", "#ff3a2a", 0)
    rng = np.random.default_rng(vol + 5)
    cols = ["#e4572e", "#2f7fd0", "#f3b61f", "#8a4fbf", "#5b9a3c", "#e8559a", "#7a4a2a", "#17a2b8", "#34404a"]
    if vol:
        x = -1.1
        k = 0
        while x < 1.2:
            for lay in range(2 if vol > 1 else 1):
                for yy in (-.36, .36):
                    if rng.random() < .85:
                        koffer(p, x, yy + rng.uniform(-.03, .03), .575 + lay * .59, rng.uniform(-.12, .12) + (PI / 2 if rng.random() < .2 else 0), cols[k % 9], int(rng.integers(0, 3)), rng.uniform(.85, 1.02))
                    k += 1
            x += .82
    return p


def laadband():
    """The belt loader: a low car with a belt that points up to the hold. The arm has its own rise (18 degrees)."""
    p = Part()
    p.box(-2.9, 2.5, -.98, .20, .34, .72, "laknieuw", OWNC, .06)
    p.box(-2.9, 2.5, .20, .98, .34, .86, "laknieuw", OWNC, .06)
    p.box(2.4, 2.62, -1.0, 1.0, .30, .55, "rubber", "#22262a", .04)
    p.box(-3.02, -2.8, -1.0, 1.0, .30, .55, "rubber", "#22262a", .04)
    stoel(p, .55, .62, .88)
    stuur(p, 1.12, .62, 1.36)
    p.box(1.2, 1.5, .34, .92, .8, 1.25, "laknieuw", OWNC, .05)
    a = math.radians(17)
    M = roty(-a)
    q = Part()
    q.box(-3.4, 4.6, -.42, .42, -.16, -.02, "steel", "#8d969c", .02)
    q.sheet(np.array([[(-3.4, -.36, .0), (-3.4, .36, .0)], [(4.6, -.36, .0), (4.6, .36, .0)]]), "band", "#ffffff", np.array([[(0, 0), (0, 1)], [(8.0, 0), (8.0, 1)]]), False)
    for s in (-1, 1):
        q.box(-3.4, 4.6, s * .42 - .03, s * .42 + .03, -.18, .10, "laknieuw", SUN, .01)
        q.cyl((-3.4, 0, -.08), (-3.4, .01, -.08), .08, "steel", ALU, 6)
        q.cyls([(x, s * .44, .08) for x in np.arange(-2.5, 4.4, 1.3)], [(x, s * .44, .55) for x in np.arange(-2.5, 4.4, 1.3)], .015, "steel", ALU, 6) if s > 0 else None
    q.cyl((-2.5, .44, .55), (4.0, .44, .55), .018, "steel", ALU, 8)
    q.cyl((4.6, -.46, -.08), (4.6, .46, -.08), .10, "rubber", INK, 12)
    p.put(q, [(-.2, -.42, 1.42)], R=M)
    p.cyls([(1.6, -.7, .7), (1.6, -.15, .7)], [(2.4, -.7, 2.0), (2.4, -.15, 2.0)], .05, "steel", ALU, 10)
    lampen(p, 2.5, .8, .66)
    for x in (-1.9, 1.6):
        for s in (-1, 1):
            wiel(p, x, s * .86, .34, .22, "#e9ecee")
    zwaai(p, -2.3, .6, .86)
    return p


def trapwagen():
    """Steps on wheels up to a door 2.4 m high; the platform is at +x. He climbs from -x."""
    p = Part()
    L = trap(p, -3.6, .32, 2.40, 1.15, .275, "lak", "#f1f3f2", SUN)
    x = -3.6 + L
    rooster(p, x, x + 1.5, -.62, .62, 2.40)
    for s in (-1, 1):
        reling(p, [(x, s * .62, 2.40), (x + 1.5, s * .62, 2.40)], 1.0, 1.5, "lak", SUN)
    p.box(-3.7, x + 1.2, -.55, .55, .28, .50, "laknieuw", OWNC, .05)
    for s in (-1, 1):
        p.cyls([(x - 1.6, s * .5, .5), (x + .1, s * .5, .5), (x + 1.1, s * .5, .5)], [(x - .1, s * .5, 2.2), (x + .1, s * .5, 2.3), (x + 1.1, s * .5, 2.3)], .05, "lak", "#f1f3f2", 10)
        for xx in (-2.9, x + .5):
            wiel(p, xx, s * .62, .28, .18, "#e9ecee")
        p.box(x + .2, x + 1.0, s * .58 - .01, s * .58 + .01, .60, 1.2, "laknieuw", SUN, .01)
    p.box(x + 1.5, x + 1.62, -.62, .62, 2.26, 2.40, "rubber", INK, .03)
    p.pipe([(-3.7, 0, .4), (-4.5, 0, .36)], .035, "steel", "#767f85", 8)
    return p


def tankwagen():
    """The fuel lorry: a silver tank with bands, a cab, hoses on a reel."""
    p = Part()
    p.box(-4.0, 3.9, -.45, .45, .62, .84, "rubber", "#2a2e33", .03)
    n = 22
    t = np.arange(n) / n * 2 * PI
    ring = np.column_stack([1.12 * np.cos(t), .92 * np.sin(t)])
    x = np.array([-4.1, -3.95, -3.6, 1.35, 1.7, 1.85])
    sc = np.array([.0, .80, 1, 1, .80, .0]) + .001
    p.sweep(np.column_stack([x, x * 0, x * 0 + 1.95]), ring, "steel", "#cdd4d8", up=UP, scale=sc, hard=60)
    for xx in (-3.2, -1.1, 1.0):
        p.sweep([(xx - .06, 0, 1.95), (xx + .06, 0, 1.95)], ring * 1.012, "laknieuw", SUN, up=UP, hard=60)
    for s in (-1, 1):
        q = Part()
        words(q, "KEROSINE", 0, 0, 0, .62, SEA, .02, "laknieuw", 0)
        p.put(q, [(-1.05, s * 1.125, 1.98)], 0 if s > 0 else PI)
        p.box(-3.9, 1.6, s * 1.08 - .05, s * 1.08 + .05, .78, .92, "lak", "#e8ebec", .02)
        p.box(-1.9, -.4, s * 1.02 - .10, s * 1.02 + .10, .45, .85, "laknieuw", SEA, .03)
    p.box(-3.6, 1.2, -.35, .35, 2.84, 2.90, "traanplaat", "#ffffff", 0)
    reling(p, [(-3.6, -.35, 2.88), (1.2, -.35, 2.88), (1.2, .35, 2.88), (-3.6, .35, 2.88)], .55, 1.6, "lak", SUN, kick=False, mid=False, loop=True)
    for xx in (-2.6, -.4):
        p.lathe([(.26, 0), (.26, .10), (.20, .14), (.001, .15)], "steel", ALU, 18, (xx, 0, 2.86))
    # cab
    prof = np.array([(2.1, .72), (4.02, .72), (4.05, 1.55), (3.72, 2.52), (2.1, 2.58)])
    q = Part().plate(prof, (), 1.12, 2.24, "laknieuw", OWNC)
    p.put(q, [(0, 0, 0)], R=np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]]))
    p.quad((3.90, 0, 2.03), (0, -1, 0), unit([-.33, 0, .97]), 1.98, .80, "darkglass", col="#8fb4c0")
    for s in (-1, 1):
        p.quad((3.02, s * 1.128, 2.02), (1 if s > 0 else -1, 0, 0), (0, 0, 1), 1.0, .66, "darkglass", col="#8fb4c0")
        p.pipe([(3.8, s * 1.12, 2.3), (4.0, s * 1.35, 2.35), (4.0, s * 1.35, 1.9)], .018, "rubber", INK, 6)
        p.box(3.94, 4.02, s * 1.35 - .11, s * 1.35 + .11, 1.75, 2.2, "rubber", INK, .02)
    p.box(4.0, 4.10, -.8, .8, .98, 1.38, "rubber", "#202428", .02)
    p.box(3.95, 4.22, -1.14, 1.14, .46, .80, "rubber", "#2a2e33", .05)
    lampen(p, 4.06, .92, 1.18, r=.10)
    zwaai(p, 3.0, 0, 2.58)
    for s in (-1, 1):
        wiel(p, 3.2, s * .95, .50, .28, "#e9ecee")
        wiel(p, -1.9, s * .82, .50, .24, "#e9ecee", dual=True)
        wiel(p, -3.0, s * .82, .50, .24, "#e9ecee", dual=True)
    return p


def duwer():
    """The pushback: low, wide and heavy, with a cab that sticks up like the eyes of a frog, and a bar to the nose wheel."""
    p = Part()
    o = np.array([(-2.6, -1.0), (-2.2, -1.25), (1.6, -1.25), (2.3, -.9), (2.3, .9), (1.6, 1.25), (-2.2, 1.25), (-2.6, 1.0)])
    p.plate(o, (), .98, .66, "laknieuw", OWNC)
    p.plate(o * [.97, .95], (), 1.03, .06, "traanplaat", "#ffffff")
    for k in range(10):
        p.box(-2.0 + k * .37, -1.82 + k * .37, 1.24, 1.262, .52, .82, "laknieuw", INK if k % 2 else SUN, 0)
        p.box(-2.0 + k * .37, -1.82 + k * .37, -1.262, -1.24, .52, .82, "laknieuw", INK if k % 2 else SUN, 0)
    stoel(p, .75, -.62, 1.04)
    stuur(p, 1.32, -.62, 1.52)
    poppetje(p, .75, -.62, 1.14, "#d7f02c", "#ffffff")
    p.box(1.36, 1.75, -1.05, -.2, 1.0, 1.42, "laknieuw", OWNC, .05)
    cabine(p, .35, 1.62, .46, 1.42, 2.15) if False else None
    q = Part()
    cabine(q, .30, 1.62, .46, 1.40, 2.20)
    p.put(q, [(0, -.62, 0)])
    for x in (-1.5, 1.35):
        for s in (-1, 1):
            wiel(p, x, s * 1.02, .46, .34, "#e9ecee")
    lampen(p, 2.3, .72, .74, r=.09)
    lampen(p, -2.58, .7, .74, False)
    zwaai(p, -1.6, .7, 1.03)
    p.pipe([(2.3, 0, .55), (2.7, 0, .46), (5.0, 0, .40)], .05, "lak", RED2, 10)
    p.box(4.9, 5.15, -.30, .30, .34, .46, "lak", RED2, .02)
    return p


def losse():
    d = {}
    for n, k, c in (("KofferA", 0, OWNC), ("KofferB", 1, OWNC), ("KofferC", 2, OWNC)):
        d[n] = koffer(Part(), 0, 0, 0, 0, c, k, 1.12)
    p = Part()                                                           # chocks, joined by a rope
    for s in (-1, 1):
        p.sweep([(s * .34, -.22, 0), (s * .34, .22, 0)], [(-.13, 0), (.13, 0), (.03, .17), (-.03, .17)], "rubber", SUN, up=UP)
    p.pipe([(-.34, .2, .05), (-.1, .32, .012), (.12, .28, .012), (.34, .2, .05)], .012, "touw", "#ffffff", 6)
    d["Blok"] = p
    p = Part()                                                           # cone
    p.box(-.21, .21, -.21, .21, 0, .04, "rubber", "#22262a", .015)
    p.lathe([(.165, .04), (.045, .70), (.03, .72), (.001, .72)], "paint", "#ff5a1f", 20)
    p.lathe([(.132, .24), (.100, .40)], "paint", "#ffffff", 20)
    p.lathe([(.085, .48), (.066, .57)], "paint", "#ffffff", 20)
    d["Kegel"] = p
    p = Part()                                                           # blue lamp beside the taxiway
    p.lathe([(.11, 0), (.10, .03), (.03, .05), (.03, .26), (.06, .28)], "lak", SUN, 14)
    p.lathe([(.06, .28), (.065, .34), (.045, .41), (.001, .43)], "brugbol", "#3a7dff", 14)
    d["Randlamp"] = p
    for n, parts in (("BordA", (("A", "#171b20", SUN), ("09-27", "#ffffff", "#c8261c"))), ("BordB", (("B", SUN, "#171b20"), ("< A", "#171b20", SUN))), ("BordC", (("27 >", "#171b20", SUN),))):
        p = Part()                                                       # signs beside the runway, lit from inside
        w = 1.35
        x = -w * len(parts) / 2
        for t, ink, bg in parts:
            p.box(x + .02, x + w - .02, -.10, .10, .28, 1.02, "lak", "#2b3036", .02)
            for s in (-1, 1):
                q = Part()
                q.box(-w / 2 + .06, w / 2 - .06, .10, .112, .33, .97, "bordlicht", bg, 0)
                words(q, t, 0, .114, .65, .44, ink, .012, "bordlicht", 0, w - .24)
                p.put(q, [(x + w / 2, 0, 0)], 0 if s > 0 else PI)
            for xx in (x + .25, x + w - .25):
                p.cyl((xx, 0, 0), (xx, 0, .3), .04, "lak", SUN, 10)
            x += w
        d[n] = p
    p = Part()                                                           # fence: a panel of 3 m, wire mesh between posts, barbs none
    for x in (0,):
        p.cyl((x, 0, 0), (x, 0, 2.25), .035, "lak", "#3f6b52", 10)
        p.ball((x, 0, 2.27), .045, "lak", "#3f6b52", 10, 6)
    q = np.array([[(0, 0, .05), (0, 0, 2.15)], [(3, 0, .05), (3, 0, 2.15)]], float)
    p.sheet(q, "gaas", "#4d7c60", np.array([[(0, 0), (0, 2.1)], [(3, 0), (3, 2.1)]]), False)
    d["Hek"] = p
    p = Part()                                                           # its rods, for the solid part of the far view
    for z in (.10, .75, 1.4, 2.12):
        p.cyl((0, 0, z), (3, 0, z), .010, "lak", "#4d7c60", 5)
    p.cyl((0, 0, 0), (0, 0, 2.25), .035, "lak", "#3f6b52", 10)
    d["HekStaaf"] = p
    p = Part()                                                           # high mast with a crown of lamps
    p.lathe([(.55, 0), (.55, .25), (.30, .3), (.27, 1.2), (.12, 19.2)], "lak", "#c9ced2", 20)
    p.box(-.30, -.24, -.14, .14, .5, 1.1, "lak", "#8d969c", .01)
    p.pipe([(1.05 * math.cos(a), 1.05 * math.sin(a), 19.0) for a in np.linspace(0, 2 * PI, 25)[:-1]], .05, "lak", "#8d969c", 8, True)
    for k in range(8):
        a = k * PI / 4
        c, s_ = math.cos(a), math.sin(a)
        p.cyl((.12 * c, .12 * s_, 19.1), (1.05 * c, 1.05 * s_, 19.0), .03, "lak", "#8d969c", 6)
        q = Part()
        q.box(-.09, .13, -.26, .26, -.20, .20, "lak", "#3b4248", .02)
        q.box(.13, .14, -.23, .23, -.17, .17, "lamp", "#fff6e2", 0)
        p.put(q, [(1.22 * c, 1.22 * s_, 18.86)], R=rotz(a) @ roty(.75))
    d["Mast"] = p
    p = Part()                                                           # windsock: mast and ring; the sock apart, it turns
    p.lathe([(.16, 0), (.14, .1), (.07, .2), (.05, 6.0)], "lak", "#f1f3f2", 14)
    for k in range(3):
        p.lathe([(.066 - k * .006, 1.2 + k * 1.6), (.062 - k * .006, 2.0 + k * 1.6)], "lak", RED2, 14)
    p.ball((0, 0, 6.02), .09, "knipper", "#ff3a2a", 12, 8)
    d["WindzakMast"] = p
    p = Part()
    t = np.linspace(0, 2 * PI, 25)
    x = np.linspace(0, 3.2, 11)
    P = np.array([[(xx, r * math.cos(a), r * math.sin(a) - .10 * (xx / 3.2) ** 2 * 3.0) for a in t] for xx, r in zip(x, np.linspace(.46, .20, 11))])
    C = np.zeros((10, 24, 4), F)
    for i in range(10):
        C[i] = rgb("#ff6a1f" if (i // 2) % 2 == 0 else "#ffffff")
    p.sheet(P, "vlagdoek" if False else "fabric", C, None, True, two=True)
    p.pipe(np.column_stack([t[:-1] * 0, .47 * np.cos(t[:-1]), .47 * np.sin(t[:-1])]), .02, "steel", ALU, 6, True)
    p.cyls([(0, 0, .47), (0, 0, -.47)], [(-.1, 0, 0), (-.1, 0, 0)], .015, "steel", ALU, 6)
    d["Windzak"] = p
    return d


BRUG = dict(z=2.40, half=1.20, high=2.35)


def koker(p, x0, x1, half, z0, high, col, flank="#dfe5e7", ramen=True):
    """A tube of the bridge along x: ribbed sides with a row of windows, floor, roof."""
    p.box(x0, x1, -half - .08, half + .08, z0 - .20, z0, "lak", "#5c666d", .02)
    p.plate(rect(x0, x1, -half, half), (), z0 + .004, 0, "rubber", "#454d55")
    p.box(x0, x1, -half - .10, half + .10, z0 + high, z0 + high + .16, "lak", col, .03)
    p.box(x0 + .1, x1 - .1, -.08, .08, z0 + high - .03, z0 + high - .005, "lamp", "#ffe9c4", 0)
    for s in (-1, 1):
        for a, b in ((0, .85), (1.75, high)):
            p.box(x0, x1, s * half - .03, s * half + .03, z0 + a, z0 + b, "lak", flank, .005)
        n = max(1, round((x1 - x0) / 1.25))
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n
            p.box(x - .05, x + .05, s * half - .06, s * half + .06, z0, z0 + high, "lak", flank, .01)
            if k < n and ramen:
                p.quad((x + (x1 - x0) / n / 2, s * half, z0 + 1.30), (1 if s > 0 else -1, 0, 0), (0, 0, 1), (x1 - x0) / n - .1, .9, "glass", col="#d9ecee")
        for k in range(int((x1 - x0) / .30)):
            p.box(x0 + .1 + k * .30, x0 + .22 + k * .30, s * (half + .03), s * (half + .055), z0 + .06, z0 + .80, "lak", flank, .004)
        p.box(x0, x1, s * (half + .055), s * (half + .07), z0 + .30, z0 + .52, "lak", SUN, 0)


def brugvast():
    """The fixed part: from the wall of the hall (x 0) to the rotunda, 9 m."""
    p = Part()
    z, w, h = BRUG["z"], BRUG["half"], BRUG["high"]
    koker(p, 0, 5.2, w, z, h, SEA)
    r = 2.0
    a = np.linspace(0, 2 * PI, 33)
    p.lathe([(r + .12, z - .22), (r + .12, z)], "lak", "#5c666d", 32, (6.9, 0, 0))
    p.plate(circle(6.9, 0, r + .12, 32), (), z, .2, "lak", "#5c666d")
    p.plate(circle(6.9, 0, r, 32), (), z + .005, 0, "rubber", "#454d55")
    p.plate(circle(6.9, 0, r + .22, 32), (), z + h + .22, .22, "lak", SEA)
    p.lathe([(.5, 0), (.6, .12), (.001, .16)], "lak", SEA, 20, (6.9, 0, z + h + .20))
    for t in np.arange(0, 2 * PI, PI / 16):
        m = t + PI / 32
        if min(abs(math.remainder(m, 2 * PI)), abs(math.remainder(m - PI, 2 * PI))) < .68:
            continue
        c, s = math.cos(m), math.sin(m)
        q = Part().box(-.03, .03, -.21, .21, 0, .85, "lak", "#dfe5e7", .004)
        q.box(-.03, .03, -.21, .21, 1.75, h, "lak", "#dfe5e7", .004)
        q.box(-.05, .05, -.215, -.17, 0, h, "lak", "#dfe5e7", .004)
        q.quad((0, 0, 1.3), (0, -1, 0), (0, 0, 1), .38, .9, "glass", col="#d9ecee")
        p.put(q, [(6.9 + r * c, r * s, z)], m)
    p.lathe([(.75, 0), (.75, .15), (.42, .25), (.42, z - .5), (.95, z - .22)], "beton", "#ffffff", 28, (6.9, 0, 0))
    return p


def brugschuif():
    """The part that runs out to the plane: origin at the middle of the rotunda; its cab ends at x 16.0. In the game it slides back and forth by 3 m."""
    p = Part()
    z, w, h = BRUG["z"], BRUG["half"] - .12, BRUG["high"] - .10
    koker(p, 1.7, 13.2, w, z + .02, h, "#0b7480")
    # cab: a hood of folds that bends round the door
    p.box(13.2, 15.4, -1.55, 1.75, z - .20, z + .02, "lak", "#5c666d", .02)
    p.plate(rect(13.2, 15.4, -1.5, 1.7), (), z + .026, 0, "rubber", "#454d55")
    p.box(13.2, 15.3, -1.6, 1.8, z + h, z + h + .18, "lak", SEA, .03)
    for y0, y1, s in ((-1.60, -1.52, -1), (1.72, 1.80, 1)):
        p.box(13.2, 15.3, y0, y1, z, z + .95, "lak", "#dfe5e7", .01)
        p.box(13.2, 15.3, y0, y1, z + 1.9, z + h, "lak", "#dfe5e7", .01)
        p.box(13.2, 13.35, y0, y1, z, z + h, "lak", "#dfe5e7", .01)
        p.quad((14.3, (y0 + y1) / 2, z + 1.42), (s, 0, 0), (0, 0, 1), 1.9, .95, "glass", col="#d9ecee")
    for a, b in ((-1.6, -w), (w, 1.8)):
        p.box(13.16, 13.26, a, b, z, z + h, "lak", "#dfe5e7", .01)
    for k in range(5):
        x = 15.3 + k * .16
        g = .06 * (k % 2)
        p.sweep([(x, 0, 0), (x + .15, 0, 0)], np.array([(-1.62 - g, z), (-1.62 - g, z + h + .22 + g), (1.82 + g, z + h + .22 + g), (1.82 + g, z), (1.70 + g, z), (1.70 + g, z + h + .10 + g), (-1.50 - g, z + h + .10 + g), (-1.50 - g, z)])[::-1], "fabric", "#3a444c", up=UP)
    p.box(15.3, 16.0, -1.4, 1.6, z - .14, z + .02, "rubber", "#22262a", .02)
    # the leg: two columns with a wheel each, a motor box, stairs down to the apron
    for s in (-1, 1):
        p.box(10.6, 11.0, s * 1.55 - .2, s * 1.55 + .2, .9, z + .6, "lak", SUN, .03)
        wiel(p, 10.8, s * 1.55, .52, .36, "#e9ecee")
        p.box(10.5, 11.1, s * 1.55 - .28, s * 1.55 + .28, .85, 1.12, "lak", "#5c666d", .03)
    p.box(10.65, 10.95, -1.55, 1.55, 1.2, 1.5, "lak", SUN, .03)
    p.box(10.55, 11.05, -1.2, 1.2, z - .45, z - .2, "lak", "#5c666d", .02)
    zwaai(p, 14.2, .1, z + h + .18)
    zwaai(p, 14.2, -1.2, z - .5)
    p.box(13.4, 13.9, -1.0, -.2, z + .95, z + 1.15, "lak", INK, .02)
    for k in range(4):
        p.box(13.45 + k * .1, 13.51 + k * .1, -.8, -.74, z + 1.15, z + 1.19, "bordlicht", ("#ff3a2a", "#54e08a", "#ffb12e", "#38b6ff")[k], 0)
    return p


DIER = ("muis", "kat", "varken", "paard", "olifant", "dino")


def weegschaal():
    """Scales as big as a house: a plate in the ground, a dial on a post with animals from small to big. The pointer is a part of its own."""
    p = Part()
    p.box(-3.4, 3.4, -2.1, 2.1, -.3, .05, "beton", "#ffffff", .02)
    p.box(-3.1, 3.1, -1.8, 1.8, .03, .075, "traanplaat", "#ffffff", .01)
    for k in range(20):
        p.box(-3.35 + k * .335, -3.18 + k * .335, 1.86, 2.02, .045, .058, "lak", SUN if k % 2 else INK, 0)
        p.box(-3.35 + k * .335, -3.18 + k * .335, -2.02, -1.86, .045, .058, "lak", SUN if k % 2 else INK, 0)
    p.box(-.55, .55, -3.1, -2.5, 0, 2.2, "gloss", SEA, .08)
    q = Part()
    q.lathe([(2.05, -.22), (2.05, .22), (1.92, .26), (1.86, .20)], "gloss", RED2, 56)
    q.lathe([(1.90, .19), (.001, .19)][::-1], "paint", "#fffaf0", 56)
    q.lathe([(.001, -.22), (2.05, -.22)][::1], "gloss", RED2, 56)
    p.put(q, [(0, -2.8, 4.0)], R=STAND @ np.diag([1, 1, 1]))
    y = -2.8 + .215
    for k in range(31):
        a = math.radians(210 - k * 8)
        c, s = math.cos(a), math.sin(a)
        r0 = 1.55 if k % 6 == 0 else 1.66
        w = .035 if k % 6 == 0 else .018
        q = Part().box(r0, 1.80, -.006, .006, -w, w, "paint", INK, 0)
        p.put(q, [(0, y, 4.0)], R=np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]]))
    for k, naam in enumerate(DIER):
        a = math.radians(210 - k * 48)
        q = dier(naam)
        p.put(q, [(1.10 * math.cos(a), y, 4.0 + 1.10 * math.sin(a))], scale=(.36, .44, .48, .54, .60, .64)[k])
    p.box(-2.0, 2.0, -3.0, -2.6, 5.95, 6.1, "gloss", SEA, .03) if False else None
    return p


def dier(n):
    """Flat animals out of round shapes, facing +y, about one unit high."""
    p = Part()
    c = dict(muis="#9aa3a9", kat="#e08a3a", varken="#f59ab0", paard="#8a5a34", olifant="#7f8d98", dino="#4fae4a")[n]
    def e(x, z, rx, rz, col=c, d=.012):
        ell(p, (x, d, z), (rx, .012, rz), col, "paint", 20, 12)
    def b(x, z, w, h, col=c, d=.008):
        p.box(x - w, x + w, d - .006, d + .006, z - h, z + h, "paint", col, .004)
    if n == "dino":
        e(0, 0, .42, .30); e(.42, .42, .20, .16); p.pipe([(.22, .008, .1), (.36, .008, .3), (.42, .008, .42)], .10, "paint", c, 8); p.pipe([(-.3, .008, 0), (-.6, .008, -.12), (-.85, .008, -.02)], .07, "paint", c, 8)
        for x in (-.2, .18): b(x, -.36, .08, .18)
        for k in range(5): p.put(Part().plate(np.array([(-.07, 0), (.07, 0), (0, .15)]), (), .01, .01, "paint", "#ffb21e"), [(-.32 + k * .15, .004, .22 + .05 * math.sin(k))], R=STAND)
        e(.48, .47, .025, .03, INK, .022)
        return p
    body = dict(muis=(.34, .24), kat=(.38, .22), varken=(.44, .30), paard=(.46, .24), olifant=(.50, .36))[n]
    e(0, 0, *body)
    leg = dict(muis=.10, kat=.24, varken=.18, paard=.36, olifant=.30)[n]
    for x in (-body[0] * .6, body[0] * .6): b(x, -body[1] - leg * .4, .06 if n != "olifant" else .10, leg * .6 + .06)
    hx, hz = dict(muis=(.36, .08), kat=(.40, .24), varken=(.46, .10), paard=(.56, .42), olifant=(.56, .16))[n]
    if n == "paard": p.pipe([(.30, .008, .1), (.50, .008, .38)], .11, "paint", c, 8)
    r = dict(muis=.15, kat=.19, varken=.20, paard=.15, olifant=.27)[n]
    e(hx, hz, r * (1.35 if n == "paard" else 1), r)
    if n == "muis": e(hx - .06, hz + .17, .10, .10, "#f3b5c0"); p.pipe([(-.3, .008, 0), (-.55, .008, .1), (-.75, .008, -.05)], .02, "paint", "#f3b5c0", 6)
    if n == "kat":
        for s in (-1, 1): p.put(Part().plate(np.array([(-.07, 0), (.07, 0), (0, .16)]), (), .01, .01, "paint", c), [(hx + s * .10, .004, hz + .14)], R=STAND)
        p.pipe([(-.34, .008, .05), (-.52, .008, .25), (-.46, .008, .45)], .04, "paint", c, 7)
    if n == "varken": e(hx + .17, hz - .02, .07, .08, "#e07a94", .02); p.pipe([(-.42, .008, .05), (-.52, .008, .12), (-.48, .008, .2), (-.56, .008, .22)], .02, "paint", c, 6)
    if n == "paard": p.pipe([(-.44, .008, .08), (-.58, .008, -.1), (-.56, .008, -.3)], .05, "paint", "#3a2416", 7); p.pipe([(.26, .02, .2), (.40, .02, .46), (.52, .02, .58)], .05, "paint", "#3a2416", 7)
    if n == "olifant": p.pipe([(hx + .2, .008, .1), (hx + .36, .008, -.12), (hx + .32, .008, -.38), (hx + .42, .008, -.44)], .06, "paint", c, 8); e(hx - .12, hz + .02, .17, .23, "#97a5b0", .022); p.pipe([(hx + .14, .02, -.02), (hx + .28, .02, -.1)], .025, "paint", "#ffffff", 6)
    e(hx + r * .35, hz + r * .25, .025, .03, INK, .034)
    return p


def wijzer():
    p = Part()
    o = np.array([(-.09, -.30), (.09, -.30), (.05, 1.30), (0, 1.52), (-.05, 1.30)])
    p.put(Part().plate(o, (), .04, .03, "gloss", RED2), [(0, 0, 0)], R=STAND)
    p.put(Part().lathe([(.16, 0), (.16, .07), (.10, .11), (.001, .12)], "gloss", INK, 24), [(0, .01, 0)], R=STAND)
    return p


def staf():
    """A wand of light for whoever shows a plane its place: handle at z 0."""
    p = Part()
    p.cyl((0, 0, -.12), (0, 0, .04), .022, "rubber", INK, 10)
    p.lathe([(.028, .04), (.034, .07), (.034, .46), (.02, .50), (.001, .51)], "bordlicht", "#ff7a1a", 14)
    return p


def bouw():
    d = dict(Trekker=trekker, KarLeeg=lambda: kar(0), KarHalf=lambda: kar(1), KarVol=lambda: kar(2), Laadband=laadband, Trapwagen=trapwagen, Tankwagen=tankwagen, Duwer=duwer,
             BrugVast=brugvast, BrugSchuif=brugschuif, Weegschaal=weegschaal, WeegWijzer=wijzer, Staf=staf)
    d.update(losse())
    return d


loose("Weegschaal", "Tankwagen", "Laadband", "Trekker", "Duwer", "Trapwagen", "Mast", "KofferC")


def foto(obs, out, put):
    x = 0
    for n, y, dx in (("Trekker", 0, 3.6), ("KarHalf", 0, 4.0), ("KarVol", 0, 4.0), ("KarLeeg", 0, 5), ("Laadband", 0, 7.5), ("Tankwagen", 0, 8), ("Duwer", 0, 7)):
        put(n, -x, y)
        x += dx if n != "KarLeeg" else 6
    put("Trapwagen", -9, 6)
    for k, n in enumerate(("KofferA", "KofferB", "KofferC", "Kegel", "Blok", "Randlamp", "BordA", "BordB", "BordC", "Staf")):
        put(n, 2 - k * 1.7 - (max(0, k - 5) * 1.5), 4.4)
    put("BrugVast", -10, -20)
    put("BrugSchuif", -10 + 6.9, -20)
    put("Weegschaal", -22, 9)
    put("WeegWijzer", -22, 9 - 2.8 + .24, 4.0)
    for k in range(5):
        put("Hek", 8 - k * 3 - 3, -9)
        put("HekStaaf", 8 - k * 3 - 3, -9)
    put("WindzakMast", 12, -9)
    put("Windzak", 12, -9, 5.7)
    put("Mast", 16, -14)
    to_blender(Part().box(-120, 120, -90, 90, -.2, 0, "stone", "#a9adaf", 0), "grond", material)
    stage(0)
    beeld(out / "w1.png", (9, 11, 3.4), (-6, 0, 1.2), 30)
    beeld(out / "w2.png", (-12, 13, 3.4), (-24, 0, 1.2), 30)
    beeld(out / "w3.png", (14, -6, 4.4), (-1, -19, 2.6), 26)
    beeld(out / "w4.png", (-19, 19, 2.6), (-22, 6, 3.2), 32)
    beeld(out / "w5.png", (-2, 8.2, 1.9), (-5, 4.2, .5), 30)
    beeld(out / "w6.png", (10, -28, 2.4), (13, -9, 7), 24)


if __name__ == "__main__":
    go(bouw(), foto)
