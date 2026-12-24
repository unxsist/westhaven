"""The meadow opposite the fair, in Blender: giant bowling, the board that throws them up, the plank over the water, the rope over the mud,
the little bowling hall and the gate. Made with the kit of the fair (Tools/park/base.py), so that it is one family with it.
usage: blender -b --python build.py -- [fbx] [shots [name ...]]
fbx: write Art/Spel/SM_Spel*.fbx and stats.json, imported by Tools/ImportSpel.py.
Every part stands in the frame that IslandSpelWeide.h gives its toy: x ahead, y to the right, z up, metres."""
import sys
from pathlib import Path
HERE_ = Path(__file__).resolve().parent
sys.path.append(str(HERE_)); sys.path.insert(0, str(HERE_.parent / "park"))
from base import *
from rides import cut, smooth
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

# The same numbers as in IslandSpelWeide.h and IslandSpelPins.cpp.
HIGH, RUN, HALF, BALL_R = 3., 34., 4.2, 1.1
END = RUN + 4.3 * HIGH
SHIGH, SRUN, SHALF, SBALL, LANE2 = .38, 11., .53, .108, -1.9
SEND = SRUN + 4.3 * SHIGH
ARM_, LOW, TOP = 2.7, .34, 1.36
FAR, DISCY, DISCZ, DISCR = 8.5, 1.75, 2.15, .42
EDGE = 2.5
SKIN, INK, WHITE_ = "#fff8ea", "#1c1f26", "#ffffff"
MUD, MUDD = "#6b4322", "#4d2f17"
rng = np.random.default_rng(7)


def star(n=5, r=1., k=.46, at=(0., 0.)):
    return np.array([(at[0] + math.sin(i * PI / n) * (r if i % 2 == 0 else r * k), at[1] + math.cos(i * PI / n) * (r if i % 2 == 0 else r * k)) for i in range(2 * n)])[::-1]


def rays(p, r0, r1, z, cols, n=16, mat="gloss", at=(0., 0.)):
    for i in range(n):
        a = (i + np.linspace(0, 1, 4)) / n * 2 * PI
        o = np.stack([np.cos(a), np.sin(a)], 1)
        p.plate(np.concatenate([o * r0, o[::-1] * r1]) [::-1] + at if r0 > 0 else np.concatenate([[(0., 0.)], o * r1]) + at, (), z, 0, mat, cols[i % len(cols)], under=False)


