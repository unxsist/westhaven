"""De Draak: its track (from the same line as the simulation), its train, its station and the cave."""
from base import *

INL = HERE.parents[1] / "Source" / "Eiland" / "IslandCoasterLine.inl"


def read():
    t = INL.read_text()
    names = re.search(r"enum DragonPart.*?\{(.*?)\}", t).group(1).replace(" D_", "").replace("D_", "").split(",")
    names = [n.strip() for n in names]
    body = t.split("DragonLine[]={")[1].split("};")[0]
    rows = np.array([[float(v.rstrip("f")) for v in m.split(",")] for m in re.findall(r"\{(.*?)\}", body)])
    return rows[:, :3], rows[:, 3:6], [names[int(i)] for i in rows[:, 6]]


P, U, KIND = read()
N = len(P)
T = unit(np.roll(P, -1, 0) - np.roll(P, 1, 0))
U = unit(U - (U * T).sum(1)[:, None] * T)
R = np.cross(U, T)
HEART, CHUNK = 1.0, 46


def tube(p, idx, off, r, mat, col, seg=12, caps=True):
    """A tube along the line, off = (right, up) from the hearts of the riders."""
    a = np.arange(seg) / seg * 2 * PI
    path = P[idx] + R[idx] * off[0] + U[idx] * off[1]
    p.sweep(path, np.stack([np.cos(a), np.sin(a)], 1) * r, mat, col, True, False, caps, hard=80, frames=(R[idx], U[idx]))


def track():
    count = int(round(N / CHUNK))
    edges = [int(round(k * N / count)) for k in range(count + 1)]
    for k in range(count):
        p = parts["Track%02d" % k]
        i = np.arange(edges[k], edges[k + 1] + 1) % N
        origins["Track%02d" % k] = tuple(np.round(P[i[0]], 2))
        for s in (-1, 1):
            tube(p, i, (s * .56, -HEART), .072, "gloss", RAILC, 12, False)
        tube(p, i, (0, -HEART - .62), .235, "gloss", RAILC, 18, False)
        # A tie every metre: two arms from the big tube to the rails, and a gusset between them.
        j = i[:-1]
        c = P[j] - U[j] * (HEART + .50)
        for s in (-1, 1):
            e = P[j] + R[j] * s * .53 - U[j] * (HEART + .04)
            p.cyls(c + R[j] * s * .12, e, .05, "gloss", RAILC, 8, caps=False)
        p.cyls(P[j] - R[j] * .5 - U[j] * (HEART + .09), P[j] + R[j] * .5 - U[j] * (HEART + .09), .034, "gloss", RAILC, 6)
        # Flanges where two lengths of track are bolted together.
        for q in j[::11]:
            a = P[q] - U[q] * (HEART + .62)
            p.cyl(a - T[q] * .05, a + T[q] * .05, .33, "gloss", "#f0a90a", 20)
            w = np.arange(10) / 10 * 2 * PI
            b = a + (np.cos(w)[:, None] * R[q] + np.sin(w)[:, None] * U[q]) * .285
            p.cyls(b - T[q] * .085, b + T[q] * .085, .022, "paint", "#d5dade", 6)
        # Bulbs down both sides of the big tube: at night the whole line is drawn in light.
        lit = j[::2]
        for s in (-1, 1):
            bulbs(p, P[lit] + R[lit] * s * .26 - U[lit] * (HEART + .62), .05, ("#ffe9b0", "#7fe9ff"))
    # ---- The hill: a trough for the chain, and a walkway with a rail and lamps beside it.
    hill = np.array([i for i in range(N) if KIND[i] in ("lift", "crest", "foot")])
    for h, cut in enumerate(np.array_split(hill, 2)):
        if h:
            cut = np.concatenate([[cut[0] - 1], cut])
        p = parts["Hill%d" % h]
        origins["Hill%d" % h] = tuple(np.round(P[cut[0]], 2))
        path = P[cut] - U[cut] * (HEART + .13)
        fr = (R[cut], U[cut])
        p.sweep(path, [(-.11, -.05), (.11, -.05), (.11, .03), (.07, .03), (.07, -.01), (-.07, -.01), (-.07, .03), (-.11, .03)], "steel", "#8b949b", frames=fr)
        links = np.concatenate([P[a] + (P[a + 1] - P[a]) * (np.arange(8) / 8)[:, None] for a in cut[:-1]])
        lu = np.repeat(U[cut[:-1]], 8, 0)
        lt = np.repeat(T[cut[:-1]], 8, 0)
        q = links - lu * (HEART + .12)
        p.cyls(q - lt * .05, q + lt * .05, .026, "steel", "#59626a", 6)
        side = np.array([0, 1., 0]) * (1 if R[cut[0]][1] > 0 else -1)
        for s in (-1,):
            w = P[cut] + side * s * 1.42 - [0, 0, HEART + .30]
            p.sweep(w, rrect(-.36, .36, -.03, .03, .01, 1), "plate", "#8f989e", frames=(np.tile(side, (len(cut), 1)), np.tile([0, 0, 1.], (len(cut), 1))))
            st = np.concatenate([w[a] + (w[a + 1] - w[a]) * (np.arange(3) / 3)[:, None] for a in range(len(w) - 1)])
            p.boxes(np.column_stack([st[:, 0] - .05, st[:, 0] + .05, st[:, 1] - .34, st[:, 1] + .34, st[:, 2] + .02, st[:, 2] + .06]), "plate", "#a9b1b6", 0)
            o = w + side * s * .38
            p.cyls(o[::2], o[::2] + [0, 0, 1.05], .025, "paint", "#eef3f5", 7)
            for z in (.55, 1.05):
                p.pipe(o + [0, 0, z], .022, "paint", "#eef3f5", 7)
            b = P[cut[::3]] - U[cut[::3]] * (HEART + .5)
            p.cyls(b, w[::3], .045, "gloss", RAILC, 8)
            bulbs(p, o[::1] + [0, 0, 1.12], .055, ("#ffe9b0", "#ff9ec4", "#8fe8ff"))
    # A pillar: a metre of steel tube to be stretched, its foot and the flange half way.
    q = parts["Post"]
    q.cyl((0, 0, 0), (0, 0, 1), 1.0, "gloss", POST, 24, caps=False)
    f = parts["Foot"]
    f.lathe([(0, -1.0), (1.35, -1.0), (1.35, .18), (1.25, .28), (0, .28)], "concrete", "#c9c6bd", 20)
    f.lathe([(0, .28), (.82, .28), (.82, .34), (0, .34)], "gloss", POST, 20)
    w = np.arange(12) / 12 * 2 * PI
    b = np.stack([.7 * np.cos(w), .7 * np.sin(w), np.full(12, .34)], 1)
    f.cyls(b, b + [0, 0, .09], .05, "paint", "#d5dade", 6)
    for a in np.arange(6) / 6 * 2 * PI:
        g = Part()
        g.boxes([[.3, .72, -.02, .02, .33, .8]], "gloss", POST, .01)
        f.put(g, yaw=a)
    f = parts["Joint"]
    f.lathe([(0, -.05), (1.42, -.05), (1.42, .05), (0, .05)], "gloss", "#0f9d99", 24)
    b = np.stack([1.24 * np.cos(w), 1.24 * np.sin(w), np.full(12, -.09)], 1)
    f.cyls(b, b + [0, 0, .18], .07, "paint", "#d5dade", 6)


