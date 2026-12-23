"""What stands loose in the volcano: the cart of the mine train, the little sparks, the singing crystals, the round stone that is the lift, a torch.
The cart: x ahead, y to the right, z above the rails. A spark: looks along x, stands on z 0, half a metre high."""
from basis import *
HOUT = ("#9a6238", "#86532e", "#a87044")
IJZER, KOPER = "#4a5054", "#c9803c"


def wielen(p):
    for x in (-.58, .58):
        p.cyl((x, -.56, .22), (x, .56, .22), .045, "metaal", rgb(IJZER), 8)
        for e in (-1, 1):
            p.cyl((x, e * .36, .22), (x, e * .49, .22), .20, "metaal", rgb("#6a7074"), 20); p.cyl((x, e * .33, .22), (x, e * .365, .22), .25, "metaal", rgb(IJZER), 20); p.cyl((x, e * .49, .22), (x, e * .53, .22), .07, "metaal", rgb(KOPER), 10)


def kar(kop=False):
    p = Part(); g = np.random.default_rng(21 + kop); wielen(p)
    p.boxes([[-1.0, 1.0, e * .30 - .06, e * .30 + .06, .30, .42] for e in (-1, 1)], "hout", rgb("#5e3f28"), .02)
    # The tub: planks that lean outwards, bands of iron with rivets, a rounded copper edge.
    lijn = lambda s: [np.array([-.92 - .10 * s, -.56 - .13 * s]), np.array([.92 + .10 * s, -.56 - .13 * s]), np.array([.92 + .10 * s, .56 + .13 * s]), np.array([-.92 - .10 * s, .56 + .13 * s])]
    h = lambda z: (z - .42) / .74
    p.box(-.92, .92, -.56, .56, .40, .47, "hout", rgb("#7a5132"), .01)
    for k in range(4):
        zs = np.linspace(.42, 1.16, 5)
        for a, b in zip(zs[:-1], zs[1:]):
            o0, o1 = lijn(h(a) * 1.), lijn(h(b - .012) * 1.); i, j = k, (k + 1) % 4; uitw = unit(np.array([*((o0[i] + o0[j]) / 2), 0.]) * ((0, 1, 0) if k in (0, 2) else (1, 0, 0))); d = uitw * .055
            P = np.array([[*o0[i], a], [*o0[j], a], [*o1[j], b - .012], [*o1[i], b - .012]]); Q = np.concatenate([P, P - d]); T = np.array([[0, 1, 2], [0, 2, 3], [4, 6, 5], [4, 7, 6], [3, 2, 6], [3, 6, 7], [0, 5, 1], [0, 4, 5]])
            c = np.array([*np.clip(kleur("#c8452e" if not kop else "#2f8f7d") * g.uniform(.86, 1.1), 0, 1), 1.], np.float32); p.add("verf", Q, T, None, None, c)
    for x in (-.62, .62):
        for e in (-1, 1):
            f = lambda z: np.array([x, e * (.575 + .13 * h(z)), z]); p.sweep(np.array([f(.44), f(1.15)]), np.array([(-.05, -.012), (.05, -.012), (.05, .018), (-.05, .018)]), "metaal", rgb(IJZER), up=np.array([[0, e, 0.]] * 2))
            for z in (.55, .80, 1.05): p.ball(f(z) + (0, e * .02, 0), .022, "metaal", rgb(KOPER), 8, 5)
    rand = np.array([[*q, 1.165] for q in lijn(1.)]); hoekig = []
    for i in range(4):
        a, b, c = rand[i - 1], rand[i], rand[(i + 1) % 4]; u, v = unit(a - b), unit(c - b)
        hoekig += [b + u * .14, b + (u + v) * .045, b + v * .14]
    p.pipe(np.array(hoekig), .042, "metaal", rgb(KOPER), 10, loop=True)
    # Two seats with red cushions side by side, a bar to hold on to.
    p.box(-.62, -.30, -.56, .56, .47, .60, "hout", rgb(HOUT[0]), .02)
    for e in (-1, 1):
        p.box(-.60, .02, e * .285 - .245, e * .285 + .245, .52, .64, "stof", rgb("#e8b23a"), .05); p.box(-.74, -.60, e * .285 - .245, e * .285 + .245, .60, 1.10, "stof", rgb("#e8b23a"), .05)
    p.pipe(np.array([[.42, -.60, .98], [.40, -.56, 1.20], [.40, 0, 1.24], [.40, .56, 1.20], [.42, .60, .98]]), .03, "metaal", rgb("#d8dadb"), 10)
    # A lamp at every corner behind; a hook.
    p.cyl((-1.05, 0, .36), (-1.28, 0, .36), .035, "metaal", rgb(IJZER), 8); p.cyl((1.05, 0, .36), (1.28, 0, .36), .035, "metaal", rgb(IJZER), 8)
    if kop:
        # The first one is a little dragon: snout, nostrils, round eyes that shine, ears, teeth.
        f = geo.Field(); q = lambda *v: np.array(v, float)
        f.ell(q(1.22, 0, .86), q(.44, .46, .30), k=.10); f.ell(q(1.62, 0, .78), q(.30, .38, .20), k=.14)
        for e in (-1, 1):
            f.ell(q(1.80, e * .19, .93), q(.10, .10, .08), k=.05); f.ell(q(1.86, e * .19, .96), q(.05, .045, .04), k=.02, cut=True); f.ell(q(1.20, e * .27, 1.16), q(.20, .17, .17), k=.05); f.tube([q(1.02, e * .36, 1.10), q(.86, e * .56, 1.34), q(.70, e * .62, 1.58)], [.11, .075, .015], k=.05)
            f.tube([q(1.90, e * .10, .70), q(1.62, e * .36, .70), q(1.30, e * .44, .80), q(1.18, e * .42, .92)], [.018, .022, .022, .012], k=.015, cut=True)
        f.tube([q(1.02, 0, 1.12), q(1.0, 0, 1.36)], [.07, .012], k=.05)
        V, T, N, op = klei(f, .021, 14000, 1.); c = meng(kleur("#37a58f"), kleur("#a8dc8c"), ramp(.80 - V[:, 2], 0, .16)); c = c * (.55 + .45 * op)[:, None]; huid(p, "verf", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))]))
        for e in (-1, 1):
            p.ball((1.30, e * .29, 1.19), .135, "kristal", np.array([1., .82, .35, .15], np.float32), 16, 10); p.ball((1.405, e * .31, 1.20), .058, "metaal", rgb("#141414"), 12, 8)
            for x in (1.80, 1.62): p.cyl((x, e * (.18 if x > 1.7 else .31), .72), (x, e * (.18 if x > 1.7 else .31), .62), .035, "verf", rgb("#fff6e0"), 8, r2=.004)
    else:
        p.cyl((1.02, 0, .84), (1.10, 0, .84), .17, "metaal", rgb(KOPER), 18); p.cyl((1.10, 0, .84), (1.12, 0, .84), .13, "kristal", np.array([1., .8, .4, .2], np.float32), 18)
    return p


