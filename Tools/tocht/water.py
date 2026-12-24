"""The river and the snow: the raft, its paddle, the otter in front, the rocks to bump off, the jetty; the snowball, the snowmen and their hats.
The raft: x ahead, y to the right, z 0 is .22 above the water; who sits, sits at z .62. The snowball has radius 1. A snowman stands on z 0."""
from basis import *
from spul import area2
HOUT = ("#b98a55", "#a87844", "#c59a63", "#9c6d3d", "#b58450")
TOUW = "#d8c08a"


def stam(p, a, b, r, g, col, ring=True):
    """A log from a to b: a little bent and knotty, with the light rings of its sawn ends."""
    a, b = np.asarray(a, float), np.asarray(b, float); n = 9; t = np.linspace(0, 1, n); d = unit(b - a); z = np.array([0, 0, 1.]) if abs(d[2]) < .9 else np.array([1., 0, 0]); y = unit(np.cross(z, d)); z = np.cross(d, y)
    pad = a + (b - a) * t[:, None] + (np.sin(t * 3.1 + g.uniform(0, 6)) * r * .13)[:, None] * y + (np.sin(t * 2.3 + g.uniform(0, 6)) * r * .10)[:, None] * z
    k = 14; h = np.arange(k) / k * 2 * PI; prof = np.stack([np.cos(h), np.sin(h)], 1) * (r * (1 + .05 * np.sin(h * 3 + g.uniform(0, 6)) + .03 * np.sin(h * 5)))[:, None]
    p.sweep(pad, prof, "hout", rgb(col), True, False, False, hard=80, scale=1 + .05 * np.sin(t * 9 + g.uniform(0, 6)))
    if ring:
        for e, q in ((-1, pad[0]), (1, pad[-1])):
            R = along((0, 0, 0), d * e); s = Part(); s.lathe([(r * .99, -.02), (r * .93, .025), (r * .70, .03)], "hout", rgb("#8a5f36"), k, hard=80); s.lathe([(r * .70, .03), (r * .45, .034)], "hout", rgb("#e6c890"), k); s.lathe([(r * .45, .034), (r * .40, .034)], "hout", rgb("#b98a55"), k); s.lathe([(r * .40, .034), (0, .036)], "hout", rgb("#ecd3a0"), k); p.put(s, [q], R=R)


def wikkel(p, at, langs, r, keer=4, dik=.024, col=TOUW):
    """A rope wound round something of radius r that runs along `langs`."""
    R = along((0, 0, 0), langs); t = np.linspace(0, keer * 2 * PI, keer * 14 + 1); P = np.column_stack([np.cos(t) * (r + dik * .7), np.sin(t) * (r + dik * .7), (t / (keer * 2 * PI) - .5) * keer * dik * 2.05]) @ R.T + np.asarray(at, float)
    p.pipe(P, dik, "stof", rgb(col), 6)


