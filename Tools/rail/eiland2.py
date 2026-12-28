"""One new thing to do on each of the three islands (round eight, step 2): the bowl for skateboards with the children who ride in it, his own hangar, the
place to watch planes from. Parts Eil<Name>, like eiland.py. The bowl is ground in the game: `rise` here is skate::Rise in Source/Eiland/IslandSkate.cpp, the same numbers."""
from werk import *
from eiland import loft, vleugel, ster, voetbal, TEAL, ORANGE, CREAM, WIT, GEEL, ROOD, ZWART, BLAUW

# ------------------------------------------------------------------ the bowl (IslandSkate.h)
RADIUS, RUN, HIGH, DECK, SLOPE, FLOW = 5.6, 3.96, 1.64, 3.2, .30, 6.0
ROUNDS = ((-13., 0., 9.), (1., 2.5, 8.5), (14., -1., 9.)); VOLCANO = (-13., 0., 3.0, .70)


def edge(u, v):
    d = None
    for x, y, r in ROUNDS:
        e = np.hypot(u - x, v - y) - r
        if d is None:
            d = e
        else:
            h = np.maximum(FLOW - np.abs(d - e), 0) / FLOW; d = np.minimum(d, e) - h * h * FLOW * .25
    return d


def rise(u, v):
    d = edge(u, v); s = np.clip(RUN + d, 0, RUN); z = RADIUS - np.sqrt(RADIUS ** 2 - s * s)
    r = np.hypot(u - VOLCANO[0], v - VOLCANO[1]) / VOLCANO[2]; k = np.clip(1 - r * r, 0, 1); z = z + VOLCANO[3] * k * k * (3 - 2 * k)
    return np.where(d >= 0, np.where(d < DECK, HIGH, HIGH - (d - DECK) * SLOPE), z)


def rand(off, n=220):
    """The line that lies `off` metres outside the edge, seen from the middle: n points."""
    out = []
    for a in np.arange(n) / n * 2 * PI:
        c, s = math.cos(a), math.sin(a); lo, hi = 0.5, 45.0
        rs = np.linspace(0, 45, 451); e = edge(rs * c, 1.0 + rs * s) - off; k = np.where((e[:-1] < 0) & (e[1:] >= 0))[0]
        if not len(k):
            out.append((0, 1.0)); continue
        lo, hi = rs[k[-1]], rs[k[-1] + 1]
        for _ in range(24):
            m = (lo + hi) / 2
            lo, hi = (m, hi) if float(edge(m * c, 1.0 + m * s)) < off else (lo, m)
        out.append((lo * c, 1.0 + lo * s))
    return np.array(out)


def snij(P, N, T, g, t):
    """Cuts every triangle where the field g (one number a point) passes t, so that a line of paint runs smoothly and not along the mesh. Returns the new points, normals, triangles and g."""
    h = g[T] > t; mix = h.any(1) & ~h.all(1); keep = T[~mix]; P, N, g, nieuw, punt = list(P), list(N), list(g), [], {}
    def kruis(a, b):
        k = (min(a, b), max(a, b))
        if k not in punt:
            w = (t - g[a]) / (g[b] - g[a]); punt[k] = len(P); P.append(P[a] + (P[b] - P[a]) * w); m = N[a] + (N[b] - N[a]) * w; N.append(m / np.linalg.norm(m)); g.append(t)
        return punt[k]
    for tri, u in zip(T[mix], h[mix]):
        i = int(np.argmax(u)) if u.sum() == 1 else int(np.argmin(u)); a, b, c = (int(tri[(i + k) % 3]) for k in range(3)); x, y = kruis(a, b), kruis(a, c); nieuw += [(a, x, y), (x, b, c), (x, c, y)]
    return np.array(P), np.array(N), np.vstack([keep, np.array(nieuw, int).reshape(-1, 3)]), np.array(g)