def vonk(k):
    """A drop of fire with big eyes and little feet. Three colours."""
    a, b = (("#ffd23a", "#ff6a1c"), ("#8ff4ff", "#2f9cff"), ("#ffc2f0", "#e04bd0"))[k]
    f = geo.Field(); q = lambda *v: np.array(v, float)
    f.ell(q(0, 0, .22), q(.19, .20, .18), k=.05); f.tube([q(-.01, 0, .32), q(-.03, .01, .43), q(-.075, .0, .51), q(-.05, -.01, .58)], [.135, .085, .042, .006], k=.05)
    f.tube([q(-.05, .10, .33), q(-.09, .14, .43)], [.05, .006], k=.04); f.tube([q(-.05, -.10, .33), q(-.10, -.13, .40)], [.045, .006], k=.04)
    for e in (-1, 1): f.ell(q(.05, e * .085, .035), q(.075, .05, .035), k=.02); f.tube([q(.02, e * .18, .22), q(.06, e * .245, .26)], [.035, .02], k=.03)
    f.tube([q(.185, -.055, .175), q(.200, 0, .155), q(.185, .055, .175)], [.010, .013, .010], k=.008, cut=True)
    V, T, N, op = klei(f, .012, 5200, 1.); h = ramp(V[:, 2], .02, .52); c = meng(kleur(b), kleur(a), h); c = c * (.75 + .25 * op)[:, None]
    p = Part(); huid(p, "vonk", V, T, N, np.column_stack([np.clip(c, 0, 1), 1 - (.35 + .5 * h)]))
    for e in (-1, 1): p.ball((.150, e * .078, .265), .058, "oogwit", rgb("#ffffff"), 14, 10); p.ball((.193, e * .072, .268), .032, "oogwit", rgb("#151015"), 12, 8); p.ball((.218, e * .062 + .008, .282), .011, "oogwit", rgb("#ffffff"), 8, 6)
    return p