def vlot():
    p = Part(); g = np.random.default_rng(4); L = (3.7, 4.3, 4.0, 4.6, 4.1, 4.4, 3.8)
    for i, l in enumerate(L):
        y = (i - 3) * .335; stam(p, (-l * .5 - .02, y, -.01), (l * .5, y, -.01 + .10 * (i % 2 == 1)), .172, g, HOUT[i % 5])
    for x in (-1.35, .0, 1.35):
        stam(p, (x, -1.42, .235), (x, 1.42, .235), .085, g, "#8a5f36")
        for i in range(7): wikkel(p, (x + .0, (i - 3) * .335, .11), (1, 0, 0), .185, 3, .02)
    # Fat barrels on both sides carry it: red and yellow, with bands.
    for e in (-1, 1):
        for x, c in ((-.95, "#e4502e"), (.95, "#f2b62c")):
            q = Part(); q.lathe([(0, -.62), (.20, -.62), (.215, -.55), (.265, -.30), (.28, 0), (.265, .30), (.215, .55), (.20, .62), (0, .62)], "verf", rgb(c), 22, hard=50)
            for z in (-.40, .40): q.lathe([(.243, z - .05), (.268, z - .045), (.268, z + .045), (.243, z + .05)], "metaal", rgb("#6a7074"), 22)
            p.put(q, [(x, e * 1.36, .0)], R=roty(PI / 2)); wikkel(p, (x + .16, e * 1.34, .02), (1, 0, 0), .30, 3, .022); wikkel(p, (x - .16, e * 1.34, .02), (1, 0, 0), .30, 3, .022)
    # Round the nose a soft bumper of old tyres.
    for y, a in ((-.86, -.42), (.0, 0.), (.86, .42)):
        q = Part(); t = np.linspace(0, 2 * PI, 25)[:-1]; q.pipe(np.column_stack([np.cos(t) * .27, np.sin(t) * .27, 0 * t]), .115, "stof", rgb("#3a3d42"), 12, loop=True); p.put(q, [(2.16 - .22 * abs(y), y, .10)], R=rotz(a) @ roty(PI / 2)); wikkel(p, (2.10 - .22 * abs(y), y, .37), (0, 1, 0), .12, 3, .02)
    # Four sawn-off trunks to sit on, each with a cushion of its own.
    for k, (x, y, c) in enumerate(((.35, -.58, "#2f9fd8"), (.35, .58, "#f08a2c"), (-.75, -.58, "#57b34a"), (-.75, .58, "#e25a9a"))):
        p.lathe([(.235, .14), (.215, .30), (.225, .50), (.20, .515), (0, .515)], "hout", rgb("#8f6238"), 16, (x, y, 0), hard=50); p.lathe([(0, .50), (.20, .505), (.235, .545), (.235, .575), (.20, .605), (0, .615)], "stof", rgb(c), 20, (x, y, 0), hard=80); p.lathe([(.237, .553), (.247, .56), (.237, .567)], "stof", rgb("#fff4dc"), 20, (x, y, 0), hard=80)
    # Behind: a mast with a lantern and a flag with the otter's paw.
    stam(p, (-1.62, 0, .1), (-1.66, 0, 2.7), .055, g, "#8a5f36"); wikkel(p, (-1.63, 0, .34), (0, 0, 1), .06, 5, .02)
    u = np.linspace(0, 1, 13); v = np.linspace(0, 1, 6); U, Vv = np.meshgrid(u, v, indexing="ij"); W = .10 * np.sin(U * 6.5 + Vv) * U ** .7
    vlag = np.stack([-1.70 - U * 1.05, W, 2.62 - .66 * Vv * (1 - .10 * U) - .10 * U], 2); p.sheet(vlag, "stof", rgb("#22a6a0"), two=True)
    def op(uu, vv, e): i = np.array([-1.70 - uu * 1.05, .10 * np.sin(uu * 6.5 + vv) * uu ** .7 + e * .006, 2.62 - .66 * vv * (1 - .10 * uu) - .10 * uu]); return i
    for e in (-1, 1):
        for (cu, cv, ru, rv) in ((.50, .62, .15, .17), (.34, .34, .055, .08), (.45, .24, .055, .085), (.56, .24, .055, .085), (.67, .34, .055, .08)):
            a = np.linspace(0, 2 * PI, 17)[:-1]; P = np.concatenate([[op(cu, cv, e)], [op(cu + ru * math.cos(q), cv + rv * math.sin(q), e) for q in a]]); T = np.array([[0, 1 + i, 1 + (i + 1) % 16] for i in range(16)]); n = np.cross(P[T[0, 1]] - P[0], P[T[0, 2]] - P[0]); T = T if n[1] * e > 0 else T[:, ::-1]; p.add("stof", P, T, None, None, rgb("#fff4dc"))
    p.pipe(np.array([[-1.63, 0, 1.55], [-1.45, 0, 1.62], [-1.36, 0, 1.56], [-1.36, 0, 1.46]]), .018, "metaal", rgb("#4a5054"), 8)
    p.lathe([(0, 1.12), (.10, 1.12), (.105, 1.15), (.08, 1.16)], "metaal", rgb("#c9803c"), 12, (-1.36, 0, 0)); p.lathe([(.075, 1.16), (.095, 1.26), (.075, 1.36)], "kristal", np.array([1., .74, .30, .10], np.float32), 12, (-1.36, 0, 0), hard=80); p.lathe([(.09, 1.36), (.10, 1.38), (.03, 1.46), (0, 1.46)], "metaal", rgb("#c9803c"), 12, (-1.36, 0, 0))
    # Luggage: a rolled blanket, a basket with apples.
    p.cyl((-1.28, -.95, .36), (-1.28, -.35, .36), .13, "stof", rgb("#c8452e"), 18); wikkel(p, (-1.28, -.80, .36), (0, 1, 0), .13, 2, .015); wikkel(p, (-1.28, -.50, .36), (0, 1, 0), .13, 2, .015)
    p.lathe([(0, .22), (.15, .22), (.20, .42), (.215, .43), (.20, .445), (.17, .40), (0, .38)], "hout", rgb("#c79a55"), 16, (-1.30, .70, 0), hard=60)
    for i in range(7): p.ball((-1.30 + .10 * math.cos(i * .9) * (i > 0), .70 + .10 * math.sin(i * .9) * (i > 0), .43 + .03 * (i == 0)), .055, "verf", rgb(("#d8302a", "#8fbf3a")[i % 3 == 1]), 10, 6)
    # A post for the otter in front.
    p.lathe([(.16, .12), (.15, .40), (.16, .42), (0, .425)], "hout", rgb("#8f6238"), 16, (1.62, 0, 0), hard=50)
    return p