# ---------------------------------------------------------------- the train
def seats(p, x, col):
    """Two deep seats side by side, with a head rest; hips at (x, +-.42, .58)."""
    for s in (-1, 1):
        y = s * .42
        q = [(x + .34, .50), (x + .08, .46), (x - .14, .50), (x - .25, .72), (x - .30, .90), (x - .34, 1.03), (x - .44, 1.02), (x - .43, .86), (x - .38, .55), (x - .30, .34), (x + .34, .36)]
        pr = [(-a, b) for a, b in q][::-1]
        path = np.array([(0, y - .33, 0), (0, y - .29, 0), (0, y + .29, 0), (0, y + .33, 0)])
        fr = (np.tile([-1., 0, 0], (4, 1)), np.tile([0, 0, 1.], (4, 1)))
        p.sweep(path, pr, "fabric", col, True, False, True, frames=fr, hard=50)
        for e in (-.34, .34):
            p.sweep([(x + .30, y + e, .50), (x - .10, y + e, .60), (x - .28, y + e, .82), (x - .39, y + e, 1.00)], rrect(-.035, .035, -.05, .05, .02, 2), "gloss", DARK, up=(0, 0, 1))


def bogie(p, x):
    for s in (-1, 1):
        y = s * .56
        for d in (-.17, .17):
            p.cyl((x + d, y - .045, .16), (x + d, y + .045, .16), .10, "rubber", "#c8452e", 16)
            p.cyl((x + d, y - .055, .16), (x + d, y + .055, .16), .045, "steel", "#cfd5d9", 10)
            p.cyl((x + d, y + s * .14 - .04, 0), (x + d, y + s * .14 + .04, 0), .085, "rubber", "#c8452e", 14)
        p.sweep([(x - .30, y + s * .09, .12), (x + .30, y + s * .09, .12)], rrect(-.03, .03, -.14, .13, .02, 2), "gloss", DARK, up=(0, 0, 1))
        p.cyl((x - .17, y, -.15), (x - .17, y + s * .10, -.15), .06, "rubber", "#c8452e", 12)
    p.cyl((x, -.62, .20), (x, .62, .20), .05, "steel", "#8b949b", 10)