def kristalgroot():
    """A big singing crystal: white, because the game gives each its colour and its light. On a foot of rock, 2.6 m high."""
    p = Part(); g = np.random.default_rng(31); tros(p, (0, 0, .15), (0, 0, 1), 2.6, 7, "#ffffff", 77, .50, "klank", .6, .19); from hal import kei, ROTS, ROTS2
    for i in range(11): h = i * .571; r = g.uniform(.75, 1.05); kei(p, (math.cos(h) * r, math.sin(h) * r, -.1), g.uniform(.24, .42), g, ROTS if i % 2 else ROTS2)
    return p


def kristalklein():
    p = Part(); g = np.random.default_rng(32); tros(p, (0, 0, .05), (0, 0, 1), 1.15, 5, "#ffffff", 78, .48, "klank", .6, .19); return p


def schijf():
    """The round stone: rings, a big arrow up cut into it that glows, a border of runes; it lies in a ring of basalt that stays behind."""
    p = Part(); R = 4.15; k = np.array([*kleur("#8d7d74"), 1.], np.float32); vuur = np.array([1., .62, .18, .05], np.float32)
    p.lathe([(0, -1.3), (1.6, -1.25), (3.2, -.95), (3.95, -.55), (R, -.45), (R, -.06), (R - .06, 0.)], "rots", k, 48); p.lathe([(R - .06, 0), (3.72, 0.), (3.68, -.05), (3.40, -.05), (3.36, 0), (2.62, 0), (2.60, -.04), (2.52, -.04), (2.50, 0), (0, 0)], "rots", np.array([*kleur("#9a8a80"), 1.], np.float32), 48)
    for i in range(24):
        a = i * 2 * PI / 24; M = rotz(a); t = Part(); g = np.random.default_rng(i); t.box(3.43, 3.65, -.13, .13, -.05, .004, "rots", vuur, 0.) if i % 3 else t.box(3.43, 3.65, -.30, .30, -.05, .004, "rots", vuur, 0.); p.put(t, [(0, 0, 0)], R=M)
    pijl = np.array([(1.9, 0.), (.25, 1.55), (.25, .62), (-1.7, .62), (-1.7, -.62), (.25, -.62), (.25, -1.55)]); p.plate(pijl if area2(pijl) > 0 else pijl[::-1], (), .006, 0., "rots", vuur, under=False)
    return p


def area2(r):
    return .5 * float(np.sum(r[:, 0] * np.roll(r[:, 1], -1) - np.roll(r[:, 0], -1) * r[:, 1]))


def fakkel():
    """A torch of crystal in an iron hand, against a wall: x away from the wall."""
    p = Part(); p.box(-.05, .03, -.12, .12, -.3, .3, "metaal", rgb(IJZER), .02); p.pipe(np.array([[0, 0, -.15], [.22, 0, -.18], [.34, 0, .0]]), .035, "metaal", rgb(IJZER), 8); p.lathe([(.05, 0.), (.09, .06), (.14, .22), (.16, .24), (.12, .24), (0, .20)], "metaal", rgb(KOPER), 12, (.34, 0, 0)); tros(p, (.34, 0, .2), (.1, 0, 1), .62, 5, ["#ffb648", "#ff8a3c"], 5, .5, "kristal", .9, .20); return p


def pijl():
    """The arrow of a beginning: thick and round, points down (its tip at z 0), 3 m high, looks along x and -x. White: the game gives it its colour."""
    f = geo.Field()
    def staaf(P, R): f.tube([np.array([0, *p], float) for p in P], R, k=.16)
    staaf([(0, .34), (.84, 1.22)], [.27, .24]); staaf([(0, .34), (-.84, 1.22)], [.27, .24]); staaf([(.84, 1.22), (-.84, 1.22)], [.24, .24]); staaf([(0, .75), (0, 2.66)], [.42, .40]); staaf([(-.2, 1.2), (-.2, 2.62)], [.30, .28]); staaf([(.2, 1.2), (.2, 2.62)], [.30, .28])
    V, T, N, op = klei(f, .035, 5200, 1.); V = V * (.72, 1, 1); N = unit(N * (1 / .72, 1, 1)); p = Part(); huid(p, "klank", V, T, N, np.column_stack([np.ones((len(V), 3)) * (.80 + .20 * op)[:, None], np.full(len(V), .55)])); return p