def peddel():
    """A paddle: the grip at the origin where his hands are, the blade down along -z."""
    p = Part(); p.cyl((0, 0, .42), (0, 0, -.95), .02, "hout", rgb("#c59a63"), 10); p.cyl((0, -.09, .43), (0, .09, .43), .024, "verf", rgb("#e4502e"), 10)
    f = geo.Field(); f.ell(np.array([0, 0, -1.22]), np.array([.022, .125, .30]), k=.02); f.ell(np.array([0, 0, -1.02]), np.array([.022, .07, .16]), k=.05); V, T, N, op = klei(f, .012, 1500, 1.); c = np.where((np.abs(V[:, 2] + 1.30) < .07)[:, None], kleur("#fff4dc"), kleur("#e4502e")); huid(p, "verf", V, T, N, np.column_stack([c, np.ones(len(V))])); return p


def pels(V, open_, basis_, buik, waar, seed=2):
    """Fur: two colours, a little uneven, darker in the folds."""
    n = Ruis(seed); c = meng(kleur(basis_), kleur(buik), waar) * (.90 + .16 * n(V, .06, 2)[:, None]) * (.50 + .50 * open_)[:, None]; return np.column_stack([np.clip(c, 0, 1), np.ones(len(V))])


def otterlijf():
    """The otter sits on his post, z 0 is the wood under him, looks along x. A yellow life jacket. His head and arms are apart."""
    q = lambda *v: np.array(v, float); f = geo.Field()
    f.tube([q(-.06, 0, .10), q(-.03, 0, .30), q(.0, 0, .52)], [.17, .165, .12], k=.06)
    for e in (-1, 1): f.ell(q(.08, e * .12, .07), q(.15, .08, .075), k=.05); f.ell(q(.24, e * .13, .035), q(.075, .055, .03), k=.03)
    f.tube([q(-.14, 0, .08), q(-.36, .03, .05), q(-.56, .10, .06), q(-.72, .16, .12)], [.085, .065, .045, .018], k=.05)
    V, T, N, op = klei(f, .014, 7000, 1.); p = Part(); huid(p, "vacht", V, T, N, pels(V, op, "#7a4d2e", "#e2bf92", ramp(V[:, 0], .06, .13) * (V[:, 2] > .1) * ramp(.12 - np.abs(V[:, 1]), 0, .06)))
    f = geo.Field(); f.tube([q(-.045, 0, .21), q(-.02, 0, .44)], [.205, .175], k=.05); f.tube([q(.4, 0, .1), q(.12, 0, .30), q(.10, 0, .7)], [.035, .035, .05], k=.02, cut=True); f.ell(q(0, 0, .60), q(.15, .15, .14), k=.03, cut=True); f.ell(q(-.03, 0, .06), q(.3, .3, .10), k=.02, cut=True)
    for e in (-1, 1): f.ell(q(.02, e * .20, .38), q(.09, .10, .085), k=.02, cut=True)
    V, T, N, op = klei(f, .013, 4500, 1.); c = kleur("#ffb52a") * (.6 + .4 * op)[:, None]; huid(p, "stof", V, T, N, np.column_stack([c, np.ones(len(V))]))
    t = np.linspace(0, 2 * PI, 29)[:-1]; R = np.column_stack([np.cos(t) * .206 - .032, np.sin(t) * .206, 0 * t + .285]); p.sweep(R, np.array([(-.012, -.020), (.008, -.020), (.008, .020), (-.012, .020)]), "stof", rgb("#e4502e"), loop=True, up=np.tile([0, 0, 1.], (28, 1))); p.box(.165, .186, -.034, .034, .258, .312, "metaal", rgb("#d8dadb"), .006); return p


