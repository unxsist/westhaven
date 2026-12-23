"""The beach: cabins, the kiosk with the giant ice cream, the tower of the lifeguard, sandcastles, sunbeds, parasols and the net.
Same sizes as the plain blocks that stood there before (IslandLands.inl), so whatever is solid stays where it was. Front towards +y."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *

RED, BLUE, YELLOW, GREEN, PINK, TEAL, ORANGE, PURPLE = "#e8362f", "#2f7dff", "#ffc52e", "#35b56a", "#ff6fa8", "#1fb5c9", "#ff8a1f", "#8a4fd6"
CREAM_, WOODY, SAND, DAMP = "#fff6e2", "#c8935a", "#fff0ca", "#e9c98e"


def shade(c, f):
    """The same colour, a little lighter or darker."""
    q = np.array(rgb(c), float)
    q[:3] = np.clip(q[:3] * f, 0, 1)
    return q


def bunt(p, a, b, n, cols=(RED, YELLOW, BLUE, WHITE, PINK), sag=.18, size=.17):
    """A string of little flags."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    t = np.linspace(0, 1, n + 1)
    P = a + (b - a) * t[:, None] - [0, 0, 1] * (sag * 4 * t * (1 - t))[:, None]
    p.pipe(P, .008, "fabric", "#f4efe2", 4)
    for i in range(n):
        q, r = P[i], P[i + 1]
        m = (q + r) / 2
        w = (r - q) * .42
        for T in ((0, 1, 2), (0, 2, 1)):
            p.add("fabric", [m - w, m + w, m - [0, 0, size * 1.25]], [T], None, None, rgb(cols[i % len(cols)]))


def boei(p, at, r=.30, axis="y"):
    """A life buoy: red with four white bands."""
    x, y, z = at
    for k in range(8):
        a = np.linspace(k * PI / 4, (k + 1) * PI / 4, 6)
        c, s = np.cos(a) * r, np.sin(a) * r
        p.pipe(np.column_stack([x + c, np.full(6, y), z + s]), r * .27, "gloss", WHITE if k % 2 else RED, 10)


