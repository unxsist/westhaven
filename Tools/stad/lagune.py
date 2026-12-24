"""The village on piles in the lagoon (IslandLagune.inl): the round deck in the middle, the diving tower, a lamp for the jetties and a float.
Metres; z 0 is the deck he walks on, the water about 1.5 m lower, the piles go down 8 m."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
from hof import grid

HOUT = ("#b98a58", "#c79a66", "#a97c4e", "#d0a672")
PAAL = "#7b5a3c"


def planken(p, x0, x1, y0, y1, z, rng, along="x", thick=.07):
    """Boards side by side; `along`: the way they lie."""
    a0, a1 = (y0, y1) if along == "x" else (x0, x1)
    n = max(1, int(round((a1 - a0) / .24)))
    w = (a1 - a0) / n
    for k in range(n):
        s, e = a0 + k * w + .008, a0 + (k + 1) * w - .008
        d = rng.uniform(-.03, .03, 2)
        b = (x0 + d[0], x1 + d[1], s, e) if along == "x" else (s, e, y0 + d[0], y1 + d[1])
        p.box(*b, z - thick, z, "wood", HOUT[int(rng.integers(4))], .006)


def paal(p, x, y, top, r=.13, col=PAAL, low=-12.):
    p.cyl((x, y, low), (x, y, top), r, "wood", col, 12)
    p.lathe([(0, 0), (r * 1.15, 0), (r * 1.15, .05), (r * .6, .10), (0, .11)], "wood", "#f3ead6", 12, (x, y, top), hard=40)


def touw(p, a, b, sag=.10, r=.022):
    t = np.linspace(0, 1, 9)[:, None]
    q = np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t
    q[:, 2] -= sag * (1 - (2 * t[:, 0] - 1) ** 2)
    p.pipe(q, r, "fabric", "#e8dcc0", 7)


def plein(rng):
    """The round deck, nine metres to its edge, open to the four sides."""
    p = Part()
    R = 9.
    n = 75
    for k in range(n):
        y0 = -R + k * 2 * R / n
        y = max(abs(y0), abs(y0 + 2 * R / n))
        if y >= R - .02:
            continue
        x = math.sqrt(R * R - y * y)
        cuts = [-x] + [c for c in (rng.uniform(-3.5, -1.5), rng.uniform(1.5, 3.5)) if abs(c) < x - 1] + [x]
        for a, b in zip(cuts, cuts[1:]):
            p.box(a + .006, b - .006, y0 + .008, y0 + 2 * R / n - .008, -.08, 0, "wood", HOUT[int(rng.integers(4))], .006)
    # a star of lighter wood inlaid in the middle, and the rim
    g = np.linspace(0, 2 * PI, 65)
    ring = np.column_stack([np.cos(g) * (R - .02), np.sin(g) * (R - .02), np.full(65, -.11)])
    p.pipe(ring[:-1], .11, "wood", PAAL, 8, loop=True)
    for r in (4.5, 7.6):
        ring = np.column_stack([np.cos(g) * r, np.sin(g) * r, np.full(65, -.20)])
        p.pipe(ring[:-1], .10, "wood", PAAL, 6, loop=True)
    for k in range(20):
        a = k * 2 * PI / 20 + PI / 20
        open_ = min(abs(math.remainder(a - q * PI / 2, 2 * PI)) for q in range(4)) < .30
        paal(p, math.cos(a) * (R - .10), math.sin(a) * (R - .10), -.05 if open_ else 1.05, .12)
    for k in range(6):
        a = k * PI / 3
        paal(p, math.cos(a) * 4.5, math.sin(a) * 4.5, -.12, .15)
    for k in range(20):
        a, b = k * 2 * PI / 20 + PI / 20, (k + 1) * 2 * PI / 20 + PI / 20
        ends = [min(abs(math.remainder(q_ - q * PI / 2, 2 * PI)) for q in range(4)) < .30 for q_ in (a, b)]
        if any(ends):
            continue
        for h in (.45, .92):
            touw(p, (math.cos(a) * (R - .10), math.sin(a) * (R - .10), h), (math.cos(b) * (R - .10), math.sin(b) * (R - .10), h))
    return p


def trap(p, x, half, y0, z0, y1, z1, rng):
    """A flight along y, treads and two strings."""
    n = int(round(abs(z1 - z0) / .25))
    for k in range(n):
        t = (k + .5) / n
        y, z = y0 + (y1 - y0) * t, z0 + (z1 - z0) * (k + 1) / n
        d = abs(y1 - y0) / n / 2 + .03
        p.box(x - half, x + half, y - d, y + d, z - .06, z, "wood", HOUT[int(rng.integers(4))], .006)
    for s in (-1, 1):
        a, b = np.array([x + s * half, y0, z0 - .05]), np.array([x + s * half, y1, z1 - .05])
        d = (b - a) / np.linalg.norm(b - a)
        q = Part()
        q.box(-.04, .04, 0, np.linalg.norm(b - a), -.14, .10, "paint", "#ffffff", .012)
        e = math.atan2(d[2], abs(d[1]))
        c, s_ = math.cos(e), math.sin(e)
        R = np.array([[1, 0, 0], [0, c, -s_], [0, s_, c]])
        if d[1] < 0:
            R = om_y180() @ R
        p.put(q, [tuple(a)], R=R)
        up = np.array([0, 0, .95])
        p.pipe(np.array([a + up, b + up]), .035, "gloss", YELLOW, 8)
        for t in np.linspace(0, 1, 5):
            v = a + (b - a) * t
            p.cyl(tuple(v), tuple(v + up), .025, "paint", "#ffffff", 8)


def om_y180():
    """Half a turn round z."""
    return np.array([[-1., 0, 0], [0, -1., 0], [0, 0, 1.]])


def leuning(p, a, b, z):
    a, b = np.array([*a, z], float), np.array([*b, z], float)
    n = max(1, int(round(np.linalg.norm(b - a) / 1.2)))
    for k in range(n + 1):
        v = a + (b - a) * k / n
        p.cyl(tuple(v), tuple(v + [0, 0, .98]), .028, "paint", "#ffffff", 8)
    for h in (.5, .98):
        p.pipe(np.array([a + [0, 0, h], b + [0, 0, h]]), .032, "gloss", YELLOW if h > .9 else "#ffffff", 8)


def springplank(p, at, yaw, long_, col):
    q = Part()
    q.box(-.27, .27, -.7, long_, .10, .16, "gloss", col, .02)
    for k in range(4):
        q.box(-.25, .25, long_ - .15 - k * .28, long_ - .27 - k * .28 + .001, .158, .166, "paint", "#ffffff", .002) if False else q.box(-.25, .25, long_ - .30 - k * .28, long_ - .16 - k * .28, .158, .167, "paint", "#ffffff", .002)
    q.box(-.32, .32, -.62, -.40, 0, .11, "paint", "#39465a", .01)
    q.cyl((-.30, .35, .06), (.30, .35, .06), .05, "gloss", "#39465a", 10)
    c, s = math.cos(yaw), math.sin(yaw)
    p.put(q, [at], R=np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]]))


def toren(rng):
    """The diving tower. The jetty comes in at y+; three metres up a platform with two boards over the open water (y-), six metres up one
    that looks out to the right (x+)."""
    p = Part()
    planken(p, -3.4, 3.4, -3.6, 4.6, 0, rng)
    for x in (-3.2, 3.2):
        for y in (-3.4, .5, 4.4):
            paal(p, x, y, -.08, .15)
    for x in (-3.15, 0, 3.15):
        p.box(x - .08, x + .08, -3.6, 4.6, -.30, -.07, "wood", PAAL, .01)
    # up on the right, to three metres
    trap(p, 2.45, .70, 3.1, 0, -2.2, 3.0, rng)
    planken(p, -3.3, 3.3, -4.4, -2.2, 3.0, rng)
    for y in (-4.3, -2.3):
        p.box(-3.3, 3.3, y - .06, y + .06, 2.76, 2.93, "paint", "#ffffff", .01)
    # back over the left, to six
    trap(p, -2.45, .70, -2.2, 3.0, 2.9, 6.0, rng)
    planken(p, -3.3, 3.3, 2.9, 5.1, 6.0, rng)
    for y in (3.0, 5.0):
        p.box(-3.3, 3.3, y - .06, y + .06, 5.76, 5.93, "paint", "#ffffff", .01)
    # the four masts, striped like sweets
    for x, y, h in ((-3.25, -4.35, 4.1), (3.25, -4.35, 4.1), (-3.25, 5.05, 8.6), (3.25, 5.05, 7.1), (-3.25, 2.95, 7.1), (3.25, 2.95, 7.1), (-3.25, -2.25, 4.1), (3.25, -2.25, 4.1)):
        n = int(h / .5)
        p.cyl((x, y, -8.), (x, y, 0), .13, "wood", PAAL, 12)
        for k in range(n):
            p.cyl((x, y, k * h / n), (x, y, (k + 1) * h / n), .10, "gloss", RED if k % 2 else "#ffffff", 14)
        p.ball((x, y, h + .08), .16, "gloss", YELLOW, 14, 9)
    leuning(p, (-3.25, -4.35), (-3.25, -2.25), 3.0)
    leuning(p, (3.25, -4.35), (3.25, -2.25), 3.0)
    leuning(p, (-1.70, -2.25), (1.70, -2.25), 3.0)
    leuning(p, (-3.25, 5.05), (3.25, 5.05), 6.0)
    leuning(p, (-1.70, 2.95), (3.25, 2.95), 6.0)
    leuning(p, (-3.25, 2.95), (-3.25, 5.05), 6.0)
    springplank(p, (-1.5, -4.1, 3.0), PI, 1.9, "#3aa6f0")
    springplank(p, (1.5, -4.1, 3.0), PI, 1.9, "#ff7ab8")
    springplank(p, (3.0, 4.0, 6.0), -PI / 2, 2.1, "#35c48a")
    # a lifebuoy, a bell at the very top and a string of flags
    g = np.linspace(0, 2 * PI, 25)[:-1]
    for k in range(4):
        a = np.linspace(k * PI / 2, (k + 1) * PI / 2, 9)
        p.pipe(np.column_stack([np.full(9, 3.46), -.2 + .36 * np.cos(a), .62 + .36 * np.sin(a)]), .075, "gloss", RED if k % 2 else "#ffffff", 10)
    p.box(3.36, 3.42, -.3, -.1, 0, 1.05, "wood", PAAL, .01)
    p.lathe([(0, .08), (.10, .06), (.17, 0), (.20, 0), (.13, .08), (.10, .22), (.06, .30), (0, .30)], "gloss", "#e8b23a", 20, (-3.25 + .55, 5.05, 7.85), hard=40)
    p.pipe(np.array([(-3.25, 5.05, 8.35), (-2.70, 5.05, 8.35), (-2.70, 5.05, 8.13)]), .03, "paint", "#ffffff", 8)
    kleur = (RED, YELLOW, "#35c48a", "#3aa6f0", "#ff7ab8", "#9a55e8")
    A, B = np.array([-3.25, 5.05, 8.4]), np.array([3.25, -4.35, 4.0])
    t = np.linspace(0, 1, 19)[:, None]
    q = A * (1 - t) + B * t
    q[:, 2] -= .8 * (1 - (2 * t[:, 0] - 1) ** 2)
    p.pipe(q, .012, "fabric", "#ffffff", 5)
    for k in range(1, 18):
        a = q[k]
        d = (q[k + 1] - q[k]) if k < 18 else q[k] - q[k - 1]
        d = d / np.linalg.norm(d) * .17
        P = np.array([[a - d, a + d], [a - d * .02 - [0, 0, .42], a + d * .02 - [0, 0, .42]]])
        grid(p, P + [.004, .004, 0], "fabric", kleur[k % 6], False)
        grid(p, P - [.004, .004, 0], "fabric", kleur[k % 6], True)
    return p


def licht(rng):
    """A lamp of rope and a ball of glass on a bent pole, for the side of a jetty."""
    p = Part()
    way = curve([(0, 0, -.4), (0, 0, 1.4), (0, .12, 2.1), (0, .55, 2.35)], 18)
    p.pipe(way, .05, "wood", PAAL, 10)
    p.pipe(np.array([(0, .53, 2.34), (0, .53, 2.08)]), .012, "fabric", "#e8dcc0", 6)
    p.ball((0, .53, 1.92), .17, "glow", "#ffd58a", 16, 11)
    for k in range(4):
        a = k * PI / 4
        g = np.linspace(0, 2 * PI, 17)[:-1]
        c, s = math.cos(a), math.sin(a)
        p.pipe(np.column_stack([np.cos(g) * .185 * c, .53 + np.cos(g) * .185 * s, 1.92 + np.sin(g) * .185]), .008, "fabric", "#e8dcc0", 5, loop=True)
    return p


def bol(p, c, r, mat, col, tilt=0., yaw=0., n=22, m=14, vorm=None):
    """An egg of three radii, leaning forward by `tilt` and turned by `yaw`; `vorm(P)`: bend it before it is put down."""
    a = np.linspace(0, 2 * PI, n + 1)
    b = np.linspace(0, PI, m + 1)
    A, B = np.meshgrid(a, b)
    P = np.stack([np.cos(A) * np.sin(B) * r[0], np.sin(A) * np.sin(B) * r[1], np.cos(B) * r[2]], -1)
    if vorm is not None:
        P = vorm(P)
    W = P / np.square(np.asarray(r, float))      # what an egg shows the light: smooth, so that nobody sees the facets
    ct, st, cy, sy = math.cos(tilt), math.sin(tilt), math.cos(yaw), math.sin(yaw)
    turn = np.array([[ct, 0, st], [0, 1, 0], [-st, 0, ct]]).T @ np.array([[cy, -sy, 0], [sy, cy, 0], [0, 0, 1.0]]).T
    P, W = (P @ turn + np.asarray(c, float)).reshape(-1, 3), (W @ turn).reshape(-1, 3)
    W /= np.linalg.norm(W, axis=1, keepdims=True)
    k = np.arange(m * (n + 1)).reshape(m, n + 1)
    a, b, c_, d = k[:, :-1].ravel(), k[:, 1:].ravel(), k[:, 1:].ravel() + n + 1, k[:, :-1].ravel() + n + 1
    T = np.vstack([np.column_stack([c_, b, a]), np.column_stack([d, c_, a])])
    p.add(mat, P, T, W[T] if vorm is None else None, None, rgb(col) if isinstance(col, str) else col)


def pelikaan(rng):
    """A pelican as tall as he is, on the top of its pole (z 0), looking along x+."""
    p = Part()
    wit, grijs, oranje = "#fbfaf4", "#cfd6db", "#ff9a2e"
    bol(p, (-.06, 0, .50), (.40, .27, .27), "paint", wit, -.42)
    bol(p, (-.42, 0, .37), (.20, .12, .055), "paint", grijs, .25)
    for e in (-1, 1):
        bol(p, (-.10, e * .245, .53), (.33, .055, .17), "paint", grijs, -.30, e * -.05)
        bol(p, (-.26, e * .262, .47), (.21, .045, .10), "paint", "#6f7a86", -.12, e * -.06)
        p.cyl((.02, e * .11, .02), (-.02, e * .11, .30), .024, "gloss", oranje, 10)
        for k in (-1, 0, 1):
            p.cyl((.02, e * .11, .025), (.17, e * .11 + k * .065, .015), .018, "gloss", oranje, 8)
    hals = curve([(.20, 0, .62), (.33, 0, .80), (.24, 0, 1.00), (.27, 0, 1.17)], 20)
    p.pipe(hals, .085, "paint", wit, 14)
    bol(p, (.30, 0, 1.22), (.155, .125, .13), "paint", wit, 0.)
    # the beak: a long flat upper half, and below it the bag
    bol(p, (.60, 0, 1.165), (.33, .062, .030), "gloss", oranje, .30)
    bol(p, (.55, 0, 1.075), (.27, .070, .105), "gloss", "#ffc46b", .30)
    p.ball((.885, 0, 1.072), .032, "gloss", "#ff6a3d", 10, 7)
    for e in (-1, 1):
        p.ball((.385, e * .098, 1.262), .038, "gloss", "#ffffff", 14, 9)
        p.ball((.402, e * .120, 1.264), .025, "gloss", "#15181c", 12, 8)
        p.ball((.415, e * .137, 1.274), .008, "gloss", "#ffffff", 8, 5)
    for k in range(4):
        t = curve([(.20 - .02 * k, 0, 1.33), (.10 - .05 * k, 0, 1.41 - .015 * k), (.03 - .06 * k, 0, 1.38 - .05 * k)], 8)
        p.pipe(t, .014, "paint", "#ffe07a", 7)
    return p


CIJFER = {
    6: [("o", 0, -.095, .145, .145), ("l", [(-.145, -.10), (-.135, .06), (-.05, .19), (.10, .265)])],
    7: [("l", [(-.15, .245), (.02, .245), (.155, .245)], 1), ("l", [(.155, .245), (.03, .0), (-.05, -.25)])],
    8: [("o", 0, .13, .112, .112), ("o", 0, -.118, .138, .132)],
    9: [("o", 0, .095, .145, .145), ("l", [(.145, .10), (.135, -.06), (.05, -.19), (-.10, -.265)])],
    10: [("l", [(-.27, .13), (-.21, .18), (-.155, .25)], 1), ("l", [(-.155, .25), (-.155, .0), (-.155, -.25)], 1), ("o", .095, 0, .125, .25)],
}


def kaart(n):
    """What it holds up: a round board on a stick, with the number on both sides. The hand is at z 0."""
    p = Part()
    kleur = {6: "#3aa6f0", 7: "#35c48a", 8: "#ff8a2e", 9: "#ff5fa2", 10: "#ffc21f"}[n]
    M, R = .80, .37
    p.cyl((0, 0, -.12), (0, 0, M - R + .02), .022, "wood", HOUT[1], 10)
    g = np.linspace(0, 2 * PI, 49)
    rand = .045 if n == 10 else 0.
    r = R + rand * np.cos(g * 12)
    for x, f in ((.026, True), (-.026, False)):
        P = np.stack([np.stack([np.full(49, x), np.cos(g) * r * k, M + np.sin(g) * r * k], -1) for k in (1e-3, 1.)])
        grid(p, P, "gloss", "#ffffff" if n < 10 else kleur, f)
    p.pipe(np.column_stack([np.zeros(48), np.cos(g[:-1]) * r[:-1], M + np.sin(g[:-1]) * r[:-1]]), .034, "gloss", kleur, 9, loop=True)
    ink = kleur if n < 10 else "#d7263d"
    for x, e in ((.030, -1), (-.030, 1)):
        for d in CIJFER[n]:
            if d[0] == "o":
                a = np.linspace(0, 2 * PI, 33)[:-1]
                q = np.column_stack([np.full(32, x), e * (d[1] + np.cos(a) * d[3]), M + d[2] + np.sin(a) * d[4]])
                p.pipe(q, .034, "gloss", ink, 9, loop=True)
            else:
                q = curve([(x, e * u, M + v) for u, v in d[1]], 4 if len(d) > 2 else 16)
                p.pipe(q, .034, "gloss", ink, 9)
                for w in (q[0], q[-1]):
                    p.ball(tuple(w), .034, "gloss", ink, 10, 7)
    return p


def steiger(rng, kleur):
    """Two boards right across the jetty (along y); he walks along x."""
    p = Part()
    for k in (0, 1):
        a, b = -.215 + k * .22, -.215 + k * .22 + .205
        d = rng.uniform(-.035, .035, 2)
        p.box(a, b, -1.53 + d[0], 1.53 + d[1], -.075, 0, "wood", kleur[k], .008)
        for y in (-1.15, 1.15):
            p.cyl(((a + b) / 2, y, -.002), ((a + b) / 2, y, .003), .012, "steel", "#5b5f63", 8)
    for y in (-1.05, 1.05):
        p.box(-.235, .235, y - .07, y + .07, -.24, -.075, "wood", PAAL, 0)
    return p


def pier(rng):
    """The pile beside a jetty: z 0 is the boards."""
    p = Part()
    paal(p, 0, 0, .70, .125)
    for z in (.42, .47, .52):
        g = np.linspace(0, 2 * PI, 21)[:-1]
        p.pipe(np.column_stack([np.cos(g) * .135, np.sin(g) * .135, np.full(20, z)]), .026, "fabric", "#e8dcc0", 7, loop=True)
    return p


def onderrand(rng):
    """What closes the side of a jetty down to a hand above the water, 2 m along x: two boards and a brace. Whoever swims against it climbs out."""
    p = Part()
    for z in (-.50, -.92):
        p.box(-1.02, 1.02, -.025, .025, z - .075, z + .075, "wood", HOUT[2 if z > -.6 else 0], .008)
    p.cyl((-.97, .05, -.27), (.97, .05, -1.03), .05, "wood", PAAL, 6)
    return p


def alle(parts):
    r = np.random.default_rng(1303)
    parts["Pelikaan"] = pelikaan(r)
    for n in CIJFER:
        parts["Keurkaart%d" % n] = kaart(n)
    for k, kl in enumerate(((HOUT[0], HOUT[1]), (HOUT[2], HOUT[0]), (HOUT[1], HOUT[3]), (HOUT[3], HOUT[2]))):
        parts["Steiger%d" % (k + 1)] = steiger(r, kl)
    parts["Steigerpaal"] = pier(r)
    parts["Steigerrand"] = onderrand(r)
    parts["Paalplein"] = plein(np.random.default_rng(1300))
    parts["Duiktoren"] = toren(np.random.default_rng(1301))
    parts["Paallicht"] = licht(np.random.default_rng(1302))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for n, x, y in (("Paalplein", -9, 0), ("Duiktoren", 5, 0), ("Paallicht", -9, 9.5)):
            place(to_blender(ps[n].pack(), n, material), x, y, 1.5)
        for k, n in enumerate((6, 7, 8, 9, 10)):
            place(to_blender(ps["Pelikaan"].pack(), "Pelikaan%d" % n, material), -14 + k * 1.5, 13, 1.5, PI / 2)
            place(to_blender(ps["Keurkaart%d" % n].pack(), "Keurkaart%d" % n, material), -13.5 + k * 1.5, 13.05, 2.0, PI / 2)
        for k in range(12):
            place(to_blender(ps["Steiger%d" % (k % 4 + 1)].pack(), "St%d" % k, material), -9, 9 + k * .46, 1.5, PI / 2)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "lagune1.jpg", (14, 22, 11), (-2, 0, 3), 45, (2000, 1100), 24)
        shoot(out / "lagune2.jpg", (15, -17, 6), (3, 0, 4), 45, (1500, 1100), 24)
        shoot(out / "lagune3.jpg", (-9.5, 20.5, 3.4), (-11, 13.0, 2.4), 45, (2000, 1000), 24)
