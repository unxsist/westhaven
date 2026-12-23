"""The log ride De Boomstam: a trough of planks on trestles (flume.py has its line), a mountain with a waterfall, a pool, the
landing with its hut and a beaver, and the hollow log itself. All but the log is made in the place where it stands, round (-527, 104, 3)."""
from base import *
import flume

O = np.array([-527., 104., 3.])
W = flume.read() - O                      # the surface of the water every half metre
M = len(W)
F = unit(np.roll(W, -1, 0) - np.roll(W, 1, 0))
R = unit(np.cross(F, [0, 0, 1.]))         # to the right of the way it flows
U = np.cross(R, F)
STEP = 121.6 / M
OAK, OAKD, PALE, STONEC = "#a8683a", "#6f4226", "#e3b87c", "#8f8a80"
POOL = np.array([-536.6, 88.2, 0]) - O * [1, 1, 0]
POOLW = (7.2, 3.7)                         # half its length and width


def mark(name):
    import re as _re
    t = flume.FILE.read_text()
    return float(_re.search(r"F_%s=([\d.]+)" % name, t).group(1))


def span(a, b):
    """The points from a to b metres along, over the end if need be."""
    i0, i1 = int(round(a / STEP)), int(round(b / STEP))
    return np.arange(i0, i1 + 1) % M


def tilt(i):
    return np.degrees(np.arcsin(F[i, 2]))


def along(i, prof):
    """A grid of the profile (right, up) at the points i."""
    q = np.asarray(prof, float)
    return W[i][:, None] + R[i][:, None] * q[None, :, :1] + U[i][:, None] * q[None, :, 1:]


def noise(q, f, s):
    return (np.sin(q[..., 0] * f + s) * np.cos(q[..., 1] * f * 1.3 + s * 2.1) + np.sin(q[..., 2] * f * 1.7 + s * .7 + q[..., 0] * f * .6)) * .5