def shell(p, x0, x1, tone=GREEN, wide=.92):
    """The body of a car: a tub that swells out, scales along the sides, an orange belly."""
    n = 14
    xs = np.linspace(x0, x1, n)
    rows = []
    for x in xs:
        t = (x - x0) / (x1 - x0)
        w = wide * (.90 + .10 * math.sin(t * PI))
        rows.append([(x, w * a, z) for a, z in ((.52, .20), (.80, .22), (.97, .36), (1.02, .55), (1.0, .76), (.95, .92), (.88, .95), (.86, .90), (.86, .30))])
    rows = np.array(rows)
    cols = [BELLY, BELLY, tone, tone, tone, GOLD, GOLD, DARK]
    for s in (1, -1):
        G = rows * [1, s, 1]
        for k, c in enumerate(cols):
            p.sheet(G[:, k:k + 2], "gloss", c, flip=s < 0, two=True)
        # Scales, row upon row.
        sc = Part()
        a = np.linspace(-PI * .5, PI * .5, 7)
        q = np.concatenate([[(0, -.13)], np.stack([.02 + .15 * np.cos(a), .13 * np.sin(a)], 1), [(0, .13)]])
        for r_, (z, w) in enumerate(((.68, 1.012), (.55, 1.03), (.42, 1.0))):
            m = 8
            for i in range(m):
                x = x1 - .16 - (i + (.5 if r_ % 2 else 0)) * (x1 - x0 - .2) / m
                t = (x - x0) / (x1 - x0)
                y = s * wide * (.90 + .10 * math.sin(t * PI)) * w
                g = Part()
                c = lerp(GREEND, "#7ed957", ((i + r_) % 3) / 2)
                g.lathe([(.125, 0), (.09, .028), (1e-4, .035)], "gloss", c, 12, hard=80, squash=.8)
                # its axis outwards, its tip to the back
                Rm = np.stack([[0, 0, 1.], [float(s), 0, 0], [0, s, .12]], 1)
                p.put(g, [(x, y, z)], R=Rm)
    # Its floor and the walls at the ends.
    p.box(x0 + .02, x1 - .02, -.80, .80, .22, .30, "rubber", "#30363b", .01)
    for x in (x0, x1 - .06):
        o = np.array([(-.86, .22), (.86, .22), (.90, .60), (.80, .90), (-.80, .90), (-.90, .60)])
        p.sweep([(x, 0, 0), (x + .06, 0, 0)], [(a, b) for a, b in o], "gloss", tone, up=(0, 0, 1), hard=20)


def spikes(p, xs, z, h, col=GOLD):
    """The comb along its back."""
    for x in xs:
        o = [(x + .15, z), (x - .12, z), (x - .20, z + h), (x - .02, z + h * .55)]
        path = np.array([(0, -.045, 0), (0, .045, 0)])
        p.sweep(path, [(-a, b) for a, b in o], "gloss", col, True, False, True, frames=(np.tile([-1., 0, 0], (2, 1)), np.tile([0, 0, 1.], (2, 1))), hard=20)


