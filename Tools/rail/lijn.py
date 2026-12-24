"""The line: track with sleepers, stones and fishplates, points, signals, overhead wire, a stone viaduct, a steel bridge, tunnels, crossings,
platforms and what stands on them. Pieces run along +x from their origin (the game lays them along the course, whatever that is)."""
from werk import *

SLEEPER = -.20                                                  # the top of a sleeper: where he walks (Rail::Ballast)
CONC, RED, WHT, YEL, BLU, GRN = "#cfcabd", "#d0281e", "#f7f3ea", "#f4c21c", "#1f5f9a", "#2f9e57"


def rails(p, L, inside=True):
    """Two rails with foot, web and a polished head."""
    o = np.array([(-.070, -.172), (.070, -.172), (.070, -.162), (.018, -.145), (.009, -.130), (.009, -.050), (.034, -.040), (.036, -.012), (.026, 0), (-.026, 0), (-.036, -.012), (-.034, -.040), (-.009, -.050), (-.009, -.130), (-.018, -.145), (-.070, -.162)])
    for s in (-1, 1):
        y = s * (GAUGE / 2 + .036)
        q = Part(); beam(q, 0, L, o, "spoorstaal", "#6d4a33", 30)
        p.put(q, [(0, y, 0)])
        p.box(0, L, y - .024, y + .024, -.004, .0012, "chroom", "#c9ced2", 0)


def stones(p, n, L, half, rng, holes, top=-.262, shoulder=True, size=(.030, .062), tone=None):
    """Loose ballast: n stones over the bed, none on the sleepers or the rails. holes: x of the sleepers."""
    import bmesh
    kinds = []
    for k in range(5):
        P = unit(rng.normal(size=(10, 3))) * rng.uniform(.72, 1.1, (10, 1)) * [1.15, .9, .75]
        bm = bmesh.new()
        for q in P:
            bm.verts.new(q)
        bmesh.ops.convex_hull(bm, input=bm.verts); bm.verts.index_update(); bm.faces.ensure_lookup_table()
        V = np.array([v.co for v in bm.verts]); T = np.array([[v.index for v in f.verts] for f in bm.faces if len(f.verts) == 3]); bm.free()
        c = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
        T = np.where(((c * (V[T].mean(1) - V.mean(0))).sum(1) < 0)[:, None], T[:, ::-1], T)
        kinds.append(Part()); kinds[-1].add("ballast", V, T, None, None, WHITE)
    x, y = rng.uniform(.03, L - .03, n), rng.uniform(-half, half, n)
    keep = np.ones(n, bool)
    for h in holes:
        keep &= ~((np.abs(x - h) < .155) & (np.abs(y) < 1.33) & (rng.random(n) > .10))
    keep &= np.abs(np.abs(y) - GAUGE / 2 - .036) > .10
    x, y = x[keep], y[keep]
    z = np.where(np.abs(y) < 1.75, top, top - (np.abs(y) - 1.75) * .383) + rng.uniform(-.012, .020, len(x))
    if not shoulder:
        z = np.full(len(x), top) + rng.uniform(-.012, .020, len(x))
    r = rng.uniform(*size, len(x))
    R = np.einsum("nij,njk->nik", np.stack([rotz(t) for t in rng.uniform(0, 6.28, len(x))]), np.stack([rotx(t) for t in rng.uniform(-.7, .7, len(x))]))
    g = rng.uniform(.50, .92, (len(x), 1)) * np.where(rng.random((len(x), 1)) < .12, np.array([[1.06, .92, .80]]), np.array([[1.0, .985, .96]]))
    which = rng.integers(0, 5, len(x))
    for k in range(5):
        m = which == k
        p.put(kinds[k], np.stack([x, y, z], 1)[m], R=R[m], scale=r[m], tint={"ballast": g[m]})


def track(p, wood=True, joint=False, L=4.0, ballast=True, flat_=False, seed=1):
    rng = np.random.default_rng(seed)
    rails(p, L)
    n = 6
    xs = (np.arange(n) + .5) * L / n
    for i, x in enumerate(xs):
        if wood:
            tone = rng.uniform(.78, 1.12)
            c = np.array(rgb("#6f5038")); c[:3] *= tone
            p.box(x - .125, x + .125, -1.28 + rng.uniform(-.03, .03), 1.28 + rng.uniform(-.03, .03), SLEEPER - .16, SLEEPER, "biels", c, .012, rotz(rng.uniform(-.012, .012)))
            for s in (-1, 1):                                    # iron bands on the sawn ends
                p.box(x - .128, x + .128, s * 1.20 - .012, s * 1.20 + .012, SLEEPER - .12, SLEEPER + .003, "ijzer", "#4a3a30", 0)
        else:
            o = np.array([(-.15, SLEEPER - .16), (.15, SLEEPER - .16), (.11, SLEEPER), (-.11, SLEEPER)])
            q = Part().plate(o, (), 1.28, 2.56, "beton", CONC); p.put(q, [(x, 0, 0)], R=side(1))
        for s in (-1, 1):
            y = s * (GAUGE / 2 + .036)
            if wood:
                p.box(x - .10, x + .10, y - .17, y + .17, SLEEPER, SLEEPER + .022, "spoorstaal", "#5d4030", .004)
            for e in (-1, 1):
                p.pipe([(x - .055, y + e * .105, SLEEPER + .025), (x - .03, y + e * .052, SLEEPER + .055), (x + .03, y + e * .052, SLEEPER + .055), (x + .055, y + e * .105, SLEEPER + .025)], .011, "spoorstaal", "#7a5238" if wood else "#3b3f43", 5)
                p.cyl((x, y + e * .115, SLEEPER), (x, y + e * .115, SLEEPER + .058), .020, "spoorstaal", "#8a6248", 6)
    if joint:                                                    # fishplates with four bolts, and the gap that says da-dumm
        x = L / 2
        for s in (-1, 1):
            y = s * (GAUGE / 2 + .036)
            p.box(x - .006, x + .006, y - .0375, y + .0375, -.05, .003, "ijzer", "#0f0f10", 0)
            for e in (-1, 1):
                p.box(x - .30, x + .30, y + e * .012, y + e * .034, -.128, -.058, "spoorstaal", "#7c5a44", .005)
                for d in (-.22, -.08, .08, .22):
                    p.cyl((x + d, y + e * .034, -.093), (x + d, y + e * .056, -.093), .019, "spoorstaal", "#9a7458", 6)
    if ballast:
        stones(p, 5200 if not flat_ else 3600, L, 3.05 if not flat_ else 2.2, rng, xs, shoulder=not flat_)