def bak(p):
    """The pool: smooth concrete with broad waves of colour, a steel lip, a deck with a white edge, and a bank of grass behind it."""
    st = .36; U = np.arange(-24, 25.01, st); V = np.arange(-12.5, 13.01, st); u, v = (q.ravel() for q in np.meshgrid(U, V, indexing="ij")); k = 1e-3
    vlak = lambda u, v: np.where(edge(u, v) > 0, HIGH, rise(u, v)); golf = lambda u, v: edge(u, v) + .9 * np.sin(u * .32 + v * .18) + .5 * np.sin(v * .5 - u * .2); berg = lambda u, v: np.hypot(u - VOLCANO[0], v - VOLCANO[1])
    i = np.arange(len(u)).reshape(len(U), len(V)); a, b, c, e = (q.ravel() for q in (i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:])); T = np.vstack([np.column_stack([a, b, c]), np.column_stack([a, c, e])])
    P = np.column_stack([u, v, vlak(u, v)]); d = edge(u, v); door = lambda u, v: RADIUS - np.sqrt(RADIUS ** 2 - np.clip(RUN + edge(u, v), 0, 5.) ** 2) + np.where(edge(u, v) < 0, rise(u, v) - (RADIUS - np.sqrt(RADIUS ** 2 - np.clip(RUN + edge(u, v), 0, RUN) ** 2)), 0)      # the slope goes on past the edge: no flat light under the lip
    N = np.column_stack([-(door(u + k, v) - door(u - k, v)) / 2 / k, -(door(u, v + k) - door(u, v - k)) / 2 / k, np.ones(len(u))]); N /= np.linalg.norm(N, axis=1, keepdims=True); T = T[(d[T] < 0).any(1)]
    for f, ts in ((edge, (0.,)), (golf, (-6.2, -4.1, -3.65, -1.65)), (berg, (2.6, 1.6, .62))):
        for t in ts:
            P, N, T, _ = snij(P, N, T, f(P[:, 0], P[:, 1]), t)
    m = P[T].mean(1); T = T[edge(m[:, 0], m[:, 1]) < 0]; m = P[T].mean(1); g, r = golf(m[:, 0], m[:, 1]), berg(m[:, 0], m[:, 1])
    kleur = np.select([r < .62, r < 1.6, r < 2.6, g < -6.2, g < -4.1, g < -3.65, g < -1.65], range(7), 7)
    for n, c in enumerate(("#f7f5ee", "#ffc93a", "#ff5f8f", "#cfd3d0", "#19b5ad", "#f7f5ee", "#ff5f8f", "#ffc93a")):
        q = T[kleur == n]
        if len(q):
            p.add("lak", P, q, N[q], None, np.tile(np.array([*rgb(c)[:3], 1.], F), (len(q), 3, 1)))
    lip = rand(0.); m = len(lip); ring = lambda off: np.column_stack([rand(off), np.full(m, 0.)])
    p.pipe([(x, y, HIGH + .015) for x, y in lip], .075, "chroom", WHITE, 10, True)
    def strook(o0, o1, z0, z1, mat, col):
        A, B = ring(o0), ring(o1); A[:, 2], B[:, 2] = z0, z1; P = np.stack([A, B], 1); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, mat, col, None, True, closed_u=True, flip=k[2] < 0)
    strook(0, 2.7, HIGH, HIGH, "beton", "#c9ccc8"); strook(2.7, 2.95, HIGH + .004, HIGH + .004, "nacht", WIT); strook(2.95, DECK, HIGH, HIGH, "beton", "#c9ccc8")
    strook(DECK, DECK + 5.0, HIGH, HIGH - 5.0 * SLOPE, "gras", "#6d9a3f"); strook(DECK + 5.0, DECK + 9.0, HIGH - 5.0 * SLOPE, HIGH - 9.0 * SLOPE, "gras", "#6d9a3f")
    # four masts with lamps over it, and boards that lean against the deck
    for a in (.35, 2.5, 3.8, 5.8):
        k = int(a / (2 * PI) * m); x, y = rand(DECK - .55)[k]; p.cyl((x, y, HIGH), (x, y, HIGH + 6.4), .07, "lak", TEAL, 12); t = -np.array([x, y - 1.0]) / math.hypot(x, y - 1.0)
        for w in (-.42, 0, .42):
            o = np.array([x + t[0] * .25 - t[1] * w, y + t[1] * .25 + t[0] * w, HIGH + 6.3]); p.box(o[0] - .16, o[0] + .16, o[1] - .16, o[1] + .16, o[2] - .10, o[2] + .10, "ijzer", "#22262a", .02); p.ball(o - [0, 0, .12], .12, "lamp", rgb("#fff4dc"), 10, 6)


