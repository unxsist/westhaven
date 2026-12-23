"""The goods train: a strong orange engine and nine wagons to count, each with its number: containers, tree trunks, cars, a tank, sand, cows,
a dinosaur on a journey, a rocket, and the red caboose with its cupola at the end. Everything 14 m long, the bogies at 4.5 m from the middle."""
from werk import *
from snel import desk
from panorama import sun, frond, plant, fish

ORA, NAVY_, WHT, IRON, WOOD = "#f0701a", "#20385e", "#f7f3ea", "#2b2e33", "#9c6a3c"
NUMBER = "6400"
L, H, BOG, WHEEL = 7.0, .98, 4.5, .46                            # half a wagon, the height of its floor, its bogies


def number(p, k, x, z, r=.34, y=1.42, col="#c4211d"):
    """The number of the wagon in a white disc: he counts them."""
    for s in (-1, 1):
        plaat(p, circle(x, z, r, 32), (), y + .012, s, .012, "lak", WHT)
        plaat(p, circle(x, z, r, 32), [circle(x, z, r * .86, 32)], y + .020, s, .008, "lak", col)
        write_on(p, str(k), (x, s * (y + .014), z - r * .52), (s, 0, 0), (0, 0, 1), r * 1.45, .012, "lak", rgb(col), FONT)


def wagon(p, col, k, floor=True, x=-6.2, z=.84, half=1.36, deck="plankhout"):
    """What every goods wagon stands on: two beams with a deep belly, cross beams, couplings, brake gear, steps, two bogies."""
    for s in (-1, 1):
        o = np.array([(-L + .1, .62), (-3.4, .62), (-2.2, .40), (2.2, .40), (3.4, .62), (L - .1, .62), (L - .1, H - .05), (-L + .1, H - .05)])
        plaat(p, o, (), half - .02, s, .07, "lak", col)
        rivets(p, np.concatenate([row((-L + .25, s * (half - .02), H - .13), (L - .25, s * (half - .02), H - .13), .33), row((-2.1, s * (half - .02), .47), (2.1, s * (half - .02), .47), .3)]), (0, s, 0), .02, "lak", col)
        for q in np.arange(-2.4, 2.5, 1.2):
            p.box(q - .03, q + .03, s * (half - .02), s * (half + .02), .46, H - .08, "lak", col, .008)
        for q in (-L + .30, L - .75):                              # steps and a handle
            for zz in (.36, .60):
                p.box(q, q + .45, min(s * (half - .1), s * (half + .10)), max(s * (half - .1), s * (half + .10)), zz, zz + .03, "ijzer", "#d8b43a", .006)
            for d in (.01, .44):
                p.box(q + d - .012, q + d + .012, s * (half + .04), s * (half + .07), .36, H - .1, "ijzer", "#d8b43a", .004)
    p.box(-L, L, -half + .05, half - .05, H - .14, H, "ijzer" if not floor else deck, IRON if not floor else WOOD, .01)
    p.cyl((-1.4, .35, .62), (.4, .35, .62), .17, "ijzer", IRON, 18); p.box(.8, 1.6, -.6, -.1, .44, .80, "ijzer", IRON, .03)
    p.pipe([(-4, -.4, .72), (-1, -.4, .58), (3, -.4, .58), (4, -.4, .72)], .025, "ijzer", "#50555b", 6)
    for e in (-1, 1):
        p.box(e * L, e * (L - .10), -half, half, .56, H - .02, "lak", col, .02)
        for y in (-.88, .88):
            turned(p, [(.13, 0), (.10, .05), (.08, .20), (.19, .22), (.19, .25), (.01, .27)], (e * L, y, 1.02 if H > 1.1 else .86), "x", "ijzer", IRON, 22, s=e)
        p.box(min(e * L, e * (L + .5)), max(e * L, e * (L + .5)), -.08, .08, .70, .86, "ijzer", IRON, .03)
        p.box(e * (L - .02), e * (L + .03), 1.02, 1.18, .80, .96, "lamp", rgb("#ff3524") if e < 0 else rgb("#ff9a2e"), .02)
        old_bogie(p, e * BOG, 1.9, "#4a3a2e", .46)
    p.pipe([(-L + .06 + .17 * math.cos(t), -half + .14, 1.36 + .17 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]], .015, "lak", "#e2342c", 6, loop=True)
    p.cyl((-L + .06, -half + .14, .9), (-L + .06, -half + .14, 1.36), .016, "ijzer", IRON, 6)
    if k:
        for s in (-1, 1):
            plaat(p, circle(x, z - .02, .001, 3), (), half, s, .001, "lak", WHT) if False else None


def container(p, x0, x1, z0, col, art=None):
    """A sea container with ribs, doors, corner castings; art(p, s, y, xm, zm) paints something on its sides."""
    y, h = 1.22, 2.55
    n = int(round((x1 - x0 - .3) / .28))
    xs = np.linspace(x0 + .15, x1 - .15, n * 4 + 1)
    d = np.tile([0, 0, .035, .035], n + 1)[:len(xs)]
    for s in (-1, 1):
        P = np.array([[(x, s * (y - .045 + q), z) for x, q in zip(xs, d)] for z in (z0 + .15, z0 + h - .12)])
        p.sheet(P, "lak", col, None, False, flip=s < 0)
        if art:
            art(p, s, y, (x0 + x1) / 2, z0 + h / 2)
    Q = np.array([[(x, v, z0 + h - .02 - (.02 if i % 4 < 2 else 0)) for v in (-y + .1, y - .1)] for i, x in enumerate(xs)])
    p.sheet(Q, "lak", col, None, False)
    p.box(x0 + .06, x1 - .06, -y + .05, y - .05, z0 + .05, z0 + h - .06, "lak", col, 0)
    for a in (x0, x1 - .15):
        for v in (-y, y - .15):
            p.box(a, a + .15, v, v + .15, z0, z0 + h, "lak", col, .01)
            for z in (z0, z0 + h - .13):
                p.box(a - .006, a + .156, v - .006, v + .156, z, z + .13, "ijzer", "#6a7076", .01)
        for z in (z0, z0 + h - .13):
            p.box(a, a + .15, -y, y, z, z + .13, "lak", col, .01)
    for v in (-y, y - .12):
        for z in (z0, z0 + h - .12):
            p.box(x0, x1, v, v + .12, z, z + .12, "lak", col, .01)
    for v in (-.75, -.28, .28, .75):                              # the bars on the doors, behind
        p.cyl((x0 + .02, v, z0 + .16), (x0 + .02, v, z0 + h - .16), .022, "chroom", WHITE, 8)
        p.box(x0 - .02, x0 + .03, v - .10, v + .10, z0 + .95, z0 + 1.02, "chroom", WHITE, .008)


def art_fish(p, s, y, x, z):
    b = np.array([(1.1 * math.cos(t), .55 * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]])
    plaat(p, b * [s, 1] + [x, z], (), y, s, .02, "lak", "#ffd23f")
    plaat(p, np.array([(-.95, 0), (-1.75, .62), (-1.55, 0), (-1.75, -.62)]) * [s, 1] + [x, z], (), y, s, .02, "lak", "#ff8a2e")
    plaat(p, circle(x + s * .62, z + .14, .13, 20), (), y + .01, s, .01, "lak", WHT); plaat(p, circle(x + s * .66, z + .14, .065, 14), (), y + .016, s, .01, "lak", INK)
    for q in (-.35, .05):
        plaat(p, np.array([(q, .36), (q + .12, .36), (q + .22, 0), (q + .12, -.36), (q, -.36), (q + .10, 0)]) * [s, 1] + [x, z], (), y + .008, s, .01, "lak", "#ff8a2e")


def art_star(p, s, y, x, z):
    from stoom import star
    plaat(p, star(.85) + [x, z], (), y, s, .02, "lak", "#ffd23f"); plaat(p, star(.55) + [x, z], (), y + .01, s, .01, "lak", WHT)


def art_wave(p, s, y, x, z):
    for k, c in enumerate(("#ffffff", "#8fd8f2")):
        t = np.linspace(-1.9, 1.9, 41)
        o = [(q, -.25 - k * .3 + .16 * math.sin(q * 4.2 + k)) for q in t] + [(q, -.42 - k * .3 + .16 * math.sin(q * 4.2 + k)) for q in t[::-1]]
        plaat(p, np.array(o) + [x, z], (), y + k * .006, s, .012, "lak", c)
    plaat(p, circle(x + 1.1, z + .55, .32, 26), (), y, s, .015, "lak", "#ffd23f")


