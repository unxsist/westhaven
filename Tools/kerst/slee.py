"""The sleigh of the Kerstman and his reindeer. A ride: +x is the nose, the ground at 0, the middle of the whole team at 0.
Slee: the sleigh itself (its seat at x = -2.65). Rendier: one reindeer, its middle at 0; its legs walk in the material (slot "rendier"):
UV0 says which leg a point belongs to and how much of the hip and of the knee it follows. Neus: the red nose of the one in front."""
from basis import *
look.TABLE.setdefault("rendier", dict(kind="leaf"))
kit.TILE.update(rendier=1.0)
AT = -2.95                                                          # where the middle of the sleigh is


def zijkant():
    """The outline of a side, (x, z): a high curl in front, low where you step in, a high back."""
    return curve([(1.18, .62), (1.42, .80), (1.50, 1.06), (1.36, 1.27), (1.17, 1.22), (1.12, 1.05), (.92, .98), (.55, .95), (.15, .93), (-.25, 1.03), (-.62, 1.22), (-1.02, 1.40), (-1.36, 1.46), (-1.50, 1.36), (-1.42, 1.18), (-1.30, .95), (-1.18, .62)], 70)


def slee(P):
    p, r = P["Slee"], rng(77)
    o = np.asarray(zijkant())
    B = .70
    F = np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]])
    for e in (-1, 1):
        q = upright(Part(), np.vstack([o, [(-.6, .52), (.0, .49), (.6, .52)]]), (), 0, .07, "gloss", RED)
        p.put(q, [(AT, e * B + .035, 0)])
        p.pipe(np.stack([AT + o[:, 0], np.full(len(o), e * B), o[:, 1]], 1), .038, "gloss", GOLD, 10)
        low = curve([(-1.18, .62), (-.6, .52), (0, .49), (.6, .52), (1.18, .62)], 24)
        p.pipe(np.stack([AT + low[:, 0], np.full(len(low), e * B), low[:, 1]], 1), .030, "gloss", GOLD, 8)
        # Curls of gold on the sides, and a star.
        for s in (-1, 1):
            for c0, R0, w in (((.62, .76), .15, 1.6), ((-.62, .86), .20, 1.9)):
                a = np.linspace(0, w * 2 * PI, 40)
                rr = R0 * (1 - a / a[-1] * .82)
                x, z = c0[0] + s * (rr * np.cos(a) - R0) * .9 + s * .02, c0[1] + rr * np.sin(a)
                p.pipe(np.stack([AT + x, np.full(40, e * (B + .045)), z], 1), .014, "gloss", GOLD, 6)
        star3(p, (AT + .02, e * (B + .05), .72), .14, .035, "gloss", GOLD)
        for k in range(16):                                        # bells along the edge
            q = o[12 + k * 2] if 12 + k * 2 < len(o) else o[-1]
            if k % 2 == 0: p.ball((AT + q[0], e * (B + .05), q[1] - .10), .036, "steel", GOLD, 12, 8)
        # The runner: a long bar with a curl in front, on three legs.
        run = curve([(-1.65, .10), (-1.40, .05), (-.5, .04), (.6, .04), (1.35, .06), (1.85, .20), (2.06, .48), (1.98, .76), (1.76, .80), (1.68, .66)], 46)
        p.sweep(np.stack([AT + run[:, 0], np.full(len(run), e * .62), run[:, 1]], 1), np.array([(-.035, -.045), (.035, -.045), (.035, .045), (-.035, .045)]), "steel", GOLD, True, False, True, up=np.array([0, 1.0, 0]))
        for x0, x1 in ((-1.0, -1.05), (0, 0), (1.0, 1.05)):
            p.pipe(curve([(AT + x1, e * .62, .06), (AT + x1 + .05, e * .70, .30), (AT + x0, e * .64, .56)], 7), .030, "steel", GOLD, 8)
        # Lanterns on both sides of the front.
        c = np.array([AT + 1.20, e * .84, 1.10])
        p.pipe([(AT + 1.16, e * .70, 1.18), (AT + 1.18, e * .80, 1.30), c + [0, 0, .20]], .014, "steel", GOLD, 6)
        p.lathe([(.055, -.13), (.075, -.12), (.075, -.10), (.05, -.10)], "steel", GOLD, 12, at=c); p.lathe([(.075, .10), (.08, .12), (.03, .20), (0, .21)], "steel", GOLD, 12, at=c)
        p.lathe([(.050, -.10), (.056, 0), (.050, .10)], "lamp", rgb("#ffca70"), 12, at=c)
    # Floor, bow and back: sheets between the sides.
    low = curve([(1.18, .62), (.6, .53), (0, .50), (-.6, .53), (-1.18, .62)], 16)
    def deck(line, col, mat="gloss", y=B - .03, off=.0):
        G = np.array([[(AT + x, s * y, z) for s in (-1, 0, 1)] for x, z in line])
        p.sheet(G, mat, col, two=True)
    deck(low, DEEP)
    deck(curve([(1.18, .62), (1.42, .80), (1.50, 1.06), (1.36, 1.27), (1.17, 1.22)], 14), RED)
    deck(curve([(-1.18, .62), (-1.30, .95), (-1.42, 1.18), (-1.50, 1.36), (-1.36, 1.46)], 12), RED)
    deck(curve([(-.66, .98), (-.78, 1.20), (-.92, 1.30), (-1.02, 1.36)], 6), DEEP, "fabric")
    p.pipe([(AT - 1.02, -B + .03, 1.38), (AT - 1.02, 0, 1.42), (AT - 1.02, B - .03, 1.38)], .05, "gloss", GOLD, 10)
    # The bench: cushions with buttons, a woollen blanket.
    p.box(AT - .68, AT - .10, -B + .05, B - .05, .52, 1.06, "gloss", DEEP, .03)
    for e in (-1, 1):
        q = Part().box(-.30, .30, -.31, .31, -.07, .07, "fabric", "#e9dcc0", .07); p.put(q, [(AT - .38, e * .33, 1.12)])
        q = Part().box(-.07, .07, -.31, .31, -.30, .30, "fabric", "#e9dcc0", .07); p.put(q, [(AT - .80, e * .33, 1.40)], R=roty(-.36))
        for i in (-1, 1):
            for j in (-1, 1): p.ball((AT - .715 + .0 - (j * .13) * .36, e * .33 + i * .14, 1.41 + j * .13), .018, "gloss", GOLD, 8, 6)
    G = np.array([[(AT - .10 + .16 * math.sin(t * 1.9), y, 1.205 - .42 * t * t) for y in np.linspace(-.52, .52, 9)] for t in np.linspace(0, 1, 7)])
    p.sheet(G, "fabric", GREEN, two=True)
    # The great sack behind the bench with presents that stick out, and a bear.
    p.lathe([(.0, .0), (.52, .03), (.68, .20), (.70, .42), (.62, .62), (.48, .72), (.52, .78)], "fabric", "#7a4a26", 28, at=(AT - 1.52, 0, .66), squash=.92)
    p.lathe([(.49, .68), (.52, .71), (.49, .74)], "fabric", GOLD, 24, at=(AT - 1.52, 0, .66), squash=.92)
    q = AT - 1.52
    for k, (x, y, z, s, a, t) in enumerate(((.18, .22, 1.36, .95, .4, .25), (-.18, .16, 1.32, 1.0, 1.2, -.2), (.02, -.24, 1.38, .92, 2.1, .3), (-.26, -.14, 1.40, .70, .2, -.35), (.16, .02, 1.48, .55, .9, .1))):
        kind = P["Pakje%d" % (k % 4 + 1)]
        p.put(kind, [(q + x, y, z)], R=rotz(a) @ rotx(t), scale=s)
    from dingen import beer
    beer(p, (q + .02, -.40, 1.56), .50, .0)
    for e in (-1, 1): p.cyl((AT - 1.05, e * .62, .56), (AT - 2.05, e * .58, .62), .035, "gloss", GOLD, 8)
    p.box(AT - 2.12, AT - 1.0, -.60, .60, .58, .66, "gloss", RED, .02)
    for e in (-1, 1): p.pipe(curve([(AT - 1.65, e * .62, .10), (AT - 1.95, e * .62, .16), (AT - 2.12, e * .58, .60)], 8), .030, "steel", GOLD, 8)
    # Garland along the front edge with lights; the shaft and the reins.
    f = curve([(1.17, 1.24), (1.36, 1.30)], 3)
    for k in range(30):
        y = -B + (k + .5) / 30 * 2 * B
        t = unit(np.array([.5, (-1) ** k * .9, r.uniform(-.9, .1)])); up = unit(np.array([1.0, 0, .5]) - t * float(np.dot(t, [1.0, 0, .5])))
        p.put(frond(k % 4, 5, 4), [(AT + 1.42, y, 1.16 - .10 * math.sin((k + .5) / 30 * PI))], R=np.stack([t, np.cross(up, t), up], 1), scale=.26)
    bulbrow(p, [(AT + 1.55, -B + (k + .5) / 11 * 2 * B, 1.12 - .10 * math.sin((k + .5) / 11 * PI)) for k in range(11)], .026)
    bow(p, (AT + 1.60, 0, .98), .20, GOLD, R=np.array([[0, 1.0, 0], [1, 0, 0], [0, 0, 1]]))
    p.pipe(curve([(AT + 1.1, 0, .52), (-1.2, 0, .60), (1.4, 0, .74), (3.0, 0, .84)], 20), .034, "wood", DARKWOOD, 8)
    for x in (-.55, 1.42):
        p.pipe(curve([(x - .5, -.62, .74), (x - .55, 0, .66), (x - .5, .62, .74)], 9), .026, "wood", DARKWOOD, 8)
    for e in (-1, 1):
        p.pipe(curve([(AT - .1, e * .16, 1.24), (AT + 1.5, e * .34, 1.36), (-.15, e * .30, 1.30), (.55, e * .26, 1.36), (2.1, e * .26, 1.32), (2.62, e * .22, 1.38), (4.0, e * .12, 1.36)], 40), .012, "fabric", "#7a1a17", 5)
    snow = Part()