def points(parts):
    """The tongues of a set of points (they slide .12 m sideways), and beside it the stand with its weight and a lamp that turns."""
    p = parts["WisselTong"]
    for s in (-1, 1):
        y = s * (GAUGE / 2 - .055)
        o = [(0, y - .004), (4.6, y - .040), (4.6, y + .004), (0, y + .004)] if s > 0 else [(0, y - .004), (4.6, y - .004), (4.6, y + .040), (0, y + .004)]
        q = Part().plate(o, (), -.002, .13, "chroom", "#c9ced2"); p.put(q)
    for x in (.35, 1.9):
        p.cyl((x, -.68, -.09), (x, .68, -.09), .022, "ijzer", "#3a3d41", 8)
    p.cyl((.35, .6, -.10), (.35, 2.15, -.10), .025, "ijzer", "#3a3d41", 8)
    b = parts["WisselBok"]
    b.box(-.45, .45, -.28, .28, -.30, -.16, "biels", "#6f5038", .015)
    b.cyl((0, 0, -.16), (0, 0, 1.02), .055, "ijzer", INK, 14); b.box(-.17, .17, -.12, .12, -.16, .14, "ijzer", INK, .02)
    b.pipe([(0, .08, .06), (0, .34, .20), (0, .62, .16)], .022, "lak", WHT, 8); b.ball((0, .70, .15), .13, "lak", RED, 18, 11)
    l = parts["WisselLamp"]                                       # turns round its foot
    l.cyl((0, 0, 0), (0, 0, .06), .05, "ijzer", INK, 12); l.box(-.16, .16, -.16, .16, .06, .42, "lak", INK, .02); turned(l, [(.20, .42), (.05, .54), (.05, .60), (.01, .62)], (0, 0, 0), "z", "lak", INK, 4)
    for a in range(4):
        q = Part(); q.plate(rect(-.115, .115, .11, .37), (), .163, .004, "lamp", rgb("#ffffff" if a % 2 else "#ffb52e")); l.put(q, R=rotz(a * PI / 2) @ side(1))
    for a in (1, 3):                                              # an arrow
        q = Part(); q.plate(np.array([(-.07, .24), (.01, .33), (.01, .27), (.08, .27), (.08, .21), (.01, .21), (.01, .15)]), (), .166, .003, "lak", INK); l.put(q, R=rotz(a * PI / 2) @ side(1))
    s = parts["Stootblok"]                                        # the end of a siding: it stops what comes along -x
    for y in (-.75, .75):
        s.sweep([(1.8, y, -.18), (.35, y, .75), (.0, y, 1.0)], [(-.05, -.07), (.05, -.07), (.05, .07), (-.05, .07)], "spoorstaal", "#7c5a44", True, up=(0, 0, 1)); s.box(-.05, .08, y - .06, y + .06, -.18, 1.35, "spoorstaal", "#7c5a44", .01)
    s.box(-.22, .02, -1.35, 1.35, .72, 1.22, "biels", "#e9e2d2", .02)
    for k in range(5):
        q = Part().plate(np.array([(-1.3 + k * .56, .73), (-1.02 + k * .56, .73), (-.78 + k * .56, 1.21), (-1.06 + k * .56, 1.21)]).clip([-1.34, 0], [1.34, 9]), (), .222, .005, "lak", RED); s.put(q, R=BACK)
    for y in (-.9, .9):
        turned(s, [(.10, 0), (.07, .05), (.07, .14), (.17, .15), (.17, .19), (.01, .20)], (-.22, y, .97), "x", "ijzer", INK, 18, s=-1)
    s.cyl((.0, 0, 1.22), (.0, 0, 1.45), .03, "ijzer", INK, 8); turned(s, [(.02, -.10), (.11, -.09), (.11, .09), (.02, .10)], (0, 0, 1.56), "x", "lamp", rgb("#ff3524"), 18)
    rng = np.random.default_rng(3); stones(s, 700, 2.6, 1.7, rng, (), top=-.20)


def signals(parts):
    """A semaphore with a ladder and a colour light signal. Their lamps are pieces of their own: the game shows the one that burns."""
    p = parts["Seinpaal"]
    for z in np.arange(0, 6.3, .7):                               # a lattice mast that gets thinner
        a, b = .20 - z * .018, .20 - (z + .7) * .018
        for sx, sy in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
            p.cyl((sx * a, sy * a, z), (sx * b, sy * b, z + .7), .020, "lak", WHT, 6)
        for k in range(4):
            q = [(-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1)]
            (x0, y0), (x1, y1) = q[k], q[k + 1]
            p.cyl((x0 * a, y0 * a, z), (x1 * b, y1 * b, z + .7), .012, "lak", WHT, 5); p.cyl((x1 * b, y1 * b, z + .7), (x0 * b, y0 * b, z + .7), .012, "lak", WHT, 5)
    p.box(-.35, .35, -.35, .35, -.5, .10, "beton", CONC, .03)
    turned(p, [(.07, 0), (.10, .05), (.05, .10), (.05, .30), (.09, .36), (.01, .62)], (0, 0, 6.85), "z", "lak", RED, 14)
    p.box(-.10, .10, -.10, .10, 6.2, 6.9, "lak", WHT, .02)
    for y in (-.13, .13):                                         # ladder at the back
        p.cyl((.42, y, 0), (.20, y, 6.2), .014, "ijzer", INK, 6)
    for z in np.arange(.3, 6.1, .32):
        x = .42 - .22 * z / 6.2; p.cyl((x, -.13, z), (x, .13, z), .010, "ijzer", INK, 5)
    p.box(.05, .55, -.35, .35, 5.35, 5.39, "ijzer", INK, .005)
    p.box(-.34, -.10, .22, .42, 6.18, 6.52, "lak", INK, .02)      # the lamp behind the two glasses of the arm
    a = parts["SeinArm"]                                          # turns round x at its origin; it points along +y (to the right of the line)
    q = Part().plate(np.array([(-.10, -.13), (1.50, -.17), (1.50, .17), (-.10, .13)]), (), .02, .035, "lak", RED); q.plate(np.array([(1.02, -.156), (1.20, -.162), (1.20, .162), (1.02, .156)]), (), .024, .043, "lak", WHT)
    q.plate(circle(1.62, 0, .23, 24), (), .02, .035, "lak", RED); q.plate(circle(1.62, 0, .16, 24), (), .024, .043, "lak", WHT)
    q.plate(circle(-.32, .12, .15, 20), [circle(-.32, .12, .11, 20)], .02, .035, "ijzer", INK); q.plate(circle(-.32, -.19, .15, 20), [circle(-.32, -.19, .11, 20)], .02, .035, "ijzer", INK)
    a.put(q, R=BACK); a.cyl((-.06, 0, 0), (.10, 0, 0), .045, "ijzer", INK, 12)
    p = parts["Sein"]                                             # three lights on a mast with a white-edged shield
    p.cyl((0, 0, 0), (0, 0, 4.2), .075, "lak", "#d7dbde", 16); p.box(-.3, .3, -.3, .3, -.5, .10, "beton", CONC, .03)
    o = np.array([(.34 * math.cos(t), 4.98 + .34 * math.sin(t)) for t in np.linspace(0, PI, 15)] + [(-.34 + .34 - .34 * math.cos(t), 3.92 - .34 * math.sin(t)) for t in np.linspace(0, PI, 15)])
    q = Part().plate(o, (), 0, .05, "lak", INK); q.plate(o * [1.10, 1.0] + (o - o.mean(0)) * [0, .045], (), -.012, .03, "lak", WHT)
    for z in (3.95, 4.45, 4.95):
        q.lathe([(.13, 0), (.13, .05), (.10, .05), (.10, 0)], "lak", INK, 20) if False else None
    p.put(q, [(-.10, 0, 0)], R=BACK)
    for z in (3.95, 4.45, 4.95):                                  # hoods
        t = np.linspace(-.25, PI + .25, 15)
        P = np.array([[(-.10 - d, .155 * math.cos(a), z + .155 * math.sin(a)) for a in t] for d in (0, .28)]); p.sheet(P, "lak", INK, None, True, two=True)
        p.cyl((-.152, 0, z), (-.156, 0, z), .125, "gloss", "#3a3f44", 20)
    p.box(.04, .34, -.15, .15, 1.0, 1.5, "lak", "#d7dbde", .02)
    for name, col in (("LampRood", "#ff2a18"), ("LampGeel", "#ffb01e"), ("LampGroen", "#26ff6a")):
        l = parts[name]; turned(l, [(.115, 0), (.10, .03), (.05, .05), (.005, .055)], (0, 0, 0), "x", "schijn", rgb(col), 20, s=-1)
    b = parts["Bordje"]                                           # a round speed board and a kilometre stone
    b.cyl((0, 0, 0), (0, 0, 2.2), .035, "lak", "#d7dbde", 10); q = Part().plate(circle(0, 2.45, .36, 30), (), .02, .03, "lak", YEL); q.plate(circle(0, 2.45, .36, 30), [circle(0, 2.45, .31, 30)], .024, .038, "lak", INK); b.put(q, R=BACK)
    q = Part().plate(np.array([(-.05, 2.30), (.02, 2.30), (.02, 2.62), (-.05, 2.62)]), (), .025, .004, "lak", INK)
    s = parts["Steen"]; s.put(Part().prism([(-.14, -.17), (.14, -.17), (.14, .17), (-.14, .17)], -.4, .62, "blok", "#f1ece0")); turned(s, [(.17, 0), (.16, .08), (.09, .15), (.01, .17)], (0, 0, .62), "z", "blok", "#f1ece0", 16); s.box(-.15, .15, -.18, .18, .30, .42, "lak", RED, .005)