def containers(p):
    wagon(p, NAVY_, 1)
    container(p, -6.35, -.12, H + .02, "#d8332a", art_star)
    container(p, .12, 6.35, H + .02, "#1f7fc4", art_wave) if False else container(p, .12, 6.35, H + .02, "#1f8f94", art_fish)
    number(p, 1, 0, H + 1.30, .50, 1.25)


def logs(p, rng):
    wagon(p, "#3f6b3a", 2)
    rs = []
    for z, n, r in ((0, 5, .27), (1, 4, .27), (2, 3, .27)):
        for i in range(n):
            y = (i - (n - 1) / 2) * .53
            rs.append((y + rng.uniform(-.01, .01), H + .20 + r + z * .465, rng.uniform(.245, .285)))
    for y, z, r in rs:
        x0, x1 = -5.9 + rng.uniform(-.25, .25), 5.9 + rng.uniform(-.25, .25)
        n, m = 13, 14
        t = np.linspace(0, 1, n)
        a = np.arange(m) / m * 2 * PI
        bark = 1 + .05 * rng.normal(size=(n, m))
        k = (r * (1.05 - .10 * t))[:, None] * bark
        P = np.stack([np.repeat((x0 + (x1 - x0) * t)[:, None], m, 1), y + k * np.cos(a) + .02 * np.sin(t * 5)[:, None], z + k * np.sin(a)], -1)
        c = ("#7a5636", "#6b4a2f", "#8a6342")[rng.integers(3)]
        p.sheet(P, "biels", c, None, True, closed_v=True, flip=True)
        for e, x in ((0, x0), (-1, x1)):                          # sawn ends with their rings
            f = -1 if e == 0 else 1
            for q, col, d in ((1.0, "#e6bd84", 0), (.72, "#d29f63", .002), (.62, "#e9c48e", .004), (.40, "#d29f63", .006), (.32, "#ecca97", .008), (.10, "#b9824a", .010)):
                o = np.stack([P[e][:, 1], P[e][:, 2]], 1); o = o.mean(0) + (o - o.mean(0)) * q
                plaat(p, o, (), 0, f, .001, "hout", col, None, x + f * d)
    for x in (-4.6, -1.6, 1.6, 4.6):                              # stakes, chains
        for s in (-1, 1):
            p.box(x - .06, x + .06, s * 1.34 - .05, s * 1.34 + .05, H - .3, H + 1.75, "lak", "#d8b43a", .012)
        p.box(x - .10, x + .10, -1.34, 1.34, H, H + .20, "plankhout", WOOD, .01)
        t = np.linspace(PI, 0, 15)
        p.pipe([(x + .09, 1.36 * math.cos(q), H + 1.35 + .48 * math.sin(q)) for q in t], .022, "chroom", "#9aa0a5", 6)
    number(p, 2, 0, H + 1.0, .46, 1.38, "#2f7d4a")


def carcarrier(p):
    """Two floors; the game puts its own cars on it."""
    wagon(p, "#2466b0", 3, True)
    z2 = H + 1.92
    for x in (-6.6, -2.2, 2.2, 6.6):
        for s in (-1, 1):
            p.box(x - .07, x + .07, s * 1.36 - .05, s * 1.36 + .05, H - .1, z2 + .55, "lak", "#f0c02a", .015)
            if x < 6:
                plaat(p, np.array([(x + .07, z2 - .10), (x + .60, z2 - .10), (x + .07, z2 - .62)]), (), 1.38, s, .05, "lak", "#f0c02a")
            if x > -6:
                plaat(p, np.array([(x - .07, z2 - .10), (x - .07, z2 - .62), (x - .60, z2 - .10)]), (), 1.38, s, .05, "lak", "#f0c02a")
    for s in (-1, 1):
        p.box(-6.75, 6.75, s * 1.36 - .05, s * 1.36 + .05, z2 - .14, z2, "lak", "#f0c02a", .015)
        for z in (z2 + .28, z2 + .52):
            p.cyl((-6.65, s * 1.36, z), (6.65, s * 1.36, z), .022, "lak", "#f0c02a", 8)
        for a in ((.28, 1.12),):
            for zz in (H, z2):
                p.box(-6.75, 6.75, min(s * a[0], s * a[1]), max(s * a[0], s * a[1]), zz, zz + .05, "ijzer", "#6a7076", .01)
                for x in np.arange(-6.5, 6.6, .5):
                    p.box(x - .025, x + .025, min(s * a[0], s * a[1]), max(s * a[0], s * a[1]), zz + .045, zz + .065, "ijzer", "#8a9096", 0)
    for x in np.arange(-6.4, 6.5, 1.6):
        p.box(x - .06, x + .06, -1.34, 1.34, z2 - .12, z2 - .01, "lak", "#f0c02a", .01)
    for e, r in ((-1, -.5), (1, .5)):                             # ramps folded up at the ends
        p.box(e * 6.85 - .04, e * 6.85 + .04, -1.2, 1.2, H, H + .9, "ijzer", "#6a7076", .015)
    number(p, 3, 0, z2 + .10, .42, 1.40, "#2466b0")


def tank(p):
    wagon(p, "#5a3a7a", 4, False)
    z, r = H + 1.46, 1.32
    t = np.linspace(0, PI / 2, 9)
    prof = [(r * math.cos(q), -5.9 - .55 * math.sin(q)) for q in t[::-1]] + [(r * math.cos(q), 5.9 + .55 * math.sin(q)) for q in t]
    prof[0] = (.01, prof[0][1]); prof[-1] = (.01, prof[-1][1])
    turned(p, prof, (0, 0, z), "x", "lak", "#f7f3ea", 48, hard=80)
    ring(p, 0, 0, z, r - .004, 11.6, .008, "lak", "#f7f3ea", 48)
    for x, w, c in ((-4.9, .9, "#ff8fb8"), (4.9, .9, "#ff8fb8"), (-4.15, .22, "#7d4fc0"), (4.15, .22, "#7d4fc0")):
        ring(p, x, 0, z, r, w, .012, "lak", c, 48)
    for x in (-3.0, 0, 3.0):
        ring(p, x, 0, z, r, .10, .03, "chroom", WHITE, 48)
    # milk that runs down its flanks, and a big strawberry on each side
    for s in (-1, 1):
        a0 = lambda q: PI / 2 - s * q
        x = np.linspace(-3.9, 3.9, 79)
        low = .62 + .34 * np.abs(np.sin(x * 1.45)) ** 2.0 * (1 + .3 * np.sin(x * 3.1))
        P = np.array([[(v, (r + .014) * math.cos(a0(q)), z + (r + .014) * math.sin(a0(q))) for v in x] for q in np.zeros(1)])
        g = np.array([[(v, (r + .014) * math.cos(a0(l * k)), z + (r + .014) * math.sin(a0(l * k))) for v, l in zip(x, low)] for k in np.linspace(0, 1, 8)])
        p.sheet(g, "gloss", "#ff9ec2", None, True, flip=s > 0)
        c = z - .22
        o = np.array([(0, -.62), (.30, -.36), (.50, .02), (.46, .30), (.22, .42), (0, .36), (-.22, .42), (-.46, .30), (-.50, .02), (-.30, -.36)])
        plaat(p, chaikin(o * .95, 2) + [0, c], (), r + .055, s, .08, "gloss", "#e8283a")
        plaat(p, np.array([(0, .30), (.16, .52), (.42, .50), (.26, .34), (.40, .18), (.12, .24), (0, .06), (-.12, .24), (-.40, .18), (-.26, .34), (-.42, .50), (-.16, .52)]) * .9 + [0, c + .06], (), r + .070, s, .03, "gloss", "#3a9a3c")
        for q in ((-.2, .0), (.18, -.06), (0, -.28), (-.05, .1), (.28, .14), (-.3, .16), (.12, -.4), (-.16, -.22)):
            plaat(p, circle(q[0], q[1] + c, .028, 8), (), r + .064, s, .01, "gloss", "#ffe27a")
        for x_ in (-5.2, 5.2):
            p.box(x_ - .5, x_ + .5, s * .62 - .10, s * .62 + .10, H - .1, H + .55, "lak", "#5a3a7a", .02)
    p.cyl((0, 0, z + r - .05), (0, 0, z + r + .22), .36, "lak", "#5a3a7a", 28); p.cyl((0, 0, z + r + .22), (0, 0, z + r + .27), .40, "chroom", WHITE, 28)
    for s in (-1, 1):                                             # the walk on top and a ladder
        p.box(-2.2, 2.2, s * .62 - .16, s * .62 + .16, z + r - .12, z + r - .08, "ijzer", "#d8b43a", .005)
        p.pipe([(-2.2, s * .78, z + r - .1), (-2.2, s * .78, z + r + .5), (2.2, s * .78, z + r + .5), (2.2, s * .78, z + r - .1)], .018, "lak", "#d8b43a", 7)
        for x_ in (-.18, .18):
            p.pipe([(x_ + 1.6, s * 1.42, H - .05), (x_ + 1.6, s * 1.40, z), (x_ + 1.6, s * 1.02, z + 1.0), (x_ + 1.6, s * .80, z + r - .08)], .018, "lak", "#d8b43a", 7)
        for k in np.linspace(0, 1, 9):
            q = np.array([(H - .05, 1.42), (z, 1.40), (z + 1.0, 1.02)])
            zz = H + .1 + (z + .9 - H) * k
            p.cyl((1.42, s * np.interp(zz, q[:, 0], q[:, 1]), zz), (1.78, s * np.interp(zz, q[:, 0], q[:, 1]), zz), .013, "lak", "#d8b43a", 6)
    number(p, 4, -4.9, z, .42, r + .005, "#7d4fc0")


