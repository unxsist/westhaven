"""The fishing hamlet at the head of the fjord (IslandVisser.inl): houses of coloured boards with white edges, a boat house, racks with fish, little
boats, the harbour light with its bell, and the tail of the whale that waves back. Metres; a house: y 0 is its front, z 0 its doorstep, its foot goes
down 3 m. The whale: z 0 is the water, it looks along y."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
import huizen
from hof import grid
from huizen import raam
from woningen import deur, lampje, kat
from lagune import bol

RED, OCHRE, BLUE, MINT, CORAL, PLUM = "#c8372c", "#eeb033", "#2f7fc4", "#4fb08a", "#f08a5a", "#8c5aa8"
STEEN, PAAL = "#a9a59b", "#6d5138"


def zadel(p, b, y0, y1, z0, z1, mat="leisteen", col="#ffffff", over=.32, dik=.16, langs=True):
    """A saddle roof over a house `b` wide; the ridge from front to back (langs) or from side to side."""
    h = b / 2 + over
    low = z0 - (z1 - z0) * over / (b / 2)
    for s in (-1, 1):
        A = np.array([(s * h, y0, low), (0, y0, z1), (0, y1, z1), (s * h, y1, low)], float)
        n = unit([s * (z1 - z0), 0, b / 2])
        B = A + n * dik
        P = np.vstack([A, B])
        T = [(0, 1, 2), (0, 2, 3), (4, 6, 5), (4, 7, 6), (0, 4, 5), (0, 5, 1), (1, 5, 6), (1, 6, 2), (2, 6, 7), (2, 7, 3), (3, 7, 4), (3, 4, 0)]
        if np.cross(P[6] - P[4], P[5] - P[4]) @ n < 0:
            T = [t[::-1] for t in T]
        if not langs:
            P = P[:, [1, 0, 2]] * [1, 1, 1]
            T = [t[::-1] for t in T]
        p.add(mat, P, T, None, None, rgb(col))
        # white boards along the edge of the gables
        for y, q in ((y0, 1 if y0 > y1 else -1), (y1, -1 if y0 > y1 else 1)):
            a, e = np.array([s * h, y + q * .03, low + .02]), np.array([0, y + q * .03, z1 + .02])
            if not langs:
                a, e = a[[1, 0, 2]], e[[1, 0, 2]]
            p.pipe(np.array([a, e]), .085, "paint", WHITE, 6)
    a, e = (0, y0, z1 + dik * 1.05), (0, y1, z1 + dik * 1.05)
    p.cyl(a if langs else (y0, 0, z1 + dik * 1.05), e if langs else (y1, 0, z1 + dik * 1.05), .09, mat, col, 8)


def latten(p, x0, x1, y, z, hoog, col, as_="x", kant=1, step=.30, gaten=()):
    """The upright laths on a wall of boards; `hoog(x)`: how high the wall is there. None over a hole."""
    n = max(2, int(round((x1 - x0) / step)))
    B = []
    for k in range(1, n):
        x = x0 + (x1 - x0) * k / n
        top = hoog(x)
        stukken = [(z, top)]
        for a, b, c, d in gaten:
            if a - .16 < x < b + .16:
                nieuw = []
                for u, v in stukken:
                    if d + .12 <= u or c - .14 >= v:
                        nieuw.append((u, v))
                    else:
                        if c - .14 > u:
                            nieuw.append((u, c - .14))
                        if d + .12 < v:
                            nieuw.append((d + .12, v))
                stukken = nieuw
        for u, v in stukken:
            if v - u > .1:
                q = sorted((y, y + kant * .035))
                B.append((x - .025, x + .025, q[0], q[1], u, v) if as_ == "x" else (q[0], q[1], x - .025, x + .025, u, v))
    p.boxes(np.array(B), "paint", tone(col, .86), 0)


def vlak(p, x, y, w, z0, z1, kant, as_="x", luik=None):
    """A window that lies on a wall (sides and back): glass, a white frame, a bar."""
    R, dy = (RIGHT * kant, np.array([0, kant, 0.])) if as_ == "x" else (np.array([0, -kant, 0.]), np.array([kant, 0, 0.]))
    c = np.array([x, y, (z0 + z1) / 2]) + dy * .045
    huizen.nr = (huizen.nr + 7) % 28
    p.quad(tuple(c), R, UP, w, z1 - z0, "kamer", (0, 0, 1, 1), rgb((1., 1., 1.), huizen.nr / 28.))
    def lat(u0, u1, v0, v1, d=.07, col=WHITE):
        a, b = np.array([x, y, 0]) + R * u0, np.array([x, y, 0]) + R * u1 + dy * d
        p.box(min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1]), v0, v1, "paint", col, 0)
    e = w / 2
    lat(-e - .09, -e + .02, z0 - .09, z1 + .09); lat(e - .02, e + .09, z0 - .09, z1 + .09)
    lat(-e, e, z1 - .02, z1 + .09); lat(-e - .12, e + .12, z0 - .11, z0 + .01, .13); lat(-.025, .025, z0, z1); lat(-e, e, (z0 + z1) / 2 + .1, (z0 + z1) / 2 + .15)
    if luik:
        for s in (-1, 1):
            lat(*sorted((s * (e + .10), s * (e + .50))), z0 - .02, z1 + .02, .05, luik)


def voet(p, b, d, paal=False, z=-4.6):
    if paal:
        for x in np.linspace(-b / 2 + .25, b / 2 - .25, 3):
            for y in np.linspace(-.25, -d + .25, 4):
                p.cyl((x, y, z), (x, y, -.12), .15, "wood", PAAL, 9)
        p.box(-b / 2, b / 2, -d, 0, -.30, -.0, "wood", "#8a6a48", .02)
    else:
        p.box(-b / 2 - .06, b / 2 + .06, -d - .06, .06, z, -.0, "stone", STEEN, .03)


def huis(b, d, h, nok, kleur, deurkleur, ramen, x_deur=0., dak="leisteen", dakkleur="#ffffff", zolder=.95, lagen=1, paal=False, rng=None, extra=None):
    """A house with its gable to the front. ramen: (x0, x1, z0, z1) holes in the front."""
    p = Part()
    voet(p, b, d, paal)
    e = b / 2
    ramen = list(ramen)
    gat = [(x_deur - .55, x_deur + .55, 0.02, 2.55)] + ramen
    top = lambda x: h + (nok - h) * (1 - abs(x) / e)
    if zolder:
        gat.append((-zolder / 2, zolder / 2, h + .25, h + .25 + zolder * 1.05))
    omtrek = np.array([(-e, 0.), (e, 0.), (e, h), (0, nok), (-e, h)])
    upright(p, omtrek, [rect(a, c, z0, z1) for a, c, z0, z1 in gat], 0., .22, "paint", kleur)
    latten(p, -e, e, 0., 0., lambda x: top(x) - .08, kleur, "x", 1, .30, gat)
    p.box(-e, e, -d, -.22, 0, h, "paint", kleur, 0)
    upright(p, np.array([(-e, h - .01), (e, h - .01), (0, nok)]), (), -d + .22, .22, "paint", kleur)
    latten(p, -e, e, -d, 0., lambda x: top(x) - .08, kleur, "x", -1, .30, [(-1.25, -.25, 1., 2.15), (.55, 1.55, 1., 2.15)])
    for s in (-1, 1):
        latten(p, -d, 0., s * e, 0., lambda y: h - .1, kleur, "y", s, .30, [(-d * .72 - .5, -d * .72 + .5, 1., 2.2), (-d * .30 - .5, -d * .30 + .5, 1., 2.2)])
        for f in (.72, .30):
            vlak(p, s * e, -d * f, 1.0, 1.0, 2.2, s, "y", deurkleur)
            if lagen > 1:
                vlak(p, s * e, -d * f, 1.0, 3.7, 4.8, s, "y")
        for y in (.0, -d):
            p.box(s * e - .10, s * e + .10, y - .08, y + .08, 0, h, "paint", WHITE, .01)
    vlak(p, -.75, -d, 1.0, 1.0, 2.15, -1); vlak(p, 1.05, -d, 1.0, 1.0, 2.15, -1)
    p.box(-e - .07, e + .07, -d - .07, .07, -.02, .16, "paint", WHITE, .01)
    deur(p, x_deur, 1.1, .02, 2.55, deurkleur, True, y=-.12)
    for a, c, z0, z1 in ramen:
        raam(p, a, c, z0, z1, WHITE, 1, .62, WHITE, -.12)
    if zolder:
        raam(p, -zolder / 2, zolder / 2, h + .25, h + .25 + zolder * 1.05, WHITE, 1, .5, WHITE, -.12)
    zadel(p, b, .42, -d - .30, h, nok, dak, dakkleur)
    # a chimney with a pot, off the ridge
    y = -d * .62
    p.box(.5, 1.05, y - .28, y + .28, h, nok + .85, "stone", "#b5654a", 0); p.box(.44, 1.11, y - .34, y + .34, nok + .85, nok + 1.0, "stone", "#d9d3c6", .02)
    p.cyl((.775, y, nok + 1.0), (.775, y, nok + 1.32), .13, "paint", "#b5552f", 10)
    lampje(p, x_deur + (.85 if x_deur <= 0 else -.85), 2.05)
    if extra:
        extra(p, rng)
    return p


def boeien(p, x, z, rng, n=5, y=.10):
    """Floats on a rope against the wall, every one another colour."""
    kleur = ("#ff6a3d", "#ffd23f", "#ffffff", "#35c48a", "#3aa6f0", "#ff7ab8")
    for k in range(n):
        u, v = x + (k % 2) * .24 - .12, z - k * .30
        ell(p, (u, y + .05, v), (.13, .12, .17), kleur[(k + int(x * 7)) % 6], "gloss", 12, 8)
        p.box(u - .135, u + .135, y - .08, y + .18, v - .03, v + .03, "paint", WHITE, .01)
    p.pipe(curve([(x, .03, z + .45), (x + .06, y, z), (x - .08, y, z - n * .30)], 12), .014, "fabric", "#d8c9a0", 5)


def bak(p, x0, x1, z, rng, col=WHITE):
    bloembak(p, x0, x1, .02, .30, z, .22, rng, col, ("#ff5f8f", "#ffd23f", "#ffffff", "#e8362f"), .8)


def huis1(rng, kleur=RED, deurkleur="#2f6f9a"):
    def meer(p, rng):
        bak(p, .55, 2.35, .72, rng); boeien(p, -2.85, 2.35, rng)
        p.put(bench(1.5), [(1.45, .62, 0)]) if False else None
    return huis(6.4, 8.0, 2.95, 6.1, kleur, deurkleur, [(.7, 2.2, 1.0, 2.25)], -1.35, rng=rng, extra=meer)


def huis2(rng):
    """Two storeys, yellow, a balcony over the door."""
    def meer(p, rng):
        p.box(-1.5, 1.5, 0, 1.15, 2.98, 3.10, "wood", "#c79a66", .01)
        huizen.hek(p, -1.46, 1.46, 1.10, 3.10, .95, WHITE, .16, 1.08)
        for x in (-1.42, 1.42):
            p.pipe(np.array([(x, .03, 2.2), (x, 1.0, 2.98)]), .05, "paint", WHITE, 6)
        bak(p, -1.3, 1.3, 3.12, rng, "#2f8f5a"); kat(p, 1.05, .55, 3.10)
    return huis(6.0, 7.8, 5.4, 8.3, OCHRE, "#2f8f5a", [(-2.55, -1.35, 1.0, 2.25), (1.35, 2.55, 1.0, 2.25), (-.6, .6, 3.15, 4.95), (-2.5, -1.55, 3.6, 4.8), (1.55, 2.5, 3.6, 4.8)], 0., "dakpan", lagen=2, rng=rng, extra=meer)


def huis3(rng, kleur=BLUE, deurkleur="#ffd23f", dak="turf", paal=True):
    """Narrow and blue, with a roof of turf."""
    def meer(p, rng):
        bak(p, -2.15, -.65, .72, rng, WHITE); boeien(p, 2.2, 2.2, rng, 4)
    return huis(5.2, 7.6, 3.0, 5.9, kleur, deurkleur, [(-2.0, -.8, 1.0, 2.25)], .85, dak, rng=rng, extra=meer, paal=paal)


def huis4(rng, kleur=MINT, deurkleur=CORAL):
    """Mint, on legs, with a porch where the nets hang."""
    def meer(p, rng):
        for x in (-2.7, 2.7):
            p.cyl((x, 1.35, 0), (x, 1.35, 2.75), .07, "paint", WHITE, 8); p.cyl((x, 1.35, -3.2), (x, 1.35, -.2), .13, "wood", PAAL, 9)
        for k in range(7):
            p.box(-3.1, 3.1, .01 + k * .245, .235 + k * .245, -.07, 0, "wood", ("#c79a66", "#b98a58")[k % 2], .006)
        p.box(-3.1, 3.1, 1.60, 1.71, -.30, -.07, "wood", PAAL, 0)
        A = np.array([[(-3.1, 1.6, 2.62), (3.1, 1.6, 2.62)], [(-3.1, 0., 3.02), (3.1, 0., 3.02)]], float)
        grid(p, A + [0, 0, .06], "leisteen", "#ffffff", False); grid(p, A, "wood", "#d0a672", True)
        p.box(-3.1, 3.1, 1.56, 1.64, 2.56, 2.70, "paint", WHITE, 0)
        boeien(p, -2.35, 2.3, rng, 4, .12); bak(p, .7, 2.2, .72, rng)
    return huis(6.2, 7.6, 2.95, 6.0, kleur, deurkleur, [(.75, 2.15, 1.0, 2.25)], -.95, paal=True, rng=rng, extra=meer)


def huis5(rng):
    """The boat house: two big doors that stand open, a boat inside, a beam to hoist with."""
    p = Part(); b, d, h, nok, kleur = 7.2, 9.0, 3.5, 7.0, "#b8402f"
    e = b / 2; voet(p, b, d, z=-6.4)     # the bay is deeper here than under the others
    gat = [(-1.9, 1.9, .03, 3.2), (-.6, .6, 4.0, 5.3)]
    top = lambda x: h + (nok - h) * (1 - abs(x) / e)
    upright(p, np.array([(-e, 0.), (e, 0.), (e, h), (0, nok), (-e, h)]), [rect(a, c, u, v) for a, c, u, v in gat], 0., .22, "paint", kleur)
    latten(p, -e, e, 0., 0., lambda x: top(x) - .08, kleur, "x", 1, .30, gat)
    # hollow in front: he sees the boat
    for s in (-1, 1):
        p.box(*sorted((s * e, s * (e - .22))), -d, -.22, 0, h, "paint", kleur, 0)
        latten(p, -d, 0., s * e, 0., lambda y: h - .1, kleur, "y", s, .30, [(-d * .5 - .5, -d * .5 + .5, 1., 2.2)]); vlak(p, s * e, -d * .5, 1.0, 1.0, 2.2, s, "y")
        for y in (.0, -d):
            p.box(s * e - .10, s * e + .10, y - .08, y + .08, 0, h, "paint", WHITE, .01)
        # the doors, folded back against the wall
        x0, x1 = sorted((s * 1.98, s * 3.5))
        p.box(x0, x1, .05, .12, .10, 3.12, "paint", WHITE, .01); p.box(x0 + .10, x1 - .10, .12, .15, .22, 3.0, "paint", "#2f6f9a", 0)
        q = np.array([(x0 + .12, .165, .3), (x1 - .12, .165, 2.92)]) if s > 0 else np.array([(x1 - .12, .165, .3), (x0 + .12, .165, 2.92)])
        p.pipe(q, .05, "paint", WHITE, 6)
    p.box(-e, e, -d, -d + .22, 0, h, "paint", kleur, 0); upright(p, np.array([(-e, h - .01), (e, h - .01), (0, nok)]), (), -d + .22, .22, "paint", kleur)
    latten(p, -e, e, -d, 0., lambda x: top(x) - .08, kleur, "x", -1)
    p.box(-e + .2, e - .2, -d + .2, 0.02, -.02, .03, "wood", "#a97c4e", 0); p.box(-e + .2, e - .2, -d + .2, -.2, h - .1, h, "wood", "#8a6a48", 0)
    sl = Part(); romp(sl, "#ffffff", "#3aa6f0", rng); p.put(sl, [(0, -3.6, .62)], yaw=PI / 2)
    for y in (-2.2, -5.2):
        p.box(-.9, .9, y - .1, y + .1, .03, .42, "wood", PAAL, .01)
    raam(p, -.6, .6, 4.0, 5.3, WHITE, 1, .5, WHITE, -.12)
    zadel(p, b, .55, -d - .30, h, nok, "leisteen")
    huizen.hijsbalk(p, 6.0); lampje(p, 0, 3.55); boeien(p, 3.35, 3.0, rng, 3, .2)
    return p


def romp(p, wit, rand, rng, L=4.6, B=.85, binnen=True):
    """An open boat along x, the water at z 0: a hull of boards, a coloured gunwale, thwarts and two oars."""
    n, m = 25, 9
    t = np.linspace(-1, 1, n)
    breed = B * np.clip(1 - np.abs(t) ** 2.6, 0, 1) ** .62 + .02
    breed = np.where(t < 0, np.maximum(breed, B * .62 * np.clip((t + 1.0) * 30, 0, 1)), breed)
    kiel = -.30 + .42 * np.clip(t, 0, 1) ** 3 + .10 * np.clip(-t, 0, 1) ** 3
    boord = .54 + .30 * np.clip(t, 0, 1) ** 2.2 + .12 * np.clip(-t, 0, 1) ** 2
    a = np.linspace(-1, 1, 2 * m - 1)
    def vel(k, dz):
        P = np.zeros((n, len(a), 3))
        for i in range(n):
            s = np.abs(a)
            P[i, :, 0] = t[i] * L / 2 * (1 if t[i] < 0 else 1 + .05 * 0)
            P[i, :, 1] = np.sign(a) * (breed[i] * k) * np.sin(s * PI / 2) ** .75
            P[i, :, 2] = kiel[i] + dz + (boord[i] - kiel[i] - dz) * (1 - np.cos(s * PI / 2)) ** .95
        return P
    grid(p, vel(1., 0.), "paint", wit, True); grid(p, vel(.93, .06), "wood", "#c79a66", False)
    # a floor of boards, higher than the sea outside: else the water would stand in the boat
    hoog = .15
    w = breed * .93 * np.sin(np.arccos(np.clip(1 - np.clip((hoog - kiel - .06) / (boord - kiel - .06), 0, 1) ** (1 / .95), -1, 1))) ** .75
    ja = np.where(kiel + .06 < hoog)[0]
    grid(p, np.stack([np.stack([t[ja] * L / 2, np.full(len(ja), 0.) + e * w[ja], np.full(len(ja), hoog)], 1) for e in (-1, 0, 1)], 1), "wood", "#a9794c", False)
    # the stern is a flat board
    q = vel(1., 0.)[0]
    P = np.vstack([q, [(q[0, 0], 0, .2)]]); k = len(q)
    p.add("paint", P, [(i, i + 1, k) for i in range(k - 1)] + [(k - 1, 0, k)], None, None, rgb(rand)); p.add("paint", P + [.05, 0, 0], [(i + 1, i, k) for i in range(k - 1)] + [(0, k - 1, k)], None, None, rgb(rand))
    for s in (0, -1):
        p.pipe(vel(1., 0.)[:, s] + [0, 0, .01], .045, "paint", rand, 8)
    for x in (-1.15, .0, 1.05):
        w = np.interp(x / (L / 2), t, breed) * .9
        p.box(x - .14, x + .14, -w, w, .32, .37, "wood", "#d0a672", .01)
    for s in (-1, 1):
        p.cyl((-1.5, s * .32, .43), (1.2, s * .42, .41), .025, "wood", "#e0b97c", 7); p.box(1.15, 1.75, s * .42 - .07, s * .42 + .07, .40, .425, "paint", rand, .01)
    return p


def sloep(wit, rand):
    def maak(rng):
        return romp(Part(), wit, rand, rng)
    return maak


def kotter(rng, kleur="#e8503a", rand="#ffffff"):
    """A little fishing boat with a wheel house, a mast and a string of lamps; it looks along x."""
    p = Part(); romp(p, kleur, rand, rng, 7.2, 1.35)
    q = Part(); q.box(-1.9, -.3, -.72, .72, .25, 2.05, "paint", WHITE, .03); q.box(-2.05, -.12, -.85, .85, 2.05, 2.17, "paint", "#2f6f9a", .03); p.merge(q)
    for s in (-1, 1):
        vlak(p, -1.1, s * .72, .95, 1.15, 1.80, s)
    vlak(p, -.3, 0., 1.0, 1.15, 1.80, 1, "y")
    p.cyl((.55, 0, .1), (.55, 0, 4.3), .06, "wood", "#c79a66", 9); p.cyl((.55, 0, 1.6), (2.4, 0, 2.7), .04, "wood", "#c79a66", 8)
    for a, e in (((.55, 0, 4.2), (3.45, 0, 1.0)), ((.55, 0, 4.2), (-3.4, 0, .85))):
        w = curve([a, tuple((np.array(a) + e) / 2 - [0, 0, .18]), e], 14); p.pipe(w, .012, "fabric", "#e8e0cc", 5); bulbs(p, w[1:-1:2], .05)
    ell(p, (1.9, .55, .55), (.24, .24, .24), "#ff8a2e", "gloss"); p.box(2.0, 2.7, -.45, .1, .2, .5, "wood", "#b98a52", .01)
    for k in range(7):
        ell(p, (2.12 + (k % 3) * .22, -.32 + (k // 3) * .14, .54), (.14, .045, .06), ("#9fc4d8", "#c8d4da", "#7fb0cc")[k % 3], "gloss", 9, 6)
    return p


def visrek(rng):
    """A rack where the fish dry in the wind, 4.4 m long along x."""
    p = Part()
    for x in (-2.1, 0, 2.1):
        for s in (-1, 1):
            p.cyl((x, s * .85, -.3), (x, -s * .08, 2.45), .055, "wood", PAAL, 8)
    for y, z in ((0, 2.36), (.36, 1.55), (-.36, 1.55)):
        p.cyl((-2.4, y, z), (2.4, y, z), .04, "wood", "#8a6a48", 8)
        for k in range(15):
            x = -2.15 + k * .307 + rng.uniform(-.03, .03)
            c = ("#9fc4d8", "#e0c08a", "#c8d4da", "#f0a878")[(k + int(z * 3)) % 4]
            q = Part(); ell(q, (0, 0, -.32), (.045, .075, .24), c, "gloss", 9, 7)
            q.add("gloss", [(0, 0, -.52), (.0, -.10, -.70), (0, .10, -.70), (.012, 0, -.66)], [(0, 1, 3), (0, 3, 2), (3, 1, 0), (2, 3, 0)], None, None, rgb(tone(c, .8)))
            q.cyl((0, 0, -.10), (0, 0, .0), .008, "fabric", "#e8e0cc", 4)
            p.put(q, [(x, y, z - .02)], yaw=rng.uniform(-.5, .5))
    return p


def kooien(rng):
    """Lobster pots in a heap, a coil of rope and a crate."""
    p = Part()
    for x, y, z, yaw in ((0, 0, 0, .1), (1.0, .1, 0, -.15), (.5, .05, .52, .3)):
        q = Part()
        for u in np.linspace(-.42, .42, 5):
            a = np.linspace(0, PI, 9); q.pipe(np.column_stack([np.full(9, u), np.cos(a) * .32, np.sin(a) * .46 + .04]), .018, "wood", "#c79a66", 5)
        for a in np.linspace(0, PI, 8):
            q.box(-.45, .45, math.cos(a) * .32 - .02, math.cos(a) * .32 + .02, math.sin(a) * .46 + .02, math.sin(a) * .46 + .05, "wood", "#a97c4e", 0)
        q.box(-.46, .46, -.34, .34, 0, .05, "wood", "#8a6a48", 0)
        p.put(q, [(x, y, z)], yaw=yaw)
    for k in range(4):
        a = np.linspace(0, 2 * PI, 25)[:-1]; p.pipe(np.column_stack([-1.0 + np.cos(a) * .34, .1 + np.sin(a) * .34, np.full(24, .05 + k * .075)]), .042, "fabric", ("#e8503a", "#ffffff")[k % 2], 7, loop=True)
    ell(p, (1.75, .25, .2), (.2, .2, .22), "#ffd23f", "gloss")
    return p


def havenlicht(rng):
    """The light at the end of the pier, 6 m: red and white, a lamp in glass, a gallery, and the big bell he rings by walking against its rope."""
    p = Part()
    p.lathe([(1.25, -.02), (1.25, .30), (1.05, .36)], "stone", STEEN, 28, hard=20)
    r = lambda z: 1.0 - .36 * z / 4.6
    for k in range(6):
        a, b = .34 + k * .72, .34 + (k + 1) * .72
        p.lathe([(r(a), a), (r(b), b)], "paint", RED if k % 2 == 0 else WHITE, 28, hard=20)
    p.lathe([(.66, 4.60), (1.02, 4.72), (1.02, 4.82), (.0, 4.82)], "paint", WHITE, 28, hard=20)
    p.lathe([(.50, 4.82), (.50, 5.60)], "glow", rgb("#ffe7a8"), 18)
    for k in range(8):
        a = k * PI / 4; p.cyl((math.cos(a) * .53, math.sin(a) * .53, 4.82), (math.cos(a) * .53, math.sin(a) * .53, 5.62), .025, "paint", WHITE, 6)
        p.cyl((math.cos(a) * .96, math.sin(a) * .96, 4.82), (math.cos(a) * .96, math.sin(a) * .96, 5.35), .02, "paint", WHITE, 6)
    for z in (5.08, 5.35):
        g = np.linspace(0, 2 * PI, 33)[:-1]; p.pipe(np.column_stack([np.cos(g) * .96, np.sin(g) * .96, np.full(32, z)]), .022, "paint", WHITE, 6, loop=True)
    p.lathe([(.72, 5.58), (.62, 5.72), (.30, 6.02), (.0, 6.14)], "paint", RED, 24, hard=30); p.ball((0, 0, 6.22), .11, "gloss", GOLD)
    q = Part(); deur(q, 0, .8, .32, 2.05, "#2f6f9a", False, y=-.04); p.put(q, [(0, 1.0, 0)])
    # the bracket the bell hangs from (its own part: it swings)
    p.pipe(curve([(.60, .30, 2.6), (1.30, .30, 2.95), (1.75, .30, 2.85)], 10), .05, "paint", "#262c31", 8); p.pipe(np.array([(.62, .3, 2.1), (1.45, .3, 2.9)]), .03, "paint", "#262c31", 6)
    return p


def bel(rng):
    """The bell of the harbour light with its rope; z 0 is where it hangs."""
    p = Part()
    p.lathe([(0, -.36), (.12, -.37), (.235, -.46), (.27, -.46), (.19, -.36), (.15, -.16), (.08, -.06), (0, -.04)], "gloss", "#e8b23a", 22, hard=40)
    p.cyl((0, 0, -.06), (0, 0, .02), .03, "paint", "#262c31", 8); p.ball((0, 0, -.46), .06, "gloss", "#8a6a2a")
    p.pipe(np.array([(0, 0, -.48), (.01, 0, -1.46)]), .02, "fabric", "#e8503a", 6); p.ball((.01, 0, -1.50), .06, "fabric", "#ffffff")
    return p


def walvis(rng):
    """The tail of a whale that stands up out of the water: blue above, white with spots below (y+)."""
    p = Part(); BLAUW, WIT = "#3f6f9a", "#eef4f6"
    s = np.linspace(0, 1, 20); z = -3.2 + 5.5 * s; y0 = -.35 * (1 - s) ** 2
    rx, ry = .62 - .42 * s ** .8, .80 - .66 * s ** .9
    a = np.linspace(0, 2 * PI, 25)
    P = np.stack([np.outer(rx, np.cos(a)), np.outer(ry, np.sin(a)) + y0[:, None], np.repeat(z[:, None], 25, 1)], -1)
    n, m = P.shape[:2]; i = np.arange((n - 1) * m).reshape(n - 1, m); A, B, C, D = i[:, :-1].ravel(), i[:, 1:].ravel(), i[:, 1:].ravel() + m, i[:, :-1].ravel() + m
    T = np.vstack([np.column_stack([A, B, C]), np.column_stack([A, C, D])]); V = P.reshape(-1, 3)
    W = np.stack([np.cos(a) / rx[:, None], np.sin(a) / ry[:, None], np.full((n, m), .12)], -1).reshape(-1, 3); W /= np.linalg.norm(W, axis=1, keepdims=True)
    mid = V[T].mean(1)[:, 1] - np.interp(V[T].mean(1)[:, 2], z, y0)
    C_ = np.where((mid > .10)[:, None], np.array(rgb(WIT)), np.array(rgb(BLAUW)))
    p.add("gloss", V, T, W[T], None, C_)
    # the flukes: from the root to the tip, and from the lower edge to the upper
    U = np.linspace(0, 1, 23); K = np.linspace(-1, 1, 13)
    laag = np.array(curve([(.0, 0, 1.45), (.55, 0, 1.75), (1.35, 0, 2.30), (2.35, 0, 3.12)], 23)); hoog = np.array(curve([(.0, 0, 2.34), (.45, 0, 2.72), (1.30, 0, 2.92), (2.35, 0, 3.12)], 23))
    for e in (-1, 1):
        for kant in (-1, 1):
            Q = np.zeros((23, 13, 3))
            for j in range(23):
                f = (K + 1) / 2; q = laag[j] * (1 - f)[:, None] + hoog[j] * f[:, None]
                dik = .15 * (1 - U[j] * .85) * np.sqrt(np.clip(1 - K ** 2, 0, 1))
                Q[j] = q; Q[j, :, 0] *= e; Q[j, :, 1] = kant * dik + .28 * (q[:, 0] / 2.35) ** 2 - .02
            V = Q.reshape(-1, 3); i = np.arange(22 * 13).reshape(22, 13); A, B, C, D = i[:, :-1].ravel(), i[:, 1:].ravel(), i[:, 1:].ravel() + 13, i[:, :-1].ravel() + 13
            T = np.vstack([np.column_stack([A, B, C]), np.column_stack([A, C, D])]); G = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
            if G[:, 1].sum() * kant < 0:
                T = T[:, ::-1]; G = -G
            N = np.zeros_like(V)
            for k in range(3):
                np.add.at(N, T[:, k], G)
            N /= np.maximum(1e-9, np.linalg.norm(N, axis=1, keepdims=True)); mid = V[T].mean(1)
            rand = (np.abs(mid[:, 0]) > 1.95) | (mid[:, 2] < np.interp(np.abs(mid[:, 0]), laag[:, 0], laag[:, 2]) + .10)
            p.add("gloss", V, T, N[T], None, np.where((rand | (kant < 0))[:, None], np.array(rgb(BLAUW)), np.array(rgb(WIT))))
    for k in range(9):
        x, zz = rng.uniform(.4, 1.6) * (1 if k % 2 else -1), rng.uniform(2.1, 2.7)
        ell(p, (x, .15 + .28 * (x / 2.35) ** 2, zz), (.05, .03, .05), BLAUW, "gloss", 8, 5)
    return p


def rug(rng):
    """Its back, with a little fin and the hole it blows from; it swims along x, z 0 is the water."""
    p = Part(); BLAUW = "#3f6f9a"
    ell(p, (0, 0, -.75), (3.6, 1.35, 1.25), BLAUW, "gloss", 36, 20); ell(p, (-1.5, 0, .30), (.42, .07, .34), "#35608a", "gloss", 14, 10, R=np.array([[.9, 0, -.42], [0, 1, 0], [.42, 0, .9]]))
    for s in (-1, 1):
        ell(p, (2.15, s * .10, .26), (.11, .035, .03), "#22384c", "gloss", 10, 6)
    return p


NAMEN = {"Vishuis1": huis1, "Vishuis2": huis2, "Vishuis3": huis3, "Vishuis4": huis4, "Vishuis5": huis5, "Vishuis6": lambda r: huis1(r, CORAL, "#2f8f5a"),
         "Vishuis7": lambda r: huis3(r, "#f2efe4", RED, "dakpan", False), "Vishuis8": lambda r: huis4(r, PLUM, "#ffd23f"), "Havenbel": bel, "Vissloep1": sloep("#ffffff", "#3aa6f0"), "Vissloep2": sloep("#ffd23f", "#e8503a"), "Vissloep3": sloep("#35c48a", "#ffffff"),
         "Viskotter": kotter, "Visrek": visrek, "Viskooien": kooien, "Havenlicht": havenlicht, "Walvisstaart": walvis, "Walvisrug": rug}


def alle(parts):
    for k, (n, f) in enumerate(NAMEN.items()):
        parts[n] = f(np.random.default_rng(700 + k))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for k in range(8):
            place(to_blender(ps["Vishuis%d" % (k + 1)].pack(), "h%d" % k, material), (k - 2) * 8.6, 0, 1.2)
        place(to_blender(ps["Havenbel"].pack(), "bel", material), 14.72, 7.3, 2.82)
        for k, (n, x, y, z, yaw) in enumerate((("Vissloep1", -15, 8, 0, .4), ("Vissloep2", -9, 9, 0, -.3), ("Vissloep3", -3, 8, 0, .2), ("Viskotter", 5, 9, 0, .3), ("Visrek", -12, 4, .3, 0), ("Viskooien", 0, 3.5, 0, 0), ("Havenlicht", 13, 7, 0, 0),
                                               ("Walvisstaart", 21, 6, 0, 0), ("Walvisrug", 27, 9, 0, .3))):
            place(to_blender(ps[n].pack(), n, material), x, y, z, yaw)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "visser1.jpg", (-4, 26, 7), (-4, 0, 3), 30, (2000, 1000), 24)
        shoot(out / "visser2.jpg", (22, 24, 5), (17, 3, 2.4), 35, (1600, 1000), 24)
        shoot(out / "visser3.jpg", (-24, -24, 11), (-3, -4, 3), 35, (1600, 900), 24)