def trough():
    p = parts["Flume"]
    origins["Flume"] = (0, 0, 0)
    pool = (np.abs(W[:, 0] - POOL[0]) / POOLW[0]) ** 2.6 + (np.abs(W[:, 1] - POOL[1]) / POOLW[1]) ** 2.6 < 1.
    k = np.nonzero(pool)[0]
    start, end = (k[-1]) * STEP, k[0] * STEP + 121.6            # outside the pool: from its end round to its beginning
    i = span(start, end)
    w, hi, lo = .80, .52, -.46
    # Inside: smooth and blue. Outside: boards, with a cream rail on top of each side.
    p.sheet(along(i, [(-w, hi), (-w + .04, 0), (-w + .16, lo + .1), (-w + .34, lo), (w - .34, lo), (w - .16, lo + .1), (w - .04, 0), (w, hi)]), "gloss", "#2f9fd0", flip=False, two=True)
    for s in (-1, 1):
        for k_, (a, b) in enumerate(((hi - .02, .20), (.18, -.12), (-.14, lo - .10))):
            x0, x1 = w + .03, w + .10
            q = [(s * x0, b), (s * x1, b), (s * x1, a), (s * x0, a)]
            p.sheet(along(i, q), "wood", (OAK, "#9a5f35", "#b27343")[k_], smooth=False, closed_v=True, flip=s < 0)
        q = [(s * (w - .04), hi), (s * (w - .04), hi + .09), (s * (w + .21), hi + .09), (s * (w + .21), hi)]
        p.sheet(along(i, q), "gloss", CREAM, smooth=False, closed_v=True, flip=s > 0)
    p.sheet(along(i, [(-w - .1, lo - .1), (w + .1, lo - .1)]), "wood", OAKD, two=True)
    ribs = i[2:-2:4]
    for s in (-1, 1):
        a = W[ribs] + R[ribs] * s * (w + .13)
        p.cyls(a + U[ribs] * (lo - .16), a + U[ribs] * (hi + .04), .055, "wood", OAKD, 6)
        bolts(p, a + U[ribs] * .30 + R[ribs] * s * .05, (0, 0, 1), .03, .02) if False else None
        # Bulbs on the rail, one every metre and a half.
        b = i[1::3]
        bulbs(p, W[b] + R[b] * s * (w + .06) + U[b] * (hi + .13), .05, (WARM, "#9fe6ff"))
    p.cyls(W[ribs] - R[ribs] * (w + .2) + U[ribs] * (lo - .16), W[ribs] + R[ribs] * (w + .2) + U[ribs] * (lo - .16), .07, "wood", OAKD, 6)
    # The belt up the hill, with a cleat every half metre.
    j = span(mark("lift") - 2., mark("high") + 1.)
    p.sheet(along(j, [(-.26, lo + .05), (.26, lo + .05)]), "rubber", "#22262a", two=True)
    p.cyls(W[j] - R[j] * .24 + U[j] * (lo + .08), W[j] + R[j] * .24 + U[j] * (lo + .08), .035, "gloss", GOLD, 6)
    # Steps beside it, with a rail.
    j = span(mark("lift") + 1., mark("high") - .5)
    a = W[j] + R[j] * 1.02 + np.array([0, 0, -.42])
    p.boxes(np.stack([a[:, 0] - .24, a[:, 0] + .24, a[:, 1] - .62, a[:, 1] + .06, a[:, 2] - .03, a[:, 2] + .03], 1), "wood", PALE, .01)
    e = W[j] + R[j] * 1.62 + np.array([0, 0, -.45])
    p.pipe(e + [0, 0, 1.0], .035, "gloss", RED, 7)
    p.pipe(e + [0, 0, .5], .022, "gloss", CREAM, 6)
    p.pipe(e, .06, "wood", OAKD, 6)
    p.cyls(e[::3], e[::3] + [0, 0, 1.0], .03, "gloss", RED, 6)
    # ---- Trestles, every four metres where it stands higher than his waist.
    m = [int(k_) for k_ in span(mark("lift") + 1.5, mark("pool") - 1.5)[::8]]
    for k_ in m:
        q, r = W[k_], R[k_] * [1, 1, 0]
        top = q[2] + lo - .22
        if top < .9:
            continue
        spread = .95 + top * .10
        feet = [np.array([*(q[:2] + r[:2] * s * spread), 0.]) for s in (-1, 1)]
        heads = [np.array([*(q[:2] + r[:2] * s * .86), top]) for s in (-1, 1)]
        for s in (0, 1):
            p.cyl(feet[s] - [0, 0, .3], heads[s], .15, "wood", OAK, 10)
            p.lathe([(.34, -.3), (.34, .16), (.28, .22), (0, .22)], "concrete", "#b9b2a4", 12, feet[s])
            p.cyl(heads[s] - [0, 0, .42], heads[s] - [0, 0, .28], .165, "steel", IRON2, 10)
        n = max(1, int(round(top / 2.7)))
        for v in range(n):
            t0, t1 = (v + .12) / n, (v + .95) / n
            l0, r0, l1, r1 = (feet[s] + (heads[s] - feet[s]) * t for t in (t0, t1) for s in (0, 1))
            p.cyl(l0, r1, .065, "wood", OAKD, 6)
            p.cyl(r0, l1, .065, "wood", OAKD, 6)
            p.cyl(l1 + (l1 - r1) * .06, r1 + (r1 - l1) * .06, .085, "wood", "#8a5530", 7)
    # Beams from trestle to trestle under the trough.
    for s in (-1, 1):
        j = span(mark("lift"), mark("pool") - 1.5)
        p.pipe(W[j] + R[j] * s * .62 + U[j] * (lo - .30), .10, "wood", OAKD, 7)
    return start, end


def water(start, end):
    """The water in it: smooth where it stands, white where it falls."""
    p = parts["FlumeWater"]
    origins["FlumeWater"] = (0, 0, 0)
    drop, down = mark("drop") - 1., mark("pool") - .5
    for a, b, mat in ((start - .5, 121.6 + mark("lift") + .5, "water"), (mark("high") - 1., drop, "water")):
        p.sheet(along(span(a, b), [(-.775, 0), (.775, 0)]), mat, "#ffffff", flip=True, two=False)
    i = span(drop, down)
    n = np.arange(len(i)) * STEP
    P = along(i, [(-.77, -.02), (-.4, -.08), (0, -.10), (.4, -.08), (.77, -.02)])
    uv = np.stack([np.tile(np.linspace(0, .5, 5), (len(i), 1)), np.repeat(n[:, None] / 6., 5, 1)], 2)
    p.sheet(P, "fall", "#ffffff", uv=uv, flip=True, two=False)
    # The pool.
    a = np.arange(48) / 48 * 2 * PI
    rim = np.stack([np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .77 * POOLW[0], np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .77 * POOLW[1]], 1) + POOL[:2]
    r = np.array([.02, .35, .7, 1.])
    G = np.array([[[POOL[0] + (x - POOL[0]) * k, POOL[1] + (y - POOL[1]) * k, .62] for k in r] for x, y in rim])
    p.sheet(G, "water", "#ffffff", closed_u=True, flip=True)
    return rim