def otterkop():
    """His head: the neck at the origin."""
    q = lambda *v: np.array(v, float); f = geo.Field(); f.ell(q(.02, 0, .13), q(.155, .150, .125), k=.03); f.ell(q(.14, 0, .095), q(.085, .092, .065), k=.05); f.tube([q(-.01, 0, -.04), q(0, 0, .08)], [.10, .10], k=.05)
    for e in (-1, 1): f.ell(q(.165, e * .042, .088), q(.052, .050, .040), k=.02); f.ell(q(-.04, e * .128, .20), q(.032, .032, .036), k=.02); f.ell(q(-.015, e * .140, .205), q(.018, .018, .022), k=.01, cut=True)
    f.tube([q(.215, -.05, .052), q(.19, 0, .036), q(.215, .05, .052)], [.010, .012, .010], k=.01, cut=True)
    V, T, N, op = klei(f, .009, 8000, 1.); p = Part(); huid(p, "vacht", V, T, N, pels(V, op, "#7a4d2e", "#ecd0a6", ramp(.115 - V[:, 2], 0, .03) * ramp(V[:, 0], .03, .10)))
    for e in (-1, 1):
        p.ball((.140, e * .068, .168), .030, "oogwit", rgb("#17110d"), 14, 10); p.ball((.163, e * .066, .180), .009, "verf", rgb("#ffffff"), 8, 6)
        for k in range(3): p.cyl((.18, e * .075, .085 - .012 * k), (.20, e * .19, .10 - .035 * k), .0022, "verf", rgb("#f4ead8"), 4, r2=.0008)
    p.lathe([(0, -.022), (.030, -.012), (.034, .006), (.022, .020), (0, .024)], "oogwit", rgb("#1c1310"), 14, (.222, 0, .118), hard=80)
    p.box(.200, .212, -.018, .018, .040, .062, "verf", rgb("#ffffff"), .004); return p


def otterarm():
    """One arm (the other is this one turned): the shoulder at the origin, the paw along x."""
    q = lambda *v: np.array(v, float); f = geo.Field(); f.tube([q(0, 0, 0), q(.13, 0, -.02), q(.24, 0, .0)], [.046, .040, .034], k=.02); f.ell(q(.265, 0, .0), q(.042, .042, .026), k=.02)
    for a in (-.5, 0, .5): f.ell(q(.305, .028 * a * 2, .0), q(.018, .013, .012), k=.01)
    V, T, N, op = klei(f, .008, 1800, 1.); p = Part(); huid(p, "vacht", V, T, N, pels(V, op, "#7a4d2e", "#4a2e1c", ramp(V[:, 0], .24, .28))); return p


