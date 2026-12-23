"""What walks along with the circus that comes through the old town (IslandWonders.cpp).
Olifant: made in the measure of the reindeer (its hips are at the same places), so that the same material moves its legs and nods its
head; the game draws it 1.8 times as large. Jongleerbal1..3: the balls of the clowns."""
from basis import *
from slee import HIPS, legs


def olifant(P):
    import bpy
    q = Part()

    def tube(path, radii, seg=20, squash=1.0):
        path, radii = np.asarray(path, float), np.asarray(radii, float)
        pts = np.asarray(curve([tuple(v) for v in path], 26)); rr = np.interp(np.linspace(0, 1, len(pts)), np.linspace(0, 1, len(path)), radii)
        a = np.arange(seg) / seg * 2 * PI
        q.sweep(pts, np.stack([np.cos(a) * squash, np.sin(a)], 1), "paint", WHITE, True, False, True, hard=80, scale=rr)
        for e, k in ((0, rr[0]), (-1, rr[-1])): q.ball(pts[e], k * .985 * min(1, squash + .1), "paint", WHITE, seg, 10)
    # A barrel of a body, high in the shoulders, and a round head with two bumps.
    tube([(-.62, 0, 1.02), (-.36, 0, 1.08), (0, 0, 1.09), (.34, 0, 1.12), (.58, 0, 1.14)], [.27, .395, .420, .400, .27], 26, .93)
    ell(q, (.86, 0, 1.38), (.285, .250, .290), WHITE)
    for e in (-1, 1): ell(q, (.82, e * .095, 1.58), (.150, .115, .110), WHITE)
    tube([(.52, 0, 1.18), (.72, 0, 1.30)], [.30, .26], 20)
    # The trunk hangs down and curls up at its end.
    trunk = [(1.02, 0, 1.36), (1.20, 0, 1.24), (1.31, 0, 1.02), (1.35, 0, .76), (1.38, 0, .54), (1.47, 0, .43), (1.58, 0, .46), (1.62, 0, .56)]
    tube(trunk, [.170, .150, .118, .096, .080, .070, .062, .055], 18)
    for x, y, z in HIPS:
        s = math.copysign(1, y)
        tube([(x, s * .20, z + .10), (x, s * .225, z - .15), (x, s * .225, .40), (x, s * .225, .10)], [.225, .185, .150, .158], 18)
    tube([(-.60, 0, 1.22), (-.80, 0, 1.12), (-.86, 0, .84), (-.85, 0, .66)], [.050, .030, .020, .028], 10)
    ob = to_blender(q, "olifant_ruw", look.material)
    bpy.context.view_layer.objects.active = ob
    m = ob.modifiers.new("r", "REMESH"); m.mode = "VOXEL"; m.voxel_size = .020
    m = ob.modifiers.new("s", "SMOOTH"); m.factor = .5; m.iterations = 14
    m = ob.modifiers.new("d", "DECIMATE"); m.ratio = .36
    dg = bpy.context.evaluated_depsgraph_get()
    me = ob.evaluated_get(dg).to_mesh(); me.calc_loop_triangles()
    V = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", V); V = V.reshape(-1, 3).astype(float) * [1, -1, 1]
    T = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get("vertices", T); T = T.reshape(-1, 3)[:, ::-1]
    bpy.data.objects.remove(ob)
    N = vertex_normals(V, T)
    x, y, z = V.T
    c = np.tile(np.array(rgb("#7d88a0")[:3], float), (len(V), 1))

    def mix(col, k):
        nonlocal c
        k = np.clip(k, 0, 1)[:, None]; c = c * (1 - k) + np.array(rgb(col)[:3], float) * k
    mix("#66708a", np.clip((z - 1.34) / .20, 0, 1) * (x < .6) * .7)
    mix("#9aa4b6", np.clip((.82 - z) / .10, 0, 1) * (np.abs(x) < .60) * (z > .55) * .7)
    mix("#6c7485", np.clip((.14 - z) / .05, 0, 1))
    # Folds across the trunk.
    along = np.clip((1.30 - z) / .8, 0, 1) * (x > 1.05)
    mix("#77808f", along * (.5 + .5 * np.sin(z * 92)) * .55)
    body = P["Olifant"]
    body.add("rendier", V, T, N[T], legs(V)[T], np.column_stack([c, np.ones(len(V))])[T])

    def stiff(part):
        for mat, l in part.pack().mats.items():
            for A, Tr, Nn, U, C in l:
                C = C if C.ndim == 3 else np.repeat(C[:, None], 3, 1)
                body.add("rendier", A, Tr, Nn, legs(A)[Tr], C)
    w = Part()
    # Ears like big leaves, a little away from the head, pink inside.
    for e in (-1, 1):
        rim = [(-.02, .30), (.10, .33), (.24, .28), (.33, .10), (.30, -.14), (.18, -.33), (.04, -.36), (-.03, -.16)]
        o = np.asarray(curve([(a, b, 0) for a, b in rim] + [(rim[0][0], rim[0][1], 0)], 26))[:-1]
        root, out_, up_ = np.array([.78, e * .215, 1.42]), unit(np.array([-.42, e * .90, .05])), np.array([0, 0, 1.])
        G = np.array([[root + out_ * (a * k) + up_ * (b * k + .0) + np.array([-.05 * math.sin(k * 2.2), 0, 0]) for a, b, _ in np.vstack([o, o[:1]])] for k in np.linspace(.06, 1, 7)])
        w.sheet(G, "paint", "#7d88a0", two=True)
        H = np.array([[root + out_ * (a * k) + up_ * (b * k) + np.array([-.05 * math.sin(k * 2.2) + .012, 0, 0]) for a, b, _ in np.vstack([o, o[:1]])] for k in np.linspace(.10, .84, 6)])
        w.sheet(H, "paint", "#d9a5a8", two=True)
        w.pipe(curve([(1.05, e * .125, 1.18), (1.20, e * .165, 1.05), (1.33, e * .150, 1.06)], 10), .026, "paint", "#f4ecd8", 9)
        ell(w, (1.055, e * .185, 1.44), (.030, .024, .040), "#120c09"); ell(w, (1.078, e * .196, 1.455), (.009, .007, .011), WHITE)
        w.pipe(curve([(1.075, e * .160, 1.505), (1.055, e * .205, 1.505), (1.02, e * .225, 1.485)], 6), .010, "paint", "#5b6474", 6)
        for x0, y0, _ in HIPS:                                             # toenails
            if y0 * e < 0: continue
            for a in (-.7, 0, .7): ell(w, (x0 + math.cos(a) * .150, e * .225 + math.sin(a) * .150, .045), (.022, .030, .034), "#e9dfcb")
    # The dress of the circus: a blue cloth with a gold edge and a star, a cap with a plume, bands round the ankles.
    th = np.linspace(-1.22, 1.22, 17)
    for x0, x1, lift, col in ((-.36, .30, .016, "#1c4fc4"), (-.40, -.345, .026, GOLD), (.285, .34, .026, GOLD)):
        G = np.array([[(x, math.sin(b) * (.392 + lift), 1.095 + math.cos(b) * (.428 + lift)) for b in th] for x in np.linspace(x0, x1, 7)])
        w.sheet(G, "fabric", col, two=True)
    for e in (-1, 1):
        G = np.array([[(x, e * math.sin(1.22 + k) * .420, 1.095 + math.cos(1.22 + k) * .456) for k in (0, .05, .10)] for x in np.linspace(-.40, .34, 9)])
        w.sheet(G, "fabric", GOLD, two=True)
        for i in range(8): w.ball((-.36 + i * .094, e * .408, .915 - .02 * (i % 2)), .021, "gloss", GOLD if i % 2 else RED, 9, 6)
        star3(w, (-.03, e * .425, 1.17), .115, .020, "gloss", GOLD)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    G = np.array([[(.86 + .02 * r_ + math.cos(b) * .175 * r_, math.sin(b) * .185 * r_, 1.705 - .10 * r_ ** 2.2) for b in np.append(a, 0)] for r_ in np.linspace(.05, 1, 6)])
    w.sheet(G, "fabric", RED, two=True)
    star3(w, (1.075, 0, 1.60), .070, .022, "gloss", GOLD)
    for k, col in enumerate((RED, "#ffd23a", "#2f7be8")):
        s = (k - 1) * .05
        w.pipe(curve([(.86, s, 1.69), (.85, s * 1.6, 1.86), (.80, s * 2.6, 1.99), (.70, s * 3.4, 2.02)], 12), .034, "fabric", col, 9)
    for x0, y0, _ in HIPS:
        w.lathe([(.172, .20), (.178, .235), (.172, .27)], "gloss", GOLD, 20, at=(x0, math.copysign(.225, y0), 0))
    stiff(w)


def alle(P):
    olifant(P)
    for k, col in enumerate((RED, "#ffd23a", "#2f7be8")): P["Jongleerbal%d" % (k + 1)].ball((0, 0, 0), .085, "gloss", col, 20, 14)