def basin(rim):
    p = parts["Flume"]
    c = np.array([POOL[0], POOL[1]])
    out = [(.965, .10), (.985, .62), (1.0, .78), (1.05, .84), (1.10, .80), (1.12, .60), (1.12, -.2)]
    G = np.array([[[*(c + (q - c) * k), z] for k, z in out] for q in rim])
    p.sheet(G, "stone", "#d9cfbd", closed_u=True, two=True)
    p.sheet(np.array([[[*(c + (q - c) * k), .10] for k in (.01, .5, .97)] for q in rim]), "mosaic", "#5fd0e8", closed_u=True, two=True)
    rng = np.random.default_rng(12)
    for n, q in enumerate(rim[::3]):
        # Stones along the rim, but not where the trough comes in, and none on the side where people look.
        if np.min(np.hypot(*(W[:, :2] - q).T)) < 1.55:
            continue
        s = rng.uniform(.28, .5)
        rock(p, [*(c + (q - c) * 1.10), .70], (s * 1.2, s, s * .8), rng.uniform(0, 9), "#a59c8c")


def rock(p, at, r, seed, col, moss=None, rows=9, seg=14, rough=.22):
    at, r = np.asarray(at, float), np.asarray(r, float) * np.ones(3)
    t, a = np.linspace(-PI / 2, PI / 2, rows + 1), np.arange(seg) / seg * 2 * PI
    d = np.stack([np.cos(t)[:, None] * np.cos(a)[None], np.cos(t)[:, None] * np.sin(a)[None], np.repeat(np.sin(t)[:, None], seg, 1)], 2)
    k = 1 + rough * noise(d * 2.2 + seed, 1.3, seed) + rough * .5 * noise(d * 5. + seed, 1.1, seed * 2)
    c = np.zeros((rows, seg, 4))
    for m in range(rows):
        c[m, :] = lerp(col, moss, max(0., (math.sin((t[m] + t[m + 1]) / 2) - .35) * 1.5)) if moss else rgb(col)
    p.sheet(at + d * r * k[..., None], "rock", c, closed_v=True, smooth=False, two=False, flip=True)