def train():
    for name, tone in (("Head", GREEN), ("Car", GREEN), ("Tail", GREEN)):
        p = parts[name]
        shell(p, -1.16, 1.12, tone)
        seats(p, -.25, "#c8322b" if name == "Head" else "#274a8f")
        bogie(p, .1)
        # The dash the bar comes out of, with a grip each.
        p.sweep([(.62, -.80, .62), (.62, .80, .62)], [(-.16, -.32), (.14, -.32), (.22, .16), (.10, .26), (-.08, .24)], "gloss", GREEND, up=(0, 0, 1), hard=30)
        bulbs(p, [(1.0 - .24 * i, s * .955, .955) for i in range(9) for s in (-1, 1)], .032, ("#ffe9b0",))
        p.cyl((-1.16, 0, .30), (-1.62, 0, .24), .05, "steel", "#8b949b", 10)
        p.ball((-1.62, 0, .24), .085, "steel", "#8b949b", 10, 6)
    b = parts["Bar"]           # pinned at (.52, 0, .74) of the car; along x it lies over his lap
    for s in (-1, 1):
        for e in (-.17, .17):
            b.pipe(wave([(0, s * .42 + e, 0), (-.12, s * .42 + e, .20), (-.38, s * .42 + e, .16)], 8), .024, "gloss", "#f3f5f6", 8)
        b.cyl((-.38, s * .42 - .30, .16), (-.38, s * .42 + .30, .16), .055, "fabric", "#22272c", 12)
        b.cyl((-.38, s * .42 - .33, .16), (-.38, s * .42 - .30, .16), .06, "gloss", GOLD, 12)
        b.cyl((-.38, s * .42 + .30, .16), (-.38, s * .42 + .33, .16), .06, "gloss", GOLD, 12)
    # ---- The head: a neck that rises out of the first car, a big friendly snout, horns, ears, and eyes that burn at night.
    h = parts["Head"]
    neck = wave([(.95, 0, .42), (1.55, 0, .52), (2.0, 0, .78), (2.35, 0, 1.02)], 14)
    k = np.linspace(0, 1, len(neck))
    a = np.arange(20) / 20 * 2 * PI
    prof = np.stack([np.cos(a) * .80, np.sin(a) * .44], 1)
    sc = 1 - .36 * k
    h.sweep(neck, prof, "gloss", GREEN, True, False, True, up=(0, 0, 1), hard=80, scale=sc)
    h.sweep(neck - np.array([0, 0, .1]), prof * [.78, .92], "gloss", BELLY, True, False, True, up=(0, 0, 1), hard=80, scale=sc)
    c = np.array([2.62, 0, 1.12])
    # Rings of the head from the back of the skull to the nose: (x, half width, z low, z high)
    rings = np.array([(-.44, .004, .028, .032), (-.42, .10, -.06, .12), (-.36, .34, -.18, .28), (-.16, .46, -.22, .38), (.08, .48, -.20, .38), (.34, .42, -.13, .27), (.62, .36, -.09, .18), (.90, .34, -.08, .17), (1.08, .28, -.05, .15), (1.16, .10, .0, .09), (1.175, .004, .043, .047)])
    b_ = np.arange(24) / 24 * 2 * PI
    G = np.array([[(x, w * math.copysign(abs(math.cos(t)) ** .8, math.cos(t)), (lo + hi) / 2 + (hi - lo) / 2 * math.copysign(abs(math.sin(t)) ** .85, math.sin(t))) for t in b_] for x, w, lo, hi in rings]) + c
    h.sheet(G, "gloss", GREEN, closed_v=True, flip=True)
    # The lower jaw, open in a grin, with a tongue and teeth.
    jaw = np.array([(-.30, .20, -.34, -.22), (-.10, .36, -.42, -.24), (.20, .36, -.42, -.28), (.55, .32, -.40, -.30), (.84, .28, -.36, -.28), (.96, .08, -.32, -.28)])
    J = np.array([[(x, w * math.cos(t), (lo + hi) / 2 + (hi - lo) / 2 * math.sin(t)) for t in b_] for x, w, lo, hi in jaw]) + c
    h.sheet(J, "gloss", BELLY, closed_v=True, flip=True)
    h.sweep(wave([(2.6, 0, .87), (3.0, 0, .86), (3.40, 0, .87), (3.62, 0, .80)], 10), rrect(-.15, .15, -.03, .03, .02, 2), "gloss", "#e8304a", up=(0, 0, 1), scale=np.linspace(1, .5, 10) if len(wave([(2.6, 0, .87), (3.0, 0, .86), (3.40, 0, .87), (3.62, 0, .80)], 10)) == 10 else None)
    for s in (-1, 1):
        for i, x in enumerate(np.linspace(.12, .98, 7)):
            w = np.interp(x, rings[:, 0], rings[:, 1])
            h.cyl(c + [x, s * w * .86, -.03], c + [x + .01, s * w * .84, -.19 + .03 * (i % 2)], .045, "gloss", "#fffbe8", 8, .004)
        for i, x in enumerate(np.linspace(.1, .78, 5)):
            w = np.interp(x, jaw[:, 0], jaw[:, 1])
            h.cyl(c + [x, s * w * .82, -.32], c + [x, s * w * .80, -.18], .04, "gloss", "#fffbe8", 8, .004)
        # Eyes: a lid, a white, a pupil, and a ring that glows.
        e = c + [.22, s * .30, .34]
        h.ball(e, .17, "gloss", GREEND, 16, 10)
        d = unit(np.array([.72, s * .62, .20]))
        h.ball(e + d * .05, .145, "glowpaint", rgb("#fff3b8", 1.), 16, 10)
        h.ball(e + d * .135, .068, "gloss", "#16181a", 12, 8)
        h.ball(e + d * .19 + [0, 0, .035], .02, "gloss", "#ffffff", 8, 6)
        # Nostrils, horns, ears.
        h.lathe([(.05, 0), (.085, .02), (.075, .055), (.035, .06), (.03, .02)], "gloss", GREEND, 14, c + [.98, s * .15, .13], hard=80)
        h.sweep(wave([c + [-.12, s * .22, .34], c + [-.42, s * .34, .56], c + [-.78, s * .40, .62], c + [-1.0, s * .38, .80]], 14), np.stack([np.cos(b_[::2]), np.sin(b_[::2])], 1) * .085, "gloss", CREAM, up=(0, 1, 0), hard=80, scale=np.linspace(1, .12, len(wave([(0, 0, 0), (1, 0, 0), (2, 0, 0), (3, 0, 1)], 14))))
        ear = [(-.05, 0), (.16, .10), (.42, .34), (.30, .02), (.36, -.16), (.18, -.10), (.02, -.12)]
        base = c + [-.26, s * .40, .08]
        rr = np.array([[-.5, s * .85, .12]])
        path = np.array([base - [.02, 0, .02], base + [.02, 0, .02]])[::s]
        h.sweep(path, ear[::-1], "gloss", BELLY, True, False, True, frames=(np.tile(unit(rr), (2, 1)), np.tile(unit([[.1, 0, 1.]]), (2, 1))), hard=20)
    spikes(h, (c[0] - .05, c[0] - .32), 1.42, .24)
    spikes(h, (1.95, 1.6), .98, .24)
    # ---- The tail: it curls up behind the last car.
    t = parts["Tail"]
    q = wave([(-1.05, 0, .55), (-1.7, 0, .52), (-2.4, 0, .72), (-2.9, 0, 1.15), (-3.0, 0, 1.62)], 20)
    t.sweep(q, prof * [.8, .9], "gloss", GREEN, True, False, True, up=(1, 0, 0) if False else (0, 0, 1), hard=80, scale=np.linspace(1, .12, len(q)))
    o = [(-3.0, 1.55), (-3.34, 1.78), (-3.12, 1.86), (-3.02, 2.15), (-2.9, 1.86), (-2.68, 1.80)]
    t.sweep(np.array([(0, -.05, 0), (0, .05, 0)]), [(-a_, b2) for a_, b2 in o], "gloss", RED, True, False, True, frames=(np.tile([-1., 0, 0], (2, 1)), np.tile([0, 0, 1.], (2, 1))), hard=20)
    spikes(t, (-1.35, -1.75, -2.15), .84, .24)