WIRE, MESS = 5.62, 6.95                                          # height of the contact wire and of the one that carries it


def wires(parts):
    """A mast with its bracket (origin in the middle of the track, the mast right of it at 3.05 m) and 30 m of overhead wire."""
    p = parts["Mast"]
    y = 3.05
    p.box(-.34, .34, y - .34, y + .34, -1.4, -.35, "beton", CONC, .04)
    for e in (-1, 1):                                             # an H-beam, light green like the real ones
        p.box(-.11, .11, y + e * .11 - .010, y + e * .11 + .010, -.4, 7.9, "brugstaal", "#9fb8a4", .003)
    p.box(-.008, .008, y - .10, y + .10, -.4, 7.9, "brugstaal", "#8fa894", 0)
    p.pipe([(0, y - .12, 7.45), (0, .15, MESS + .10)], .030, "brugstaal", "#9fb8a4", 8); p.pipe([(0, y - .12, 6.0), (0, .9, MESS + .0)], .030, "brugstaal", "#9fb8a4", 8); p.pipe([(0, 1.9, 6.45), (0, -.55, 6.05), (0, -.62, WIRE + .10)], .020, "brugstaal", "#9fb8a4", 7)
    for z, t in ((7.45, -.18), (6.0, .42)):
        d = unit(np.array([0, .15 - (y - .12), MESS + .10 - 7.45] if z > 7 else [0, .9 - (y - .12), MESS - 6.0]))
        for k in range(4):
            q = np.array([0, y - .22, z]) + d * (.10 + k * .09); p.cyl(q, q + d * .045, .085, "gloss", "#7a3b22", 14)
    p.box(-.16, .16, y - .14, y - .118, 1.7, 2.1, "lak", YEL, .006); q = Part().plate(np.array([(-.03, 1.76), (.05, 1.92), (.0, 1.92), (.03, 2.05), (-.05, 1.89), (.0, 1.89)]), (), 0, .003, "lak", INK); p.put(q, [(0, y - .143, 0)], R=side(-1))
    w = parts["Draad"]                                            # one span: the carrying wire hangs through, droppers hold the lower one level
    L = 30.0
    t = np.linspace(0, 1, 17)
    sag = lambda t: MESS - .62 * 4 * t * (1 - t)
    w.pipe([(L * q, 0, sag(q)) for q in t], .013, "ijzer", "#54585c", 5)
    w.pipe([(0, 0, WIRE), (L, 0, WIRE)], .012, "ijzer", "#6a4a36", 5)
    for q in np.arange(1, 8) / 8:
        w.cyl((L * q, 0, WIRE), (L * q, 0, sag(q)), .007, "ijzer", "#54585c", 4)


def viaduct(parts):
    """12 m of a stone viaduct: one arch between two piers, parapets at the railing line (Rail::Deck), lamps; its pier is stretched down."""
    p = parts["Boog"]
    L, D, r = 12.0, DECK, 4.7
    zc = -1.95 - r                                                # centre of the arch
    t = np.linspace(0, PI, 25)
    arch = [(L / 2 + r * math.cos(a), zc + r * math.sin(a)) for a in t]
    o = [(0, zc), (0, -.45), (L, -.45), (L, zc)] + arch
    q = Part().plate(np.array(o), (), D - .25, 2 * (D - .25), "blok", "#e6dcc6"); p.put(q, R=side(1))
    for s in (-1, 1):                                             # voussoirs that stand out, a keystone, a string course, parapet with openings
        for k in range(17):
            a0, a1 = PI * k / 17 + .012, PI * (k + 1) / 17 - .012
            key = k == 8
            ro = r + (.85 if key else .62)
            seg = [(L / 2 + rr * math.cos(a), zc + rr * math.sin(a)) for rr, aa in ((r - .02, (a0, a1)), (ro, (a1, a0))) for a in aa]
            plaat(p, seg, (), D - .25 + (.16 if key else .09), s, .30, "blok", "#f6eedc" if (k % 2 or key) else "#d9ceb6")
        p.box(0, L, s * (D - .22), s * (D + .10), -.62, -.38, "blok", "#f6eedc", .02) if s > 0 else p.box(0, L, -(D + .10), -(D - .22), -.62, -.38, "blok", "#f6eedc", .02)
        hs = [rrect(x - .55, x + .55, -.08, .62, .25, 6) for x in np.arange(1.5, 12, 1.5 * 1.0) if .9 < x < 11.1]
        hs = [rrect(x - .45, x + .45, -.06, .60, .28, 6) for x in (1.9, 3.27, 4.63, 6.0, 7.37, 8.73, 10.1)]
        plaat(p, rect(0, L, -.42, .86), hs, D + .05, s, .26, "blok", "#e6dcc6")
        p.box(0, L, min(s * (D - .28), s * (D + .12)), max(s * (D - .28), s * (D + .12)), .84, 1.0, "blok", "#f6eedc", .03)
        for x in (0, L):                                          # a pillar on every pier, half on each piece
            a, b = (0, .42) if x == 0 else (L - .42, L)
            p.box(a, b, min(s * (D - .30), s * (D + .22)), max(s * (D - .30), s * (D + .22)), zc, 1.12, "blok", "#efe6d2", .0)
            p.box(a, b, min(s * (D - .36), s * (D + .28)), max(s * (D - .36), s * (D + .28)), 1.12, 1.26, "blok", "#f6eedc", .0)
    p.box(0, L, -(D - .25), D - .25, -.52, -.40, "blok", "#cfc4ac", 0)
    q = parts["Pijler"]                                           # 1 m of the pier: top at 0, down to -1; its head comes with the arch
    q.box(-1.30, 1.30, -(D + .10), D + .10, -1, 0, "blok", "#e6dcc6", 0)
    for s in (-1, 1):
        q.prism([(-1.0, s * (D + .10)), (1.0, s * (D + .10)), (.45, s * (D + .62)), (-.45, s * (D + .62))][::s], -1, 0, "blok", "#efe6d2")
    k = parts["Voet"]                                              # where the pier meets the ground or the water: a wider foot
    k.box(-1.7, 1.7, -(D + .55), D + .55, -1.6, 0, "blok", "#d9ceb6", .08); k.box(-1.5, 1.5, -(D + .35), D + .35, 0, .45, "blok", "#efe6d2", .08)