def mountain():
    """Between the lift and the hill: a rock with moss and a waterfall that comes down to the pool."""
    p = parts["FlumeRock"]
    origins["FlumeRock"] = (0, 0, 0)
    c = np.array([-526.4, 104.2]) - O[:2]
    seg, rows = 44, 15
    a = np.arange(seg) / seg * 2 * PI
    t = np.linspace(0, 1, rows + 1)
    G = np.zeros((rows + 1, seg, 3))
    for i, u in enumerate(t):
        for j, b in enumerate(a):
            # Room for the water on its west side, and steps in the rock.
            wide = np.array([8.6, 10.2]) * (1 - .80 * u ** 1.25) * (1 + .07 * math.sin(3 * b + 1.) + .05 * math.sin(5 * b + 2.6 * u))
            z = 8.8 * (u + .035 * math.sin(u * 6 * PI))
            G[i, j] = [c[0] + math.cos(b) * wide[0], c[1] + math.sin(b) * wide[1], z - .4]
    d = unit(np.stack([G[..., 0] - c[0], G[..., 1] - c[1], np.full(G.shape[:2], 2.)], 2))
    G = G + d * (noise(G, .62, 2.) * .75 + noise(G, 1.7, 5.) * .34)[..., None]
    G = np.concatenate([G, np.tile(np.array([[*c, 8.9]]), (1, seg, 1))])
    # A gully for the waterfall towards the south-west: it falls from a ledge into a basin of its own.
    rng = np.random.default_rng(3)
    col = np.zeros((rows + 1, seg, 4))
    for i in range(rows + 1):
        for j in range(seg):
            q = G[i:i + 2, [j, (j + 1) % seg]].reshape(-1, 3)
            n = np.cross(q[1] - q[0], q[2] - q[0])
            flat = abs(n[2]) / (np.linalg.norm(n) + 1e-9)
            col[i, j] = lerp(("#b5a28a", "#a59480", "#c2ae95")[rng.integers(3)], ("#93c95f", "#80b953")[rng.integers(2)], min(1., max(0., flat - .42) * 2.4))
    p.sheet(G, "rock", col, closed_v=True, smooth=False, flip=True, two=False)
    # The fall itself: two sheets that follow the rock, wider at the foot, and a little pool with stones.
    w = parts["FlumeWater"]
    ang = math.radians(218)
    out, side = np.array([math.cos(ang), math.sin(ang), 0]), np.array([-math.sin(ang), math.cos(ang), 0])
    prof = []
    for i, u in enumerate(np.linspace(.02, .80, 15)):
        b = np.array([math.cos(ang) * 8.6, math.sin(ang) * 10.2, 0]) * (1 - .80 * u ** 1.25)
        prof.append(np.array([c[0], c[1], 0]) + b * 1.0 + out * (1.02 + .10 * math.sin(u * 9)) + [0, 0, 8.8 * u - .1])
    prof = np.array(prof)[::-1]
    n = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(prof, axis=0), axis=1))])
    v = np.linspace(-1, 1, 7)
    P = np.array([[q + side * k * (.75 + .55 * m / len(prof)) + out * .16 * (1 - k * k) for k in v] for m, q in enumerate(prof)])
    uv = np.stack([np.tile(np.linspace(0, .8, 7), (len(prof), 1)), np.repeat(n[:, None] / 6., 7, 1)], 2)
    w.sheet(P, "fall", "#ffffff", uv=uv, two=True)
    foot = prof[-1] + out * .9
    b = np.arange(24) / 24 * 2 * PI
    w.sheet(np.array([[[foot[0] + math.cos(k) * r, foot[1] + math.sin(k) * r, .30] for r in (.02, .9, 1.8)] for k in b]), "water", "#ffffff", closed_u=True, flip=True)
    for k in np.arange(13) / 13 * 2 * PI:
        q = foot + [math.cos(k) * 1.95, math.sin(k) * 1.95, 0]
        rock(p, [q[0], q[1], .16], (.52, .44, .36), k * 3, "#c9beab", "#9cc86c")
    for k in (-1, 1):
        for i in (2, 6, 10):
            q = prof[i] + side * k * (1.15 + .03 * i)
            rock(p, q, (.62, .55, .5), i * 2.2 + k, "#b5a28a", "#93c95f")
    print("FOOT of the fall", foot + O, "radius 2")


