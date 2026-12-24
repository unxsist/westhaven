"""Everything to play on the top deck: court, climbing wall, ferris wheel, mini golf, surf machine, chess, table tennis. And the funnels."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *

Z = L.Z_TOP
W = "#f4f6f7"
RAIN = ["#e2262c", "#f58a1f", "#fdd02a", "#3bb54a", "#2a86d8", "#7a3fb4"]


def line(t, pts, w, z, col="#f5f5f2"):
    """A painted line on the floor."""
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        d = np.array([x1 - x0, y1 - y0], float)
        n = np.linalg.norm(d)
        d /= n
        s = np.array([-d[1], d[0]]) * w / 2
        a, b = np.array([x0, y0]) - d * w / 2, np.array([x1, y1]) + d * w / 2
        t.plate(np.array([a - s, b - s, b + s, a + s]), (), z, 0, "rubber", col)


def ring(t, x, y, r, w, z, col="#f5f5f2", n=48, a0=0., a1=2 * PI):
    a = np.linspace(a0, a1, n + 1)
    P = [np.stack([x + q * np.cos(a), y + q * np.sin(a), np.full(n + 1, z)], 1) for q in (r - w / 2, r + w / 2)]
    t.sheet(P, "rubber", col)


def court(parts):
    t = parts["ThingsS"]
    f = parts["DeckS"]
    x0, x1, y0, y1 = L.COURT
    z = Z + .012
    f.plate(rect(x0, x1, y0, y1), (), z, 0, "rubber", "#2d7fb8")
    f.plate(rect(x0 + 1, x1 - 1, y0 + 1, y1 - 1), (), z + .004, 0, "rubber", "#e8742c")
    z += .008
    cy = (y0 + y1) / 2
    line(f, [(x0 + 1, y0 + 1), (x1 - 1, y0 + 1), (x1 - 1, y1 - 1), (x0 + 1, y1 - 1), (x0 + 1, y0 + 1)], .1, z)
    line(f, [(0, y0 + 1), (0, y1 - 1)], .1, z)
    ring(f, 0, cy, 2.2, .1, z)
    f.plate(circle(0, cy, 2.15, 40), (), z - .002, 0, "rubber", "#2d7fb8")
    floor_sign(f, "p_welp", 0, cy, z - .006, -PI / 2, 2.2)
    for s in (-1, 1):
        ring(f, s * (x1 - 1), cy, 4.0, .1, z, a0=PI / 2 if s > 0 else -PI / 2, a1=PI * 1.5 if s > 0 else PI / 2)
        # goal with its net
        gx = s * 11.35
        g = Part()
        g.pipe([(0, -2, 0), (0, -2, 2.05), (0, 2, 2.05), (0, 2, 0)], .05, "gloss", "#f6f7f8", 10)
        g.pipe([(.0, -2, 2.05), (.55, -2, 1.95), (.62, -2, 0), (.62, 2, 0), (.55, 2, 1.95), (0, 2, 2.05)], .03, "steel", WHITE, 6)
        for P in ([(0, -2, 2.0), (0, 2, 2.0), (.55, 2, 1.92), (.55, -2, 1.92)], [(.55, -2, 1.92), (.55, 2, 1.92), (.62, 2, .03), (.62, -2, .03)],
                  [(0, -2, 2.0), (.55, -2, 1.92), (.62, -2, .03), (0, -2, .03)], [(0, 2, 2.0), (.55, 2, 1.92), (.62, 2, .03), (0, 2, .03)]):
            P = np.array(P)
            e0, e1 = np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[2] - P[1])
            U = np.array([(0, 0), (e0, 0), (e0, e1), (0, e1)]) * 1.4
            T = np.array([(0, 1, 2), (0, 2, 3)])
            g.add("net", P, T, None, U[T], rgb("#f6f8f9"))
        for k in range(4):                              # red bands on the posts
            g.cyl((0, -2, .3 + k * .45), (0, -2, .5 + k * .45), .054, "gloss", "#e2262c", 10)
            g.cyl((0, 2, .3 + k * .45), (0, 2, .5 + k * .45), .054, "gloss", "#e2262c", 10)
        t.put(g, [(gx, cy, Z)], 0 if s > 0 else PI)
        # basket above it
        b = Part()
        b.pipe([(.75, 0, 0), (.75, 0, 3.4), (.1, 0, 3.75)], .08, "paint", "#1f6fd0", 10)
        b.box(.0, .05, -.75, .75, 3.1, 4.1, "gloss", W, .02)
        b.boxes([[-.008, 0, -.3, .3, 3.2, 3.24], [-.008, 0, -.3, .3, 3.6, 3.64], [-.008, 0, -.3, -.26, 3.2, 3.64], [-.008, 0, .26, .3, 3.2, 3.64]], "paint", "#e2262c", 0)
        b.pipe([(-.28 + .24 * math.cos(a), .24 * math.sin(a), 3.2) for a in np.arange(20) / 20 * 2 * PI], .015, "gloss", "#f4642c", 6, True)
        a = np.linspace(0, 2 * PI, 17)
        P = np.array([[(-.28 + r * math.cos(v), r * math.sin(v), zz) for v in a] for r, zz in ((.235, 3.2), (.17, 2.8))])
        U = np.array([[(v, 0) for v in np.linspace(0, 2, 17)], [(v, .5) for v in np.linspace(0, 2, 17)]])
        b.sheet(P, "net", W, U)
        t.put(b, [(gx, cy, Z)], 0 if s > 0 else PI)
    # a ball, masts with lamps, score board
    football(t, (1.4, cy - 3.1, Z + .13), .13)
    for x in (-12.9, 12.9):
        for y in (107.4, 120.6):
            t.lathe([(0, 0), (.2, 0), (.2, .1), (.08, .3), (.06, 7.4)], "paint", "#e9eef0", 10, (x, y, Z))
            s = -1 if x > 0 else 1
            p = Part()
            p.box(-.06, .10, -.7, .7, -.22, .22, "paint", "#20282f", .03)
            p.boxes([[.10, .115, -.62 + .42 * k, -.28 + .42 * k, -.16, .16] for k in range(3)], "glow", rgb("#fffbe8"), 0)
            t.put(p, [(x, y, Z + 7.5)], R=rotz(0 if s > 0 else PI) @ roty(.55))
    atlas.panel(t, "s_sport", (0, 106.9, Z + 4.1), (-1, 0, 0), w=4.6)
    t.cyls([(-2.1, 107.0, Z + 3.6), (2.1, 107.0, Z + 3.6)], [(-2.1, 107.0, Z + 4.3), (2.1, 107.0, Z + 4.3)], .05, "steel", WHITE, 8)


def football(t, at, r):
    p = Part()
    p.ball((0, 0, 0), r, "gloss", "#f8f8f8", 18, 12)
    ph = (1 + 5 ** .5) / 2
    V = [(0, s, u * ph) for s in (-1, 1) for u in (-1, 1)] + [(s, u * ph, 0) for s in (-1, 1) for u in (-1, 1)] + [(u * ph, 0, s) for s in (-1, 1) for u in (-1, 1)]
    for v in np.array(V):
        n = unit(v)
        h = unit(np.cross(n, [.3, .5, .8]))
        k = np.cross(n, h)
        a = np.arange(5) / 5 * 2 * PI
        q = n * r * 1.004 + (np.cos(a)[:, None] * h + np.sin(a)[:, None] * k) * r * .34
        q = unit(q) * r * 1.012
        T = [(0, i, i + 1) for i in range(1, 4)]
        T = np.array(T)
        f = np.cross(q[T[0, 1]] - q[0], q[T[0, 2]] - q[0])
        p.add("gloss", q, T if f @ n > 0 else T[:, ::-1], None, None, rgb("#14181c"))
    t.put(p, [at])


def casing(parts):
    """The white house on the sports deck: climbing wall in front, funnels on top."""
    t = parts["Funnel"]
    x0, x1, y0, y1, z1 = L.CASING
    t.wall(rrect(x0, x1, y0, y1, .5, 5), Z, z1, "plate", W)
    t.plate(rrect(x0, x1, y0, y1, .5, 5), (), z1, 0, "rubber", "#6d8794")
    t.wall(rrect(x0 - .05, x1 + .05, y0 - .05, y1 + .05, .52, 5), z1 - .5, z1 + .9, "plate", W)
    t.wall(rrect(x0 - .05, x1 + .05, y0 - .05, y1 + .05, .52, 5)[::-1], z1, z1 + .9, "plate", W)
    for k, (a, b, c) in enumerate(((.55, .95, "#2f87c4"), (1.05, 1.2, "#8fd0ea"))):
        t.wall(rrect(x0 - .02, x1 + .02, y0 - .02, y1 + .02, .51, 5), Z + a, Z + b, "glowpaint", rgb(c, .3))
    # louvres and doors in the sides, pictures
    for s in (-1, 1):
        x = s * (x1 + .02)
        for y in (126.6, 131.4):
            t.box(x - .04, x + .04, y - 1.3, y + 1.3, Z + 5.0, Z + 8.0, "paint", "#c4ced3", .02)
            t.boxes([[x + s * .02 - .05, x + s * .02 + .05, y - 1.2, y + 1.2, Z + 5.1 + k * .22, Z + 5.24 + k * .22] for k in range(13)], "paint", "#9fb0b8", .01)
        t.box(x - .05, x + .05, 128.4, 129.6, Z, Z + 2.3, "paint", "#2f87c4", .03)
        t.cyl((x + s * .09, 129.4, Z + 1.0), (x + s * .09, 129.4, Z + 1.25), .02, "steel", WHITE, 6)
        atlas.panel(t, "p_klimmen", (s * (x1 + .06), 125.4, Z + 2.7), (0, -s, 0), h=1.3)
    for x in (-4.2, 0, 4.2):
        t.box(x - 1.4, x + 1.4, y1 - .02, y1 + .05, Z + 5.0, Z + 8.0, "paint", "#c4ced3", .02)
        t.boxes([[x - 1.3, x + 1.3, y1, y1 + .10, Z + 5.1 + k * .22, Z + 5.24 + k * .22] for k in range(13)], "paint", "#9fb0b8", .01)
    atlas.panel(t, "p_muziek", (-4.6, y1 + .06, Z + 2.2), (1, 0, 0), h=1.5)
    atlas.panel(t, "p_lift", (4.6, y1 + .06, Z + 2.2), (1, 0, 0), h=1.5)
    for s, yaw in ((-1, PI / 2), (1, PI / 2)):
        floor_arrow(parts["DeckS"], s * 4.6, y1 + 1.6, Z, PI / 2, 1.2)
    climbing(parts["ThingsS"])
    funnels(t)
    party(t, (0, 131.3, z1))


def climbing(t):
    """Faceted rock in colours with holds and ropes; it looks to the north."""
    x0, x1, _, _, z1 = L.CASING
    rng = np.random.default_rng(14)
    nx, nz = 19, 13
    X = np.linspace(x0 + .5, x1 - .5, nx)
    H = np.linspace(Z, z1 - .2, nz)
    D = rng.uniform(.05, .34, (nz, nx))
    D[:, 0] = D[:, -1] = .02
    D[-1] = .05
    P = np.zeros((nz, nx, 3))
    for i in range(nz):
        for j in range(nx):
            jx = rng.uniform(-.2, .2) if 0 < j < nx - 1 else 0
            jz = rng.uniform(-.2, .2) if 0 < i < nz - 1 else 0
            P[i, j] = (X[j] + jx, 124.0 - D[i, j], H[i] + jz)
    band_ = lambda x, z: int((z - Z) / 9 * 3.2 + math.sin(x * .7) * .55 + .6) % 4
    pal = ["#1f9dc2", "#35b6d4", "#f6c431", "#f27a35"]
    cols = np.array([[tone(pal[band_(X[j] + .3, H[i] + .3)], rng.uniform(.88, 1.1), .25) for j in range(nx - 1)] for i in range(nz - 1)])
    t.sheet(P, "glowpaint", cols, smooth=False, flip=True)
    # holds: four routes, each with its own colour
    h = Part()
    h.lathe([(0, .13), (.07, .12), (.13, .06), (.15, 0)][::-1], "gloss", WHITE, 9)
    big = Part().put(h, [(0, 0, 0)], 0, 1.5)
    R0 = np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])
    for k, c in enumerate(("#e2262c", "#fdfdfb", "#3bb54a", "#7a3fb4")):
        x = -4.8 + 3.2 * k
        for i in range(17):
            zz = Z + .55 + i * .48
            xx = x + .75 * math.sin(i * 1.9 + k) + rng.uniform(-.2, .2)
            jx = min(nx - 2, max(0, int((xx - X[0]) / (X[1] - X[0]))))
            jz = min(nz - 2, max(0, int((zz - H[0]) / (H[1] - H[0]))))
            d = max(D[jz, jx], D[jz + 1, jx], D[jz, jx + 1], D[jz + 1, jx + 1]) * .9
            t.put(h, [(xx, 124.0 - d, zz)], R=R0 @ rotz(rng.uniform(0, 6)), scale=rng.uniform(.8, 1.6), tint={"gloss": [rgb(c)[:3]]})
        t.cyl((x, 123.45, z1 + .25), (x, 123.4, Z + .25), .014, "fabric", c, 6)
        t.cyl((x, 124, z1 + .25), (x, 123.4, z1 + .25), .05, "steel", WHITE, 8)
        t.cyl((x - .03, 123.45, z1 + .25), (x + .03, 123.45, z1 + .25), .12, "steel", "#e2b13a", 14)
        # the bell he climbs for (IslandDek.h)
        t.lathe([(.03, .30), (.09, .27), (.13, .16), (.16, .06), (.22, 0), (.19, .01), (.13, .07), (.10, .16), (0, .22)][::-1], "steel", "#f2c84b", 20, (x, 123.4, z1 - .95))
        t.ball((x, 123.4, z1 - .95), .06, "gloss", "#e2262c", 10, 6)
        t.cyl((x, 123.4, z1 - .66), (x, 123.4, z1 - .5), .02, "steel", WHITE, 8)
    # mats below
    for k in range(4):
        t.box(-6.4 + 3.2 * k + .03, -3.2 + 3.2 * k - .03, 121.35, 123.7, Z + .0, Z + .05, "fabric", "#1f6fd0" if k % 2 else "#e2262c", .04)
    for s in (-1, 1):
        t.box(s * 6.75 - .28, s * 6.75 + .28, 123.7, 124.0, Z, z1 + .4, "paint", W, .05)
    t.box(-7.0, 7.0, 123.72, 124.0, z1 - .25, z1 + .5, "gloss", "#14457f", .06)


def party(t, at):
    """The red button on the roof between the funnels: whoever climbed up there presses it, and the funnels blow a rainbow."""
    x, y, z = at
    t.lathe([(0, 0), (.42, 0), (.42, .06), (.30, .12), (.20, .62), (.26, .74), (.34, .80), (.34, .86), (0, .86)], "gloss", "#fdc51c", 26, (x, y, z))
    t.lathe([(.27, .86), (.27, .92), (.25, .92)], "steel", "#eef2f4", 26, (x, y, z))
    t.lathe([(.23, .88), (.23, .97), (.17, 1.04), (.08, 1.07), (0, 1.08)], "glowpaint", rgb("#ff2b2b", .9), 26, (x, y, z))
    for k, c in enumerate(("#e2262c", "#fd8a1f", "#fdd02a", "#3bb54a", "#2a86d8", "#7a3fb4")):
        t.plate(circle(x, y, 1.45 - .16 * k, 44), (), z + .006 + .003 * k, 0, "rubber", c)
    t.plate(circle(x, y, .48, 32), (), z + .026, 0, "rubber", W)


def funnels(t):
    """Two swept fins with a wing between them, a whale on the sides and exhausts on top."""
    z0, z1 = 52.0, 66.0
    for s in (-1, 1):
        cx = s * 4.0
        rows = []
        zs = [z0, z0 + .6, 54, 56, 58, 60, 62, 64, 65.2, z1]
        for z in zs:
            u = (z - z0) / (z1 - z0)
            w = 2.45 - .75 * u
            y0, y1 = 125.6 + 2.6 * u ** 1.5, 133.0 + 1.1 * u
            if z == z1:
                w, y0, y1 = w - .15, y0 + .15, y1 - .15
            o = rrect(-w, w, y0, y1, min(w * .92, 1.9), 7)
            rows.append([(cx + x + s * .6 * u, y, z + (.9 * (y - y0) / (y1 - y0) if z > 62 else 0) * (z - 62) / 4) for x, y in o])
        P = np.array(rows)
        m = P.shape[1]
        cols = np.zeros((len(zs) - 1, m, 4), F)
        for i in range(len(zs) - 1):
            for j in range(m):
                y = P[i, j, 1]
                wave = 57.2 + 1.5 * math.sin((y - 125) * .75)
                c = "#1c6fae" if zs[i] + .9 > wave else "#eef5f8"
                cols[i, j] = rgb(c, .35)
        t.sheet(P, "glowpaint", cols, closed_v=True, flip=True)
        top = P[-1]
        c = top.mean(0)
        t.add("paint", np.vstack([c[None], top]), [(0, 1 + i, 1 + (i + 1) % m) for i in range(m)], None, None, rgb("#39444b"))
        for k, (dy, r, h) in enumerate(((-1.5, .55, 1.0), (.0, .62, 1.3), (1.5, .5, .9))):
            q = [(c[0], c[1] + dy, c[2] - .4), (c[0], c[1] + dy + .1, c[2] + h * .6), (c[0], c[1] + dy + .55, c[2] + h * 1.15)]
            t.pipe(curve(q, 8), r, "steel", "#5a6469", 18)
            t.cyl(q[-1], np.array(q[-1]) + [0, .03, .05], r * .86, "paint", "#0c0f12", 18)
        # bands of light
        for zz, cl in ((53.1, "#7fdcff"), (63.2, "#7fdcff")):
            i = int(np.searchsorted(zs, zz)) - 1
            u = (zz - zs[i]) / (zs[i + 1] - zs[i])
            q = P[i] * (1 - u) + P[i + 1] * u
            cc = q.mean(0)
            q = cc + (q - cc) * 1.012
            t.pipe(q, .07, "glow", rgb(cl), 6, True)
        # the whale on the outside
        x = cx + s * (2.45 - .75 * .6 + .36 + .05)
        pic = Part()
        pic.plate(circle(0, 0, 2.05, 40), (), 0, .12, "gloss", W)
        R = np.stack([[0, -s, 0], np.cross([s, 0, 0], [0, -s, 0]), [s, 0, 0]], 1).astype(float)
        lean = math.atan2(.75 + (-.6), 14)
        t.put(pic, [(x + .10 * s, 130.2, 60.4)], R=R)
        atlas.sign(t, "p_welp", (x + .112 * s + s * .01, 130.2, 60.4), (0, -s, 0), w=2.85, mat="sign")
    # wing between the funnels and a ladder
    for z, y0, y1 in ((57.6, 127.2, 132.0), (62.4, 128.6, 132.8)):
        o = rrect(-3.2, 3.2, y0, y1, .1, 2)
        t.plate(o, (), z, .3, "plate", W)
        t.box(-3.0, 3.0, y0 - .1, y0 + .1, z - .25, z - .05, "glow", rgb("#7fdcff"), .03)
    q = np.arange(z0, 62, .35)
    t.cyls(np.column_stack([0 * q - .25, 0 * q + 133.4, q]), np.column_stack([0 * q + .25, 0 * q + 133.4, q]), .015, "steel", WHITE, 5)


def wheel(parts, origins):
    x, y, r, z = L.WHEEL
    b = parts["WheelBase"]
    # two legs on each side of the axle, a closed foot and the house of the motor
    for s in (-1, 1):
        ax = x + s * 1.75
        for e in (-4.2, 4.2):
            foot = (x + s * 2.55, y + e, Z + .4)
            b.sweep([foot, (ax, y, z)], rrect(-.2, .2, -.26, .26, .08, 3), "gloss", "#f4f6f7", up=(s, 0, .2))
            b.box(foot[0] - .3, foot[0] + .3, foot[1] - .4, foot[1] + .4, Z, Z + .55, "paint", "#7a3fb4", .08)
            q = np.linspace(.06, .94, 18)[:, None]
            p = np.array(foot) + (np.array([ax, y, z]) - foot) * q + [s * .24, 0, 0]
            b.put(bulb("#ffd98f", .07), p)
        for h in (.35, .68):
            w = 4.2 * (1 - h)
            zz = Z + .4 + (z - Z - .4) * h
            xx = x + s * (2.55 - .8 * h)
            b.cyl((xx, y - w, zz), (xx, y + w, zz), .09, "gloss", "#7a3fb4", 10)
        b.cyl((ax - s * .25, y, z), (ax + s * .35, y, z), .5, "gloss", "#7a3fb4", 24)
        b.cyl((ax + s * .35, y, z), (ax + s * .42, y, z), .34, "glow", rgb("#ffd24a"), 20)
    b.cyl((x - 1.9, y, z), (x + 1.9, y, z), .16, "steel", WHITE, 14)
    # floor with the colours of the rainbow and a stop line, gate with the sign
    d = parts["DeckM"]
    q = Part()
    for k, c in enumerate(RAIN):
        ring(q, 0, 0, 2.6 - k * .34, .34, Z + .010 + k * .0004, c, 30, -PI / 2, PI / 2)
    d.put(q, [(x + 4.4, y, 0)], R=np.diag([(-L.OPEN - .3 - x - 4.4) / 2.77, 1., 1.]))      # flattened: round it hung over the opening in the deck
    b.plate(rrect(x - 2.2, x + 2.2, y - 5.0, y + 5.0, .4, 4), (), Z + .06, .06, "rubber", "#7a3fb4", "steel", WHITE)
    for e in (-1.55, 1.55):
        b.box(x + 3.0, x + 3.3, y + e - .12, y + e + .12, Z, Z + 3.1, "gloss", "#7a3fb4", .05)
    b.box(x + 3.0, x + 3.3, y - 2.2, y + 2.2, Z + 3.0, Z + 3.85, "gloss", "#7a3fb4", .06)
    atlas.sign(b, "s_rad", (x + 3.31, y, Z + 3.42), (0, -1, 0), w=3.9)
    for e in np.arange(-2.1, 2.2, .3):
        b.ball((x + 3.32, y + e, Z + 3.92), .05, "glow", rgb("#ffe27a"), 6, 4)
    # what turns: two rims, spokes, cross bars, lights. Built around the axle.
    w = parts["Wheel"]
    a = np.arange(96) / 96 * 2 * PI
    for s in (-1, 1):
        X = s * 1.2
        for q, rr in ((r, .085), (r - .9, .055)):
            w.pipe(np.stack([np.full(96, X), q * np.sin(a), q * np.cos(a)], 1), rr, "gloss", "#f4f6f7", 8, True)
        k = np.arange(32) / 32 * 2 * PI
        k2 = k + PI / 32
        w.cyls(np.stack([np.full(32, X), r * np.sin(k), r * np.cos(k)], 1), np.stack([np.full(32, X), (r - .9) * np.sin(k2), (r - .9) * np.cos(k2)], 1), .03, "gloss", W, 5, caps=False)
        w.cyls(np.stack([np.full(32, X), (r - .9) * np.sin(k2), (r - .9) * np.cos(k2)], 1), np.stack([np.full(32, X), r * np.sin(k + PI / 16), r * np.cos(k + PI / 16)], 1), .03, "gloss", W, 5, caps=False)
        for i in range(16):
            b_ = i * PI / 8
            e = np.array([0, math.sin(b_), math.cos(b_)])
            w.cyl(np.array([X * .9, 0, 0]) + e * .45, np.array([X, 0, 0]) + e * (r - .05), .05 if i % 2 == 0 else .03, "glowpaint", rgb(RAIN[(i // 2) % 6] if i % 2 == 0 else W, .6), 8)
            q = np.linspace(1.2, r - 1.1, 13)[:, None]
            w.put(bulb(RAIN[(i // 2) % 6] if i % 2 == 0 else "#fff0c0", .06), np.array([X + s * .07, 0, 0]) + e * q)
        # bulbs on the rim, in turn
        for j, c in enumerate(("#ffd24a", "#ff6fa8", "#7fe3ff")):
            g = a[j::3]
            w.put(bulb(c, .085), np.stack([np.full(len(g), X + s * .09), r * np.sin(g), r * np.cos(g)], 1))
        w.cyl((X * .7, 0, 0), (X * 1.12, 0, 0), .62, "gloss", "#7a3fb4", 24)
        w.cyl((X * 1.12, 0, 0), (X * 1.16, 0, 0), .42, "glow", rgb("#ffd24a"), 20)
    for i in range(L.GONDOLAS):
        b_ = 2 * PI * i / L.GONDOLAS
        e = np.array([0, r * math.sin(b_), r * math.cos(b_)])
        w.cyl(e + [-1.25, 0, 0], e + [1.25, 0, 0], .06, "steel", WHITE, 10)
    g = parts["Gondola"]
    g.cyl((-.16, 0, 0), (.16, 0, 0), .12, "steel", WHITE, 14)
    g.cyl((0, 0, 0), (0, 0, -.35), .05, "steel", WHITE, 8)
    n = 12
    a = np.arange(n + 1) / n * 2 * PI
    P = [[(q * math.cos(b_), q * math.sin(b_), zz) for b_ in a] for q, zz in ((.02, -.28), (.5, -.40), (.98, -.62))]
    g.sheet(P, "glowpaint", np.array([[rgb(RAIN[(j // 2) % 6], .55) for j in range(n)] for _ in range(2)]), flip=True, two=True)
    g.lathe([(.0, -1.72), (.6, -1.70), (.86, -1.45), (.90, -1.0), (.94, -.98), (.94, -.94), (.86, -.94), (.82, -1.4), (.55, -1.6), (0, -1.6)], "gloss", rgb("#f4f6f7", .35), 24)
    g.lathe([(.905, -1.22), (.905, -1.08)], "glowpaint", rgb("#f58a1f", .8), 24)
    g.lathe([(.85, -1.30), (.91, -1.30), (.91, -1.26), (.85, -1.26)], "glow", rgb("#ffe9a8"), 24)
    g.lathe([(.50, -1.60), (.84, -1.30), (.84, -1.26), (.52, -1.26)], "fabric", "#35b6d4", 24)
    for k in range(4):
        b_ = PI / 4 + k * PI / 2
        g.cyl((.88 * math.cos(b_), .88 * math.sin(b_), -.96), (.9 * math.cos(b_), .9 * math.sin(b_), -.58), .022, "steel", WHITE, 6)
    g.lathe([(.12, -1.6), (.05, -1.5), (.05, -1.1)], "steel", WHITE, 10)
    g.pipe([(.22 * math.cos(v), .22 * math.sin(v), -1.1) for v in np.arange(14) / 14 * 2 * PI], .022, "steel", "#fdd02a", 6, True)


def golf(parts):
    t, f = parts["ThingsM"], parts["DeckM"]
    x0, x1, y0, y1 = L.GOLF
    rng = np.random.default_rng(3)
    # six greens, each in a frame of wood, on a path of soft red
    f.plate(rrect(x0, x1, y0, y1, 1.2, 6), (), Z + .006, 0, "rubber", "#d9a066")
    greens = [((12.2, 22.8), 1.15, 2.3, 0.), ((16.6, 21.6), 1.4, 3.6, .1), ((11.9, 17.2), 1.2, 2.2, -.1), ((16.9, 14.2), 1.3, 2.6, 0.), ((11.8, 10.4), 1.2, 3.4, .12), ((16.2, 7.6), 1.9, 2.0, 0.)]
    for k, ((cx, cy), a, b, w) in enumerate(greens):
        v = np.arange(40) / 40 * 2 * PI
        rr = 1 + .10 * np.sin(v * 3 + k) + .06 * np.sin(v * 5 + 2 * k)
        sx, sy = np.sign(np.cos(v)) * np.abs(np.cos(v)) ** .7, np.sign(np.sin(v)) * np.abs(np.sin(v)) ** .7
        o = np.stack([cx + a * rr * sx, cy + b * rr * sy], 1)
        t.plate(o, (), Z + .05, 0, "turf", "#8fd05a")
        t.pipe(np.column_stack([o, np.full(40, Z + .05)]), .065, "wood", "#c08a56", 6, True)
        hole_ = np.array([cx + .3 * math.sin(k * 2), cy - b * .55, Z + .056])
        t.plate(circle(hole_[0], hole_[1], .12, 18), (), hole_[2], 0, "paint", "#101417")
        ring(t, hole_[0], hole_[1], .13, .03, hole_[2] + .003, W, 18)
        t.cyl(hole_, hole_ + [0, 0, 1.5], .012, "paint", W, 6)
        c = RAIN[k]
        P = np.array([hole_ + [0, 0, 1.5], hole_ + [0, 0, 1.15], hole_ + [.42, .06, 1.32]])
        t.add("fabric", P, [(0, 1, 2)], None, None, rgb(c))
        t.add("fabric", P, [(0, 2, 1)], None, None, rgb(c))
        t.ball((cx - .2, cy + b * .5, Z + .085), .04, "gloss", W if k % 2 else "#fdd02a", 10, 6)
        t.plate(rect(cx - .28, cx + .28, cy + b * .72 - .12, cy + b * .72 + .12), (), Z + .055, 0, "rubber", "#2a7a3a")
    # sand, stones, a little bridge, a lighthouse and a whale of 1 m
    for cx, cy in ((14.3, 24.8), (14.2, 11.6), (18.2, 17.8)):
        v = np.arange(24) / 24 * 2 * PI
        t.plate(np.stack([cx + .55 * np.cos(v) * (1 + .2 * np.sin(2 * v)), cy + .9 * np.sin(v)], 1), (), Z + .03, 0, "rubber", "#f6e2b4")
        for k in range(4):
            a = rng.uniform(0, 6)
            t.put(stone(k % 3), [(cx + .6 * math.cos(a), cy + .95 * math.sin(a), Z)], rng.uniform(0, 6), rng.uniform(.18, .32))
    mill(t, (14.5, 15.5, Z))
    lh = (18.3, 24.6, Z)
    for k in range(5):
        t.lathe([(.42 - .05 * k, .45 * k), (.37 - .05 * k, .45 * (k + 1))], "gloss", "#e2262c" if k % 2 == 0 else W, 18, lh)
    t.lathe([(.24, 2.25), (.24, 2.3), (.16, 2.3)], "steel", WHITE, 16, lh)
    t.lathe([(.14, 2.3), (.14, 2.6)], "glow", rgb("#ffe48a"), 12, lh)
    t.lathe([(.22, 2.6), (.0, 2.85)], "gloss", "#e2262c", 14, lh, hard=80)
    atlas.panel(t, "s_golf", (12.2, 26.9, Z + 2.6), (1, 0, 0), w=3.4)
    for s in (-1.6, 1.6):
        t.cyl((12.2 + s, 26.85, Z), (12.2 + s, 26.85, Z + 2.95), .05, "wood", "#c08a56", 8)


def stone(k):
    rng = np.random.default_rng(70 + k)
    p = Part()
    n, m = 7, 10
    t = np.linspace(-PI / 2, PI / 2, n)
    P = []
    R = 1 + rng.uniform(-.18, .18, (n, m))
    for i in range(n):
        P.append([(R[i, j] * math.cos(t[i]) * math.cos(j / m * 2 * PI), R[i, j] * math.cos(t[i]) * math.sin(j / m * 2 * PI) * .8, R[i, j if 0 < i < n - 1 else 0] * math.sin(t[i]) * .65 + .2) for j in range(m)])
    p.sheet(P, "rock", "#e6e0d4", closed_v=True, flip=True)
    return p


def mill(t, at):
    """Windmill of the mini golf, 3.6 m, with a hole for the ball."""
    p = Part()
    n = 8
    for (r0, z0), (r1, z1), c in (((1.0, 0), (.95, .5), "#8a5b36"), ((.92, .5), (.62, 2.5), "#f4f1e6"), ((.80, 2.5), (.72, 2.62), "#8a5b36")):
        p.sheet([[(r0 * math.cos((k + .5) * PI / 4), r0 * math.sin((k + .5) * PI / 4), z0) for k in range(n)], [(r1 * math.cos((k + .5) * PI / 4), r1 * math.sin((k + .5) * PI / 4), z1) for k in range(n)]],
                "wood" if c != "#f4f1e6" else "paint", c, closed_v=True, smooth=False, flip=True)
    p.lathe([(.72, 2.6), (.6, 3.1), (.3, 3.45), (0, 3.6)], "gloss", "#e2262c", 16)
    for a in (PI / 2, -PI / 2):
        s = math.sin(a)
        p.box(-.28, .28, s * .80, s * 1.02, 0, .55, "paint", "#20150c", .05)
        p.box(-.16, .16, s * .70, s * .80, 1.5, 1.85, "glow", rgb("#ffdf90"), .02)
    c = np.array([0, .95, 2.75])
    p.cyl(c - [0, .5, 0], c + [0, .1, 0], .09, "wood", "#8a5b36", 10)
    for k in range(4):
        b = k * PI / 2 + .35
        d = np.array([math.cos(b), 0, math.sin(b)])
        e = np.array([-math.sin(b), 0, math.cos(b)])
        p.cyl(c + [0, .05, 0], c + d * 1.75 + [0, .05, 0], .03, "wood", "#8a5b36", 6)
        for j in range(4):
            q0, q1 = .45 + j * .33, .72 + j * .33
            P = np.array([c + d * q0 + [0, .06, 0], c + d * q1 + [0, .06, 0], c + d * q1 + e * .36 + [0, .03, 0], c + d * q0 + e * .36 + [0, .03, 0]])
            p.add("fabric", P, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb(("#f7f3e8", "#2a86d8")[j % 2]))
    t.put(p, [at])


def surf(parts):
    """The surf machine: a padded wave with water running up to it."""
    t = parts["ThingsM"]
    x0, x1, y0, y1 = L.SURF
    a, b = x0 + .9, x1 - .9
    # section of the wave from the front (north) to the back
    prof = [(y0, .82), (y0 + 1.2, .84), (y0 + 3.6, .95), (y0 + 6, 1.18), (y0 + 8, 1.55), (y0 + 9.6, 2.1), (y0 + 11, 2.75), (y0 + 12.2, 3.25), (y0 + 13, 3.42), (y0 + 13.8, 3.35), (y0 + 14.6, 3.0)]
    pr = curve([(0, y, z) for y, z in prof], 40)
    xs = np.linspace(a, b, 25)
    P = np.array([[(x, q[1], Z + q[2] + .06 * math.sin(x * 1.3 + i * .25) * (i / 40)) for x in xs] for i, q in enumerate(pr)])
    cols = np.array([[tone("#7fd6ee" if i < 22 else "#3aa9d6", 1 - .25 * (i / 40), .15) for _ in range(24)] for i in range(len(pr) - 1)])
    t.sheet(P, "gloss", cols, flip=True)
    U = np.array([[((x - a) / 2.2, q[1] / 5) for x in xs] for q in pr])
    parts["DeckGlass"].sheet(P[2:-3] + [0, 0, .05], "fall", "#ffffff", U[2:-3], flip=True)     # with the glass: Nanite cannot draw it
    # foam at the crest and at the foot
    rng = np.random.default_rng(9)
    foam = Part()
    foam.ball((0, 0, 0), 1, "fabric", "#ffffff", 9, 6)
    for k in range(150):
        t.put(foam, [(rng.uniform(a, b), y0 + 13.2 + rng.uniform(-.3, .3), Z + 3.42 + rng.uniform(-.06, .05))], rng.uniform(0, 6), np.array([[rng.uniform(.10, .24), rng.uniform(.10, .2), rng.uniform(.05, .11)]]))
    # padded sides, yellow with a blue wave; front with the sign
    for x, s in ((x0 + .45, -1), (x1 - .45, 1)):
        path = [(x, q[1], Z + max(1.25, q[2] + .42)) for q in pr]
        t.sweep(path, rrect(-.45, .45, -.22, .22, .2, 5), "gloss", rgb("#fdc51c", .3), up=(0, 0, 1))
        for q0, q1 in zip(path, path[1:]):
            pass
        n = len(path)
        low = np.array([(x + s * .42, p[1], Z) for p in path])
        hi = np.array([(x + s * .42, p[1], p[2] - .1) for p in path])
        t.sheet([low, hi], "gloss", "#1c86b8", flip=s > 0)
        low[:, 0] = hi[:, 0] = x - s * .42
        t.sheet([low, hi], "gloss", "#1c86b8", flip=s < 0)
        t.box(x - .42, x + .42, pr[0][1] - .05, pr[0][1] + .1, Z, Z + 1.1, "gloss", "#1c86b8", .04)
        t.box(x - .42, x + .42, pr[-1][1] - .1, pr[-1][1] + .05, Z, Z + 3.2, "gloss", "#1c86b8", .04)
        m = np.array([(x + s * .435, y, Z + .55 + .16 * math.sin(y * 1.7)) for y in np.linspace(y0 + .2, y1 - .5, 40)])
        t.sheet([m - [0, 0, .14], m + [0, 0, .14]], "glowpaint", rgb("#9fe9ff", .7), flip=s > 0)
    t.box(a - .1, b + .1, y0 - .12, y0 + .1, Z, Z + .86, "gloss", "#1c86b8", .05)
    t.box(a - .1, b + .1, y0 - .14, y0 - .10, Z + .70, Z + .80, "glow", rgb("#7fe3ff"), .01)
    t.box(x0 + .4, x1 - .4, y1 - .45, y1 - .38, Z, Z + 3.0, "gloss", "#1c86b8", .02)
    # sign on two posts above the back
    for x in (-15.8, -10.4):
        t.cyl((x, y1 - .2, Z), (x, y1 - .2, Z + 5.4), .08, "steel", WHITE, 10)
    atlas.panel(t, "s_surf", (-13.1, y1 - .3, Z + 4.75), (-1, 0, 0), w=5.6)
    # rack with boards beside the entrance
    for k, c in enumerate(("#e2262c", "#fdd02a", "#35b6d4", "#e8468f", "#3bb54a")):
        o = np.array([(math.copysign(abs(math.cos(v)) ** .9, math.cos(v)) * .27, math.sin(v) * .85) for v in np.arange(28) / 28 * 2 * PI])
        p = Part()
        p.plate(o, (), .03, .06, "gloss", c, "gloss", W)
        p.plate(o * [.28, .9], (), .034, 0, "gloss", W)
        R = np.stack([[0, 1.0, 0], [.18, 0, .98], [.98, 0, -.18]], 1)
        t.put(p, [(-19.1, 43.2 + k * .62, Z + .92)], R=R if np.linalg.det(R) > 0 else R)
    t.boxes([[-19.25, -18.95, 42.8, 46.2, Z, Z + .12], [-19.3, -19.2, 42.8, 46.2, Z + .9, Z + 1.0]], "wood", "#c08a56", .02)


def small(parts):
    """Ice cream house, chess, table tennis, seats, lines of flags over the whole ship."""
    t, f = parts["ThingsS"], parts["DeckS"]
    x0, x1, y0, y1 = L.ICEBAR
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    t.box(x0, x1, y0, y1, Z, Z + 1.0, "gloss", "#f48fb6", .08)
    for k in range(11):
        x = x0 + .25 + k * .41
        t.box(x - .08, x + .08, y0 - .015, y0 + .02, Z + .1, Z + .95, "gloss", W, .01)
    t.box(x0 - .18, x1 + .18, y0 - .25, y1 + .1, Z + 1.0, Z + 1.07, "stone", "#fbf7f0", .02)
    t.box(x0 + .1, x1 - .1, y1 - .12, y1, Z + 1.05, Z + 2.7, "paint", "#fff3e0", .02)
    for x in (x0 + .12, x1 - .12):
        for y in (y0 + .12, y1 - .12):
            t.cyl((x, y, Z + 1), (x, y, Z + 2.75), .05, "steel", WHITE, 10)
    atlas.sign(t, "v_menu", (cx, y1 - .13, Z + 1.95), (-1, 0, 0), h=1.1, mat="shop" if False else "screen")
    flav = ["#fff3cf", "#ff9fc4", "#8fe0c0", "#7a4a2e", "#ffb14a", "#b99cf2"]
    t.box(x0 + .5, x1 - .5, y0 - .05, y0 + .55, Z + 1.07, Z + 1.12, "steel", WHITE, .01)
    for k in range(6):
        x = x0 + .85 + k * .58
        t.cyl((x, y0 + .25, Z + 1.08), (x, y0 + .25, Z + 1.16), .24, "steel", WHITE, 16)
        t.lathe([(.22, 0), (.2, .07), (.12, .13), (0, .15)], "gloss", flav[k], 14, (x, y0 + .25, Z + 1.14))
    # striped awning
    n = 14
    P = [[(x0 - .4 + (x1 - x0 + .8) * j / n, y, z) for j in range(n + 1)] for y, z in ((y1 + .1, Z + 3.0), (cy, Z + 2.98), (y0 - .5, Z + 2.72), (y0 - 1.0, Z + 2.48), (y0 - 1.02, Z + 2.30))]
    t.sheet(P, "fabric", np.array([[rgb("#f48fb6" if j % 2 else "#fffaf0") for j in range(n)] for _ in range(4)]), smooth=False, two=True)
    atlas.panel(t, "s_ijs", (cx, y0 - .2, Z + 3.4), (-1, 0, 0), w=3.6)
    cone(t, (x0 - .7, y0 + .4, Z), 1.75)
    for x in (x0 + .3, x1 - .3):
        t.cyl((x, y0 - .15, Z + 2.7), (x, y0 - .15, Z + 3.4), .03, "steel", WHITE, 6)
    for k in range(3):
        for s in (-1, 1):
            t.put(table(.38), [(x0 + .6 + k * 1.7, y0 - 2.2 - (k % 2) * .6, Z)]) if s > 0 else None
            t.put(chair(("#f48fb6", "#35b6d4", "#fdd02a")[k]), [(x0 + .6 + k * 1.7 + s * .62, y0 - 2.2 - (k % 2) * .6, Z)], 0 if s < 0 else PI)
    chess(t)
    men(parts)
    plank(parts["Plank"])
    basketball(parts["Basket"])
    golfthings(parts)
    for x, y in L.TT:
        t.boxes([[x - .76, x + .76, y - 1.37, y + 1.37, Z + .72, Z + .76]], "gloss", "#1c5fa8", .008)
        t.boxes([[x - .76, x + .76, y - 1.37, y - 1.35, Z + .761, Z + .763], [x - .76, x + .76, y + 1.35, y + 1.37, Z + .761, Z + .763], [x - .76, x - .74, y - 1.37, y + 1.37, Z + .761, Z + .763],
                 [x + .74, x + .76, y - 1.37, y + 1.37, Z + .761, Z + .763], [x - .005, x + .005, y - 1.37, y + 1.37, Z + .761, Z + .763]], "paint", W, 0)
        t.box(x - .85, x + .85, y - .012, y + .012, Z + .76, Z + .91, "paint", "#e8edf0", .004)
        for e in (-.9, .9):
            t.box(x - .5, x + .5, y + e - .03, y + e + .03, Z, Z + .72, "steel", WHITE, .02)
        for e, c in ((-1.0, "#e2262c"), (1.0, "#20282f")):
            t.cyl((x + .3, y + e, Z + .765), (x + .3, y + e, Z + .78), .085, "gloss", c, 16)
            t.box(x + .37, x + .50, y + e - .015, y + e + .015, Z + .765, Z + .785, "wood", "#d9a866", .004)
        t.ball((x - .2, y - .4, Z + .78), .02, "gloss", "#f58a1f", 8, 6)
        f.plate(rrect(x - 1.7, x + 1.7, y - 2.15, y + 2.15, .3, 4), (), Z + .006, 0, "rubber", "#3bb08a")
    # flags and lights over the whole ship
    flags = [rgb(c) for c in ("#e2262c", "#f7f5ee", "#2a5fb8", "#fdd02a", "#3bb54a", "#f58a1f")]
    g = parts["Funnel"]
    for a, b, sag in (((0, -91.0, 67.6), (0, 64.6, 64.6), 7.0), ((0, 64.6, 64.6), (0, 128.6, 63.4), 2.2)):
        bunting(g, a, b, sag, flags, 1.7, (1.15, 1.35))
        garland(g, (a[0] + .02, a[1], a[2] + .25), (b[0] + .02, b[1], b[2] + .25), sag, 1.7, ("#ffe2a0",), .12)
    g.cyl((0, 64.6, 56), (0, 64.6, 65.2), .09, "steel", WHITE, 10)
    for s in (-1, 1):
        a, b = (s * 4, 133.5, 64.5), (s * 22.8, L.stern_end(7) - .4, 44.6)
        bunting(g, a, b, 2.0, flags, 1.5, (.95, 1.1))
        garland(g, (a[0], a[1], a[2] + .2), (b[0], b[1], b[2] + .2), 2.0, 1.5, ("#ffe2a0",), .10)


def chess(t):
    cx, cy, _ = L.CHESS
    s = .48
    for i in range(8):
        for j in range(8):
            t.plate(rect(cx + (i - 4) * s, cx + (i - 3) * s, cy + (j - 4) * s, cy + (j - 3) * s), (), Z + .014, 0, "rubber", "#f1ece0" if (i + j) % 2 else "#2c3a44")
    t.plate(rect(cx - 4 * s - .12, cx + 4 * s + .12, cy - 4 * s - .12, cy + 4 * s + .12), (), Z + .008, 0, "rubber", "#9a6b42")


def men(parts):
    """The chessmen, each a model of its own: they fall over, hop and dance (IslandDek.cpp). They look along +x. Stuk0..5 white, 6..11 black: pawn, rook, knight, bishop, queen, king."""
    base = [(0, 0), (.15, 0), (.155, .02), (.15, .045), (.11, .08), (.085, .12), (.06, .18)]
    P = [base + [(.05, .30), (.08, .32), (.05, .34), (.08, .39), (.092, .43), (.08, .47), (.04, .505), (0, .51)],
         base + [(.065, .40), (.075, .43), (.115, .45), (.115, .56), (.075, .56), (.075, .52), (0, .52)],
         base,
         base + [(.05, .45), (.09, .48), (.06, .50), (.085, .56), (.09, .61), (.06, .68), (.02, .72), (.03, .735), (0, .76)],
         base + [(.05, .55), (.10, .60), (.06, .62), (.10, .72), (.125, .78), (.07, .775), (.04, .81), (0, .83)],
         base + [(.05, .58), (.11, .63), (.06, .65), (.10, .78), (.105, .80), (.05, .85), (0, .86)]]
    eyes = [(.41, .086), (.36, .062), (.50, .085), (.585, .083), (.70, .088), (.74, .083)]           # how high, how far out
    for black in (0, 1):
        c, dark = ("#22303a", "#22303a") if black else ("#f6f2e6", "#f6f2e6")
        for k in range(6):
            t = parts["Stuk%d" % (k + 6 * black)]
            t.lathe(P[k], "gloss", c, 20)
            t.lathe([(.152, .012), (.158, .024), (.152, .036)], "steel", "#e2b13a", 20)
            if k == 1:
                for a in range(6):                                  # battlements
                    b = a * PI / 3
                    q = Part()
                    q.box(.078, .116, -.028, .028, .555, .60, "gloss", c, .006)
                    t.put(q, [(0, 0, 0)], b)
            if k == 2:                                              # the horse
                t.sweep([(-.02, 0, .15), (-.05, 0, .30), (.0, 0, .47), (.07, 0, .53), (.17, 0, .46)], rrect(-.052, .052, -.075, .075, .035, 4), "gloss", c, up=(0, 1, 0), scale=[1, 1.15, 1.2, .95, .62])
                for s in (-1, 1):
                    t.cyls([(0, s * .035, .55)], [(-.02, s * .045, .635)], .02, "gloss", c, 8)
                for a in range(6):
                    t.ball((-.085 + .012 * a, 0, .24 + .06 * a), .032, "gloss", "#e2262c" if black else "#2a86d8", 8, 6)
            if k == 3:
                t.ball((0, 0, .765), .026, "gloss", "#e2262c" if black else "#2a86d8", 12, 8)
            if k == 4:
                for a in range(8):
                    b = a * PI / 4
                    t.ball((.118 * math.cos(b), .118 * math.sin(b), .795), .021, "gloss", "#e2262c" if black else "#2a86d8", 8, 6)
                t.ball((0, 0, .845), .03, "steel", "#f2c84b", 12, 8)
            if k == 5:
                t.boxes([[-.015, .015, -.015, .015, .85, .98], [-.015, .015, -.05, .05, .90, .93]], "steel", "#f2c84b", .004)
            zz, r = eyes[k]
            for s in (-1, 1):
                a = s * .42
                at = np.array([r * math.cos(a), r * math.sin(a), zz]) if k != 2 else np.array([.065, s * .062, .525])
                out = np.array([math.cos(a), math.sin(a), .05]) if k != 2 else np.array([.45, s * .9, .05])
                t.ball(at, .026, "gloss", "#ffffff", 12, 8)
                t.ball(at + out * .017, .0135, "gloss", "#0c1014", 10, 6)
            if k != 2:                                              # and a smile
                q = [(r * 1.06 * math.cos(a), r * 1.06 * math.sin(a), zz - .052 - .018 * math.cos(a * 2.6)) for a in np.linspace(-.42, .42, 9)]
                t.pipe(q, .0055, "gloss", "#e2262c", 6)


def basketball(p, r=.13):
    p.ball((0, 0, 0), r, "gloss", "#f07a24", 22, 14)
    a = np.linspace(0, 2 * PI, 33)[:-1]
    for ring_ in ([(r * math.cos(v), r * math.sin(v), 0) for v in a], [(r * math.cos(v), 0, r * math.sin(v)) for v in a],
                  [(.62 * r * (1 + .12 * math.cos(2 * v)), .785 * r * math.cos(v), .785 * r * math.sin(v)) for v in a], [(-.62 * r * (1 + .12 * math.cos(2 * v)), .785 * r * math.cos(v), .785 * r * math.sin(v)) for v in a]):
        q = np.array(ring_)
        q = q / np.linalg.norm(q, axis=1)[:, None] * r
        p.pipe(q, .0042, "paint", "#1c1410", 5, True)


def golfthings(parts):
    """A ball, a dot of the line it will follow, and a club: its grip in the origin, the head .82 below it, the face to +x."""
    b = parts["Golfbal"]
    b.ball((0, 0, 0), .055, "gloss", "#ffffff", 20, 12)
    for k in range(5):
        a = k * 2 * PI / 5
        b.ball((.044 * math.cos(a), .044 * math.sin(a), .024), .012, "gloss", "#e2262c", 8, 6)
    d = parts["Golfstip"]
    d.lathe([(.052, 0), (.044, .006), (0, .008)], "glow", rgb("#ffe66a"), 22)
    c = parts["Golfclub"]
    c.pipe([(0, 0, .05), (0, 0, -.24)], .017, "rubber", "#22303a", 12)
    c.pipe([(0, 0, -.22), (0, 0, -.79)], .009, "steel", "#eef2f4", 10)
    c.box(-.022, .022, -.085, .055, -.835, -.775, "gloss", "#e2262c", .012)
    c.box(.0215, .025, -.075, .045, -.828, -.782, "steel", "#f2cf7a", .002)


def plank(p):
    """The surfboard under his feet: nose to +x, the top at z 0."""
    def outline(f):
        return np.array([(.86 * math.cos(v) + .05 * math.cos(2 * v), f * .27 * math.copysign(abs(math.sin(v)) ** .86, math.sin(v)) * (1 - .10 * math.cos(v))) for v in np.arange(48) / 48 * 2 * PI])
    o = outline(1.0)
    rows = []
    for f, z in ((.80, 0.0), (.95, -.008), (1.0, -.028), (.94, -.050), (.78, -.062)):
        q = outline(f) * [1 if f > .9 else .97, 1]
        rows.append([(x, y, z + .10 * max(0, (abs(x) - .45) / .45) ** 2 * (1 if x > 0 else .35)) for x, y in q])
    p.sheet(rows, "gloss", "#fdc51c", closed_v=True, flip=True)
    top, low = np.array(rows[0]), np.array(rows[-1])
    n = len(top)
    for q, up in ((top, 1), (low, -1)):
        c = np.array([[q[:, 0].mean(), 0, q[:, 2].min()]])
        half_ = n // 2
        # strips across the board, so that the turned-up nose stays round
        T = [(i, (i + 1) % n, (n - 1 - i) % n) for i in range(half_)] + [(i, (n - 1 - i) % n, (n - i) % n) for i in range(1, half_)]
        T = np.array(T)
        f = np.cross(q[T[:, 1]] - q[T[:, 0]], q[T[:, 2]] - q[T[:, 0]])[:, 2] * up
        T[f < 0] = T[f < 0][:, ::-1]
        p.add("gloss", q, T[np.abs(f) > 1e-9], None, None, rgb("#fdc51c" if up > 0 else "#ffffff"))
    for y, c in ((0, "#e2262c"), (.085, "#ffffff"), (-.085, "#ffffff")):
        p.boxes([[-.62, .50, y - (.028 if y == 0 else .012), y + (.028 if y == 0 else .012), -.002, .004]], "gloss", c, 0)
    p.box(-.34, .30, -.17, .17, .0005, .006, "rubber", "#22303a", .002)
    for x, y in ((-.66, 0), (-.58, .12), (-.58, -.12)):
        p.box(x - .07, x + .07, y - .006, y + .006, -.19, -.04, "gloss", "#e2262c", .003)


DONE = {"goal", "casing", "funnel", "surf", "icebar", "wheel", "mill", "tt"}


def make(parts, origins):
    court(parts)
    casing(parts)
    wheel(parts, origins)
    golf(parts)
    surf(parts)
    small(parts)
