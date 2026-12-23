"""What stands in the courts behind the houses (IslandWest.inl, TownCourt()): five places to hide in, large enough for a child to walk into, with
the way in at the front (y+); the two posts of the gateway; the bench round the tree. Metres, the middle on (0,0), z 0 is the pavement."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
from achter import pot


def om_y(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])


def om_z(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])


def grid(part, P, mat, col, flip=False, closed=False):
    """A sheet of points (rows, columns, 3)."""
    n, m = P.shape[:2]
    i = np.arange((n - 1) * m).reshape(n - 1, m)
    a, b, c, d = i[:, :-1].ravel(), i[:, 1:].ravel(), i[:, 1:].ravel() + m, i[:, :-1].ravel() + m
    F = np.vstack([np.column_stack([a, b, c]), np.column_stack([a, c, d])])
    part.add(mat, P.reshape(-1, 3), F[:, ::-1] if flip else F, None, None, rgb(col) if isinstance(col, str) else col)


def huisje(rng):
    """A little house of planks in three colours, with a heart in the side and flowers at the window."""
    p = Part()
    cols = ("#e8503a", "#f7a52b", "#3fa7d6")
    def wand(q, w, h, gat=None):
        n = int(round(w / .20))
        for k in range(n):
            x = -w / 2 + (k + .5) * w / n
            if gat and abs(x) < gat:
                q.box(x - w / n / 2 + .004, x + w / n / 2 - .004, -.03, .03, 1.62, h, "wood", tone(cols[1], rng.uniform(.9, 1.08)), .006)
            else:
                q.box(x - w / n / 2 + .004, x + w / n / 2 - .004, -.03, .03, 0, h, "wood", tone("#f3e3c2", rng.uniform(.9, 1.06)), .006)
    back = Part(); wand(back, 2.4, 1.75); p.put(back, [(0, -1.02, 0)])
    front = Part(); wand(front, 2.4, 1.75, .56); p.put(front, [(0, 1.02, 0)])
    for s in (-1, 1):
        side = Part(); wand(side, 2.04, 1.75); p.put(side, [(s * 1.18, 0, 0)], R=om_z(PI / 2))
        # the frame, and a heart on it
        for y in (-1.02, 1.02):
            p.box(s * 1.2 - .05, s * 1.2 + .05, y - .05, y + .05, 0, 1.8, "wood", cols[0], .01)
        t = np.linspace(0, 2 * PI, 33)[:-1]
        heart = np.column_stack([.019 * 16 * np.sin(t) ** 3, .019 * (13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t))])
        q = Part(); upright(q, heart[::-1] + [0, 1.05], y=0, thick=.05, mat="gloss", col=RED)
        p.put(q, [(s * 1.23, 0, 0)], R=om_z(-s * PI / 2))
        # the roof: planks over the ridge
        for k in range(7):
            q = Part(); q.box(0, 1.52, -.17, .17, -.03, .03, "wood", tone(cols[2] if k % 2 else "#2f8fbe", rng.uniform(.94, 1.06)), .008)
            a = math.radians(33) if s > 0 else math.radians(180 - 33)
            p.put(q, [(0, -1.08 + k * .36, 2.52)], R=om_y(a))
    # the two gables
    for y in (-1.02, 1.02):
        q = Part(); upright(q, np.array([(-1.2, 1.74), (1.2, 1.74), (0, 2.49)]), y=0, thick=.05, mat="wood", col="#f3e3c2"); p.put(q, [(0, y - .02, 0)])
    p.cyl((0, -1.24, 2.55), (0, 1.24, 2.55), .06, "wood", cols[0], 10)
    for s in (-1, 1):
        p.box(s * .56 - .045, s * .56 + .045, .96, 1.10, 0, 1.70, "wood", cols[0], .01)
        bloembak(p, s * .88 - .22, s * .88 + .22, 1.05, 1.24, .62, .16, rng, "#3fa7d6")
    p.box(-.60, .60, .96, 1.10, 1.62, 1.74, "wood", cols[0], .01)
    p.box(-1.12, 1.12, -.97, 1.0, 0, .03, "wood", "#c79a62", 0)
    return p


def vat(rng):
    """A barrel on its side, so large that he walks through it."""
    q = Part()
    z = np.linspace(-1.3, 1.3, 9)
    R = 1.24 - .13 * (z / 1.3) ** 2
    n = 26
    for k in range(n):
        # stave by stave
        a0, a1 = 2 * PI * k / n + .008, 2 * PI * (k + 1) / n - .008
        col = tone("#a86f3a", rng.uniform(.82, 1.12))
        for r, flip in ((R, False), (R - .075, True)):
            P = np.stack([np.column_stack([r * math.cos(a), r * math.sin(a), z]) for a in (a0, (a0 + a1) / 2, a1)])
            grid(q, P, "wood", col, flip)
        for e in (0, -1):
            P = np.array([[(rr[e] * math.cos(a), rr[e] * math.sin(a), z[e]) for a in (a0, a1)] for rr in (R, R - .075)])
            grid(q, P, "wood", tone("#c79055", .95), e == 0)
    for at in (-1.12, -.62, .62, 1.12):
        r = 1.24 - .13 * (at / 1.3) ** 2
        q.lathe([(r - .01, at - .05), (r + .022, at - .05), (r + .022, at + .05), (r - .01, at + .05)], "steel", "#4a4f55", 36, (0, 0, 0), hard=40)
    p = Part()
    p.put(q, [(0, 0, 1.05)], R=np.array([[1.0, 0, 0], [0, 0, 1], [0, -1, 0]]))
    p.box(-.62, .62, -1.28, 1.28, .0, .035, "wood", "#8d5f34", 0)
    for s in (-1, 1):
        for y in (-.8, .8):
            p.box(s * .98 - .16, s * .98 + .16, y - .12, y + .12, 0, .34, "wood", "#7a4f2a", .02)
    return p


def boom(rng):
    """An old hollow tree: he stands in it, the leaves come down to its door."""
    p = Part()
    Zs = np.array([0, .12, .3, .6, .9, 1.2, 1.45, 1.62, 1.74, 1.82, 2.0, 2.4, 2.9])
    open_ = np.where(Zs < 1.3, .60, .60 * np.sqrt(np.clip(1 - ((Zs - 1.25) / .57) ** 2, 0, 1)))
    M = 34
    bump = lambda a, z: .07 * np.sin(5 * a + .4 * z) + .045 * np.sin(9 * a - .7 * z + 1) + .03 * np.sin(14 * a + 2)
    rows = {}
    for name, base in (("out", 1.32), ("in", 1.06)):
        G = np.zeros((len(Zs), M, 3))
        for i, z in enumerate(Zs):
            a = open_[i] + np.linspace(0, 1, M) * (2 * PI - 2 * open_[i])
            flare = .30 * math.exp(-z * 4.5) if name == "out" else 0
            r = base + flare * (1 + .8 * np.sin(5 * a)) - .10 * z / 2.9 + (bump(a, z) if name == "out" else .4 * bump(a, z))
            if name == "in" and z > 2.3:
                r = r * .62
            # the door looks to y+
            G[i] = np.column_stack([r * np.sin(a), r * np.cos(a), np.full(M, z)])
        rows[name] = G
    bark = "#6f5138"
    grid(p, rows["out"], "wood", bark, True)
    grid(p, rows["in"], "wood", tone(bark, .55), False)
    for e, flip in ((0, False), (-1, True)):
        grid(p, np.stack([rows["in"][:, e], rows["out"][:, e]], 1), "wood", "#b58a5a", not flip)
    grid(p, np.stack([rows["out"][-1], rows["in"][-1]], 0), "wood", tone(bark, .8), True)
    p.disc((0, 0, .02), 1.05, "wood", "#8a6a45", 24) if hasattr(p, "disc") else p.lathe([(0, 0), (1.05, 0), (1.05, .02), (0, .02)], "wood", "#8a6a45", 24, (0, 0, 0), hard=30)
    greens = ("#3f7a2c", "#5c9a38", "#8fbf4a")
    # six limbs grow out of the rim and carry the crown
    for k in range(6):
        w = k * PI / 3 + .3
        d = np.array([math.cos(w), math.sin(w), 0.])
        way = curve([d * 1.02 + [0, 0, 2.3], d * 1.10 + [0, 0, 2.95], d * (1.45 + .15 * (k % 2)) + [0, 0, 3.45], d * (1.75 - .25 * (k % 2)) + [0, 0, 3.95 + .2 * (k % 3)]], 12)
        thick = np.linspace(.30, .07, len(way))
        t = np.gradient(way, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]
        v = np.array([-d[1], d[0], 0.])
        g = np.linspace(0, 2 * PI, 13)
        G = np.stack([way[i] + thick[i] * (np.cos(g)[:, None] * np.cross(v, t[i]) + np.sin(g)[:, None] * v) for i in range(len(way))])
        grid(p, G, "wood", bark)
    p.ball((0, 0, 2.86), .78, "wood", tone(bark, .8), 20, 8)
    groen(p, (-2.1, -2.1, 2.75), (2.1, 2.1, 4.6), 1000, rng, .34, greens)
    groen(p, (-1.2, -1.2, 2.9), (1.2, 1.2, 4.0), 260, rng, .34, greens)
    for k in range(9):
        a = k * 2 * PI / 9 + .35
        groen(p, (1.45 * math.cos(a) - .5, 1.45 * math.sin(a) - .5, 1.95), (1.45 * math.cos(a) + .5, 1.45 * math.sin(a) + .5, 2.8), 70, rng, .28, greens, droop=.6)
    # an owl's eyes over the door, and two toadstools beside it
    for s in (-1, 1):
        p.ball((s * .13, 1.25, 2.12), .085, "gloss", "#fff6df", 14, 9)
        p.ball((s * .125, 1.325, 2.12), .042, "gloss", "#22252a", 10, 7)
        x = s * 1.05
        p.lathe([(0, 0), (.055, 0), (.045, .20), (0, .20)], "paint", "#fff3df", 10, (x, 1.30, 0), hard=40)
        p.lathe([(0, .17), (.17, .18), (.15, .26), (.07, .33), (0, .345)], "gloss", RED, 16, (x, 1.30, 0), hard=60)
    return p


def heg(rng):
    """A hedge curled round like a snail: from outside nobody sees that he sits in it."""
    p = Part()
    for k in range(9):
        a = (k - 4) * .6 + PI
        q = Part()
        q.box(-.50, .50, -.24, .24, 0, 1.38, "paint", "#24471d", .06)
        groen(q, (-.56, -.33, .02), (.56, .33, 1.56), 190, rng, .15, ("#3a7a2c", "#4f9236", "#6fae45"))
        if k % 2 == 0:
            bloesem(q, (-.45, -.28, .7), (.45, .32, 1.55), 14, rng, ("#ffffff", "#ff9ecb"), 1.2)
        p.put(q, [(1.45 * math.sin(a), 1.45 * math.cos(a), 0)], R=om_z(-a))
    p.lathe([(0, 0), (1.25, 0), (1.25, .025), (0, .025)], "leaf", "#6fae45", 24, (0, 0, 0), hard=30)
    p.box(-.30, .30, -.62, -.30, 0, .30, "wood", "#c08a4c", .03)
    return p


def was(rng):
    """Two lines of sheets. Between them he is gone."""
    p = Part()
    for y in (-1.1, .5):
        for s in (-1, 1):
            p.cyl((s * 1.9, y, 0), (s * 1.9, y, 2.12), .045, "wood", "#e9e2d2", 10)
            p.ball((s * 1.9, y, 2.14), .07, "gloss", RED, 10, 7)
        x = np.linspace(-1.9, 1.9, 15)
        p.pipe(np.column_stack([x, np.full(15, y), 2.05 - .07 * (1 - (x / 1.9) ** 2)]), .009, "fabric", "#ffffff", 5)
    doek = lambda x0, x1, y, z0, col, streep=None: _doek(p, x0, x1, y, z0, col, streep, rng)
    doek(-1.72, -.58, .5, .28, "#ffffff", "#ffb7d0")
    doek(-.52, .56, .5, .36, "#ffe07a")
    doek(.62, 1.74, .5, .26, "#ffffff", "#8cc8f0")
    doek(-1.72, -.40, -1.1, .30, "#bfe3f7")
    doek(-.32, .30, -1.1, .95, "#ff8f6a")
    doek(.38, 1.74, -1.1, .28, "#ffffff", "#9ad47a")
    return p


def _doek(p, x0, x1, y, z0, col, streep, rng):
    n = 13
    x = np.linspace(x0, x1, n)
    f = rng.uniform(0, 6)
    top = 2.05 - .07 * (1 - (x / 1.9) ** 2)
    Z = np.linspace(0, 1, 6)
    G = np.array([[(a, y + .05 * v * math.sin(7 * a + f) + .02 * math.sin(15 * a), t + (z0 - t) * v) for a, t in zip(x, top)] for v in Z])
    for k in range(n - 1):
        c = streep if streep and k % 3 == 1 else col
        g = G[:, k:k + 2]
        grid(p, g + [0, .006, 0], "fabric", c, True)
        grid(p, g - [0, .006, 0], "fabric", tone(c, .94), False)
    for a in (x0 + .06, (x0 + x1) / 2, x1 - .06):
        t = 2.05 - .07 * (1 - (a / 1.9) ** 2)
        p.box(a - .012, a + .012, y - .02, y + .02, t - .05, t + .045, "wood", "#d9a45c", .003)


def zuil(k):
    def f(rng):
        p = Part()
        for j in range(6):
            w = .21 if j % 2 else .20
            p.box(-w, w, -w, w, j * .2, (j + 1) * .2 - .008, "stone", tone("#c9b699", .92 + .05 * (j % 3)), .015)
        p.box(-.25, .25, -.25, .25, 1.19, 1.27, "stone", "#ddd0b8", .015)
        if k == 1:
            q = Part(); pot(q, 0, 0, .17, .26, rng, (RED, "#ffffff")); p.put(q, [(0, 0, 1.27)])
        else:
            q = Part(); pot(q, 0, 0, .17, .26, rng, (YELLOW, "#ffffff")); p.put(q, [(0, 0, 1.27)])
        groen(p, (-.30, .12, 0), (.30, .34, .55), 40, rng, .12)
        return p
    return f


def bank(rng):
    """A bench round the tree."""
    p = Part()
    n = 12
    for k in range(n):
        a0, a1 = 2 * PI * k / n + .012, 2 * PI * (k + 1) / n - .012
        for r0, r1, c in ((.70, .84, "#4f9fc4"), (.86, 1.00, "#4895ba"), (1.02, 1.16, "#57a9ce")):
            o = np.array([(r0 * math.cos(a0), r0 * math.sin(a0)), (r1 * math.cos(a0), r1 * math.sin(a0)), (r1 * math.cos(a1), r1 * math.sin(a1)), (r0 * math.cos(a1), r0 * math.sin(a1))])
            p.plate(o, (), .41, .045, "wood", tone(c, rng.uniform(.95, 1.05)))
        if k % 2 == 0:
            a = 2 * PI * k / n
            for r in (.76, 1.09):
                p.cyl((r * math.cos(a), r * math.sin(a), 0), (r * math.cos(a), r * math.sin(a), .41), .032, "steel", "#3a4046", 8)
    return p


def alle(parts):
    for k, f in enumerate((huisje, vat, boom, heg, was)):
        parts["Hofden%d" % (k + 1)] = f(np.random.default_rng(1200 + k))
    for k in (1, 2):
        parts["Hofzuil%d" % k] = zuil(k)(np.random.default_rng(1210 + k))
    parts["Hofbank"] = bank(np.random.default_rng(1220))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for k in range(5):
            ob = to_blender(ps["Hofden%d" % (k + 1)].pack(), "d%d" % k, material)
            ob.location = ((k - 2) * 4.7, 0, 0)
        for n, x, y in (("Hofzuil1", -7.4, 3.6), ("Hofzuil2", -5.2, 3.6), ("Hofbank", 1.5, 4.4)):
            to_blender(ps[n].pack(), n, material).location = (x, y, 0)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "hof1.jpg", (3.5, 19, 4.6), (0, 0, 1.3), 40, (2300, 1000), 24)
        shoot(out / "hof2.jpg", (-9.5, 8.5, 1.7), (-5.5, 0, 1.2), 55, (1500, 1000), 24)
