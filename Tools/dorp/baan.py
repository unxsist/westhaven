"""The village behind the pits: homes of the racing teams with a terrace on the roof, a tent full of tyres, a place where he changes the wheels of a racing car
himself, a kiosk like a helmet, a cup as high as a house, a chip stall. For the great circuit and for the kart track."""
from basis import *
from land import vel
from goudhuis import kruk, glas_, fles, kist

TEAMS = (("#d8322b", "#fff3e0", "#8f1d18", "ROOD"), ("#2466b8", "#ffd23a", "#163f78", "BLAUW"), ("#f2b52a", "#20262c", "#b87f10", "GEEL"))
GRIJS, DONKER, WIT = "#b9c3c8", "#2a3036", "#f4f4ee"


def schil(p, mat, R, col, keep, om):
    """A round skin (rows from below, closed around) with holes: smooth normals of the whole, colour per cell."""
    n, k = R.shape[:2]
    i, j = [v.ravel() for v in np.meshgrid(np.arange(n - 1), np.arange(k), indexing="ij")]
    a, b, c, d = i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j
    T, P = np.concatenate([np.column_stack([a, b, c]), np.column_stack([a, c, d])]), R.reshape(-1, 3)
    if om:
        T = T[:, [0, 2, 1]]
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    N = np.zeros_like(P)
    for q in range(3):
        np.add.at(N, T[:, q], fn)
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
    w = np.tile(keep.ravel(), 2) & (np.linalg.norm(fn, axis=1) > 1e-9)
    C = np.tile(col.reshape(-1, 4), (2, 1))[w] if np.ndim(col) == 3 else col
    p.add(mat, P, T[w], N[T[w]], None, C)


def hoekig(p, mat, R, col, om, dicht=True):
    """As vel, but every face flat: for sheet metal with corners."""
    n, k = R.shape[:2]
    i, j = [v.ravel() for v in np.meshgrid(np.arange(n - 1), np.arange(k if dicht else k - 1), indexing="ij")]
    a, b, c, d = i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j
    T, P = np.concatenate([np.column_stack([a, b, c]), np.column_stack([a, c, d])]), R.reshape(-1, 3)
    if om:
        T = T[:, [0, 2, 1]]
    T = T[np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) > 1e-9]
    p.add(mat, P, T, None, None, rgb(col) if isinstance(col, str) else col)


def band(p, x, y, z, kleur="#ffd23a", r=.33, b=.30, plat=True, velg="#c8d0d4", tilt=0., yaw=0.):
    """A racing tyre with its rim: flat on the ground (z: its underside), or on its tread (axis along x)."""
    q = Part()
    q.lathe([(r * .56, -b / 2), (r * .86, -b / 2), (r * .97, -b * .40), (r, -b * .22), (r, b * .22), (r * .97, b * .40), (r * .86, b / 2), (r * .56, b / 2)], "rubber", "#1b1d20", 26)
    q.lathe([(r * .66, b / 2 + .002), (r * .80, b / 2 + .002)][::-1], "gloss", kleur, 26), q.lathe([(r * .66, -b / 2 - .002), (r * .80, -b / 2 - .002)], "gloss", kleur, 26)
    q.lathe([(r * .57, -b * .46), (r * .57, b * .46)][::-1], "steel", velg, 22), q.lathe([(0, b * .20), (r * .20, b * .20), (r * .20, b * .30), (0, b * .30)], "steel", velg, 12)
    for k in range(7):
        t = 2 * PI * k / 7
        q.sweep([(r * .15 * math.cos(t), r * .15 * math.sin(t), b * .22), (r * .57 * math.cos(t), r * .57 * math.sin(t), b * .34)], rect(-.022, .022, -.012, .012), "steel", velg, up=(0, 0, 1))
    if plat:
        p.put(q, [(x, y, z + b / 2)], yaw)
    else:
        p.put(q, [(x, y, z + r)], 0, R=rotz(yaw) @ np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]))


def parasol(p, x, y, z, col, col2, h=2.3, r=1.25):
    p.cyl((x, y, z), (x, y, z + h), .028, "paint", WIT, 8), p.lathe([(0, 0), (.24, 0), (.24, .05), (.06, .09)][::-1][::-1], "concrete", "#b8b4aa", 14, (x, y, z))
    n = 8
    for k in range(n):
        a, b = 2 * PI * k / n, 2 * PI * (k + 1) / n
        K = np.array([[(x + u * r * math.cos(t), y + u * r * math.sin(t), z + h + .10 - .36 * u - .05 * math.sin(PI * (t - a) / (b - a)) * u) for t in np.linspace(a, b, 5)] for u in np.linspace(0.02, 1, 4)])
        for om in (False, True):
            vel(p, "fabric", K, rgb(col if k % 2 else col2), None, om=om)


def tafeltje(p, x, y, z, col, rng):
    p.cyl((x, y, z), (x, y, z + .70), .035, "steel", GRIJS, 8), p.lathe([(0, .70), (.38, .70), (.38, .735), (0, .735)], "gloss", col, 20, (x, y, z)), p.lathe([(0, 0), (.22, 0), (.20, .03), (0, .035)], "steel", GRIJS, 14, (x, y, z))
    for k in range(2):
        t = rng.uniform(0, 6.28)
        glas_(p, x + .2 * math.cos(t + k * PI), y + .2 * math.sin(t + k * PI), z + .735, rng, True)


GLIJ = ((-5.1, -.36, 3.42), (-5.9, -.36, 3.42), (-6.9, -.25, 3.05), (-7.9, .30, 2.50), (-8.45, 1.35, 1.92), (-8.5, 2.6, 1.32), (-8.5, 3.9, .72), (-8.5, 4.9, .40), (-8.5, 5.9, .30))      # also in IslandDorpPlek.inl