def poot():
    """One print of her paw, 2.4 m: pads burnt into the ground that still glow a little in the cracks, a rim of pushed-up earth. Looks along x, lies on z 0."""
    p = Part(); n = Ruis(8)
    def kussen(x, y, a, b, h):
        q = Part(); q.lathe([(1.0, -.5), (1.02, .25), (.97, .50), (.90, .56), (.82, .42), (.74, .24), (.55, .18), (.25, .26), (0, .28)], "grond", rgb("#6d5a48"), 22, hard=80)
        p.put(q, [(x, y, 0)], R=rotz(h), scale=np.array([[a, b, .11]])); r = Part(); r.lathe([(.80, .0), (.72, .34), (.50, .30), (.22, .34), (0, .36)], "grond", np.array([*kleur("#3a1a10"), .72], np.float32), 20, hard=80); p.put(r, [(x, y, 0)], R=rotz(h), scale=np.array([[a, b, .11]]))
    kussen(-.35, 0, .78, .86, 0.)
    for y, x, h in ((-.86, .42, -.45), (-.32, .78, -.12), (.30, .80, .12), (.84, .46, .42)):
        kussen(x, y, .36, .27, h); d = np.array([math.cos(h), math.sin(h)]); q = Part(); q.lathe([(1., -.4), (.86, .5), (.45, .9), (0, 1.)], "grond", rgb("#3f3128"), 14, hard=80); p.put(q, [(x + d[0] * .56, y + d[1] * .56, 0)], R=rotz(h), scale=np.array([[.13, .055, .035]]))
    return p


def paddo():
    """A little family of mushrooms that shine in the dark, green and blue; the biggest half a metre."""
    p = Part(); g = np.random.default_rng(31)
    for k, (x, y, h, r) in enumerate(((0, 0, .52, .27), (.30, .16, .34, .18), (-.24, .22, .27, .15), (.10, -.30, .22, .13), (-.30, -.12, .15, .09), (.42, -.12, .13, .08))):
        w = np.array([x * .25, y * .25]); top = np.array([x + w[0] * .5, y + w[1] * .5, h]); c = kleur(("#49e8c0", "#58b8ff", "#7df0a0")[k % 3]); p.pipe(np.array([[x, y, -.05], [x + w[0] * .1, y + w[1] * .1, h * .5], top]), r * .18, "oogwit", rgb("#cfe9e2"), 9)
        p.lathe([(0, -.10 * r / .27), (r * .72, -.06), (r * 1.0, -.045), (r * .96, .03), (r * .74, r * .42), (r * .40, r * .62), (0, r * .68)], "kristal", np.array([*c, .55], np.float32), 18, tuple(top), hard=75)
        for j in range(5): a, q = g.uniform(0, 2 * PI), g.uniform(.25, .75) * r; p.ball((top[0] + math.cos(a) * q, top[1] + math.sin(a) * q, top[2] + r * .66 * math.sqrt(max(0, 1 - (q / r) ** 2)) * .98), r * .085, "oogwit", rgb("#f2fff8"), 8, 5)
    return p


def bril():
    """For the first goose: a leather flying cap with goggles, and a red scarf that flies behind. The head's middle at the origin, looks along x."""
    p = Part(); leer = rgb("#7a4a2a"); q = Part(); q.lathe([(.074, -.012), (.076, .02), (.062, .05), (.034, .068), (0, .074)], "stof", leer, 18, hard=80); p.put(q, [(-.012, 0, 0)])
    for e in (-1, 1): p.cyl((.020, e * .030, .040), (.052, e * .040, .046), .026, "metaal", rgb(KOPER), 14); p.cyl((.050, e * .0395, .0457), (.056, e * .041, .0465), .020, "kristal", np.array([*kleur("#a8e4ff"), .85], np.float32), 14); p.ball((-.01, e * .072, .0), .020, "stof", leer, 8, 6)
    p.pipe(np.array([[.02, -.074, .036], [-.05, -.05, .040], [-.075, 0, .042], [-.05, .05, .040], [.02, .074, .036]]), .007, "stof", rgb("#2e2320"), 6)
    H = np.linspace(0, 2 * PI, 15); p.pipe(np.stack([-.115 - .02 * np.sin(H), .064 * np.cos(H), -.014 + .064 * np.sin(H)], 1), .026, "stof", rgb("#d8342c"), 8); T = np.linspace(0, 1, 9); R = np.stack([np.stack([-.12 - .55 * T, .05 + .05 * np.sin(T * 7) + e * (.030 + .016 * T), .048 + .08 * T + .035 * np.sin(T * 5 + .6)], 1) for e in (-1, 1)], 1); p.sheet(R, "stof", rgb("#d8342c"), two=True)
    return p


def maak():
    return dict(Kar=kar, KarKop=lambda: kar(True), Vonk0=lambda: vonk(0), Vonk1=lambda: vonk(1), Vonk2=lambda: vonk(2), KristalGroot=kristalgroot, KristalKlein=kristalklein, Schijf=schijf, Fakkel=fakkel, Pijl=pijl, Poot=poot, Paddo=paddo, Bril=bril)
