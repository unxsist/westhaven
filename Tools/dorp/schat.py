"""Treasure island: the laughing skull with its bandana (skin and walls: schedel.py), and all that is in it and round it. Teeth at y = 0, front to +y, sand at z = 0.
In by the mouth over the tongue, round the heap of gold, up the stairs along the wall, out through an eye down a tear of a slide, or up in a barrel to the crown:
from there down through the hole into the gold, or along a rope to the pirate ship."""
import json
from basis import *
from land import vel, balk_
from goudhuis import ton, kist
from bergtop import staaf

RUW = UIT / "ruw"
VLOER, KRUIN = 10.2, 25.1                                  # as in schedel.py
KAMER, LIFT = (0., -15.6), (0., -10.1)
TRAP = (((-5.8, -11.0, 0.), (-5.8, -19.2, 3.6)), ((-4.6, -20.6, 3.6), (4.6, -20.6, 7.5)), ((5.8, -19.4, 7.5), (5.8, -13.2, 10.2)))
HOUT_, TOUW_, GOUD_ = "#9a6a3e", "#c9a66a", "#ffc52e"
HOOP = (3.7, 1.75)                                         # the heap of gold: how wide, how high (GoudWijd, GoudHoog in IslandDorp.h)
SPIL = (-8.2, 3.6, 3.7)                                    # the mast in the middle of the tear, and how far the slide goes round it


def TRAAN(n=90):
    """The line of the slide: straight out of the eye, once and a quarter round a mast, out over the sand. IslandDorp.cpp (Schatbanen) has the same line."""
    a = np.linspace(0, 2.5 * PI, 60)
    u = a / a[-1]
    q = np.column_stack([SPIL[0] + SPIL[2] * np.cos(a), SPIL[1] + SPIL[2] * np.sin(a), 9.55 - 8.75 * u])
    pts = [(-4.5, -1.6, 10.22), (-4.5, .4, 10.12), (-4.5, 2.2, 9.86), *q[1::4], (-10.2, 7.35, .52), (-12.4, 7.35, .34), (-13.6, 7.35, .30)]
    return np.array(curve(pts, n))


def hoop_z(r):
    d = np.clip(r / HOOP[0], 0, 1)
    return HOOP[1] * (1 - d * d) * (1 - .35 * d * d)


def touwhek(p, pts, z, rng, laag=True):
    """Posts with two sagging ropes from point to point."""
    for x, y in pts:
        p.cyl((x, y, z - .15), (x, y, z + 1.12), .06, "wood", tone(HOUT_, rng.uniform(.8, 1.)), 9), p.ball((x, y, z + 1.15), .085, "wood", "#7a5232", 8, 6)
    for (a, b), (c, d) in zip(pts[:-1], pts[1:]):
        for h in ((1.0, .55) if laag else (1.0,)):
            p.pipe([(a + (c - a) * u, b + (d - b) * u, z + h - .28 * u * (1 - u)) for u in np.linspace(0, 1, 8)], .022, "fabric", TOUW_, 6)


def dekken(g, p, x0, x1, y0, y1, z, rng, langs_="y", dik=.10, laag=.5):
    planken(p, x0, x1, y0, y1, z, rng, langs_, .23, HOUT_, dik)
    g.doos(x0, x1, y0, y1, z, z - laag, True)


def zuiver(P, T, minst=200):
    """Which triangles belong to a piece of some size: pieces that touch the rest only in a point are bubbles and crumbs."""
    k = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), axis=1)
    _, nr = np.unique(k, axis=0, return_inverse=True)
    nr = nr.reshape(-1)
    n = len(T)
    o = np.argsort(nr, kind="stable")
    q, r = nr[o], o % n
    paar = (q[1:] == q[:-1]) & (np.bincount(nr)[q[1:]] == 2)      # only an edge between exactly two faces joins them
    a, b = r[:-1][paar], r[1:][paar]
    deel = np.arange(n)
    while True:                                            # every triangle takes the lowest number among its neighbours, until nothing changes
        w = deel.copy()
        np.minimum.at(w, a, deel[b])
        np.minimum.at(w, b, deel[a])
        w = w[w]
        if (w == deel).all():
            break
        deel = w
    return np.bincount(deel, minlength=n)[deel] >= minst