def hut():
    """The landing: boards beside the water, a roof of shingles on round logs, the name, and the beaver."""
    p = parts["Flume"]
    x0, x1, y0, y1 = -549.0 - O[0], -544.42 - O[0], 96.6 - O[1], 105.8 - O[1]
    props.slats(p, x0, x1, y0, y1, .30, "wood", PALE, .17, "y", .06, .15)
    p.box(x0, x1, y0, y1, .0, .23, "wood", OAKD, .02)
    p.box(x1 - .16, x1, y0, y1, .24, .305, "gloss", "#ffd21f", .01)
    p.box(x0 - .36, x0, 99.2 - O[1], 103.0 - O[1], -.1, .15, "wood", OAK, .02)          # one step
    posts = [(x, y) for x in (-548.7 - O[0], -541.95 - O[0]) for y in (97.2 - O[1], 105.2 - O[1])]
    for x, y in posts:
        z0 = .3 if x < -20 else -.2
        c = Part()
        c.lathe([(.24, 0), (.22, 1.2), (.21, 2.6), (.20, 4.15 + .3 - z0)], "bark", "#8a5a36", 14)
        c.lathe([(.27, .25), (.27, .37)], "steel", IRON2, 14, hard=30)
        p.put(c, [(x, y, z0)])
        for d in ((1, 0), (0, 1)):
            s = np.sign(-(x + 18.35) if d[0] else -(y + 2.8))
            p.cyl((x, y, 3.6), (x + d[0] * s * .9, y + d[1] * s * .9, 4.4), .09, "bark", "#8a5a36", 8)
    for y in (97.2 - O[1], 105.2 - O[1]):
        p.cyl((-549.5 - O[0], y, 4.5), (-541.2 - O[0], y, 4.5), .18, "bark", "#7d5130", 12)
        p.lathe([(1e-4, 0), (.18, 0)], "wood", PALE, 12, (0, 0, 0)) if False else None
        p.cyl((-545.33 - O[0], y, 4.5), (-545.33 - O[0], y, 6.3), .13, "bark", "#7d5130", 10)
    for x in (-548.7 - O[0], -541.95 - O[0]):
        p.cyl((x, 96.0 - O[1], 4.72), (x, 106.4 - O[1], 4.72), .16, "bark", "#8a5a36", 12)
    # Shingles: rows that overlap, in three browns, with moss here and there.
    rng = np.random.default_rng(8)
    ridge, eave = np.array([-545.33 - O[0], 6.75]), 4.55
    for s in (-1, 1):
        run = 4.55
        for r in range(9):
            t0, t1 = r / 9, (r + 1.35) / 9
            for y in np.arange(95.7 - O[1], 106.6 - O[1], .46):
                off = .23 * (r % 2)
                c = lerp(("#9c6a43", "#8a5a38", "#ab7a50")[rng.integers(3)], "#7f9a4e", rng.random() * .25)
                x_a, x_b = ridge[0] + s * run * (1 - t0), ridge[0] + s * run * (1 - min(t1, 1.))
                z_a, z_b = ridge[1] - (1 - t0) * (ridge[1] - eave), ridge[1] - (1 - min(t1, 1.)) * (ridge[1] - eave)
                y_ = y + off
                g = np.array([[(x_a, y_, z_a + .09), (x_a, y_ + .44, z_a + .09)], [(x_b, y_, z_b + .03), (x_b, y_ + .44, z_b + .03)]])
                p.sheet(g, "wood", c, two=True)
                p.sheet(np.array([[(x_a, y_, z_a + .09), (x_a, y_ + .44, z_a + .09)], [(x_a, y_, z_a + .02), (x_a, y_ + .44, z_a + .02)]]), "wood", OAKD, two=True)
        p.sheet(np.array([[(ridge[0] + s * run, y, eave), (ridge[0], y, ridge[1])] for y in (95.7 - O[1], 107.0 - O[1])]), "wood", "#b98a5c", two=True)
        q = line((ridge[0] + s * (run + .05), 95.8 - O[1], eave - .05), (ridge[0] + s * (run + .05), 106.9 - O[1], eave - .05), .42)
        bulbs(p, q, .06, (WARM, "#9fe6ff", "#ffb347"))
    p.cyl((ridge[0], 95.6 - O[1], ridge[1] + .06), (ridge[0], 107.1 - O[1], ridge[1] + .06), .16, "bark", "#7d5130", 10)
    # The name, burnt into a plank over the eaves, for whoever comes from the west.
    bx = -549.9 - O[0]
    yc = 101.2 - O[1]
    o = np.array([(-4.25, .0), (4.25, .0), (4.45, .7), (4.2, 1.42), (0, 1.80), (-4.2, 1.42), (-4.45, .7)])
    p.sweep(np.array([(bx + .16, yc, 0), (bx, yc, 0)]), [(a, b + 4.75) for a, b in o], "wood", OAK, True, False, True, frames=(np.tile([0., -1., 0], (2, 1)), np.tile([0, 0, 1.], (2, 1))), hard=15)
    word(p, "BOOMSTAM", (bx - .02, yc, 5.12), (0, 1, 0), 1.18, "#ffd23a", .13, "#5a2d12")
    e = np.concatenate([line((bx - .06, yc - a[0] * .97, 4.75 + a[1] * .95 + .04), (bx - .06, yc - b[0] * .97, 4.75 + b[1] * .95 + .04), .36) for a, b in zip(o, np.roll(o, -1, 0))])
    bulbs(p, e, .055, (WARM,))
    for y in (-3.4, 3.4):
        p.cyl((bx + .1, yc + y, 4.2), (bx + .1, yc + y, 6.2), .09, "bark", "#7d5130", 8)
        p.cyl((bx + .1, yc + y, 4.62), (-548.7 - O[0], yc + y, 4.62), .08, "bark", "#7d5130", 8)
    # A rail along the boards, with room at the step.
    f = lambda a, b: (p.cyl((*a, .3 + .92), (*b, .3 + .92), .06, "bark", "#8a5a36", 8), p.cyl((*a, .3 + .5), (*b, .3 + .5), .045, "bark", "#8a5a36", 8), p.cyls(line((*a, .2), (*b, .2), 1.4), line((*a, 1.26), (*b, 1.26), 1.4), .07, "bark", "#7d5130", 8))
    f((x0 + .12, y0 + .1), (x0 + .12, 99.0 - O[1]))
    f((x0 + .12, 103.2 - O[1]), (x0 + .12, y1 - .1))
    f((x0 + .12, y0 + .1), (x1 - .5, y0 + .1))
    f((x0 + .12, y1 - .1), (x1 - .5, y1 - .1))
    for y in (99.0, 103.2):
        p.cyl((x0 + .12, y - O[1], .1), (x0 + .12, y - O[1], 1.45), .10, "bark", "#7d5130", 10)
        p.ball((x0 + .12, y - O[1], 1.5), .13, "gloss", GOLD, 12, 8)