def tubes(p, a, b, r, seg, cols, mat="gloss", squash=1.):
    """A long inflated cushion in coloured pieces, with a waist between every two."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = np.linalg.norm(b - a); n = max(1, int(round(L / seg))); d = (b - a) / L
    right = unit(np.cross(d, (0, 0, 1.)))
    t = np.linspace(0, 1, 9)
    prof = [(r * (1. - .16 * abs(2 * q - 1.) ** 5), (q - .5) * L / n) for q in t]
    one = Part(); one.lathe([(r * .55, -.5 * L / n)] + prof + [(r * .55, .5 * L / n)], mat, WHITE_, 16, hard=60)
    R = np.stack([right, np.cross(d, right), d], 1)
    for k in range(n):
        q = Part(); q.lathe([(r * .55, -.5 * L / n)] + prof + [(r * .55, .5 * L / n)], mat, cols[k % len(cols)], 16, hard=60)
        p.put(q, [a + d * (k + .5) * L / n], R=R)


# ---------------------------------------------------------------- the pins, three metres high and one centimetre high alike
def pin(face):
    p = Part()
    P = [(.0001, 0), (.060, 0), (.070, .006), (.078, .03), (.112, .115), (.140, .19), (.155, .27), (.157, .33), (.150, .39), (.132, .45), (.108, .52), (.090, .58), (.072, .64), (.0625, .70), (.0615, .74), (.066, .79), (.075, .84), (.0835, .895), (.084, .925), (.075, .960), (.052, .985), (.024, .998), (.0001, 1.)]
    q = np.array(P) * HIGH
    # The stripes are a part of the turned shape: pieces of the same line in another colour.
    s = np.concatenate([np.linspace(a, b, 5)[:-1] for a, b in zip(q[:-1], q[1:])] + [q[-1:]])
    k = np.arange(len(q)); fine = np.linspace(0, len(q) - 1, 118)
    sx, sz = props.curve(np.column_stack([q[:, 0], q[:, 1], q[:, 1] * 0]), 118)[:, :2].T
    band = lambda z: RED if .600 < z / HIGH < .642 or .672 < z / HIGH < .714 else SKIN
    i = 0
    while i < len(sx) - 1:
        c = band((sz[i] + sz[i + 1]) / 2); j = i + 1
        while j < len(sx) - 1 and band((sz[j] + sz[j + 1]) / 2) == c:
            j += 1
        p.lathe(np.column_stack([np.maximum(sx[i:j + 1], 1e-4), sz[i:j + 1]]), "gloss", c, 40, hard=70)
        i = j
    radius = lambda z: float(np.interp(z, sz, sx))
    # Its face looks at the ball that comes: towards -x.
    def on(y, z, out=0.):
        r = radius(z) + out
        return np.array([-math.sqrt(max(1e-6, r * r - y * y)), y, z])
    def blob(y, z, w, h, col, out=.0, mat="gloss", deep=.05, tip=0.):
        b = Part(); b.ball((0, 0, 0), 1., mat, col, 20, 12)
        n = unit(np.array([-math.sqrt(max(.01, 1 - (y / radius(z)) ** 2)), y / radius(z), 0.])); side = np.array([-n[1], n[0], 0.]); up = np.array([0, 0, 1.])
        s2, u2 = side * math.cos(tip) + up * math.sin(tip), up * math.cos(tip) - side * math.sin(tip)
        p.put(b, [on(y, z, out)], R=np.stack([n * deep, s2 * w, u2 * h], 1))
    Z = .885 * HIGH                                            # the eyes sit in its head, the mouth below them
    if face == "A":                                            # cheeky: it dares him
        for s in (-1, 1):
            blob(s * .098, Z, .080, .112, WHITE_, -.005, deep=.045)
            blob(s * .090, Z - .015, .042, .062, INK, .030, deep=.022)
            blob(s * .078, Z + .016, .014, .018, WHITE_, .052, deep=.008)
            blob(s * .112, Z + .150, .075, .020, INK, .004, deep=.025, tip=s * -.30)
            blob(s * .150, Z - .165, .045, .032, "#ff8f86", -.006, deep=.02)
        path = np.array([on(y, Z - .215 - .055 * math.cos(y / .115 * PI / 2) + .02 * y, .014) for y in np.linspace(-.115, .115, 13)])
        p.pipe(path, .017, "gloss", INK, 8)
        blob(.045, Z - .285, .036, .046, "#ff5c6c", .012, deep=.022, tip=.2)      # the tip of its tongue
    elif face == "B":                                          # oh dear
        for s in (-1, 1):
            blob(s * .104, Z + .02, .096, .138, WHITE_, -.004, deep=.055)
            blob(s * .100, Z + .02, .026, .034, INK, .046, deep=.018)
            blob(s * .118, Z + .195, .070, .017, INK, .004, deep=.022, tip=s * .42)
        blob(0, Z - .245, .078, .098, "#5a1420", .0, deep=.05)
        blob(0, Z - .292, .050, .040, "#ff5c6c", .032, deep=.03)
        for y, z in ((-.17, Z + .24), (.20, Z + .10)):         # drops of fright
            blob(y * .8, z, .022, .036, "#69c8ff", .02, deep=.022)
    else:                                                      # dizzy: spirals for eyes
        for s in (-1, 1):
            blob(s * .100, Z, .090, .112, WHITE_, -.005, deep=.045)
            a = np.linspace(.3, 5.2 * PI, 60); r = .010 + .062 * a / a[-1]
            p.pipe(np.array([on(s * .100 + s * rr * math.cos(q), Z + rr * 1.15 * math.sin(q), .040) for q, rr in zip(a, r)]), .0085, "gloss", INK, 6)
        path = np.array([on(y, Z - .225 + .020 * math.sin(y * 62), .014) for y in np.linspace(-.12, .12, 25)])
        p.pipe(path, .016, "gloss", INK, 8)
        blob(.085, Z - .275, .034, .056, "#ff5c6c", .012, deep=.022, tip=.35)
    return p


def pins():
    for f in "ABC":
        parts["Pin" + f] = pin(f)


# ---------------------------------------------------------------- the ball he sits in
def balls():
    b = parts["Ball"]                       # its middle in the middle
    r = BALL_R
    t = np.linspace(-PI / 2, PI / 2, 25)
    b.lathe(np.column_stack([np.maximum(np.cos(t) * r, 1e-4), np.sin(t) * r]), "glass", "#bfe9ff", 48, hard=90)
    for col, R in ((RED, np.eye(3)), (GOLD, np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]])), (BLUE, np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))):
        g = Part(); a = np.arange(56) / 56 * 2 * PI
        g.sweep(np.column_stack([np.cos(a) * r, np.sin(a) * r, a * 0]), rrect(-.028, .034, -.075, .075, .025, 3), "gloss", col, loop=True, up=(0, 0, 1), hard=60)
        b.put(g, [(0, 0, 0)], R=R)
    for d in np.array([(x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]) / math.sqrt(3):      # soft stars where the bands leave room
        q = unit(np.cross(d, (0, 0, 1.))); w = np.cross(d, q); s = star(5, .20)
        cut(b, s, d * (r - .012), d * (r + .012), q, w, "gloss", CREAM)
    c = parts["Cradle"]                     # what it rests in before the shot, and a step to get in
    for s in (-1, 1):
        c.sweep(np.array([(x, s * .62, .14 + .16 * abs(x / 1.1) ** 2) for x in np.linspace(-1.1, 1.1, 13)]), rrect(-.09, .09, -.10, .10, .04, 3), "gloss", BLUE)
    for x in (-.8, .8):
        c.box(x - .10, x + .10, -.75, .75, 0, .12, "gloss", GOLD, .03)
    c.box(-.55, .55, 1.35, 1.95, 0, .22, "gloss", RED, .05); c.box(-.42, .42, 1.25, 1.55, .22, .44, "gloss", GOLD, .05)
    for k, (n, col) in enumerate((("SmallBallA", "#e2322b"), ("SmallBallB", "#1f7fe0"), ("SmallBallC", "#8a3fd0"))):
        q = parts[n]; q.ball((0, 0, 0), SBALL, "gloss", col, 28, 18)
        for a in (-.32, .32, PI * .06):
            e = unit(np.array([math.sin(.34) * math.cos(a * 2.2 + (PI if a < 0 else 0)), math.sin(.34) * math.sin(a * 2.2), math.cos(.34)]))
            q.cyl(e * SBALL * .985, e * SBALL * 1.004, .0125, "rubber", "#15161a", 10)


# ---------------------------------------------------------------- the giant lane
def machine(p, x0, x1, w, h, name, k=1.):
    """The house over the pins: posts with bulbs, a cloth that ends in scallops, a wall with rays, soft strips the ball runs into."""
    for s in (-1, 1):
        for x in (x0, x1):
            p.cyl((x, s * w, 0), (x, s * w, h), .26 * k, "gloss", CREAM, 20)
            a = np.linspace(0, 9 * PI, 120)
            p.pipe(np.stack([x + .275 * k * np.cos(a), s * w + .275 * k * np.sin(a), .3 * k + a / (9 * PI) * (h - .5 * k)], 1), .05 * k, "gloss", RED, 6)
            p.lathe([(.42 * k, 0), (.42 * k, .22 * k), (.30 * k, .30 * k)], "gloss", GOLD, 20, (x, s * w, 0)); p.ball((x, s * w, h + .25 * k), .36 * k, "gloss", GOLD, 18, 12)
        # Its sides: planks with a round window.
        n = max(3, int((x1 - x0) / (.62 * k)))
        for i in range(n):
            a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n
            p.box(a + .012 * k, b - .012 * k, s * w - .05 * k, s * w + .05 * k, .1 * k, h * (.46 + .06 * math.sin(i * 1.3)), "gloss", (BLUE, "#2f74e0")[i % 2], .02 * k)
        p.box(x0, x1, s * w - .09 * k, s * w + .09 * k, h - .30 * k, h - .06 * k, "gloss", GOLD, .03 * k)
    # The back wall, with rays that all point at the pins.
    m = 18
    for i in range(m):
        y0, y1 = -w + 2 * w * i / m, -w + 2 * w * (i + 1) / m
        p.box(x1 - .06 * k, x1 + .06 * k, y0, y1, 0, h, "gloss", ("#5a2aa8", "#6b34c4")[i % 2], 0)
    for i in range(11):
        a0, a1 = PI * (i + .06) / 11, PI * (i + .5) / 11; R0, R1 = .9 * k, h * .98
        q = np.array([(R0 * math.cos(a0), R0 * math.sin(a0)), (R1 * math.cos(a0), R1 * math.sin(a0)), (R1 * math.cos(a1), R1 * math.sin(a1)), (R0 * math.cos(a1), R0 * math.sin(a1))])
        q[:, 0] = np.clip(q[:, 0], -w * .96, w * .96); q[:, 1] = np.clip(q[:, 1] + .35 * h, .1, h * .97)
        cut(p, q, (x1 - .07 * k, 0, 0), (x1 - .11 * k, 0, 0), (0, -1, 0), (0, 0, 1), "gloss", (PINK, GOLD, "#4fc3ff")[i % 3])
    # Soft strips in front of it: there the ball ends.
    n = 15
    for i in range(n):
        y = -w * .93 + 2 * w * .93 * (i + .5) / n; ww = w * .93 / n * .96
        p.box(x1 - .55 * k, x1 - .40 * k, y - ww, y + ww, .10 * k, h * .33, "fabric", (RED, CREAM)[i % 2], .06 * k)
    p.cyl((x1 - .47 * k, -w, h * .34), (x1 - .47 * k, w, h * .34), .07 * k, "gloss", GOLD, 10)
    # The roof: a cloth over three hoops, and scallops along the front.
    n = 14
    for i in range(n):
        y0, y1 = -w - .3 * k + (2 * w + .6 * k) * i / n, -w - .3 * k + (2 * w + .6 * k) * (i + 1) / n
        u, v = np.linspace(y0, y1, 4), np.linspace(0, 1, 9)
        top = lambda y, q: h + 1.35 * k * (1 - (y / (w + .3 * k)) ** 2) + .05 * k * math.cos(q * 4 * PI)
        p.sheet(np.array([[(x0 - .7 * k + (x1 - x0 + .9 * k) * q, y, top(y, q)) for y in u] for q in v]), "fabric", (RED, CREAM)[i % 2], two=True)
        e = np.linspace(0, 1, 9); x = x0 - .7 * k
        p.sheet(np.array([[(x, y0 + (y1 - y0) * q, top(y0 + (y1 - y0) * q, 0)) for q in e], [(x - .02 * k, y0 + (y1 - y0) * q, top(y0 + (y1 - y0) * q, 0) - .62 * k * (.45 + .55 * math.sin(q * PI))) for q in e]]), "fabric", (RED, CREAM)[i % 2], two=True)
    bulbs(p, [(x0 - .76 * k, y, h + 1.35 * k * (1 - (y / (w + .3 * k)) ** 2) + .06 * k) for y in np.linspace(-w, w, 30)], .085 * k, (WARM, "#ff9ec4", "#8fe8ff"))
    # The name stands on a rail, and the rail on the roof: letters do not float.
    under = h + 1.35 * k + .28 * k; lo, hi = word(p, name, (x0 - .82 * k, 0, under), (0, 1, 0), 1.35 * k, "#ffe14d", .20 * k, "#e2322b", font=FAST); x = x0 - .74 * k
    p.cyl((x, lo, under - .02 * k), (x, hi, under - .02 * k), .06 * k, "gloss", GOLD, 10)
    for y in np.linspace(lo + .12 * k, hi - .12 * k, 5): p.cyl((x, y, h + 1.35 * k * (1 - (y / (w + .3 * k)) ** 2) - .10 * k), (x, y, under), .05 * k, "gloss", GOLD, 10)


def alley(p, y, half, run, end, k, col):
    """The boards, their arrows and dots, the marks where the pins stand."""
    n = 15
    for i in range(n):
        y0, y1 = y - half + 2 * half * i / n, y - half + 2 * half * (i + 1) / n
        p.box(-.9 * k * 3, end + .9 * k, y0 + .002 * k, y1 - .002 * k, -.10 * k, 0, "gloss", ("#e9b56a", "#f2c581", "#dfa657")[(i * 7 + i // 3) % 3], 0)
    z = .004 * k
    p.box(-.055 * k, .055 * k, y - half, y + half, 0, z, "gloss", RED, 0)
    for i in range(7):
        q = np.array([(-.42, -.12), (.42, 0), (-.42, .12), (-.22, 0)]) * k
        p.plate(q + [run * .34 - abs(i - 3) * .55 * k, y + (i - 3) * half * .25], (), z, 0, "gloss", BLUE if i != 3 else RED, under=False)
        a = np.arange(14) / 14 * 2 * PI
        p.plate(np.stack([np.cos(a), np.sin(a)], 1) * .085 * k + [run * .14, y + (i - 3) * half * .25], (), z, 0, "gloss", "#7a3f1a", under=False)
    h = run  # pins
    size = (SHIGH if k < .5 else HIGH)
    for row in range(4):
        for j in range(row + 1):
            a = np.arange(22) / 22 * 2 * PI; c = np.array([run + row * .8021 * .8660254 * size, y + (j - row * .5) * .8021 * size])
            p.plate(np.stack([np.cos(a), np.sin(a)], 1) * .135 * size + c, (), z, 0, "gloss", CREAM, under=False)
            p.plate(np.stack([np.cos(a), np.sin(a)], 1) * .100 * size + c, (), z * 1.8, 0, "gloss", col, under=False)


def giant():
    p = parts["Lane"]
    alley(p, 0, HALF, RUN, END, 1., "#ff7a1a")
    p.box(-9.6, -2.7, -3.4, 3.4, -.10, 0., "paving", "#d8c9ae", 0)
    for s in (-1, 1):
        tubes(p, (1.2, s * (HALF + .40), .36), (RUN + 12.2, s * (HALF + .40), .36), .42, 2.0, (RED, CREAM, GOLD, CREAM, BLUE, CREAM))
        p.ball((.75, s * (HALF + .40), .40), .50, "gloss", GOLD, 18, 12)
        p.box(.4, END + .9, s * (HALF + .85) - .05, s * (HALF + .85) + .05, -.05, .10, "gloss", RED, .02)
    # The way home for the ball: a gutter with rails on the right side, with a hump at both ends.
    for d in (-.62, .62):
        q = np.array([(x, 6.0 + d, .20) for x in np.linspace(-.2, RUN + 11., 40)])
        p.sweep(q, rrect(-.09, .09, -.09, .09, .03, 3), "gloss", TEAL)
    for x in np.arange(.2, RUN + 11., 1.5):
        p.box(x - .10, x + .10, 5.2, 6.8, -.02, .12, "wood", "#a0642f", .02)
    machine(p, RUN - 2.6, END + 1.2, HALF + 1.15, 5.6, "REUZENKEGELS")
    # The sling: two carved posts that lean back, with rings for the rubber.
    for s in (-1, 1):
        a, b = np.array([1.0, s * 2.75, 0.]), np.array([.35, s * 2.95, 3.3])
        p.cyl(a, b, .30, "gloss", GREEN, 20, .22); p.lathe([(.55, 0), (.55, .18), (.38, .30)], "gloss", GOLD, 20, tuple(a))
        for t, c in ((.30, CREAM), (.55, GOLD), (.92, RED)):
            q = a + (b - a) * t; d = unit(b - a); p.cyl(q - d * .07, q + d * .07, .33 - .08 * t, "gloss", c, 20)
        p.ball(b + [0, 0, .22], .30, "gloss", RED, 18, 12)
        bulbs(p, line(a + [-.30, 0, .5], b + [-.24, 0, -.2], .42), .06, (WARM, "#9fffd8"))
    # An arrow of bulbs on the ground that runs along with the shot.
    for k in range(5):
        q = np.array([(-.5, -1.1), (.5, 0), (-.5, 1.1), (-.05, 0)]) * [.9, 1.]
        p.plate(q + [4.4 + k * 1.9, 0], (), .006, 0, "glowpaint", rgb((GOLD, "#ffb020", "#ff8a1a", "#ff5a2a", PINK)[k], .5), under=False)
    # Lamps over the lane, on arches: by night it lies in the light like a stage.
    for x in (8., 17., 26.):
        t = np.linspace(0, PI, 25)
        q = np.stack([np.full(25, x), np.cos(t) * (HALF + 1.05), np.sin(t) * 5.2 + .1], 1)
        p.pipe(q, .10, "gloss", (PINK, "#4fc3ff", GOLD)[int(x) % 3], 10)
        bulbs(p, q[1:-1:1] + [0, 0, -.02] - np.stack([np.zeros(23), np.cos(t[1:-1]) * .14, np.sin(t[1:-1]) * .14], 1), .075, (WARM, "#ff9ec4"))
    r = parts["Rubber"]                     # one metre of the rubber band, along x, stretched by the game
    r.cyl((0, 0, 0), (1, 0, 0), .075, "rubber", "#ff4f7b", 10)
    h = parts["Handle"]                     # what the one who pulls holds, behind the ball
    # The pocket is round where the ball lies in it: the middle of the ball is .30 ahead of the origin. He holds the bar at the back.
    h.sweep(np.array([(-.25 - .55 * math.cos(a), 1.15 * math.sin(a), 0.) for a in np.linspace(-PI / 2, PI / 2, 15)]), rrect(-.05, .05, -.22, .22, .04, 3), "fabric", "#7a2fd0", up=(0, 0, 1))
    h.cyl((-1.25, -.42, 0), (-1.25, .42, 0), .05, "gloss", GOLD, 12)
    for s in (-1, 1):
        h.cyl((-.62, s * .62, 0), (-1.25, s * .36, 0), .035, "rubber", "#ff4f7b", 8); h.ball((-1.25, s * .42, 0), .07, "gloss", RED, 12, 8)


def hall():
    p = parts["Hall"]
    for y in (0., LANE2):
        alley(p, y, SHALF, SRUN, SEND, .30, (RED, BLUE)[y < 0])
        for s in (-1, 1):
            tubes(p, (.5, y + s * (SHALF + .06), .055), (SRUN + 1.4, y + s * (SHALF + .06), .055), .058, .55, (RED, CREAM) if y == 0 else (BLUE, CREAM))
    y0, y1, x0, x1 = LANE2 - 1.45, 1.45, -4.3, SEND + 1.35
    p.box(x0, x1, y0, y1, -.12, -.032, "wood", "#c98f56", .01)
    for y in (LANE2 / 2,):                      # between the lanes the gutter in which the balls come home
        p.box(-.6, SRUN + 1.2, y - .17, y + .17, -.04, .10, "gloss", TEAL, .03)
        p.box(-1.3, -.3, y - .24, y + .24, -.03, .52, "gloss", GOLD, .06)
        for k, c in enumerate(("#e2322b", "#1f7fe0", "#8a3fd0", GOLD, GREEN, "#ff7a1a")):
            p.ball((-1.14 + (k % 3) * .28, y - .11 + (k // 3) * .23, .60), SBALL, "gloss", c, 20, 14)
    # The house: posts with stripes, a round roof, a wall of rays behind the pins.
    machine(p, SRUN - .55, x1, (y1 - y0) / 2 - .06, 2.15, "", .34) if False else None
    mid = (y0 + y1) / 2; w = (y1 - y0) / 2
    q = Part(); machine(q, SRUN - .5, x1 - .1, w - .12, 1.55, "STRIKE!", .30)
    p.put(q, [(0, mid, -.03)])
    for x in (x0 + .2, 1.6, 6.2):
        for y in (y0 + .1, y1 - .1):
            p.cyl((x, y, -.05), (x, y, 2.95), .085, "gloss", CREAM, 14)
            a = np.linspace(0, 6 * PI, 70); p.pipe(np.stack([x + .092 * np.cos(a), y + .092 * np.sin(a), .15 + a / (6 * PI) * 2.6], 1), .018, "gloss", RED, 5)
            p.lathe([(.17, 0), (.17, .10), (.11, .16)], "gloss", GOLD, 14, (x, y, -.05))
    n = 24
    for i in range(n):
        a0, a1 = PI * i / n, PI * (i + 1) / n
        c = lambda a, x: (x, mid - math.cos(a) * (w + .30), 2.90 + math.sin(a) * 1.15)
        p.sheet(np.array([[c(a, x) for a in np.linspace(a0, a1, 3)] for x in np.linspace(x0 - .35, x1 + .1, 10)]), "gloss", (RED, CREAM)[i % 2], two=True)
    for x, s in ((x0 - .36, -1), (x1 + .11, 1)):   # both ends of the roof: a half sun
        for i in range(12):
            a0, a1 = PI * i / 12, PI * (i + 1) / 12
            f = np.array([(0, 0), (-math.cos(a0) * (w + .30), math.sin(a0) * 1.15), (-math.cos(a1) * (w + .30), math.sin(a1) * 1.15)])
            cut(p, f if s > 0 else f, (x, mid, 2.90), (x + s * .05, mid, 2.90), (0, 1, 0), (0, 0, 1), "gloss", (GOLD, "#ff9a2a")[i % 2])
    bulbs(p, [(x0 - .44, mid - math.cos(a) * (w + .30), 2.90 + math.sin(a) * 1.15) for a in np.linspace(.05, PI - .05, 22)], .05, (WARM, "#ff9ec4", "#8fe8ff"))
    word(p, "KEGELEN", (x0 - .47, mid, 3.02), (0, 1, 0), .74, "#ffffff", .12, "#e2322b", font=FAST)
    for y in (y0 + .12, y1 - .12):              # a low wall along both sides, and a bench on it
        p.box(-3.2, SRUN - .6, y - .05, y + .05, -.05, .62, "gloss", BLUE, .03); p.box(-3.2, SRUN - .6, y - .09, y + .09, .60, .68, "gloss", GOLD, .02)
    for k in range(5):
        bulbs(p, line((0. + k * 2.2, y0 + .3, 2.92), (0. + k * 2.2, y1 - .3, 2.92), .5), .05, (WARM,))
        p.cyl((0. + k * 2.2, y0 + .1, 2.98), (0. + k * 2.2, y1 - .1, 2.98), .03, "gloss", GOLD, 8)


# ---------------------------------------------------------------- the board
def board():
    t = math.atan2((TOP - LOW) / 2, ARM_)
    f = parts["BoardFoot"]
    H = (TOP + LOW) / 2 - .16
    for s in (-1, 1):
        cut(f, np.array([(-.85, 0), (.85, 0), (.20, H + .10), (-.20, H + .10)]), (0, s * .62, 0), (0, s * .74, 0), (1, 0, 0), (0, 0, 1), "gloss", RED)
        cut(f, star(5, .24, .46, (0, .46)), (0, s * .74, 0), (0, s * .765, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb(GOLD, .5))
        f.cyl((0, s * .55, H), (0, s * .84, H), .13, "gloss", GOLD, 18)
        bulbs(f, [(x * k, s * .78, z) for k in (-1, 1) for x, z in ((.76, .1), (.62, .3), (.46, .52), (.31, .74))], .038, (WARM, "#ff9ec4"))
    f.cyl((0, -.6, H), (0, .6, H), .085, "steel", "#cfd5d9", 14)
    a = np.arange(48) / 48 * 2 * PI                                 # a round ring with sawdust, as in a circus
    f.plate(np.stack([np.cos(a), np.sin(a)], 1) * 5.0, (), .03, .05, "turf", "#d9b36a", under=False)
    g = np.column_stack([np.cos(a) * 5.05, np.sin(a) * 5.05, np.full(48, .10)])
    f.sweep(g, rrect(-.16, .16, -.20, .16, .07, 3), "gloss", RED, loop=True, up=(0, 0, 1))
    for k in range(24):
        q = k / 24 * 2 * PI; f.box(-.17, .17, -.33, .33, 0, .025, "gloss", (GOLD, CREAM)[k % 2], 0, None) if False else f.put(PLATE, [(math.cos(q) * 5.05, math.sin(q) * 5.05, .262)], yaw=q, tint=rgb((GOLD, CREAM)[k % 2]))
    for s in (-1, 1):                                               # soft mats under both ends
        f.box(s * ARM_ - .95, s * ARM_ + .95, -.95, .95, .03, .15, "fabric", BLUE, .06)
        f.box(s * ARM_ - .70, s * ARM_ + .70, -.70, .70, .13, .165, "fabric", GOLD, .03)
    p = parts["Board"]                                              # turns round its pivot
    n = 9
    for i in range(n):
        y0, y1 = -.30 + .60 * i / n, -.30 + .60 * (i + 1) / n
        p.box(-ARM_ - .42, ARM_ + .42, y0 + .003, y1 - .003, -.035, .035, "gloss", (GOLD, "#ffd45a", "#f7b526")[i % 3], .006)
    for x in np.arange(-2.6, 2.7, .65):
        p.box(x - .05, x + .05, -.33, .33, -.075, -.035, "gloss", RED, .01)
    for s in (-1, 1):
        q = np.arange(28) / 28 * 2 * PI
        p.lathe([(.44, .035), (.47, .06), (.47, .11), (.42, .14), (.0001, .145)], "fabric", (RED if s < 0 else BLUE), 28, (s * ARM_, 0, 0))
        p.plate(star(5, .28) + [s * ARM_, 0], (), .150, 0, "gloss", CREAM, under=False)
        bulbs(p, [(s * (ARM_ + .40), y, .05) for y in (-.24, 0, .24)], .035, (WARM,))


PLATE = Part()
PLATE.box(-.165, .165, -.60, .60, -.02, .01, "gloss", WHITE_, .01)


# ---------------------------------------------------------------- the tub
def tub():
    p = parts["Tub"]                       # in the frame of the one who throws: it stands at x = FAR
    X, R, H = FAR, 1.55, 1.42
    a = lambda n: np.arange(n) / n * 2 * PI
    # A wooden tub with hoops, and a big round window on the side where the other one stands: he has to see that face under water.
    m = 40
    for k in range(m):
        q = (k + .5) / m * 2 * PI
        if math.cos(q) < -.80:
            continue
        w = Part(); w.box(-.045, .045, -R * PI / m + .006, R * PI / m - .006, 0, H, "wood", ("#c4813f", "#b87436", "#cf8f4d")[(k * 5) % 3], .02)
        p.put(w, [(X + R * math.cos(q), R * math.sin(q), 0)], yaw=q)
    e = np.linspace(PI - .66, PI + .66, 17)
    p.sheet(np.array([[(X + (R - .01) * math.cos(q), (R - .01) * math.sin(q), z) for q in e] for z in (.10, H - .10)]), "glass", "#c9f0ff", two=True)
    for z in (.05, H - .05):
        p.sweep(np.array([(X + R * math.cos(q), R * math.sin(q), z) for q in e]), rrect(-.07, .07, -.07, .07, .03, 3), "gloss", GOLD, up=(0, 0, 1))
    for z in (.30, .78, H - .10):
        b = np.linspace(-PI + .66, PI - .66, 60)
        p.sweep(np.array([(X + (R + .055) * math.cos(q), (R + .055) * math.sin(q), z) for q in b]), rrect(-.018, .018, -.05, .05, .01, 2), "steel", "#e0b84a", up=(0, 0, 1))
    p.sweep(np.array([(X + R * math.cos(q), R * math.sin(q), H + .02) for q in a(60)]), rrect(-.10, .10, -.05, .06, .03, 3), "gloss", RED, loop=True, up=(0, 0, 1))
    p.plate(np.stack([np.cos(a(40)), np.sin(a(40))], 1) * (R - .05) + [X, 0], (), .06, 0, "mosaic", "#8fd8f0", under=False)
    # The steps behind, and the seat's frame.
    for k in range(4):
        p.box(X + R + .66 - k * .28, X + R + .96 - k * .28, -.45, .45, 0, .34 * (k + 1), "gloss", PAINTS[k], .03)
    for s in (-1, 1):
        p.cyl((X + 1.20, s * .82, H), (X + 1.20, s * .82, 3.55), .06, "gloss", CREAM, 12); p.cyl((X - .55, s * 1.42, H - .1), (X + .35, s * 1.05, 3.55), .05, "gloss", CREAM, 12)
        p.cyl((X + 1.20, s * .82, 3.52), (X + .30, s * 1.05, 3.52), .05, "gloss", GOLD, 12)
    p.box(X - .30, X + 1.40, -1.25, 1.25, 3.52, 3.62, "gloss", TEAL, .04)
    bulbs(p, line((X - .32, -1.2, 3.57), (X - .32, 1.2, 3.57), .24), .05, (WARM, "#8fe8ff"))
    # Behind it all the painted wall: a cow, a duck and a clown with their mouths open. Whoever misses hits one of them.
    bx = X + 2.6; n = 20
    for k in range(n):
        y0, y1 = -4.2 + 8.4 * k / n, -4.2 + 8.4 * (k + 1) / n
        p.box(bx, bx + .08, y0 + .004, y1 - .004, .05, 4.1 + .28 * math.cos((k + .5 - n / 2) / n * PI) * 2., "gloss", ("#2c9fe0", "#37abec")[k % 2], .01)
    for y, z, r in ((-3.3, .1, 1.5), (-1.6, -.2, 1.7), (.6, -.1, 1.5), (2.4, -.1, 1.7), (3.6, 0, 1.2)):
        d = np.linspace(0, PI, 18); q = np.stack([np.cos(d) * r, np.sin(d) * r * .62], 1); q[:, 0] = np.clip(q[:, 0] + y, -4.18, 4.18) - y
        cut(p, q, (bx - .01, y, max(.06, z)), (bx - .05, y, max(.06, z)), (0, 1, 0), (0, 0, 1), "gloss", ("#4fb84a", "#3aa23c")[int(abs(y)) % 2])
    def disc(y, z, ry, rz, col, d0, d1, n=28, mat="gloss"):
        q = np.arange(n) / n * 2 * PI; cut(p, np.stack([np.cos(q) * ry, np.sin(q) * rz], 1), (bx - d0, y, z), (bx - d1, y, z), (0, 1, 0), (0, 0, 1), mat, col, 80.)
    for kind, y, z in (("cow", -2.7, 2.55), ("duck", 3.05, 1.25), ("clown", 3.05, 3.05)):
        disc(y, z, .72, .78, {"cow": "#f7f2ea", "duck": "#ffd42a", "clown": "#ffd9bd"}[kind], .04, .12)
        for s in (-1, 1):
            disc(y + s * .24, z + .26, .15, .19, WHITE_, .11, .15); disc(y + s * .21, z + .24, .065, .085, INK, .14, .17)
        if kind == "cow":
            disc(y, z - .25, .56, .36, "#ffb3b8", .11, .17); disc(y, z - .30, .25, .22, "#5a1420", .16, .19)
            disc(y - .45, z + .34, .22, .30, "#5a3a2a", .10, .13)
            for s in (-1, 1):
                disc(y + s * .76, z + .32, .24, .13, "#5a3a2a", .03, .10); p.cyl((bx - .08, y + s * .34, z + .70), (bx - .08, y + s * .52, z + 1.0), .08, "gloss", CREAM, 10, .02); disc(y + s * .30, z - .08, .06, .06, "#c46b72", .16, .185)
        elif kind == "duck":
            disc(y, z - .22, .50, .30, "#ff8a1a", .11, .20); disc(y, z - .22, .34, .17, "#5a1420", .19, .22)
            for k in range(3): disc(y - .10 + k * .10, z + .84 + .06 * (k % 2), .07, .20, "#ffd42a", .03, .09)
        else:
            disc(y, z - .28, .44, .26, "#e2322b", .11, .15); disc(y, z - .28, .30, .16, "#5a1420", .14, .17); disc(y, z + .02, .15, .15, "#ff3b30", .12, .30, mat="gloss")
            for s in (-1, 1):
                for k in range(3): disc(y + s * (.66 + .10 * k), z + .32 - .26 * k, .25, .25, "#ff7a1a", .02, .11)
            cut(p, np.array([(-.36, 0), (.36, 0), (0, .72)]), (bx - .05, y, z + .70), (bx - .11, y, z + .70), (0, 1, 0), (0, 0, 1), "gloss", "#5a2aa8")
    word(p, "PLONS!", (bx - .16, 0, 4.72), (0, 1, 0), .95, "#ffffff", .13, "#1f5fd0", font=FAST)
    bulbs(p, [(bx - .06, y, 4.12 + .56 * math.cos(y / 8.4 * PI)) for y in np.linspace(-4.1, 4.1, 34)], .055, (WARM, "#ff9ec4", "#8fe8ff"))
    # Where the one who throws stands: a counter with a heap of balls.
    p.box(.55, .95, -1.15, 1.15, 0, .74, "gloss", RED, .04); p.box(.45, 1.05, -1.25, 1.25, .74, .82, "gloss", GOLD, .03)
    for k in range(6):
        cut(p, star(5, .17), (.55, -.95 + k * .38, .40), (.535, -.95 + k * .38, .40), (0, 1, 0), (0, 0, 1), "gloss", CREAM)
    p.lathe([(.26, 0), (.33, .05), (.36, .18), (.33, .18), (.28, .06), (1e-4, .05)], "wood", "#b87436", 20, (.75, .75, .82))
    for k in range(9):
        q = k * 2.4; r = .05 + .06 * math.sqrt(k); p.ball((.75 + r * math.cos(q), .75 + r * math.sin(q), .97 + (.09 if k < 3 else 0)), .075, "gloss", PAINTS[k % 6], 14, 10)
    w = parts["Pool"]                      # the water in it, its middle at the origin: a sheet that bobs a little
    q = a(40); w.sheet(np.array([[(math.cos(k) * r, math.sin(k) * r, 0.) for k in q] for r in (.02, .5, 1., R - .06)]), "water", "#ffffff", closed_v=True, flip=False)
    s = parts["Plank"]                     # its hinge at the origin, the seat towards -x
    s.box(-.98, 0, -.40, .40, -.045, .045, "gloss", GOLD, .02)
    for y in (-.26, 0, .26): s.box(-.95, -.03, y - .09, y + .09, .045, .062, "gloss", RED, .01)
    s.cyl((0, -.44, 0), (0, .44, 0), .055, "steel", "#cfd5d9", 12)
    d = parts["Disc"]                      # its middle at the origin, its face towards -x
    for r, c, o in ((DISCR, RED, 0), (DISCR * .74, WHITE_, .012), (DISCR * .48, RED, .024), (DISCR * .22, GOLD, .036)):
        q = np.arange(36) / 36 * 2 * PI; cut(d, np.stack([np.cos(q) * r, np.sin(q) * r], 1), (.03 - o, 0, 0), (-.03 - o, 0, 0), (0, 1, 0), (0, 0, 1), "gloss" if c != GOLD else "glowpaint", c if c != GOLD else rgb(GOLD, .8), 80.)
    bulbs(d, [(-.02, math.cos(q) * (DISCR + .055), math.sin(q) * (DISCR + .055)) for q in np.arange(16) / 16 * 2 * PI], .038, (WARM, "#ff9ec4"))
    d.box(-.02, .05, -DISCR - .75, -DISCR + .02, -.035, .035, "gloss", TEAL, .01)
    b = parts["Throwball"]; b.ball((0, 0, 0), .11, "gloss", WHITE_, 18, 12); b.sweep(np.column_stack([np.cos(a(24)) * .108, np.sin(a(24)) * .108, a(24) * 0]), rrect(-.006, .008, -.012, .012, .004, 2), "gloss", RED, loop=True, up=(0, 0, 1))
    g = parts["Squirt"]                    # the water pistol, in his hand: ahead is +x
    g.cyl((0, 0, 0), (.30, 0, 0), .045, "gloss", GREEN, 12); g.cyl((.30, 0, 0), (.36, 0, 0), .020, "gloss", "#ff7a1a", 10); g.box(-.03, .04, -.025, .025, -.16, 0, "gloss", "#ff7a1a", .012); g.ball((.10, 0, .075), .062, "gloss", "#49b8ff", 14, 10)
    for k, name in enumerate(("Duck", "Starfish", "Octopus", "Bucket", "Weed", "Fish", "Crab", "Mud")):      # what is on his head when he comes up; stands on z = 0
        hat(parts["Hat" + name], name)


def hat(p, kind):
    if kind == "Mud":                                          # what he brings along out of the pool
        p.lathe([(.17, -.02), (.19, .02), (.17, .09), (.11, .15), (.05, .17), (1e-4, .175)], "wet", MUD, 20, hard=80)
        for k in range(9):
            a = k / 9 * 2 * PI; L = .05 + .10 * abs(math.sin(k * 2.1)); c, d = math.cos(a) * .172, math.sin(a) * .172
            p.cyl((c, d, .04), (c * 1.02, d * 1.02, -L), .036, "wet", MUD if k % 2 else MUDD, 8, .022); p.ball((c * 1.02, d * 1.02, -L), .028, "wet", MUD, 8, 6)
        p.ball((.05, .03, .17), .045, "wet", MUDD, 10, 8); return
    if kind == "Duck":
        p.ball((0, 0, .10), .15, "gloss", "#ffd42a", 18, 12); p.ball((.09, 0, .27), .095, "gloss", "#ffd42a", 16, 12); p.cyl((.16, 0, .26), (.25, 0, .25), .045, "gloss", "#ff8a1a", 10, .02)
        for s in (-1, 1): p.ball((.155, s * .045, .31), .016, "gloss", INK, 8, 6); p.ball((-.02, s * .13, .12), .07, "gloss", "#ffc41a", 10, 8)
        p.cyl((-.12, 0, .14), (-.22, 0, .24), .05, "gloss", "#ffd42a", 10, .012)
    elif kind == "Starfish":
        for k in range(5):
            a = k / 5 * 2 * PI + .3; e = np.array([math.cos(a) * .25, math.sin(a) * .25, -.05]); p.cyl((0, 0, .05), e, .072, "gloss", "#ff7a3a", 12, .025)
            for t in (.35, .6, .85): p.ball(np.array([0, 0, .085]) * (1 - t) + e * t + [0, 0, .04 * (1 - t) + .035], .013, "gloss", CREAM, 8, 6)
        p.ball((0, 0, .06), .085, "gloss", "#ff7a3a", 14, 10)
        for s in (-1, 1): p.ball((.05, s * .035, .13), .022, "gloss", WHITE_, 10, 8); p.ball((.066, s * .035, .135), .011, "gloss", INK, 8, 6)
    elif kind == "Octopus":
        p.lathe([(.13, .02), (.17, .10), (.175, .20), (.14, .29), (.07, .335), (1e-4, .345)], "gloss", "#b14be0", 20, hard=80)
        for k in range(8):
            a = k / 8 * 2 * PI; c, s = math.cos(a), math.sin(a); q = np.array([(c * r, s * r, z) for r, z in ((.10, .05), (.19, .03), (.235, -.06), (.225, -.16), (.25, -.24), (.30, -.25))]); p.sweep(smooth(q, 14), np.stack([np.cos(np.arange(8) / 8 * 2 * PI), np.sin(np.arange(8) / 8 * 2 * PI)], 1) * .042, "gloss", "#b14be0", up=(0, 0, 1), hard=80, scale=np.linspace(1., .35, 14))
        for s in (-1, 1): p.ball((.145, s * .06, .20), .042, "gloss", WHITE_, 12, 8); p.ball((.178, s * .06, .20), .02, "gloss", INK, 8, 6)
    elif kind == "Bucket":
        p.lathe([(.21, -.10), (.215, -.10), (.17, .20), (1e-4, .20)], "gloss", "#1f7fe0", 24); p.lathe([(.215, -.115), (.232, -.10), (.215, -.085)], "gloss", GOLD, 24)
        p.pipe(np.array([(.0, .215 * math.cos(a), -.08 + .20 * math.sin(a) + .02) for a in np.linspace(0, PI, 15)]) * [1, 1, 1] + [.05, 0, 0], .012, "steel", "#d5dadd", 6)
    elif kind == "Weed":
        for k in range(16):
            a = k / 16 * 2 * PI + .2 * math.sin(k * 5); L = .30 + .16 * abs(math.sin(k * 2.3)); c, s = math.cos(a), math.sin(a); d = np.array([-s, c, 0]) * .028
            q = np.array([(c * r, s * r, z) for r, z in ((.02, .06), (.12, .05), (.19, -.02), (.21, -L * .5), (.235 + .02 * math.sin(k), -L))]); q = smooth(q, 10); w = np.linspace(1., .35, 10)[:, None]
            p.sheet(np.stack([q - d * w, q + d * w], 1), "gloss", ("#2f9a3f", "#1f7a36", "#58b04a")[k % 3], two=True)
        p.ball((0, 0, .045), .06, "gloss", "#2f9a3f", 10, 8)
    elif kind == "Fish":
        p.lathe([(1e-4, -.02), (.07, .02), (.10, .10), (.085, .20), (.04, .29), (1e-4, .31)], "gloss", "#ff7a1a", 16, squash=.55, hard=80)
        cut(p, np.array([(-.02, 0), (.02, 0), (.12, .14), (0, .09), (-.12, .14)]), (0, -.012, .29), (0, .012, .29), (1, 0, 0), (0, 0, 1), "gloss", GOLD)
        for s in (-1, 1): p.ball((.05, s * .045, .055), .022, "gloss", WHITE_, 10, 8); p.ball((.058, s * .058, .055), .011, "gloss", INK, 8, 6)
        p.lathe([(.104, .125), (.108, .14), (.103, .16)], "gloss", WHITE_, 16, squash=.56)
    else:
        b = Part(); b.ball((0, 0, 0), 1., "gloss", "#e2322b", 18, 12); p.put(b, [(0, 0, .07)], R=np.diag([.13, .18, .08]))
        for s in (-1, 1):
            p.cyl((.06, s * .05, .12), (.08, s * .055, .20), .010, "gloss", "#e2322b", 6); p.ball((.085, s * .056, .215), .026, "gloss", WHITE_, 10, 8); p.ball((.105, s * .056, .217), .013, "gloss", INK, 8, 6)
            p.pipe(np.array([(.04, s * .16, .08), (.10, s * .24, .10), (.17, s * .22, .13)]), .020, "gloss", "#e2322b", 8); p.ball((.20, s * .20, .15), .045, "gloss", "#ff5a45", 12, 8); p.cyl((.21, s * .185, .17), (.27, s * .16, .19), .022, "gloss", "#ff5a45", 8, .004); p.cyl((.22, s * .215, .15), (.28, s * .20, .15), .020, "gloss", "#ff5a45", 8, .004)
            for k in range(3): p.pipe(np.array([(-.02 - k * .05, s * .14, .06), (-.03 - k * .07, s * .22, .06), (-.04 - k * .08, s * .27, -.05)]), .012, "gloss", "#c62820", 6)


# ---------------------------------------------------------------- the mud
def mud():
    p = parts["Mud"]
    L, W = 2.35, 1.9
    a = np.arange(64) / 64 * 2 * PI
    wob = 1 + .035 * np.sin(a * 5 + 1) + .025 * np.sin(a * 9)
    rim = np.stack([np.cos(a) * L * wob, np.sin(a) * W * wob], 1)
    # Its skin: thick rings and a few blobs that stand up in it.
    rows = []
    for k, t in enumerate(np.linspace(0, 1, 12)):
        rows.append(np.column_stack([rim * t, .035 + .022 * np.sin(t * 23 + np.sin(a * 3) * 1.4) * (1 - t ** 4) + .012 * np.sin(a * 7 + k)]))
    p.sheet(np.array(rows), "wet", MUD, closed_v=True, flip=False)
    for k in range(9):
        q = k * 2.39; r = .35 + .19 * k; p.ball((math.cos(q) * r * 1.0, math.sin(q) * r * .72, .03), .10 + .05 * (k % 3), "wet", (MUD, MUDD)[k % 2], 14, 10)
    # A ring of thick beams round it, each a little different, with splashes on them.
    for k in range(20):
        q0, q1 = k / 20 * 2 * PI, (k + 1) / 20 * 2 * PI
        e = lambda q: np.array([math.cos(q) * (L + .22), math.sin(q) * (W + .22), .10])
        p.cyl(e(q0), e(q1), .16, "bark", ("#b98a55", "#a87a48", "#c79a63")[k % 3], 12)
        p.ball(e(q0), .185, "wood", "#d8ab72", 14, 10)
        if k % 3 == 0: p.ball(e(q0) + [0, 0, .13], .10, "wet", MUD, 12, 8)
    for s in (-1, 1):                         # where each side stands: a mat with footprints, and the line over which he loses his ground
        p.box(s * 2.95 - .06 + s * .0, s * 2.95 + .06, -.9, .9, 0, .02, "gloss", (RED if s < 0 else BLUE), 0)
        p.box(min(s * 3.1, s * 8.2), max(s * 3.1, s * 8.2), -.95, .95, -.02, .012, "turf", "#8fc25a", 0)
        for k in range(8):
            x = s * (3.5 + k * .58); y = .30 if k % 2 else -.30; q = np.arange(16) / 16 * 2 * PI
            p.plate(np.stack([np.cos(q) * .16, np.sin(q) * .08], 1) + [x, y], (), .018, 0, "gloss", CREAM, under=False)
        # A frame with a tub of water over each side: that comes down on them when it is over.
        for y in (-1.35, 1.35): p.cyl((s * 1.35, y * 1.75, 0), (s * 1.35, y * .86, 3.75), .08, "gloss", (RED if s < 0 else BLUE), 12)
        p.cyl((s * 1.35, -1.25, 3.72), (s * 1.35, 1.25, 3.72), .075, "gloss", GOLD, 12)
        bulbs(p, line((s * 1.35, -1.15, 3.84), (s * 1.35, 1.15, 3.84), .26), .045, (WARM, "#8fe8ff"))
    b = parts["Pail"]                         # hangs from its two pegs at the origin
    b.lathe([(.34, -.52), (.38, -.50), (.50, .12), (.53, .14), (.50, .16), (.46, .12), (.34, -.44), (1e-4, -.44)], "gloss", "#ff7a1a", 26); b.lathe([(.462, -.10), (.480, -.10), (.492, -.02), (.474, -.02)], "gloss", CREAM, 26)
    for s in (-1, 1): b.cyl((0, s * .45, 0), (0, s * .62, 0), .05, "steel", "#cfd5d9", 10)
    r = parts["Rope"]                         # thirty centimetres of rope, along x
    for k in range(3):
        t = np.linspace(0, 1, 9); q = t * 2 * PI + k * 2 * PI / 3; r.pipe(np.stack([-.155 + t * .31, np.cos(q) * .020, np.sin(q) * .020], 1), .024, "fabric", ("#d8b070", "#c99d5a", "#e4c288")[k], 6)
    f = parts["Knot"]                         # the ribbon in the middle, that shows who is ahead
    f.ball((0, 0, 0), .075, "fabric", RED, 14, 10)
    for s in (-1, 1): f.sheet(np.array([[(x, s * (.03 + t * .16), -.02 - t * .38 + .03 * math.sin(t * 6)) for x in (-.05 - .03 * t, .05 + .03 * t)] for t in np.linspace(0, 1, 7)]), "fabric", RED, two=True)


# ---------------------------------------------------------------- the gate and the ground
def gate():
    p = parts["Gate"]                         # he walks in along +x; two giant pins carry the name
    for s, f in ((-1, "A"), (1, "A")):
        q = pin(f); p.put(q, [(0, s * 3.4, .35)], scale=1.25)
        p.ball((0, s * 3.36, 4.17), .25, "gloss", GOLD, 20, 14)      # on its head, and on that the arch
        p.lathe([(.95, 0), (.95, .20), (.72, .36), (1e-4, .36)], "gloss", (RED, BLUE)[s > 0], 28, (0, s * 3.4, 0)); bulbs(p, ring(.86, .30, 16, 0, s * 3.4), .05, (WARM, "#ff9ec4"))
    t = np.linspace(0, PI, 31); arc = np.stack([t * 0, -np.cos(t) * 3.35, 4.22 + np.sin(t) * 1.40], 1)
    p.sweep(arc, rrect(-.10, .10, -.34, .34, .05, 3), "gloss", TEAL, up=(1, 0, 0))
    # The lamps sit on both edges of the arch. (They used to hang loose in the air above it and below.)
    for x in (-.35, .35): bulbs(p, arc[1:-1] + [x, 0, 0], .06, (WARM, "#8fe8ff", "#ff9ec4"))
    # The name stands on a board that hangs from the arch: behind it runs the dark beam of the monorail, and half of the letters was lost in it.
    y = np.linspace(-1.78, 1.78, 25); top = 4.22 + np.sqrt(1. - (y / 3.35) ** 2) * 1.40 - .06
    out = np.concatenate([np.stack([y, top], 1), [(1.70, 4.42), (1.58, 4.34), (-1.58, 4.34), (-1.70, 4.42)]])
    cut(p, out, (-.13, 0, 0), (.13, 0, 0), (0, 1, 0), (0, 0, 1), "gloss", "#173f8c")
    rim = np.array([(y[0], top[0] - .05), (-1.70, 4.42), (-1.58, 4.34), (1.58, 4.34), (1.70, 4.42), (y[-1], top[-1] - .05)])
    p.pipe(np.column_stack([rim * 0., rim])[:, 1:], .15, "gloss", GOLD, 10)
    word(p, "SPEELWEI", (-.135, 0, 4.55), (0, 1, 0), 1.10, "#ffffff", .15, "#e2322b", font=FAST)
    word(p, "DOEI!", (.135, 0, 4.55), (0, -1, 0), 1.10, "#ffffff", .15, "#e2322b", font=FAST)      # who goes out sees this side


def ground():
    p = parts["Square"]                       # the middle of the world frame: (-712, 88), z = 0 on the grass; x east, y as the world
    def path(pts, half, cols=("#e8d9bd", "#dccaa8")):
        q = smooth(np.column_stack([np.array(pts, float), np.zeros(len(pts))]), 60)[:, :2]
        d = np.gradient(q, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; n = np.stack([-d[:, 1], d[:, 0]], 1)
        P = np.stack([np.column_stack([q + n * u * half, np.full(60, .022)]) for u in np.linspace(-1, 1, 5)], 1)
        p.sheet(P, "paving", cols[0], uv=P[:, :, :2] * .25)
        for k in (0, -1): e = np.stack([q[k] + n[k] * half, q[k] - n[k] * half]); P = np.stack([np.column_stack([e, np.full(2, h_)]) for h_ in (.022, -.12)], 1); p.sheet(P, "paving", "#b5603e", uv=np.zeros((2, 2, 2)), two=True)      # and the ends
        for u in (-1, 1):
            P = np.stack([np.column_stack([q + n * (u * half + v), np.full(60, .034)]) for v in (-.13, .13)], 1); p.sheet(P, "paving", "#c96f4a", uv=P[:, :, :2] * .5)
            for v, down in ((.13 * u, -.12), (-.13 * u, .015)):       # its sides: the outer one goes into the grass
                e = q + n * (u * half + v); P = np.stack([np.column_stack([e, np.full(60, z)]) for z in ((.034, down) if (u > 0) == (v > 0) else (down, .034))], 1); p.sheet(P, "paving", "#b5603e", uv=np.stack([np.repeat(np.linspace(0, 8, 60)[:, None], 2, 1), P[:, :, 2]], -1), two=True)
    def spot(x, y, r, col, z=.040, n=44):
        a = np.arange(n) / n * 2 * PI; p.plate(np.stack([np.cos(a), np.sin(a)], 1) * r + [x, y], (), z, z + .12, "paving", col, under=False)
    W = lambda x, y: (x + 712., y - 88.)
    path([W(-689., 62.), W(-696., 62.5), W(-704., 63.), W(-707.4, 61.3), W(-710.4, 60.1)], 1.7)
    path([W(-704., 63.), W(-705.5, 72.), W(-709., 84.), W(-706., 98.), W(-705., 108.), W(-704., 118.)], 1.6)
    path([W(-703.5, 63.5), W(-701., 68.), W(-700., 73.)], 1.3)
    path([W(-709., 84.), W(-713., 84.), W(-717., 84.)], 1.3)
    path([W(-706., 98.), W(-710., 98.6), W(-714., 100.6)], 1.3)
    path([W(-706.5, 98.5), W(-711., 107.), W(-717., 111.), W(-722., 113.4)], 1.3)
    spot(*W(-723., 115.2), 3.0, "#f0e2c6")
    path([W(-724.6, 115.8), W(-727.7, 119.), W(-728., 128.), W(-727.8, 137.), W(-727.2, 141.)], 1.2); spot(*W(-727.2, 141.8), 2.3, "#f0e2c6")
    spot(*W(-704., 63.), 3.4, "#f0e2c6"); spot(*W(-704., 63.), 2.5, "#e27a5a", .047); spot(*W(-704., 63.), 2.2, "#f0e2c6", .053)
    p.plate(star(5, 1.9) + W(-704., 63.), (), .060, 0, "paving", "#ffc63a", under=False)
    spot(*W(-700., 74.2), 2.5, "#f0e2c6"); spot(*W(-709., 84.), 2.4, "#f0e2c6"); spot(*W(-706., 98.), 2.3, "#f0e2c6"); spot(*W(-704., 118.), 3.2, "#f0e2c6")


# ---------------------------------------------------------------- the kart track (IslandSpelKart.h): what lies on it, and what he has with him
def karts():
    YEL, TIP = "#ffd21f", "#6b4a1c"
    b = parts["Peel"]                         # an open peel, on its belly: a stump up, four slips over the road. A metre across: he has to see it coming
    b.lathe([(.16, .10), (.15, .24), (.10, .40), (.060, .52), (.050, .60), (1e-4, .60)], "gloss", YEL, 18, hard=80); b.cyl((0, 0, .58), (.03, 0, .70), .052, "gloss", TIP, 10, .040)
    for k in range(4):
        an = k * PI / 2 + .35 + .12 * math.sin(k * 3); c, d = math.cos(an), math.sin(an); t = np.linspace(0, 1, 13)
        r = .10 + t * (.52 + .06 * math.sin(k * 2.)); z = .28 * (1 - t) ** 2 + .035 + .05 * np.sin(t * PI); z[-3:] += np.array([.01, .05, .11]); w = .155 * np.sin(np.clip(t * .82 + .18, 0, 1) * PI) ** .6 + .012
        q = np.stack([c * r, d * r, z], 1); side = np.array([-d, c, 0.]); th = .030
        up = [q + side * (w * v)[:, None] + np.array([0, 0, 1.]) * (.035 * v * v)[..., None] if False else q + side * (w * v)[:, None] + [0, 0, .045 * v * v] for v in np.linspace(-1, 1, 7)]
        b.sheet(np.stack(up, 1), "gloss", "#fff3b0", two=True)                       # the pale inside, that lies upwards
        b.sheet(np.stack([u - [0, 0, th] for u in up], 1), "gloss", YEL, two=True)
        b.ball(q[-1] + [0, 0, -.01], .034, "gloss", TIP, 8, 6)
    n = parts["Banana"]                       # whole, in his hands: it hangs at the back of the kart
    t = np.linspace(-1, 1, 21); path = np.stack([t * .34, t * 0, .16 * (1 - t * t)], 1); m = np.arange(10) / 10 * 2 * PI
    n.sweep(path, np.stack([np.cos(m), np.sin(m)], 1) * .088, "gloss", YEL, up=(0, 1, 0), hard=80, scale=np.clip(1.12 * (1 - np.abs(t) ** 4) ** .5, .28, 1.)); n.ball(path[0], .034, "gloss", TIP, 8, 6); n.cyl(path[-1], path[-1] + [.07, 0, -.05], .026, "gloss", TIP, 8, .030)
    for s in (-1, 1): n.ball((.09, s * .062, .20), .026, "gloss", WHITE_, 10, 8); n.ball((.10, s * .080, .203), .013, "gloss", INK, 8, 6)
    r = parts["Rocket"]                       # lies under the seat, its nose towards +x
    q = Part(); q.lathe([(1e-4, -.02), (.10, -.02), (.135, .06), (.15, .24), (.145, .46), (.115, .60), (.06, .72), (1e-4, .78)], "gloss", "#f4f6f8", 22, hard=80); q.lathe([(.1465, .455), (.1175, .60), (.0625, .722), (1e-4, .785)], "gloss", RED, 22, hard=80); q.lathe([(.152, .20), (.1545, .23), (.1535, .28), (.150, .30)], "gloss", BLUE, 22)
    q.lathe([(.06, -.02), (.085, -.10), (.070, -.10), (.05, -.02)], "steel", "#8b929a", 16)
    for k in range(3):
        an = k * 2 * PI / 3 + PI / 2; c, d = math.cos(an), math.sin(an); cut(q, np.array([(.10, .02), (.28, -.10), (.28, .02), (.13, .26)]), (-d * -.014, c * -.014, 0), (-d * .014, c * .014, 0), (c, d, 0), (0, 0, 1), "gloss", RED)
    q.ball((.0, -.128, .40), .052, "gloss", "#49b8ff", 12, 8); q.lathe([(.056, -.012), (.070, 0), (.056, .012)], "gloss", GOLD, 14) if False else None
    r.put(q, [(-.36, 0, 0)], R=np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]))
    f = parts["Flame"]                        # behind it, along -x, stretched by the game
    for rad, L, col in ((.12, 1.0, "#ff7a1a"), (.085, .74, "#ffc63a"), (.05, .48, "#fff6d0")):
        k = Part(); k.lathe([(1e-4, 0), (rad * .75, .02), (rad, .14 * L), (rad * .7, .45 * L), (rad * .25, .82 * L), (1e-4, L)], "glow", col, 14, hard=80); f.put(k, [(0, 0, 0)], R=np.array([[0, 0, -1.], [0, 1, 0], [1, 0, 0]]))
    w = parts["Bag"]                          # a bag of water: a balloon that is too heavy for itself
    w.lathe([(1e-4, -.21), (.10, -.20), (.185, -.13), (.205, -.02), (.17, .10), (.09, .20), (.035, .26), (.030, .285)], "gloss", "#2f9bff", 22, hard=80); w.lathe([(.030, .275), (.060, .33), (.050, .335), (.02, .29)], "gloss", "#1f7fe0", 14); w.ball((-.075, -.145, .055), .032, "gloss", WHITE_, 10, 8)
    for s in (-1, 1): w.ball((.180, s * .060, .010), .034, "gloss", WHITE_, 10, 8); w.ball((.206, s * .058, .010), .016, "gloss", INK, 8, 6)
    w.pipe(np.array([(.195 - .5 * y * y, y, -.075 - .03 * math.cos(y / .06 * PI / 2)) for y in np.linspace(-.06, .06, 9)]), .010, "gloss", INK, 6)
    for name, col, dark in (("A", "#ff4f8b", "#d92f6c"), ("B", "#ffc21a", "#e59a00"), ("C", "#35b8ff", "#1687d6")):      # a balloon over the road with a star on both sides, a metre and a half high, its string to the ground
        g = parts["Balloon" + name]; Z = 1.32
        pr = props.curve(np.array([(1e-4, -.80, 0), (.10, -.765, 0), (.34, -.52, 0), (.53, -.16, 0), (.58, .12, 0), (.50, .42, 0), (.30, .63, 0), (.12, .70, 0), (1e-4, .71, 0)]), 36); pr[0, 0] = pr[-1, 0] = 1e-4; g.lathe([(abs(r_), Z + z_) for r_, z_, _ in pr], "gloss", col, 36, hard=80); g.lathe([(.02, Z - .80), (.075, Z - .90), (.06, Z - .905), (1e-4, Z - .80)], "gloss", dark, 12)
        g.pipe(np.array([(.03 * math.sin(v * 7), .03 * math.cos(v * 5), v * (Z - .86)) for v in np.linspace(0, 1, 12)]), .010, "fabric", CREAM, 6); g.lathe([(1e-4, 0), (.13, 0), (.13, .05), (.10, .08), (1e-4, .08)], "gloss", dark, 14)
        for s in (-1, 1):
            st = star(5, .30, .48); mid = np.zeros(2)
            for i in range(10):
                tri = np.array([mid, st[i], st[(i + 1) % 10]]); lay = np.array([tri[0] * (1 - u) + tri[1] * u * (1 - v) + tri[2] * u * v for u in np.linspace(0, 1, 6) for v in np.linspace(0, 1, 5)]).reshape(6, 5, 2)
                rad = lambda y, z: math.sqrt(max(.01, float(np.interp(.08 + z, pr[:, 1], np.abs(pr[:, 0]))) ** 2 - y * y)) + .010
                g.sheet(np.array([[(s * rad(y, z), y, Z + .08 + z) for y, z in row] for row in lay]), "gloss", WHITE_, two=True)
    h = parts["Bunch"]                        # three of them on strings, tied behind his seat: they pull him up
    for (x, y, z), col in zip(((-.05, -.34, 1.50), (.02, .34, 1.56), (-.10, .02, 1.98)), ("#ff4f8b", "#ffc21a", "#35b8ff")):
        g = Part(); g.lathe([(1e-4, -.42), (.06, -.40), (.21, -.24), (.29, 0), (.27, .18), (.16, .33), (1e-4, .37)], "gloss", col, 20, hard=80); h.put(g, [(x, y, z)]); h.pipe(np.array([(x * v * v, y * v * v, v * (z - .42)) for v in np.linspace(0, 1, 9)]), .009, "fabric", CREAM, 6); h.ball((x - .17, y - .10, z + .16), .045, "gloss", WHITE_, 8, 6)
    d = parts["Duck"]                         # out of the bath of a giant: a metre and a quarter high. It walks towards +x
    def egg(at, r, col, n=22): b = Part(); b.ball((0, 0, 0), 1., "gloss", col, n, 14); d.put(b, [at], R=np.diag(r))
    egg((0, 0, .44), (.62, .46, .42), "#ffd42a"); egg((.32, 0, .98), (.33, .31, .32), "#ffd42a"); egg((-.02, 0, .50), (.30, .52, .24), "#ffc41a")
    d.cyl((-.42, 0, .55), (-.78, 0, .86), .20, "gloss", "#ffd42a", 14, .04); egg((.68, 0, .93), (.19, .17, .050), "#ff8a1a", 14); egg((.66, 0, .88), (.16, .14, .040), "#f0700a", 14)
    for s in (-1, 1): egg((.53, s * .150, 1.08), (.055, .055, .080), WHITE_, 12); egg((.575, s * .160, 1.08), (.025, .030, .045), INK, 10); egg((.16, s * .17, .02), (.22, .12, .045), "#ff8a1a", 12)
    v = parts["Pad"]                          # three arrows on the road, along +x: whoever drives over them goes like the wind
    P = np.array([(-1.9, -1.35), (1.9, -1.35), (1.9, 1.35), (-1.9, 1.35)]); v.plate(P, (), .055, 0, "gloss", "#2b2f7a", under=False)
    for s in (-1, 1): v.box(-1.9, 1.9, s * 1.35 - .07, s * 1.35 + .07, 0, .10, "gloss", GOLD, .03); bulbs(v, [(x, s * 1.35, .12) for x in np.linspace(-1.7, 1.7, 9)], .045, (WARM, "#8fe8ff"))
    for k, col in enumerate(("#ff9a1a", "#ffc63a", "#fff0a0")):
        x = -1.45 + k * 1.10; v.plate(np.array([(x, -1.05), (x + .42, -1.05), (x + 1.10, 0), (x + .42, 1.05), (x, 1.05), (x + .68, 0)]), (), .075, 0, "glow", col, under=False)


# ---------------------------------------------------------------- the swing with stiff arms (IslandSpelZwaai.cpp)
def heap(p, x0, x1, half, high, seed, many=150):
    """A heap of hay: a soft hill with an uneven skin, and straws that stick out."""
    g = np.random.default_rng(seed); n, m = 40, 72; cx, rx = (x0 + x1) / 2, (x1 - x0) / 2
    bumps = [(g.uniform(-.7, .7), g.uniform(-.7, .7), g.uniform(.18, .38), g.uniform(.4, 1.)) for _ in range(11)]
    def z(u, v):
        r = math.hypot(u, v); f = max(0., 1 - r ** 2.6); return high * (.80 * f + .24 * f * sum(k * math.exp(-((u - a) ** 2 + (v - b) ** 2) / (w * w)) for a, b, w, k in bumps) / 2.2)
    wob = lambda an: 1 + .06 * math.sin(an * 5 + seed) + .04 * math.sin(an * 9)       # the skin bulges here and there: the straws go along with it, or they vanish under it
    P = np.zeros((n + 1, m, 3))
    for i in range(n + 1):
        r = (i / n) ** .8
        for j in range(m):
            an = j / (m - 1) * 2 * PI; w = wob(an); u, v = r * math.cos(an), r * math.sin(an); P[i, j] = (cx + u * rx * w, v * half * w, z(u, v) + .012)
    p.sheet(P, "fabric", "#d8a640", uv=P[:, :, :2] * .8)
    for k in range(many * 10):                 # straw that lies on it, every way: that makes it hay and no custard
        an, r = (k + g.uniform(0, 1)) * 2.39996, ((k + .5) / (many * 10)) ** .5 * 1.03; u, v = r * math.cos(an), r * math.sin(an); w = wob(an); q, L = g.uniform(0, 2 * PI), g.uniform(.14, .34); u2, v2 = u + math.cos(q) * L / rx, v + math.sin(q) * L / half
        o, e = np.array([cx + u * rx * w, v * half * w, z(u, v) + g.uniform(.015, .07)]), np.array([cx + u2 * rx * w, v2 * half * w, z(u2, v2) + g.uniform(.02, .09)]); p.cyl(o, e, g.uniform(.013, .022), "fabric", ("#f2cc62", "#e0ab3f", "#ffe290", "#d19a38", "#f7d97a")[k % 5], 3, .008)
    for k in range(many):
        an, r = g.uniform(0, 2 * PI), g.uniform(.05, 1.02) ** .7; u, v = r * math.cos(an), r * math.sin(an); L = g.uniform(.22, .55); d = unit(np.array([math.cos(an + g.uniform(-1.4, 1.4)), math.sin(an + g.uniform(-1.4, 1.4)), g.uniform(.05, .9)]))
        o = np.array([cx + u * rx * wob(an), v * half * wob(an), z(min(u, 1), v) - .02]); p.cyl(o, o + d * L, .011, "fabric", ("#f4d06a", "#d9a53a", "#ffe08a", "#c8953a")[k % 4], 4, .005)


def swing():
    TOPZ, ARMZ = 4.6, 3.95
    f = parts["SwingFrame"]                   # two gable ends with a star, a beam across, and lamps that run up to the top
    for s in (-1, 1):
        for x in (-1, 1):
            f.sweep(np.array([(x * 1.75 * (1 - t), s * (1.95 - .62 * t), .06 + (TOPZ - .06) * t) for t in np.linspace(0, 1, 9)]), rrect(-.095, .095, -.095, .095, .035, 3), "gloss", (RED, BLUE)[s > 0], up=(0, 1, 0))
            f.lathe([(.26, 0), (.26, .08), (.16, .15), (1e-4, .15)], "gloss", GOLD, 20, (x * 1.75, s * 1.95, 0)); bulbs(f, [(x * 1.75 * (1 - t), s * (1.95 - .62 * t) + s * .12, .06 + (TOPZ - .06) * t) for t in np.linspace(.12, .9, 9)], .045, (WARM, "#ff9ec4", "#8fe8ff"))
        f.sweep(np.array([(x, s * 1.70, 1.86) for x in np.linspace(-1.06, 1.06, 7)]), rrect(-.06, .06, -.06, .06, .02, 3), "gloss", CREAM, up=(0, 1, 0))
        cut(f, star(5, .52, .48, (0, TOPZ + .12)), (0, s * 1.40, 0), (0, s * 1.50, 0), (1, 0, 0), (0, 0, 1), "gloss", GOLD); cut(f, star(5, .30, .48, (0, TOPZ + .12)), (0, s * 1.50, 0), (0, s * 1.53, 0), (1, 0, 0), (0, 0, 1), "glowpaint", rgb("#fff0a0", .6))
    f.cyl((0, -1.42, TOPZ), (0, 1.42, TOPZ), .085, "steel", "#cfd5d9", 16)
    for s in (-1, 1): f.cyl((0, s * .92, TOPZ), (0, s * .98, TOPZ), .15, "gloss", RED, 18)
    a = np.arange(40) / 40 * 2 * PI                                 # a mat below, with his two footprints where he pushes
    f.box(-1.6, 1.6, -.62, .62, 0, .05, "fabric", TEAL, .03); f.lathe([(.62, 0), (.62, .035), (.56, .05), (1e-4, .05)], "fabric", RED, 28, (-2.35, 1.15, 0))
    for s in (-1, 1): f.plate(np.stack([np.cos(a) * .17 - 2.32, np.sin(a) * .075 + 1.15 + s * .13], 1), (), .056, 0, "gloss", CREAM, under=False)
    m = parts["SwingArm"]                     # hangs from its middle; stiff, so that it can go right over
    for s in (-1, 1):
        m.cyl((0, s * .47, .16), (0, s * .47, -ARMZ + .02), .036, "gloss", GOLD, 12); m.ball((0, s * .47, 0), .12, "gloss", RED, 16, 12); m.cyl((0, s * .47, .16), (0, s * .47, .62), .036, "gloss", GOLD, 10); m.ball((0, s * .47, .70), .13, "gloss", ("#ff4f8b", "#35b8ff")[s > 0], 16, 12)
        for z in np.linspace(-.5, -3.2, 7): m.lathe([(.040, -.09), (.052, -.07), (.052, .07), (.040, .09)], "gloss", (RED, CREAM)[int(round(z * 2.2)) % 2], 12, (0, s * .47, z))
    m.box(-.24, .26, -.50, .50, -ARMZ - .075, -ARMZ, "gloss", RED, .03); m.box(-.21, .23, -.44, .44, -ARMZ - .004, -ARMZ + .022, "fabric", CREAM, .01)
    m.sweep(np.array([(-.24, y, -ARMZ + .30 - .06 * math.cos(y / .47 * PI / 2)) for y in np.linspace(-.47, .47, 9)]), rrect(-.03, .03, -.09, .09, .02, 3), "gloss", BLUE, up=(1, 0, 0))
    h = parts["Hay"]                          # where he comes down: a small heap, a big one, and one behind the cushion
    heap(h, 3.5, 6.2, 1.5, .55, 3, 90); heap(h, 5.9, 11.0, 2.3, 1.25, 5, 230); heap(h, 14.6, 18.0, 2.1, .95, 9, 150)
    for x, y in ((6.2, 2.5), (10.8, -2.4)):
        h.box(x - .5, x + .5, y - .3, y + .3, 0, .52, "fabric", "#dcae44", .08)
        for k in (-.22, .22): h.box(x + k - .02, x + k + .02, y - .31, y + .31, -.0, .53, "fabric", RED, .01)
    c = parts["Cushion"]                      # the cushion with the rude noise: as big as a car, and a mouth that flaps
    c.lathe([(1e-4, 0), (1.45, .0), (1.72, .14), (1.80, .36), (1.70, .58), (1.35, .77), (.75, .87), (1e-4, .90)], "gloss", "#ff5fa2", 44, hard=80)
    q = np.arange(44) / 44 * 2 * PI; c.sweep(np.column_stack([np.cos(q) * 1.81, np.sin(q) * 1.81, q * 0 + .36]), rrect(-.05, .05, -.035, .035, .02, 3), "gloss", "#d93a7c", loop=True, up=(0, 0, 1))
    q = np.linspace(0, 1, 9)                  # its mouth hangs out towards whoever watches: two flat lips, and above it two eyes that are as surprised as he is
    for up, low in ((1, 0), (-1, 0)):
        c.sweep(np.stack([q * 0, 1.55 + q * .95, .37 + up * (.045 + .035 * q) + .05 * np.sin(q * 5)], 1), rrect(-.46, .46, -.045, .045, .035, 4), "gloss", ("#ff5fa2", "#e8468a")[up < 0], up=(0, 0, 1), scale=1. - .30 * q)
    c.box(-.29, .29, 2.40, 2.50, .335, .42, "rubber", "#5a1030", .02)
    for s in (-1, 1):
        c.ball((s * .40, 1.08, .86), .235, "gloss", WHITE_, 20, 14); c.ball((s * .385, 1.27, .90), .095, "gloss", INK, 14, 10); c.ball((s * .35, 1.345, .945), .030, "gloss", WHITE_, 8, 6)
        c.sweep(np.array([(s * (.20 + .42 * t), 1.12 - .05 * math.sin(t * PI), 1.17 + .10 * math.sin(t * PI)) for t in np.linspace(0, 1, 7)]), rrect(-.03, .03, -.03, .03, .012, 2), "gloss", "#b52c67", up=(0, 0, 1)); c.ball((s * .98, .92, .66), .16, "gloss", "#ff9cc6", 14, 8)
    w = parts["HatHay"]; g = np.random.default_rng(4)     # on his head when he comes up; its foot in the middle
    for k in range(46):
        an = g.uniform(0, 2 * PI); o = np.array([math.cos(an), math.sin(an), 0]) * g.uniform(0, .13); d = unit(np.array([math.cos(an) * g.uniform(.2, 1.3), math.sin(an) * g.uniform(.2, 1.3), g.uniform(.1, 1.)])); w.cyl(o, o + d * g.uniform(.10, .24), .010, "fabric", ("#f4d06a", "#d9a53a", "#ffe08a")[k % 3], 4, .005)
    w.ball((0, 0, .02), .13, "fabric", "#e6b84c", 14, 8)
    n = parts["HatHen"]                       # the hen that lived there
    def egg(at, r, col, k=16): b = Part(); b.ball((0, 0, 0), 1., "gloss", col, k, 10); n.put(b, [at], R=np.diag(r))
    egg((0, 0, .13), (.17, .13, .13), "#fffaf0"); egg((.12, 0, .27), (.075, .07, .085), "#fffaf0"); egg((.20, 0, .26), (.035, .02, .018), "#ff9a1a", 10); egg((.12, 0, .36), (.055, .014, .035), RED, 10); egg((.175, 0, .215), (.018, .014, .03), RED, 8)
    for s in (-1, 1): egg((.165, s * .045, .29), (.016, .014, .02), INK, 8); egg((-.02, s * .12, .15), (.11, .03, .075), "#f0e2c8", 10)
    n.cyl((-.12, 0, .17), (-.24, 0, .29), .06, "gloss", "#f0e2c8", 10, .015)
    for k in range(18): an = k * 2.4; w_ = np.array([math.cos(an) * .15, math.sin(an) * .15, .01]); n.cyl(w_, w_ * 1.5 + [0, 0, .05], .009, "fabric", "#e6b84c", 4, .005)


# ---------------------------------------------------------------- two in one cow (IslandSpelKoe.cpp): a costume that hangs on their shoulders, with their own legs under it
HIDE, SPOT, NOSE = "#fffaf0", "#2b2a30", "#ff9db0"


class Skin:
    """A body round the x axis: how thick along the way; patches lie on it as if they were painted."""
    def __init__(self, rows, wide=1., high=1., z=.63):
        t = np.array(rows, float); self.x, self.r = t[:, 0], t[:, 1]; self.w, self.h, self.z = wide, high, z
    def at(self, x, a, out=0.):
        r = np.interp(x, self.x, self.r) + out; return np.array([x, r * math.sin(a) * self.w, self.z + r * math.cos(a) * self.h])
    def make(self, p, col, mat="fabric", seg=36):
        b = Part(); b.lathe([(max(r, 1e-4), x) for x, r in zip(self.x, self.r)], mat, col, seg, hard=75); p.put(b, [(0, 0, self.z)], R=np.array([[0, 0, 1.], [0, self.w, 0], [-self.h, 0, 0]]))
    def patch(self, p, x, a, size, col, seed=0, long=1., mat="fabric", out=.008):
        m, n = 28, 5; P = np.zeros((n + 1, m + 1, 3)); lo, hi = self.x.min() + .01, self.x.max() - .01; R = max(.05, float(np.interp(x, self.x, self.r)))
        for i in range(n + 1):
            for j in range(m + 1):
                q = j / m * 2 * PI; k = i / n * size * (1 + .17 * math.sin(q * 2 + seed) + .12 * math.sin(q * 3 + seed * 1.7)); P[i, j] = self.at(float(np.clip(x + k * long * math.cos(q), lo, hi)), a + k * math.sin(q) / R, out * (1. if i < n else .15))
        p.sheet(P, mat, col, uv=P[:, :, :2], flip=True); p.sheet(P, mat, col, uv=P[:, :, :2], flip=False)


def blob(p, at, r, col, mat="fabric", n=20, R=None):
    b = Part(); b.ball((0, 0, 0), 1., mat, col, n, max(8, n // 2 + 2)); p.put(b, [at], R=(np.eye(3) if R is None else R) @ np.diag(r))


def frill(p, x, y, z, rx, ry, col, r=.035):
    """The collar round whoever sticks out of it."""
    q = np.arange(30) / 30 * 2 * PI; p.sweep(np.column_stack([x + np.cos(q) * rx, y + np.sin(q) * ry, z + .012 * np.sin(q * 6)]), circle(0, 0, r, 8), "fabric", col, loop=True, up=(0, 0, 1))


def cow():
    f = Part()                                # the frame of whoever wears it: he stands in the origin and looks along x
    s = Skin([(-.24, .235), (-.20, .285), (-.05, .305), (.12, .30), (.27, .25), (.36, .16), (.395, .06), (.40, 0)], 1.02, .88); s.make(f, HIDE)
    s.patch(f, .08, 1.25, .19, SPOT, 1); s.patch(f, -.10, -.95, .16, SPOT, 4); s.patch(f, .22, -1.9, .10, SPOT, 2); s.patch(f, -.12, 2.35, .10, SPOT, 8)
    frill(f, 0, 0, .89, .185, .20, RED); f.sweep(smooth(np.array([(.26, 0, .70), (.40, 0, .84), (.47, 0, .97)]), 9), circle(0, 0, .115, 16), "fabric", HIDE, up=(0, 1, 0), scale=np.linspace(1.15, .85, 9))
    q = np.arange(30) / 30 * 2 * PI; f.sweep(np.column_stack([.405 + np.cos(q) * .115, np.sin(q) * .135, .835 - np.cos(q) * .085]), rrect(-.02, .02, -.03, .03, .01, 3), "gloss", RED, loop=True, up=(0, 0, 1))      # a strap with a bell
    b = Part(); b.lathe([(1e-4, .13), (.045, .13), (.06, .09), (.075, .02), (.10, -.01), (.10, -.03), (1e-4, -.02)], "gloss", GOLD, 22, hard=60); b.ball((0, 0, -.035), .032, "gloss", "#c98a1a", 10, 8); f.put(b, [(.555, 0, .655)])
    for y in (-1, 1): f.sweep(smooth(np.array([(.17, y * .20, .86), (.25, y * .17, 1.00), (.30, y * .07, 1.03), (.31, 0, 1.03)]), 10), circle(0, 0, .018, 8), "gloss", GOLD, up=(1, 0, 0))                                     # the handle that he holds on to
    wear = np.diag([1., 1., .87]); parts["CowFront"].put(f, [(0, 0, -.008)], R=wear)         # as low as a child of the town is: his face stays free
    h = parts["CowHead"]                      # from the end of its neck: it nods and it moos
    blob(h, (.10, 0, .13), (.185, .165, .18), HIDE); blob(h, (.265, 0, .045), (.145, .150, .105), NOSE, "gloss", 24); blob(h, (.225, 0, -.045), (.115, .115, .055), "#f27f97", "gloss")
    blob(h, (.12, .105, .185), (.105, .080, .115), SPOT); blob(h, (.015, -.06, .245), (.10, .10, .075), SPOT)
    for y in (-1, 1):
        blob(h, (.385, y * .062, .075), (.026, .026, .034), "#a53d55", "gloss", 12)
        blob(h, (.205, y * .088, .262), (.072, .072, .086), WHITE_, "gloss", 20); blob(h, (.262, y * .078, .262), (.026, .036, .046), INK, "gloss", 14); blob(h, (.282, y * .068, .286), (.010, .013, .016), WHITE_, "gloss", 8)
        h.sweep(smooth(np.array([(.175, y * .035, .358), (.205, y * .09, .372), (.19, y * .15, .345)]), 7), circle(0, 0, .014, 6), "fabric", INK, up=(1, 0, 0))
        e = rotz(-y * .35) @ rotx(-y * .55); blob(h, (.02, y * .245, .175), (.045, .125, .062), (HIDE, SPOT)[y > 0], R=e); blob(h, (.045, y * .245, .175), (.030, .092, .040), NOSE, "gloss", 14, R=e)
        h.sweep(smooth(np.array([(.03, y * .085, .28), (.015, y * .165, .335), (.05, y * .185, .43)]), 9), circle(0, 0, .034, 10), "gloss", "#f3d79a", up=(1, 0, 0), scale=np.linspace(1., .25, 9))
        for k in range(3): an = 1.1 + k * .7; h.sweep(np.array([(.21 + .02 * k, y * .155, .235 + .02 * k), (.21 + .03 * k, y * .195, .25 + .035 * k)]), circle(0, 0, .007, 5), "fabric", INK, up=(1, 0, 0))
    for k in range(9): q = k * 2.4; h.sweep(smooth(np.array([(.03, .02 * math.cos(q), .29), (.07 + .02 * math.cos(q), .05 * math.sin(q), .37), (.13 + .02 * math.sin(q), .075 * math.sin(q), .36)]), 6), circle(0, 0, .022, 6), "fabric", "#e0a04a", up=(0, 1, 0), scale=np.linspace(1., .35, 6))
    h.sweep(smooth(np.array([(.30, -.055, -.05), (.36, -.075, -.085), (.375, -.085, -.17)]), 8), rrect(-.042, .042, -.010, .010, .008, 3), "gloss", "#ff5d7e", up=(1, 0, 0))                                     # its tongue hangs out, on one side
    m = parts["CowMid"]; L = 9                # one long, and it is stretched to whatever is between them: rings of rubber
    t = np.linspace(0, 1, L * 10 + 1); g = Skin(np.column_stack([t, .238 + .026 * np.cos(t * L * 2 * PI)]), 1.02, .766, 0.); g.make(m, HIDE, seg=32)
    for x, a, r, k, o in ((.24, .75, .15, 3, .55), (.62, -.55, .17, 5, .6), (.72, 1.65, .12, 1, .55), (.33, -1.6, .13, 7, .55), (.5, 2.7, .13, 2, .5)): g.patch(m, x, a, r, SPOT, k, o, out=.010)
    r = Part(); s = Skin([(-.40, 0), (-.395, .07), (-.35, .18), (-.25, .275), (-.08, .322), (.10, .31), (.20, .285), (.24, .235)], 1.04, .90); s.make(r, HIDE)
    s.patch(r, -.10, -1.15, .20, SPOT, 2); s.patch(r, .04, 1.35, .15, SPOT, 5); s.patch(r, -.26, .55, .13, SPOT, 9); frill(r, 0, 0, .90, .185, .205, BLUE)
    blob(r, (.12, 0, .355), (.135, .125, .085), NOSE, "gloss", 22)
    for x in (.06, .19):
        for y in (-.055, .055): r.lathe([(1e-4, -.075), (.014, -.072), (.020, -.055), (.022, 0)], "gloss", "#f27f97", 10, (x, y, .315))
    r.sweep(smooth(np.array([(-.33, 0, .80), (-.46, .02, .93), (-.54, .05, 1.10), (-.50, .10, 1.24), (-.56, .14, 1.32)]), 14), circle(0, 0, .024, 8), "fabric", HIDE, up=(0, 1, 0))
    for k in range(12): q = k * 2.4; r.cyl((-.555, .14, 1.31), (-.60 + .075 * math.cos(q), .165 + .075 * math.sin(q), 1.40 + .02 * (k % 3)), .020, "fabric", SPOT, 6, .004)
    for y in (-1, 1): r.sweep(smooth(np.array([(.16, y * .20, .87), (.24, y * .17, 1.00), (.29, y * .07, 1.03), (.30, 0, 1.03)]), 10), circle(0, 0, .018, 8), "gloss", GOLD, up=(1, 0, 0))
    parts["CowRear"].put(r, [(0, 0, -.008)], R=wear)
    # The sheep that two others wear: one piece, from the front one to the back one .84 m.
    w = Part(); g = np.random.default_rng(12); wool = ("#fff7e6", "#fbeed6", "#ffffff")
    blob(w, (0, 0, .62), (.80, .27, .225), wool[1], n=26)
    for k in range(120):
        z_ = 1 - 2 * (k + .5) / 120; an = k * 2.39996; o = np.array([math.sqrt(1 - z_ * z_) * math.cos(an), math.sqrt(1 - z_ * z_) * math.sin(an), z_]); at = o * (.80, .275, .23) + (0, 0, .62)
        if min(abs(at[0] - .42), abs(at[0] + .42)) < .19 and at[2] > .78: continue
        q = g.uniform(.075, .115); w.ball(at, q, "fabric", wool[k % 3], 9, 7)
    for x, c in ((.42, PINK), (-.42, GOLD)): frill(w, x, 0, .855, .18, .195, c)
    w.sweep(smooth(np.array([(.70, 0, .72), (.86, 0, .83), (.95, 0, .93)]), 8), circle(0, 0, .085, 12), "fabric", INK, up=(0, 1, 0)); blob(w, (1.06, 0, .97), (.155, .105, .115), "#34323a"); blob(w, (1.17, 0, .94), (.07, .075, .065), "#4a4650", "gloss", 14)
    for k in range(9): an = k * 2.4; w.ball((.98 + .045 * math.cos(an), .06 * math.sin(an), 1.075 + .015 * (k % 3)), .058, "fabric", wool[k % 3], 9, 7)
    for y in (-1, 1): blob(w, (1.115, y * .062, 1.035), (.038, .042, .050), WHITE_, "gloss", 16); blob(w, (1.147, y * .056, 1.035), (.013, .020, .026), INK, "gloss", 10); blob(w, (1.00, y * .150, 1.00), (.032, .085, .035), "#34323a", R=rotx(-y * -.45))
    blob(w, (-.86, 0, .72), (.085, .075, .075), wool[0])
    parts["Sheep"].put(w, [(0, 0, -.008)], R=wear)
    # And what it leaves behind.
    q = parts["Flop"]
    for k, (r0, z0) in enumerate(((.20, .035), (.145, .095), (.085, .15))):
        t = np.arange(26) / 26 * 2 * PI; q.sweep(np.column_stack([np.cos(t) * r0 * .62, np.sin(t) * r0 * .55, z0 + .012 * np.sin(t * 2 + k)]), circle(0, 0, .055 - .008 * k, 10), "wet", (MUD, "#7a4d27", MUD)[k], loop=True, up=(0, 0, 1)); blob(q, (0, 0, z0), (r0 * .62, r0 * .55, .045), MUD, "wet", 14)
    q.lathe([(.05, .17), (.045, .20), (.02, .25), (1e-4, .275)], "wet", "#7a4d27", 14)
    # ---- Where it goes: two lanes of felt side by side, bales to jump, a puddle, a barn to begin at and a heap to end in.
    l = parts["Koebaan"]
    for y0, y1, c, d in ((-1.15, 1.15, "#8fd06a", "#7fc25b"), (-3.70, -1.50, "#8ecbe8", "#7cbcdc")):
        for k in range(16): l.box(-2.2 + 2.05 * k, -2.2 + 2.05 * (k + 1), y0, y1, 0, .034, "fabric", (c, d)[k % 2], .004)
        for y in (y0, y1): l.box(-2.2, 30.6, y - .05, y + .05, 0, .05, "gloss", CREAM, .012)
        for x0 in (-.02, 29.9):
            for i in range(2):
                for j in range(8): l.box(x0 + .02 + .16 * i, x0 + .18 + .16 * i, y0 + .06 + (y1 - y0 - .12) * j / 8, y0 + .06 + (y1 - y0 - .12) * (j + 1) / 8, .030, .042, "gloss", (INK, WHITE_)[(i + j) % 2], .001)
        for i in range(3):
            x = 7. + 7.5 * i; y = (y0 + y1) / 2; w_ = (y1 - y0) / 2 - .16; h_ = .44 if y0 > -1.3 else .36
            l.box(x - .24, x + .24, y - w_, y + w_, .02, h_, "fabric", "#e0b04a", .07); g = np.random.default_rng(i + 3)
            for k in range(150): o = np.array([x + g.uniform(-.24, .24), y + g.uniform(-w_, w_), h_ + .003]) if k % 2 else np.array([x + g.choice([-.243, .243]), y + g.uniform(-w_, w_), g.uniform(.06, h_ - .03)]); e = o + [g.uniform(-.05, .05), g.uniform(-.14, .14), g.uniform(.0, .02)]; l.cyl(o, e, .009, "fabric", ("#f7d97a", "#cf9b38", "#ffe290")[k % 3], 3, .005)
            for v in (-.55, .55): l.box(x - .25, x + .25, y + v * w_ - .035, y + v * w_ + .035, .015, h_ + .012, "fabric", RED, .02)
        a = np.arange(40) / 40 * 2 * PI; k = 1. + .10 * np.sin(a * 3) + .06 * np.sin(a * 5 + 1); y = (y0 + y1) / 2; w_ = (y1 - y0) / 2 - .10
        l.plate(np.stack([25.5 + np.cos(a) * 1.12 * k, y + np.sin(a) * w_ * np.minimum(k, 1.05)], 1), (), .050, 0, "wet", MUD, under=False); l.plate(np.stack([25.5 + np.cos(a) * .82 * k, y + np.sin(a) * (w_ - .22) * np.minimum(k, 1.05)], 1), (), .056, 0, "wet", MUDD, under=False)
    heap(l, 30.7, 35.2, 1.75, 1.0, 21, 170); b = Part(); heap(b, 30.9, 34.4, 1.15, .75, 27, 90); l.put(b, [(0, -2.85, 0)])
    # The barn: a red front with a white cross on each door, and the door is a hole that they come out of.
    for y0, y1, top in ((-1.35, 1.35, 2.75), (-3.9, -1.35, 2.25)):
        y = (y0 + y1) / 2; hw = (y1 - y0) / 2; n = np.array([(y0, 0), (y0, top * .60), (y - hw * .62, top * .86), (y, top), (y + hw * .62, top * .86), (y1, top * .60), (y1, 0)])
        door = np.array([(y - .72, .0), (y - .72, 1.30), (y - .45, 1.62), (y + .45, 1.62), (y + .72, 1.30), (y + .72, .0)])
        cut(l, np.vstack([[(y0, 0)], n[1:-1], [(y1, 0)], [(y + .72, 0)], door[1:-1][::-1], [(y - .72, 0)]])[::-1], (-2.32, 0, 0), (-2.22, 0, 0), (0, 1, 0), (0, 0, 1), "gloss", "#d3372c"); l.box(-2.40, -2.34, y - .74, y + .74, 0, 1.64, "gloss", "#3a2320", .01)
        for A, B in ((n[1], n[2]), (n[2], n[3]), (n[3], n[4]), (n[4], n[5])): l.sweep(np.array([(-2.30, *A), (-2.30, *B)]), rrect(-.30, .22, -.05, .05, .02, 3), "gloss", "#5c6670", up=(0, 0, 1)); l.sweep(np.array([(-2.16, *A), (-2.16, *B)]), rrect(-.03, .03, -.075, .075, .02, 3), "gloss", CREAM, up=(0, 0, 1))
        for A, B in zip(door[:-1], door[1:]): l.sweep(np.array([(-2.19, *A), (-2.19, *B)]), rrect(-.03, .03, -.05, .05, .015, 3), "gloss", CREAM, up=(0, 0, 1) if abs(A[0] - B[0]) > .01 else (0, 1, 0))
        for v in (y0 + .08, y1 - .08): l.box(-2.24, -2.14, v - .06, v + .06, 0, top * .60, "gloss", CREAM, .02)
        bulbs(l, [(-2.08, y + math.cos(q) * hw * .60, top * .60 + math.sin(q) * top * .30) for q in np.linspace(.35, PI - .35, 7)])
    l.put(parts["CowHead"], [(-2.12, 0, 1.92)], scale=1.45); b = Part(); blob(b, (.06, 0, 0), (.10, .20, .19), "#34323a"); blob(b, (.14, 0, -.06), (.07, .12, .09), "#4a4650", "gloss")
    for k in range(9): an = k * 2.4; b.ball((.05, .11 * math.sin(an), .17 + .03 * math.cos(an)), .085, "fabric", wool[k % 3], 9, 7)
    for y in (-1, 1): blob(b, (.13, y * .075, .06), (.04, .05, .06), WHITE_, "gloss", 14); blob(b, (.165, y * .07, .06), (.014, .024, .03), INK, "gloss", 10); blob(b, (.04, y * .24, .02), (.035, .10, .04), "#34323a")
    l.put(b, [(-2.18, -2.62, 1.82)])
    # Behind the sheep a white fence with flags and lamps.
    for k in range(15):
        x = -1.6 + 2.3 * k; l.box(x - .05, x + .05, -4.30, -4.20, 0, 1.0, "gloss", CREAM, .02); l.ball((x, -4.25, 1.05), .07, "gloss", (RED, GOLD, BLUE)[k % 3], 12, 8)
        if k < 14:
            for z in (.38, .74): l.box(x, x + 2.3, -4.275, -4.225, z - .05, z + .05, "gloss", CREAM, .015)
            for j in range(4): cut(l, np.array([(-.10, 0), (.10, 0), (0, -.22)])[::-1], (x + .35 + .53 * j, -4.20, .98 - .05 * math.sin((j + .5) / 4 * PI)), (x + .35 + .53 * j, -4.19, .98 - .05 * math.sin((j + .5) / 4 * PI)), (1, 0, 0), (0, 0, 1), "fabric", (RED, GOLD, TEAL, PINK, BLUE)[(k + j) % 5])
    bulbs(l, [(-1.6 + 2.3 * k, -4.25, 1.16) for k in range(15)])


pins(); balls(); giant(); hall(); board(); tub(); mud(); gate(); ground(); karts(); swing(); cow()
obs = export("Spel", parts, origins, fbx="fbx" in argv)
if "shots" in argv:
    import scenes
    scenes.make(obs, argv[argv.index("shots") + 1:])