def steelbridge(parts):
    """8 m of a steel bridge: lattice girders under the deck, walkways with a red railing, lamps; piers of stone (Pijler)."""
    p = parts["Deck"]
    L, D = 8.0, DECK
    G = "#2f7f86"
    p.box(0, L, -2.1, 2.1, -.62, -.40, "beton", "#a9a49a", 0)
    for s in (-1, 1):
        y = s * 2.0
        for z in (-.78, -3.1):
            p.box(0, L, y - .19, y + .19, z - .10, z + .10, "brugstaal", G, 0)
            rivets(p, np.concatenate([row((.12, y + s * .19, z + d), (L - .12, y + s * .19, z + d), .32) for d in (-.06, .06)]), (0, s, 0), .017, "brugstaal", G)
        for k in range(4):                                        # a zigzag of flat bars with plates on the knots
            a, b = (k * 2.0, -3.1 if k % 2 else -.78), (k * 2.0 + 2.0, -.78 if k % 2 else -3.1)
            p.sweep([(a[0], y, a[1]), (b[0], y, b[1])], [(-.12, -.10), (.12, -.10), (.12, .10), (-.12, .10)], "brugstaal", G, True, up=(0, 1, 0))
            for (x, z) in (a, b):
                q = Part().plate(np.array([(max(0, x - .42), z - .02), (min(L, x + .42), z - .02), (min(L, x + .20), z + (.42 if z < -2 else -.42)), (max(0, x - .20), z + (.42 if z < -2 else -.42))]), (), .02, .02, "brugstaal", "#37929a"); p.put(q, [(0, y + s * .11, 0)], R=side(s))
            p.box(k * 2 - .07 if k else 0, k * 2 + .07, y - .12, y + .12, -3.1, -.78, "brugstaal", G, 0)
        p.box(0, L, min(s * 2.1, s * (D + .10)), max(s * 2.1, s * (D + .10)), -.30, -.22, "ijzer", "#7c8288", 0)          # walkway of open grating
        for x in np.arange(.06, L, .20):
            p.box(x - .02, x + .02, min(s * 2.12, s * (D + .05)), max(s * 2.12, s * (D + .05)), -.225, -.195, "ijzer", "#8f959b", 0)
        for x in np.arange(0, L, 2.0):                            # brackets, posts
            p.sweep([(x + .06, s * (D + .05), -.32), (x + .06, s * 2.1, -1.2)], [(-.05, -.05), (.05, -.05), (.05, .05), (-.05, .05)], "brugstaal", G, True, up=(1, 0, 0))
            p.box(x + .02, x + .12, s * D - .05, s * D + .05, -.3, 1.08, "brugstaal", RED, .008)
        p.pipe([(0, s * D, 1.08), (L, s * D, 1.08)], .040, "brugstaal", RED, 9)
        for z in (.05, .55):
            p.pipe([(0, s * D, z), (L, s * D, z)], .022, "brugstaal", RED, 7)
        for k in range(4):                                        # crosses in the railing
            for e in ((.05, .55), (.55, .05)):
                p.cyl((k * 2 + .07, s * D, .55 if e[0] > .3 else 1.05), (k * 2 + 2.07 if k < 3 else L, s * D, 1.05 if e[0] > .3 else .55), .013, "brugstaal", WHT, 6)
    for x in (0.1, 4.0, 7.9):                                      # cross beams
        p.box(x - .1, x + .1, -2.0, 2.0, -1.0, -.62, "brugstaal", G, 0); p.cyl((x, -2.0, -3.0), (x, 2.0, -1.0), .05, "brugstaal", G, 8); p.cyl((x, 2.0, -3.0), (x, -2.0, -1.0), .05, "brugstaal", G, 8)


def tunnel(parts):
    """The face of a tunnel (the line goes in along +x), and 8 m of its inside."""
    H, W = 9.6, 7.4
    zc = ROOF - BORE * .62
    arch = lambda r, dz=0., n=25: [(r * math.cos(a), zc + dz + (ROOF - zc + (r - BORE)) * math.sin(a)) for a in np.linspace(0, PI, n)]
    q = parts["Portal"]
    hole = [(BORE, -BED - .8)] + arch(BORE) + [(-BORE, -BED - .8)]
    top = [(W, H), (4.6, H), (3.4, H + 1.35), (-3.4, H + 1.35), (-4.6, H), (-W, H)]
    outline = [(-W, -BED - .8), (W, -BED - .8)] + top
    outer = np.array(outline); hole = np.array(hole)
    # two halves, so that the opening reaches the ground
    left = [(BORE, -BED - .8), (W, -BED - .8)] + top[:3] + [(0, H + 1.35), (0, ROOF)] + [a for a in arch(BORE)[::-1] if a[0] > 1e-6]
    plaat(q, left, (), 0, -1, 1.1, "blok", "#e2d6bd", None, 0.); plaat(q, [(-a, b) for a, b in left], (), 0, -1, 1.1, "blok", "#e2d6bd", None, 0.)
    for k in range(21):                                           # the ring of long stones, light and dark, a keystone with a gold sun
        a0, a1 = PI * k / 21 + .010, PI * (k + 1) / 21 - .010
        key = k == 10
        ro = 1.75 if key else 1.05
        E = lambda r, a: (r * math.cos(a), zc + (ROOF - zc + r - BORE) * math.sin(a))
        plaat(q, [E(BORE - .05, a0), E(BORE + ro, a0), E(BORE + ro, a1), E(BORE - .05, a1)], (), 0, -1, .5, "blok", "#f6eedc" if k % 2 == 0 else "#c9a98a", None, -.30 if key else -.20)
    from panorama import sun
    P = Part(); sun(P, 0, 1, 0, 0, .78); q.put(P, [(-.36, 0, H + .20)], R=np.array([[0, -1.0, 0], [-1.0, 0, 0], [0, 0, 1.0]]))
    for s in (-1, 1):
        for z in np.arange(-BED - .6, zc - .3, .72):               # long and short corner stones beside the opening
            k = int(round(z / .72)) % 2
            plaat(q, [(s * BORE, z + .02), (s * (BORE + (1.05 if k else .65)), z + .02), (s * (BORE + (1.05 if k else .65)), z + .70), (s * BORE, z + .70)], (), 0, -1, .5, "blok", "#f6eedc" if k else "#d9c9ab", None, -.20)
        q.box(-.55, .7, s * (W - .75) - .75, s * (W - .75) + .75, -BED - .8, H + .3, "blok", "#efe4cc", .04)       # pillars
        q.box(-.75, .9, s * (W - .75) - .95, s * (W - .75) + .95, H + .3, H + .75, "blok", "#f6eedc", .05); q.box(-.62, .75, s * (W - .75) - .82, s * (W - .75) + .82, -BED - .8, .55, "blok", "#d9c9ab", .05)
        turned(q, [(.55, 0), (.62, .12), (.35, .3), (.30, .42), (.56, .85), (.52, 1.12), (.30, 1.34), (.05, 1.42)], (0, s * (W - .75), H + .75), "z", "blok", "#f6eedc", 24)
        wall = Part().box(0, 9.5, -.35, .35, -BED - .8, 0, "blok", "#e2d6bd", 0)
        z0, z1 = H - .4, 1.6
        o = np.array([(0, -BED - .8), (9.5, -BED - .8), (9.5, z1), (0, z0)])
        w = Part(); plaat(w, o, (), .35, 1, .7, "blok", "#e2d6bd"); w.sweep([(-.1, 0, z0 + .12), (9.6, 0, z1 + .12)], [(-.50, -.14), (.50, -.14), (.50, .14), (-.50, .14)], "blok", "#f6eedc", True, up=(0, 0, 1))
        q.put(w, [(-.4, s * (W + .1), 0)], yaw=PI - s * .30)
        # lanterns beside the opening, a semaphore for the eye: ivy
        c = np.array([-.62, s * (BORE + 1.35), 3.5])
        q.pipe([(-.05, c[1], 3.9), (-.62, c[1], 4.1), (-.62, c[1], 3.95)], .035, "ijzer", INK, 8); turned(q, [(.08, .45), (.20, .40), (.24, .30), (.17, 0), (.05, -.05)][::-1], tuple(c), "z", "ijzer", INK, 6); turned(q, [(.02, 0), (.15, .02), (.21, .29), (.02, .30)], tuple(c + [0, 0, .01]), "z", "lamp", rgb("#ffd59a"), 6)
    q.box(-.42, .8, -W + 1.4, W - 1.4, H - .10, H + .22, "blok", "#f6eedc", .04) if False else None
    for b, a in zip(top[:-1], top[1:]):
        q.sweep([(.2, a[0], a[1] + .1), (.2, b[0], b[1] + .1)], [(-.12, -.72), (.14, -.72), (.14, .72), (-.12, .72)], "blok", "#f6eedc", True, frames=(np.tile([0, 0, 1.0], (2, 1)), np.tile([1.0, 0, 0], (2, 1))))
    rng = np.random.default_rng(8)
    from panorama import leafs
    for s in (-1, 1):                                             # ivy climbs over the corners
        for _ in range(420):
            u = rng.random()
            y = s * (W - .2 - rng.exponential(.55)); z = H + .9 - rng.exponential(1.5) * (1.4 if u < .5 else .8)
            if abs(y) > BORE + 1.0 and z > -.5:
                leafs(q, np.array([-.58 - rng.uniform(0, .12), y, z]), unit(np.array([-1, rng.normal() * .5, rng.normal() * .5])), rng.uniform(.16, .30), ("#3f7f35", "#55994a", "#2f6a34", "#7aa64a")[rng.integers(4)], rng)
    b = parts["Bore"]                                              # brick rings, a dado of light tiles, a lamp in a cage, cables, a niche to stand in
    ring_ = [(BORE, -BED)] + arch(BORE, 0, 21) + [(-BORE, -BED)]
    P = np.array([[(x, y, z) for y, z in ring_] for x in (0, 8.0)]); b.sheet(P, "metselsteen", "#b9836a", None, True, flip=False)
    P = np.array([[(x, y * 1.06, z + (.25 if z > 1 else 0)) for y, z in ring_] for x in (0, 8.0)]); b.sheet(P, "metselsteen", "#5a4a42", None, True, flip=True)
    for x in (0.0, 4.0):
        r = arch(BORE - .02, 0, 25)
        b.sweep([(x + .25, y, z) for y, z in [(BORE - .02, -BED)] + r + [(-BORE + .02, -BED)]], [(-.25, -.10), (.25, -.10), (.25, .10), (-.25, .10)], "blok", "#d9c9ab", True, frames=(np.tile([1.0, 0, 0], (27, 1)), unit(np.array([(0, 1.0, 0)] + [(0, y / BORE, max(0, (z - zc)) / (ROOF - zc)) for y, z in r] + [(0, -1.0, 0)]))))
    for s in (-1, 1):
        b.box(0, 8, s * (BORE - .05) - .04, s * (BORE - .05) + .04, .1, 1.5, "tegel", "#f1ead8", 0); b.box(0, 8, s * (BORE - .06) - .05, s * (BORE - .06) + .05, 1.5, 1.6, "lak", "#2f7f86", 0)
        b.box(0, 8, s * (BORE - .42) - .40, s * (BORE - .42) + .40, -BED, .02, "beton", "#a9a49a", 0)
        for z in (2.7, 2.82, 2.94):
            b.pipe([(0, s * (BORE - .06), z), (2, s * (BORE - .06), z - .05), (4, s * (BORE - .06), z), (6, s * (BORE - .06), z - .05), (8, s * (BORE - .06), z)], .028, "ijzer", INK, 6)
        x = 2.2 if s > 0 else 6.2
        c = np.array([x, s * (BORE - .12), 3.45])
        b.box(x - .30, x + .30, s * (BORE - .02) - .10, s * (BORE - .02) + .10, 3.2, 3.7, "ijzer", INK, .02)
        b.box(x - .24, x + .24, s * (BORE - .18) - .09, s * (BORE - .18) + .09, 3.26, 3.64, "schijn", "#ffd9a0", .06)
        for d in (-.12, .12):
            b.box(x + d - .012, x + d + .012, s * (BORE - .20) - .10, s * (BORE - .20) + .10, 3.22, 3.68, "ijzer", INK, 0)