def beaver():
    """Two metres and a half of beaver with a straw hat and a lifebuoy. local: looks along -y."""
    p = parts["Beaver"]
    fur, dark, light = "#9a5f34", "#6b3f22", "#e2b684"
    p.lathe([(.95, 0), (1.0, .12), (.95, .3), (0, .3)], "wood", PALE, 20)
    p.lathe([(1.0, 0), (1.04, .14), (.97, .29)], "bark", "#7d5130", 20)
    p.lathe([(1e-4, .28), (.50, .34), (.66, .62), (.68, 1.0), (.58, 1.4), (.42, 1.66), (1e-4, 1.8)], "fabric", fur, 24, hard=80)
    p.lathe([(1e-4, .0), (.46, .06), (.52, .45), (.42, .85), (1e-4, 1.0)], "fabric", light, 20, (0, -.24, .42), hard=80, squash=.9)
    h = np.array([0, -.10, 1.98])
    p.ball(h, .50, "fabric", fur, 24, 14)
    for s in (-1, 1):
        p.ball(h + [s * .19, -.40, -.16], .22, "fabric", light, 16, 10)
        p.ball(h + [s * .40, .02, .34], .14, "fabric", dark, 12, 8)
        p.ball(h + [s * .185, -.41, .14], .115, "gloss", "#ffffff", 14, 8)
        p.ball(h + [s * .175, -.50, .145], .062, "gloss", "#15181a", 12, 8)
        p.ball(h + [s * .16, -.555, .17], .02, "gloss", "#ffffff", 8, 6)
        p.box(s * .012, s * .115, h[1] - .60, h[1] - .53, h[2] - .47, h[2] - .22, "gloss", "#fffbe8", .02)
        # Legs and big feet.
        p.ball((s * .38, -.36, .42), .24, "fabric", fur, 14, 8)
        p.lathe([(1e-4, 0), (.22, .02), (.24, .1), (.12, .2), (1e-4, .22)], "rubber", dark, 14, (s * .40, -.66, .28), hard=80)
    p.ball(h + [0, -.60, -.02], .10, "gloss", "#2a1a12", 12, 8)
    # One paw up to wave, one round the lifebuoy.
    p.pipe(wave([(-.52, -.1, 1.45), (-.88, -.2, 1.55), (-1.02, -.28, 1.95), (-1.0, -.32, 2.2)], 10), .15, "fabric", fur, 12)
    p.ball((-1.0, -.33, 2.32), .19, "fabric", dark, 12, 8)
    p.pipe(wave([(.52, -.1, 1.45), (.86, -.2, 1.25), (.84, -.46, 1.02)], 10), .15, "fabric", fur, 12)
    p.ball((.80, -.54, .98), .18, "fabric", dark, 12, 8)
    a = np.arange(33) / 32 * 2 * PI
    for k in range(8):
        q = a[k * 4:k * 4 + 5]
        p.pipe(np.stack([.72 + .42 * np.cos(q), np.full(5, -.74), .74 + .42 * np.sin(q)], 1), .115, "gloss", (RED, "#ffffff")[k % 2], 12, caps=False)
    # The flat tail behind it, and the straw hat.
    p.sweep(wave([(0, .5, .50), (0, .95, .42), (0, 1.35, .62), (0, 1.6, .95)], 10), np.stack([np.cos(a[:-1:2]) * .36, np.sin(a[:-1:2]) * .07], 1), "rubber", dark, up=(0, 0, 1), hard=80, scale=np.interp(np.linspace(0, 1, 10), [0, .5, .85, 1], [.5, 1., .95, .3]))
    p.lathe([(.36, .24), (.72, .35), (.745, .385), (.72, .40), (.40, .31), (.38, .33), (.36, .62), (.26, .70), (1e-4, .71)], "fabric", "#e9c46a", 24, h, hard=50)
    p.lathe([(.405, .33), (.40, .44)], "fabric", RED, 24, h)