def huisje(col, trim, kind):
    """A cabin of 3.6 x 3.6 m: upright boards in two tints, a porch, a door with a heart or a star, a shutter, a roof with a fringe."""
    p, rng = Part(), np.random.default_rng(kind + 3)
    W, D, H = 1.8, 1.8, 2.95
    p.box(-W, W, -D, D, -.75, .12, "wood", "#a8794c", .02)
    n = 13
    for side in range(4):                                       # boards, every other one a little lighter
        R = rotz(side * PI / 2)
        for i in range(n):
            x = -W + (i + .5) * 2 * W / n
            c = shade(col, rng.uniform(.93, 1.05)) if i % 2 else shade(trim if kind % 2 else col, 1. if kind % 2 else 1.12)
            q = Part().box(-W / n + .006, W / n - .006, -.03, .03, .1, H + (.86 * (1 - abs(x) / W) if side in (0, 2) else 0), "paint", c, .008)
            p.put(q, [R @ np.array([x, D - .03, 0])], R=R)
    for s in (-1, 1):                                           # corner posts
        for e in (-1, 1):
            p.box(s * W - .08, s * W + .08, e * D - .08, e * D + .08, 0, H, "paint", WHITE, .02)
    # the roof: two planes with battens, white fascia with teeth
    rise, over = 1.02, .34
    slope = math.atan2(rise, W)
    for s in (-1, 1):
        L = (W + over) / math.cos(slope)
        R = np.array([[math.cos(slope) * s, 0, math.sin(slope)], [0, 1, 0], [-math.sin(slope), 0, math.cos(slope) * s]]).T
        R = roty(s * slope)
        q = Part()
        m = 9
        for i in range(m):
            y = -D - .3 + (i + .5) * (2 * D + .6) / m
            q.box(0 if s > 0 else -L, L if s > 0 else 0, y - (D + .3) / m + .005, y + (D + .3) / m - .005, -.05, .05, "paint", WHITE if i % 2 else (trim if kind % 2 == 0 else col), .015)
        p.put(q, [(0, 0, H + rise + .02)], R=R)
        for e in (-1, 1):
            k = Part().box(0 if s > 0 else -L, L if s > 0 else 0, -.03, .03, -.17, .08, "paint", WHITE, .015)
            for i in range(8):
                x = s * (i + .5) * L / 8
                a = np.linspace(PI, 2 * PI, 9)
                k.put(Part().plate(np.column_stack([np.cos(a) * L / 16.5, np.sin(a) * .13]), (), -.02, .04, "paint", WHITE), [(x, 0, -.17)], R=STAND)
            p.put(k, [(0, e * (D + .32), H + rise + .02)], R=R)
    p.ball((0, D + .32, H + rise + .20), .11, "gloss", YELLOW, 14, 10)
    # door with frame
    p.box(-.62, .62, D - .02, D + .05, .1, 2.42, "paint", WHITE, .02)
    for i in range(6):
        p.box(-.5 + i / 6, -.5 + (i + 1) / 6 - .01, D + .03, D + .09, .16, 2.3, "gloss", trim if kind % 2 == 0 else col, .012)
    if kind % 3 == 0:                                           # a heart, a star or a fish on the door
        t = np.linspace(0, 2 * PI, 31)[:-1]
        shape = np.column_stack([.022 * 16 * np.sin(t) ** 3, .022 * (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t))])
    elif kind % 3 == 1:
        t = np.linspace(0, 2 * PI, 11)[:-1] + PI / 2
        r = np.where(np.arange(10) % 2, .15, .34)
        shape = np.column_stack([r * np.cos(t), r * np.sin(t)])
    else:
        t = np.linspace(.35, 2 * PI - .35, 22)
        shape = np.vstack([np.column_stack([.30 * np.cos(t), .19 * np.sin(t)]), [(.48, -.20), (.42, 0), (.48, .20)]])[::1]
        shape = shape * [-1, 1]
    if np.sum(shape[:, 0] * np.roll(shape[:, 1], -1) - np.roll(shape[:, 0], -1) * shape[:, 1]) < 0:
        shape = shape[::-1]
    p.put(Part().plate(shape, (), 0, .04, "gloss", YELLOW if kind % 3 == 1 else WHITE), [(0, D + .09, 1.62)], R=STAND)
    p.ball((.36, D + .14, 1.12), .05, "gloss", YELLOW, 10, 6)
    # a deck in front with two steps, and a rail with a towel over it
    for i in range(7):
        p.box(-1.75, 1.75, D + .05 + i * .16, D + .05 + (i + 1) * .16 - .015, .02, .10, "wood", shade(WOODY, rng.uniform(.9, 1.08)), .01)
    p.box(-.8, .8, D + 1.18, D + 1.5, -.35, -.10, "wood", WOODY, .02)
    p.box(-1.75, 1.75, D + .05, D + 1.16, -.6, .02, "wood", "#8f6a42", .02)
    s = -1 if kind % 2 else 1
    for x in (s * .95, s * 1.70):
        p.cyl((x, D + 1.08, .05), (x, D + 1.08, .98), .035, "paint", WHITE, 8)
    p.cyl((s * .92, D + 1.08, .98), (s * 1.74, D + 1.08, .98), .035, "paint", WHITE, 8)
    tw = (PINK, YELLOW, BLUE, TEAL)[kind % 4]
    rows = [[(s * 1.32 + x, D + 1.08 + y, z) for x in np.linspace(-.27, .27, 9)] for y, z in ((-.045, .52), (-.045, .97), (0, 1.02), (.045, .97), (.045, .42))]
    cols = np.array([[rgb(WHITE if (j // 2) % 2 else tw) for j in range(8)] for _ in range(4)])
    p.sheet(rows, "fabric", cols, smooth=False, two=True)
    # what leans against the wall
    if kind % 3 == 0:
        plank(p, (-s * 1.2, D + .22, 0), RED, YELLOW)
    elif kind % 3 == 1:
        boei(p, (-s * 1.15, D + .10, 1.55), .28)
    else:
        for k, c in enumerate((YELLOW, BLUE)):
            p.lathe([(0, 0), (.12, 0), (.17, .26), (.155, .26), (.11, .03), (0, .03)], "gloss", c, 16, (-s * (1.0 + k * .4), D + .5, .10))
    bunt(p, (-1.72, D + .36, 2.95), (1.72, D + .36, 2.95), 11)
    return p


def plank(p, at, c0, c1, h=2.15, tilt=.10):
    """A surfboard standing up."""
    x, y, z = at
    t = np.linspace(0, 2 * PI, 29)[:-1]
    o = np.column_stack([.27 * np.cos(t) * (1 - .18 * np.sin(t)), h / 2 + h / 2 * np.sin(t)])
    q = Part().plate(o, (), 0, .07, "gloss", c0)
    q.plate(np.column_stack([rect(-.05, .05, .12, h - .12)[:, 0], rect(-.05, .05, .12, h - .12)[:, 1]]), (), .07, .006, "gloss", c1)
    p.put(q, [(x, y, z + .02)], R=rotx(tilt) @ STAND)


def kiosk():
    """4.2 x 4.2 m, 3.2 m high, with a hatch, a counter with tubs of ice, a scalloped awning, pictures of ices and a giant ice on the roof."""
    p = Part()
    W, H = 2.1, 3.2
    p.box(-W - .06, W + .06, -W - .06, W + .06, -.5, .16, "stone", "#e9dcc4", .03)
    n = 16
    for side in range(4):
        R = rotz(side * PI / 2)
        for i in range(n):                                      # upright stripes, pink and cream
            x0, x1 = -W + i * 2 * W / n, -W + (i + 1) * 2 * W / n
            c = "#ff9cc0" if i % 2 else CREAM_
            q = Part()
            if side == 0 and -1.55 < (x0 + x1) / 2 < 1.55:
                q.box(x0, x1, W - .08, W, .1, 1.12, "gloss", c, .004)
                q.box(x0, x1, W - .08, W, 2.5, H, "gloss", c, .004)
            else:
                q.box(x0, x1, W - .08, W, .1, H, "gloss", c, .004)
            p.put(q, [(0, 0, 0)], R=R)
        p.put(Part().box(-W - .05, W + .05, W - .02, W + .06, .1, .34, "gloss", TEAL, .02), [(0, 0, 0)], R=R)
    # the hatch: behind it a lit back wall with shelves, jars and cups
    p.box(-1.6, 1.6, .6, .66, .2, 2.7, "glowpaint", rgb("#ffe9c4", .5), .01)
    for s in (-1, 1):
        p.box(s * 1.58 - .05, s * 1.58 + .05, .6, W, .2, 2.6, "paint", CREAM_, .01)
    p.box(-1.6, 1.6, .6, W, 2.5, 2.56, "paint", CREAM_, .01)
    for z in (1.55, 2.0):
        p.box(-1.5, 1.5, .66, .92, z, z + .04, "wood", WOODY, .008)
        for k in range(9):
            x = -1.32 + k * .33
            c = (RED, YELLOW, GREEN, PINK, BLUE, ORANGE)[(k * 5 + int(z * 7)) % 6]
            if (k + int(z)) % 3:
                p.lathe([(0, 0), (.075, 0), (.08, .16), (.05, .20), (.05, .23), (0, .23)], "gloss", c, 12, (x, .79, z + .04))
            else:
                cone(p, (x, .79, z + .04), .30, (c, CREAM_))
    p.box(-1.75, 1.75, W - .55, W + .42, 1.10, 1.18, "gloss", WHITE, .03)
    for k in range(6):                                          # the tubs with ice
        x = -1.25 + k * .5
        p.box(x - .21, x + .21, W - .42, W - .05, 1.16, 1.26, "steel", "#dfe5e8", .02)
        ell(p, (x, W - .235, 1.27), (.18, .15, .11), ("#ff8fb8", "#7a4a2e", "#fff0c4", "#8ed6a0", "#ffb347", "#b58cf0")[k], "gloss", 14, 8)
    for s in (-1, 1):                                           # cones in a stand
        for k in range(3):
            cone(p, (s * (1.42 + .0 * k), W + .05 + k * .13, 1.18), .32, (("#ff8fb8", "#8ed6a0", "#ffd23f")[k], CREAM_))
    # awning
    m = 14
    a0, a1 = np.array([0, W - .02, 2.66]), np.array([0, W + 1.25, 2.20])
    for i in range(m):
        x0, x1 = -1.95 + i * 3.9 / m, -1.95 + (i + 1) * 3.9 / m
        c = "#ff6fa8" if i % 2 else WHITE
        p.sheet([[(x0, a0[1], a0[2]), (x1, a0[1], a0[2])], [(x0, a1[1], a1[2]), (x1, a1[1], a1[2])]], "fabric", c, smooth=False, two=True)
        t = np.linspace(PI, 2 * PI, 9)
        o = np.column_stack([(x0 + x1) / 2 + np.cos(t) * (x1 - x0) / 2, np.sin(t) * .15 - .09])
        o = np.vstack([o, [(x1, 0), (x0, 0)]])
        p.put(Part().plate(o, (), 0, .02, "fabric", c), [(0, a1[1] - .01, a1[2])], R=STAND)
    for s in (-1, 1):
        p.cyl((s * 1.9, W, 1.75), (s * 1.9, W + 1.2, 2.2), .025, "steel", "#cfd6da", 8)
    # pictures of ices on both sides
    for s in (-1, 1):
        R = rotz(-s * PI / 2)
        q = Part()
        o = rrect(-1.2, 1.2, .75, 2.75, .2)
        q.plate(o, (), 0, .06, "gloss", TEAL)
        q.plate(rrect(-1.1, 1.1, .85, 2.65, .16), (), .06, .01, "gloss", "#fff6e2")
        p.put(q, [R @ np.array([0, W, 0])], R=R @ STAND)
        r = Part()
        for k in range(3):
            cone(r, (-.68 + k * .68, .12, .98), 1.25 if k == 1 else 1.02, ((PINK, CREAM_, "#7a4a2e"), ("#8ed6a0", "#ff8fb8", YELLOW), (ORANGE, WHITE))[k])
        p.put(r, [R @ np.array([0, W + .02, 0])], R=R)
    # roof with a rim of melted ice, bulbs, and the giant
    p.box(-W - .25, W + .25, -W - .25, W + .25, H, H + .16, "gloss", CREAM_, .05)
    line = line_points(rrect(-W - .27, W + .27, -W - .27, W + .27, .1), .42)
    rng = np.random.default_rng(8)
    for x, y in line:
        d = rng.uniform(.16, .46)
        ell(p, (x, y, H + .10), (.25, .25, .13), "#ff8fb8")
        ell(p, (x, y, H + .10 - d / 2), (.10, .10, d / 2 + .08), "#ff8fb8")
    bulbs(p, [(x, y, H + .27) for x, y in line_points(rrect(-W - .2, W + .2, -W - .2, W + .2, .1), .5)], .055)
    p.lathe([(1.0, H + .16), (.95, H + .42), (.62, H + .52), (.50, H + .9), (0, H + .9)], "gloss", TEAL, 32)
    g = Part()
    s, z0 = 2.35, H + .55
    g.lathe([(0, 0), (.05, 0), (.36, 1.0), (.42, 1.03), (.42, 1.12), (.36, 1.16), (0, 1.16)], "wood", "#e2a04c", 36, hard=50)
    for k in range(10):
        for e in (-1, 1):
            t = np.linspace(.10, .98, 14)
            a = k / 10 * 2 * PI + e * t * 1.5
            r = .05 + (.36 - .05) * t
            g.pipe(np.column_stack([r * np.cos(a), r * np.sin(a), t]), .011, "wood", "#b9742c", 5)
    z = 1.20
    for i, (c, r) in enumerate((("#7a4a2e", .43), ("#ff8fb8", .38), ("#fff4d8", .32))):
        z += r * .55
        ell(g, (0, 0, z), (r, r, r * .92), c, "gloss", 28, 18)
        a = np.linspace(0, 2 * PI, 11)[:-1] + i
        for q in a:                                             # the frill where a scoop rests on the next
            ell(g, (r * .93 * math.cos(q), r * .93 * math.sin(q), z - r * .42), (r * .27, r * .27, r * .22), c, "gloss", 10, 7)
        z += r * .62
    d = np.random.default_rng(4)
    for k in range(46):                                         # sprinkles
        u = unit(d.normal(size=3)); u[2] = abs(u[2])
        c = np.array([0, 0, z - .32 * .62]) + u * .325
        w = unit(np.cross(u, d.normal(size=3))) * .035
        g.cyl(c - w, c + w, .012, "gloss", (RED, YELLOW, BLUE, GREEN, PINK)[k % 5], 6)
    g.ball((0, 0, z + .12), .11, "gloss", RED, 16, 10)
    g.pipe(curve([(0, 0, z + .2), (.03, 0, z + .36), (.12, 0, z + .46)], 6), .012, "gloss", GREEN, 5)
    f = Part().box(-.06, .06, -.02, .02, -.05, .75, "wood", "#e8b25e", .01)
    g.put(f, [(.26, 0, 1.75)], R=roty(.42))
    p.put(g, [(0, 0, z0)], scale=s)
    words(p, "IJS", 0, W + .07, 2.88, .46, YELLOW, .10)
    return p


def toren():
    """The tower of the lifeguard: a deck at 4.2 m on four crossed legs, a little house, a ladder, a buoy, a flag."""
    p = Part()
    L = 1.55
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.cyl((sx * (L + .28), sy * (L + .28), -.4), (sx * L, sy * L, 4.05), .11, "paint", WHITE, 12)
            p.box(sx * (L + .28) - .22, sx * (L + .28) + .22, sy * (L + .28) - .22, sy * (L + .28) + .22, -.5, .10, "concrete", "#d9d2c2", .03)
    for k in range(4):
        R = rotz(k * PI / 2)
        for a, b in (((-L - .2, .9), (L + .06, 3.3)), ((L + .2, .9), (-L - .06, 3.3))):
            p.cyl(R @ np.array([a[0], L + .14, a[1]]), R @ np.array([b[0], L + .02, b[1]]), .05, "gloss", RED, 8)
    for i in range(16):
        y = -2.1 + i * 4.2 / 16
        p.box(-2.1, 2.1, y + .01, y + 4.2 / 16 - .01, 4.05, 4.15, "wood", shade(WOODY, (1.05 if i % 2 else .94)), .01)
    p.box(-2.15, 2.15, -2.15, 2.15, 3.92, 4.05, "paint", WHITE, .02)
    for k in range(4):                                          # rail, open at the ladder
        R = rotz(k * PI / 2)
        for h in (.45, .9):
            for x0, x1 in (((-2.05, 2.05),) if k != 1 else ((-2.05, -.5), (.5, 2.05))):
                p.cyl(R @ np.array([x0, 2.05, 4.15 + h]), R @ np.array([x1, 2.05, 4.15 + h]), .035, "paint", WHITE, 8)
        for x in (-2.05, -1.0, 0 if k != 1 else -.5, 1.0 if k != 1 else .5):
            p.cyl(R @ np.array([x, 2.05, 4.15]), R @ np.array([x, 2.05, 5.08]), .035, "paint", WHITE, 8)
    # the house: red, open to the sea with a wide window
    p.box(-1.35, 1.35, -1.6, -1.52, 4.15, 6.35, "gloss", RED, .02)
    for s in (-1, 1):
        p.box(s * 1.35 - .04, s * 1.35 + .04, -1.6, .75, 4.15, 6.35, "gloss", RED, .02)
        p.box(s * 1.36 - .05, s * 1.36 + .05, -1.1, .3, 5.15, 5.95, "darkglass", "#5f8ea6", .02)
    p.box(-1.35, 1.35, .67, .75, 4.15, 5.0, "gloss", RED, .02)
    p.box(-1.35, 1.35, .67, .75, 6.05, 6.35, "gloss", RED, .02)
    p.box(-1.28, 1.28, .69, .72, 5.0, 6.05, "darkglass", "#7fb2c8", .005)
    for x in (-1.31, 0, 1.31):
        p.box(x - .05, x + .05, .66, .78, 5.0, 6.05, "paint", WHITE, .01)
    p.box(-.5, .5, .75, .78, 4.38, 4.62, "gloss", WHITE, .01)
    p.box(-.12, .12, .75, .785, 4.24, 4.76, "gloss", WHITE, .01)
    p.box(-.24 - .26, .5, .75, .785, 4.40, 4.60, "gloss", WHITE, .01)
    for s in (-1, 1):                                           # roof of two planes with stripes
        q = Part()
        for i in range(8):
            x0 = i * 1.85 / 8 * s
            x1 = (i + 1) * 1.85 / 8 * s
            q.box(min(x0, x1), max(x0, x1), -2.0, 1.35, 0, .08, "gloss", WHITE if i % 2 else RED, .01)
        p.put(q, [(0, 0, 6.85)], R=roty(s * .30))
    p.box(-1.3, 1.3, -1.55, .7, 6.3, 6.5, "paint", WHITE, .02)
    p.cyl((1.2, -1.3, 6.4), (1.2, -1.3, 9.1), .035, "steel", "#dfe5e8", 8)
    for k in range(2):
        rows = [[(1.22 + x * 1.15, -1.3 + .10 * math.sin(x * 6.5), 9.0 - k * .36 - h * .36) for h in (0, 1)] for x in np.linspace(0, 1, 9)]
        p.sheet(rows, "fabric", (RED, YELLOW)[k], None, True, two=True)
    # ladder on the side
    for s in (-1, 1):
        p.cyl((-3.45, s * .36, -.3), (-2.1, s * .36, 4.9), .045, "paint", WHITE, 8)
    for k in range(13):
        t = k / 14.5
        p.cyl((-3.45 + 1.35 * t, -.36, -.3 + 5.2 * t), (-3.45 + 1.35 * t, .36, -.3 + 5.2 * t), .03, "gloss", YELLOW, 8)
    boei(p, (-.9, 2.10, 4.62), .30)
    plank(p, (1.75, 1.95, 0), YELLOW, BLUE, 2.4, .12)
    return p


def kasteel(kind):
    """A sandcastle, 1 = half its width at the walls (scaled in the game): battlements, round towers with cones, a gate, a moat wall, shells and flags."""
    p, rng = Part(), np.random.default_rng(20 + kind)
    m = "concrete"
    # the heap it stands on
    a = np.linspace(0, 2 * PI, 33)
    rows = []
    for r, z in ((2.35, -.12), (2.05, .05), (1.72, .16), (1.45, .20)):
        w = 1 + .06 * np.sin(a * 5 + kind) + .03 * np.sin(a * 11)
        rows.append([(r * w_ * math.cos(b), r * w_ * math.sin(b), z) for b, w_ in zip(a, w)])
    p.sheet(rows, m, SAND, flip=True)
    p.plate(circle(0, 0, 1.52, 28), (), .19, 0, m, SAND)

    def tower(x, y, r, h, tip=True):
        p.lathe([(r * 1.10, .1), (r * 1.03, h * .3), (r, h * .86), (r * 1.18, h * .90), (r * 1.18, h), (0, h)], m, SAND, 22, (x, y, 0), hard=30)
        n = max(6, int(r * 22))
        for k in range(n):
            b = k * 2 * PI / n
            q = Part().box(-r * .16, r * .16, -r * .13, r * .13, 0, .11, m, SAND, .012)
            p.put(q, [(x + r * 1.04 * math.cos(b), y + r * 1.04 * math.sin(b), h - .01)], yaw=b + PI / 2)
        if tip:
            p.lathe([(r * .90, h), (r * .55, h + r * .95), (.03, h + r * 1.95), (0, h + r * 1.98)], m, DAMP, 20, (x, y, 0), hard=50)
        for k in range(3):
            b = rng.uniform(0, 2 * PI)
            ell(p, (x + r * 1.02 * math.cos(b), y + r * 1.02 * math.sin(b), h * rng.uniform(.45, .75)), (.045, .045, .07), "#4a3524", "rubber", 8, 6)
        return h + r * 1.95

    for s in range(4):                                          # walls with battlements
        R = rotz(s * PI / 2)
        q = Part().box(-1, 1, .78, 1.02, .1, .86, m, SAND, .04)
        for k in range(7):
            q.box(-.9 + k * .27, -.9 + k * .27 + .15, .80, 1.0, .84, 1.0, m, SAND, .02)
        p.put(q, [(0, 0, 0)], R=R)
    for sx in (-1, 1):
        for sy in (-1, 1):
            tower(sx * .95, sy * .95, .34, 1.15 + .12 * ((sx + sy + kind) % 3))
    top = tower(0, -.05, .52, 1.75)
    # gate with a drawbridge
    t = np.linspace(0, PI, 13)
    arch = np.vstack([np.column_stack([.27 * np.cos(t), .42 + .27 * np.sin(t)]), [(-.27, .08), (.27, .08)]])
    upright(p, arch, (), 1.03, .02, "wood", "#6e4d2a")
    p.box(-.27, .27, 1.02, 1.75, .14, .19, "wood", "#8f6a42", .01)
    # shells and stones pressed into the walls
    for k in range(26):
        b = rng.uniform(0, 2 * PI)
        r = rng.uniform(1.55, 2.0)
        ell(p, (r * math.cos(b), r * math.sin(b), .22 - (r - 1.5) * .28), (.07, .055, .035), ("#fff3e2", "#ffc9b8", "#e9d2f0", "#d9e6ea")[k % 4], "gloss", 8, 5)
    for k in range(7):
        x = -.78 + k * .26
        if abs(x) > .33:
            ell(p, (x, 1.03, .62), (.06, .03, .06), ("#fff3e2", "#ffc9b8")[k % 2], "gloss", 8, 5)
    col = (RED, BLUE, YELLOW, GREEN)[kind]
    for x, y, h, s in ((0, -.05, top, 1.0), (.95, .95, 2.0, .6), (-.95, .95, 2.0, .6)):
        p.cyl((x, y, h - .25), (x, y, h + .62 * s), .014, "wood", "#d9b27a", 6)
        rows = [[(x + u * .46 * s, y + .05 * math.sin(u * 6), h + .60 * s - v * .30 * s * (1 - u * .7)) for v in (0, 1)] for u in np.linspace(0, 1, 6)]
        p.sheet(rows, "fabric", col, None, True, two=True)
    # a bucket and a spade beside it
    p.lathe([(0, 0), (.15, 0), (.21, .34), (.23, .34), (.23, .37), (.19, .37), (.14, .04), (0, .04)], "gloss", (BLUE, YELLOW, RED, PINK)[kind], 20, (1.75, 1.35, .12))
    p.pipe(np.array([(1.75 + .21 * math.cos(b), 1.35, .48 + .20 * math.sin(b)) for b in np.linspace(0, PI, 9)]), .012, "gloss", WHITE, 5)
    q = Part().cyl((0, 0, .28), (0, 0, .85), .022, "wood", "#e8b25e", 8)
    q.box(-.09, .09, -.015, .015, -.05, .30, "gloss", RED, .01)
    q.cyl((-.08, 0, .86), (.08, 0, .86), .022, "gloss", RED, 8)
    p.put(q, [(-1.65, 1.35, .1)], R=rotx(.25))
    return p


def bed(kind):
    """A sunbed with a striped mattress and a rolled towel; the head end towards -y."""
    p = Part()
    c = (BLUE, RED, TEAL, YELLOW)[kind]
    line = curve([(0, -1.02, .74), (0, -.45, .36), (0, -.1, .31), (0, .95, .31)], 14)
    p.sweep(line, rrect(-.31, .31, -.03, .03, .02, 1), "wood", WOODY, up=(0, 0, 1))
    u = np.linspace(-.30, .30, 8)
    rows = [[(x, q[1], q[2] + .075) for x in u] for q in line]
    cols = np.array([[rgb(WHITE if j % 2 else c) for j in range(7)] for _ in range(len(line) - 1)])
    p.sheet(rows, "fabric", cols, smooth=False, two=True)
    for s in (-1, 1):
        for y in (-.55, .8):
            p.cyl((s * .28, y, 0), (s * .28, y, .32), .025, "wood", WOODY, 8)
    p.cyl((-.24, -.86, .74), (.24, -.86, .74), .075, "fabric", WHITE, 12)
    return p


def scherm(kind):
    """A beach parasol, 2.5 m high, of twelve bent panels with a fringe."""
    p = Part()
    c0, c1 = ((RED, WHITE), (BLUE, WHITE), (YELLOW, ORANGE), (PINK, WHITE), (TEAL, YELLOW), (GREEN, WHITE))[kind]
    n, r, h = 12, 1.75, 2.62
    a = np.arange(n * 2 + 1) / (n * 2) * 2 * PI
    rows = []
    for u in (.015, .25, .5, .75, 1.0):
        rows.append([(r * u * (1 if j % 2 == 0 else .985 - .03 * u) * math.cos(b), r * u * (1 if j % 2 == 0 else .985 - .03 * u) * math.sin(b), h - .60 * u ** 1.7 - (.035 * u if j % 2 else 0)) for j, b in enumerate(a)])
    cols = np.array([[rgb(c0 if (j // 2) % 2 else c1) for j in range(n * 2)] for _ in range(4)])
    p.sheet(rows, "fabric", cols, smooth=False, flip=True, two=True)
    last = np.array(rows[-1])
    fringe = last - [0, 0, 1] * np.where(np.arange(len(last)) % 2, .20, .10)[:, None]
    p.sheet([last, fringe * [1.01, 1.01, 1]], "fabric", np.array([[rgb(c1 if (j // 2) % 2 else c0) for j in range(n * 2)]]), smooth=False, two=True)
    p.cyl((0, 0, -.3), (0, 0, h + .04), .032, "wood", "#e8d2a8", 10)
    p.ball((0, 0, h + .07), .06, "gloss", c0, 12, 8)
    for k in range(n):
        b = k * 2 * PI / n
        p.cyl((0, 0, h - .55), (r * .55 * math.cos(b), r * .55 * math.sin(b), h - .60 * .55 ** 1.7 - .03), .009, "steel", "#dfe5e8", 5)
    return p


def net():
    """The volleyball net, 12 m wide: posts with pads, a net of cords with a yellow band and four flags."""
    p = Part()
    for s in (-1, 1):
        p.cyl((s * 6, 0, -.5), (s * 6, 0, 2.62), .06, "gloss", BLUE, 12)
        p.cyl((s * 6, 0, .1), (s * 6, 0, 1.7), .14, "gloss", RED, 16)
        p.ball((s * 6, 0, 2.66), .09, "gloss", YELLOW, 12, 8)
        p.cyl((s * 6, 0, 2.4), (s * 7.5, .0, 0), .012, "rubber", "#f4efe2", 5)
    sag = lambda x: -.05 * (1 - (x / 6) ** 2)
    xs = np.linspace(-6, 6, 41)
    for x in xs:
        p.cyl((x, 0, 1.5 + sag(x)), (x, 0, 2.45 + sag(x)), .007, "rubber", "#f6f3ea", 4)
    for k in range(5):
        z = 1.5 + k * .19
        p.pipe(np.column_stack([xs[::4], np.zeros(11), z + sag(xs[::4])]), .007, "rubber", "#f6f3ea", 4)
    for z in (1.46, 2.42):
        rows = [[(x, 0, z + sag(x)), (x, 0, z + .08 + sag(x))] for x in xs[::4]]
        p.sheet(rows, "fabric", YELLOW, None, True, two=True)
    return p


def meeuw():
    """The body of a gull that sails high up, 0.75 m long, its beak towards +x (these axes are the game's own)."""
    p = Part()
    ell(p, (0, 0, 0), (.29, .105, .10), WHITE, "gloss", 18, 12)
    ell(p, (-.03, 0, .035), (.24, .085, .075), "#b9c1c8", "gloss", 16, 10)
    ell(p, (.27, 0, .055), (.10, .072, .070), WHITE, "gloss", 14, 10)
    p.cyl((.35, 0, .05), (.455, 0, .036), .022, "gloss", "#f5a51e", 10, .006)
    for s in (-1, 1):
        ell(p, (.31, s * .060, .075), (.012, .008, .012), "#15181b", "gloss", 8, 6)
        p.cyl((-.10, s * .035, -.07), (-.27, s * .035, -.06), .010, "gloss", "#f5a51e", 6)
    a = np.linspace(-.42, .42, 9)
    rows = [[(-.24, .05 * k, .01) for k in np.linspace(-1, 1, 9)], [(-.24 - .20 * math.cos(b), .24 * math.sin(b), .012) for b in a]]
    p.sheet(rows, "gloss", WHITE, None, True, two=True)
    return p


def vleugel(s):
    """One wing, 1.05 m, its root at the origin: grey above, white below, a black tip with white spots, bent like an M."""
    p = Part()
    u = np.linspace(0, 1, 15)
    Y = s * (.03 + 1.05 * u)
    Z = .20 * np.sin(u * 3.0) - .10 * u ** 2
    lead = .13 + .10 * np.sin(np.clip(u / .45, 0, 1) * PI / 2) - .52 * np.clip(u - .40, 0, 1) ** 1.35
    chord = .27 * (1 - u ** 2.2) + .035
    rows = []
    for t, h in ((0, 0), (.18, .022), (.5, .018), (1, 0)):
        rows.append(np.column_stack([lead - chord * t, Y, Z + h * (1 - u)]))
    grey, white, black = rgb("#aeb8c0"), rgb(WHITE), rgb("#1c1f23")
    top = np.array([[black if u[j] > .80 else white if k == 2 and u[j] < .8 else grey for j in range(14)] for k in range(3)])
    p.sheet(rows, "gloss", top, None, True, two=False, flip=s > 0)
    low = np.array([[black if u[j] > .84 else white for j in range(14)] for k in range(3)])
    p.sheet([r - [0, 0, .006] for r in rows], "gloss", low, None, True, two=False, flip=s < 0)
    return p


def alle(parts):
    parts["Meeuw"], parts["Meeuwvleugel0"], parts["Meeuwvleugel1"] = meeuw(), vleugel(-1), vleugel(1)
    for k, (c, t) in enumerate(((RED, "#fff0e0"), (BLUE, "#ffffff"), (YELLOW, "#fff8d8"), (GREEN, "#ffffff"), (PINK, "#fff0f6"), (PURPLE, "#f4ecff"), (ORANGE, "#fff4e0"), (TEAL, "#ffffff"))):
        parts["Strandhuis%d" % k] = huisje(c, t, k)
    parts["IJskiosk"], parts["Reddertoren"], parts["Strandnet"] = kiosk(), toren(), net()
    for k in range(4):
        parts["Zandkasteel%d" % k], parts["Strandbed%d" % k] = kasteel(k), bed(k)
    for k in range(6):
        parts["Strandscherm%d" % k] = scherm(k)


if __name__ == "__main__":                                      # blender -b --factory-startup --python strand.py -- [--fbx] [--foto] : only the beach, with pictures
    ps = Parts()
    alle(ps)
    obs = export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        row = {"huis": [("Strandhuis%d" % k, (k * 4.6, 0)) for k in range(8)], "kiosk": [("IJskiosk", (100, 0)), ("Reddertoren", (110, 0))],
               "zand": [("Zandkasteel%d" % k, (200 + k * 5, 0)) for k in range(4)] + [("Strandbed%d" % k, (200 + k * 5, 6)) for k in range(4)] + [("Strandscherm%d" % k, (200 + k * 3.8, 8.5)) for k in range(6)], "net": [("Strandnet", (300, 0))]}
        for l in row.values():
            for n, (x, y) in l:
                ob = to_blender(ps[n].pack(), n, material)
                ob.location = (x, -y, 0)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        for n, at, to, lens in (("huis", (12, 20, 4), (16, 0, 1.6), 24), ("huis2", (3, 9, 2), (6, 0, 1.8), 28), ("kiosk", (97, 11, 2.2), (101, 0, 3.6), 24), ("toren", (105, 12, 2.0), (110, 0, 4.4), 24), ("zand", (207, 17, 3.2), (207, 0, .8), 22), ("zand2", (201.5, 5.0, 2.2), (202.5, 0, .8), 24)):
            shoot(out / (n + ".jpg"), at, to, lens, (1100, 620), 16)
