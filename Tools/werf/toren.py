"""The control tower of the airfield: a white house, a tall shaft, a gallery round a room of glass where he walks in, the lift, the double slide full of air,
and the two fire engines that make the gate of water. Metres; x east, y south, z 0 the ground; the middle of the tower is the origin.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P toren.py -- [--only A,B] [--foto DIR]
The numbers are those of IslandToren.h."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

WIT, ROOD, GEEL, BLAUW, GROEN, ORANJE, ROZE, DONKER, NACHT, LUCHT = "#f4f3ee", "#e2362b", "#ffc62b", "#2f7fd0", "#3aa655", "#ff7a1f", "#ff7fae", "#2a2f35", "#1b2f57", "#8fd0ef"
D, RING, KAMER = 20.5, 7.0, 4.6
LX, LY = 3.4, 7.95
R0 = np.random.default_rng(31)


def rond(a, r, z=0.):
    return np.array([r * math.cos(a), r * math.sin(a), z])


def Rz(a):
    return rotz(a)


def soft(k):
    k = np.clip(k, 0, 1)
    return k * k * (3 - 2 * k)


def baan(q, side=0.):
    """The middle of the slide (Toren::Down), `side` metres to the right of who comes down."""
    def m(q):
        q = np.asarray(q, float)
        k = np.clip(q / .30, 0, 1)
        n = 1 - k
        X, Y = (-2.95, -4.6, -7.2, -11.2), (5.95, 9.3, 13.6, 13.6)
        b = lambda c: n**3 * c[0] + 3 * n * n * k * c[1] + 3 * n * k * k * c[2] + k**3 * c[3]
        far = np.maximum(0, (q - .30) / .70)
        z = .32 + (D - .32) * (1 - soft((q - .03) / .93)) + .42 * np.sin(q * 18.85) * np.sin(PI * np.clip(q, 0, 1))
        return np.stack([b(X) - far * 26., b(Y), z], -1)
    c, a, b = m(q), m(np.maximum(0, np.asarray(q) - .01)), m(np.minimum(1, np.asarray(q) + .01))
    d = (b - a)[..., :2]
    d = d / np.linalg.norm(d, axis=-1, keepdims=True)
    c[..., 0] -= d[..., 1] * side
    c[..., 1] += d[..., 0] * side
    return c


def raam(p, m, n, w, h, col="#8fb8c8", kader=WIT, spijl=1):
    """A window in a wall at m, looking to n (flat)."""
    n = unit(np.array(n, float))
    a = math.atan2(n[1], n[0])
    q = Part()
    q.box(-.02, .05, -w / 2, w / 2, -h / 2, h / 2, "darkglass", col, 0)
    for s in (-1, 1):
        q.box(-.02, .11, s * w / 2 - .05, s * w / 2 + .05, -h / 2 - .05, h / 2 + .05, "laknieuw", kader, .012)
    q.box(-.02, .11, -w / 2 - .05, w / 2 + .05, h / 2 - .02, h / 2 + .08, "laknieuw", kader, .012)
    q.box(-.02, .20, -w / 2 - .12, w / 2 + .12, -h / 2 - .10, -h / 2 + .01, "laknieuw", kader, .015)
    for k in range(1, spijl + 1):
        y = -w / 2 + w * k / (spijl + 1)
        q.box(.03, .09, y - .03, y + .03, -h / 2, h / 2, "laknieuw", kader, .008)
    p.put(q, [tuple(m)], R=Rz(a))


def huis(p):
    """The house at its foot: two floors of white with an orange belt, windows in the walls, a door with a roof, and life on its roof."""
    S, H = 5.0, 4.4
    p.box(-S - .12, S + .12, -S - .12, S + .12, -.1, .34, "steenrond", "#a9a497", .03)
    p.prism(rrect(-S, S, -S, S, .55, 6), .30, H - .28, "laknieuw", WIT)
    p.prism(rrect(-S - .05, S + .05, -S - .05, S + .05, .58, 6), 1.72, 2.16, "laknieuw", ORANJE)
    p.prism(rrect(-S - .16, S + .16, -S - .16, S + .16, .66, 6), H - .30, H - .02, "laknieuw", WIT)
    p.prism(rrect(-S + .15, S - .15, -S + .15, S - .15, .5, 6), H - .06, H, "steenrond", "#8d8a83")
    for x in (-3.5, -1.9, 1.9, 3.5):
        raam(p, (x, -S, 3.1), (0, -1), 1.15, 1.15)
        raam(p, (x, S, 3.1), (0, 1), 1.15, 1.15) if x < 1 else None
    for y in (-3.3, -1.1, 1.1, 3.3):
        for s in (-1, 1):
            raam(p, (s * S, y, 3.1), (s, 0), 1.3, 1.15)
            raam(p, (s * S, y, 1.05), (s, 0), 1.3, .95) if y * s > 0 else None
    # the door to the runway
    p.box(-1.25, 1.25, -S - .10, -S + .1, .30, 2.72, "laknieuw", ORANJE, .04).box(-1.05, 1.05, -S - .14, -S, .32, 2.52, "darkglass", "#a7c7d2", 0)
    for x in (-1.05, 0, 1.05):
        p.box(x - .045, x + .045, -S - .18, -S, .32, 2.55, "laknieuw", WIT, .01)
    for s in (-1, 1):
        p.cyl((s * .16, -S - .22, 1.0), (s * .16, -S - .22, 1.7), .022, "staal", ALU, 8)
    p.prism(rrect(-1.9, 1.9, -S - 1.5, -S + .1, .35, 6), 2.78, 2.95, "laknieuw", WIT).prism(rrect(-1.94, 1.94, -S - 1.54, -S + .1, .37, 6), 2.83, 2.90, "laknieuw", ORANJE)
    for s in (-1, 1):
        p.cyl((s * 1.7, -S - 1.3, 0), (s * 1.7, -S - 1.3, 2.8), .045, "laknieuw", WIT, 12).lathe([(.13, 0), (.09, .06), (.05, .10)], "laknieuw", DONKER, 14, (s * 1.7, -S - 1.3, 0)).cyl((s * 1.0, -S - .75, 2.765), (s * 1.0, -S - .75, 2.785), .10, "glow", rgb("#fff0d2", 1.), 16)
    write_on(p, "TOREN", (0, -S - 1.55, 3.02), (-1, 0, 0), (0, 0, 1), .46, .07, "laknieuw", NACHT)
    p.box(-1.4, 1.4, -S - 1.35, -S - .12, 0, .05, "rubber", "#33373b", .01)
    # flower boxes, a bench, the bicycle of the man who works here
    for x in (-3.0, 3.0):
        p.box(x - 1.1, x + 1.1, -S - .62, -S - .16, 0, .42, "laknieuw", ORANJE, .03)
        for i in range(13):
            q = (x - .95 + .158 * i, -S - .39 + R0.uniform(-.10, .10), .50 + R0.uniform(0, .13))
            p.ball((q[0], q[1], .44), .10, "fabric", "#4d8f43", 7, 5).ball(q, .065, "laknieuw", [ROOD, GEEL, ROZE, WIT][i % 4], 7, 5)
    # on the roof: two machines for cool air, a hatch, pipes, a railing
    for x, y in ((-3.5, 3.4), (3.6, -3.3)):
        p.box(x - .75, x + .75, y - .55, y + .55, H, H + .95, "laknieuw", "#d9dcd9", .04).cyl((x, y, H + .95), (x, y, H + 1.0), .42, "laknieuw", DONKER, 24)
        for k in range(5):
            p.box(x - .70, x + .70, y - .57, y - .55, H + .15 + .15 * k, H + .21 + .15 * k, "laknieuw", DONKER, 0)
    p.pipe([(-3.5, 2.8, H + .3), (-3.5, 1.2, H + .3), (-2.6, .4, H + .3)], .09, "staal", ALU, 10)
    k = S - .2
    reling(p, [(-k, -k, H), (k, -k, H), (k, k, H), (-k, k, H)], .8, 1.6, "laknieuw", ORANJE, .022, False, True, True)


def schacht(p):
    """The shaft: eight sides that taper, a ladder of round windows, ribs that open out like a flower under the gallery."""
    def r(z):
        return 2.85 - .45 * soft((z - 4) / 12)
    zz = np.linspace(4.3, D - 2.4, 9)
    P = np.array([[rond(PI / 8 + k * PI / 4, r(z) / math.cos(PI / 8), z) for k in range(9)] for z in zz])
    for k in range(8):
        p.sheet(P[:, k:k + 2], "laknieuw", WIT, None, False, flip=True)
    # belts of orange, the name of the island running up, windows with light in them
    for z0, z1 in ((6.0, 6.5), (6.8, 6.95), (15.5, 16.0), (15.05, 15.2)):
        Q = np.array([[rond(PI / 8 + k * PI / 4, (r(z) + .03) / math.cos(PI / 8), z) for k in range(9)] for z in (z0, z1)])
        for k in range(8):
            p.sheet(Q[:, k:k + 2], "laknieuw", ORANJE, None, False, flip=True)
        for z, d in ((z0, 1), (z1, -1)):
            a = np.array([[rond(PI / 8 + k * PI / 4, (r(z) + e) / math.cos(PI / 8), z) for k in range(9)] for e in ((.03, -.02) if d > 0 else (-.02, .03))])
            p.sheet(a, "laknieuw", ORANJE, None, False, flip=True)
    for i, z in enumerate((8.3, 10.2, 12.1, 14.0)):
        for a in ((PI / 2 if i % 2 else 0), (-PI / 2 if i % 2 else PI)):
            c = rond(a, r(z) - .02, z)
            n = rond(a, 1.)
            p.cyl(c, c + n * .12, .56, "laknieuw", ORANJE, 32).cyl(c + n * .02, c + n * .14, .44, "darkglass", "#ffe3a6", 30)
    # the flower: a funnel and sixteen ribs
    prof = [(r(D - 2.4) / math.cos(PI / 8) * .97, D - 2.7), (2.75, D - 2.35), (3.5, D - 1.75), (4.9, D - 1.05), (6.5, D - .62), (6.86, D - .52)]
    p.lathe(prof, "laknieuw", WIT, 64)
    for k in range(16):
        a = 2 * PI * k / 16
        path = [rond(a, x + .02, z - .02) for x, z in prof[1:]]
        p.pipe(path, .085, "laknieuw", ORANJE if k % 2 else WIT, 8)
        if k % 2 == 0:
            q = rond(a + PI / 16, 5.7, D - .84)
            p.cyl(q, q - [0, 0, .06], .16, "glow", rgb("#ffe9c0", 1.), 16)


def galerij(p):
    """The gallery: a floor of plates with grip, an edge of blocks, a railing he can look through at any height."""
    p.lathe([(6.86, D - .52), (RING, D - .50), (RING, D - .02), (RING - .04, D), (.001, D)], "laknieuw", "#c9cbc6", 72)
    n = 48
    for k in range(n):
        a0, a1 = 2 * PI * k / n, 2 * PI * (k + 1) / n
        P = np.array([[rond(a, RING + .012, z) for a in np.linspace(a0, a1, 3)] for z in (D - .47, D - .05)])
        p.sheet(P, "laknieuw", ORANJE if k % 2 else WIT, None, True, flip=True)
    for r0, r1, c in ((4.95, 5.05, ORANJE), (6.35, 6.45, ORANJE)):
        p.lathe([(r1, D + .001), (r1, D + .012), (r0, D + .012), (r0, D + .001)], "laknieuw", c, 72)
    for k in range(24):                                          # the joints of the plates
        a = 2 * PI * k / 24
        p.put(Part().box(5.1, 6.3, -.012, .012, D, D + .008, "laknieuw", "#8f918d", 0), R=Rz(a))
    R = RING - .12
    gaps = ((1.060, .17), (2.031, .285))
    t0 = [g[0] + g[1] for g in gaps]
    t1 = [gaps[1][0] - gaps[1][1], gaps[0][0] - gaps[0][1] + 2 * PI]
    for a0, a1 in zip(t0, t1):
        t = np.linspace(a0, a1, max(4, int((a1 - a0) * 9)))
        for h, rr in ((1.12, .045), (.80, .02), (.56, .02), (.32, .02)):
            p.pipe([rond(q, R, D + h) for q in t], rr, "laknieuw", ORANJE if h > 1 else WIT, 10 if h > 1 else 6)
        p.pipe([rond(q, R, D + .08) for q in t], .05, "laknieuw", WIT, 6)
        m = max(2, int(round((a1 - a0) * R / 1.25)))
        for q in np.linspace(a0, a1, m + 1):
            p.cyl(rond(q, R, D), rond(q, R, D + 1.12), .035, "laknieuw", WIT, 8)
    # two lamps on the railing by the slide, a wind vane like a little plane, the great binoculars
    for s in (-1, 1):
        q = rond(2.031 + s * .285, R, D + 1.12)
        p.ball(q + [0, 0, .12], .13, "glow", rgb("#ffd36a", 1.), 14, 9)
    c = np.array([-2.6 - .35, -5.75 - .62, D])
    d = unit(np.array([math.cos(-2.0), math.sin(-2.0), 0]))
    p.lathe([(.22, 0), (.20, .05), (.06, .10), (.05, 1.05), (.10, 1.10), (.001, 1.12)], "laknieuw", ROOD, 18, c)
    s = np.array([-d[1], d[0], 0])
    for e in (-1, 1):
        a = c + [0, 0, 1.24] + s * e * .10
        p.cyl(a - d * .26, a + d * .10, .075, "laknieuw", ROOD, 16).cyl(a + d * .10, a + d * .34, .075, "laknieuw", ROOD, 16, .115).cyl(a + d * .33, a + d * .345, .10, "darkglass", "#9fd6ef", 16).cyl(a - d * .34, a - d * .26, .055, "rubber", DONKER, 14)


def kamer(p):
    """The room of glass, seen from outside and inside: the low wall, the posts, the ceiling with its lamps, the roof."""
    N, G = 12, 3.6
    def hoek(k, r, z):
        return rond(PI / 12 + PI / 6 * k, r / math.cos(PI / 12), z)
    for k in range(N):
        i = (k + 1) % N                                        # pane i lies between the corners k and k + 1
        a, b = hoek(k, KAMER, D), hoek(k + 1, KAMER, D)
        n = rond(PI / 6 * i, 1.)
        out = .42                                              # how far the glass leans out
        A, B = hoek(k, KAMER + out, D + G), hoek(k + 1, KAMER + out, D + G)
        if i != 3:
            f = .85 / G
            a1, b1 = a + (A - a) * f, b + (B - b) * f
            for s, col in ((.06, WIT), (-.06, "#dfe6e6")):
                P = np.array([[a + n * s, b + n * s], [a1 + n * s, b1 + n * s]])
                p.sheet(P, "laknieuw", col, None, False, flip=s > 0)
            p.sheet(np.array([[a1 + n * .10, b1 + n * .10], [a1 - n * .10, b1 - n * .10]]), "laknieuw", ORANJE, None, False, flip=True)
            p.cyl(a1 + n * .10, b1 + n * .10, .045, "laknieuw", ORANJE, 8).cyl(a1 - n * .10, b1 - n * .10, .045, "laknieuw", ORANJE, 8)
        p.cyl(a - [0, 0, .0], A, .075, "laknieuw", WIT, 10)
    # over the door a beam and a lamp with an arrow down
    p.box(-1.2, 1.2, 4.72, 4.90, D + 2.55, D + 2.85, "laknieuw", ORANJE, .03)
    # ceiling: dark blue with stars of light and a ring
    p.lathe([(.001, D + G), (5.1, D + G)], "laknieuw", "#24406e", 48)
    p.pipe([rond(a, 2.65, D + G - .06) for a in np.linspace(0, 2 * PI, 49)[:-1]], .055, "glow", rgb("#fff0d8", 1.), 10, True)
    for k in range(26):
        a, r = R0.uniform(0, 2 * PI), R0.uniform(.5, 4.4)
        if abs(r - 2.65) > .25:
            p.ball(rond(a, r, D + G - .01), R0.uniform(.02, .045), "glow", rgb("#d6ecff", 1.), 7, 4)
    # the roof: an edge of red and white blocks, a cap, hatches, masts
    p.lathe([(5.1, D + G), (5.65, D + G + .08), (5.78, D + G + .18)], "laknieuw", WIT, 72)
    for k in range(36):
        a0, a1 = 2 * PI * k / 36, 2 * PI * (k + 1) / 36
        P = np.array([[rond(a, 5.78, z) for a in np.linspace(a0, a1, 3)] for z in (D + G + .18, D + G + .72)])
        p.sheet(P, "laknieuw", ROOD if k % 2 else WIT, None, True, flip=True)
    p.lathe([(5.78, D + G + .72), (5.60, D + G + .80), (3.5, D + G + .92), (3.4, D + G + .96), (3.4, D + G + 2.2), (3.25, D + G + 2.36), (1.2, D + G + 2.55), (.9, D + G + 2.6), (.9, D + G + 3.2), (.001, D + G + 3.2)], "laknieuw", WIT, 64)
    p.lathe([(3.43, D + G + 1.35), (3.43, D + G + 1.80)], "laknieuw", ORANJE, 64)
    for k in range(8):
        a = PI / 8 + k * PI / 4
        q = rond(a, 3.4, D + G + 1.57)
        p.cyl(q, q + rond(a, .10), .17, "glow", rgb("#ffe6b0", 1.), 16)
    for x, y, h, s in ((-2.3, 1.6, 3.6, 1), (2.4, 1.4, 2.8, -1), (.3, 2.6, 2.2, 1)):
        z = D + G + 2.4
        p.cyl((x, y, z - .3), (x, y, z + h), .035, "laknieuw", WIT, 8)
        for j in range(3):
            p.cyl((x - .34 + .06 * j, y, z + h * (.55 + .13 * j)), (x + .34 - .06 * j, y, z + h * (.55 + .13 * j)), .016, "staal", ALU, 6)
        p.ball((x, y, z + h + .06), .085, "glow", rgb("#ff3a22", 1.), 12, 8)


def werkplek(p):
    """Inside: desks in a bow along the north, round screens with planes on them, the great button, a microphone, chairs, a table with the airfield on it."""
    # the carpet
    p.lathe([(4.45, D + .002), (4.45, D + .02), (.001, D + .02)], "fabric", "#355d9a", 48)
    p.lathe([(1.35, D + .021), (1.35, D + .026), (1.18, D + .026), (1.18, D + .021)], "fabric", GEEL, 40)
    for k in range(-2, 3):
        a = -PI / 2 + k * .52
        q = Part()                                              # x outward, y along the glass
        w = .98
        q.box(-.40, .40, -w, w, .0, .10, "laknieuw", DONKER, .01).box(-.30, .40, -w, w, .10, .74, "laknieuw", WIT, .02)
        q.box(-.46, .42, -w, w, .74, .80, "plank", "#c99a63", .015)
        for s in (-1, 1):
            q.box(-.33, -.28, s * .5 - .40, s * .5 + .40, .16, .68, "laknieuw", LUCHT if k % 2 else ORANJE, .02).cyl((-.36, s * .5 - .16, .56), (-.36, s * .5 + .16, .56), .016, "staal", ALU, 8)
        # a panel that slopes, full of knobs and lamps
        n = unit(np.array([-.5, 0, 1.]))
        P = np.array([[(-.06, -w + .06, .80), (-.06, w - .06, .80)], [(.36, -w + .06, 1.02), (.36, w - .06, 1.02)]])
        q.sheet(P, "laknieuw", "#39424c", None, False, two=True)
        q.box(.34, .40, -w + .06, w - .06, .80, 1.03, "laknieuw", "#39424c", .01)
        for i in range(9):
            for j in range(2):
                y, u = -w + .20 + .20 * i, .10 + .15 * j
                if k == 0 and abs(y) < .42:
                    continue
                c = np.array([-.06 + u, y, .80 + u * .524])
                if (i + j) % 3 == 0:
                    q.cyl(c, c + n * .035, .034, "laknieuw", [ROOD, GEEL, GROEN, BLAUW][(i + k) % 4], 12)
                elif (i + j) % 3 == 1:
                    q.box(c[0] - .03, c[0] + .03, y - .045, y + .045, c[2], c[2] + .03, "glow", rgb(["#59ff8a", "#ffcf4a", "#ff6a5a", "#6ad0ff"][(i * 2 + j + k) % 4], .8), .004)
                else:
                    q.cyl(c, c + n * .07, .010, "staal", ALU, 6).ball(c + n * .08, .020, "laknieuw", WIT, 8, 5)
        # the screen: round for the radar, wide for the runway
        if k in (-2, -1, 1, 2):
            z, x = 1.36, .30
            R = roty(-.16)
            m = Part()
            if k in (-1, 1):
                m.cyl((0, 0, 0), (.10, 0, 0), .37, "laknieuw", DONKER, 36).cyl((-.012, 0, 0), (0, 0, 0), .33, "glow", rgb("#0b3a22", .7), 36)
                for rr in (.11, .22, .32):
                    m.pipe([(-.016, rr * math.cos(t), rr * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]], .004, "glow", rgb("#3fe07c", 1.), 5, True)
                t = .7 * k
                m.sheet(np.array([[(-.018, 0, 0), (-.018, 0, 0)], [(-.018, .32 * math.cos(t), .32 * math.sin(t)), (-.018, .32 * math.cos(t + .5), .32 * math.sin(t + .5))]]), "glow", rgb("#2fbf66", .8), None, False, two=True)
                for y, zz in ((.12, .09), (-.18, .05), (.05, -.2), (-.07, .24)):
                    m.box(-.024, -.018, y - .022, y + .022, zz - .008, zz + .008, "glow", rgb("#d7ffe2", 1.), 0).box(-.024, -.018, y - .007, y + .007, zz - .026, zz + .026, "glow", rgb("#d7ffe2", 1.), 0)
            else:
                m.box(0, .07, -.52, .52, -.30, .30, "laknieuw", DONKER, .02).box(-.012, 0, -.48, .48, -.26, .26, "glow", rgb("#123b66", .7), 0)
                m.box(-.020, -.012, -.44, .44, -.05, .05, "glow", rgb("#58626b", .6), 0)
                for i in range(7):
                    m.box(-.026, -.02, -.40 + .13 * i, -.34 + .13 * i, -.008, .008, "glow", rgb("#ffffff", .9), 0)
                m.box(-.026, -.02, -.12, .06, .02, .045, "glow", rgb("#ffcf4a", 1.), 0).box(-.026, -.02, -.05, -.01, -.05, .12, "glow", rgb("#ffcf4a", 1.), 0)
            m.cyl((.05, 0, -.30), (.05, 0, -.56), .03, "staal", ALU, 8)
            q.put(m, [(x - .30 + .12, 0, z)], R=R)
        p.put(q, [tuple(rond(a, 3.72, D))], R=Rz(a))
    # the button: a drum with stripes and arrows, right in the middle before the runway
    c = np.array([0, -3.36, D + .80])
    for i in range(24):
        a0, a1 = 2 * PI * i / 24, 2 * PI * (i + 1) / 24
        P = np.array([[c + rond(a, .33, z) for a in np.linspace(a0, a1, 3)] for z in (0, .16)])
        p.sheet(P, "laknieuw", GEEL if i % 2 else DONKER, None, True, flip=True)
    p.lathe([(.33, .16), (.31, .19), (.24, .19)], "laknieuw", ALU, 36, c)
    p.lathe([(.24, .19), (.24, .16), (.001, .16)], "laknieuw", DONKER, 30, c)
    # the microphone on its swan's neck, a pair of ears beside it
    m = rond(-.60, 3.45, D + .80)
    d = rond(-.60, 1.)
    p.lathe([(.12, 0), (.11, .03), (.03, .05), (.001, .05)], "laknieuw", DONKER, 18, m)
    p.pipe([m + [0, 0, .03], m + [0, 0, .28] + d * .02, m + [0, 0, .40] - d * .10, m + [0, 0, .40] - d * .26], .012, "staal", ALU, 8)
    p.ball(m + [0, 0, .40] - d * .31, .062, "rubber", DONKER, 14, 10).cyl(m + [0, 0, .40] - d * .24, m + [0, 0, .40] - d * .27, .05, "laknieuw", ROOD, 14)
    # chairs
    for a, r, turn, col in ((-2.45, 2.65, .3, ROOD), (-.95, 2.75, -.25, BLAUW)):
        q = Part()
        for i in range(5):
            t = 2 * PI * i / 5
            q.cyl((0, 0, .12), rond(t, .32, .07), .022, "laknieuw", DONKER, 8).ball(rond(t, .32, .045), .045, "rubber", DONKER, 8, 6)
        q.cyl((0, 0, .1), (0, 0, .46), .035, "staal", ALU, 10).box(-.25, .25, -.25, .25, .46, .56, "fabric", col, .05).box(-.31, -.22, -.23, .23, .62, 1.12, "fabric", col, .045).box(-.29, -.25, -.04, .04, .5, .7, "laknieuw", DONKER, .01)
        p.put(q, [tuple(rond(a, r, D + .02))], R=Rz(a + turn))
    # the round table with the airfield in small: two runways, a tower, three planes
    t = np.array([0, .9, D + .02])
    p.lathe([(.34, 0), (.32, .05), (.09, .08), (.08, .66), (.20, .72), (.95, .74), (.97, .77), (.95, .80), (.001, .80)], "plank", "#c99a63", 40, t)
    p.lathe([(.90, .801), (.90, .815), (.001, .815)], "fabric", "#7fb765", 40, t)
    p.box(-.78, .78, .84, .96, D + .835, D + .842, "laknieuw", "#4a5058", 0)
    for i in range(9):
        p.box(-.70 + .17 * i, -.62 + .17 * i, .893, .907, D + .842, D + .845, "laknieuw", WIT, 0)
    p.cyl((.18, 1.18, D + .83), (.18, 1.18, D + 1.02), .028, "laknieuw", WIT, 10).cyl((.18, 1.18, D + 1.02), (.18, 1.18, D + 1.08), .055, "laknieuw", ORANJE, 12)
    for x, y, a, col in ((-.35, .90, 0., ROOD), (.40, .62, 2.4, BLAUW), (-.10, 1.30, -.8, GEEL)):
        q = Part().cyl((-.10, 0, .035), (.09, 0, .035), .018, "laknieuw", col, 10).ball((.09, 0, .035), .018, "laknieuw", WIT, 8, 6).box(-.02, .035, -.11, .11, .034, .042, "laknieuw", WIT, .003).box(-.10, -.07, -.045, .045, .036, .042, "laknieuw", WIT, .002).box(-.105, -.075, -.004, .004, .036, .085, "laknieuw", col, .002)
        p.put(q, [(x, y, D + .842)], R=Rz(a))
    # a plane that hangs from the ceiling, mugs, papers, a fern, a coat stand with a yellow coat, a clock over the door
    q = Part().lathe([(.001, -.75), (.05, -.72), (.13, -.35), (.17, .1), (.16, .45), (.08, .62), (.001, .66)], "laknieuw", ROOD, 24).cyl((0, 0, .66), (0, 0, .72), .05, "laknieuw", GEEL, 12)
    v = Part().put(q, R=np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))
    v.box(.05, .42, -1.05, 1.05, .15, .20, "laknieuw", WIT, .02).box(.08, .40, -1.05, 1.05, -.16, -.12, "laknieuw", WIT, .02).box(-.74, -.52, -.36, .36, .0, .03, "laknieuw", WIT, .01).box(-.76, -.54, -.015, .015, .0, .36, "laknieuw", ROOD, .01)
    for y in (-.8, .8):
        for x in (.12, .34):
            v.cyl((x, y, -.13), (x, y, .16), .012, "laknieuw", DONKER, 6)
    v.box(.70, .72, -.30, .30, -.03, .03, "plank", HOUT_, .008).cyl((0, 0, .1), (0, 0, .62), .006, "staal", ALU, 5)
    p.put(v, [(1.6, 2.2, D + 2.95)], R=Rz(.9))
    for a, r, col in ((-2.2, 3.35, WIT), (-1.05, 3.32, GEEL), (-.42, 3.42, ROOD)):
        c = rond(a, r, D + .80)
        p.lathe([(.001, 0), (.04, 0), (.043, .10), (.036, .10), (.034, .02), (.001, .02)], "laknieuw", col, 16, c)
    for a, r, tw in ((-2.35, 3.36, .2), (-1.9, 3.34, -.3), (-1.2, 3.34, .5)):
        c = rond(a, r, D + .802)
        for i in range(3):
            p.put(Part().box(-.105, .105, -.15, .15, 0, .004, "laknieuw", "#fbfaf4", 0), [(c[0], c[1], c[2] + .005 * i)], R=Rz(a + tw + .25 * i))
    c = np.array([3.55, 1.95, D])
    p.lathe([(.18, 0), (.24, .36), (.26, .38), (.22, .38), (.20, .32), (.001, .32)], "laknieuw", ORANJE, 24, c)
    for i in range(14):
        a, h, r = 2.4 * i, R0.uniform(.55, 1.0), R0.uniform(.25, .5)
        path = np.array([c + [0, 0, .3], c + rond(a, r * .35, .3 + h * .8), c + rond(a, r * .8, .3 + h), c + rond(a, r * 1.15, .3 + h * .82)])
        s = np.array([-math.sin(a), math.cos(a), 0]) * .055
        p.sheet(np.stack([path - s * np.array([[.4], [1], [1], [.1]]), path + s * np.array([[.4], [1], [1], [.1]])], 1), "fabric", ["#4f9a4a", "#3d8442", "#69ad55"][i % 3], None, True, two=True)
    c = np.array([-3.6, 1.9, D])
    p.lathe([(.22, 0), (.20, .04), (.03, .07), (.025, 1.78), (.001, 1.8)], "plank", HOUT_, 16, c)
    for i in range(4):
        a = PI / 2 * i + .4
        p.pipe([c + [0, 0, 1.62], c + rond(a, .14, 1.66), c + rond(a, .20, 1.78)], .014, "plank", HOUT_, 6)
    p.lathe([(.001, .74), (.21, .72), (.20, .95), (.17, 1.45), (.07, 1.60), (.001, 1.62)], "fabric", GEEL, 18, c)
    p.lathe([(.001, 1.80), (.17, 1.80), (.17, 1.83), (.11, 1.84), (.10, 1.95), (.001, 1.97)], "laknieuw", WIT, 20, c)


HOUT_ = "#a9794a"


def toren():
    p = Part()
    huis(p)
    schacht(p)
    galerij(p)
    kamer(p)
    liftschacht(p)
    glijsteun(p)
    return p


def binnen():
    p = Part()
    werkplek(p)
    return p


def liftschacht(p):
    """Two tall posts with a lattice behind, a wheel on top, and the bridge from the lift to the gallery."""
    H = D + 2.6
    for s in (-1, 1):
        x = LX + s * 1.16
        p.box(x - .09, x + .09, LY - .09, LY + .09, 0, H, "laknieuw", WIT, .015).box(x - .20, x + .20, LY - .20, LY + .20, 0, .14, "steenrond", "#a9a497", .02)
        for k in range(10):
            z = 1.1 + 2.1 * k
            p.box(x - .10, x + .10, LY - .10, LY + .10, z, z + .5, "laknieuw", ORANJE, .012)
    y = LY + 1.12
    for s in (-1, 1):
        p.box(LX + s * .8 - .05, LX + s * .8 + .05, y - .05, y + .05, 0, H, "laknieuw", WIT, .01)
        for z in np.arange(2.7, H, 3.2):
            p.cyl((LX + s * .8, y, z), (LX + s * 1.16, LY, z), .03, "laknieuw", WIT, 6)
    z = np.arange(2.7, H - 1, 1.6)
    for i in range(len(z) - 1):
        s = 1 if i % 2 else -1
        p.cyl((LX - s * .8, y, z[i]), (LX + s * .8, y, z[i + 1]), .025, "laknieuw", ORANJE, 6)
    p.box(LX - 1.35, LX + 1.35, LY - .25, y + .1, H, H + .18, "laknieuw", ORANJE, .02)
    p.cyl((LX - .10, LY + .3, H + .62), (LX + .10, LY + .3, H + .62), .42, "laknieuw", ROOD, 28).cyl((LX - .14, LY + .3, H + .62), (LX + .14, LY + .3, H + .62), .12, "staal", ALU, 14)
    for s in (-1, 1):
        p.box(LX + s * .22 - .04, LX + s * .22 + .04, LY + .1, LY + .5, H + .15, H + .72, "laknieuw", WIT, .01)
    # the bridge
    p.box(LX - .95, LX + .95, RING - 1.0, LY - 1.02, D - .14, D, "laknieuw", "#c9cbc6", .01)
    for s in (-1, 1):
        x, y0 = LX + s * .98, RING - (1.68 if s > 0 else .62)      # each side begins at the round railing: no gap to slip through
        for h in (1.10, .62):
            p.cyl((x, y0, D + h), (x, LY - .9, D + h), .032, "laknieuw", ORANJE, 8)
        for yy in (y0, LY - .9):
            p.cyl((x, yy, D), (x, yy, D + 1.10), .032, "laknieuw", WIT, 8)
    # the plate on the ground with arrows up, and a board
    p.lathe([(1.45, 0), (1.42, .03), (.001, .03)], "laknieuw", GEEL, 36, (LX, LY, 0)).lathe([(1.12, .031), (1.12, .036), (.001, .036)], "laknieuw", "#4a5058", 36, (LX, LY, 0))
    for s in (-1, 1):
        x = LX + s * 1.16
        p.put(Part().prism([(-.16, -.02), (0, .16), (.16, -.02), (.06, -.02), (.06, -.2), (-.06, -.2), (-.06, -.02)], 0, .03, "glow", rgb("#59ff8a", 1.)), [(x, LY + .11, 1.75)], R=np.array([[1., 0, 0], [0, 0, 1.], [0, 1., 0]]))


def glijsteun(p):
    """What carries the slide: two towers of tube on the ground and an arm from the shaft."""
    for u in (.47, .66):
        c = baan(u)
        top = c[2] - .55
        for sx in (-1, 1):
            for sy in (-1, 1):
                p.cyl((c[0] + sx * .5, c[1] + sy * 1.4, 0), (c[0] + sx * .42, c[1] + sy * 1.2, top), .07, "laknieuw", WIT, 10).cyl((c[0] + sx * .5, c[1] + sy * 1.4, 0), (c[0] + sx * .5, c[1] + sy * 1.4, .1), .17, "steenrond", "#a9a497", 12)
        n = max(2, int(top / 2.2))
        for i in range(n):
            z0, z1 = top * i / n, top * (i + 1) / n
            for sx in (-1, 1):
                s = 1 if (i + (sx > 0)) % 2 else -1
                p.cyl((c[0] + sx * .48, c[1] - s * 1.32, z0 + .1), (c[0] + sx * .45, c[1] + s * 1.26, z1), .032, "laknieuw", ORANJE, 6)
            for sy in (-1, 1):
                p.cyl((c[0] - .46, c[1] + sy * 1.3, z1), (c[0] + .46, c[1] + sy * 1.3, z1), .032, "laknieuw", ORANJE, 6)
        p.box(c[0] - .55, c[0] + .55, c[1] - 1.7, c[1] + 1.7, top - .06, top + .10, "laknieuw", WIT, .02)
    c = baan(.17)
    d = unit(np.array([c[0], c[1], 0]))
    for s in (-.5, .5):
        n = np.array([-d[1], d[0], 0]) * s
        p.cyl(d * 2.4 + n + [0, 0, 13.6], c + n - [0, 0, .5], .08, "laknieuw", WIT, 10)


def glij():
    """The slide itself, full of air: two lanes, blue and pink, with fat yellow sides that bulge between their seams."""
    p = Part()
    n = 150
    u = np.linspace(0, 1, n)
    long = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(baan(u), axis=0), axis=1))])
    seam = np.abs(np.sin(PI * long / 1.25))
    for side, col in ((-.86, BLAUW), (.86, ROZE)):                # the floor of a lane
        rows = []
        for w in np.linspace(-.72, .72, 9):
            c = baan(u, side + w)
            c[:, 2] += -.07 + .055 * seam**.5 - .05 * (1 - (w / .72)**2)
            rows.append(c)
        P = np.stack(rows, 1)
        p.sheet(P, "gloss", col, None, True)
        for q in np.arange(.06, .95, .075):                        # arrows down
            m, e, z = baan(q, side), baan(q + .012, side), np.array([0, 0, .045])
            d = unit(e - m)
            w = unit(baan(q, side + .3) - m)
            for k in (-1, 1):
                P = np.array([[m + w * k * .34 - d * .30, m + d * .10], [m + w * k * .34 - d * .06, m + d * .34]]) + z
                p.sheet(P, "gloss", WIT, None, False, two=True)
    for side, col, r in ((-1.80, GEEL, .30), (0., ORANJE, .20), (1.80, GEEL, .30)):
        c = baan(u, side)
        c[:, 2] += .12 if side else .02
        a = np.arange(18) / 18 * 2 * PI
        p.sweep(c, np.stack([np.cos(a), np.sin(a)], 1) * r, "gloss", col, True, False, True, up=(0, 0, 1), hard=80, scale=.90 + .12 * seam**.45)
    # the belly: seven fat tubes side by side
    for k, side in enumerate(np.linspace(-1.45, 1.45, 5)):
        c = baan(u, side)
        c[:, 2] -= .44                                             # deep enough: at .30 the white tubes came up through the floor of the lanes
        a = np.arange(14) / 14 * 2 * PI
        p.sweep(c, np.stack([np.cos(a) * .42, np.sin(a) * .24], 1), "gloss", BLAUW if k % 2 == 0 else WIT, True, False, True, up=(0, 0, 1), hard=80, scale=.92 + .10 * seam**.45)
    # an arch over the beginning, with the word on it, and the mat at the end
    b = baan(.035)
    d = baan(.05) - baan(.02)
    d = unit(np.array([d[0], d[1], 0]))
    s = np.array([-d[1], d[0], 0])
    t = np.linspace(0, PI, 25)
    arch = np.array([b + s * 2.05 * math.cos(q) + [0, 0, .1 + 2.55 * math.sin(q)**.8] for q in t])
    q = np.arange(16) / 16 * 2 * PI
    p.sweep(arch, np.stack([np.cos(q), np.sin(q)], 1) * .27, "gloss", ROOD, True, False, True, hard=80, scale=.92 + .10 * np.abs(np.sin(np.linspace(0, 9 * PI, 25)))**.5)
    for k in range(5):                                             # stars on the arch
        c = arch[4 + 4 * k] - d * .29
        p.ball(c, .13, "glow", rgb("#ffe680", 1.), 10, 7)
    e = baan(1.)
    p.prism(rrect(e[0] - 3.4, e[0] + .4, e[1] - 2.3, e[1] + 2.3, .5, 6), .0, .13, "gloss", GEEL).prism(rrect(e[0] - 3.1, e[0] + .4, e[1] - 2.0, e[1] + 2.0, .4, 6), .13, .15, "gloss", ORANJE)
    return p


def glas():
    """The panes, and the glass over the desks: see-through, single sheets."""
    p = Part()
    G, out = 3.6, .42
    def hoek(k, r, z):
        return rond(PI / 12 + PI / 6 * k, r / math.cos(PI / 12), z)
    for k in range(12):
        i = (k + 1) % 12
        if i == 3:
            continue
        a, b, A, B = hoek(k, KAMER, D), hoek(k + 1, KAMER, D), hoek(k, KAMER + out, D + G), hoek(k + 1, KAMER + out, D + G)
        f = .85 / G
        p.sheet(np.array([[a + (A - a) * f, b + (B - b) * f], [A, B]]), "glass", "#cfe6ee", None, False, flip=True)
    return p


def knop():
    """The great red button (origin its rim on the desk)."""
    return Part().lathe([(.225, 0), (.225, .07), (.20, .13), (.12, .17), (.001, .185)], "glowpaint", rgb("#ff1d10", .85), 40)


def blusser():
    """An airfield fire engine, big and friendly: eight wheels, a nose of glass, a cannon on the roof that points at the sky. Ahead is +x, the mouth of the cannon at (2.8, 0, 4.3)."""
    p = Part()
    G_, R_ = "#d9e021", ROOD
    # the body: a side view, pulled wide, with a waist
    def dwars(pts, y0, y1, col, mat="laknieuw"):
        q = Part().prism(pts, y0, y1, mat, col)
        p.put(q, R=np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]]))
    dwars([(-3.75, .62), (3.35, .62), (3.72, .95), (3.74, 1.45), (3.60, 1.55), (-3.75, 1.55)], -1.32, 1.32, G_)
    dwars([(-3.75, 1.55), (1.35, 1.55), (1.35, 3.0), (-3.60, 3.0), (-3.75, 2.85)], -1.32, 1.32, G_)
    dwars([(1.35, 1.55), (3.60, 1.55), (3.12, 2.95), (2.95, 3.05), (1.35, 3.05)], -1.27, 1.27, G_)
    # red belts, the glass of the cabin all round
    for s in (-1, 1):
        y = s * 1.325
        p.box(-3.74, 3.55, min(y, y + s * .012), max(y, y + s * .012), 1.42, 1.66, "laknieuw", R_, 0).box(-3.74, 1.3, min(y, y + s * .012), max(y, y + s * .012), 1.72, 1.78, "laknieuw", WIT, 0)
        P = np.array([[(1.62, s * 1.285, 1.80), (3.36, s * 1.285, 1.80)], [(1.62, s * 1.285, 2.78), (3.05, s * 1.285, 2.78)]])
        p.sheet(P, "darkglass", "#35505e", None, False, two=True)
        p.box(2.28, 2.36, min(s * 1.28, s * 1.30), max(s * 1.28, s * 1.30), 1.66, 2.85, "laknieuw", G_, .004)
        # shutters, handles, a ladder, a hose reel behind an open shutter
        for i in range(3):
            x0 = -3.45 + 1.55 * i
            p.box(x0, x0 + 1.38, min(s * 1.30, s * 1.335), max(s * 1.30, s * 1.335), 1.90, 2.82, "laknieuw", "#c3c9cc", .01)
            for k in range(8):
                p.box(x0 + .03, x0 + 1.35, min(s * 1.33, s * 1.345), max(s * 1.33, s * 1.345), 1.95 + .11 * k, 1.965 + .11 * k, "laknieuw", "#8d959a", 0)
            p.box(x0 + .5, x0 + .88, min(s * 1.33, s * 1.37), max(s * 1.33, s * 1.37), 1.93, 1.97, "laknieuw", DONKER, .008)
        write_on(p, "BRANDWEER", (-1.35, s * 1.337, 1.47), (1, 0, 0) if s > 0 else (-1, 0, 0), (0, 0, 1), .17, .012, "laknieuw", WIT)
        for x in (-2.95, -1.75, 1.25, 2.55):
            wiel(p, x, s * 1.14, .60, .42, GEEL)
            a = np.linspace(.12, PI - .12, 11)                   # the arches over the wheels
            p.sheet(np.array([[(x + r * math.cos(t), s * 1.335, .60 + r * math.sin(t)) for t in a] for r in (.66, .76)]), "rubber", DONKER, None, True, two=True)
        p.box(3.0, 3.32, min(s * 1.34, s * 1.62), max(s * 1.34, s * 1.62), 2.15, 2.62, "laknieuw", DONKER, .03)
    # the nose: a great window, lamps for eyes, a bumper that smiles
    P = np.array([[(3.525, -1.16, 1.80), (3.525, 1.16, 1.80)], [(3.185, -1.16, 2.80), (3.185, 1.16, 2.80)]])
    p.sheet(P, "darkglass", "#35505e", None, False, two=True)
    p.pipe([(3.30, -.5, 2.45), (3.50, -.1, 1.90)], .014, "rubber", DONKER, 6).pipe([(3.30, .5, 2.45), (3.50, .1, 1.90)], .014, "rubber", DONKER, 6)
    for s in (-1, 1):
        c = np.array([3.70, s * .88, 1.18])
        p.cyl(c - [.06, 0, 0], c + [.06, 0, 0], .235, "laknieuw", WIT, 28).cyl(c + [.05, 0, 0], c + [.085, 0, 0], .19, "glow", rgb("#fff4d8", .9), 26).cyl(c + [.08, 0, 0], c + [.10, 0, 0], .075, "laknieuw", DONKER, 18)
    p.pipe([(3.80, 1.0 * math.sin(t), .78 + .14 * (1 - math.cos(t))) for t in np.linspace(-1.3, 1.3, 15)], .06, "laknieuw", R_, 10)
    p.box(3.2, 3.78, -1.25, 1.25, .48, .66, "laknieuw", DONKER, .05)
    # lights and the roof: beacons, a rail, the cannon on its ring
    for s in (-1, 1):
        p.box(2.35, 2.75, s * 1.0 - .20, s * 1.0 + .20, 3.05, 3.09, "laknieuw", DONKER, .01).lathe([(.13, .04), (.13, .18), (.10, .25), (.001, .27)], "knipper", rgb("#2f7bff", 1.), 18, (2.55, s * 1.0, 3.05)).lathe([(.12, .0), (.12, .16), (.09, .22), (.001, .24)], "knipper", rgb("#2f7bff", 1.), 18, (-3.5, s * 1.05, 3.0))
        p.cyl((-3.3, s * 1.2, 3.22), (1.0, s * 1.2, 3.22), .022, "staal", ALU, 8)
        for x in np.linspace(-3.3, 1.0, 5):
            p.cyl((x, s * 1.2, 2.98), (x, s * 1.2, 3.22), .02, "staal", ALU, 6)
    p.lathe([(.52, 0), (.52, .10), (.40, .14), (.34, .34), (.001, .36)], "laknieuw", R_, 28, (1.75, 0, 3.05))
    d = unit(np.array([.62, 0, .78]))
    a, m = np.array([1.86, 0, 3.40]), np.array([2.8, 0, 4.3])
    d = unit(m - a)
    p.ball(a, .24, "laknieuw", R_, 20, 12).cyl(a, a + d * .55, .15, "laknieuw", R_, 20, .12).cyl(a + d * .55, m - d * .16, .10, "staal", ALU, 18, .085).cyl(m - d * .20, m, .10, "laknieuw", DONKER, 20, .135)
    for s in (-1, 1):
        p.cyl(a + [0, s * .22, -.05], a + [0, s * .22, .0] + d * .5, .035, "staal", ALU, 8)
    # behind: a ladder, two lamps, stripes that warn
    for s in (-1, 1):
        p.cyl((-3.80, s * .28, .8), (-3.80, s * .28, 2.95), .026, "staal", ALU, 8).box(-3.79, -3.74, s * 1.1 - .1, s * 1.1 + .1, 1.0, 1.32, "glow", rgb("#ff3a2a", .7), .01)
    for z in np.arange(.95, 2.9, .32):
        p.cyl((-3.80, -.28, z), (-3.80, .28, z), .02, "staal", ALU, 6)
    return p


def slang():
    """A hose on the ground from the engine to a hydrant (origin the engine's middle; ahead is +x)."""
    p = Part()
    t = np.linspace(0, 1, 60)
    P = np.stack([-3.6 - 1.9 * t, 1.0 + 1.1 * np.sin(t * 9.0) * (1 - t) + .5 * t, .085 + .55 * np.clip(1 - t * 9, 0, 1)**2 + .30 * np.clip((t - .93) / .07, 0, 1)], 1)
    p.pipe(P, .065, "fabric", "#d8c9a0", 10)
    c = (-5.6, 1.5, 0)
    p.lathe([(.24, 0), (.24, .06), (.15, .08), (.15, .62), (.18, .66), (.18, .72), (.12, .82), (.001, .86)], "laknieuw", ROOD, 22, c)
    for a in (0, PI):
        d = rond(a, 1.)
        p.cyl(np.array(c) + d * .13 + [0, 0, .46], np.array(c) + d * .25 + [0, 0, .46], .075, "laknieuw", GEEL, 14)
    return p


def pui():
    """The street side of the old terminal, 24 m wide: its model has one black slab there. Five deep windows with what goes along on a journey.
    Origin: the middle of the terminal; the street is at +y; the slab ends at y 7.30, the posts of the canopy begin at y 8.90."""
    from terminal import koffer, ell
    p = Part()
    Y0, Y1, TOP, HOUT = 7.31, 8.56, 3.10, "#c98f55"
    p.box(-12.1, 12.1, Y0, Y1 + .06, -.05, .50, "mosaic", "#0f8f9c", .02).box(-12.1, 12.1, Y0, Y1 + .02, .50, .56, "wood", HOUT, .01)
    p.box(-12.1, 12.1, Y0, Y0 + .04, .56, TOP, "laknieuw", LUCHT, 0).box(-12.1, 12.1, Y0, Y1 + .10, TOP, TOP + .26, "laknieuw", GEEL, .03)
    p.box(-11.9, 11.9, Y1 - .34, Y1 - .22, TOP - .05, TOP - .01, "lamp", "#ffe3b8", 0)
    xs = np.linspace(-12.0, 12.0, 6)
    for x in xs:
        p.box(x - .10, x + .10, Y1 - .10, Y1 + .08, .0, TOP, "laknieuw", WIT, .02)
    for x in xs[1:-1]:
        p.box(x - .04, x + .04, Y0, Y1 - .1, .56, TOP, "laknieuw", WIT, 0)
    # hills, clouds and a sun along the whole back wall, as cut paper one before the other
    for k, (col, z, h, w, f) in enumerate((("#7cc7a0", .95, .34, 1.1, .3), ("#3f9f6d", .76, .26, 1.7, 1.7))):
        x = np.linspace(-11.98, 11.98, 180)
        top = z + h * (.5 + .5 * np.sin(x * w + f)) * (.7 + .3 * np.sin(x * .43 + f))
        P = np.array([[(a, Y0 + .07 + .05 * k, zz) for zz in (.56, t)] for a, t in zip(x, top)])
        p.sheet(P, "laknieuw", col, None, False, flip=True)
    def cloud(x, z, s):
        for k, (dx, dz, r) in enumerate(((0, 0, .30), (.32, -.05, .22), (-.32, -.06, .23), (.12, .13, .22))):
            p.cyl((x + dx * s, Y0 + .05, z + dz * s), (x + dx * s, Y0 + .10 + .012 * k, z + dz * s), r * s, "laknieuw", WIT, 28)
    for x, z, s in ((-10.9, 2.55, 1.0), (-7.2, 2.35, 1.2), (-3.6, 2.7, .9), (1.1, 2.62, 1.1), (5.2, 2.40, 1.0), (8.4, 2.66, 1.2), (11.1, 2.25, .9)):
        cloud(x, z, s)
    M = (xs[1:] + xs[:-1]) / 2
    Y = (Y0 + Y1) / 2 - .02
    # 1: a mountain of suitcases with a bear on top
    kleur = (ROOD, GEEL, BLAUW, GROEN, ORANJE, ROZE, "#8a4fbf", "#0f8f9c")
    for k, (dx, z, kind, yaw) in enumerate(((-1.45, .56, 1, .1), (-.55, .56, 0, -.12), (.40, .56, 1, .08), (1.35, .56, 0, .15), (-1.0, 1.10, 2, .2), (-.10, 1.18, 1, -.1), (.85, 1.06, 1, .12), (-.02, 1.66, 2, .05))):
        koffer(p, M[0] + dx, Y - .02 * (k % 3), z, yaw, kleur[k], kind, 1.12)
    b = (M[0] - 1.02, Y, 1.62)
    ell(p, (b[0], b[1], b[2] + .20), (.21, .18, .24), "#a86a35", "fabric", 16, 10), ell(p, (b[0], b[1], b[2] + .56), (.18, .17, .17), "#a86a35", "fabric", 16, 10), ell(p, (b[0], b[1] + .15, b[2] + .52), (.09, .08, .07), "#f0d2a0", "fabric", 12, 8)
    for sx in (-1, 1):
        p.ball((b[0] + sx * .14, b[1], b[2] + .71), .065, "fabric", "#a86a35", 12, 8).ball((b[0] + sx * .065, b[1] + .155, b[2] + .60), .022, "gloss", DONKER, 8, 6)
        ell(p, (b[0] + sx * .22, b[1] + .06, b[2] + .26), (.07, .07, .16), "#a86a35", "fabric", 10, 8), ell(p, (b[0] + sx * .12, b[1] + .20, b[2] + .05), (.08, .15, .08), "#a86a35", "fabric", 10, 8)
    # 2: the globe, with three little planes round it
    c = np.array([M[1], Y, 1.86])
    p.lathe([(.46, .56), (.42, .64), (.09, .74), (.06, 1.36)], "laknieuw", ROOD, 28, (c[0], c[1], 0)).ball(c, .56, "gloss", "#2f8fdc", 40, 24)
    for k in range(16):
        a, h, r = R0.uniform(0, 2 * PI), R0.uniform(-.75, .85), R0.uniform(.16, .30)
        o = np.array([math.cos(a) * math.sqrt(1 - h * h), math.sin(a) * math.sqrt(1 - h * h), h])
        ell(p, c + o * (.575 - r * .72), (r, r, r * .72) if abs(h) > .6 else (r, r, r), "#4fb35a" if k % 4 else "#f2e2b0", "gloss", 14, 8)
    a = np.linspace(0, 2 * PI, 49)
    p.pipe([c + np.array([math.cos(t) * .70, math.sin(t) * .22, math.sin(t) * .52]) for t in a[:-1]], .012, "laknieuw", WIT, 6, True)
    def vliegtuigje(at, yaw, s, col, wing, roll=0.):
        q = Part()
        ell(q, (0, 0, 0), (.62, .11, .12), col, "gloss", 18, 10), ell(q, (.05, 0, .0), (.14, .72, .025), wing, "gloss", 14, 8), ell(q, (-.52, 0, .03), (.09, .26, .02), wing, "gloss", 12, 6), ell(q, (-.54, 0, .15), (.10, .02, .16), wing, "gloss", 10, 8)
        ell(q, (.30, 0, .08), (.12, .075, .06), "#24384a", "gloss", 12, 8)
        p.put(q, [at], R=rotz(yaw) @ rotx(roll), scale=s)
    for t, col in ((.4, WIT), (2.4, GEEL), (4.5, ROZE)):
        vliegtuigje(c + np.array([math.cos(t) * .70, math.sin(t) * .22, math.sin(t) * .52]), PI if t > 3 else 0., .30, col, ROOD if col != ROZE else BLAUW)
    # 3: the middle window: a big plane of tin that comes out of a cloud, and the word
    vliegtuigje((M[2] + .05, Y + .04, 1.84), 0., 1.62, WIT, ROOD, 1.12)
    p.cyl((M[2] - .4, Y, 1.8), (M[2] - .4, Y, TOP), .008, "steel", "#cfd5d8", 5).cyl((M[2] + .5, Y, 1.75), (M[2] + .5, Y, TOP), .008, "steel", "#cfd5d8", 5)
    for dx, r in ((-1.75, .30), (-1.45, .24), (-2.0, .22), (-1.6, .20)):
        p.ball((M[2] + dx, Y, .80 + r * .4), r, "fabric", WIT, 18, 10)
    # 4: penguins in a row with their cases, on their way to the snow
    for k in range(4):
        x, h = M[3] - 1.5 + .92 * k, (.52, .43, .43, .30)[k]
        ell(p, (x, Y, .56 + h * .95), (h * .52, h * .48, h * .95), NACHT, "gloss", 20, 14), ell(p, (x, Y + h * .13, .56 + h * .86), (h * .40, h * .42, h * .76), WIT, "gloss", 18, 12)
        ell(p, (x, Y, .56 + h * 2.05), (h * .38, h * .36, h * .36), NACHT, "gloss", 18, 12), p.cyl((x, Y + h * .30, .56 + h * 2.02), (x, Y + h * .64, .56 + h * 1.96), h * .10, "gloss", ORANJE, 10, h * .02)
        for sx in (-1, 1):
            ell(p, (x + sx * h * .22, Y + h * .22, .56 + .03), (h * .16, h * .26, .035), ORANJE, "gloss", 12, 6), p.ball((x + sx * h * .15, Y + h * .285, .56 + h * 2.17), h * .075, "gloss", WIT, 10, 7).ball((x + sx * h * .15, Y + h * .345, .56 + h * 2.17), h * .035, "gloss", DONKER, 8, 5)
        p.lathe([(h * .30, .56 + h * 1.72), (h * .42, .56 + h * 1.78), (h * .30, .56 + h * 1.86)], "fabric", kleur[k], 20, (x, Y, 0))
        koffer(p, x + .44, Y + .08, .56, .1, kleur[(k + 3) % 8], k % 2, .62 if k < 3 else .42)
    # 5: a clock as big as a wheel, a parasol, a ball and a bucket: on their way to the sun
    c = (M[4] - 1.15, Y - .15, 1.95)
    p.cyl((c[0], c[1] - .06, c[2]), (c[0], c[1] + .06, c[2]), .62, "laknieuw", ROOD, 44).cyl((c[0], c[1] + .05, c[2]), (c[0], c[1] + .08, c[2]), .54, "laknieuw", WIT, 44)
    for k in range(12):
        t = k * PI / 6
        p.ball((c[0] + .44 * math.sin(t), c[1] + .085, c[2] + .44 * math.cos(t)), .035 if k % 3 else .055, "laknieuw", NACHT, 8, 5)
    p.cyl((c[0], c[1] + .095, c[2]), (c[0] - .20, c[1] + .095, c[2] + .20), .026, "laknieuw", NACHT, 6).cyl((c[0], c[1] + .095, c[2]), (c[0] + .02, c[1] + .095, c[2] + .40), .018, "laknieuw", NACHT, 6).cyl((c[0], Y - .1, .56), (c[0], Y - .1, 1.36), .05, "laknieuw", ROOD, 10)
    x = M[4] + .75
    p.cyl((x, Y, .56), (x + .16, Y, 2.55), .025, "wood", HOUT, 8)
    for k in range(12):
        p.lathe([(.56, 2.24), (.46, 2.38), (.26, 2.50), (.02, 2.56)], "fabric", GEEL if k % 2 else ORANJE, 4, (x + .15, Y, 0), 38., (k * PI / 6, (k + 1) * PI / 6), .56)
    for k in range(6):
        p.lathe([(max(.002, .30 * math.sin(t)), -.30 * math.cos(t)) for t in np.linspace(0, PI, 13)], "gloss", (ROOD, WIT, BLAUW, WIT, GEEL, WIT)[k], 5, (x + .75, Y + .12, .87), 80., (k * PI / 3, (k + 1) * PI / 3))
    p.lathe([(.13, .56), (.19, .88), (.20, .88), (.20, .91), (.17, .91), (.12, .60)], "gloss", BLAUW, 24, (x - .45, Y + .20, 0)).pipe([(x - .45 + .19 * math.cos(t), Y + .20, .90 + .20 * math.sin(t)) for t in np.linspace(0, PI, 12)], .012, "laknieuw", WIT, 6)
    # sand under the parasol
    ell(p, (x + .2, Y - .02, .56), (1.25, .50, .09), "#f0d9a0", "stone", 28, 8)
    return p


def puiglas():
    g = Part()
    xs = np.linspace(-12.0, 12.0, 6)
    for a, b in zip(xs, xs[1:]):
        g.quad(((a + b) / 2, 8.54, 1.83), (1, 0, 0), (0, 0, 1), b - a - .22, 2.52, "glass", col="#d9ecee")
    return g


def bouw():
    return dict(Toren=toren, TorenBinnen=binnen, TorenGlas=glas, TorenGlij=glij, TorenKnop=knop, TorenBlusser=blusser, TorenSlang=slang, Pui=pui, PuiGlas=puiglas)


loose("Toren", "TorenBinnen", "TorenGlas", "TorenGlij", "TorenBlusser", "PuiGlas")


def foto(obs, out, put):
    def al(name, *a):
        if name in obs:
            return put(name, *a)
    for n in ("Toren", "TorenBinnen", "TorenGlas", "TorenGlij"):
        al(n, 0, 0, 0)
    al("TorenKnop", 0, -3.36, D + .97)
    al("TorenBlusser", 5, -57 + 25.9, 0, -PI / 2)
    al("TorenSlang", 5, -57 + 25.9, 0, -PI / 2)
    al("TorenBlusser", 5, -57 - 25.9, 0, PI / 2)
    al("Pui", 60, 0, 0), al("PuiGlas", 60, 0, 0)
    z = Part()
    z.box(-200, 200, -200, 200, -.6, 0, "turf", "#8fa58a", 0).box(-200, 200, -76, -38, 0, .01, "steenrond", "#6a6d70", 0)
    to_blender(z.pack(), "gras", material)
    stage(-.6)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    beeld(out / "t1.png", (-30, 44, 14), (-6, 4, 11), 26)
    beeld(out / "t2.png", (22, -34, 6), (0, 0, 13), 26)
    beeld(out / "t3.png", (.6, 3.9, D + 1.62), (-.1, -3.4, D + 1.15), 20)
    beeld(out / "t4.png", (-9.5, 11.5, D + 3.6), (-1.5, 3.5, D + .6), 26)
    beeld(out / "t5.png", (14, -36, 2.4), (4.8, -31, 2.0), 28)
    beeld(out / "t6.png", (-1.5, -1.0, D + 1.6), (.6, -4, D + .9), 24)
    if "Pui" in obs:
        setattr(bpy.context.scene.view_settings, "exposure", -2.2)
        beeld(out / "p1.png", (60, 24, 1.7), (60, 8, 1.7), 26, (1600, 620))
        beeld(out / "p2.png", (55, 13.5, 1.5), (52.5, 8, 1.6), 22)
        beeld(out / "p3.png", (65, 13.5, 1.5), (67.5, 8, 1.6), 22)
        if "Toren" not in obs:
            return
    beeld(out / "t7.png", (-44, 15.5, 2.0), (-20, 13, 7), 26)


if __name__ == "__main__":
    go(bouw(), foto)