def log():
    """The boat: a hollow trunk of four metres, sawn off at both ends. The origin lies in the water."""
    p = parts["Log"]
    n = 28
    a = np.linspace(math.radians(140), math.radians(400), n)          # open on top
    xs = np.array([-2.0, -1.96, -1.2, -.4, .4, 1.2, 1.90, 2.0])
    rr = .60
    out = np.zeros((len(xs), n, 3))
    for i, x in enumerate(xs):
        bump = 1 + .03 * np.sin(a * 7 + x * 1.3) + .018 * np.sin(a * 13 - x * 2.2)
        k = rr * bump * (.97 if i in (0, len(xs) - 1) else 1.)
        out[i] = np.stack([np.full(n, x), np.cos(a) * k, np.sin(a) * k + .10], 1)
    p.sheet(out, "bark", "#8a5a36", two=True)
    inn = np.zeros((2, n, 3))
    for i, x in enumerate((-1.72, 1.72)):
        inn[i] = np.stack([np.full(n, x), np.cos(a) * .47, np.sin(a) * .47 + .10], 1)
    p.sheet(inn, "wood", PALE, two=True)
    for s in (0, -1):                                                 # the lip along the opening
        q0, q1 = out[:, s], np.stack([np.clip(xs, -1.72, 1.72), np.full(len(xs), inn[0, s, 1]), np.full(len(xs), inn[0, s, 2])], 1)
        p.sheet(np.stack([q0, q1 + [0, 0, .03]], 1), "wood", "#f0cd95", two=True)
        p.pipe(np.stack([xs * .86, np.full(len(xs), (out[3, s, 1] + inn[0, s, 1]) * .5), np.full(len(xs), out[3, s, 2] + .05)], 1), .045, "rubber", "#2b2b2b", 8)
    for s in (-1, 1):
        # The sawn ends: rings of the tree, and a bump of rubber round them.
        full = np.arange(n) / n * 2 * PI
        for k, (r0, r1) in enumerate(((.02, .16), (.16, .30), (.30, .44), (.44, .57))):
            top = lambda r: np.stack([np.full(n, s * 2.0), np.cos(full) * r, np.minimum(np.sin(full) * r, .40) + .10], 1)
            p.sheet(np.stack([top(r0), top(r1)], 1), "wood", ("#e9c088", "#d8a865", "#edc893", "#c98f50")[k], closed_u=True, flip=s > 0)
        p.sheet(np.stack([np.stack([np.full(n, s * 1.72), np.cos(full) * r, np.minimum(np.sin(full) * r, .40) + .10], 1) for r in (.01, .5)], 1), "wood", PALE, closed_u=True, two=True)
        p.box(s * 1.72, s * 2.0, -.46, .46, .44, .51, "wood", "#f0cd95", .02)
        for x in (1.45,):
            b = np.linspace(math.radians(146), math.radians(394), 24)
            p.pipe(np.stack([np.full(24, s * x), np.cos(b) * .625, np.sin(b) * .625 + .10], 1), .03, "steel", "#8b949b", 6)
    # Four cushions, each with a low back, and grips.
    for k in range(4):
        x = .98 - .80 * k
        p.box(x - .26, x + .24, -.34, .34, .06, .24, "fabric", (RED, BLUE)[k % 2], .05)
        p.box(x - .36, x - .28, -.34, .34, .10, .56, "fabric", (RED, BLUE)[k % 2], .035)
    p.cyl((1.42, -.40, .62), (1.42, .40, .62), .03, "steel", "#d9dde0", 8)
    for s in (-1, 1):
        p.cyl((1.42, s * .40, .40), (1.42, s * .40, .62), .03, "steel", "#d9dde0", 8)
    # A number and a pair of friendly eyes on the bow.
    for s in (-1, 1):
        p.ball((1.99, s * .19, .24), .10, "gloss", "#ffffff", 14, 8)
        p.ball((2.06, s * .185, .245), .055, "gloss", "#15181a", 12, 8)
    p.pipe(wave([(2.02, -.24, -.02), (2.03, -.12, -.11), (2.03, .12, -.11), (2.02, .24, -.02)], 12), .025, "gloss", "#7a1f16", 6)


def make():
    s, e = trough()
    rim = water(s, e)
    basin(rim)
    mountain()
    hut()
    beaver()
    log()