def teamhuis(nr):
    """A home on wheels of a racing team: open bar below, lounge above, a terrace on the roof he can climb to."""
    kl, licht, diep_, woord = TEAMS[nr]
    w, d, z0, h = 11.6, 7.2, .32, 2.9
    g = Huis("Teamhuis%d" % nr, w + 1.2, d + 2.6, 4001 + nr)
    p, rng = g.p, g.rng
    # the deck with a step all along the front, wheels behind a skirt
    p.box(-w / 2, w / 2, -d, 0, .10, z0, "steel", GRIJS, .02), planken(p, -w / 2 + .05, w / 2 - .05, -d + .05, 1.55, z0 + .03, rng, "x", .18, "#a88a66", .05), p.box(-w / 2, w / 2, 0, 1.55, .12, z0 - .03, "paint", DONKER, .01)
    p.box(-w / 2, w / 2, 1.55, 1.95, .0, .17, "steel", "#8a949a", .02), g.doos(-w / 2, w / 2, 1.55, 1.95, .17, 0, True), g.doos(-w / 2, w / 2, -d, 1.55, z0 + .03, 0, True)
    p.box(-w / 2 + .1, w / 2 - .1, 1.53, 1.56, z0 - .06, z0 - .03, "lamp", rgb("#ffe2a0"), 0)
    t = z0 + h
    # walls: closed at the back and the sides, a window in each side; the front is open between four slender posts
    for s in (-1, 1):
        p.box(s * w / 2 - .08, s * w / 2 + .08, -d, -4.6, z0, t, "gloss", kl, .02), p.box(s * w / 2 - .08, s * w / 2 + .08, -1.1, 0, z0, t, "gloss", kl, .02), p.box(s * w / 2 - .08, s * w / 2 + .08, -4.6, -1.1, z0, z0 + .7, "gloss", kl, .02), p.box(s * w / 2 - .08, s * w / 2 + .08, -4.6, -1.1, t - .45, t, "gloss", kl, .02)
        p.box(s * w / 2 - .015, s * w / 2 + .015, -4.6, -1.1, z0 + .7, t - .45, "darkglass", "#22303a", 0)
        g.doos(s * w / 2 - .1, s * w / 2 + .1, -d, 0, t)
    p.box(-w / 2, w / 2, -d - .08, -d + .08, z0, t, "gloss", kl, .02), g.doos(-w / 2, w / 2, -d - .1, -d + .1, t)
    p.box(-w / 2 + .08, w / 2 - .08, -d + .08, -d + .12, z0, t, "paint", WIT, 0)
    for x in (-w / 2 + .12, -w / 6, w / 6, w / 2 - .12):
        p.box(x - .07, x + .07, -.16, 0, z0, t, "gloss", licht, .02), g.doos(x - .08, x + .08, -.17, .01, t)
    # the bar with stools, a wall of screens, a sofa of tyres
    p.box(-4.6, .2, -5.6, -5.0, z0, z0 + 1.02, "gloss", diep_, .03), p.box(-4.75, .35, -5.7, -4.85, z0 + 1.02, z0 + 1.09, "gloss", licht, .02), g.doos(-4.7, .3, -5.7, -4.9, z0 + 1.09), p.box(-4.6, .2, -4.99, -4.97, z0 + .12, z0 + .2, "lamp", rgb("#ffe2a0"), 0)
    for k in range(5):
        kruk(p, -4.2 + k * .95, -4.4, z0 + .03, .72)
    for k in range(9):
        (fles if k % 2 else lambda a, b, c, e, r: glas_(a, b, c, e, r, True))(p, -4.4 + k * .5, -5.4, z0 + 1.09, rng)
    for k in range(3):                                       # screens with a track, a car, a flag
        x = -3.9 + k * 1.6
        p.box(x - .66, x + .66, -d + .12, -d + .18, z0 + 1.55, z0 + 2.4, "darkglass", "#14181c", .02), p.box(x - .6, x + .6, -d + .18, -d + .185, z0 + 1.61, z0 + 2.34, "glowpaint", rgb(("#4fae5a", "#58b4e8", "#e8e4d8")[k], .55), 0)
        q = Part()
        if k == 0:
            q.pipe([(.42 * math.cos(u) + .10 * math.cos(2 * u), 0, .20 * math.sin(u) + .08 * math.sin(3 * u)) for u in np.linspace(0, 2 * PI, 40)], .028, "glowpaint", rgb("#30363c", .5), 5)
        elif k == 1:
            q.box(-.34, .34, 0, .01, -.12, .0, "glowpaint", rgb(kl, .9), 0), q.box(-.14, .10, 0, .01, .0, .11, "glowpaint", rgb(kl, .9), 0), [q.cyl((s, 0, -.13), (s, .015, -.13), .085, "glowpaint", rgb("#20242a", .5), 12) for s in (-.2, .2)]
        else:
            for i in range(6):
                for j in range(4):
                    if (i + j) % 2:
                        q.box(-.45 + i * .15, -.30 + i * .15, 0, .01, -.28 + j * .14, -.14 + j * .14, "glowpaint", rgb("#20242a", .5), 0)
        p.put(q, [(x, -d + .19, z0 + 1.97)])
    for k in range(4):
        band(p, 2.2 + k * .84, -5.9, z0 + .03, kl, .40, .34), band(p, 2.2 + k * .84, -5.9, z0 + .37, licht, .40, .10)
    p.box(1.7, 5.1, -6.7, -6.35, z0 + .1, z0 + 1.0, "fabric", kl, .08), g.doos(1.7, 5.1, -6.7, -5.5, z0 + .47)
    tafeltje(p, 3.4, -4.6, z0 + .03, licht, rng), g.lamp(-2.2, -4.2, t - .5, 380, "#ffe6c0", .3), g.lamp(3.2, -4.2, t - .5, 320, "#ffe6c0", .3)
    for x in (-4.2, -1.6, 1., 3.6):
        for y in (-2., -5.):
            p.lathe([(0, 0), (.14, 0)][::-1][::-1], "lamp", rgb("#fff0d0"), 12, (x, y, t - .012)) if False else p.cyl((x, y, t - .03), (x, y, t - .005), .13, "lamp", rgb("#fff0d0"), 12)
    # the floor above, a rim with a stripe and the name of the colour
    p.box(-w / 2 - .12, w / 2 + .12, -d - .12, .9, t, t + .16, "gloss", WIT, .03), p.box(-w / 2 - .14, w / 2 + .14, .88, .96, t - .10, t + .62, "gloss", kl, .03), p.box(-w / 2 - .14, w / 2 + .14, .955, .975, t + .50, t + .56, "gloss", licht, 0)
    g.doos(-w / 2 - .1, w / 2 + .1, -d - .1, .9, t + .16, t - .1, True)
    q = Part()
    schrijf(q, "TEAM " + woord, 4.6, .42, licht if nr != 2 else DONKER)
    p.put(q, [(-3.1, .955, t - .01)])
    for k in range(12):                                      # a chequered corner
        i, j = k % 6, k // 6
        p.box(2.9 + i * .3, 3.2 + i * .3, .955, .975, t - .02 + j * .24, t + .22 + j * .24, "gloss", (WIT, DONKER)[(i + j) % 2], 0)
    # the lounge: a round glass box on half the roof
    X0, X1, Y0, Y1, z1 = -w / 2 + .3, -.6, -d + .3, -1.6, t + .16
    o = rond([(X0, Y0), (X1, Y0), (X1, Y1), (X0, Y1)], .9, None, 6)
    p.wall(o, z1, z1 + .55, "gloss", kl), p.wall(o, z1 + .55, z1 + 2.1, "darkglass", "#22303a"), p.wall(o, z1 + 2.1, z1 + 2.5, "gloss", kl)
    m = np.array([(X0 + X1) / 2, (Y0 + Y1) / 2])
    p.prism([tuple(m + (np.array(v) - m) * 1.05) for v in o], z1 + 2.5, z1 + 2.66, "gloss", WIT)
    g.doos(X0, X1, Y0, Y1, z1 + 2.66, z1 - .1)          # only on the roof: the bar is under it
    for x in np.linspace(X0 + 1., X1 - 1., 3):
        p.box(x - .03, x + .03, Y1 - .01, Y1 + .03, z1 + .55, z1 + 2.1, "gloss", WIT, 0)
    for k in range(3):                                       # flags on its roof
        x = X0 + .8 + k * 1.7
        p.cyl((x, m[1], z1 + 2.6), (x, m[1], z1 + 4.9), .025, "paint", WIT, 7), p.ball((x, m[1], z1 + 4.92), .05, "gloss", GOLD, 8, 6)
        K = np.array([[(x + .03 + u * 1.05, m[1] + .10 * math.sin(u * 5.5 + k) * u, z1 + 4.85 - v * .68 - .06 * u) for u in np.linspace(0, 1, 9)] for v in np.linspace(0, 1, 3)])
        for om in (False, True):
            vel(p, "fabric", K, rgb((kl, licht, diep_)[k]), None, om=om)
    # the terrace: planks, a glass rail, parasols
    planken(p, -.5, w / 2 - .05, -d + .05, .8, t + .20, rng, "y", .18, "#a88a66", .05)
    for a, b, langs_ in ((-w / 2, w / 2, 0), (-d, .8, 1), (.9, w / 2, 2)):
        if langs_ == 0:
            glashek(p, a, b, .74, .78, t + .20), g.doos(a, b, .70, .80, t + 1.25, t)
        elif langs_ == 2:
            glashek(p, a - 1.4, b, -d + .02, -d + .06, t + .20), g.doos(a - 1.4, b, -d, -d + .1, t + 1.25, t)
    q = Part()
    glashek(q, -d, -1.4, -.02, .02, 0), p.put(q, [(w / 2 - .06, 0, t + .20)], PI / 2), g.doos(w / 2 - .1, w / 2, -d, -1.4, t + 1.25, t)
    for x, y in ((1.3, -1.6), (3.6, -3.4), (1.6, -5.3)):
        parasol(p, x, y, t + .20, kl, licht if nr != 2 else WIT), tafeltje(p, x + .55, y + .1, t + .20, licht, rng)
    # the stairs along the right side, up from the front
    p.box(w / 2 + .10, w / 2 + 1.10, .56, 1.02, 0, .29, "steel", GRIJS, .01), g.doos(w / 2 + .1, w / 2 + 1.1, .56, 1.02, .29, 0, True)       # one lower one: the ground lies below the deck
    n = 13
    for k in range(n):
        z, y = z0 + (t + .2 - z0) * (k + 1) / n, 1.2 - k * .30
        if k < n:
            p.box(w / 2 + .10, w / 2 + 1.10, y - 1.0 - .17 + .2, y - 1.0 + .17 + .2, z - .05, z, "steel", GRIJS, .01), g.doos(w / 2 + .1, w / 2 + 1.1, y - .97, y - .63, z, 0 if k < 4 else z - .3, True)
    ye = 1.2 - (n - 1) * .30 - .8
    p.box(w / 2 - .1, w / 2 + 1.10, ye - 1.15, ye - .15, t + .12, t + .20, "steel", GRIJS, .01), g.doos(w / 2 - .1, w / 2 + 1.1, ye - 1.15, ye - .15, t + .20, t, True)
    for x in (w / 2 + .12, w / 2 + 1.08):
        p.sweep([(x, .5, z0 + .05), (x, ye, t + .08)], rect(-.03, .03, -.10, .10), "steel", "#8a949a", up=(1, 0, 0))
    p.pipe([(w / 2 + 1.08, .5, z0 + 1.0), (w / 2 + 1.08, ye, t + 1.05), (w / 2 + 1.08, ye - 1.15, t + 1.2), (w / 2 + .1, ye - 1.15, t + 1.2)], .03, "gloss", licht, 8)
    for k in range(5):
        u = k / 4
        y, z = .5 + (ye - .5) * u, z0 + .05 + (t + .03 - z0) * u
        p.cyl((w / 2 + 1.08, y, z), (w / 2 + 1.08, y, z + .97), .022, "gloss", licht, 7)
    g.doos(w / 2 + 1.06, w / 2 + 1.14, ye - 1.15, .5, t + 1.2, t - .1), g.doos(w / 2, w / 2 + 1.1, ye - 1.2, ye - 1.12, t + 1.2, t - .1)
    # a slide from the terrace, around the corner and down to the street
    L = np.array(curve([(a * w / 2 / 5.8, b, c) for a, b, c in GLIJ], 40))
    p.sweep(L, [(.46, .34), (.40, .34), (.36, .08), (.24, .0), (-.24, .0), (-.36, .08), (-.40, .34), (-.46, .34), (-.42, .03), (-.27, -.06), (.27, -.06), (.42, .03)], "gloss", licht if nr != 2 else ROOD, up=(0, 0, 1))
    for s in (-1, 1):
        T_ = np.gradient(L, axis=0)
        z_ = np.column_stack([T_[:, 1], -T_[:, 0], 0 * T_[:, 0]])
        z_ /= np.linalg.norm(z_, axis=1)[:, None]
        p.pipe(L + z_ * s * .43 + [0, 0, .36], .045, "gloss", kl, 8)
    for i in (10, 17, 25):
        x, y, z = L[i]
        p.cyl((x, y, 0), (x, y, z - .07), .05, "steel", GRIJS, 9), g.doos(x - .1, x + .1, y - .1, y + .1, z - .1), p.cyl((x, y, 0), (x, y, .03), .16, "steel", GRIJS, 12)
    K = L[-1]
    p.box(K[0] - .75, K[0] + .75, K[1] - .4, K[1] + 1.5, .02, .09, "rubber", "#2f7dd2", .03)
    q = Part()
    glashek(q, -1.45, -.95, -.02, .02, 0), glashek(q, .22, .8, -.02, .02, 0), p.put(q, [(-w / 2 + .06, 0, t + .20)], PI / 2), g.doos(-w / 2, -w / 2 + .1, -1.45, -.95, t + 1.25, t), g.doos(-w / 2, -w / 2 + .1, .22, .8, t + 1.25, t)
    g.plek.update(Bar=(-2.2, -4.3, z0 + .03), Glij=(-w / 2, -.35, t + .2))
    return g.klaar()