def schedel():
    g = Huis("Schedel", 40., 33., 6001)
    p, rng = g.p, g.rng
    d = np.load(RUW / "schedel.npz")
    P, T, N, C = d["P"].astype(float), d["T"], d["N"].astype(float), d["C"].astype(float)
    ok = P[T][:, :, 2].max(1) > -1.6                       # nobody digs deeper
    T = T[ok]
    T = T[zuiver(P, T)]
    p.add("rock", P, T, N[T], None, np.column_stack([C, np.ones(len(C))])[T])
    for b in json.loads((RUW / "schedel.json").read_text()):
        b[4] = min(b[4], KRUIN - .4) if b[4] < KRUIN + .6 else b[4]      # the blocks are coarse: none may stick out of the boards on the crown
        g.doos(*b)
    # ---- the stairs along the wall: thick boards on beams
    for (a, b), n in zip(TRAP, (12, 13, 9)):
        a, b = np.array(a), np.array(b)
        L = (b - a)[:2]
        lang = np.linalg.norm(L)
        f = np.array([*(L / lang), 0.])
        r = np.array([f[1], -f[0], 0.])
        for k in range(n):
            m = a + f * lang * (k + .5) / n
            z = a[2] + (b[2] - a[2]) * (k + 1) / n
            h = lang / n / 2 + .04
            balk_(p, [m + r * .98 + [0, 0, z - m[2] - .05]], [m - r * .98 + [0, 0, z - m[2] - .05]], (2 * h, .09), tone(HOUT_, rng.uniform(.86, 1.12)), rng)
            x, y = m[:2]
            hx, hy = (h, .98) if abs(f[0]) > .5 else (.98, h)
            g.doos(x - hx, x + hx, y - hy, y + hy, z, max(0., z - .7), True)
        for s in (-.8, .8):
            balk_(p, [a + r * s + [0, 0, -.16]], [b + r * s + [0, 0, -.22]], (.16, .26), "#7a5232", rng)
        # ropes on both sides: the gold on one, a gap between boards and rock on the other
        for zij in (r, -r):
            Q = [a + (b - a) * u + zij * .92 for u in np.linspace(.03, .97, 5)]
            for q in Q:
                p.cyl(q + [0, 0, -.3], q + [0, 0, 1.25], .055, "wood", "#7a5232", 9), p.ball(q + [0, 0, 1.28], .08, "wood", "#8a5e38", 8, 6)
            for q, w in zip(Q[:-1], Q[1:]):
                p.pipe([q + (w - q) * u + [0, 0, 1.12 - .22 * u * (1 - u)] for u in np.linspace(0, 1, 7)], .024, "fabric", TOUW_, 6)
                x0, x1, y0, y1 = *sorted((q[0], w[0])), *sorted((q[1], w[1]))
                g.doos(x0 - .05, x1 + .05, y0 - .05, y1 + .05, max(q[2], w[2]) + 1.0, min(q[2], w[2]) - .2)
    # landings on posts
    for x0, x1, y0, y1, z in ((-6.9, -4.45, -21.7, -19.1, 3.6), (4.45, 6.9, -21.7, -19.3, 7.5)):
        dekken(g, p, x0, x1, y0, y1, z, rng)
        for x, y in ((x0 + .2, y1 - .2), (x1 - .2, y1 - .2), (x1 - .2, y0 + .3)):
            p.cyl((x, y, -.3), (x, y, z - .1), .11, "bark", "#8a6444", 9)
            g.doos(x - .13, x + .13, y - .13, y + .13, z - .5)
    # ---- the gallery behind the eyes, with boards out into the sockets
    dekken(g, p, 4.3, 6.95, -13.3, -8.8, VLOER, rng, "x")
    dekken(g, p, -6.2, 6.95, -8.8, -6.3, VLOER, rng)
    dekken(g, p, -1.25, 1.25, -11.3, -8.8, VLOER, rng, "x")
    for s in (-1, 1):
        dekken(g, p, s * 4.5 - 1.35, s * 4.5 + 1.35, -6.3, -1.3, VLOER, rng, "x")
    touwhek(p, [(4.4, -12.9), (4.4, -10.9), (4.4, -8.9)], VLOER, rng), g.doos(4.34, 4.46, -13., -8.8, VLOER + 1.05, VLOER - .3)
    touwhek(p, [(3.25, -1.45), (4.5, -1.15), (5.75, -1.45)], VLOER, rng), g.doos(3.1, 5.9, -1.4, -1.25, VLOER + 1.05, VLOER - .3)       # the eye to look out of
    # a spyglass in it
    p.cyl((4.5, -2.2, VLOER), (4.5, -2.2, VLOER + 1.12), .07, "gloss", "#7a4a2a", 10), p.lathe([(.26, 0), (.26, .05), (.10, .10)], "gloss", GOUD_, 14, (4.5, -2.2, VLOER))
    for a, b, r, c in (((4.5, -2.75, VLOER + 1.08), (4.5, -2.1, VLOER + 1.26), .085, "#7a3b22"), ((4.5, -2.1, VLOER + 1.26), (4.5, -1.35, VLOER + 1.47), .115, GOUD_)):
        p.cyl(a, b, r, "gloss", c, 14)
    g.doos(4.35, 4.65, -2.4, -2.0, VLOER + 1.3, VLOER)
    # ---- the barrel of the lift hangs in its own model (IslandDorpShow.cpp); here the frame over its shaft
    # ---- the deck on the crown, on posts: two holes in it
    K = KRUIN
    for x0, x1, y0, y1 in ((-4., 4., -19.6, -17.1), (-4., -1.5, -17.1, -14.1), (1.5, 4., -17.1, -14.1), (-4., 4., -14.1, -11.25), (-4., -1.15, -11.25, -8.95), (1.15, 4., -11.25, -8.95), (-4., 4., -8.95, -6.3)):
        dekken(g, p, x0, x1, y0, y1, K, rng, laag=.35)
    for x in (-3.8, 0., 3.8):
        for y in (-19.4, -13.4, -6.5):
            if x or y == -19.4:
                p.cyl((x, y, K - (5.2 if y == -19.4 else 4.2 if y > -7 else 3.)), (x, y, K - .1), .13, "bark", "#8a6444", 10)
        balk_(p, [(x or .001, -19.6, K - .22)], [(x or .001, -17.2 if not x else -6.3, K - .22)], (.18, .24), "#7a5232", rng)
    touwhek(p, [(-3.9, -10.1), (-3.9, -8.2), (-3.9, -6.4), (-1.3, -6.4), (1.3, -6.4), (3.9, -6.4), (3.9, -9.7), (3.9, -13.), (3.9, -16.3), (3.9, -19.5), (0., -19.5), (-3.9, -19.5), (-3.9, -16.3), (-3.9, -13.3)], K, rng)
    for x0, x1, y0, y1 in ((-3.96, -3.84, -10.1, -6.4), (-3.9, 3.9, -6.46, -6.34), (3.84, 3.96, -19.5, -6.4), (-3.9, 3.9, -19.56, -19.44), (-3.96, -3.84, -19.5, -13.3)):
        g.doos(x0, x1, y0, y1, K + 1.05, K)
    touwhek(p, [(-1.2, -11.1), (-1.2, -9.0), (1.2, -9.0), (1.2, -11.1)], K, rng)                            # round the shaft of the lift, open towards the gold
    g.doos(-1.26, 1.26, -9.06, -8.94, K + 1.05, K)
    for s in (-1, 1):
        g.doos(s * 1.2 - .06, s * 1.2 + .06, -11.15, -8.95, K + 1.05, K)
    # the ring round the hole above the gold: a rim of bright paint, a low edge, a golden arrow that bows to it
    p.lathe([(1.50, .0), (1.72, .0), (1.72, .16), (1.50, .16), (1.50, -.5)], "gloss", GOUD_, 40, (*KAMER, K))
    for k in range(20):
        t = 2 * PI * k / 20
        p.ball((KAMER[0] + 1.61 * math.cos(t), KAMER[1] + 1.61 * math.sin(t), K + .17), .055, "lamp", rgb("#ffe2a0"), 8, 6)
    A = np.array([(2.6 * math.cos(t) - 2.55 + KAMER[0], KAMER[1], K + 1.0 + 1.9 * math.sin(t)) for t in np.linspace(PI * .98, .12, 18)])
    p.sweep(A, rect(-.05, .05, -.16, .16), "gloss", GOUD_, up=(0, 1, 0))
    q = Part()
    for u0, u1, w0, w1 in ((0., .34, .36, .0),):
        q.sweep([(0, 0, 0), (0, 0, -.02)], rect(-.05, .05, -.3, .3), "gloss", GOUD_, up=(0, 1, 0))
        for k in range(6):
            w = .42 * (1 - k / 6)
            q.box(-w, w, -.05, .05, -.07 * (k + 1), -.07 * k, "gloss", GOUD_, 0)
    p.put(q, [A[-1] + [0, 0, .02]])
    p.cyl((A[0][0], A[0][1], K), A[0] + [0, 0, .1], .07, "gloss", GOUD_, 10)
    # the winch over the lift: two posts, a drum, the rope runs down in the shaft (it moves: Emmertouw)
    for s in (-1, 1):
        balk_(p, [(s * 1.42, LIFT[1], K - .1)], [(s * .8, LIFT[1], K + 3.2)], .2, "#7a5232", rng)
    balk_(p, [(-1.2, LIFT[1], K + 3.1)], [(1.2, LIFT[1], K + 3.1)], .2, "#8a5e38", rng), p.cyl((-.5, LIFT[1], K + 2.8), (.5, LIFT[1], K + 2.8), .16, "wood", "#8a5e38", 14)
    for x in np.linspace(-.42, .42, 9):
        draai(p, [(.17, -.045), (.20, 0), (.17, .045)], "fabric", TOUW_, 12, (x, LIFT[1], K + 2.8), R=roty(PI / 2))
    # the flag mast: a smiling skull with a bandana of its own
    m = (3.2, -18.6)
    p.cyl((*m, K - 3.), (*m, K + 7.6), .10, "wood", "#a8743e", 12), p.ball((*m, K + 7.7), .18, "gloss", GOUD_, 14, 10), g.doos(m[0] - .12, m[0] + .12, m[1] - .12, m[1] + .12, K + 6.)
    # the post where the rope to the ship begins
    for y in (-13.2, -10.2):
        p.cyl((-4.1, y, K - 1.6), (-4.1, y, K + 3.2), .13, "wood", "#8a5e38", 12), g.doos(-4.24, -3.96, y - .14, y + .14, K + 3.)
    balk_(p, [(-4.1, -13.6, K + 3.1)], [(-4.1, -9.8, K + 3.1)], (.2, .22), "#7a5232", rng)
    draai(p, [(.05, -.06), (.26, -.05), (.20, 0), (.26, .05), (.05, .06)], "steel", "#8a9298", 20, (-4.1, -11.7, K + 2.86), R=rotx(PI / 2))
    for k in range(5):                                      # pennants on it, so that it is seen that something goes on here
        y = -13.1 + k * .72
        vlag3(p, (-4.1, y, K + 3.0), (-4.1, y + .6, K + 3.0), .55, ("#e8372e", "#ffd23a", "#2f8fd8", "#ffffff", "#ff8a2e")[k])
    # ---- the tear
    L = TRAAN()
    pr = [(.66, .60), (.58, .60), (.50, .14), (.31, .0), (-.31, .0), (-.50, .14), (-.58, .60), (-.66, .60), (-.58, .06), (-.35, -.10), (.35, -.10), (.58, .06)]
    p.sweep(L - [0, 0, .02], pr, "gloss", "#38a6ea", up=(0, 0, 1), caps=False)
    ri = np.gradient(L, axis=0)
    ri = np.column_stack([ri[:, 1], -ri[:, 0]])
    ri /= np.linalg.norm(ri, axis=1)[:, None]
    for s in (-1, 1):
        p.pipe(L + np.column_stack([ri * s * .62, np.full(len(L), .60)]), .065, "gloss", "#d8f2ff", 8)
    for k in range(4, 84, 9):                               # light drops painted in it
        x, y, z = L[k]
        p.lathe([(0, .012), (.20, .012)][::-1], "gloss", "#a9e2ff", 14, (x, y, z), 50)
    for x, y, z in L[::3]:                                  # low down it stands in the way
        if .4 < z < 2.6 and x > -12.6:
            g.doos(x - .55, x + .55, y - .55, y + .55, z + .5, max(0., z - .25))
    mz = 10.6
    p.cyl((SPIL[0], SPIL[1], -.4), (SPIL[0], SPIL[1], mz), .20, "bark", "#a87a4c", 14, r2=.15), g.doos(SPIL[0] - .22, SPIL[0] + .22, SPIL[1] - .22, SPIL[1] + .22, mz)
    for k in range(17, 78, 7):                              # beams from the mast to the slide
        x, y, z = L[k]
        if math.hypot(x - SPIL[0], y - SPIL[1]) < SPIL[2] + .3 and z > 1.:
            balk_(p, [(SPIL[0], SPIL[1], max(.3, z - .75))], [(x, y, z - .16)], (.12, .15), "#8a5e38", rng)
    # a palm of cloth on top of the mast, for the shade and the joke
    for k in range(9):
        t = 2 * PI * k / 9
        B = np.array([[(SPIL[0] + math.cos(t) * r - math.sin(t) * w * wijd, SPIL[1] + math.sin(t) * r + math.cos(t) * w * wijd, mz + .1 + 1.0 * math.sin(r * .95) - .30 * r * r * .42 - .10 * abs(w)) for w in (-1, 0, 1)] for r, wijd in zip(np.linspace(.05, 2.6, 8), (.12, .34, .44, .46, .42, .34, .22, .03))])
        for om in (False, True):
            vel(p, "fabric", B, rgb(("#4aa84a", "#5fbf52", "#3f9a4e")[k % 3]), None, om=om)
    for k in range(4):
        p.ball((SPIL[0] + .24 * math.cos(k * 1.57), SPIL[1] + .24 * math.sin(k * 1.57), mz - .1), .17, "gloss", "#7a4a26", 12, 9)
    # where it ends: a pool of tears, painted boards with a splash in white
    c = (-14.6, 7.35)
    for r, k, z, kl in ((2.5, .34, .05, "#ffffff"), (2.1, .30, .065, "#38a6ea"), (1.2, .16, .08, "#8fd8ff")):
        n = 60
        t = np.arange(n) * 2 * PI / n
        R = r + k * np.sin(7 * t) + .5 * k * np.sin(3 * t + 1)
        K_ = np.stack([np.column_stack([c[0] + f_ * R * np.cos(t), c[1] + f_ * R * np.sin(t), np.full(n, z if f_ < .99 else z - .06)]) for f_ in (1.02, .98, .5, .01)])
        vel(p, "gloss", K_, rgb(kl), dicht=True)
    # ---- torches beside the mouth and in the chamber, lamps that make the eyes glow
    for x, y, z, r, s in ((-5.6, .55, 3.4, 0., 1.35), (5.6, .55, 3.4, 0., 1.35), (-7.0, -13.4, 2.3, PI / 2, 1.), (6.8, -11.6, 2.3, -PI / 2, 1.), (-2.2, -22.3, 7.1, 0., 1.), (2.3, -6.6, 3.0, PI, .9)):
        fakkel(p, x, y, z, r, s)
    g.lamp(-5.6, 1.4, 4.3, 900, "#ffb45e", .3), g.lamp(5.6, 1.4, 4.3, 900, "#ffb45e", .3)
    g.lamp(-5.6, -13.6, 3.6, 1500, "#ffae58", .4), g.lamp(5.4, -12.4, 3.6, 1500, "#ffae58", .4), g.lamp(0., -20.4, 8.6, 1300, "#ffb868", .4)
    g.lamp(-4.5, -4.2, 12.4, 2600, "#ffc04a", .5), g.lamp(4.5, -4.2, 12.4, 2600, "#ffc04a", .5)
    # ---- the shelf for what he digs up: two rows of four, each with a little star of gold above it
    for z in (.95, 2.05):
        balk_(p, [(6.75, -12.9, z)], [(6.75, -18.3, z)], (.62, .09), "#9a6a3e", rng)
    for y in (-12.9, -14.7, -16.5, -18.3):
        balk_(p, [(6.95, y, -.2)], [(6.95, y, 2.9)], .14, "#7a5232", rng), balk_(p, [(6.48, y, -.2)], [(6.48, y, 2.05)], .10, "#7a5232", rng)
    balk_(p, [(6.85, -12.7, 2.95)], [(6.85, -18.5, 2.95)], (.40, .10), "#8a5e38", rng)
    g.doos(6.4, 7.6, -18.5, -12.7, 2.2)
    for i in range(8):
        y, z = -13.8 - (i % 4) * 1.35 + .15, (.995, 2.095)[i // 4]
        p.lathe([(.27, 0), (.27, .03), (.24, .05), (0, .05)], "gloss", "#b0302a", 18, (6.72, y, z))
        g.plek["Vondst%d" % i] = (6.72, y, z + .05)
    # barrels and boxes along the wall
    for x, y, r, h in ((-6.3, -9.2, .40, 1.05), (-5.5, -8.7, .36, .95), (5.7, -8.5, .42, 1.1)):
        ton(p, x, y, 0, r, h), g.doos(x - r, x + r, y - r, y + r, h, 0, True)
    kist(p, 5.1, -9.6, 0, 1.0, .75, .7, .3), g.doos(4.6, 5.6, -10., -9.2, .7, 0, True)
    # ---- the heap of gold: a skin of coins, with what sticks out of it
    t = np.arange(48) * 2 * PI / 48
    G = np.stack([np.column_stack([KAMER[0] + r * np.cos(t), KAMER[1] + r * np.sin(t), hoop_z(np.full(48, r)) - .07]) for r in np.linspace(HOOP[0] + .1, .02, 12)])
    vel(p, "gloss", G, rgb("#d08a14"), dicht=True)
    munt = Part()
    munt.lathe([(0, 0), (.88, 0), (1., .06), (1., .2), (.88, .26), (.74, .26), (.70, .2), (0, .2)], "gloss", GOUD_, 14)
    n = 1500
    r = HOOP[0] * 1.04 * np.sqrt(rng.random(n))
    a = rng.uniform(0, 2 * PI, n)
    z = hoop_z(r) + rng.uniform(-.05, .035, n)
    for kl, deel in (("#ffc52e", slice(0, n, 3)), ("#ffd964", slice(1, n, 3)), ("#eda31c", slice(2, n, 3))):
        munt.mats = {k: [(c[0], c[1], c[2], c[3], np.broadcast_to(rgb(kl), np.shape(c[4]))) for c in v] for k, v in munt.mats.items()}
        for x, y, h, s in zip(KAMER[0] + r[deel] * np.cos(a[deel]), KAMER[1] + r[deel] * np.sin(a[deel]), z[deel], rng.uniform(.085, .15, len(r[deel]))):
            p.put(munt, [(x, y, h)], 0, s, R=rotz(rng.uniform(0, 6.3)) @ rotx(rng.normal(.0, .42)) @ roty(rng.normal(0, .42)))
    for x, y, f_ in ((-1.9, -14.2, kelk), (1.7, -17.4, kelk), (2.2, -14.3, kroon_), (-1.3, -17.9, kroon_)):
        q = Part()
        f_(q)
        p.put(q, [(x, y, float(hoop_z(math.hypot(x - KAMER[0], y - KAMER[1]))) - .04)], rng.uniform(0, 6), 1.15, R=rotz(rng.uniform(0, 6)) @ rotx(.35))
    for k in range(34):                                     # stones in four colours
        r_, a_ = 3.4 * math.sqrt(rng.random()), rng.uniform(0, 6.28)
        s = rng.uniform(.07, .14)
        x, y = KAMER[0] + r_ * math.cos(a_), KAMER[1] + r_ * math.sin(a_)
        edelsteen(p, x, y, float(hoop_z(r_)) + .03, s, k)
    # ---- the chest: its lid is a model of its own
    schatkist(p, 0., -20.05, 0.)
    g.doos(-1.0, 1.0, -20.65, -19.5, .95, 0, False)
    g.plek.update(Goud=(*KAMER, 0.), Schatkist=(0., -20.05, 0.), Deksel=(0., -20.60, .98), Traan=(-4.5, -1.6, VLOER), Liftvloer=(*LIFT, VLOER), Lifttop=(*LIFT, KRUIN), Touw=(-3.7, -11.7, KRUIN), Tong=(0., 1.2, 0.), Kijker=(4.5, -2.9, VLOER), Mast=(*m, K + 7.4), Oog0=(-4.5, -2.2, 12.3), Oog1=(4.5, -2.2, 12.3), Gat=(*KAMER, KRUIN), Winde=(*LIFT, K + 2.8))
    return g.klaar()


def draai(p, prof, mat, col, seg, c, R, vouw=30):
    """A lathe shape that does not stand upright."""
    q = Part()
    q.lathe(prof, mat, col, seg, (0, 0, 0), vouw)
    p.put(q, [c], 0, 1., R=R)


def vlag3(p, a, b, lang, col):
    """A three-cornered pennant from a to b."""
    a, b = np.array(a, float), np.array(b, float)
    K = np.array([[a + (b - a) * u * (1 - v) + (b - a) * .5 * v + [0, 0, -lang * v + 0.] for u in (0, .5, 1)] for v in (0., .5, .98)])
    for om in (False, True):
        vel(p, "fabric", K, rgb(col), None, om=om)


def fakkel(p, x, y, z, yaw, s=1.):
    q = Part()
    q.cyl((0, -.35, -.35), (0, .18, .42), .05, "wood", "#6a4628", 9, r2=.065)
    q.lathe([(.07, 0), (.15, .10), (.17, .26), (.13, .28), (0, .20)], "steel", "#4a3a2c", 12, (0, .19, .40))
    for r, h, kl in ((.15, .62, (1., .42, .10, 1.)), (.10, .46, (1., .74, .28, 1.))):
        q.lathe([(0, 0), (r * .8, .06), (r, .18), (r * .6, .36 * h / .5), (0, h)], "glow", kl, 9, (0, .19 + (.02 if r < .12 else 0), .58))
    p.put(q, [(x, y, z)], yaw, s)


def edelsteen(p, x, y, z, s, k):
    q = Part()
    q.lathe([(0, -.9), (.98, .22), (.62, .60), (0, .62)], "kristal", (*[(1., .20, .26), (.25, .75, 1.), (.35, 1., .45), (.85, .45, 1.)][k % 4], 1.), 7, (0, 0, 0), 5)
    p.put(q, [(x, y, z)], k * 1.3, s, R=rotz(k * 1.3) @ rotx(.5 * math.sin(k * 2.1)))


def kelk(p):
    p.lathe([(0, 0), (.20, 0), (.20, .03), (.05, .08), (.04, .26), (.08, .30), (.19, .42), (.23, .62), (.20, .62), (.16, .44), (0, .36)], "gloss", GOUD_, 20)
    for k in range(6):
        t = 2 * PI * k / 6
        p.ball((.215 * math.cos(t), .215 * math.sin(t), .50), .035, "gloss", ("#e8372e", "#2f8fd8", "#3fb86a")[k % 3], 8, 6)


def kroon_(p):
    n = 40
    t = np.arange(n) * 2 * PI / n
    top = .30 + .16 * np.abs(np.cos(2.5 * t)) ** .7
    K = np.stack([np.column_stack([r * np.cos(t), r * np.sin(t), z]) for r, z in ((.27, np.zeros(n)), (.30, top * .5), (.33, top), (.29, top - .01), (.26, top * .5), (.23, np.zeros(n)), (.27, np.zeros(n)))])
    vel(p, "gloss", K, rgb(GOUD_), dicht=True)
    for k in range(5):
        a = 2 * PI * k / 5
        p.ball((.32 * math.cos(a), .32 * math.sin(a), .485), .042, "gloss", "#fff6dc", 8, 6), p.ball((.305 * math.cos(a + .63), .305 * math.sin(a + .63), .16), .045, "gloss", ("#e8372e", "#2f8fd8", "#3fb86a", "#c05ae0", "#ff8a2e")[k], 8, 6)


def schatkist(p, x, y, z):
    """The open box of the chest, one metre and ninety wide, coins to the brim; hinge at y -.55, .98 high."""
    q = Part()
    for k in range(4):
        a, b = .10 + k * .21, .10 + (k + 1) * .21
        for s in (-1, 1):
            q.box(-.95, .95, *sorted((s * .55, s * .47)), a + .005, b - .005, "wood", tone("#8a4f2a", .92 + .06 * k), .012), q.box(*sorted((s * .95, s * .87)), -.47, .47, a + .005, b - .005, "wood", tone("#8a4f2a", .98 - .04 * k), .012)
    q.box(-.95, .95, -.55, .55, .04, .11, "wood", "#6a3c20", .01)
    for x_ in (-.62, .62):
        q.box(x_ - .09, x_ + .09, -.585, .585, .02, .96, "steel", "#caa04a", .015)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q.box(sx * .93 - .06, sx * .93 + .06, sy * .53 - .06, sy * .53 + .06, 0, .97, "steel", "#caa04a", .015)
    q.box(-.17, .17, .55, .62, .58, .92, "gloss", GOUD_, .02), draai(q, [(0, 0), (.045, .0), (.045, .02), (0, .02)], "gloss", "#3a2a1a", 12, (0, .63, .78), R=rotx(-PI / 2))
    K = np.array([[(u * .87, v * .47, .74 + .20 * (1 - u * u) * (1 - v * v)) for u in np.linspace(-1, 1, 9)] for v in np.linspace(-1, 1, 7)])
    vel(q, "gloss", K, rgb("#e09a1c"))
    r = np.random.default_rng(3)
    for k in range(70):
        u, v = r.uniform(-.92, .92), r.uniform(-.9, .9)
        draai(q, [(0, 0), (.088, 0), (.10, .008), (.10, .02), (0, .022)], "gloss", ("#ffc52e", "#ffd964", "#eda31c")[k % 3], 12, (u * .85, v * .45, .75 + .20 * (1 - u * u) * (1 - v * v)), R=rotx(r.normal(0, .3)) @ roty(r.normal(0, .3)))
    p.put(q, [(x, y, z)])


def deksel():
    """The lid: hinge along x through the origin, closed it lies over y 0 .. 1.1."""
    p = Part()
    a = np.linspace(0, PI, 13)
    for x0, x1, kl, r in ((-.96, .96, "#8a4f2a", .56), (-.71, -.53, "#caa04a", .585), (.53, .71, "#caa04a", .585), (-.985, -.87, "#caa04a", .58), (.87, .985, "#caa04a", .58)):
        K = np.array([[(x, .55 - r * math.cos(t), .72 * r * math.sin(t)) for t in a] for x in (x0, x1)])
        vel(p, "wood" if r < .57 else "steel", K, rgb(kl), om=True)
        for x, om in ((x0, False), (x1, True)):
            W = np.array([[(x, .55 - r * f * math.cos(t), .72 * r * f * math.sin(t)) for t in a] for f in (1., .5, .02)])
            vel(p, "wood" if r < .57 else "steel", W, rgb(kl), om=om)
    B = np.array([[(x, .55 - .5 * math.cos(t), .72 * .5 * math.sin(t)) for t in a] for x in (-.9, .9)])
    vel(p, "fabric", B, rgb("#b0302a"))
    p.box(-.96, .96, 0., .06, -.03, .02, "wood", "#6a3c20", .008), p.box(-.96, .96, 1.04, 1.10, -.03, .02, "wood", "#6a3c20", .008)
    p.box(-.13, .13, 1.09, 1.15, -.14, .16, "gloss", GOUD_, .02)
    return {"Deksel": p}


def tong():
    """The tongue: out of the mouth over the sand, soft; who jumps on it goes up. Origin in its middle, it lies along y."""
    p = Part()
    rijen = []
    for v in np.linspace(0, 1, 26):
        y = -5.2 + 10.2 * v
        w = 1.95 * (1 - max(0., (v - .62) / .38) ** 2.6) ** .5 if v > .62 else 1.95 - .25 * (1 - v / .62)
        top = .52 * math.sin(PI * min(1., .12 + .92 * v)) ** .6 * (1. if v < .7 else (1 - ((v - .7) / .3) ** 2) * .85 + .15)
        rijen.append([(w * math.sin(a), y, max(.0, top * (math.cos(a) if abs(a) < 1.5 else 0.) ** .45 - .11 * math.exp(-(w * math.sin(a) / .22) ** 2))) for a in np.linspace(-PI / 2, PI / 2, 21)])
    K = np.array(rijen)
    c = np.broadcast_to(rgb("#e0484e"), K.shape[:2] + (4,)).copy()
    c[:, 9:12, :3] *= .80
    vel(p, "gloss", K, c, om=False)
    for k in range(40):                                     # little bumps
        i, j = 3 + (k * 7) % 20, 3 + (k * 11) % 15
        if 8 < j < 12:
            continue
        p.ball(K[i, j] + [0, 0, -.02], .07, "gloss", "#f07a7a", 8, 6)
    return {"Tong": p}


def liftton():
    """The barrel he goes up in, half open; the rope on it is another model that is pulled long (Touwtje: one metre, up from the origin)."""
    p = Part()
    rng = np.random.default_rng(61)
    n = 18
    for k in range(n):
        t = 2 * PI * k / n
        if abs(math.cos(t)) < .52:                          # one way in, the other way out
            continue
        h = 1.02
        p.sweep([(.80 * math.cos(t), .80 * math.sin(t), .02), (.90 * math.cos(t), .90 * math.sin(t), h / 2), (.84 * math.cos(t), .84 * math.sin(t), h)], rect(-.03, .03, -.148, .148), "wood", tone("#a8703c", rng.uniform(.88, 1.12)), up=(math.cos(t), math.sin(t), 0))
    p.lathe([(.82, .02), (.82, .08), (0, .08)], "wood", "#8a5e38", 24), p.lathe([(0, 0), (.82, 0), (.82, .03)], "wood", "#7a5232", 24)
    for m in (0., PI):
        a = np.linspace(m - .98, m + .98, 16)
        for r, z in ((.90, .26), (.885, .82)):
            p.sweep([(r * math.cos(t), r * math.sin(t), z) for t in a], rect(-.02, .02, -.045, .045), "steel", "#caa04a", up=(0, 0, 1))
    for t in (-.6, .6, PI - .6, PI + .6):
        p.pipe([(.86 * math.cos(t), .86 * math.sin(t), 1.0), (.5 * math.cos(t), .5 * math.sin(t), 1.95), (0, 0, 2.45)], .022, "fabric", TOUW_, 6)
    p.ball((0, 0, 2.47), .07, "fabric", TOUW_, 10, 8)
    q = Part()
    q.cyl((0, 0, 0), (0, 0, 1.), .024, "fabric", TOUW_, 8)
    return {"Liftton": p, "Touwtje": q}


def greep():
    """What he hangs on along the rope to the ship: a wheel in a block, two ropes, a bar. The rope runs through (0, 0, 0) along x."""
    p = Part()
    draai(p, [(.03, -.04), (.13, -.035), (.10, 0), (.13, .035), (.03, .04)], "steel", "#b8c0c4", 18, (0, 0, .10), R=rotx(PI / 2))
    for s in (-1, 1):
        p.box(-.07, .07, *sorted((s * .055, s * .08)), -.24, .20, "wood", "#8a4f2a", .015), p.pipe([(0, s * .05, -.22), (0, s * .30, -.62)], .018, "fabric", TOUW_, 6)
    p.cyl((0, -.42, -.62), (0, .42, -.62), .032, "wood", "#c08a50", 10)
    for s in (-1, 1):
        p.ball((0, s * .43, -.62), .05, "gloss", "#e8372e", 10, 8)
    return {"Greep": p}


def kruis():
    """Where to dig: a red cross of old boards in the sand, a spade beside it. And the hole with the sand beside it, that grows with every spadeful."""
    p, rng = Part(), np.random.default_rng(8)
    for s in (-1, 1):
        a = s * PI / 4
        balk_(p, [(-1.05 * math.cos(a), -1.05 * math.sin(a), .055 + .02 * s)], [(1.05 * math.cos(a), 1.05 * math.sin(a), .05 + .02 * s)], (.34, .07), "#d8322b", rng, "paint")
    q = Part()
    q.cyl((0, 0, .32), (0, 0, 1.12), .026, "wood", "#c08a50", 9), q.pipe([(-.13, 0, 1.12), (.13, 0, 1.12)], .026, "wood", "#c08a50", 8)
    K = np.array([[(w * b, .02 * (1 - abs(w)), z) for w in (-1, -.5, 0, .5, 1)] for z, b in ((-.12, .02), (0, .10), (.14, .15), (.36, .15))])
    for om in (False, True):
        vel(q, "steel", K, rgb("#5f7f9a"), om=om)
    p.put(q, [(1.15, .45, -.02)], .6, 1., R=rotz(.6) @ rotx(.22))
    k = Part()                                              # the hole: a dark dish with a rim of sand, heap to one side
    t = np.arange(28) * 2 * PI / 28
    rr = [(1.32, .0), (1.05, .17), (.82, .20), (.66, .08), (.45, .03), (.02, .02)]
    G = np.stack([np.column_stack([r * (1 + .06 * np.sin(5 * t + i)) * np.cos(t), r * (1 + .06 * np.sin(5 * t + i)) * np.sin(t), np.full(28, z) + (.10 * np.maximum(0, np.cos(t - 1.)) if .7 < r < 1.2 else 0)]) for i, (r, z) in enumerate(rr)])
    c = np.stack([np.broadcast_to(rgb(kl), (28, 4)) for kl in ("#e2cb94", "#e8d19a", "#d8bd84", "#a8845a", "#6a4c30", "#5a3e28")])
    vel(k, "stone", G, c, dicht=True)
    return {"Kruis": p, "Kuil": k}


def fakkelpaal():
    """A torch on a crooked post, for along the beach; its flame burns 2.45 m high."""
    p = Part()
    p.sweep(curve([(0, 0, -.4), (.05, .02, .8), (-.02, .0, 1.6), (0, 0, 2.15)], 10), [(.075 * math.cos(t), .075 * math.sin(t)) for t in np.linspace(0, 2 * PI, 10)[:-1]], "bark", "#8a6444", up=(0, 1, 0))
    for z in (1.86, 1.94, 2.02):
        p.lathe([(.078, -.03), (.10, 0), (.078, .03)], "fabric", TOUW_, 12, (0, 0, z))
    p.lathe([(.07, 2.05), (.16, 2.18), (.19, 2.38), (.15, 2.40), (0, 2.30)], "steel", "#4a3a2c", 12)
    p.lathe([(0, 2.30), (.10, 2.36), (.12, 2.46), (.07, 2.62), (0, 2.80)], "glow", (1., .56, .16, 1.), 9)
    return {"Fakkelpaal": p}


def vondsten():
    """Eight things to dig up, each about half a metre, standing on the origin."""
    uit = {}
    p = Part()
    kroon_(p)
    uit["Vondst0"] = p
    p = Part()                                              # a duck for the bath, with a bandana
    p.lathe([(0, 0), (.17, .01), (.25, .10), (.24, .20), (.14, .27), (0, .29)], "gloss", "#ffd21f", 20, (0, 0, 0), squash=.8), p.ball((0, .10, .38), .145, "gloss", "#ffd21f", 16, 12)
    p.lathe([(.148, .03), (.152, .07), (.11, .13), (0, .155)], "gloss", "#d8322b", 18, (0, .10, .38)), p.ball((0, .26, .36), .05, "gloss", "#ff8a2e", 10, 8), p.ball((-.13, .02, .42), .04, "gloss", "#d8322b", 8, 6)
    for s in (-1, 1):
        p.ball((s * .065, .225, .41), .022, "gloss", "#20242a", 8, 6)
    uit["Vondst1"] = p
    p = Part()                                              # an old boot with a fish in it
    p.lathe([(0, .02), (.13, .02), (.13, .34), (.15, .36), (.12, .36), (.11, .28), (0, .28)], "gloss", "#7a4a2a", 16, (0, -.10, .04)), p.ball((0, .09, .11), .14, "gloss", "#7a4a2a", 14, 10), p.box(-.13, .13, -.24, .22, 0, .05, "rubber", "#3a2a20", .02)
    p.ball((0, -.08, .47), .10, "gloss", "#58b4e8", 14, 10)
    for s in (-1, 1):
        p.ball((s * .085, -.05, .52), .032, "gloss", "#ffffff", 8, 6), p.ball((s * .105, -.03, .525), .016, "gloss", "#20242a", 6, 5)
    draai(p, [(.02, 0), (.045, .012), (.02, .024)], "gloss", "#ff8a7a", 12, (0, .015, .47), R=rotx(-PI / 2))
    uit["Vondst2"] = p
    p = Part()                                              # a teapot
    p.lathe([(0, 0), (.12, 0), (.14, .03), (.22, .14), (.20, .26), (.10, .33), (0, .34)], "gloss", "#3f9fe0", 22), p.lathe([(.11, .325), (.06, .37), (0, .38)], "gloss", "#ffffff", 16), p.ball((0, 0, .40), .035, "gloss", "#e8372e", 10, 8)
    p.pipe(curve([(.17, 0, .12), (.27, 0, .16), (.33, 0, .30)], 8), .035, "gloss", "#3f9fe0", 9), p.pipe(curve([(-.18, 0, .26), (-.32, 0, .27), (-.32, 0, .12), (-.19, 0, .10)], 12), .022, "gloss", "#ffffff", 8)
    for k in range(8):
        t = 2 * PI * k / 8
        p.ball((.205 * math.cos(t), .205 * math.sin(t), .17), .03, "gloss", "#ffffff", 8, 6)
    uit["Vondst3"] = p
    p = Part()                                              # a ruby as big as a fist
    p.lathe([(0, 0), (.26, .27), (.17, .38), (0, .385)], "kristal", (1., .16, .22, 1.), 8, (0, 0, .03), 4), p.lathe([(.12, 0), (.14, .04), (.09, .12), (.07, .12)], "gloss", GOUD_, 16)
    uit["Vondst4"] = p
    p = Part()                                              # a trumpet
    p.pipe([(-.30, 0, .30), (.18, 0, .30)], .022, "gloss", GOUD_, 10), draai(p, [(.022, 0), (.035, .10), (.13, .19), (.15, .20), (.12, .18), (.02, .08)], "gloss", GOUD_, 18, (.14, 0, .30), R=roty(PI / 2))
    p.pipe(curve([(-.20, 0, .30), (-.24, 0, .24), (-.20, 0, .18), (.04, 0, .18), (.08, 0, .24), (.04, 0, .30)], 20), .020, "gloss", GOUD_, 8)
    for x in (-.12, -.05, .02):
        p.cyl((x, 0, .16), (x, 0, .38), .024, "gloss", "#e8e0c8", 9), p.ball((x, 0, .395), .026, "gloss", "#e8372e", 8, 6)
    p.lathe([(.16, 0), (.16, .03), (.03, .05), (.02, .17)], "gloss", "#7a3b22", 16)
    uit["Vondst5"] = p
    p = Part()                                              # a starfish that waves
    n = 50
    t = np.arange(n) * 2 * PI / n
    R = .15 + .15 * (.5 + .5 * np.cos(5 * t)) ** 1.6
    K = np.stack([np.column_stack([f * R * np.sin(t), np.full(n, d_), .30 + f * R * np.cos(t)]) for f, d_ in ((.02, -.06), (.55, -.055), (.9, -.03), (1., .0), (.9, .03), (.55, .055), (.02, .07))])
    vel(p, "gloss", K, rgb("#ff7f3f"), dicht=True, om=False)
    for s in (-1, 1):
        p.ball((s * .05, .065, .34), .034, "gloss", "#ffffff", 8, 6), p.ball((s * .05, .094, .34), .016, "gloss", "#20242a", 6, 5)
    p.pipe(curve([(-.05, .066, .27), (0, .075, .245), (.05, .066, .27)], 8), .010, "gloss", "#a83a1a", 6)
    for k in range(5):
        for f in (.45, .75):
            a = 2 * PI * k / 5
            if not (k == 0 and f < .5):
                p.ball((f * .30 * math.sin(a), .045 * (1.3 - f), .30 + f * .30 * math.cos(a)), .016, "gloss", "#ffc090", 6, 5)
    p.lathe([(.12, 0), (.12, .03), (.03, .05)], "gloss", "#38a6ea", 14)
    uit["Vondst6"] = p
    p = Part()                                              # an egg with somebody in it
    n = 32
    t = np.arange(n) * 2 * PI / n
    zig = .20 + .035 * np.where(np.arange(n) % 4 < 2, 1., -1.)
    K = np.stack([np.column_stack([r * np.cos(t), r * np.sin(t), z]) for r, z in ((.01, np.zeros(n)), (.11, np.full(n, .01)), (.185, np.full(n, .09)), (.21, zig), (.19, zig - .005), (.15, np.full(n, .08)), (.01, np.full(n, .06)))])
    vel(p, "gloss", K, rgb("#f4ead0"), dicht=True, om=True)
    p.ball((0, 0, .25), .155, "gloss", "#6cc85a", 16, 12), p.ball((0, .12, .23), .085, "gloss", "#8ad87a", 12, 9)
    for s in (-1, 1):
        p.ball((s * .07, .09, .34), .045, "gloss", "#ffffff", 10, 8), p.ball((s * .075, .127, .345), .020, "gloss", "#20242a", 8, 6), p.ball((s * .03, .20, .25), .009, "gloss", "#2f6a2a", 6, 5)
    p.lathe([(.12, .0), (.09, .06), (0, .10)], "gloss", "#f4ead0", 10, (0, -.01, .385))
    for k in range(6):
        p.ball((.19 * math.cos(k * 1.05), .19 * math.sin(k * 1.05), .10), .025, "gloss", "#58b4e8", 8, 6)
    uit["Vondst7"] = p
    return uit


def schatvlag():
    """The flag on the crown: a skull that laughs, bandana and all. It blows along +x, mast at the origin."""
    p = Part()
    U, V = np.linspace(0, 1, 90), np.linspace(0, 1, 60)
    W = lambda u, v: np.array([3.4 * u, .22 * math.sin(u * 6.5 + v * .8) * u ** .7, -2.2 * v - .10 * u])
    K = np.array([[W(u, v) for u in U] for v in V])
    c = np.zeros(K.shape[:2] + (4,))
    c[..., 3] = 1
    for i, v in enumerate(V):
        for j, u in enumerate(U):
            x, z = (u - .5) * 3.4, (.5 - v) * 2.2
            kl = "#20242c"
            if (x / .62) ** 2 + ((z - .10) / .58) ** 2 < 1 or (abs(x) < .34 and -.72 < z < -.2):
                kl = "#f6f0e0"
                if z > .30:
                    kl = "#d8322b"
                if any((abs(x) - .24) ** 2 + (z - .06) ** 2 < .15 ** 2 for _ in (0,)) or (abs(x) < .08 and -.24 < z < -.1):
                    kl = "#20242c"
                if -.50 < z < -.36 and abs(x) < .30:
                    kl = "#20242c"
            c[i, j] = rgb(kl)
    for om, y in ((False, -.012), (True, .012)):
        vel(p, "fabric", K + np.array([0, y, 0]), c, om=om)
    p.pipe([(0, 0, .1), (0, 0, -2.4)], .03, "fabric", TOUW_, 6)
    return {"Schatvlag": p}


GEBOUWEN = (schedel,)
DINGEN = (deksel, tong, liftton, greep, kruis, fakkelpaal, vondsten, schatvlag)