# ---------------------------------------------------------------- the reindeer
HIPS = ((.44, .17, .86), (.44, -.17, .86), (-.44, .17, .88), (-.44, -.17, .88))       # x, y, z of the four legs: in front left, right, behind left, right
KNEES = (.47, .47, .50, .50)


def rendier(P):
    import bpy
    # Skin: a union of soft shapes, melted together with a voxel remesh.
    q = Part()
    def tube(path, radii, seg=16, squash=1.0):
        path, radii = np.asarray(path, float), np.asarray(radii, float)
        pts = np.asarray(curve([tuple(v) for v in path], 26)); rr = np.interp(np.linspace(0, 1, len(pts)), np.linspace(0, 1, len(path)), radii)
        a = np.arange(seg) / seg * 2 * PI
        q.sweep(pts, np.stack([np.cos(a) * squash, np.sin(a)], 1), "paint", WHITE, True, False, True, hard=80, scale=rr)
        for e, k in ((0, rr[0]), (-1, rr[-1])): q.ball(pts[e], k * .985 * min(1, squash + .1), "paint", WHITE, seg, 10)
    tube([(-.62, 0, .95), (-.40, 0, .97), (0, 0, .93), (.36, 0, .95), (.56, 0, 1.00)], [.17, .235, .250, .245, .17], 20, .90)
    tube([(.44, 0, 1.00), (.66, 0, 1.20), (.80, 0, 1.42), (.86, 0, 1.52)], [.185, .140, .105, .100])
    tube([(.80, 0, 1.55), (.94, 0, 1.53), (1.08, 0, 1.455), (1.19, 0, 1.395)], [.105, .108, .078, .066])
    ell(q, (1.17, 0, 1.375), (.070, .060, .050), WHITE)
    for (x, y, z), kn in zip(HIPS, KNEES):
        front = x > 0
        s = math.copysign(1, y)
        if front:
            tube([(x + .02, y * .90, z + .06), (x, y, z - .10), (x - .01, y, kn + .03), (x, y, kn - .20), (x + .01, y, .10)], [.120, .092, .054, .040, .044], 12)
        else:
            tube([(x, y * .88, z + .06), (x + .02, y, z - .12), (x - .05, y, kn + .04), (x - .04, y, kn - .20), (x + .01, y, .10)], [.150, .115, .058, .041, .044], 12)
    tube([(-.66, 0, 1.06), (-.76, 0, 1.12), (-.84, 0, 1.08)], [.05, .06, .025], 10)
    tube([(.53, 0, .93), (.70, 0, 1.03), (.80, 0, 1.24), (.88, 0, 1.38)], [.09, .115, .10, .05], 14)          # the mane under his neck
    me = bpy.data.meshes.new("rendier")
    ob = to_blender(q, "rendier_ruw", look.material)
    bpy.context.view_layer.objects.active = ob
    m = ob.modifiers.new("r", "REMESH"); m.mode = "VOXEL"; m.voxel_size = .016
    m = ob.modifiers.new("s", "SMOOTH"); m.factor = .5; m.iterations = 10
    m = ob.modifiers.new("d", "DECIMATE"); m.ratio = .32
    dg = bpy.context.evaluated_depsgraph_get()
    me = ob.evaluated_get(dg).to_mesh()
    me.calc_loop_triangles()
    V = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", V); V = V.reshape(-1, 3).astype(float) * [1, -1, 1]
    T = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get("vertices", T); T = T.reshape(-1, 3)[:, ::-1]
    bpy.data.objects.remove(ob)
    N = vertex_normals(V, T)
    # Fur: brown, darker on the back and the legs, light at the belly, the throat, the muzzle and round the eyes.
    x, y, z = V.T
    c = np.tile(np.array(rgb("#8a5a34")[:3], float), (len(V), 1))
    def mix(col, k): 
        nonlocal c
        k = np.clip(k, 0, 1)[:, None]; c = c * (1 - k) + np.array(rgb(col)[:3], float) * k
    mix("#6d4226", np.clip((z - 1.06) / .10, 0, 1) * (np.abs(x) < .62) * .8)
    mix("#e6d2b4", np.clip((.80 - z) / .06, 0, 1) * (np.abs(y) < .16) * (np.abs(x) < .40))
    mix("#5a3620", np.clip((.56 - z) / .16, 0, 1) * (z < .72))
    mix("#f0e2c8", np.clip((x - .60) / .10, 0, 1) * np.clip(((x - .52) * .95 + .98 - z) / .05 + .2, 0, 1) * (x < .95) * (z > .85))
    mix("#ead9bd", np.clip((x - 1.06) / .07, 0, 1)); mix("#ead9bd", np.exp(-((x + .74) / .09) ** 2) * (z < 1.10) * (z > .95) * .9)
    skin = lambda P_: legs(P_)
    body = P["Rendier"]
    body.add("rendier", V, T, N[T], legs(V)[T], np.column_stack([c, np.ones(len(V))])[T])
    def stiff(part):
        """Everything else on him moves with the leg or the body it sits on."""
        for mat, l in part.pack().mats.items():
            for A, Tr, Nn, U, C in l:
                C = C if C.ndim == 3 else np.repeat(C[:, None], 3, 1)
                body.add("rendier", A, Tr, Nn, legs(A)[Tr], C)
    w = Part()
    for (x0, y0, _), kn in zip(HIPS, KNEES):
        w.lathe([(.050, .10), (.066, .06), (.072, .0), (0, .0)][::-1], "paint", "#241a14", 14, at=(x0 + .02, y0, 0))
    for e in (-1, 1):
        ell(w, (.985, e * .083, 1.560), (.026, .016, .030), "#120c09"); ell(w, (.994, e * .096, 1.570), (.007, .005, .009), WHITE)
        q = curve([(.80, e * .09, 1.60), (.74, e * .20, 1.63), (.70, e * .29, 1.60)], 7)
        w.sweep(q, np.array([(math.cos(a) * .040, math.sin(a) * .018) for a in np.linspace(0, 2 * PI, 11)[:-1]]), "paint", "#7b4e2d", True, False, True, hard=80, scale=np.interp(np.linspace(0, 1, len(q)), np.linspace(0, 1, 7), [.8, 1.1, 1.25, 1.2, 1.0, .65, .2]))
        # Antlers: a beam that sweeps back and up with five points.
        beam = curve([(.80, e * .055, 1.63), (.70, e * .17, 1.86), (.62, e * .30, 2.06), (.74, e * .36, 2.27), (.92, e * .33, 2.38)], 16)
        w.sweep(beam, np.array([(math.cos(a), math.sin(a)) for a in np.linspace(0, 2 * PI, 9)[:-1]]), "paint", "#d9c3a0", True, False, True, hard=80, scale=np.linspace(.030, .011, len(beam)))
        for k, d in ((3, (.20, .02, .05)), (7, (.17, .05, .12)), (10, (-.10, .10, .15)), (13, (.02, .10, .14))):
            a = beam[k]; b = a + np.array([d[0], e * d[1], d[2]])
            w.pipe(curve([a, (a + b) / 2 + [0, e * .02, -.015], b], 6), .013, "paint", "#e2cfae", 7)
    # Harness: a red collar with bells and a red cloth with a gold edge.
    a = np.linspace(0, 2 * PI, 25)[:-1]
    t = unit(np.array([.66, 0, .72]))
    X_, Y_ = np.array([0, 1.0, 0]), np.cross(t, [0, 1.0, 0])
    c0 = np.array([.585, 0, 1.10])
    ring = c0 + np.cos(a)[:, None] * X_ * .185 + np.sin(a)[:, None] * Y_ * .205
    w.sweep(ring, np.array([(-.030, -.016), (.030, -.016), (.030, .016), (-.030, .016)]), "gloss", RED, True, True, False, up=t)
    for k in range(9):
        v = ring[(k * 2 + 4) % 24] if True else 0
        w.ball(c0 + math.cos(PI + PI * (k + .5) / 9) * X_ * .205 + math.sin(PI + PI * (k + .5) / 9) * Y_ * .228, .025, "gloss", GOLD, 10, 7)
    th = np.linspace(-1.25, 1.25, 13)
    for x0, x1, lift, col in ((-.34, .26, .012, RED), (-.36, -.32, .018, GOLD), (.24, .28, .018, GOLD)):
        G = np.array([[(x, math.sin(b) * (.228 + lift), .945 + math.cos(b) * (.258 + lift)) for b in th] for x in np.linspace(x0, x1, 6)])
        w.sheet(G, "fabric", col, two=True)
    for e in (-1, 1): star3(w, (-.04, e * .245, .99), .075, .015, "gloss", GOLD)
    w.pipe(curve([(1.10, .070, 1.40), (1.12, 0, 1.475), (1.10, -.070, 1.40), (1.10, 0, 1.345), (1.10, .070, 1.40)], 18), .010, "fabric", RED, 6)
    for e in (-1, 1): w.pipe(curve([(1.10, e * .074, 1.40), (.95, e * .10, 1.47), (.82, e * .115, 1.50)], 8), .010, "fabric", RED, 6)
    stiff(w)
    ell(P["NeusBruin"], (0, 0, 0), (.030, .036, .028), "#1c120d")
    P["NeusRood"].ball((0, 0, 0), .050, "lamp", rgb("#ff2418"), 18, 12)


def legs(V):
    """UV0 of a point: u = the leg (0 none, 1..4) + how much of the hip it follows (0 .. .9), v = how much of the knee (0 .. 1)."""
    V = np.asarray(V, float)
    x, y, z = V.T
    u, v = np.zeros(len(V)), np.zeros(len(V))
    for k, ((hx, hy, hz), kn) in enumerate(zip(HIPS, KNEES)):
        on = (np.sign(y + 1e-9) == np.sign(hy)) & (np.abs(x - hx) < .24) & (z < hz + .02) & (np.abs(y) > .035)
        h = np.clip((hz + .02 - z) / .26, 0, 1); h = h * h * (3 - 2 * h)
        g = np.clip((kn + .05 - z) / .12, 0, 1); g = g * g * (3 - 2 * g)
        u = np.where(on, (k + 1) + .9 * h, u); v = np.where(on, g, v)
    return np.column_stack([u, v])


def alle(P): slee(P); rendier(P)