def skater(p, fiets=False):
    """A child on a board (or a small bike), knees bent and arms out, 1.35 m tall with its helmet; it looks along +x, the wheels at z 0."""
    HUID, BROEK, TRUI, HELM, SCHOEN = ("#e8b48c", "#2f4a7c", "#ff8420", "#19b5ad", WIT) if not fiets else ("#9a6340", "#3a3f45", "#ffc91f", "#e2342c", "#2b7fd0")
    if not fiets:
        n = 15; xs = np.linspace(-.42, .42, n); lift = np.where(np.abs(xs) > .28, (np.abs(xs) - .28) ** 1.2 * .55, 0)
        for dz, c, m in ((0, "#8a5a33", "hout"), (.012, "#22262a", "rubber")):
            P = np.array([[(x, s * (.105 if abs(x) < .36 else .105 * math.sqrt(max(.05, 1 - ((abs(x) - .36) / .065) ** 2))), .105 + l + dz) for s in (-1, 1)] for x, l in zip(xs, lift)]); p.sheet(P, m, c, None, True, two=True)
        for x in (-.24, .24):
            p.box(x - .03, x + .03, -.09, .09, .055, .085, "chroom", WHITE, .008)
            for s in (-1, 1):
                p.cyl((x, s * .075, .032), (x, s * .115, .032), .032, "lak", GEEL, 14)
        voet = [(-.20, .0, .14), (.20, .0, .14)]; heup, borst = (-.03, .02, .56), (.03, .0, .88); knie = [(-.13, -.02, .36), (.20, -.02, .38)]; hand = [(-.36, .16, .92), (.42, -.10, .98)]
    else:
        for x in (-.40, .42):
            q = Part(); q.lathe([(.17, -.02), (.225, -.02), (.235, 0), (.225, .02), (.17, .02), (.17, -.02)], "rubber", "#1b1d20", 26, hard=50); q.lathe([(.02, -.03), (.035, 0), (.02, .03)], "chroom", WHITE, 10)
            for k in range(8):
                a = k * PI / 4; q.cyl((.03 * math.cos(a), .03 * math.sin(a), 0), (.175 * math.cos(a), .175 * math.sin(a), 0), .006, "chroom", WHITE, 5)
            p.put(q, [(x, 0, .235)], R=rotx(PI / 2))
        A = dict(b=(-.40, 0, .235), t=(-.04, 0, .26), z=(-.16, 0, .52), s=(.27, 0, .55), v=(.42, 0, .235), h=(.25, 0, .70))
        for a, b in ("bt", "bz", "tz", "ts", "zs", "hv"):
            p.cyl(A[a], A[b], .022, "lak", ROOD, 10)
        p.pipe([(.22, -.30, .78), (.24, -.12, .74), (.25, 0, .70), (.24, .12, .74), (.22, .30, .78)], .016, "chroom", WHITE, 8); p.box(-.27, -.08, -.05, .05, .53, .57, "rubber", "#22262a", .02)
        voet = [(-.13, -.11, .20), (.06, .11, .30)]; heup, borst = (-.20, 0, .72), (.02, 0, 1.02); knie = [(.05, -.10, .52), (.16, .10, .60)]; hand = [(.21, -.26, .80), (.21, .26, .80)]
    heup, borst = np.array(heup), np.array(borst); as_ = unit(borst - heup)
    for k, (f, n) in enumerate(zip(voet, knie)):
        s = (-1, 1)[k]; h0 = heup + (np.array([s * .07, 0, -.02]) if not fiets else np.array([0, s * .07, -.02]))
        p.cyl(h0, n, .072, "stof", BROEK, 14, .058); p.ball(n, .060, "stof", BROEK, 12, 8); p.cyl(n, np.array(f) + [0, 0, .05], .056, "stof", BROEK, 14, .046)
        q = Part(); q.ball((0, 0, 0), .07, "lak", SCHOEN, 14, 8); p.put(q.moved(R=np.diag([1.45, .85, .62])), [np.array(f) + [.02, 0, .02]])
        p.ball(np.array(n) + ([0, -.045, 0] if not fiets else [.045, 0, 0]), .045, "lak", ZWART, 10, 6)
    R = along((0, 0, 0), as_); L = np.linalg.norm(borst - heup); q = Part(); q.lathe([(.02, -.09), (.095, -.07), (.125, .02), (.13, L * .55), (.145, L * .95), (.12, L + .07), (.055, L + .11), (.02, L + .12)], "stof", TRUI, 20, hard=70); p.put(q, [heup], R=R)
    for k, h in enumerate(hand):
        s = (-1, 1)[k]; sch = borst + (np.array([s * .13, 0, .02]) if not fiets else np.array([0, s * .14, .02])); h = np.array(h); el = (sch + h) / 2 + np.array([0, 0, -.05])
        p.cyl(sch, el, .048, "stof", TRUI, 12, .040); p.ball(el, .041, "stof", TRUI, 10, 6); p.cyl(el, h, .038, "stof", TRUI, 12, .032); p.ball(h, .043, "lak", HUID, 12, 8)
    kop = borst + np.array([.05, 0, .235]); p.cyl(borst + [0, 0, .06], kop, .045, "lak", HUID, 10); p.ball(kop, .125, "lak", HUID, 20, 12)
    q = Part(); t = np.linspace(-.05, PI / 2, 9); q.lathe(np.column_stack([np.maximum(1e-3, np.cos(t) * .150), np.sin(t) * .142]), "lak", HELM, 24, hard=70); p.put(q, [kop + [-.012, 0, .022]], R=roty(-.10)); p.pipe([kop + np.array([-.012 + math.cos(t) * .151, 0, .022 + math.sin(t) * .143]) for t in np.linspace(.35, 2.9, 11)], .022, "lak", WIT, 7)
    for s in (-1, 1):
        p.ball(kop + [.112, s * .045, .005], .016, "lak", ZWART, 8, 6)
    p.pipe([kop + np.array([.118 - .10 * abs(y) ** 1.0 * .6, y, -.045 + 2.2 * y * y]) for y in np.linspace(-.045, .045, 7)], .007, "lak", "#a8443a", 6)