def sand(p, rng):
    wagon(p, "#8a8f2e", 5, False)
    col = "#e8a21c"
    for s in (-1, 1):
        q = Part().plate(rect(-6.6, 6.6, 0, 1.62), (), 0, .05, "lak", col)
        p.put(q, [(0, s * 1.18, H)], R=rotx(-s * .12) @ side(s))
        for x in np.arange(-6.6, 6.7, 1.1):
            p.box(x - .05, x + .05, s * 1.18, s * 1.25, H, H + 1.55, "lak", col, .01, rotx(-s * .12))
        p.box(-6.7, 6.7, s * 1.38 - .06, s * 1.38 + .06, H + 1.58, H + 1.70, "lak", "#c97f10", .02)
    for e in (-1, 1):
        plaat(p, [(-1.18, H), (1.18, H), (1.38, H + 1.64), (-1.38, H + 1.64)], (), 0, e, .06, "lak", col, None, e * 6.62)
        p.box(e * 6.62 - .06, e * 6.62 + .06, -1.4, 1.4, H + 1.58, H + 1.70, "lak", "#c97f10", .02)
    nx, ny = 64, 18
    X, Y = np.meshgrid(np.linspace(-6.55, 6.55, nx), np.linspace(-1.31, 1.31, ny), indexing="ij")
    Z = H + 1.38 + .70 * np.clip(1 - (Y / 1.45) ** 2, 0, 1) * (.72 + .28 * np.sin(X * 1.1 + .6)) * np.clip((6.7 - np.abs(X)) * .8, 0, 1) + rng.normal(0, .010, X.shape)
    p.sheet(np.stack([X, Y, Z], 2), "zand", "#f6d58a", None, True)
    top = lambda x: float(np.interp(x, X[:, 0], Z[:, ny // 2]))
    # a sand castle somebody made on top, with little flags, a bucket and a spade
    c = np.array([1.2, 0, top(1.2) - .10])
    for dx, dy, r, h in ((0, 0, .26, .62), (-.42, .32, .15, .44), (-.42, -.32, .15, .44), (.42, .32, .15, .44), (.42, -.32, .15, .44)):
        p.cyl(c + [dx, dy, 0], c + [dx, dy, h], r * 1.08, "zand", "#f0cb78", 18, r)
        for a in np.arange(6) / 6 * 2 * PI:
            p.box(*(np.array([dx + r * .8 * math.cos(a) - .035, dx + r * .8 * math.cos(a) + .035, dy + r * .8 * math.sin(a) - .035, dy + r * .8 * math.sin(a) + .035, h - .01, h + .08]) + np.repeat(c, 2)), "zand", "#f0cb78", .005)
        p.cyl(c + [dx, dy, h], c + [dx, dy, h + .34], .008, "hout", WOOD, 5)
        p.add("stof", [c + [dx, dy, h + .34], c + [dx, dy, h + .20], c + [dx - .20, dy, h + .27]], [(0, 1, 2), (0, 2, 1)], None, None, ("#e2342c", "#2f8fe0", "#ffd23f", "#42b84f", "#ff7fc0")[int(abs(dx * 7 + dy * 5)) % 5])
    for sx in ((-.42, .42),):
        for y in (-.32, .32):
            p.box(c[0] + sx[0], c[0] + sx[1], c[1] + y - .05, c[1] + y + .05, c[2], c[2] + .30, "zand", "#eac26c", .01)
    b = np.array([-1.3, .35, top(-1.3) - .04])
    turned(p, [(.10, 0), (.15, .26), (.16, .27), (.135, .27), (.09, .02), (.01, .02)], tuple(b), "z", "gloss", "#e2342c", 22)
    p.pipe([b + [.15 * math.cos(t), 0, .26 + .17 * math.sin(t)] for t in np.linspace(0, PI, 11)], .010, "gloss", "#ffffff", 5)
    q = np.array([-1.9, -.2, top(-1.9)])
    p.cyl(q + [0, 0, -.05], q + [.10, .05, .62], .018, "hout", WOOD, 7); p.box(q[0] - .10, q[0] + .02, q[1] - .09, q[1] + .09, q[2] - .22, q[2] + .10, "gloss", "#2f8fe0", .02)
    for x in (-3.6, 0, 3.6):
        p.box(x - .8, x + .8, -.9, .9, .40, H, "lak", "#c97f10", .05)
    number(p, 5, -3.9, H + .80, .40, 1.34, "#8a5a10")


def cow(p, x, y, yaw, col, head=True):
    """A standing cow; her head is a piece of its own (KoeKop) so that it can turn to him."""
    q = Part()
    n, m = 15, 18
    t = np.linspace(0, 1, n)
    a = np.arange(m) / m * 2 * PI
    ry = .34 * np.interp(t, [0, .06, .2, .5, .8, .93, 1], [.35, .78, .95, 1.0, .92, .66, .30])
    rz = .38 * np.interp(t, [0, .06, .2, .5, .8, .93, 1], [.40, .80, .95, 1.04, .98, .80, .42])
    zc = 1.05 + np.interp(t, [0, .5, 1], [.05, -.02, .10])
    P = np.stack([np.repeat((-.80 + 1.55 * t)[:, None], m, 1), ry[:, None] * np.cos(a), zc[:, None] + rz[:, None] * np.sin(a) * np.where(np.sin(a) > 0, .92, 1.0)], -1)
    rng = np.random.default_rng(int(abs(x * 100)) + 3)
    k = rng.uniform(0, 6, 6)
    cx, cy = np.meshgrid((t[1:] + t[:-1]) / 2, (np.arange(m) + .5) / m * 2 * PI, indexing="ij")
    spot = (np.sin(cx * 7 + k[0]) * np.cos(cy + k[1]) + np.sin(cx * 11 + k[2]) * np.cos(2 * cy + k[3]) * .7) > .25
    C = np.where(spot[..., None], rgb(col), rgb("#fbf7ef"))
    q.sheet(P, "stof", C, None, True, closed_v=True, flip=True)
    for sx in (-.58, .52):
        for sy in (-.18, .18):
            q.cyl((sx, sy, .78), (sx, sy, .06), .085, "stof", "#fbf7ef", 10, .055); q.cyl((sx, sy, .08), (sx, sy, 0), .062, "stof", "#3a332c", 10, .07)
    q.ball((-.36, 0, .70), .13, "stof", "#f3a9a8", 12, 8)
    q.pipe([(-.80, 0, 1.22), (-.90, 0, 1.05), (-.88, .03, .62)], .018, "stof", "#fbf7ef", 6); q.ball((-.88, .03, .58), .05, "stof", col, 8, 6)
    q.sweep([(.62, 0, 1.20), (.86, 0, 1.36), (1.02, 0, 1.50)], [(.17 * math.cos(v), .20 * math.sin(v)) for v in np.linspace(0, 2 * PI, 13)[:-1]], "stof", "#fbf7ef", True, up=(0, 1, 0), scale=[1.15, .92, .72])
    p.put(q, [(x, y, H + .08)], yaw)


def cowhead(p, col="#3a2c26"):
    """Her head: it turns round (0,0,0), the top of the neck, and looks along +x."""
    n, m = 11, 16
    t = np.linspace(0, 1, n)
    a = np.arange(m) / m * 2 * PI
    ry = np.interp(t, [0, .10, .35, .62, .82, .95, 1], [.04, .115, .155, .10, .115, .10, .03])
    rz = np.interp(t, [0, .10, .35, .62, .82, .95, 1], [.05, .13, .165, .115, .11, .09, .03])
    zc = np.interp(t, [0, .35, 1], [.05, .04, -.12])
    P = np.stack([np.repeat((-.12 + .60 * t)[:, None], m, 1), ry[:, None] * np.cos(a), zc[:, None] + rz[:, None] * np.sin(a)], -1)
    cx, cy = np.meshgrid((t[1:] + t[:-1]) / 2, (np.arange(m) + .5) / m * 2 * PI, indexing="ij")
    blaze = (np.abs(np.cos(cy)) < .5) & (np.sin(cy) > 0)
    C = np.where((cx > .70)[..., None], rgb("#f3a9a8"), np.where(blaze[..., None], rgb("#fbf7ef"), rgb(col)))
    p.sheet(P, "stof", C, None, True, closed_v=True, flip=True)
    for s in (-1, 1):
        p.ball((.12, s * .135, .10), .034, "gloss", "#14100e", 12, 8); p.ball((.138, s * .155, .115), .010, "gloss", "#ffffff", 6, 4)
        p.put(Part().ball((0, 0, 0), 1., "stof", col, 12, 7), [(-.02, s * .25, .10)], R=rotx(s * -.25), scale=np.array([[.05, .13, .035]]))
        p.pipe([(-.03, s * .09, .19), (-.02, s * .19, .25), (.0, s * .20, .34)], [.022, .018, .008] if False else .017, "hout", "#efe2c4", 7)
        p.ball((.455, s * .045, -.075), .014, "gloss", "#7a3f3f", 7, 5)
    p.pipe([(.40, -.075, -.155), (.44, 0, -.168), (.40, .075, -.155)], .006, "gloss", "#7a3f3f", 5)


def cattle(p):
    """A wooden wagon with open sides: the cows look over the planks."""
    red = "#a8432a"
    wagon(p, "#6b3a22", 6)
    p.box(-6.6, 6.6, -1.28, 1.28, H, H + .06, "zand", "#e9c25a", 0)
    for s in (-1, 1):
        for z0, z1 in ((.02, .30), (.36, .64), (.70, .98)):
            for a, b in ((-6.7, -.95), (.95, 6.7)):
                p.box(a, b, s * 1.34 - .03, s * 1.34 + .03, H + z0, H + z1, "plankhout", red, .012)
        for x in (-6.65, -4.7, -2.8, -.95, .95, 2.8, 4.7, 6.65):
            p.box(x - .06, x + .06, s * 1.38 - .05, s * 1.38 + .05, H - .02, H + 2.42, "plankhout", "#fff1d2", .012)
        for x in (-4.7, 2.8):
            pass
        p.box(-6.7, 6.7, s * 1.34 - .03, s * 1.34 + .03, H + 1.98, H + 2.42, "plankhout", red, .012)
        # the door in the middle: a half door with a white cross
        p.box(-.92, .92, s * 1.40 - .03, s * 1.40 + .03, H + .02, H + 1.0, "plankhout", "#2f7d4a", .012)
        for q in (1, -1):
            plaat(p, np.array([(-.86, .06 if q > 0 else .90), (-.74, .06 if q > 0 else .90), (.86, .96 if q > 0 else .10), (.74, .96 if q > 0 else .10)]) + [0, H], (), 1.445, s, .02, "plankhout", "#fff1d2") if q > 0 else \
                plaat(p, np.array([(.86, .06), (.74, .06), (-.86, .96), (-.74, .96)]) + [0, H], (), 1.446, s, .02, "plankhout", "#fff1d2")
    for e in (-1, 1):
        plaat(p, [(-1.34, H), (1.34, H), (1.34, H + 2.42), (-1.34, H + 2.42)], [rrect(-.9, .9, H + 1.1, H + 1.95, .08)], 0, e, .06, "plankhout", red, None, e * 6.72)
    arc = [(-1.52 + 3.04 * t, H + 2.40 + .34 * math.sin(PI * t) ** .8) for t in np.linspace(0, 1, 17)]
    beam(p, -6.9, 6.9, arc + [(a * .985, b - .05) for a, b in arc[::-1]], "lak", "#d9d2bf")
    rng = np.random.default_rng(6)
    for _ in range(70):                                           # straw hangs out between the planks
        x, s = rng.uniform(-6.5, 6.5), rng.choice([-1, 1])
        z = H + rng.choice([.33, .67, .05])
        p.cyl((x, s * 1.30, z), (x + rng.uniform(-.1, .1), s * rng.uniform(1.40, 1.48), z - rng.uniform(.02, .14)), .006, "zand", "#f0cf6a", 4)
    number(p, 6, 0, H + .52, .42, 1.45, "#2f7d4a")


COWS = [(-5.3, .30, 90.), (-3.6, -.25, -90.), (-2.0, .30, 90.), (2.1, -.25, -90.), (3.8, .30, 90.), (5.4, -.25, -90.)]


def dinowagon(p, rng):
    """A great open crate on wheels, made for a young long-neck who is moving to Dino-eiland."""
    wagon(p, "#4c7a3a", 7)
    for s in (-1, 1):
        for z0, z1 in ((.03, .40), (.46, .84), (.90, 1.28)):
            p.box(-6.6, 6.6, s * 1.34 - .035, s * 1.34 + .035, H + z0, H + z1, "plankhout", "#c98f4a", .015)
        for x in np.arange(-6.5, 6.6, 1.86):
            p.box(x - .09, x + .09, s * 1.40 - .05, s * 1.40 + .05, H - .02, H + 1.40, "plankhout", "#8a5a2c", .015)
            for z in (.2, .65, 1.1):
                p.ball((x, s * 1.45, H + z), .028, "ijzer", IRON, 8, 5)
        # a foot print in green on every other board
        for x in (-3.7, 1.9):
            plaat(p, circle(x, H + .56, .19, 22), (), 1.385, s, .02, "lak", "#2f7d4a")
            for a in (-.6, 0, .6):
                plaat(p, circle(x + .30 * math.sin(a), H + .56 + .32 * math.cos(a), .085, 14), (), 1.385, s, .02, "lak", "#2f7d4a")
    for e in (-1, 1):
        for z0, z1 in ((.03, .40), (.46, .84), (.90, 1.28)):
            p.box(e * 6.6 - .035, e * 6.6 + .035, -1.36, 1.36, H + z0, H + z1, "plankhout", "#c98f4a", .015)
    p.box(-6.5, 6.5, -1.28, 1.28, H, H + .10, "zand", "#e9c25a", 0)
    for _ in range(26):                                           # her lunch: a heap of green twigs at the front
        frond(p, np.array([rng.uniform(4.6, 6.0), rng.uniform(-.8, .8), H + .1 + rng.uniform(0, .45)]), rng.uniform(0, 6.28), rng.uniform(.4, .7), rng.uniform(.1, .4), ("#3f9a3c", "#64b84a", "#2f8a45")[rng.integers(3)], 0, 5)
    # her body, tail and legs; the neck is a piece of its own (DinoNek), it starts at (2.35, 0, H+1.75)
    g1, g2 = "#58b8a6", "#f4e3b0"
    path = np.array([(-5.9, .35, H + .75), (-5.0, .15, H + .62), (-3.9, 0, H + .78), (-2.6, 0, H + 1.05), (-1.4, 0, H + 1.22), (.0, 0, H + 1.28), (1.2, 0, H + 1.30), (2.0, 0, H + 1.55), (2.45, 0, H + 1.82)])
    size = np.array([.05, .13, .26, .52, .86, .98, .84, .50, .33])
    limb(p, path, size, g1, g2, 1.06, 40)
    for x, y in ((-1.5, .62), (-1.5, -.62), (1.05, .58), (1.05, -.58)):
        p.cyl((x, y, H + 1.0), (x, y, H + .10), .30, "stof", g1, 16, .22); p.cyl((x, y, H + .16), (x, y, H + .06), .25, "stof", "#3f9a8a", 16, .27)
        for a in (-.7, 0, .7):
            p.ball((x + .22 * math.cos(a), y + .22 * math.sin(a), H + .12), .05, "stof", "#fff1d2", 8, 5)
    number(p, 7, -.93, H + .66, .46, 1.40, "#2f7d4a")


def limb(p, path, size, col, belly, flat_=1., n=32, spots=True):
    """A smooth body along a path, with a light belly and darker spots on its back."""
    s = np.linspace(0, len(path) - 1, n)
    path = np.stack([np.interp(s, np.arange(len(path)), path[:, k]) for k in range(3)], 1)
    size = np.interp(s, np.arange(len(size)), size)
    for _ in range(3):
        path[1:-1] = (path[:-2] + 2 * path[1:-1] + path[2:]) / 4; size[1:-1] = (size[:-2] + 2 * size[1:-1] + size[2:]) / 4
    d = unit(np.gradient(path, axis=0))
    right = unit(np.cross(np.array([0, 0, 1.0]), d) + 1e-9); up = np.cross(d, right)
    m = 22
    a = np.arange(m) / m * 2 * PI
    P = path[:, None] + size[:, None, None] * (np.cos(a)[None, :, None] * right[:, None] * flat_ + np.sin(a)[None, :, None] * up[:, None])
    ci, cj = np.meshgrid(np.arange(n - 1), (np.arange(m) + .5) / m * 2 * PI, indexing="ij")
    C = np.where((np.sin(cj) < -.55)[..., None], rgb(belly), rgb(col))
    if spots:
        sp = (np.sin(ci * 1.3 + 1) * np.cos(cj * 3 + ci * .7) > .55) & (np.sin(cj) > .2)
        C = np.where(sp[..., None], rgb("#3f9a8a"), C)
    q = Part(); q.sheet(P, "stof", C, None, True, closed_v=True)
    f, = [c for c in q.mats["stof"]]
    V, T = f[0], f[1]
    out = (np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]) * (V[T].mean(1) - path[(T[:, 0] // m)])).sum()
    q = Part(); q.sheet(P, "stof", C, None, True, closed_v=True, flip=out < 0)
    p.merge(q)
    return P


def dinoneck(p):
    """Neck and head of the long-neck: it sways round (0,0,0), where it leaves the body. She looks along +x, 2.6 m up."""
    g1, g2 = "#58b8a6", "#f4e3b0"
    path = np.array([(-.12, 0, -.10), (.25, 0, .35), (.52, 0, .85), (.62, 0, 1.35), (.66, 0, 1.75), (.80, 0, 2.02)])
    limb(p, path, np.array([.36, .29, .23, .19, .175, .17]), g1, g2, 1., 22)
    n, m = 13, 18
    t = np.linspace(0, 1, n); a = np.arange(m) / m * 2 * PI
    ry = np.interp(t, [0, .08, .3, .55, .85, .96, 1], [.05, .16, .225, .17, .175, .12, .03]); rz = np.interp(t, [0, .08, .3, .55, .85, .96, 1], [.05, .16, .22, .15, .13, .09, .02])
    P = np.stack([np.repeat((.58 + .82 * t)[:, None], m, 1), ry[:, None] * np.cos(a), 2.10 - .10 * t[:, None] + rz[:, None] * np.sin(a)], -1)
    cx, cy = np.meshgrid((t[1:] + t[:-1]) / 2, (np.arange(m) + .5) / m * 2 * PI, indexing="ij")
    p.sheet(P, "stof", np.where(((np.sin(cy) < -.45) & (cx > .2))[..., None], rgb(g2), rgb(g1)), None, True, closed_v=True, flip=True)
    for s in (-1, 1):
        p.ball((.88, s * .175, 2.20), .075, "gloss", "#ffffff", 16, 10); p.ball((.905, s * .215, 2.21), .046, "gloss", "#1c1512", 14, 9); p.ball((.925, s * .245, 2.235), .014, "gloss", "#ffffff", 7, 5)
        p.ball((1.36, s * .07, 2.07), .018, "gloss", "#2c6a5f", 7, 5)
        p.pipe([(1.36, s * .10, 1.955), (1.22, s * .165, 1.94), (1.08, s * .175, 1.985)], .010, "gloss", "#2c6a5f", 5)
    for k in range(5):                                            # a soft crest
        p.ball((.62 - .02 * k, 0, 2.26 - k * .26), .075 - .006 * k, "stof", "#ff9f5a", 10, 7)


def rocketwagon(p):
    """A rocket on its way to the rocket base, lying in two cradles."""
    wagon(p, "#3a4a63", 8)
    z = H + 1.28
    for x in (-3.4, 2.4):
        o = np.array([(-1.25, H), (1.25, H), (1.25, z + .1)] + [(1.02 * math.cos(t), z + 1.02 * math.sin(t)) for t in np.linspace(0, -PI, 17)] + [(-1.25, z + .1)])
        plaat(p, o, (), 0, 1, .34, "lak", "#f0c02a", None, x + .17)
    turned(p, [(.55, -5.5), (.80, -5.35), (.98, -5.0), (1.0, -4.6), (1.0, 3.2), (.95, 4.0), (.80, 4.8), (.55, 5.5), (.26, 6.05), (.06, 6.35), (.01, 6.38)], (0, 0, z), "x", "gloss", "#fbfaf6", 44, hard=60)
    for a, b in ((-4.6, -3.9), (2.9, 3.25)):
        turned(p, [(1.006, a), (1.006, b)], (0, 0, z), "x", "gloss", "#e2342c", 44)
    turned(p, [(.955, 4.0), (.806, 4.8), (.556, 5.5), (.266, 6.05), (.066, 6.35), (.012, 6.386)], (0, 0, z), "x", "gloss", "#e2342c", 44, hard=60)
    for k in range(4):                                            # chequers round its waist
        for i in range(12):
            if (i + k) % 2:
                a = np.linspace(i, i + 1, 5) / 12 * 2 * PI
                p.sheet(np.array([[(x, 1.005 * math.cos(t), z + 1.005 * math.sin(t)) for t in a] for x in (-1.2 + k * .32, -.88 + k * .32)]), "gloss", "#1b1d20", None, True, flip=True)
    turned(p, [(.30, -5.5), (.42, -5.7), (.62, -6.25), (.58, -6.25), (.38, -5.7), (.26, -5.5)][::-1], (0, 0, z), "x", "chroom", WHITE, 30)
    for s in (-1, 1):
        for x in (1.2, 2.2):
            q = Part(); turned(q, [(.27, -.02), (.27, .04), (.20, .055), (.20, .02), (.01, .02)], (0, 0, 0), "y", "messing", WHITE, 26, s=1)
            p.put(q, [(x, s * .99, z + .22)], R=(rotx(.22) if s > 0 else rotx(-.22) @ rotz(PI)))
            p.ball((x, s * .985, z + .22), .19, "glow", rgb("#7fd4ff"), 16, 9)
    for a in (PI / 2, PI / 2 + 2.1, PI / 2 - 2.1):                 # fins
        o = np.array([(-5.3, .95), (-3.6, .98), (-4.6, 1.42 if abs(a - PI / 2) < .1 else 1.30), (-5.9, 1.42 if abs(a - PI / 2) < .1 else 1.30)])
        q = Part().plate(o, (), .04, .08, "gloss", "#2f74d0")
        p.put(q, [(0, 0, z)], R=np.array([[1.0, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]))
    for x in (-3.4, 2.4):                                         # straps
        ring(p, x, 0, z, 1.003, .16, .012, "stof", "#ff9a1f", 40)
    number(p, 8, -2.35, z, .50, 1.0, "#2f74d0")


def caboose(p, g, rng):
    """The last one: red, two balconies, a cupola to look over the whole train, flower boxes, a stove that smokes."""
    red, cream = "#b3261f", "#fff1d2"
    wagon(p, "#33261f", 9)
    X, W, zs, zt = 5.2, 1.42, H, H + 2.42
    wins = [(-3.9, -3.0), (-2.4, -1.5), (1.5, 2.4), (3.0, 3.9)]
    zw0, zw1 = H + 1.0, H + 1.95
    for s in (-1, 1):
        hs = [rrect(a, b, zw0, zw1, .08) for a, b in wins]
        plaat(p, rect(-X, X, zs, zt), hs, W, s, .06, "plankhout", red, None)
        q = Part().plate(rect(-X + .06, X - .06, zs, zt), hs, 0, .01, "hout", "#c98f5a"); p.put(q, [(0, s * (W - .07), 0)], R=side(-s))
        for x in np.arange(-X + .15, X, .15):                      # the grooves between its boards
            for z0, z1 in ((zs + .02, zw0 - .08), (zw1 + .08, zt - .02)):
                p.box(x - .006, x + .006, s * W - .002, s * W + .006, z0, z1, "plankhout", "#8a1a15", 0)
        for a, b in wins:
            plaat(p, rrect(a - .08, b + .08, zw0 - .08, zw1 + .08, .10), [rrect(a, b, zw0, zw1, .07)], W + .025, s, .10, "plankhout", cream)
            p.box((a + b) / 2 - .02, (a + b) / 2 + .02, s * W - .03, s * W + .012, zw0, zw1, "plankhout", cream, .004)
            g.quad(((a + b) / 2, s * (W - .02), (zw0 + zw1) / 2), (s * 1., 0, 0), (0, 0, 1), b - a, zw1 - zw0, "glas", (0, 0, 1, 1), rgb("#e4f1ee"))
            curtain(p, a - .03, 1, s * (W - .11), zw0, zw1 + .06, "#f2b42a", s); curtain(p, b + .03, -1, s * (W - .11), zw0, zw1 + .06, "#f2b42a", s)
            p.box(a - .05, b + .05, min(s * (W + .02), s * (W + .20)), max(s * (W + .02), s * (W + .20)), zw0 - .30, zw0 - .10, "plankhout", "#2f7d4a", .012)          # flowers
            for k in range(9):
                q = (rng.uniform(a, b), s * (W + rng.uniform(.06, .16)), zw0 - rng.uniform(-.06, .06))
                p.ball(q, rng.uniform(.045, .07), "leaf", ("#ff5d8f", "#ffd23f", "#ffffff", "#ff7a3a")[rng.integers(4)], 8, 5)
                p.ball((q[0] + .05, q[1], zw0 - .10), .06, "leaf", "#3f9a3c", 7, 5)
        p.box(-X, X, s * W - .01, s * W + .03, zs - .02, zs + .10, "plankhout", cream, .01)
        rivets(p, row((-X + .1, s * (W + .03), zs + .04), (X - .1, s * (W + .03), zs + .04), .5), (0, s, 0), .02, "messing", WHITE)
        # the cupola's sides
        q = [rrect(-.95, -.10, zt + .52, zt + 1.02, .06), rrect(.10, .95, zt + .52, zt + 1.02, .06)]
        plaat(p, rect(-1.15, 1.15, zt + .1, zt + 1.18), q, 1.18, s, .06, "plankhout", red)
        for h in q:
            plaat(p, rrect(h[:, 0].min() - .05, h[:, 0].max() + .05, zt + .47, zt + 1.07, .08), [h], 1.20, s, .09, "plankhout", cream)
            g.quad((h[:, 0].mean(), s * 1.16, zt + .77), (s * 1., 0, 0), (0, 0, 1), .85, .5, "glas", (0, 0, 1, 1), rgb("#e4f1ee"))
    for e in (-1, 1):
        door = np.array([(-.38, zs + .001), (.38, zs + .001), (.38, zs + 1.98), (-.38, zs + 1.98)])
        plaat(p, [(-W, zs), (W, zs), (W, zt), (0, zt + .30), (-W, zt)], [door, rrect(-1.15, -.62, zw0, zw1, .08), rrect(.62, 1.15, zw0, zw1, .08)], 0, e, .06, "plankhout", red, None, e * X)
        plaat(p, rrect(-1.19, -.58, zw0 - .05, zw1 + .05, .1), [rrect(-1.15, -.62, zw0, zw1, .08)], 0, e, .09, "plankhout", cream, None, e * (X + .02)); plaat(p, rrect(.58, 1.19, zw0 - .05, zw1 + .05, .1), [rrect(.62, 1.15, zw0, zw1, .08)], 0, e, .09, "plankhout", cream, None, e * (X + .02))
        b = np.array([-.45, .45])
        for y in b:
            p.box(e * X - .05, e * X + .05, y - .05, y + .05, zs, zs + 2.05, "plankhout", cream, .01)
        p.box(e * X - .05, e * X + .05, -.5, .5, zs + 1.98, zs + 2.08, "plankhout", cream, .01)
        # balcony
        for s in (-1, 1):
            fence(p, (e * (L - .06), s * .42, H), (e * (L - .06), s * (W - .05), H), .95, INK)
            p.cyl((e * (L - .06), s * (W - .05), H), (e * (L - .06), s * (W - .05), zt - .04), .032, "lak", INK, 10)
            turned(p, [(.05, 0), (.085, .02), (.085, .18), (.05, .22)], (e * (L - .02), s * (W + .05), H + 1.55), "z", "messing", WHITE, 14); p.cyl((e * (L - .02), s * (W + .05), H + 1.58), (e * (L - .02), s * (W + .05), H + 1.72), .088, "lamp", rgb("#ff3524"), 14)
            for k in range(3):
                z = H - .20 - k * .22
                p.box(min(e * 5.5, e * 6.5), max(e * 5.5, e * 6.5), min(s * (W - .05), s * (W + .18)), max(s * (W - .05), s * (W + .18)), z - .03, z, "plankhout", WOOD, .008)
        plaat(p, [(-1.18, zt), (1.18, zt), (1.18, zt + 1.18), (-1.18, zt + 1.18)], [rrect(-.95, -.08, zt + .52, zt + 1.02, .06), rrect(.08, .95, zt + .52, zt + 1.02, .06)], 0, e, .06, "plankhout", red, None, e * 1.18)
        for y in (-.515, .515):
            plaat(p, rrect(y - .485, y + .485, zt + .47, zt + 1.07, .08), [rrect(y - .435, y + .435, zt + .52, zt + 1.02, .06)], 0, e, .09, "plankhout", cream, None, e * 1.20)
            g.quad((e * 1.16, y, zt + .77), (0, -e * 1.0, 0), (0, 0, 1), .87, .5, "glas", (0, 0, 1, 1), rgb("#e4f1ee"))
    for x0, x1, w, z, r in ((-L - .1, -1.10, 1.62, zt, .34), (1.10, L + .1, 1.62, zt, .34), (-1.35, 1.35, 1.36, zt + 1.16, .28)):
        arc = [(-w + 2 * w * t, z - .02 + r * math.sin(PI * t) ** .85) for t in np.linspace(0, 1, 21)]
        beam(p, x0, x1, arc + [(a * .985, b - .05) for a, b in arc[::-1]], "lak", "#2f3a33")
        for x in (x0, x1):
            hoop(p, x, arc, .08, .05, "plankhout", cream, -.03)
    c = (2.7, -.6, zt + .18)
    turned(p, [(.10, 0), (.10, .62), (.16, .64), (.16, .70), (.02, .82)], c, "z", "ijzer", IRON, 18); ring_ = None
    p.pipe([(-1.0, 0, zt + 1.46), (1.0, 0, zt + 1.46)], .02, "messing", WHITE, 6)
    turned(p, [(.02, 0), (.05, .02), (.02, .06), (.02, .18), (.05, .20), (.01, .26)], (0, 0, zt + 1.44), "z", "messing", WHITE, 12)
    # inside: a stove, a bed with a quilt, a table with a lantern, two high seats in the cupola
    p.box(-X + .1, X - .1, -W + .1, W - .1, H, H + .02, "stof", "#a8432a", 0)
    turned(p, [(.02, .16), (.24, .18), (.26, .30), (.22, .75), (.24, .82), (.10, .86), (.08, 2.4)], (2.7, -.6, H), "z", "ijzer", IRON, 22); p.cyl((2.93, -.6, H + .45), (2.95, -.6, H + .45), .10, "vuur", rgb("#ff8a1e"), 16)
    p.box(-4.9, -3.0, .55, 1.32, H + .2, H + .5, "hout", WOOD, .02)
    for i in range(6):
        for j in range(3):
            p.box(-4.85 + i * .31, -4.55 + i * .31, .56 + j * .25, .80 + j * .25, H + .48, H + .56, "stof", ("#e2342c", "#fff1d2", "#2f74d0", "#f2b42a")[(i + j * 2) % 4], .02)
    p.ball((-3.2, .95, H + .60), .001, "stof", WHITE, 5, 3); p.box(-3.35, -3.02, .62, 1.25, H + .5, H + .66, "stof", "#ffffff", .06)
    p.box(-2.3, -1.4, .9, 1.35, H + .70, H + .74, "hout", WOOD, .01); p.cyl((-1.85, 1.1, H), (-1.85, 1.1, H + .7), .03, "hout", WOOD, 8)
    p.cyl((-1.85, 1.15, H + .74), (-1.85, 1.15, H + .98), .06, "schijn", rgb("#ffd07a"), 14); turned(p, [(.075, .24), (.03, .32), (.01, .34)], (-1.85, 1.15, H + .74), "z", "messing", WHITE, 14)
    for s in (-1, 1):
        bench(p, .2, s * .75, .6, 1, zt - .55, "#2f7d4a", WOOD, high=1.0, gold=False)
    p.ball((0, 0, zt - .1), .09, "schijn", rgb("#ffd59a"), 12, 8)
    number(p, 9, 0, H + 1.45, .52, W + .01, red)
    for s in (-1, 1):
        sun(p, -4.55, s, W + .01, H + 1.5, .30); sun(p, 4.55, s, W + .01, H + 1.5, .30)


# ================================================================== the engine
def engine(parts):
    """A road diesel: low nose, cab with big windows, a long hood with grilles and fans, walkways with rails, stripes on both ends."""
    p, g = parts["Diesel"], parts["DieselGlas"]
    X = 9.75
    p.box(-9.5, 9.45, -1.40, 1.40, .82, 1.16, "lak", NAVY_, .03)
    for s in (-1, 1):
        p.box(-9.4, 9.35, s * 1.43 - .02, s * 1.43 + .02, 1.02, 1.17, "lak", "#f7c21c", .008)
        for x in np.arange(-9.0, 9.2, .42):
            p.box(x - .16, x + .16, min(s * 1.05, s * 1.38), max(s * 1.05, s * 1.38), 1.16, 1.175, "ijzer", "#565c63", 0)
        # fuel tank and steps
        for x in (-8.95, 8.75):
            for k in range(3):
                p.box(x - .30, x + .30, min(s * 1.12, s * 1.46), max(s * 1.12, s * 1.46), .30 + k * .28, .34 + k * .28, "ijzer", "#f7c21c", .008)
            for d in (-.32, .32):
                p.box(x + d - .015, x + d + .015, min(s * 1.12, s * 1.45), max(s * 1.12, s * 1.45), .28, 1.0, "lak", NAVY_, .004)
        rl = [(-8.45, s * 1.40, 2.15), (3.0, s * 1.40, 2.15)]                    # hand rails on stanchions
        p.pipe(rl, .02, "lak", "#f7f3ea", 8); p.pipe([(a, b, 1.66) for a, b, _ in rl], .014, "lak", "#f7f3ea", 6)
        for x in np.linspace(-8.45, 3.0, 9):
            p.cyl((x, s * 1.40, 1.15), (x, s * 1.40, 2.17), .018, "lak", "#f7f3ea", 7)
    p.cyl((-2.4, 0, .60), (2.4, 0, .60), .56, "ijzer", "#4a5058", 30)
    for s in (-1, 1):
        ring(p, -1.5, 0, .60, .56, .10, .012, "lak", "#f7c21c", 30); ring(p, 1.5, 0, .60, .56, .10, .012, "lak", "#f7c21c", 30)
    # the long hood
    hd = [(.92, 1.16), (.92, 3.10), (.84, 3.32), (.66, 3.46), (.35, 3.54), (0, 3.56)]
    hd = hd + [(-a, b) for a, b in hd[::-1][1:]]
    beam(p, -8.6, 3.2, hd, "lak", ORA)
    for s in (-1, 1):
        p.box(-8.6, 3.2, s * .92 - .004, s * .92 + .008, 1.75, 2.0, "lak", "#f7f3ea", 0); p.box(-8.6, 3.2, s * .92 - .004, s * .92 + .010, 1.66, 1.75, "lak", NAVY_, 0)
        for a, b, z0, z1 in ((-8.2, -6.0, 2.1, 3.05), (-3.6, -2.4, 2.2, 3.0), (-.6, .6, 2.2, 3.0)):
            plaat(p, rrect(a, b, z0, z1, .05), (), .935, s, .02, "ijzer", "#33383e")
            for z in np.arange(z0 + .06, z1 - .03, .065):
                p.box(a + .05, b - .05, s * .935 - .004, s * .935 + .022, z, z + .03, "ijzer", "#777e86", .004)
        for x in np.arange(-5.7, 2.9, .72):                       # doors with latches
            plaat(p, rrect(x + .03, x + .69, 1.22, 1.62, .03), (), .93, s, .012, "lak", ORA); p.box(x + .56, x + .62, s * .93, s * .955, 1.38, 1.46, "chroom", WHITE, .004)
        number_ = write_on(p, NUMBER, (-4.75, s * .935, 2.18), (s, 0, 0), (0, 0, 1), .78, .02, "lak", rgb("#f7f3ea"), FONT)
        sun(p, 1.9, s, .93, 2.55, .42)
        rail(p, [(-8.4, s * .62, 3.58), (3.0, s * .62, 3.58)], .016, (0, 1), (0, 0, -.12), "lak", "#f7f3ea")
    for x in (-7.6, -6.2, -4.0):                                 # fans on the roof
        turned(p, [(.50, -.04), (.54, .10), (.48, .12), (.46, .02), (.02, .02)], (x, 0, 3.54), "z", "ijzer", "#4a5058", 32)
        for t in range(6):
            a = t / 6 * 2 * PI
            p.cyl((x, 0, 3.64), (x + .5 * math.cos(a), .5 * math.sin(a), 3.64), .012, "ijzer", "#8a9096", 5)
    p.box(-1.6, -.6, -.22, .22, 3.50, 3.80, "ijzer", IRON, .04); p.box(-1.5, -.7, -.13, .13, 3.795, 3.81, "kool", "#101010", 0)
    for y in (-.12, 0, .12):                                      # three horns
        q = Part(); turned(q, [(.02, -.25), (.03, .0), (.04, .14), (.08, .25), (.085, .27), (.02, .10)], (0, 0, 0), "x", "messing", WHITE, 16); p.put(q, [(1.6 + abs(y), y, 3.72)])
    p.box(1.5, 1.62, -.16, .16, 3.54, 3.68, "ijzer", IRON, .01)
    # the cab: whole width, big windows all round
    c0, c1, W, zt = 3.2, 6.35, 1.44, 3.42
    for s in (-1, 1):
        hs = [rrect(3.45, 4.45, 2.20, 3.08, .10), rrect(4.62, 5.30, 2.20, 3.08, .10)]
        plaat(p, rect(c0, c1, 1.16, zt), hs, W, s, .06, "lak", ORA, "#e6e2d6")
        plaat(p, rect(c0, c1, 1.66, 1.75), (), W + .006, s, .01, "lak", NAVY_); plaat(p, rect(c0, c1, 1.75, 2.0), (), W + .005, s, .01, "lak", "#f7f3ea")
        for h in hs:
            a, b = h[:, 0].min(), h[:, 0].max()
            plaat(p, rrect(a - .05, b + .05, 2.15, 3.13, .13), [h], W + .012, s, .09, "gloss", INK)
            g.quad(((a + b) / 2, s * (W - .02), 2.64), (s * 1., 0, 0), (0, 0, 1), b - a, .88, "glas", (0, 0, 1, 1), rgb("#d4e4ea"))
        plaat(p, rrect(5.42, 6.18, 1.22, 3.20, .08), [rrect(5.55, 6.05, 2.25, 3.05, .08)], W + .012, s, .08, "lak", ORA)                     # its door
        plaat(p, rrect(5.42, 6.18, 1.22, 3.20, .08), [rrect(5.445, 6.155, 1.245, 3.175, .07)], W + .018, s, .02, "gloss", INK)
        g.quad((5.80, s * (W - .02), 2.65), (s * 1., 0, 0), (0, 0, 1), .5, .8, "glas", (0, 0, 1, 1), rgb("#d4e4ea"))
        rail(p, [(5.34, s * (W + .07), 1.3), (5.34, s * (W + .07), 2.7)], .017, (0, 1), (0, -s * .08, 0)); rail(p, [(6.26, s * (W + .07), 1.3), (6.26, s * (W + .07), 2.7)], .017, (0, 1), (0, -s * .08, 0))
        p.pipe([(3.6, s * (W + .02), 2.05), (3.6, s * (W + .16), 2.08), (4.3, s * (W + .16), 2.08), (4.3, s * (W + .02), 2.05)], .03, "stof", INK, 7)              # arm rest
        p.box(5.98, 6.06, min(s * (W + .05), s * (W + .30)), max(s * (W + .05), s * (W + .30)), 2.45, 2.95, "gloss", INK, .02)                                  # mirror
    arc = [(-1.54, zt - .02), (-1.50, zt + .10), (-1.15, zt + .26), (-.6, zt + .34), (0, zt + .36), (.6, zt + .34), (1.15, zt + .26), (1.50, zt + .10), (1.54, zt - .02)]
    beam(p, c0 - .06, c1 + .28, arc, "lak", NAVY_)
    fr = [rrect(-1.32, -.05, 2.18, 3.22, .14), rrect(.05, 1.32, 2.18, 3.22, .14)]
    plaat(p, [(-W, 1.16), (W, 1.16), (W, zt), (-W, zt)], fr, 0, 1, .06, "lak", ORA, "#e6e2d6", c1)
    for f in fr:
        a, b = f[:, 0].min(), f[:, 0].max()
        plaat(p, rrect(a - .045, b + .045, 2.135, 3.265, .17), [f], 0, 1, .09, "gloss", INK, None, c1 + .012)
        g.quad((c1 - .02, (a + b) / 2, 2.70), (0, -1.0, 0), (0, 0, 1), b - a, 1.04, "glas", (0, 0, 1, 1), rgb("#d4e4ea"))
        p.pipe([(c1 + .03, (a + b) / 2 + .46, 2.14), (c1 + .04, (a + b) / 2 - .44, 2.215)], .012, "ijzer", INK, 5)
    plaat(p, [(-W + .05, 1.16), (W - .05, 1.16), (W - .05, zt), (-W + .05, zt)], [rrect(-.36, .36, 1.2, 3.0, .05)], 0, 1, .05, "lak", "#e6e2d6", None, c0 + .06)
    p.box(c0, c1, -W + .05, W - .05, 1.16, 1.22, "stof", "#39536f", 0)
    p.box(c0, c1, -W + .05, W - .05, zt - .04, zt - .02, "lak", "#f2efe6", 0)
    k = Part(); desk(k, 0, 0, None, "#33383e", ORA, "#d8dcde", "#20385e"); p.put(k, [(5.36, .0, .04)], scale=np.array([[.80, 1.10, 1.0]]))
    # the low nose with its stripes and a face
    ns = [(1.05, 1.16), (1.05, 2.02), (.92, 2.14), (-.92, 2.14), (-1.05, 2.02), (-1.05, 1.16)]
    beam(p, c1, 8.85, ns, "lak", ORA)
    stripes(p, 8.86, 1, 1.05, 1.18, 2.02)
    for s in (-1, 1):
        plaat(p, rect(c1, 8.85, 1.66, 1.75), (), 1.056, s, .01, "lak", NAVY_); plaat(p, rect(c1, 8.85, 1.75, 2.0), (), 1.055, s, .01, "lak", "#f7f3ea")
        for z, r in ((1.72, .15),):
            turned(p, [(r + .05, 0), (r + .05, .05), (r + .01, .06)], (8.86, s * .62, z), "x", "chroom", WHITE, 26); turned(p, [(r + .01, .04), (r * .6, .065), (.01, .075)], (8.86, s * .62, z), "x", "lamp", rgb("#fff6dc"), 22)
        p.box(9.42, 9.46, s * .95 - .10, s * .95 + .10, .92, 1.08, "lamp", rgb("#ffb52e"), .02)
        rail(p, [(8.95, s * .30, 2.16), (9.38, s * .30, 2.12), (9.38, s * 1.25, 2.12), (9.38, s * 1.25, 1.16)], .018, (), None, "lak", "#f7f3ea"); p.cyl((9.38, s * .30, 1.16), (9.38, s * .30, 2.12), .018, "lak", "#f7f3ea", 7)
    turned(p, [(.17, -.16), (.20, -.1), (.20, .08), (.17, .10)], (c1 + .26, 0, zt + .14), "x", "chroom", WHITE, 26); turned(p, [(.17, .08), (.10, .11), (.01, .12)], (c1 + .26, 0, zt + .14), "x", "lamp", rgb("#fff6dc"), 22)
    p.box(c1 + .05, c1 + .2, -.2, .2, zt - .02, zt + .30, "lak", NAVY_, .02)
    # both ends: beams with stripes, a plough, buffers, coupling
    for e in (-1, 1):
        p.box(e * 9.45, e * 9.60, -1.42, 1.42, .55, 1.17, "lak", "#f7c21c", .02)
        stripes(p, e * 9.605, e, 1.40, .57, 1.15)
        for y in (-.90, .90):
            turned(p, [(.15, 0), (.10, .05), (.09, .14), (.20, .15), (.20, .18), (.01, .20)], (e * 9.6, y, 1.02), "x", "ijzer", IRON, 22, s=e)
        p.box(min(e * 9.6, e * 10.05), max(e * 9.6, e * 10.05), -.09, .09, .74, .94, "ijzer", IRON, .03)
        q = Part().plate([(-1.35, .18), (1.35, .18), (1.35, .55), (-1.35, .55)], (), .03, .06, "lak", IRON)
        p.put(q, [(e * 9.62, 0, 0)], R=(FRONT if e > 0 else BACK))
        for x in (6.9,):
            pass
    plaat(p, [(a, b) for a, b in hd], (), 0, -1, .03, "lak", ORA, None, -8.6); stripes(p, -8.62, -1, .90, 1.2, 1.9)
    for y in (-.4, .4):
        turned(p, [(.13, 0), (.13, .05), (.01, .07)], (-8.62, y, 2.6), "x", "lamp", rgb("#ff3524"), 18, s=-1)
    for x in (-7.25, 7.25):
        bogie(p, x, .50, 2.6, "#4a5058", "#f7c21c")
    grime(p, ("lak",), .5, 1.6, .7)


def stripes(p, x, s, hw, z0, z1, a="#1b1d20", b="#f7c21c"):
    """Slanting stripes on an end wall."""
    plaat(p, rect(-hw, hw, z0, z1), (), 0, s, .004, "lak", b, None, x)
    h = z1 - z0
    for sg in (-1, 1):
        y = 0.
        while y < hw:
            q = np.array([(y, z0), (y + .16, z0), (y + .16 + h * .7, z1), (y + h * .7, z1)])
            q[:, 0] = np.clip(q[:, 0], 0, hw)
            # a slanted stripe cut off at the edge
            o = clip_right([(y, z0), (y + .16, z0), (y + .16 + h * .7, z1), (y + h * .7, z1)], hw)
            if len(o) > 2:
                plaat(p, np.array(o) * [sg, 1], (), 0, s, .004, "lak", a, None, x + s * .004)
            y += .34


def clip_right(o, hw):
    r = []
    for (a, b), (c, d) in zip(o, o[1:] + o[:1]):
        if a <= hw:
            r.append((a, b))
        if (a <= hw) != (c <= hw):
            t = (hw - a) / (c - a)
            r.append((hw, b + (d - b) * t))
    return r


def make(parts, seats):
    rng = np.random.default_rng(12)
    engine(parts)
    containers(parts["GContainer"]); logs(parts["GHout"], rng); carcarrier(parts["GAuto"]); tank(parts["GTank"]); sand(parts["GZand"], rng)
    cattle(parts["GKoe"])
    for i, (x, y, a) in enumerate(COWS):
        cow(parts["GKoe"], x, y, math.radians(a) * .62, ("#3a2c26", "#8a4a24")[i % 2])
    cowhead(parts["KoeKop"]); dinowagon(parts["GDino"], rng); dinoneck(parts["DinoNek"]); rocketwagon(parts["GRaket"])
    caboose(parts["GRemwagen"], parts["GRemwagenGlas"], rng)
    axle(parts["GWiel"], WHEEL, "wheel", n=9, hub=.11, rim=.07, col="#4a3a2e")
    seats["COWS"] = heads()


def heads():
    """Where the heads of the cows go: (x, y, z, yaw)."""
    r = []
    for x, y, a in COWS:
        q = math.radians(a) * .62
        r.append((x + math.cos(q) * 1.02, y + math.sin(q) * 1.02, H + .08 + 1.52, q))
    return r


def views(parts, out):
    def w(name, x=0.):
        return [(parts[name], (x, 0, 0))] + [(parts["GWiel"], (x + e * BOG + d, 0, WHEEL)) for e in (-1, 1) for d in (-.95, .95)]
    bw = [(parts["GWiel"], (e * 7.25 + d, 0, .5)) for e in (-1, 1) for d in (-1.3, 1.3)]
    look_at(scene([(parts["Diesel"], (0, 0, 0)), (parts["DieselGlas"], (0, 0, 0))] + bw), {"die_a": ((18, 8.0, 3.2), (4.5, 0, 1.9), 48), "die_b": ((-15, 7, 8.5), (0, 0, 2.2), 55), "die_c": ((5.20, 0.45, 2.70), (15.2, .45, 1.30), 88)}, out, ground=-.2)
    look_at(scene(w("GContainer", 0) + w("GHout", -15) + w("GAuto", -30)), {"goed_a": ((9, 13.0, 5.5), (-6, 0, 1.6), 62), "goed_b": ((-16, 12.0, 6.5), (-23, 0, 1.6), 75)}, out, ground=-.2)
    look_at(scene(w("GTank", 0) + w("GZand", -15)), {"goed_c": ((8, 11.0, 6.0), (-6, 0, 1.9), 62)}, out, ground=-.2)
    k = [(parts["KoeKop"], (x, y, z), a) for x, y, z, a in heads()]
    look_at(scene(w("GKoe", 0) + k + w("GDino", -15) + [(parts["DinoNek"], (-15 + 2.35, 0, H + 1.75))]), {"goed_d": ((5, 10.0, 4.0), (-5, 0, 2.0), 66), "goed_e": ((2.5, 6.0, 3.0), (.5, 0, 2.2), 60), "goed_f": ((-8, 7, 5.5), (-14, 0, 2.6), 60)}, out, ground=-.2)
    look_at(scene(w("GRaket", 0) + w("GRemwagen", -15) + [(parts["GRemwagenGlas"], (-15, 0, 0))]), {"goed_g": ((8, 10.0, 5.0), (-4, 0, 1.9), 62), "goed_h": ((-26, 8, 5.5), (-14, 0, 2.2), 50)}, out, ground=-.2)
