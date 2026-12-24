"""The lawn before his house as a jungle for a boy of eight centimetres: a village of toadstools with a door and lamps, caps to bounce on, dandelions that carry him up,
drops of dew that ring, a snail that is the bus. Metres of the house. The lawn itself (blades as high as he is, daisies) is there already: Tools/house/plein.py.
  python Tools/klein/tuin.py        writes Source/Eiland/IslandKleinTuin.inl and says what is free"""
import math, sys
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent; ROOT = HERE.parents[1]; sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "house"))
from kit import Mesh, lin, shade, mix
TAU = math.tau; INK, WHITE = "#1d1f24", "#ffffff"
GAZON = (-22.6, 20.6, .02)                                   # the middle of the lawn, and its ground
# (dx, dy, height of the cap's top, radius of the cap, which model): a spiral staircase of caps round the house of toadstools, then a ring to bounce over
HUIS = (0., 0., .62, .30)
PADDOS = [(.52, -.10, .13, .10, 0), (.50, .26, .20, .11, 1), (.22, .50, .28, .12, 0), (-.16, .54, .36, .12, 1), (-.48, .30, .45, .13, 0), (-.56, -.10, .54, .13, 1),
          (1.25, .55, .16, .15, 0), (1.70, 1.10, .24, .17, 1), (1.35, 1.75, .34, .19, 0), (.60, 2.05, .26, .16, 1), (-.25, 1.80, .18, .14, 0), (-1.15, 1.25, .30, .20, 1), (-1.85, .55, .40, .22, 0), (-2.25, -.45, .26, .17, 1),
          (-1.55, -1.35, .20, .15, 0), (-.55, -1.75, .32, .18, 1), (.55, -1.60, .22, .15, 0), (1.45, -1.05, .30, .17, 1), (2.60, -1.90, .18, .14, 0), (-3.10, 1.70, .22, .16, 1), (2.90, 2.20, .20, .15, 1), (-2.90, -2.30, .28, .19, 0)]
PLUIZEN = [(1.05, -.30), (-1.10, -.55), (.35, 1.30), (2.30, .25), (-2.50, 1.20), (.95, -2.40), (-1.40, 2.40), (3.60, -.70), (-3.70, -.60), (2.10, 3.00), (-.20, -3.10), (-2.20, -3.00)]
SLAK = (4.55, 3.85)                                          # its round, an ellipse
np.random.seed(5); _r = np.random.default_rng(12)


def dauw():
    """Forty drops: rows of eight over the lawn, each row a scale, on tops of blades as high as his hands."""
    out = []
    for rij in range(5):
        a0 = rij * TAU / 5 + .3
        for i in range(8):
            r = 1.0 + i * .34; a = a0 + i * .20; x, y = r * math.cos(a), r * math.sin(a) * .88
            for px, py, _, pr, _m in PADDOS:
                d = math.hypot(x - px, y - py)
                if d < pr + .07: x, y = px + (x - px) / d * (pr + .07), py + (y - py) / d * (pr + .07)
            out.append((x, y, .055 + .035 * (i % 2)))
    return out


def stip(k, top, r, h, n, seed, col="#fff6e6"):
    g = np.random.default_rng(seed)
    for i in range(n):
        a = i * 2.4 + g.uniform(-.2, .2); t = .18 + .70 * (i + .5) / n; q = r * math.sin(t * 1.35); z = top - h * (1 - math.cos(t * 1.35)) * 1.18; s = r * g.uniform(.07, .13)
        k.ball(q * math.cos(a), q * math.sin(a), z, s, s, s * .42, "Satin", col, 12, 6)