# ------------------------------------------------------------------ his own hangar
def hangar(p):
    """A round roof with stars in red and white, open at the front (+x): 15 deep, 19 wide, 7.4 high inside. His aeroplane stands in it. Its floor is at z 0."""
    D, W, E = 15.0, 9.5, 2.6; a = np.linspace(0, PI, 25); boog = lambda k: [(-math.cos(t) * W * k, E * k + math.sin(t) * 5.0 * k) for t in a]
    buiten, binnen = [(-W, 0)] + boog(1.) + [(W, 0)], [(-W + .22, 0)] + [(y * .976, z * .976 + .03) for y, z in boog(1.)] + [(W - .22, 0)]
    n = 10; xs = np.linspace(-D / 2, D / 2, n + 1)
    for i in range(n):                                                 # sheets with broad bands, a rib at every joint
        for w, ln, c, f in (("lak", buiten, ROOD if i % 2 == 0 else WIT, 1), ("lak", binnen, CREAM, -1)):
            P = np.array([[(x, y, z) for y, z in ln] for x in (xs[i], xs[i + 1])]); k = np.cross(P[1, 12] - P[0, 12], P[0, 13] - P[0, 12]); p.sheet(P, w, c, None, True, flip=(k[2] * f) < 0)
    for x in xs[1:-1]:
        p.pipe([(x, y * 1.0, z) for y, z in binnen], .06, "ijzer", "#4a5057", 7)
    for x, s in ((D / 2, 1), (-D / 2, -1)):                            # the rims, front and back
        P = np.array([[(x, *o), (x, *i)] for o, i in zip(buiten, binnen)]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "lak", GEEL, None, False, flip=k[0] * s < 0)
    p.pipe([(D / 2 + .05, y, z + .04) for y, z in buiten], .12, "lak", GEEL, 9)
    achter = np.array(binnen); plaat(p, achter, [rrect(-6.8, -3.4, 2.0, 4.4, .5, 6), rrect(3.4, 6.8, 2.0, 4.4, .5, 6)], .0, -1, .16, "lak", CREAM, None, -D / 2 + .16); plaat(p, achter, [rrect(-6.8, -3.4, 2.0, 4.4, .5, 6), rrect(3.4, 6.8, 2.0, 4.4, .5, 6)], .0, 1, .02, "lak", CREAM, None, -D / 2 + .19)
    for y in (-5.1, 5.1):
        plaat(p, rrect(y - 1.74, y + 1.74, 1.96, 4.44, .5, 6), (), 0, -1, .03, "kamer", WHITE, None, -D / 2 + .10); p.box(-D / 2 + .06, -D / 2 + .22, y - .05, y + .05, 2.0, 4.4, "lak", WIT, .01); p.box(-D / 2 + .06, -D / 2 + .22, y - 1.7, y + 1.7, 3.15, 3.25, "lak", WIT, .01)
    # the doors stand open to both sides
    for s in (-1, 1):
        for k in range(2):
            y0, y1 = s * (W + .15 + k * 2.3), s * (W + 2.35 + k * 2.3); x = D / 2 + .10 + k * .14; p.box(x - .06, x + .06, min(y0, y1), max(y0, y1), .05, 4.0 - k * .0, "lak", WIT if k else ROOD, .02); q = Part(); plaat(q, ster(.62) + [(y0 + y1) / 2, 2.2], (), 0, 1, .03, "nacht", ROOD if k else WIT, None, x + .10); p.merge(q)
        p.box(D / 2 - .05, D / 2 + .42, min(s * W, s * (W + 4.8)), max(s * W, s * (W + 4.8)), 4.02, 4.18, "ijzer", "#4a5057", .02)
    # over the door his star, large and lit at night, with wings
    o = ster(1.35); q = Part(); plaat(q, o + [0, 8.55], (), 0, 1, .18, "nacht", GEEL, None, D / 2 + .34); p.merge(q)
    for s in (-1, 1):
        for k, (l, z) in enumerate(((3.6, 9.0), (3.0, 8.5), (2.3, 8.0))):
            q = Part(); plaat(q, chaikin([(s * 1.1, z - .16), (s * (1.1 + l * .6), z - .10), (s * (1.1 + l), z + .34), (s * (1.1 + l * .55), z + .24), (s * 1.1, z + .18)], 2), (), 0, 1, .10, "nacht", WIT, None, D / 2 + .26 - k * .02); p.merge(q)
    for y, z in buiten[2:-2:2]:
        p.ball((D / 2 + .14, y * .985, z), .11, "lamp", rgb("#ffe3a8"), 10, 6)
    # the floor with his star, and what belongs in a workshop
    p.box(-D / 2, D / 2, -W + .2, W - .2, -.6, .02, "beton", "#c3c6c4", 0); p.plate(ster(3.0) + [1.5, 0], (), .034, .012, "lak", GEEL); p.plate(ster(3.35) + [1.5, 0], (), .028, .006, "lak", ROOD)
    q = Part(); q.box(-1.9, 1.9, -.45, .45, .80, .92, "hout", "#a8713f", .02)
    for x in (-1.75, 1.75):
        for y in (-.36, .36):
            q.box(x - .06, x + .06, y - .06, y + .06, 0, .80, "hout", "#8a5a33", .01)
    q.box(-1.7, 1.7, -.38, .38, .22, .28, "hout", "#a8713f", .01); q.box(-1.1, -.45, -.25, .15, .92, 1.22, "lak", ROOD, .03); q.box(-1.12, -.43, -.27, .17, 1.18, 1.26, "lak", "#b0241e", .02); q.box(.4, .5, -.3, .3, .92, 1.0, "ijzer", "#4a5057", .01); q.cyl((.9, .1, .92), (.9, .1, 1.18), .09, "lak", BLAUW, 14); q.cyl((1.2, -.1, .92), (1.2, -.1, 1.1), .07, "lak", GEEL, 14)
    p.put(q, [(-D / 2 + .85, 0, .02)], yaw=PI / 2)
    q = Part(); q.box(-1.9, 1.9, -.04, .0, 0, 1.3, "hout", "#c89058", .01)      # the board with his tools
    for i, (h, c) in enumerate(((.7, ROOD), (.55, GEEL), (.8, TEAL), (.5, ORANGE), (.62, BLAUW), (.74, ROOD), (.5, GEEL))):
        x = -1.6 + i * .53; q.cyl((x, .03, 1.1), (x, .03, 1.1 - h * .55), .035, "lak", c, 10); q.cyl((x, .03, 1.1 - h * .5), (x, .03, 1.1 - h), .018, "chroom", WHITE, 8)
    p.put(q, [(-D / 2 + .26, 0, 1.35)], yaw=-PI / 2)
    for x, y in ((-5.6, -7.7),):
        for k in range(3):
            turned(p, [(.28, 0), (.50, 0), (.55, .06), (.55, .20), (.50, .26), (.28, .26)], (x, y, .03 + k * .27), "z", "rubber", "#17181a", 26)
    q = Part(); q.box(-.55, .55, -.32, .32, .12, 1.05, "lak", ROOD, .04)       # a chest on wheels
    for k in range(4):
        q.box(.555, .575, -.27, .27, .20 + k * .21, .36 + k * .21, "lak", "#f04a40", .01); q.box(.575, .60, -.14, .14, .29 + k * .21, .31 + k * .21, "chroom", WHITE, .005)
    p.put(q, [(-5.7, 7.5, .02)], yaw=-.4)
    for i, t in enumerate(np.linspace(-6.6, 6.6, 12)):                 # bunting under the roof
        z = 5.4 - .5 * (1 - (t / 6.6) ** 2); p.sheet(np.array([[(-3.4, t - .22, z), (-3.4, t, z - .5)], [(-3.4, t + .22, z), (-3.4, t + .001, z - .5)]]), "stof", (GEEL, ROOD, WIT, TEAL)[i % 4], None, True, two=True)
    p.pipe([(-3.4, t, 5.4 - .5 * (1 - (t / 6.6) ** 2) + .01) for t in np.linspace(-7.2, 7.2, 21)], .012, "ijzer", "#22262a", 5)
    for x in (-4.5, 0, 4.5):
        for y in (-3.6, 3.6):
            p.cyl((x, y, 6.6), (x, y, 5.7), .02, "ijzer", "#22262a", 6); turned(p, [(.05, .34), (.16, .30), (.46, .04), (.44, 0), (.14, .24), (.05, .26)], (x, y, 5.4), "z", "lak", TEAL, 22); p.ball((x, y, 5.52), .14, "lamp", rgb("#ffe9c0"), 12, 7)
    # a model of an aeroplane hangs from the roof
    q = Part(); from eiland import vliegtuig; vliegtuig(q, False); p.put(q, [(-5.4, 0, 5.4)], yaw=.5, scale=.09); p.cyl((-5.4, 0, 5.5), (-5.4, 0, 7.2), .008, "ijzer", "#22262a", 5)