def crossing(parts):
    """The post of a level crossing (its two lamps at (-.34, +-.3, 2.38), the pivot of the boom at 1.0 m), the boom, and the surface between the rails."""
    c = parts["Post"]
    c.box(-.36, .36, -.36, .36, -.5, .12, "beton", CONC, .04)
    c.cyl((0, 0, .1), (0, 0, 3.55), .085, "lak", WHT, 18)
    for i in range(4):
        c.cyl((0, 0, .45 + i * .5), (0, 0, .68 + i * .5), .089, "lak", RED, 18)
    q = Part().plate(chaikin(np.array([(-.62, 2.10), (.62, 2.10), (.62, 2.66), (-.62, 2.66)]), 3), (), 0, .04, "lak", INK); q.plate(chaikin(np.array([(-.66, 2.06), (.66, 2.06), (.66, 2.70), (-.66, 2.70)]), 3), (), -.02, .03, "lak", WHT); c.put(q, [(-.10, 0, 0)], R=BACK)
    for s in (-1, 1):
        t = np.linspace(-.3, PI + .3, 17)
        P = np.array([[(-.13 - d, s * .3 + .185 * math.cos(a), 2.38 + .185 * math.sin(a)) for a in t] for d in (0, .30)]); c.sheet(P, "lak", INK, None, True, two=True)
        turned(c, [(.165, 0), (.165, .04), (.15, .05)], (-.14, s * .3, 2.38), "x", "chroom", WHITE, 22, s=-1)
        turned(c, [(.15, .02), (.10, .045), (.01, .06)], (-.14, s * .3, 2.38), "x", "gloss", "#8a1a12", 22, s=-1)
    for a in (.62, -.62):                                         # the crossed boards
        q = Part(); q.plate(np.array([(-.86, -.115), (.86, -.115), (.95, 0), (.86, .115), (-.86, .115), (-.95, 0)]), (), .02, .03, "lak", WHT)
        for e in (-1, 1):
            q.plate(np.array([(e * .30, -.115), (e * .62, -.115), (e * .62, .115), (e * .30, .115)]), (), .024, .038, "lak", RED)
        r2 = np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1.0]]); c.put(q, [(-.10, 0, 3.12)], R=BACK @ r2)
    turned(c, [(.03, 0), (.05, .02), (.17, .05), (.19, .12), (.15, .22), (.06, .28), (.02, .33)], (0, 0, 3.55), "z", "messing", WHITE, 24, hard=50)   # the bell
    c.box(.05, .48, .16, .60, .12, 1.25, "lak", "#d7dbde", .03); c.box(-.02, .06, .20, .56, .3, 1.1, "lak", "#c3c8cc", .01) if False else None
    a = parts["Boom"]
    a.box(-.32, .32, -.20, .20, -.26, .26, "lak", "#d7dbde", .05); a.cyl((0, -.24, 0), (0, .24, 0), .12, "ijzer", INK, 18)
    for y in (-.16, .16):
        a.box(-1.25, -.2, y - .025, y + .025, -.09, .09, "lak", "#d7dbde", .01)
    a.box(-1.55, -1.0, -.24, .24, -.30, .30, "ijzer", "#4a4f55", .04)
    for i in range(9):
        a.box(.30 + i * .75, 1.05 + i * .75, -.045, .045, -.075 + i * .002, .075 - i * .002, "lak", RED if i % 2 == 0 else WHT, .012)
    for x in np.arange(1.0, 7.0, .38):                            # the skirt hangs down
        a.cyl((x, 0, -.07), (x, 0, -.52), .010, "lak", WHT, 5)
    a.box(.95, 6.95, -.012, .012, -.55, -.51, "lak", RED, 0)
    for x in (2.4, 4.7, 6.95):
        turned(a, [(.03, 0), (.055, .02), (.05, .10), (.01, .13)], (x, 0, .07), "z", "lamp", rgb("#ff3524"), 12)
    s = parts["Overweg"]                                          # 1 m along the line: planks between the rails and beside them, as high as the rails
    for sd in (-1, 1):                                            # the heads of the rails: seen where the planks lie higher, on a road
        s.box(0, 1, sd * .7175 - .036, sd * .7175 + .036, -.16, .008, "chroom", "#a9adb0", 0)
    for y0, y1 in ((-.655, .655), (.80, 2.25), (-2.25, -.80)):
        n = int(round((y1 - y0) / .22))
        for k in range(n):
            a_, b_ = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n
            s.box(.012, .988, a_ + .008, b_ - .008, -.18, .012, "plankhout", ("#8a6a4a", "#7c5d40", "#96754f")[k % 3], .006)
            for x in (.16, .84):
                s.cyl((x, (a_ + b_) / 2, .010), (x, (a_ + b_) / 2, .016), .016, "ijzer", "#4a4038", 6)
    f = parts["Hek"]                                              # 3 m of a white fence beside the crossing
    for x in (0, 1.5):
        f.box(x - .05, x + .05, -.05, .05, -.4, 1.02, "plankhout", WHT, .01); turned(f, [(.07, 0), (.02, .08)], (x, 0, 1.02), "z", "plankhout", WHT, 4)
    for z in (.38, .78):
        f.box(0, 3, -.02, .02, z - .06, z + .06, "plankhout", WHT, .008)