def paddo(kleur, licht=False, naam="Paddo"):
    """One toadstool of height 1 and radius 1 of the cap (the game sets both): the cap from z .70 to 1."""
    def maak():
        k = Mesh("Klein" + naam); c, d, e = kleur
        k.lathe([(.96, .690), (1., .705), (.97, .75), (.84, .84), (.60, .93), (.30, .985), (0, 1.)], "Gloss", c, 40, crease=60)      # from below to above: the other way round it stands inside out (the caps were brown and olive in the game until 24 December)
        k.lathe([(.20, .755), (.60, .735), (.96, .690)], "Satin", e, 40, crease=60)
        for i in range(28): a = i * TAU / 28; k.tube([(.22 * math.cos(a), .22 * math.sin(a), .748), (.60 * math.cos(a), .60 * math.sin(a), .728), (.93 * math.cos(a), .93 * math.sin(a), .690)], .016, "Satin", shade(e, .86), 4, caps=False)
        k.lathe([(.36, 0.), (.30, .06), (.21, .30), (.19, .55), (.22, .76)], "Satin", d, 24); k.lathe([(.20, .53), (.36, .47), (.34, .50), (.21, .56)], "Satin", shade(d, 1.03), 24)
        g = np.random.default_rng(3)
        for i in range(15):
            a = i * 2.4; t = .22 + .95 * (i + .5) / 15; q = math.sin(min(1.45, t)); z = np.interp(q, [0, .30, .60, .84, .97, 1.], [1., .985, .93, .84, .75, .705]); s = g.uniform(.07, .125); k.ball(q * math.cos(a), q * math.sin(a), z, s, s, .030, "Satin", "#fff6e6", 12, 6)
        return k
    return maak