# ------------------------------------------------------------------ the place to watch planes from
def kijker(p):
    """Binoculars on a post, for a child: two large eyes, handles, a step to stand on. They look along +x; the eyes at 1.18 m."""
    turned(p, [(.34, 0), (.34, .06), (.12, .16), (.085, .26), (.085, .86), (.14, .92), (.14, .98), (.02, 1.0)], (0, 0, 0), "z", "lak", TEAL, 24)
    p.box(-.09, .09, -.16, .16, .97, 1.06, "ijzer", "#3a3f45", .02)
    for s in (-1, 1):
        turned(p, [(.02, -.26), (.055, -.26), (.065, -.18), (.075, -.04), (.115, .06), (.125, .30), (.115, .32), (.105, .30), (.02, .27)], (0, s * .125, 1.18), "x", "lak", ORANGE, 24); q = Part(); q.lathe([(.02, 0), (.10, 0)], "darkglass", WHITE, 20); p.put(q, [(.285, s * .125, 1.18)], R=roty(PI / 2)); turned(p, [(.118, 0), (.132, .01), (.132, .05), (.118, .06)], (.28, s * .125, 1.18), "x", "chroom", WHITE, 24)
        p.pipe([(-.05, s * .20, 1.12), (-.12, s * .32, 1.06), (-.24, s * .34, 1.02)], .018, "chroom", WHITE, 8); p.cyl((-.19, s * .335, 1.035), (-.30, s * .345, 1.0), .026, "rubber", "#22262a", 10)
    p.box(-.10, .16, -.05, .05, 1.10, 1.24, "lak", ORANGE, .02); p.plate(ster(.10) + [0, 0], (), 1.25, .012, "lak", GEEL)
    p.box(-.95, -.38, -.36, .36, 0, .20, "hout", "#a8713f", .02); p.box(-.93, -.40, -.34, .34, .20, .215, "rubber", "#3a4248", .004)