def platform(parts):
    """5 m of platform: a brick face, an edge of light stone, a line of ribbed tiles, paving."""
    p = parts["Platform"]
    L, y0, y1 = 5.0, EDGE, EDGE + WIDTH
    p.box(0, L, y0 + .16, y0 + .5, -BED - .3, FLOOR - .18, "metselsteen", "#b5674a", 0)
    for x in (0, 2.5):
        p.box(x, x + .42, y0 + .08, y0 + .4, -BED - .3, FLOOR - .18, "blok", "#e6dcc6", .01)
    p.box(0, L, y0, y0 + .62, FLOOR - .18, FLOOR, "blok", "#f3ead6", .02)
    p.box(0, L, y0 + .62, y0 + .66, FLOOR - .1, FLOOR + .002, "lak", WHT, 0) if False else None
    p.box(0, L, y0 + .62, y1 - .25, FLOOR - .18, FLOOR - .002, "tegel", "#e8dcc4", 0)
    for i in range(10):                                           # ribbed tiles: here it ends
        p.box(i * .5 + .006, i * .5 + .494, y0 + .74, y0 + 1.04, FLOOR - .03, FLOOR + .006, "lak", YEL, .004)
        for k in range(5):
            p.box(i * .5 + .03, i * .5 + .47, y0 + .775 + k * .058, y0 + .80 + k * .058, FLOOR, FLOOR + .014, "lak", "#ffd84a", .003)
    for i in range(5):                                            # a pattern in the paving
        p.box(i * 1.0 + .02, i * 1.0 + .98, y0 + 2.9, y0 + 3.2, FLOOR - .03, FLOOR + .003, "tegel", "#b8604a", .003)
    p.box(0, L, y1 - .25, y1, FLOOR - .3, FLOOR + .10, "blok", "#f3ead6", .02); p.box(0, L, y0 + .4, y1, -BED - .3, FLOOR - .18, "beton", "#a9a49a", 0)
    r = parts["PerronEind"]                                        # the slope at both ends, behind x 0
    n = Part(); n.plate(np.array([(-3.2, -.45), (0, -.45), (0, FLOOR), (-3.2, -.35)]), (), y1, WIDTH, "tegel", "#e8dcc4"); r.put(n, R=side(1))
    for y in (y0 + .1, y1 - .1):
        r.pipe([(-3.1, y, -.35), (-3.1, y, .55), (0, y, FLOOR + .95), (0, y, FLOOR)], .03, "lak", RED, 8)
    from werk import BED as _
    l = parts["Lamp"]                                             # an old lamp post with two lanterns; light at 1.2 m in front of it, 4.4 up
    turned(l, [(.20, 0), (.20, .10), (.13, .16), (.12, .5), (.07, .62), (.05, 1.0), (.045, 4.2), (.07, 4.3), (.03, 4.36), (.03, 4.75), (.06, 4.85), (.01, 5.0)], (0, 0, 0), "z", "ijzer", "#1f4a43", 18)
    for e in (-1, 1):
        l.pipe([(0, 0, 4.35), (0, e * .25, 4.62), (0, e * .62, 4.66), (0, e * .80, 4.50)], .026, "ijzer", "#1f4a43", 8); l.pipe([(0, 0, 4.05), (0, e * .2, 4.16), (0, e * .36, 4.42), (0, e * .30, 4.60)], .014, "ijzer", "#1f4a43", 6)
        c = (0, e * .80, 4.02); turned(l, [(.03, -.06), (.10, 0), (.16, .34), (.19, .36), (.10, .46), (.03, .50)], c, "z", "ijzer", "#1f4a43", 8); turned(l, [(.02, .01), (.105, .02), (.165, .33), (.02, .34)], c, "z", "lamp", rgb("#ffe0a8"), 8)
        # a basket with flowers
        turned(l, [(.02, -.18), (.12, -.14), (.20, 0), (.18, .01), (.01, 0)], (0, e * .42, 3.42), "z", "hout", "#6b4022", 14); l.cyl((0, e * .42, 3.42), (0, e * .42, 4.45), .006, "ijzer", INK, 4)
        rng = np.random.default_rng(5 + e)
        for _ in range(34):
            q = np.array([rng.normal() * .12, e * .42 + rng.normal() * .12, 3.46 + rng.uniform(-.10, .14)]); l.ball(q, rng.uniform(.035, .06), "leaf", ("#ff5d8f", "#ff7a3a", "#ffffff", "#4aa64a", "#4aa64a", "#b48cff")[rng.integers(6)], 7, 4)