def kei(seed):
    """A rock in the river, round and wet, a cushion of moss on top; radius 1 at the water (z 0)."""
    g = np.random.default_rng(seed); q = lambda *v: np.array(v, float); f = geo.Field(); f.ell(q(0, 0, -.18), q(.86, .80, .82), k=.2)
    for _ in range(5): a = g.uniform(0, 6.28); f.ell(q(.42 * math.cos(a), .42 * math.sin(a), g.uniform(-.5, .15)), q(*g.uniform(.38, .6, 3)), k=.22)
    f.ell(q(0, 0, -1.3), q(1.15, 1.1, .9), k=.3); V, T, N, op = klei(f, .05, 2600, 1.); n = Ruis(seed + 5); V = V + N * (.05 * n(V, .55, 3) + .02 * n(V, .16, 2))[:, None]
    mos = ramp(N[:, 2] + .25 * n(V, .35, 2), .45, .72) * ramp(V[:, 2], .12, .3); c = meng(meng(kleur("#7d8186"), kleur("#a09a90"), .5 + .5 * n(V, .4, 2)), kleur("#6f9a35"), mos) * (.55 + .45 * op)[:, None] * (1 - .45 * ramp(.16 - V[:, 2], 0, .12))[:, None]; p = Part(); huid(p, "grond", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))])); return p


def steiger():
    """The jetty of the raft: a round floor of planks of 2.6 m on posts with rope between, a barrel, a sign with two paddles. x: to the water."""
    p = Part(); g = np.random.default_rng(9)
    for i in range(13):
        y = (i - 6) * .40; h = math.sqrt(max(.2, 2.62 ** 2 - y * y)) + g.uniform(-.05, .05); p.box(-h, h + (.25 if abs(y) < 1.3 else 0), y - .185, y + .185, -.09, 0., "hout", rgb(HOUT[int(g.integers(5))]), .012)
    for a in (35, 90, 145, 180, 215, 270, 325):
        x, y = 2.45 * math.cos(math.radians(a)), 2.45 * math.sin(math.radians(a)); stam(p, (x, y, -3.2), (x * 1.01, y * 1.01, .98), .10, g, "#8a5f36"); wikkel(p, (x, y, .80), (0, 0, 1), .10, 4, .018); p.ball((x * 1.01, y * 1.01, 1.03), .085, "verf", rgb(("#e4502e", "#f2b62c", "#2f9fd8")[int(a) % 3]), 12, 8)
    lijst = [(35, 90), (90, 145), (215, 270), (270, 325)]
    for a, b in lijst:
        A, B = [np.array([2.47 * math.cos(math.radians(k)), 2.47 * math.sin(math.radians(k)), .80]) for k in (a, b)]; t = np.linspace(0, 1, 11)[:, None]; p.pipe(A + (B - A) * t - np.array([0, 0, .8]) * t * (1 - t), .022, "stof", rgb(TOUW), 7)
    # The sign: a round board, on it two crossed paddles.
    stam(p, (-1.9, 1.45, -.05), (-1.95, 1.47, 2.5), .07, g, "#8a5f36"); s = Part(); s.lathe([(0, 0), (.50, 0), (.52, .03), (.52, .06), (.50, .09), (0, .09)], "verf", rgb("#2f9fd8"), 28); s.lathe([(.44, .0901), (.47, .096), (.50, .0901)], "verf", rgb("#fff4dc"), 28)
    for e in (-1, 1): s.put(peddel(), [(0, .0, .11 + .03 * (e > 0))], R=rotz(e * .7) @ np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]) , scale=.52)
    p.put(s, [(-1.86, 1.47, 2.2)], R=roty(PI / 2)); p.put(s, [(-2.0, 1.47, 2.2)], R=rotz(PI) @ roty(PI / 2)); return p