def uitkijk(p):
    """A round floor of planks on the hill, 6 m from the middle to its rail: open at the back (-x), three places for binoculars at the front, a bench, and a wind rose on the floor."""
    R = 6.0; n = 34
    for i in range(n):
        y0, y1 = -R + i * 2 * R / n, -R + (i + 1) * 2 * R / n; m = max(abs(y0), abs(y1)); h = math.sqrt(max(.3, (R - .12) ** 2 - m * m)); p.box(-h, h, y0 + .012, y1 - .012, .02, .10, "plankhout", ("#b98a55", "#a97a48", "#c29562")[i % 3], .006)
    turned(p, [(R - .5, -1.6), (R - .1, -1.6), (R - .1, .02), (R - .5, .02)], (0, 0, 0), "z", "steen", "#b9b2a4", 60)
    A = [a for a in np.linspace(-PI + .42, PI - .42, 27)]; P = [(R * .97 * math.cos(a), R * .97 * math.sin(a)) for a in A]
    for i, (x, y) in enumerate(P):
        p.box(x - .05, x + .05, y - .05, y + .05, .1, 1.02, "lak", WIT, .01); p.ball((x, y, 1.09), .075, "lamp" if i % 3 == 0 else "lak", rgb("#ffe3a8") if i % 3 == 0 else WIT, 10, 6)
    for z, r in ((.98, .04), (.62, .022), (.34, .022)):
        p.pipe([(x, y, z) for x, y in P], r, "lak", TEAL if r > .03 else WIT, 9)
    for k in range(8):                                                 # the rose: which way is the sea, which way is home
        a = k * PI / 4; l = 2.1 if k % 2 == 0 else 1.35; c, s = math.cos(a), math.sin(a)
        for t, col in ((1, ROOD if k == 0 else TEAL), (-1, WIT)):
            o = np.array([(c * .02, s * .02), (c * .5 * (1 if k % 2 == 0 else .8) - t * s * .30, s * .5 * (1 if k % 2 == 0 else .8) + t * c * .30), (c * l, s * l)]); p.plate(o if area(o) > 0 else o[::-1], (), .118 - .006 * (k % 2), .012 - .006 * (k % 2), "lak", col)
    q = Part()                                                         # the bench along the open side
    for z, y, h in ((.44, 0, .05), (.44, .16, .05), (.44, .32, .05), (.72, .44, .10), (.90, .47, .10)):
        q.box(-1.2, 1.2, y - .07, y + .07, z, z + h, "hout", "#b87a45", .012)
    for x in (-1.0, 1.0):
        q.box(x - .05, x + .05, -.04, .40, .1, .44, "ijzer", "#3a3f45", .01); q.box(x - .04, x + .04, .40, .46, .1, 1.0, "ijzer", "#3a3f45", .01)
    p.put(q, [(-2.6, 3.4, 0)], yaw=PI / 2 + .75); p.put(q, [(-2.6, -3.4, 0)], yaw=PI / 2 - .75)