def things(parts):
    """On the platforms: a bench, a clock on a post (its hands are pieces of their own), a trolley with cases, a bin, a ticket machine, a sweet kiosk, a cat's basket."""
    b = parts["Bank"]                                             # the seat at .46, 2 m long, he looks along -y (to the rails)
    for x in (-.85, .85):
        b.pipe([(x, -.28, 0), (x, -.24, .42), (x, .16, .44), (x, .30, .95)], .028, "ijzer", "#1f4a43", 8); b.pipe([(x, .24, 0), (x, .12, .42)], .028, "ijzer", "#1f4a43", 8); b.pipe([(x, -.26, .42), (x, -.26, .66), (x, .18, .68)], .022, "ijzer", "#1f4a43", 7)
    for k in range(5):
        b.box(-1.0, 1.0, -.27 + k * .092, -.19 + k * .092, .43, .465, "plankhout", "#b5723c", .010)
    for k in range(4):
        b.box(-1.0, 1.0, .175 + k * .032, .20 + k * .032, .55 + k * .108, .635 + k * .108, "plankhout", "#b5723c", .008)
    k = parts["Klok"]                                             # two faces, along -x and +x... the hands turn round the axis at 3.35 m
    turned(k, [(.20, 0), (.20, .10), (.12, .16), (.10, .6), (.055, .75), (.05, 2.7), (.09, 2.78), (.05, 2.85)], (0, 0, 0), "z", "ijzer", "#1f4a43", 18)
    turned(k, [(.40, -.13), (.46, -.11), (.46, .11), (.40, .13)], (0, 0, 3.35), "x", "messing", WHITE, 40)
    for s in (-1, 1):
        turned(k, [(.41, .118), (.01, .119)], (0, 0, 3.35), "x", "glowpaint", rgb("#fffdf4", .55), 40, s=s)
        for h in range(12):
            a = h / 12 * 2 * PI; r0 = .29 if h % 3 == 0 else .33
            q = Part().box(-.004, .004, -.020 if h % 3 == 0 else -.010, .020 if h % 3 == 0 else .010, r0, .385, "lak", INK, 0); k.put(q, [(s * .122, 0, 3.35)], R=rotx(a))
    turned(k, [(.12, 0), (.16, .04), (.05, .12), (.02, .30)], (0, 0, 3.80), "z", "messing", WHITE, 16)
    for name, L, w in (("WijzerUur", .23, .026), ("WijzerMin", .35, .018)):
        h = parts[name]; q = Part().plate(np.array([(-w * .8, -.06), (w * .8, -.06), (w, L * .7), (0, L), (-w, L * .7)]), (), .004, .008, "lak", INK); q.plate(circle(0, 0, .035, 14), (), .008, .010, "lak", RED if name.endswith("Min") else INK); h.put(q, R=FRONT)
    g = parts["KlokGevel"]                                        # the large face for a building: radius .85, looks along -y
    turned(g, [(.86, 0), (.95, .02), (.95, .10), (.86, .13), (.86, .06)], (0, 0, 0), "y", "messing", WHITE, 48, s=-1); turned(g, [(.87, .06), (.01, .062)], (0, 0, 0), "y", "glowpaint", rgb("#fffdf4", .5), 48, s=-1)
    for h_ in range(12):
        a = h_ / 12 * 2 * PI; q = Part().box(-.035 if h_ % 3 == 0 else -.018, .035 if h_ % 3 == 0 else .018, -.006, .006, .62 if h_ % 3 == 0 else .68, .80, "lak", INK, 0); g.put(q, [(0, -.070, 0)], R=roty(a))
    for name, L, w in (("GevelUur", .48, .055), ("GevelMin", .74, .038)):
        h = parts[name]; q = Part().plate(np.array([(-w * .8, -.12), (w * .8, -.12), (w, L * .7), (0, L), (-w, L * .7)]), (), .01, .02, "lak", INK); q.plate(circle(0, 0, .07, 18), (), .014, .022, "messing", WHITE); h.put(q, R=side(-1))
    t = parts["Karretje"]                                          # a luggage trolley
    t.box(-.75, .75, -.42, .42, .34, .40, "plankhout", "#a9743f", .012)
    for x in (-.5, .5):
        for y in (-.44, .44):
            q = Part(); wheel(q, .20, 0, 1, 8, .04, .05, .03, RED, tyre="#4a4f55"); t.put(q, [(x, y, .20)])
    t.pipe([(-.74, -.36, .40), (-.84, -.36, 1.0), (-.84, .36, 1.0), (-.74, .36, .40)], .022, "messing", WHITE, 8)
    rng = np.random.default_rng(13)
    for i, (x, y, z) in enumerate(((-.38, -.14, .40), (.32, .12, .40), (-.30, .08, .62), (.34, .02, .63))):
        case(t, x, y, z, rng)
    
    for name, col in (("Koffer", "#c0392b"), ("KofferB", "#2b6cb0"), ("KofferC", "#d99a1e")):
        case(parts[name], 0, 0, 0, np.random.default_rng(1), col=col)
    v2 = parts["Hoedendoos"]; v2.cyl((0, 0, 0), (0, 0, .20), .17, "lak", "#e2445f", 24); v2.cyl((0, 0, .16), (0, 0, .215), .178, "lak", IVORY, 24); v2.box(-.02, .02, -.18, .18, .0, .225, "stof", "#ffd23f", .004)
    r = parts["Bak"]; turned(r, [(.20, 0), (.24, .06), (.24, .74), (.27, .76), (.27, .84), (.22, .86), (.19, .80), (.19, .2), (.01, .2)], (0, 0, 0), "z", "lak", "#1f4a43", 24)
    for h in range(16):
        a = h / 16 * 2 * PI; r.box(-.018, .018, .238, .252, .10, .70, "plankhout", "#b5723c", .004, None) if False else r.cyl((.245 * math.cos(a), .245 * math.sin(a), .1), (.245 * math.cos(a), .245 * math.sin(a), .7), .018, "plankhout", "#b5723c", 5)
    m = parts["Automaat"]                                         # tickets: a screen, a picture of a train, a slot; faces -y
    m.box(-.42, .42, -.26, .26, 0, 1.92, "lak", YEL, .05); m.box(-.46, .46, -.30, .30, 1.90, 2.02, "lak", BLU, .03); m.box(-.32, .32, -.275, -.25, 1.18, 1.62, "schijn", "#1c6fc4", .01); m.box(-.24, .24, -.285, -.27, 1.34, 1.46, "schijn", "#ffd23f", .02)
    for x in (-.14, .14):
        m.cyl((x, -.285, 1.31), (x, -.27, 1.31), .035, "schijn", "#ffffff", 12)
    m.box(-.18, .18, -.285, -.25, .86, .94, "ijzer", INK, .01); m.cyl((.26, -.285, 1.02), (.26, -.25, 1.02), .035, "schijn", "#49e06a", 14)
    for k, sd in enumerate((1, -1, 0)):                            # a picture of a train on both sides and on the back: one sees those first when one walks along the platform
        W, D = (.26, .42) if sd else (.42, .26)
        w = Part(); w.box(-W + .05, W - .05, -.008, .008, .62, 1.72, "lak", BLU, .02); w.box(-W + .08, W - .08, -.014, 0, .65, 1.69, "lak", WHT, .02)
        s_ = 1. if sd else 1.6
        for x0, x1, z0, z1, col in ((-.13, .06, 1.02, 1.17, GRN), (.02, .13, 1.02, 1.29, RED), (-.11, -.075, 1.17, 1.27, INK), (-.15, .14, .99, 1.02, INK), (.045, .105, 1.17, 1.25, "#ffe08a")):
            w.box(x0 * s_, x1 * s_, -.022 if col != "#ffe08a" else -.026, -.012, 1.1 + (z0 - 1.1) * s_, 1.1 + (z1 - 1.1) * s_, "lak", col, .004)
        for x in (-.09, -.02, .08):
            w.cyl((x * s_, -.028, 1.1 - .13 * s_), (x * s_, -.012, 1.1 - .13 * s_), .036 * s_, "lak", INK, 14)
        for x, z, r_ in ((-.08, 1.36, .030), (-.05, 1.43, .042), (.0, 1.50, .052)):
            w.cyl((x * s_, -.02, 1.1 + (z - 1.1) * (1. if sd else 1.25)), (x * s_, -.012, 1.1 + (z - 1.1) * (1. if sd else 1.25)), r_ * s_, "lak", "#c3d3e0", 14)
        w.box(-.14 * s_, .14 * s_, -.022, -.012, .74, .80, "lak", YEL, .01)
        m.put(w, [(sd * D, 0, 0) if sd else (0, D, 0)], R=rotz(PI / 2) if sd == 1 else rotz(-PI / 2) if sd else rotz(PI))
    q = parts["Kiosk"]                                             # sweets and balloons: eight sides, a striped roof; its hatch looks along -y
    rr = 1.25
    a = np.arange(8) / 8 * 2 * PI + PI / 8
    c8 = np.stack([rr * np.cos(a), rr * np.sin(a)], 1)
    q.prism([tuple(v) for v in c8], 0, .95, "lak", "#e2445f"); q.prism([tuple(v * 1.12) for v in c8], .95, 1.02, "plankhout", "#f6e2bd")
    for v in c8:
        q.cyl((v[0], v[1], 1.0), (v[0], v[1], 2.35), .045, "lak", WHT, 10)
    q.prism([tuple(v * 1.0) for v in c8], 2.3, 2.42, "lak", WHT)
    for k in range(16):                                           # the roof in stripes, with scallops
        a0, a1 = k / 16 * 2 * PI + PI / 8, (k + 1) / 16 * 2 * PI + PI / 8
        col = "#e2445f" if k % 2 else "#fffaf0"
        z = [(1.62, 2.38), (1.62, 2.42), (.9, 2.92), (.10, 3.30)]
        P = np.array([[(r_ * math.cos(u), r_ * math.sin(u), h) for u in np.linspace(a0, a1, 4)] for r_, h in z]); q.sheet(P, "stof", col, None, False, two=True)
        P = np.array([[(1.62 * math.cos(u), 1.62 * math.sin(u), 2.40 - d * (.12 + .12 * math.sin((u - a0) / (a1 - a0) * PI))) for u in np.linspace(a0, a1, 7)] for d in (0, 1)]); q.sheet(P, "stof", col, None, False, two=True)
    q.ball((0, 0, 3.38), .13, "messing", WHITE, 16, 10)
    rng = np.random.default_rng(17)
    for k in range(9):                                            # jars, lollies
        u = -PI / 2 + (k - 4) * .22; x, y = 1.12 * math.cos(u), 1.12 * math.sin(u); col = ("#ff5d8f", "#ffd23f", "#54c1e8", "#7ccf5a", "#ff7a3a", "#b48cff")[k % 6]
        turned(q, [(.07, 0), (.08, .02), (.08, .17), (.06, .19), (.065, .23), (.01, .235)], (x, y, 1.02), "z", "gloss", col, 14)
        if k % 2:
            q.cyl((x * .9, y * .9, 1.02), (x * .9, y * .9, 1.5), .008, "lak", WHT, 5); turned(q, [(.01, -.012), (.10, -.012), (.10, .012), (.01, .012)], (x * .9, y * .9, 1.55), "y", "gloss", col, 20)
    # balloons on a string (a piece of its own: it sways)
    w = parts["Ballonnen"]
    for k in range(9):
        e = np.array([rng.normal() * .28, rng.normal() * .28, 1.5 + rng.uniform(0, .75)]); w.pipe([(0, 0, 0), (e[0] * .4, e[1] * .4, e[2] * .55), tuple(e)], .004, "lak", WHT, 4)
        w.put(Part().ball((0, 0, 0), 1., "gloss", ("#ff4438", "#ffc91f", "#2fa8ff", "#42c84f", "#ff7fc0", "#a36bff")[k % 6], 18, 12), [tuple(e + [0, 0, .2])], scale=np.array([[.17, .17, .21]]))
    d = parts["Dorpsbel"]                                          # a brass bell on a bracket, for the station master (and him): swings round y... origin at its pivot
    turned(d, [(.03, -.03), (.06, -.05), (.085, -.10), (.10, -.20), (.14, -.30), (.17, -.34), (.16, -.35), (.10, -.24), (.02, -.08)][::-1], (0, 0, 0), "z", "messing", WHITE, 28, hard=60); d.cyl((0, 0, -.05), (0, 0, -.62), .010, "stof", "#e2445f", 5); d.ball((0, 0, -.36), .032, "ijzer", INK, 10, 6); d.ball((0, 0, -.64), .03, "stof", "#e2445f", 8, 5)
    s = parts["Hefboom"]                                           # a big lever in a frame: he pulls it, the signal changes
    s.box(-.46, .46, -.27, .27, 0, .10, "lak", "#1f4a43", .02); s.box(-.41, .41, -.22, .22, .08, .34, "lak", YEL, .04)
    for k in range(5):                                             # a red and white band round its foot
        for e in (-1, 1):
            s.box(-.40 + k * .165, -.32 + k * .165, e * .218 - .008, e * .218 + .008, .12, .22, "lak", RED, .003)
    for y in (-.11, .11):
        s.pipe([(-.36, y, .32), (-.30, y, .52), (-.12, y, .64), (.12, y, .64), (.30, y, .52), (.36, y, .32)], .028, "messing", WHITE, 10)
    h = parts["HefboomArm"]; h.box(-.05, .05, -.022, .022, -.02, .62, "chroom", WHITE, .012); h.cyl((0, 0, .55), (0, 0, 1.12), .036, "chroom", WHITE, 14); h.cyl((0, 0, .80), (0, 0, 1.06), .055, "lak", RED, 16); h.ball((0, 0, 1.17), .115, "gloss", "#ff3a2a", 22, 14); h.pipe([(.05, 0, .55), (.105, 0, .78), (.105, 0, .98)], .013, "chroom", WHITE, 6)