def paddohuis():
    """The house: a fat toadstool with a round door, two windows with light behind them, a chimney, steps, a lamp, a bench made of a match box, washing on a line. Origin on the ground, front along +x."""
    k = Mesh("KleinPaddohuis"); H, R = HUIS[2], HUIS[3]
    k.lathe([(R - .012, H - .214), (R, H - .205), (R - .005, H - .175), (.26, H - .105), (.19, H - .045), (.10, H - .006), (0, H)], "Gloss", "#d8281e", 64, crease=60)
    k.lathe([(.10, H - .180), (.20, H - .190), (R - .012, H - .214)], "Satin", "#fbe9cf", 64, crease=60)
    for i in range(44): a = i * TAU / 44; k.tube([(.13 * math.cos(a), .13 * math.sin(a), H - .186), (.21 * math.cos(a), .21 * math.sin(a), H - .194), ((R - .018) * math.cos(a), (R - .018) * math.sin(a), H - .214)], .0032, "Satin", "#ecd3b0", 5, caps=False)
    prof = [(.185, 0.), (.180, .03), (.158, .12), (.140, .24), (.132, .36), (.136, H - .184)]; k.lathe(prof, "Satin", "#fff3dd", 56)
    g = np.random.default_rng(4)
    for i in range(24): a = i * 2.4; t = .2 + 1.05 * (i + .5) / 24; q = R * math.sin(min(1.5, t)) * .985; z = np.interp(q, [0, .10, .19, .26, R - .005, R], [H, H - .006, H - .045, H - .105, H - .175, H - .205]); s = g.uniform(.014, .030); k.ball(q * math.cos(a), q * math.sin(a), z, s, s, .008, "Satin", "#fff6e6", 14, 7)
    muur = lambda z: float(np.interp(z, [p[1] for p in prof], [p[0] for p in prof]))
    # the door: round at the top, boards, a knob, its own light
    def op(a, y, z, uit):                                             # a point on the wall round angle a
        r = muur(z) + uit; w = a + y / muur(z); return (r * math.cos(w), r * math.sin(w), z)
    def plaat(a, omtrek, uit, mat, col, dik=.006):
        from kit import earclip
        P = np.array([op(a, y, z, uit) for y, z in omtrek]); N = np.array([(math.cos(a + y / muur(z)), math.sin(a + y / muur(z)), .1) for y, z in omtrek]); k._push(mat, P, N, np.asarray(omtrek, float), lin(col), None, earclip(np.asarray(omtrek, float)))
    boog = lambda b, z0, z1, n=9: [(-b, z0), (b, z0)] + [(b * math.cos(t), z1 + b * math.sin(t)) for t in np.linspace(0, math.pi, n)]
    plaat(0, boog(.040, .018, .078), .0030, "Wood", "#8a4b22"); plaat(0, boog(.033, .018, .078), .0050, "Wood", "#2f9f6a")
    for y in (-.020, -.0067, .0067, .020): k.tube([op(0, y, .019, .0056), op(0, y, .106 - abs(y) * .5, .0056)], .0009, "Wood", "#1f6e48", 4)
    k.ball(*op(0, .022, .062, .008), .0042, mat="Metal", col="#f2b632", n=14, m=8); k.lathe([(.0095, 0), (.0095, .002), (0, .002)], "Lamp", "#ffd98a", 16, x=op(0, 0, .092, .006)[0], y=0, z=.090) if False else None
    k.tube([op(0, y, z, .004) for y, z in boog(.043, .018, .078, 13)[2:]], .0050, "Wood", "#c89a63", 8)
    for a in (-1.05, 1.05, 2.5, -2.5):
        raam = [(.024 * math.cos(t), .19 + .024 * math.sin(t)) for t in np.linspace(0, TAU, 25)[:-1]]; plaat(a, raam, .0030, "Lamp", "#ffcf70"); k.tube([op(a, y, z, .004) for y, z in raam], .0045, "Wood", "#c89a63", 8, closed=True)
        k.tube([op(a, -.024, .19, .005), op(a, .024, .19, .005)], .0020, "Wood", "#c89a63", 6); k.tube([op(a, 0, .166, .005), op(a, 0, .214, .005)], .0020, "Wood", "#c89a63", 6)
        for i in range(5): b = op(a, -.024 + .012 * i, .158 + .004 * (i % 2), .012); k.ball(*b, .0075, mat="Satin", col=("#ff9ec4", "#ffe14a", "#ff6b5a")[i % 3], n=10, m=6)
        k.tube([op(a, -.030, .152, .010), op(a, .030, .152, .010)], .0060, "Wood", "#8a4b22", 8)
    # chimney, step, path of pebbles, a lantern that is a berry, a bench of matches
    k.lathe([(.022, -.09), (.022, .055), (.029, .060), (.029, .074), (.019, .074), (.019, .05), (0, .05)], "Stone", "#b9a58c", 20, x=-.12, y=.10, z=H - .03)
    k.prism([(muur(0) + .055 * math.cos(t) - .01, .060 * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, 14)], 0, .014, "Stone", "#cfc4b2", b=.003)
    for i in range(9): k.ball(.27 + i * .055, .018 * math.sin(i * 1.7), .001, .022, .018, .006, "Stone", shade("#cfc4b2", .9 + .03 * (i % 4)), 14, 7)
    for s in (-1, 1): k.tube([(.235, s * .085, 0), (.232, s * .088, .10), (.248, s * .080, .125), (.262, s * .076, .118)], .0030, "Wood", "#6d8f3c", 8, smooth=5); k.ball(.264, s * .0755, .104, .0125, .0125, .0140, "Lamp", "#ff8a4a", 18, 12); k.ball(.264, s * .0755, .117, .006, .006, .003, "Satin", "#4f7a2c", 10, 6)
    with k.at(.05, .235, 0, 1.35):
        for y in (-.010, .0, .010): k.box(-.045, .045, y - .004, y + .004, .030, .034, "Wood", "#e9cf9a", .001)
        for x in (-.036, .036): k.box(x - .003, x + .003, -.012, .012, 0, .030, "Wood", "#c89a63", .001)
    for i, c in enumerate(("#e3261f", "#ffc629", "#2f8fe0", "#ffffff")): P = np.array([[(-.02 - .05 * i + .036 * u, -.245 + .004 * math.sin(u * 6), .125 - .012 * math.sin(math.pi * (i + u) / 4) - .042 * v) for v in np.linspace(0, 1, 4)] for u in np.linspace(0, 1, 5)]); k.grid(P, np.broadcast_to((0, -1., 0), P.shape), P[..., (0, 2)], "Fabric", c); k.grid(P[::-1], np.broadcast_to((0, 1., 0), P.shape), P[..., (0, 2)], "Fabric", c)
    k.tube([(.03, -.245, .128), (-.09, -.245, .112), (-.20, -.245, .128)], .0014, "Fabric", "#efe6d6", 6, smooth=5)
    for x in (.03, -.20): k.tube([(x, -.245, 0), (x, -.245, .134)], .0032, "Wood", "#c89a63", 8)
    return k


def paddohuis_vast():
    """What the map knows of it: stem, cap and step."""
    k = Mesh("los"); H, R = HUIS[2], HUIS[3]; k.lathe([(0, H), (.10, H - .006), (.19, H - .045), (.26, H - .105), (R, H - .205), (R - .012, H - .214), (.13, H - .19), (.14, .24), (.185, 0)], "Gloss", "#d8281e", 40); return k