def schrijf(q, tekst, breed, hoog, col, dik=.05, mat="gloss"):
    """Letters against y = 0, from x 0 to `breed`, z 0 to `hoog`, as large as fits."""
    V, _ = lettering(tekst, 1., .1, None, "CENTER", 1., 2)
    lo, hi = V[:, :2].min(0), V[:, :2].max(0)
    s = min(breed / (hi[0] - lo[0]), hoog / (hi[1] - lo[1]))
    write_on(q, tekst, (breed / 2, 0, hoog / 2 - s * (lo[1] + hi[1]) / 2), RIGHT, UP, s, dik, mat, col)


def teamhuis0():
    return teamhuis(0)


def teamhuis1():
    return teamhuis(1)


def teamhuis2():
    return teamhuis(2)


def k2(i, j, n):
    """Sectors of a round tent: white and colour by turns, seen from the top."""
    return int((math.atan2(j - n / 2 + .01, i - n / 2 + .013) / PI + 1) * 6) % 2


def bandentent():
    """A white tent with coloured points and racks full of tyres, a barrow, a compressor."""
    w, d, h = 9., 6., 2.7
    g = Huis("Bandentent", w + .6, d + .6, 4010)
    p, rng = g.p, g.rng
    for x in (-w / 2, 0, w / 2):
        for y in (-d, 0):
            p.cyl((x, y, 0), (x, y, h), .045, "paint", WIT, 10), p.lathe([(0, 0), (.16, 0), (.16, .03), (.05, .06)], "steel", GRIJS, 12, (x, y, 0)), g.doos(x - .06, x + .06, y - .06, y + .06, h)
    for k in range(2):                                       # two pointed roofs of cloth
        x0 = -w / 2 + k * w / 2
        n = 14
        K = np.zeros((n + 1, n + 1, 3))
        for i, u in enumerate(np.linspace(0, 1, n + 1)):
            for j, v in enumerate(np.linspace(0, 1, n + 1)):
                a, b = abs(2 * u - 1), abs(2 * v - 1)
                r = max(a, b)
                K[i, j] = (x0 + u * w / 2, -d + v * d, h + 1.5 * (1 - r) ** 1.7 - .10 * math.sin(PI * min(1., (1 - min(a, b)))) * (r > .97))
        C = np.zeros((n + 1, n + 1, 4))
        for i in range(n + 1):
            for j in range(n + 1):
                C[i, j] = rgb((WIT, (ROOD, "#2466b8")[k])[k2(i, j, n)])
        vel(p, "fabric", K, C, None, om=False), vel(p, "fabric", K - [0, 0, .03], rgb("#e8e4da"), None, om=True)
        m = (x0 + w / 4, -d / 2)
        p.cyl((*m, h + 1.4), (*m, h + 2.0), .025, "paint", WIT, 7), p.ball((*m, h + 2.05), .08, "gloss", GOLD, 9, 7)
    for a, b in (((-w / 2, 0), (w / 2, 0)), ((w / 2, 0), (w / 2, -d)), ((-w / 2, -d), (-w / 2, 0)), ((w / 2, -d), (-w / 2, -d))):       # a scalloped edge
        a, b = np.array(a), np.array(b)
        L = np.linalg.norm(b - a)
        n = int(L / .5)
        for k in range(n):
            c0, c1 = a + (b - a) * k / n, a + (b - a) * (k + 1) / n
            K = np.array([[(*(c0 + (c1 - c0) * u), h - v * .30 * (.55 + .45 * math.sin(PI * u))) for u in np.linspace(0, 1, 6)] for v in (0, 1)])
            for om in (False, True):
                vel(p, "fabric", K, rgb((ROOD, WIT)[k % 2]), None, om=om)
    kl = (ROOD, "#ffd23a", "#f4f4ee", "#35a24a")
    for r_ in range(2):                                     # racks at the back, three high
        x = -2.3 + r_ * 4.6
        for zz in (.25, 1.05, 1.85):
            for y in (-d + .55, -d + .95):
                p.pipe([(x - 1.9, y, zz), (x + 1.9, y, zz)], .025, "steel", "#4a5a66", 7)
            for k in range(9):
                band(p, x - 1.72 + k * .43, -d + .75, zz - .02, kl[(k // 3 + r_ + int(zz)) % 4], .34, .34, False)
        for e in (-1.95, 1.95):
            for y in (-d + .5, -d + 1.):
                p.cyl((x + e, y, 0), (x + e, y, 2.5), .03, "steel", "#4a5a66", 8)
        g.doos(x - 2., x + 2., -d + .3, -d + 1.15, 2.5)
    for k in range(5):                                      # piles in front
        x, y = (-3.9, -3.4, 3.2, 3.9, 3.5)[k], (-1.1, -1.7, -1.0, -1.4, -2.1)[k]
        for i in range(2 + k % 3):
            band(p, x + rng.uniform(-.03, .03), y + rng.uniform(-.03, .03), i * .305, kl[(k + i) % 4], .34, .30)
        g.doos(x - .33, x + .33, y - .33, y + .33, .305 * (2 + k % 3), 0, True)
    p.box(-.7, .7, -2.9, -2.2, .25, .9, "gloss", ROOD, .05), p.box(-.72, .72, -2.92, -2.18, .9, .95, "steel", GRIJS, .01), g.doos(-.7, .7, -2.9, -2.2, .95)      # a red chest of tools
    for k in range(4):
        p.box(-.6, .6, -2.19, -2.17, .32 + k * .14, .42 + k * .14, "gloss", "#a82420", .01), p.box(-.2, .2, -2.175, -2.15, .36 + k * .14, .38 + k * .14, "steel", GRIJS, 0)
    for x in (-.55, .55):
        for y in (-2.8, -2.3):
            p.cyl((x - .03, y, .12), (x + .03, y, .12), .12, "rubber", "#1b1d20", 12)
    g.lamp(-2.2, -2.6, 2.6, 320, "#ffe6c0", .3), g.lamp(2.2, -2.6, 2.6, 320, "#ffe6c0", .3), hanglamp(p, -2.2, -2.6, 2.6, 3.85, ROOD), hanglamp(p, 2.2, -2.6, 2.6, 3.85, "#2466b8")
    return g.klaar()


WIELEN = ((-.82, 1.55), (.82, 1.55), (-.84, -1.50), (.84, -1.50))          # x across, y along (nose towards +y), from the middle of the car


def wisselplaats():
    """Where he changes wheels: a box painted on the ground, a yellow racing car on jacks, four guns on their hoses, a traffic light."""
    g = Huis("Wisselplaats", 9.2, 8.4, 4020)
    p, rng = g.p, g.rng
    c = (0., -4.0)
    p.box(-4.4, 4.4, -8., 0, -.04, .035, "concrete", "#5a6066", .01)
    for a, b, e, f in ((-4.3, 4.3, -.22, -.08), (-4.3, 4.3, -7.92, -7.78), (-4.3, -4.16, -7.9, -.1), (4.16, 4.3, -7.9, -.1)):
        p.box(a, b, e, f, .03, .041, "gloss", "#ffd23a", 0)
    for x, y in WIELEN:
        s = 1 if x > 0 else -1
        p.box(x + s * .45 - .5, x + s * .45 + .5, c[1] + y - .42, c[1] + y + .42, .03, .042, "gloss", WIT, 0), p.box(x + s * .45 - .42, x + s * .45 + .42, c[1] + y - .34, c[1] + y + .34, .034, .044, "concrete", "#5a6066", 0)
    # the car, 4.7 m, its belly .32 above the ground: a racing car as he draws one
    geel, zw, bl = "#f2c12a", "#20262c", "#2466b8"
    q = Part()
    romp = [(2.35, .10, .30, .36), (1.9, .18, .29, .44), (1.2, .25, .28, .56), (.45, .36, .27, .72), (-.1, .62, .27, .70), (-.7, .66, .27, .74), (-1.4, .46, .28, .78), (-2.0, .26, .30, .62), (-2.25, .20, .34, .52)]
    K, n = [], 20
    for y, b, z0, z1 in romp:
        K.append([(b * np.sign(math.cos(t)) * abs(math.cos(t)) ** .62, y, (z0 + z1) / 2 + (z1 - z0) / 2 * np.sign(math.sin(t)) * abs(math.sin(t)) ** .62) for t in np.linspace(0, 2 * PI, n, endpoint=False)])
    K = np.array(K)
    vel(q, "gloss", K, rgb(geel), None, dicht=True, om=False)
    for e, r in ((0, True), (-1, False)):
        m = K[e].mean(0)
        vel(q, "gloss", np.stack([K[e], np.repeat(m[None], n, 0)]), rgb(geel), None, dicht=True, om=r)
    q.box(-.95, .95, 2.12, 2.52, .22, .26, "gloss", bl, .01), [q.box(s * .95 - .02, s * .95 + .02, 2.05, 2.56, .20, .42, "gloss", zw, .01) for s in (-1, 1)], q.box(-.8, .8, 2.2, 2.42, .33, .36, "gloss", geel, .01)
    q.box(-.62, .62, -2.35, -2.02, .98, 1.02, "gloss", bl, .01), q.box(-.62, .62, -2.42, -2.10, .82, .85, "gloss", geel, .01), [q.box(s * .62 - .015, s * .62 + .015, -2.45, -1.98, .52, 1.06, "gloss", zw, .01) for s in (-1, 1)]
    q.box(-.60, .60, -1.9, 1.0, .20, .26, "rubber", zw, .01)
    L = np.array([[(b * math.cos(t), y, z + h * math.sin(t)) for t in np.linspace(0, PI, 9)] for y, b, z, h in ((-.38, .10, .70, .44), (-.7, .17, .70, .44), (-1.2, .13, .74, .24), (-1.8, .05, .66, .10))])
    vel(q, "gloss", L, rgb(geel), None, om=True), q.ball((0, -.40, 1.0), .085, "rubber", zw, 10, 8)
    q.lathe([(0, .0), (.30, .0), (.32, .07), (.29, .10), (.25, .06), (0, .02)], "rubber", zw, 18, (0, .10, .70)), q.pipe([(.16 * math.cos(t), .52, .80 + .09 * math.sin(t)) for t in np.linspace(0, 2 * PI, 14)], .018, "rubber", zw, 6)
    q.pipe([(-.30, .1, .74), (-.24, .35, .98), (0, .55, 1.04), (.24, .35, .98), (.30, .1, .74)], .028, "gloss", zw, 7), q.pipe([(0, .55, 1.04), (0, .78, .72)], .024, "gloss", zw, 7)
    for s in (-1, 1):
        for y in (1.55, -1.50):
            q.pipe([(s * .20, y - .18, .42), (s * .62, y, .37)], .02, "rubber", zw, 6), q.pipe([(s * .20, y + .18, .52), (s * .62, y, .40)], .02, "rubber", zw, 6), q.cyl((s * .58, y, .37), (s * .70, y, .37), .10, "steel", GRIJS, 14)
        q.box(s * .38, s * .72, -.1, .35, .36, .60, "darkglass", "#14181c", .03) if s > 0 else q.box(-.72, -.38, -.1, .35, .36, .60, "darkglass", "#14181c", .03)
    r7 = Part()
    r7.box(-.18, .18, 0, .01, -.15, .15, "gloss", WIT, 0), r7.sweep([(-.09, .015, .09), (.09, .015, .09), (-.03, .015, -.11)], rect(-.022, .022, -.006, .006), "gloss", zw, up=(0, 1, 0))
    q.put(r7, [(0, 1.62, .47)], PI, R=rotx(-PI / 2 + .24))
    p.put(q, [(c[0], c[1], .10)])
    for y in (2.45, -2.45):                                 # the jacks at nose and tail
        s = 1 if y > 0 else -1
        p.box(-.22, .22, c[1] + y - .09, c[1] + y + .09, .30, .36, "gloss", ROOD, .02), p.pipe([(0, c[1] + y, .32), (0, c[1] + y + s * .5, .10), (0, c[1] + y + s * 1.05, .95)], .03, "gloss", ROOD, 8), p.pipe([(-.22, c[1] + y + s * 1.05, .95), (.22, c[1] + y + s * 1.05, .95)], .028, "rubber", zw, 8)
        for e in (-1, 1):
            p.cyl((e * .16, c[1] + y + s * .45, .10), (e * .21, c[1] + y + s * .45, .10), .09, "rubber", zw, 12)
    # a portal over it with the hoses and the lamps
    for x in (-3.6, 3.6):
        p.box(x - .10, x + .10, c[1] - .10, c[1] + .10, 0, 3.6, "gloss", bl, .02), p.box(x - .3, x + .3, c[1] - .3, c[1] + .3, 0, .08, "steel", GRIJS, .01), g.doos(x - .12, x + .12, c[1] - .12, c[1] + .12, 3.6)
    p.box(-3.8, 3.8, c[1] - .12, c[1] + .12, 3.5, 3.8, "gloss", bl, .03), p.box(-1.0, 1.0, c[1] + .1, c[1] + .22, 3.35, 3.95, "rubber", "#15191e", .04)
    t = Part()
    schrijf(t, "WIELEN", 2.3, .24, "#ffd23a"), p.put(t, [(1.15, c[1] + .125, 3.53)]), p.put(t, [(-3.45, c[1] + .125, 3.53)])
    for x, y in WIELEN:
        s = 1 if x > 0 else -1
        a = (s * 2.4, c[1], 3.5)
        b = (s * 1.75, c[1] + y, 1.0)
        p.pipe(curve([a, (s * 2.5, c[1] + y * .4, 2.6), (s * 2.2, c[1] + y * .8, 1.5), b], 10), .018, "rubber", ROOD, 6)
        p.cyl((b[0] + s * .14, b[1], b[2] - .02), (b[0] - s * .16, b[1], b[2] - .02), .055, "gloss", "#ffd23a", 12), p.cyl((b[0] - s * .16, b[1], b[2] - .02), (b[0] - s * .24, b[1], b[2] - .02), .03, "steel", GRIJS, 10), p.box(b[0] - .025, b[0] + .06, b[1] - .025, b[1] + .025, b[2] - .24, b[2] - .02, "rubber", zw, .01)
    for k in range(4):                                      # new wheels ready against the back, old ones go there too
        band(p, -3.6 + k * .42, -7.45, .035, "#35a24a", .36, .36, False)
    g.doos(-4., -2., -7.8, -7.1, .75), g.doos(-.7, .7, c[1] - 2.3, c[1] + 2.35, 1.05), g.doos(-1.0, 1.0, c[1] + 2.0, c[1] + 2.6, .5)
    for k, (x, y) in enumerate(WIELEN):
        g.plek["Wiel%d" % k] = (x, c[1] + y, .47)
    g.plek["Lampen"] = (0, c[1] + .24, 3.65)
    g.lamp(0, c[1], 3.3, 420, "#fff0d8", .3)
    return g.klaar()


def wiel():
    """The loose wheels of that car: axis along x, centre in the origin. Old ones are grey with dust, new ones have a green ring."""
    a, b, c = Part(), Part(), Part()
    q = Part()
    band(q, 0, 0, -.36, "#35a24a", .36, .36, False, "#e8ecee"), a.put(q, [(0, 0, 0)])
    q = Part()
    band(q, 0, 0, -.36, "#a89a86", .355, .36, False, "#8a8478"), b.put(q, [(0, 0, 0)])
    d = Part()
    c.ball((0, 0, 0), .16, "lamp", rgb("#ff3020"), 14, 9), d.ball((0, 0, 0), .17, "lamp", rgb("#38ff5a"), 14, 9)
    return {"Wielnieuw": a, "Wieloud": b, "Wissellamprood": c, "Wissellampgroen": d}


def frietzak():
    """A bag of chips for in his hand, 20 cm."""
    q, rng = Part(), random.Random(11) if "random" in globals() else np.random.default_rng(11)
    V = np.array([[(b * math.cos(t), b * .8 * math.sin(t), z) for t in np.linspace(0, 2 * PI, 20, endpoint=False)] for z, b in ((-.10, .03), (-.03, .062), (.05, .09))])
    vel(q, "gloss", V, np.array([[rgb((ROOD, WIT)[(j // 2) % 2]) for j in range(20)] for _ in range(3)]), None, dicht=True, om=False)
    for k in range(26):
        t, r = rng.uniform(0, 6.28), rng.uniform(0, .07)
        a = np.array([r * math.cos(t), r * .8 * math.sin(t), .01])
        q.sweep([tuple(a), tuple(a + [r * .5 * math.cos(t), r * .4 * math.sin(t), rng.uniform(.08, .16)])], rect(-.009, .009, -.009, .009), "paint", tone("#ffd23a", rng.uniform(.9, 1.06)), up=(1, 0, 0))
    return {"Frietzak": q}


def helmkiosk():
    """A racing helmet as big as a house with a counter in its visor: caps, flags, lemonade."""
    g = Huis("Helmkiosk", 8., 8., 4030)
    p, rng = g.p, g.rng
    c, R = (0., -3.4), 3.1
    kl, st = "#d8322b", WIT
    n, m = 48, 26
    open_ = lambda t, z: z > 1.0 and z < 2.75 and abs((t - PI / 2 + PI) % (2 * PI) - PI) < .92       # the visor looks to +y
    def pt(i, j, k=1.):
        t, u = 2 * PI * i / n, j / m
        z = .12 + 4.6 * u
        f = math.sqrt(max(0., 1 - max(0., (u - .42) / .58) ** 2.3)) * (1 - .10 * max(0., (.30 - u) / .30))
        y = 1.0 + .16 * max(0., math.sin(t)) * (1 - abs(2 * min(1., u / .45) - 1)) - .02
        return (c[0] + R * k * f * math.cos(t) * .94, c[1] + R * k * f * math.sin(t) * y, z)
    keep, col = np.ones((m, n), bool), np.zeros((m, n, 4))
    for i in range(n):
        for j in range(m):
            t, z = 2 * PI * (i + .5) / n, .12 + 4.6 * (j + .5) / m
            keep[j, i] = not open_(t, z)
            streep = abs(math.cos(t)) < .16 and z > 2.8 or abs(math.cos(t)) < .22 and math.sin(t) < 0
            col[j, i] = rgb("#ffd23a" if streep else (st if 2.75 < z < 3.05 or .85 < z < 1.0 else kl))
    for kk in (1., .955):
        schil(p, "gloss" if kk == 1. else "paint", np.array([[pt(i, j, kk) for i in range(n)] for j in range(m + 1)]), col if kk == 1. else rgb("#f0e6d2"), keep, kk != 1.)
    # the visor, half open: a dark band that stands up over the counter
    V = np.array([[(c[0] + R * 1.03 * math.cos(t) * .94, c[1] + R * 1.03 * math.sin(t) * 1.13 + .30 * v, 2.72 + .75 * v) for t in np.linspace(PI / 2 - .98, PI / 2 + .98, 18)] for v in np.linspace(0, 1, 4)])
    vel(p, "darkglass", V, rgb("#1a2a38"), None, om=False), vel(p, "darkglass", V - [0, .03, 0], rgb("#1a2a38"), None, om=True)
    for s in (-1, 1):
        p.cyl((s * 2.72, c[1] + .5, 2.7), (s * 3.05, c[1] + .5, 2.7), .30, "steel", GRIJS, 18)
    # the counter with its goods
    top = [(c[0] + R * 1.06 * math.cos(t) * .94, c[1] + R * 1.08 * math.sin(t) * 1.10) for t in np.linspace(PI / 2 - .95, PI / 2 + .95, 16)]
    bin_ = [(c[0] + R * .80 * math.cos(t) * .94, c[1] + R * .80 * math.sin(t)) for t in np.linspace(PI / 2 + .95, PI / 2 - .95, 16)]
    p.prism(top + bin_, .98, 1.06, "gloss", "#ffd23a")
    p.box(-1.85, 1.85, c[1] - 2.1, c[1] - 1.9, .14, 2.6, "wood", "#c89a5c", .02)
    for k in range(3):
        for i in range(6):
            x, z = -1.5 + i * .6, .75 + k * .68
            kc = (ROOD, "#2466b8", "#ffd23a", "#35a24a")[(i + k) % 4]
            p.box(-1.8, 1.8, c[1] - 1.92, c[1] - 1.62, z - .05, z - .02, "wood", "#8a6440", 0) if i == 0 else None
            p.lathe([(.0, .20), (.09, .185), (.15, .12), (.165, .02), (.16, .0)][::-1], "fabric", kc, 14, (x, c[1] - 1.76, z)), p.box(x - .12, x + .12, c[1] - 1.62, c[1] - 1.44, z + .005, z + .025, "fabric", kc, .008)
    for k in range(5):
        t = PI / 2 + (-.7, -.35, 0, .35, .7)[k]
        x, y = c[0] + R * .93 * math.cos(t) * .94, c[1] + R * .93 * math.sin(t) * 1.06
        glas_(p, x, y, 1.06, rng, True) if k % 2 else p.lathe([(.10, 0), (.12, .16), (.125, .16), (.105, .0)][::-1], "gloss", ROOD, 14, (x, y, 1.06))
    for s in (-1, 1):                                       # chequered flags at both sides
        x = s * 3.4
        p.cyl((x, -.6, 0), (x, -.6, 3.9), .035, "paint", WIT, 8), p.ball((x, -.6, 3.95), .07, "gloss", GOLD, 9, 7), g.doos(x - .06, x + .06, -.66, -.54, 3.)
        for i in range(6):
            for j in range(5):
                K = np.array([[(x + s * (.04 + (i + a) * .21), -.6 + .09 * math.sin((i + a) * 1.1) * (i + a) / 6, 3.8 - (j + b) * .19 - .02 * (i + a)) for a in (0, 1)] for b in (0, 1)])
                for om in (False, True):
                    p.sheet(K, "fabric", (WIT, "#20262c")[(i + j) % 2], None, True, flip=om)
    g.doos(-R * .94, R * .94, c[1] - R * .55, c[1] + R * .55, 4.4), g.doos(-R * .6, R * .6, c[1] - R, c[1] + R, 4.4), g.doos(-R * .8, R * .8, c[1] - R * .8, c[1] + R * .85, 4.4)
    g.plek["Bar"] = (0, c[1] + R + .75, .0)
    g.lamp(0, c[1] + 1.4, 2.6, 420, "#ffe6c0", .35), hanglamp(p, 0, c[1] + 1.4, 2.6, 4.46, "#ffd23a")
    return g.klaar()


def reuzenbokaal():
    """A golden cup of five metres on steps with a chequered ring: the middle of the square."""
    g = Huis("Reuzenbokaal", 6., 6., 4040)
    p, rng = g.p, g.rng
    c = (0., -3.)
    p.lathe([(2.6, 0), (2.6, .18), (2.2, .18), (2.2, .38), (1.75, .38)], "stone", "#c8c2b4", 48, (*c, 0)), p.lathe([(1.75, .38), (0, .38)], "stone", "#d8d2c4", 48, (*c, 0))
    n = 24
    for k in range(n):
        for j in range(2):
            t0, t1 = 2 * PI * k / n, 2 * PI * (k + 1) / n
            K = np.array([[(c[0] + 1.32 * math.cos(t), c[1] + 1.32 * math.sin(t), .38 + (j + v) * .32) for t in np.linspace(t0, t1, 3)] for v in (0, 1)])
            vel(p, "gloss", K, rgb((WIT, "#20262c")[(k + j) % 2]), None, om=False)
    p.lathe([(1.32, 1.02), (1.42, 1.02), (1.42, 1.12), (.95, 1.16), (.55, 1.30), (.30, 1.62), (.24, 1.95), (.36, 2.10), (.36, 2.20), (.24, 2.34), (.40, 2.60), (.95, 2.95), (1.34, 3.5), (1.50, 4.2), (1.56, 4.95), (1.66, 5.02), (1.66, 5.10), (1.50, 5.10), (1.42, 4.95), (1.34, 4.2), (1.18, 3.55), (.8, 3.1), (0, 2.9)], "gloss", GOLD, 48, (*c, 0))
    for s in (-1, 1):
        p.pipe(curve([(c[0] + s * 1.50, c[1], 4.75), (c[0] + s * 2.25, c[1], 4.85), (c[0] + s * 2.35, c[1], 4.0), (c[0] + s * 1.75, c[1], 3.35), (c[0] + s * 1.12, c[1], 3.22)], 14), .11, "gloss", GOLD, 10)
    q = Part()
    q.lathe([(0, 0), (.62, 0), (.62, .05), (0, .05)], "gloss", ROOD, 32), q.lathe([(.50, .05), (.56, .05), (.56, .07), (.50, .07)], "gloss", GOLD, 32)
    s5 = np.array([((.40 if k % 2 == 0 else .17) * math.cos(PI / 2 + k * PI / 5), (.40 if k % 2 == 0 else .17) * math.sin(PI / 2 + k * PI / 5)) for k in range(10)])
    q.prism([tuple(v) for v in s5], .05, .09, "gloss", "#ffe27a")
    p.put(q, [(c[0], c[1] + 1.46, 4.05)], 0, R=rotx(-PI / 2 - .17))
    for k in range(4):                                      # flower beds between the steps
        t = PI / 4 + k * PI / 2
        for i in range(16):
            a, r = t + rng.uniform(-.38, .38), rng.uniform(1.85, 2.15)
            x, y = c[0] + r * math.cos(a), c[1] + r * math.sin(a)
            p.cyl((x, y, .38), (x, y, .56), .008, "leaf", "#3f7a2c", 4), p.ball((x, y, .60), .055, "leaf", (ROOD, "#ffd23a", WIT)[i % 3], 7, 5)
    for r, z in ((2.6, .18), (2.2, .38)):
        g.doos(-r, r, c[1] - r * .42, c[1] + r * .42, z, 0, True), g.doos(-r * .42, r * .42, c[1] - r, c[1] + r, z, 0, True), g.doos(-r * .74, r * .74, c[1] - r * .74, c[1] + r * .74, z, 0, True)
    g.doos(-1.3, 1.3, c[1] - .55, c[1] + .55, 5.), g.doos(-.55, .55, c[1] - 1.3, c[1] + 1.3, 5.), g.doos(-1., 1., c[1] - 1., c[1] + 1., 5.)
    g.plek.update(Bokaal=(c[0], c[1] + 2.0, .38), Top=(c[0], c[1], 5.1))
    g.lamp(1.9, c[1] + 1.9, .7, 520, "#ffe2a0", .3), g.lamp(-1.9, c[1] + 1.9, .7, 520, "#ffe2a0", .3)
    return g.klaar()


def frietkraam():
    """A chip stall on wheels under a striped awning, a bag of chips as high as a man on its roof."""
    w, d = 5.2, 2.6
    g = Huis("Frietkraam", w + .8, d + 2., 4050)
    p, rng = g.p, g.rng
    gl = "#ffd23a"
    p.box(-w / 2, w / 2, -d, 0, .35, 1.15, "gloss", ROOD, .06), p.box(-w / 2, w / 2, -d, -d + .08, 1.15, 2.75, "gloss", ROOD, .02), p.box(-w / 2, w / 2, -d - .02, .02, 2.75, 3.0, "gloss", WIT, .06)
    for s in (-1, 1):
        p.box(s * w / 2 - .05, s * w / 2 + .05, -d, 0, 1.15, 2.75, "gloss", ROOD, .02), band(p, s * 1.5, .02, .0, WIT, .30, .18, False, yaw=PI / 2), p.box(s * w / 2 - .09, s * w / 2 + .09, -.12, .03, 1.15, 2.75, "gloss", WIT, .02)
    p.box(-w / 2 - .05, w / 2 + .05, -.15, .38, 1.12, 1.18, "steel", GRIJS, .01), p.box(-w / 2 + .1, w / 2 - .1, -d + .08, -d + .12, 1.2, 2.7, "paint", CREME, 0)
    p.box(-2.0, .4, -1.7, -1.0, 1.15, 1.28, "steel", GRIJS, .01)
    for k in range(3):                                      # pans full of chips
        x = -1.6 + k * .8
        p.box(x - .3, x + .3, -1.62, -1.08, 1.28, 1.31, "steel", "#8a949a", .01)
        for i in range(26):
            a = rng.uniform(0, 3.14)
            m = np.array([x + rng.uniform(-.22, .22), -1.35 + rng.uniform(-.2, .2), 1.33 + rng.uniform(0, .10)])
            v = np.array([math.cos(a), math.sin(a), rng.uniform(-.3, .3)]) * .06
            p.sweep([tuple(m - v), tuple(m + v)], rect(-.012, .012, -.012, .012), "paint", tone(gl, rng.uniform(.88, 1.05)), up=(0, 0, 1))
    for k, col in enumerate((ROOD, gl, WIT)):                # sauces with pumps
        p.lathe([(0, 0), (.09, 0), (.09, .24), (.03, .28), (.03, .34), (0, .34)], "gloss", col, 14, (1.1 + k * .32, .12, 1.18)), p.pipe([(1.1 + k * .32, .12, 1.52), (1.1 + k * .32, .12, 1.58), (1.1 + k * .32, .24, 1.56)], .014, "steel", GRIJS, 6)
    n = 13                                                 # the awning
    for k in range(n):
        x0, x1 = -w / 2 - .1 + (w + .2) * k / n, -w / 2 - .1 + (w + .2) * (k + 1) / n
        K = np.array([[(x, y, z) for x in np.linspace(x0, x1, 4)] for y, z in ((.0, 2.92), (.8, 2.72), (1.55, 2.42))] + [[(x, 1.56, 2.42 - .22 * (.5 + .5 * math.sin(PI * (x - x0) / (x1 - x0)))) for x in np.linspace(x0, x1, 4)]])
        for om in (False, True):
            vel(p, "fabric", K, rgb((ROOD, WIT)[k % 2]), None, om=om)
    for s in (-1, 1):
        p.pipe([(s * (w / 2 + .05), .02, 2.2), (s * (w / 2 + .05), 1.5, 2.42)], .02, "steel", GRIJS, 7)
    q = Part()                                             # the bag
    vlak_ = np.array([[(b * math.cos(t), b * .8 * math.sin(t), z) for t in np.linspace(0, 2 * PI, 24, endpoint=False)] for z, b in ((0, .16), (.5, .36), (1.05, .56))])
    vel(q, "gloss", vlak_, np.array([[rgb((ROOD, WIT)[(j // 2) % 2]) for j in range(24)] for _ in range(3)]), None, dicht=True, om=False)
    for k in range(34):
        t, r = rng.uniform(0, 6.28), rng.uniform(0, .42)
        a = np.array([r * math.cos(t), r * .8 * math.sin(t), .85])
        b = a + [r * .5 * math.cos(t), r * .4 * math.sin(t), rng.uniform(.45, .85)]
        q.sweep([tuple(a), tuple(b)], rect(-.055, .055, -.055, .055), "gloss", tone(gl, rng.uniform(.9, 1.06)), up=(1, 0, 0))
    p.put(q, [(-1.2, -1.3, 2.98)], 0, 1.1)
    t = Part()
    schrijf(t, "FRIET", 1.9, .40, ROOD), p.put(t, [(-.2, .03, 2.68 + .0)]) if False else p.box(.1, 2.3, -.2, -.1, 3.0, 3.6, "gloss", gl, .03)
    p.put(t, [(.25, -.09, 3.1)])
    g.doos(-w / 2 - .05, w / 2 + .05, -d, .38, 1.18), g.doos(-w / 2 - .05, w / 2 + .05, -d, 0, 4.2, 1.18)
    g.plek.update(Friet=(0, 1.2, 0), Damp0=(-1.2, -1.3, 1.6))
    g.lamp(0, -.6, 2.6, 380, "#ffe6c0", .3)
    return g.klaar()


def rennerswagen(nr):
    """The lorry that brings a team's cars: a long box in its colour, a round cab, one side awning of steel open."""
    kl, licht, diep_, woord = TEAMS[nr]
    g = Huis("Renwagen%d" % nr, 14., 3.4, 4060 + nr)         # its side is the front
    p, rng = g.p, g.rng
    z0, z1, d = .95, 3.9, 2.6
    p.box(-6.6, 3.6, -d, 0, z0, z1, "gloss", kl, .09), g.doos(-6.6, 3.6, -d, 0, z1)
    p.box(-6.6, 3.6, -d + .1, -.1, .62, z0 + .02, "steel", DONKER, .02), p.box(-6.5, 3.5, -.02, .012, z0 + .10, z0 + .42, "gloss", licht, 0), p.box(-6.5, 3.5, -d - .012, -d + .02, z0 + .10, z0 + .42, "gloss", licht, 0)
    q = Part()
    schrijf(q, "TEAM " + woord, 5.6, .95, licht if nr != 2 else DONKER, .03), p.put(q, [(-6.0, .0, 2.1)]), p.put(q, [(-.4, -d, 2.1)], PI)
    for s in (0, 1):
        for i in range(8):
            for j in range(4):
                x, z = .75 + i * .34 + j * .08, 1.75 + j * .34
                y0, y1 = ((-.02, .014), (-d - .014, -d + .02))[s]
                p.box(x, x + .34, y0, y1, z, z + .34, "gloss", (WIT, DONKER)[(i + j) % 2], 0)
    # the cab: rounded, with a large window and a sleeping place above
    o = [(3.75, .62), (6.35, .62), (6.45, .9), (6.42, 1.75), (6.18, 2.75), (5.75, 3.35), (5.2, 3.62), (3.75, 3.70)]
    for a, b, y, th in ((-d + .04, -.04, 0, 0),):
        n = len(o)
        S = np.array([[(x, yy, z) for x, z in o] for yy in (-d + .06, -.06)])
        hoekig(p, "gloss", S, kl, True)
        for yy, om in ((-d + .06, True), (-.06, False)):
            m_ = np.array([(4.9, yy, 2.0)] * n)
            hoekig(p, "gloss", np.stack([np.array([(x, yy, z) for x, z in o]), m_]), kl, not om)
    p.sheet(np.array([[(6.43 + .02, y, 1.80), (6.20 + .02, y, 2.72)] for y in (-d + .25, -.25)]), "darkglass", "#22303a", None, True, two=True)
    for y0, y1 in ((-.065, -.045), (-d + .045, -d + .065)):
        p.box(4.95, 6.0, y0, y1, 1.75, 2.65, "darkglass", "#22303a", .01), p.box(4.80, 6.12, y0 - .003, y1 + .003, .75, .80, "steel", GRIJS, 0), p.box(4.82, 4.94, y0 - .012, y1 + .012, 1.45, 1.50, "steel", GRIJS, .004)
    g.doos(3.7, 6.5, -d, 0, 3.6)
    for y in (-.55, -d + .55):
        p.cyl((6.40, y, 1.12), (6.52, y, 1.12), .17, "lamp", rgb("#fff4d0"), 14), p.cyl((6.38, y, 1.12), (6.50, y, 1.12), .21, "steel", GRIJS, 14)
        p.pipe([(6.1, y + (.62 if y > -1 else -.62), 2.7), (6.35, y + (.85 if y > -1 else -.85), 2.6), (6.35, y + (.85 if y > -1 else -.85), 1.9)], .025, "rubber", DONKER, 6), p.box(6.30, 6.40, y + (.74 if y > -1 else -.98), y + (.98 if y > -1 else -.74), 1.9, 2.5, "rubber", DONKER, .03)
    p.box(6.40, 6.56, -d + .1, -.1, .45, .78, "steel", GRIJS, .04), p.box(3.75, 6.3, -d + .2, -.2, .5, .66, "steel", DONKER, .01), p.box(3.8, 5.9, -d + .3, -.3, 3.68, 3.80, "gloss", licht, .04)
    for x in (5.55, 3.2, -4.2, -5.35):
        for y, om in ((-.20, 0), (-d + .20, PI)):
            band(p, x, y, 0, None or GRIJS, .50, .34, False, yaw=PI / 2 + om)
    p.pipe([(3.95, -.3, .8), (3.95, -.3, 4.1), (3.80, -.3, 4.25)], .07, "steel", GRIJS, 10), p.pipe([(3.95, -d + .3, .8), (3.95, -d + .3, 4.1), (3.80, -d + .3, 4.25)], .07, "steel", GRIJS, 10)
    p.box(-6.62, -6.58, -d + .15, -.15, z0 + .1, z1 - .1, "steel", GRIJS, .01)
    for y in (-.3, -d + .3):
        p.box(-6.66, -6.60, y - .12, y + .12, .72, .88, "lamp", rgb("#ff3a20"), .01)
    return g.klaar()


def renwagen0():
    return rennerswagen(0)


def renwagen1():
    return rennerswagen(1)


def renwagen2():
    return rennerswagen(2)


def bandenpoort():
    """The gate of the racing village: two towers of tyres as high as a house, a board, chequered flags. 9 m of way between them."""
    g = Huis("Bandenpoort", 14.6, 3., 4070)
    p, rng = g.p, g.rng
    kl = (ROOD, "#ffd23a", "#2466b8", "#35a24a", "#ff7a1a", ROOD, "#ffd23a")
    for s in (-1, 1):
        x = s * 5.75
        p.box(x - 1.25, x + 1.25, -2.6, -.1, 0, .22, "concrete", "#b8b4aa", .03)
        for k in range(7):
            r = 1.12 - .03 * k
            q = Part()
            band(q, 0, 0, 0, kl[k], r, .72, True)
            p.put(q, [(x + .05 * ((k * 7) % 3 - 1), -1.35 + .05 * ((k * 5) % 3 - 1), .22 + k * .73)], k * 1.3)
        g.doos(x - 1.12, x + 1.12, -2.5, -.2, 5.6)
        p.cyl((x, -1.35, 5.3), (x, -1.35, 8.4), .06, "paint", WIT, 10), p.ball((x, -1.35, 8.46), .13, "gloss", GOLD, 12, 8)
        for i in range(7):
            for j in range(5):
                K = np.array([[(x + .06 + (i + a) * .30, -1.35 + .13 * math.sin((i + a) * .95 + s) * (i + a) / 7, 8.3 - (j + b) * .27 - .015 * (i + a)) for a in (0, 1)] for b in (0, 1)])
                for om in (False, True):
                    p.sheet(K, "fabric", (WIT, "#20262c")[(i + j) % 2], None, True, flip=om)
    n = 40
    B = np.array([[(x, 5.55 + 1.05 * math.cos(x / 5.75 * PI / 2) + dz) for x in np.linspace(-5.0, 5.0, n)] for dz in (0, 1.35)])      # a board that bends upwards
    for y, om in ((-1.15, False), (-1.55, True)):
        vel(p, "gloss", np.array([[(x, y, z) for x, z in rij] for rij in B]), rgb(ROOD), None, om=not om)
    for r, om in ((0, True), (1, False)):
        vel(p, "gloss", np.array([[(x, y, z) for x, z in B[r]] for y in (-1.55, -1.15)]), rgb("#ffd23a"), None, om=om)
    for r, dz in ((0, .07), (1, -.07)):
        for y in (-1.13, -1.57):
            p.pipe([(x, y, z + dz) for x, z in B[r]], .05, "gloss", "#ffd23a", 7)
    tekst = "RACEDORP"
    for y, w_ in ((-1.15, 0), (-1.55, PI)):
        for k, c in enumerate(tekst):
            x = -3.85 + k * 1.10
            q = Part()
            schrijf(q, c, .92, .82, WIT, .06)
            zz = 5.55 + 1.05 * math.cos(x / 5.75 * PI / 2) + .27
            hel = -math.atan(1.05 * PI / 2 / 5.75 * math.sin(x / 5.75 * PI / 2))
            xx = x if w_ == 0 else -x
            p.put(q, [(xx - .46 * (1 if w_ == 0 else -1), y, zz + .46 * math.sin(-hel) * 0)], w_)
    g.doos(-5.4, 5.4, -1.6, -1.1, 8., 5.5)
    g.lamp(-4.2, -.6, 5.3, 520, "#ffe2a0", .3), g.lamp(4.2, -.6, 5.3, 520, "#ffe2a0", .3)
    return g.klaar()


def vlagtoren():
    """A little tower beside the track with steps, and the chequered flag he waves from it."""
    g = Huis("Vlagtoren", 3.4, 5.4, 4080)
    p, rng = g.p, g.rng
    h, d = 1.65, 2.2
    for x in (-1.3, 1.3):
        for y in (-d + .1, -.1):
            p.box(x - .07, x + .07, y - .07, y + .07, 0, h + 1.05, "gloss", "#2466b8", .02), g.doos(x - .08, x + .08, y - .08, y + .08, h + 1.05)
    p.box(-1.4, 1.4, -d, 0, h - .14, h, "steel", GRIJS, .01), g.doos(-1.4, 1.4, -d, 0, h, h - .2, True), planken(p, -1.35, 1.35, -d + .05, -.05, h + .03, rng, "x", .2, "#a88a66", .05)
    for i in range(9):
        for j in range(4):
            p.box(-1.38 + i * .307, -1.38 + (i + 1) * .307, -.04, .0, .18 + j * .307, .18 + (j + 1) * .307, "gloss", (WIT, DONKER)[(i + j) % 2], 0)
    for z in (.52, 1.02):
        p.pipe([(-1.3, -.1, h + z), (1.3, -.1, h + z)], .03, "gloss", "#ffd23a", 8)
        for s in (-1, 1):
            p.pipe([(s * 1.3, -.1, h + z), (s * 1.3, -d + .1, h + z)], .03, "gloss", "#ffd23a", 8)
    g.doos(-1.3, 1.3, -.14, -.04, h + 1.05, h - .1), [g.doos(s * 1.3 - .05, s * 1.3 + .05, -d, 0, h + 1.05, h - .1) for s in (-1, 1)]
    n = 7
    for k in range(n):
        z, y = h * (k + 1) / n, -d - .3 * (n - k) + .3
        p.box(-.65, .65, y - .30, y + .02, z - .05, z, "steel", GRIJS, .01), g.doos(-.65, .65, y - .30, y + .02, z, 0, True)
    for s in (-1, 1):
        p.sweep([(s * .68, -d - .3 * n + .1, .03), (s * .68, -d, h - .03)], rect(-.03, .03, -.10, .10), "steel", "#8a949a", up=(1, 0, 0)), p.pipe([(s * .68, -d - .3 * n + .1, .95), (s * .68, -d + .05, h + 1.0)], .028, "gloss", "#ffd23a", 8), p.cyl((s * .68, -d - .3 * n + .12, 0), (s * .68, -d - .3 * n + .12, .97), .025, "gloss", "#ffd23a", 8)
    for s in (-1, 1):
        p.pipe([(s * 1.3, -d + .1, h + 1.), (s * 1.3, -d + .1, h + 2.7), (s * 1.1, -d + .3, h + 2.95)], .035, "gloss", "#2466b8", 8), p.cyl((s * 1.1, -d + .3, h + 2.80), (s * 1.1, -d + .3, h + 2.95), .16, "lamp", rgb((ROOD, "#fff", "#35a24a")[s + 1] if s != 0 else WIT), 14)
    g.plek.update(Vlag=(0, -1.0, h + .03))
    return g.klaar()


def zwaaivlag():
    """The flag itself: stick through the origin, pointing up; the cloth along +x in eight steps (the wave is made by turning)."""
    v = Part()
    v.cyl((0, 0, -.35), (0, 0, 1.75), .022, "wood", "#c8a070", 8), v.ball((0, 0, 1.78), .045, "gloss", GOLD, 9, 7), v.cyl((0, 0, -.35), (0, 0, -.05), .030, "rubber", DONKER, 8)
    for i in range(8):
        for j in range(6):
            K = np.array([[(.02 + (i + a) * .175, .09 * math.sin((i + a) * .9) * (i + a) / 8, 1.72 - (j + b) * .165) for a in np.linspace(0, 1, 3)] for b in (0, 1)])
            for om in (False, True):
                v.sheet(K, "fabric", (WIT, "#20262c")[(i + j) % 2], None, True, flip=om)
    return {"Zwaaivlag": v}


GEBOUWEN = (teamhuis0, teamhuis1, teamhuis2, bandentent, wisselplaats, helmkiosk, reuzenbokaal, frietkraam, renwagen0, renwagen1, renwagen2, bandenpoort, vlagtoren)
DINGEN = (wiel, zwaaivlag, frietzak)