LOOSE = ("EilBak", "EilSkaterA", "EilSkaterB", "EilHangar", "EilUitkijk", "EilKijker")


def make(parts, seats):
    bak(parts["EilBak"]); skater(parts["EilSkaterA"]); skater(parts["EilSkaterB"], True); hangar(parts["EilHangar"]); kijker(parts["EilKijker"]); uitkijk(parts["EilUitkijk"])


def views(parts, out):
    P = parts
    look_at(scene([(P["EilBak"], (0, 0, 0)), (P["EilSkaterA"], (-6, 1, 0.1)), (P["EilSkaterB"], (4, 1, .05))]), {"eil_bak": ((-30, -26, 9), (0, 0, 0), 52), "eil_bak_oog": ((-26, -3, 3.4), (0, 1, .6), 66)}, out, ground=-.02)
    look_at(scene([(P["EilSkaterA"], (0, 0, 0)), (P["EilSkaterB"], (0, 1.6, 0))]), {"eil_skaters": ((2.6, -2.2, 1.2), (0, .7, .62), 42)}, out, ground=0)
    look_at(scene([(P["EilHangar"], (0, 0, 0))]), {"eil_hangar": ((24, -12, 3.0), (2, 0, 4.0), 56), "eil_hangar_in": ((6.5, 4.5, 2.2), (-5, -1, 2.6), 78)}, out, ground=0)
    look_at(scene([(P["EilUitkijk"], (0, 0, 0))] + [(P["EilKijker"], (4.6 * math.cos(a), 4.6 * math.sin(a), .1), math.degrees(a)) for a in (-.6, 0, .6)]), {"eil_uitkijk": ((-9.5, -5, 4.2), (1, 0, .6), 60)}, out, ground=0)