def paddo_vast(h, r):
    k = Mesh("los"); k.lathe([(0, h), (.30 * r, .985 * h), (.60 * r, .93 * h), (.84 * r, .84 * h), (r, .705 * h), (.96 * r, .69 * h), (.20 * r, .755 * h), (.21 * r, .30 * h), (.36 * r, 0)], "Gloss", "#d8281e", 24); return k


def pluis():
    """A dandelion clock forty centimetres high; the ball of fluff on top is one of its own (KleinPluisbol): it lets go."""
    k = Mesh("KleinPluis"); k.tube([(0, 0, 0), (.008, .004, .15), (0, 0, .36)], .0055, "Leaf", "#8fb456", 10, r1=.0042, smooth=6); k.ball(0, 0, .366, .011, .011, .009, "Leaf", "#6d8f3c", 14, 8)
    for i in range(7):
        a = i * TAU / 7 + .2; L = .16 + .03 * (i % 3); n = 9; P = np.zeros((n, 3, 3)); w = lambda t: .016 * math.sin(math.pi * min(1, .08 + t)) * (1 + .5 * (int(t * 8) % 2))
        for j in range(n):
            t = j / (n - 1); c = np.array((math.cos(a) * L * t, math.sin(a) * L * t, .004 + .050 * math.sin(t * 2.6))); s = np.array((-math.sin(a), math.cos(a), 0)) * w(t); P[j] = c - s, c + (0, 0, -.003), c + s
        k.grid(P, np.broadcast_to((0, 0, 1.), P.shape), P[..., :2], "Leaf", shade("#5f9a34", .9 + .05 * i)); k.grid(P[::-1] - (0, 0, .0006), np.broadcast_to((0, 0, -1.), P.shape), P[..., :2], "Leaf", "#4b7d29")
    return k


def pluisbol():
    k = Mesh("KleinPluisbol"); g = np.random.default_rng(9); k.ball(0, 0, 0, .0075, mat="Leaf", col="#9a7b45", n=12, m=8); n = 96
    for i in range(n):
        z = 1 - 2 * (i + .5) / n; a = i * 2.39996; q = math.sqrt(1 - z * z); d = np.array((q * math.cos(a), q * math.sin(a), z)); e = d * .058; k.tube([tuple(d * .007), tuple(e)], .0006, "Leaf", "#e9e6d2", 4, caps=False)
        u = np.cross(d, (0, 0, 1.) if abs(d[2]) < .9 else (1., 0, 0)); u /= np.linalg.norm(u); v = np.cross(d, u)
        for j in range(7): b = j * TAU / 7 + i; k.tube([tuple(e), tuple(e + (u * math.cos(b) + v * math.sin(b)) * .0135 + d * .006)], .00055, "Lamp", "#fffdf4", 3, r1=.0003, caps=False)
    return k


def dauwdrop():
    """A drop as big as his head, on a bent blade; the blade is its own model."""
    k = Mesh("KleinDauw"); k.ball(0, 0, 0, .0185, .0185, .0200, "Clear", "#dff4ff", 24, 16, ); k.ball(0, 0, -.002, .0150, .0150, .0155, "Frost", "#9fdcff", 20, 12); k.ball(-.006, -.006, .010, .0042, .0036, .0028, "Lamp", WHITE, 10, 6); k.ball(.006, .005, -.010, .0022, .0022, .0016, "Lamp", WHITE, 8, 5); return k


def halm():
    """The blade a drop sits on: the drop at z 0, the ground below."""
    k = Mesh("KleinHalm"); n = 12; P = np.zeros((n, 3, 3))
    for j in range(n):
        t = j / (n - 1); c = np.array((-.050 + .056 * t + .018 * math.sin(t * 3), 0, -.10 + .090 * math.sin(t * 1.75))); w = .0085 * (1 - t ** 3) + .0012; P[j] = c + (0, -w, 0), c - (0, 0, .002), c + (0, w, 0)
    k.grid(P, np.broadcast_to((-.5, 0, .8), P.shape), P[..., :2], "Leaf", "#74b83f"); k.grid(P[::-1], np.broadcast_to((.5, 0, -.8), P.shape), P[..., :2], "Leaf", "#558f2d"); return k