LOOSE = ("Portal",)


def make(parts, seats):
    track(parts["Track"], True, False, seed=1); track(parts["TrackLas"], True, True, seed=2); track(parts["TrackBeton"], False, False, seed=3)
    track(parts["TrackDek"], True, False, flat_=True, seed=4)
    points(parts); signals(parts); wires(parts); viaduct(parts); steelbridge(parts); tunnel(parts); crossing(parts); platform(parts); things(parts)


def views(parts, out):
    it = [(parts["TrackLas"], (0, 0, 0)), (parts["Track"], (4, 0, 0)), (parts["TrackBeton"], (8, 0, 0)), (parts["Track"], (-4, 0, 0))]
    g = Part()
    for x0, x1 in ((-4, 12),):
        g.sweep([(x0, 0, 0), (x1, 0, 0)], [(-3.5, -.95), (-1.75, -.28), (1.75, -.28), (3.5, -.95), (3.5, -1.0), (-3.5, -1.0)][::-1], "ballast", "#8d8a84", True, up=(0, 0, 1))
    it += [(g, (0, 0, 0)), (parts["Seinpaal"], (6, 3.0, -.9)), (parts["SeinArm"], (5.72, 3.0, 5.6)), (parts["Sein"], (9.5, 3.0, -.9)), (parts["LampGroen"], (9.5 - .156, 3.0, 4.95 - .9)), (parts["Mast"], (1, 0, 0)), (parts["Draad"], (1, 0, 0)), (parts["WisselTong"], (-1.5, 0, 0)), (parts["WisselBok"], (-1.2, 2.3, -.35)), (parts["WisselLamp"], (-1.2, 2.3, .67)), (parts["Bordje"], (3, 3, -.9)), (parts["Steen"], (4, -3, -.9))]
    look_at(scene(it), {"lijn_a": ((-3.4, 3.4, 1.7), (3, .3, .1), 62), "lijn_b": ((1.2, 1.4, .55), (2.4, .55, -.15), 45), "lijn_c": ((-10, -4.5, 3.6), (6, 1.5, 2.6), 60)}, out, ground=-.95)
    it = [(parts["TrackDek"], (x, 0, 0)) for x in range(0, 24, 4)] + [(parts["Boog"], (0, 0, 0)), (parts["Boog"], (12, 0, 0))] + [(parts["Pijler"], (x, 0, -6.6)) for x in (0, 12, 24)] + [(parts["Voet"], (x, 0, -7.6)) for x in (0, 12, 24)]
    it += [(parts["Deck"], (x, 0, 0)) for x in (24, 32, 40)] + [(parts["TrackDek"], (x, 0, 0)) for x in range(24, 48, 4)]
    look_at(scene(it), {"brug_a": ((8, 26, 3.0), (20, 0, -3.0), 68), "brug_b": ((-4, 1.0, 5.5), (16, 0, -.5), 60)}, out, ground=-8.5)
    it = [(parts["Portal"], (0, 0, 0))] + [(parts["Bore"], (x, 0, 0)) for x in (0.6, 8.6, 16.6)] + [(parts["Track"], (x, 0, 0)) for x in range(-12, 24, 4)]
    look_at(scene(it), {"tunnel_a": ((-19, 5.5, 4.2), (0, 0, 4.6), 60), "tunnel_b": ((2, .8, 2.8), (20, 0, 2.6), 78)}, out, ground=-.95)
    it = [(parts["Platform"], (x, 0, 0)) for x in (0, 5, 10)] + [(parts["Track"], (x, 0, 0)) for x in (0, 4, 8, 12)] + [(parts["PerronEind"], (0, 0, 0)), (parts["Lamp"], (3, EDGE + 5.9, FLOOR)), (parts["Bank"], (5.6, EDGE + 5.6, FLOOR)), (parts["Klok"], (7.6, EDGE + 3.4, FLOOR), .6), (parts["Karretje"], (3.8, EDGE + 2.6, FLOOR), .4), (parts["Bak"], (7.0, EDGE + 5.6, FLOOR)), (parts["Automaat"], (9.2, EDGE + 5.6, FLOOR)), (parts["Kiosk"], (12, EDGE + 4.2, FLOOR)), (parts["Ballonnen"], (13.4, EDGE + 3.4, FLOOR + 1.0)), (parts["Hefboom"], (1.4, EDGE + 2.0, FLOOR)), (parts["HefboomArm"], (1.4, EDGE + 2.0, FLOOR + .3), 0)]
    it += [(parts["Post"], (-6, 4.5, -.9), 0.), (parts["Boom"], (-6.35, 4.5, .1), -1.4)] + [(parts["Overweg"], (x, 0, 0)) for x in range(-12, -5)] + [(parts["Track"], (x, 0, 0)) for x in (-12, -8, -4)]
    look_at(scene(it), {"perron_a": ((1.0, -3.2, 3.4), (8, 5.0, 1.6), 66), "perron_b": ((-15, 9.0, 3.4), (-5, 2, .9), 58)}, out, ground=-.95)