def bal():
    """The snowball, radius 1: lumps, tracks where snow rolled on. His head comes out at +z, his boots at -z."""
    n = Ruis(41); f = geo.Field(); q = lambda *v: np.array(v, float); f.ell(q(0, 0, 0), q(.97, .97, .97)); g = np.random.default_rng(3)
    for _ in range(26): d = unit(g.normal(size=3)); f.ell(d * .84, np.full(3, g.uniform(.14, .26)), k=.10)
    V, T, N, op = klei(f, .035, 9000, 1.); r = np.linalg.norm(V, axis=1); V = V * (1 + (.022 * n(V, .30, 3) + .010 * n(V, .09, 2)) / np.maximum(r, .1))[:, None]
    c = meng(kleur("#ffffff"), kleur("#bcd6f2"), .75 * (1 - op) + .18 * (n(V, .25, 2) > .25)); p = Part(); huid(p, "sneeuw", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))])); return p


def sneeuwpop():
    """A snowman of 1.7 m, looks along x: three balls, twigs, coal, a carrot, a scarf; the hats are apart."""
    n = Ruis(8); f = geo.Field(); q = lambda *v: np.array(v, float); f.ell(q(0, 0, .42), q(.50, .50, .46), k=.03); f.ell(q(0, 0, 1.03), q(.36, .36, .34), k=.04); f.ell(q(0, 0, 1.50), q(.26, .26, .25), k=.03); V, T, N, op = klei(f, .035, 4200, 1.); V = V + N * (.012 * n(V, .2, 2))[:, None]
    p = Part(); huid(p, "sneeuw", V, T, N, np.column_stack([meng(kleur("#ffffff"), kleur("#bcd6f2"), .7 * (1 - op)), np.ones(len(V))]))
    p.cyl((.23, 0, 1.49), (.52, .01, 1.46), .045, "verf", rgb("#f0812a"), 10, r2=.006)
    for e in (-1, 1): p.ball((.215, e * .09, 1.58), .032, "verf", rgb("#1d1d20"), 10, 6); p.pipe(np.array([[0, e * .33, 1.10], [.05, e * .58, 1.26], [.08, e * .78, 1.42]]), .018, "hout", rgb("#5b4028"), 6); p.pipe(np.array([[.06, e * .64, 1.31], [.12, e * .76, 1.27]]), .011, "hout", rgb("#5b4028"), 5)
    for k in range(5): a = (k - 2) * .30; p.ball((.245 - .02 * abs(k - 2), .10 * math.sin(a) * 1.6, 1.405 + .02 * abs(k - 2)), .016, "verf", rgb("#1d1d20"), 8, 5)
    for z in (.93, 1.08, 1.20): p.ball((.365 - .3 * (z - 1.05) ** 2, 0, z), .028, "verf", rgb("#1d1d20"), 8, 5)
    t = np.linspace(0, 2 * PI, 25)[:-1]; p.pipe(np.column_stack([.235 * np.cos(t), .235 * np.sin(t), 1.30 + .02 * np.cos(t)]), .055, "stof", rgb("#d8302a"), 10, loop=True); p.sweep(np.array([[.22, .12, 1.29], [.36, .15, 1.12], [.38, .16, .92]]), np.array([(-.06, -.018), (.06, -.018), (.06, .018), (-.06, .018)]), "stof", rgb("#d8302a")); return p


def hoed():
    """One hat for all: a woollen cap with a pompon, white: the game gives it its colour. It sits on a head of radius .25 with its rim at z 0."""
    p = Part(); w = np.array([1, 1, 1, .96], np.float32); z_ = np.array([.62, .62, .62, .96], np.float32)
    p.lathe([(.235, -.02), (.275, -.01), (.285, .035), (.27, .075), (.245, .08)], "wol", z_, 20, hard=80); p.lathe([(.25, .07), (.24, .15), (.19, .25), (.10, .32), (0, .34)], "wol", w, 20, hard=80); p.ball((0, 0, .37), .075, "wol", w, 12, 8); return p


def maak():
    return dict(Vlot=vlot, Peddel=peddel, OtterLijf=otterlijf, OtterKop=otterkop, OtterArm=otterarm, Kei0=lambda: kei(1), Kei1=lambda: kei(2), Kei2=lambda: kei(3), Steiger=steiger, Bal=bal, Pop=sneeuwpop, Hoed=hoed)