def slak():
    """The bus: a snail of thirty centimetres, with a bench on its shell, a number plate, two lamps on its horns. x ahead, the ground at z 0."""
    k = Mesh("KleinSlak"); huid, h2 = "#c9a27a", "#e6caa2"
    # body: a long soft sole that lifts to a neck
    n, m = 30, 15; P = np.zeros((n, m, 3))
    for i in range(n):
        t = i / (n - 1); x = -.150 + .300 * t; b = .038 * math.sin(math.pi * min(1., .06 + .94 * t ** .8)) ** .6 * (1 - .25 * max(0, t - .7) / .3); h = .012 + .030 * math.sin(math.pi * t) + .034 * max(0., (t - .66) / .34) ** 1.5
        for j in range(m): a = math.pi * j / (m - 1); P[i, j] = (x, b * math.cos(a) * (1.18 if a in (0, math.pi) else 1), h * math.sin(a) ** .7)
    N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1)); N /= np.maximum(1e-9, np.linalg.norm(N, axis=2))[..., None]; N *= np.sign((N * (P - P.mean(1, keepdims=True) * (1, 1, .3))).sum(2))[..., None] + (0,)
    fl = (N[:, m // 2, 2] < 0).any(); C = np.array([[np.array(lin(huid)) * (1 - .35 * (abs(j - m // 2) / (m // 2)) ** 3) for j in range(m)] for i in range(n)]); k.grid(P if not fl else P, np.where(N[..., 2:3] < -.2, -N, N), P[..., :2], "Gloss", C)
    k.ball(.146, 0, .044, .034, .031, .030, "Gloss", h2, 28, 18)
    for s in (-1, 1):
        k.tube([(.150, s * .014, .062), (.166, s * .023, .100), (.178, s * .027, .122)], .0052, "Gloss", h2, 10, r1=.0040, smooth=6); k.ball(.180, s * .028, .128, .0125, .0125, .0135, "Gloss", WHITE, 20, 14); k.ball(.1890, s * .0268, .1290, .0055, .0075, .0085, "Gloss", INK, 14, 10); k.ball(.1938, s * .0245, .1325, .0018, .0024, .0024, "Lamp", WHITE, 8, 6)
        k.tube([(.166, s * .010, .036), (.186, s * .017, .030)], .0042, "Gloss", h2, 8); k.ball(.158, s * .022, .040, .0085, .0060, .0050, "Satin", "#f0a08a", 12, 8)
    k.tube([(.1745 - abs(y) * .35, y, .0375 - .0060 * math.cos(y / .013 * 1.45)) for y in np.linspace(-.013, .013, 9)], .0013, "Satin", "#8a4a35", 6)
    # the shell: a spiral on either side of a wheel, in warm stripes
    for s in (-1, 1):
        Q = []; w = 2.6; q = 90
        for i in range(q):
            t = i / (q - 1); a = -.6 + t * w * TAU; r = .074 * (1 - t) ** 1.05 + .003; Q.append((-.025 - r * math.cos(a) * .92, s * (.012 + .030 * t ** .8), .092 + r * math.sin(a)))
        k.tube(Q, .0225, "Gloss", [np.array(lin("#e9773a")) * (1 - u) + np.array(lin("#ffd27a")) * u for u in np.abs(np.sin(np.linspace(0, 30, q)))] if False else "#e9873f", 14, r1=.004, smooth=0)
        k.tube([(x, y + s * .0205 * (1 - i / 89), z) for i, (x, y, z) in enumerate(Q)], .0042, "Gloss", "#7b3b1c", 6, r1=.001)
    k.ball(-.025, 0, .094, .083, .034, .080, "Gloss", "#d86b2c", 40, 24)
    # bench for two on top, a rail, a flag, and a ladder of matches
    k.box(-.062, .010, -.034, .034, .168, .174, "Wood", "#c0392b", .002); k.box(-.066, -.060, -.034, .034, .172, .204, "Wood", "#c0392b", .002); k.box(-.052, .006, -.028, .028, .174, .180, "Fabric", "#ffd25a", .003)
    for s in (-1, 1): k.tube([(-.058, s * .033, .190), (-.02, s * .033, .200), (.010, s * .033, .186), (.010, s * .033, .172)], .0022, "Metal", "#f2b632", 8, smooth=4); [k.tube([(-.03 + .012 * q, s * .036, .168), (-.03 + .012 * q, s * .058, .100), (-.03 + .012 * q, s * .052, .046)], .0019, "Wood", "#e9cf9a", 6) for q in (-1, 1)]; [k.tube([(-.042, s * (.040 + .0035 * i), .155 - .015 * i), (-.018, s * (.040 + .0035 * i), .155 - .015 * i)], .0016, "Wood", "#e9cf9a", 6) for i in range(7)]
    k.tube([(-.064, 0, .200), (-.066, 0, .262)], .0018, "Wood", "#e9cf9a", 6); k.grid(np.array([[(-.066 - .040 * u, .004 * math.sin(u * 5), .260 - .024 * v) for v in (0, .5, 1)] for u in np.linspace(0, 1, 6)]), np.broadcast_to((0, 1., 0), (6, 3, 3)), np.zeros((6, 3, 2)), "Fabric", "#2f8fe0"); k.grid(np.array([[(-.066 - .040 * u, .004 * math.sin(u * 5), .260 - .024 * v) for v in (0, .5, 1)] for u in np.linspace(1, 0, 6)]), np.broadcast_to((0, -1., 0), (6, 3, 3)), np.zeros((6, 3, 2)), "Fabric", "#2f8fe0")
    return k


def mier():
    """An ant with a crumb: they walk in a row."""
    k = Mesh("KleinMier"); c = "#4a2418"
    k.ball(-.013, 0, .0085, .0085, .0060, .0060, "Gloss", c, 14, 10); k.ball(0, 0, .0080, .0060, .0040, .0042, "Gloss", c, 12, 8); k.ball(.0100, 0, .0095, .0058, .0052, .0050, "Gloss", c, 14, 10)
    for s in (-1, 1):
        k.ball(.0135, s * .0030, .0110, .0014, .0018, .0020, "Gloss", WHITE, 8, 6); k.tube([(.0130, s * .0020, .0130), (.0170, s * .0055, .0170), (.0210, s * .0065, .0160)], .0005, "Satin", c, 5, smooth=4)
        for x, d in ((.003, .006), (0, 0), (-.003, -.006)): k.tube([(x, s * .003, .0080), (x + d * .7, s * .0085, .0115), (x + d * 1.3, s * .0130, 0)], .0007, "Satin", c, 5, smooth=3)
    k.ball(.004, 0, .0205, .0095, .0085, .0070, "Satin", "#f0cf8e", 9, 6); return k


def muisje():
    """Piep, a mouse of his own size with a red scarf, who lives in the house of toadstools. x ahead, on all fours, its feet at z 0; the hips are at (-.018, 0, .016)."""
    k = Mesh("KleinMuisje"); vacht, buik, roze = "#b07f55", "#f3e2c8", "#f2a59b"
    k.ball(-.006, 0, .0215, .0265, .0175, .0172, "Satin", vacht, 36, 24); k.ball(-.004, 0, .0180, .0240, .0148, .0150, "Satin", buik, 28, 18)
    k.ball(.0140, 0, .0275, .0125, .0125, .0125, "Satin", vacht, 24, 16)
    # the head: big, with fat cheeks and a long nose
    k.ball(.0275, 0, .0375, .0160, .0152, .0145, "Satin", vacht, 32, 22); k.ball(.0405, 0, .0335, .0095, .0078, .0070, "Satin", buik, 24, 16)
    for s in (-1, 1):
        k.ball(.0345, s * .0085, .0315, .0070, .0065, .0060, "Satin", buik, 18, 12)
        k.ball(.0205, s * .0165, .0545, .0032, .0125, .0130, "Satin", vacht, 26, 18, yaw=-s * .35); k.ball(.0228, s * .0160, .0542, .0020, .0098, .0103, "Satin", roze, 24, 16, yaw=-s * .35)
        k.ball(.0382, s * .0088, .0418, .0028, .0036, .0044, "Gloss", INK, 16, 12); k.ball(.0406, s * .0090, .0436, .0008, .0012, .0013, "Gloss", WHITE, 8, 6)
        for q in (-1, 0, 1): k.tube([(.0445, s * .0050, .0325), (.0440, s * .0140, .0335 + .0035 * q), (.0410, s * .0225, .0330 + .0065 * q)], .00030, "Satin", WHITE, 5, r1=.00012, smooth=4)
    k.ball(.0500, 0, .0350, .0026, .0032, .0025, "Gloss", "#ef7f80", 14, 10)
    for s in (-1, 1): k.box(.0470, .0482, s * .0008 - .0007, s * .0008 + .0007, .0262, .0300, "Gloss", WHITE, .0003)
    # the tail in a curl, and the scarf with two ends that blow back
    k.tube([(-.030, 0, .0180), (-.043, .004, .0120), (-.056, .002, .0135), (-.067, -.006, .0230), (-.070, -.010, .0330), (-.064, -.010, .0390)], .0023, "Satin", roze, 10, r1=.0008, smooth=8)
    k.tube([(.0165 + .0022 * math.cos(a), .0128 * math.sin(a), .0315 + .0118 * math.cos(a)) for a in np.linspace(0, TAU, 26)[:-1]], .0036, "Fabric", "#e2362b", 10, closed=True)
    for s, l in ((-1, .026), (.4, .021)): k.tube([(.0100, s * .0075, .0410), (.0030, s * .0100, .0440), (.0100 - l, s * .0130, .0425)], .0026, "Fabric", "#e2362b", 8, r1=.0036, smooth=5); k.ball(.0100 - l, s * .0130, .0425, .0018, .0040, .0034, "Fabric", WHITE, 12, 8)
    return k


def muispoot():
    """One leg of the mouse, from the hip down: 13 mm, with a pink foot that points ahead."""
    k = Mesh("KleinMuisPoot"); k.ball(0, 0, -.003, .0062, .0050, .0072, "Satin", "#b07f55", 18, 12); k.tube([(0, 0, -.006), (.0008, 0, -.0105)], .0022, "Satin", "#f2a59b", 8); k.ball(.0032, 0, -.0114, .0058, .0034, .0018, "Satin", "#f2a59b", 16, 10)
    for q in (-1, 0, 1): k.ball(.0084, q * .0019, -.0116, .0018, .0010, .0011, "Satin", "#f2a59b", 8, 6)
    return k


ALL = dict(Muisje=muisje, MuisPoot=muispoot, Paddo=paddo(("#e02a1e", "#fff3dd", "#fbe3c4")), PaddoGeel=paddo(("#ffb01f", "#fff3dd", "#ffe9b8"), naam="PaddoGeel"), Paddohuis=paddohuis, Pluis=pluis, Pluisbol=pluisbol, Dauw=dauwdrop, Halm=halm, Slak=slak, Mier=mier)


def vast():
    """For the map: on their places in the house."""
    gx, gy, gz = GAZON; k = Mesh("los")
    with k.at(gx + HUIS[0], gy + HUIS[1], gz): k.add(paddohuis_vast())
    for x, y, h, r, _ in PADDOS:
        with k.at(gx + x, gy + y, gz): k.add(paddo_vast(h, r))
    return k


if __name__ == "__main__":
    f = lambda v: ("%.4f" % v).rstrip("0") + "f"; gx, gy, gz = GAZON; o = ["// Made by Tools/klein/tuin.py: what stands on the lawn before his house, in metres of the house.",
        "const float TuinPaddo[][5]={%s};      // x, y, height of the cap, its radius, which one" % ",".join("{%s}" % ",".join(f(v) for v in (gx + x, gy + y, h, r, m)) for x, y, h, r, m in PADDOS),
        "const float TuinPluis[][3]={%s};" % ",".join("{%s,%s,%s}" % (f(gx + x), f(gy + y), f(gz)) for x, y in PLUIZEN),
        "const float TuinDauw[][3]={%s};" % ",".join("{%s,%s,%s}" % (f(gx + x), f(gy + y), f(gz + z)) for x, y, z in dauw()),
        "constexpr double TuinX=%.3f,TuinY=%.3f,TuinZ=%.3f,SlakX=%.3f,SlakY=%.3f,PaddohuisHoog=%.3f;" % (gx, gy, gz, SLAK[0], SLAK[1], HUIS[2])]
    (ROOT / "Source/Eiland/IslandKleinTuin.inl").write_text("\n".join(o) + "\n"); print("caps", len(PADDOS), "dandelions", len(PLUIZEN), "drops", len(dauw()))
    for n, x in ALL.items(): m = x(); V = np.concatenate([v for d in m.parts.values() for v in d["P"]]); print("%-11s %6d tris %s .. %s" % (n, m.tris(), V.min(0).round(3), V.max(0).round(3)))