# ---------------------------------------------------------------- the station: in the space of its middle (-611, 146, 3)
SX, SY = -611., 146.


def station():
    p = parts["Station"]
    origins["Station"] = (0, 0, 0)
    deck, near, far = .98, -1.45, -6.6           # the platform lies south of the train
    x0, x1 = -14., 14.
    # The platform: planks with a yellow edge, a skirt with panels, steps to the south with a ramp beside them.
    p.box(x0, x1, far, near, 0, deck - .06, "concrete", "#d8d2c4", .02)
    props.slats(p, x0, x1, far, near - .32, deck - .06, "wood", "#c08a52", .16, "x", .06, .15)
    p.box(x0, x1, near - .30, near, deck - .07, deck, "rubber", "#ffd21f", .01)
    p.box(x0, x1, 1.45, 3.3, 0, deck, "concrete", "#d8d2c4", .02)
    for i, x in enumerate(np.arange(x0 + 1, x1, 2.)):
        if abs(x) < 4.2:
            continue
        p.box(x - .9, x + .9, far - .06, far, .10, deck - .12, "gloss", PAINTS[i % 6], .02)
        bulbs(p, line((x - .85, far - .08, deck - .04), (x + .85, far - .08, deck - .04), .28), .035)
    n = 6
    p.boxes([[-4., 4., far - (i + 1) * .34, far - i * .34 + .02, 0, deck - (i + 1) * deck / (n + 1)] for i in range(n)], "stone", "#e6dfd0", .02)
    p.boxes([[-4., 4., far - (i + 1) * .34 - .01, far - (i + 1) * .34 + .05, deck - (i + 1) * deck / (n + 1) - .03, deck - (i + 1) * deck / (n + 1) + .004] for i in range(n)], "glowpaint", rgb("#ffc21a", .4), .004)
    # The bed under the rails.
    p.box(x0, x1, near, 1.45, -.02, .12, "concrete", "#9a978f", 0)
    # ---- The roof on eight columns: two long wings of striped canvas under a golden ridge.
    cols_ = []
    for x in (-12.6, -4.6, 4.6, 12.6):
        for y in (far + .35, 2.6):
            cols_.append((x, y))
            c = Part()
            c.lathe([(.30, 0), (.30, .25), (.20, .34), (.15, .5), (.13, 3.6), (.20, 3.8), (.28, 3.9), (.28, 4.05), (0, 4.05)], "gloss", CREAM, 20)
            a = np.linspace(0, 6 * PI, 60)
            c.pipe(np.stack([.155 * np.cos(a), .155 * np.sin(a), .5 + a / (6 * PI) * 3.0], 1), .022, "gloss", RED, 6)
            p.put(c, [(x, y, deck if y < 0 else deck)])
    top = deck + 4.0
    for s in (0,):
        ys = np.array([far - .9, far + .6, -3.4, -2.0, -.6, 1.6, 3.2])
        zs = np.array([4.05, 4.45, 5.25, 6.0, 5.25, 4.45, 4.05]) + deck
        xs = np.linspace(x0 - .8, x1 + .8, 45)
        G = np.zeros((len(xs), len(ys) * 3 - 2, 3))
        yy, zz = np.interp(np.arange(len(ys) * 3 - 2) / 3, np.arange(len(ys)), ys), np.interp(np.arange(len(ys) * 3 - 2) / 3, np.arange(len(ys)), zs)
        for i, x in enumerate(xs):
            dip = .10 * abs(math.sin((x - x0) / 8.4 * PI))
            G[i] = np.stack([np.full(len(yy), x), yy, zz - dip * np.sin((yy - yy[0]) / (yy[-1] - yy[0]) * PI * 2) ** 2], 1)
        cc = np.zeros((len(xs) - 1, len(yy) - 1, 4))
        for i in range(len(xs) - 1):
            cc[i, :] = rgb(RED if (i // 2) % 2 else CREAM)
        p.sheet(G, "fabric", cc, two=True)
        for y, z in ((far - .9, 4.05), (3.2, 4.05)):
            for i in range(30):
                a, b = x0 - .8 + i * 29.6 / 30, x0 - .8 + (i + 1) * 29.6 / 30
                u = np.linspace(0, 1, 7)
                Q = np.stack([np.stack([a + (b - a) * u, np.full(7, y), np.full(7, z + deck)], 1), np.stack([a + (b - a) * u, np.full(7, y), z + deck - .30 - .22 * np.sin(u * PI)], 1)])
                p.sheet(Q, "fabric", (RED, CREAM)[(i) % 2] if (i // 1) % 2 else GOLD, two=True)
            p.cyl((x0 - .8, y, z + deck), (x1 + .8, y, z + deck), .06, "gloss", GOLD, 8)
            bulbs(p, line((x0 - .8, y - math.copysign(.08, -y), z + deck + .02), (x1 + .8, y - math.copysign(.08, -y), z + deck + .02), .42), .06, (WARM, "#ff8fb4", "#9fe6ff"))
        p.cyl((x0 - .9, -2.0, 6.02 + deck), (x1 + .9, -2.0, 6.02 + deck), .10, "gloss", GOLD, 10)
        p.put(BALL, [(x0 - .95, -2., 6.02 + deck), (x1 + .95, -2., 6.02 + deck)], scale=3.)
        for x in (-12.6, -4.6, 4.6, 12.6):
            p.cyl((x, far + .35, top), (x, 2.6, top), .09, "gloss", CREAM, 10)
            p.cyl((x, -2., top), (x, -2., top + 1.95), .07, "gloss", CREAM, 8)
            for y in (far + .35, 2.6):
                p.cyl((x, y, top), (x, -2., top + 1.9), .06, "gloss", CREAM, 8)
    # Lamps under the roof.
    for x in (-8.6, 0., 8.6):
        p.cyl((x, -3.6, top + .9), (x, -3.6, top - .1), .015, "paint", DARK, 5)
        p.lathe([(.05, .18), (.30, 0), (.32, -.04), (.10, .16)], "gloss", RED, 16, (x, -3.6, top - .25))
        p.lathe([(1e-4, -.12), (.14, -.05), (.16, .03), (1e-4, .06)], "lamp", rgb("#ffdf9f"), 12, (x, -3.6, top - .25), hard=80)
    # ---- The name over the steps, on a painted board with the dragon's comb on top.
    b = np.array([(-4.4, 0), (4.4, 0), (4.7, .5), (4.2, 1.55), (2.6, 1.9), (0, 2.25), (-2.6, 1.9), (-4.2, 1.55), (-4.7, .5)])
    y = far - 1.05
    z = top + .30
    p.sweep(np.array([(0, y + .14, 0), (0, y, 0)]), [(a, c + z) for a, c in b], "gloss", GREEND, True, False, True, frames=(np.tile([1., 0, 0], (2, 1)), np.tile([0, 0, 1.], (2, 1))), hard=15)
    word(p, "DE DRAAK", (0, y - .02, z + .52), (-1, 0, 0), 1.42, "#ffd23a", .14, RED)
    e = np.concatenate([line((*b[i], 0), (*b[(i + 1) % len(b)], 0), .34) for i in range(len(b))])
    bulbs(p, np.stack([e[:, 0] * .97, np.full(len(e), y - .05), e[:, 1] * .93 + z + .06], 1), .065, (WARM, "#ff8fb4"))
    for i, x in enumerate(np.linspace(-3.6, 3.6, 9)):
        h = .55 - .03 * abs(x)
        zt = z + np.interp(abs(x), [0, 2.6, 4.2], [2.2, 1.85, 1.5])
        p.sweep(np.array([(0, y + .10, 0), (0, y + .02, 0)]), [(x - .28, zt), (x + .28, zt), (x + .1, zt + h)], "gloss", GOLD, True, False, True, frames=(np.tile([1., 0, 0], (2, 1)), np.tile([0, 0, 1.], (2, 1))), hard=15)
    # ---- Fences: along the back, at the ends, and little gates at the front row.
    f = lambda q: fence(p, [np.array([a, b_, deck]) for a, b_ in q], .95, CREAM, RED)
    f([(x0 + .1, near - .5), (x0 + .1, far + .1), (-4.1, far + .1)])
    f([(4.1, far + .1), (x1 - .1, far + .1), (x1 - .1, near - .5)])
    f([(x0 + .1, 3.1), (x1 - .1, 3.1)])
    # The man at the levers: a booth with three levers and a lamp that says go.
    p.box(9.6, 11.8, 1.75, 2.9, deck, deck + 1.0, "gloss", BLUE, .04)
    p.box(9.5, 11.9, 1.65, 3.0, deck + 1.0, deck + 1.07, "gloss", CREAM, .03)
    for i, c in enumerate((RED, GOLD, GREEN)):
        q = np.array([10.1 + i * .55, 2.1, deck + 1.07])
        p.cyl(q, q + [0, -.12, .42], .02, "steel", "#d9dde0", 6)
        p.ball(q + [0, -.13, .45], .06, "gloss", c, 10, 6)
        bulbs(p, [q + [0, .35, .04]], .05, (c,))
    # The frame where the photograph of his drop will hang.
    p.box(6.1, 8.9, far + .20, far + .30, deck + 1.05, deck + 2.95, "gloss", GOLD, .04)
    bulbs(p, np.concatenate([line((6.0, far + .33, deck + 3.0), (9.0, far + .33, deck + 3.0), .3), line((6.0, far + .33, deck + 1.0), (9.0, far + .33, deck + 1.0), .3)]), .05)
    for x in (6.3, 8.7):
        p.cyl((x, far + .25, deck), (x, far + .25, deck + 1.1), .05, "gloss", GOLD, 8)
    # ---- Queue rails on the ground before the steps, in two bends.
    for k, (a, b2) in enumerate((((-4.6, far - 2.3), (-4.6, far - 7.5)), ((-2.9, far - 3.2), (-2.9, far - 7.5)), ((2.9, far - 3.2), (2.9, far - 7.5)), ((4.6, far - 2.3), (4.6, far - 7.5)))):
        q = line((*a, 0), (*b2, 0), 1.3)
        p.cyls(q, q + [0, 0, 1.0], .035, "gloss", GOLD, 8)
        p.put(BALL, q + [0, 0, 1.03])
        for z_ in (.5, .92):
            p.cyl((*q[0][:2], z_), (*q[-1][:2], z_), .022, "gloss", RED, 7)


# ---------------------------------------------------------------- the cave: rock over the line, with lamps inside
def cave():
    i = np.array([k for k in range(N) if KIND[k] == "cave"])[4:-4]
    rng = np.random.default_rng(5)
    noise = lambda q, f, s: (np.sin(q[..., 0] * f + s) * np.cos(q[..., 1] * f * 1.3 + s * 2.1) + np.sin(q[..., 2] * f * 1.7 + s * .7 + q[..., 0] * f * .6)) * .5
    arch = np.array([(-2.35, -1.75), (-2.55, -.6), (-2.5, .6), (-2.1, 1.6), (-1.2, 2.3), (0, 2.55), (1.2, 2.3), (2.1, 1.6), (2.5, .6), (2.55, -.6), (2.35, -1.75)])
    flat = unit(np.cross([0, 0, 1.], T[i]))
    zed = np.tile([0, 0, 1.], (len(i), 1))
    for h, cut in enumerate(np.array_split(np.arange(len(i)), 3)):
        if h < 2:
            cut = np.concatenate([cut, [cut[-1] + 1]])
        p = parts["Cave%d" % h]
        origins["Cave%d" % h] = tuple(np.round(P[i[cut[0]]], 2))
        c, r = P[i[cut]], flat[cut]
        ins = c[:, None] + r[:, None] * arch[None, :, :1] + zed[cut][:, None] * arch[None, :, 1:]
        ins = ins + noise(ins, 1.1, 1.)[..., None] * .10 * (r[:, None] * np.sign(arch[None, :, :1]))
        p.sheet(ins, "rock", "#7d6a86", two=False, flip=True)
        # Outside: thicker, lumpy, and down into the ground on both sides.
        a = np.linspace(0, PI, 25)
        wide = 4.1
        ground = np.minimum(3.0, 3.0) - 1.2
        out = np.zeros((len(cut), len(a), 3))
        for m, k in enumerate(cut):
            zc = P[i[k]][2]
            high = 3.45
            for n, t in enumerate(a):
                x = -math.cos(t)
                zz = zc + math.sin(t) ** .8 * high if math.sin(t) > .02 else ground
                w = wide + (.9 if n in (0, 24) else .35 if n in (1, 23) else 0)
                out[m, n] = P[i[k]] * [1, 1, 0] + flat[k] * x * w + [0, 0, zz]
        lump = noise(out, .55, 3.) * .55 + noise(out, 1.4, 9.) * .28
        push = np.stack([flat[cut]] * len(a), 1) * -np.cos(a)[None, :, None] + zed[cut][:, None] * np.sin(a)[None, :, None]
        roof = np.clip(np.sin(a)[None, :, None], 0, 1)
        out = out + push * lump[..., None] * (1 - .55 * roof)
        g = np.zeros((len(cut) - 1, len(a) - 1, 4))
        for m in range(len(cut) - 1):
            for n in range(len(a) - 1):
                up_ = math.sin((a[n] + a[n + 1]) / 2)
                g[m, n] = lerp("#c4ae94", "#9fcf6c", max(0, up_ - .55) * 1.6 * (.6 + .4 * rng.random()))
        p.sheet(out, "rock", g, smooth=False, flip=False)
        # Rings of light, one colour after the other: he shoots through a rainbow.
        for k in cut[1:-1:3]:
            hue = ("#ff4f6d", "#ffa133", "#ffe14d", "#5ee37a", "#4fc3ff", "#b07bff")[(k // 3) % 6]
            q = P[i[k]] + flat[k] * arch[:, :1] * .965 + np.array([0, 0, 1.]) * arch[:, 1:] * .965
            p.pipe(wave(q[1:-1], 26), .055, "lamp", rgb(hue), 8)
        # Crystals along the foot.
        for _ in range(9):
            m = rng.integers(0, len(cut) - 1)
            s = rng.choice([-1, 1])
            at = P[i[cut[m]]] + flat[cut[m]] * s * 2.25 + np.array([0, 0, -1.8])
            for _ in range(4):
                d = unit(np.array([rng.normal() * .5, rng.normal() * .5, 1.2]) - flat[cut[m]] * s * .5)
                l = rng.uniform(.5, 1.25)
                col = ("#7ce9ff", "#c69bff", "#ff9fe0")[rng.integers(3)]
                p.cyl(at, at + d * l * .75, .10, "glowpaint", rgb(col, .8), 6, .085)
                p.cyl(at + d * l * .75, at + d * l, .085, "glowpaint", rgb(col, .8), 6, .004)
    # ---- The mouths: at the way in a dragon's face of rock, with teeth and burning eyes; at the way out a rim of stones.
    for name, k, s in (("MouthIn", 0, -1), ("MouthOut", len(i) - 1, 1)):
        p = parts[name]
        c, r, f = P[i[k]], flat[k], unit(T[i[k]] * [1, 1, 0]) * s
        origins[name] = tuple(np.round(c, 2))
        # A thick ring of rock between the hole and the skin.
        for u in range(len(arch) - 1):
            pass
        q = [c + r * a_[0] + np.array([0, 0, a_[1]]) for a_ in arch]
        o = [c + r * a_[0] * 1.95 + np.array([0, 0, a_[1] * 1.62 + (.4 if a_[1] > 0 else -.9)]) for a_ in arch]
        G = np.array([[a_ - f * .4, a_ * .55 + b_ * .45 + f * .55, a_ * .2 + b_ * .8 + f * .35, b_ - f * .6] for a_, b_ in zip(q, o)])
        p.sheet(G, "rock", "#c4ae94" if name == "MouthOut" else "#86c878", smooth=False, two=True)
        if name == "MouthIn":
            for a_ in (-1.7, -1.05, -.38, .38, 1.05, 1.7):
                zt = np.interp(abs(a_), [0, 1.2, 2.1], [2.55, 2.3, 1.6])
                b_ = c + r * a_ + np.array([0, 0, zt + .25]) + f * .75
                p.cyl(b_, b_ + np.array([0, 0, -.85 if abs(a_) > 1 else -.65]), .24, "gloss", "#fff8e0", 12, .02)
            for e in (-1, 1):
                b_ = c + r * e * 1.9 + np.array([0, 0, 3.7]) + f * .4
                p.ball(b_, .78, "rock", "#6fb868", 18, 12)
                p.ball(b_ + f * .36 + [0, 0, -.05], .52, "glowpaint", rgb("#ffd93a", 1.), 18, 12)
                p.ball(b_ + f * .82 + [0, 0, -.05], .17, "gloss", "#17110a", 12, 8)
                p.cyl(b_ + [0, 0, .5], b_ + r * e * 1.0 + np.array([0, 0, 2.3]) - f * .7, .34, "gloss", CREAM, 14, .03)
                p.ball(c + r * e * .75 + np.array([0, 0, 3.75]) + f * 1.0, .30, "rock", "#8fd07c", 14, 8)
        else:
            w = np.array([a_ * .9 + b_ * .1 + f * .62 for a_, b_ in zip(q, o)])
            bulbs(p, wave(w[1:-1], 24), .09, (WARM, "#ff8fb4", "#9fe6ff"))


def make():
    track(); train(); station(); cave()
