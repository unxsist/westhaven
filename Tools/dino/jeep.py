"""The open jeep of the dinosaur island: a small round-cornered four-wheel drive without a roof, with the back plates of a
stegosaurus on its roll bar, a grin with teeth under the bonnet and a dinosaur's face on the spare wheel, which is what he sees
while he drives. Usage: blender -b --factory-startup --disable-autoexec --python Tools/dino/jeep.py -- [fbx] [shots]
Game axes, metres: +x is the nose, +y the right-hand side, z=0 the ground between the axles. fbx: Art/Jeep/SM_Jeep*.fbx and
stats.json (imported by Tools/ImportJeep.py). JeepHull takes the paint of the garage (IslandDinoJeep.inl)."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "rail"))
import bmesh
from maker import *
import look
if not look.TEX.exists():
    for up in HERE.parents:
        if (up / "Art" / "Ship" / "textures").exists():
            look.TEX = up / "Art" / "Ship" / "textures"
            break
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
parts, origins = Parts(), {}
GREEN, SUN, DEEP, BONE, INK, CLAY, HIDE = "#3fa34a", "#ffc531", "#f07a22", "#fff3d6", "#22262b", "#8a5a34", "#b9793f"
AXLE, TRACK, WHEEL = 1.35, .83, .42                                 # half the wheelbase, half the track, the radius of a tyre
TOP = lambda x: 1.12 - .055 * (x - .5)                              # the bonnet falls a little towards the nose


def solid(part, outline, a, b, bevel, mat, col, shape=None, seg=3, axis="y"):
    """An outline pushed out and rounded off on every edge. axis y: outline in (x, z), from y=a to b. axis x: outline in (y, z). shape(P): bends it afterwards."""
    me = bpy.data.meshes.new("s"); bm = bmesh.new()
    n = len(outline)
    make = (lambda u, v, d: (u, d, v)) if axis == "y" else (lambda u, v, d: (d, u, v)) if axis == "x" else (lambda u, v, d: (u, v, d))
    A, B = [bm.verts.new(make(*p, a)) for p in outline], [bm.verts.new(make(*p, b)) for p in outline]
    bm.faces.new(A); bm.faces.new(B[::-1])
    for i in range(n): bm.faces.new((A[i], B[i], B[(i + 1) % n], A[(i + 1) % n]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new("s", me); bpy.context.scene.collection.objects.link(ob)
    m = ob.modifiers.new("b", "BEVEL"); m.width = bevel; m.segments = seg; m.limit_method = "ANGLE"; m.angle_limit = math.radians(28); m.harden_normals = False
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); em = ev.to_mesh()
    em.calc_loop_triangles()
    P = np.array([v.co[:] for v in em.vertices], float); T = np.array([t.vertices[:] for t in em.loop_triangles], int)
    area_, big = np.array([p.area for p in em.polygons]), np.zeros((len(P), 3))
    for p in em.polygons:                                           # normals that follow the large faces
        for v in p.vertices: big[v] += np.array(p.normal[:]) * p.area ** 1.0
    ev.to_mesh_clear(); bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    if np.einsum("ij,ij->i", P[T[:, 0]], np.cross(P[T[:, 1]], P[T[:, 2]])).sum() < 0: T = T[:, ::-1]
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); fn /= np.maximum(1e-12, np.linalg.norm(fn, axis=1))[:, None]
    big /= np.maximum(1e-12, np.linalg.norm(big, axis=1))[:, None]
    N = big[T]; bad = np.einsum("kci,ki->kc", N, fn) < .5; N[bad] = np.repeat(fn[:, None], 3, 1)[bad]
    if shape is not None: P = shape(P)
    part.add(mat, P, T, N, None, col)


def arch(cx, r, lift, reach, thick=.055, n=12):
    """The outline of a mudguard over a wheel at cx: a flat top that rolls down on both sides."""
    top = [(cx - reach, .60), (cx - reach + .05, .74), (cx - r * .72, .90 + lift), (cx + r * .72, .90 + lift), (cx + reach - .06, .78), (cx + reach, .66)]
    low = [(x * 1. - (thick * .7 if x > cx else -thick * .7), z - thick) for x, z in top]
    return top + low[::-1]


def hull():
    p = parts["Hull"]
    for s in (-1, 1):
        a, b = sorted((s * .79, s * .865))
        # The side in one piece: high behind the seats, low where you step in, high again at the dashboard.
        solid(p, [(-1.97, .52), (-1.97, 1.08), (-.86, 1.10), (-.70, 1.02), (-.60, .80), (-.50, .745), (.18, .745), (.30, .80), (.42, 1.05), (.52, 1.13), (.66, 1.12), (.66, .52)], a, b, .028, "gloss", GREEN)
        a, b = sorted((s * .52, s * 1.00))
        solid(p, arch(AXLE, WHEEL, .03, .64), a, b, .030, "gloss", GREEN)
        a, b = sorted((s * .84, s * 1.00))
        solid(p, arch(-AXLE, WHEEL, .03, .62), a, b, .030, "gloss", GREEN)
        # Eyelids over the lamps, half open and a little higher on the outside, so that the jeep looks glad.
        c = np.array([1.835, s * .43, .905]); r = .172; rows = []
        for v in np.linspace(1.9, .62, 9):
            row = []
            for w in np.linspace(-1.42, 1.42, 17):
                y, h = math.sin(w), math.cos(w); q = np.array([h * math.cos(v), y, h * math.sin(v)])
                t = s * .22; q[1], q[2] = q[1] * math.cos(t) - q[2] * math.sin(t), q[1] * math.sin(t) + q[2] * math.cos(t)
                row.append(c + q * r * np.array([.88, 1, 1]))
            rows.append(row)
        p.sheet(np.array(rows), "gloss", GREEN, two=True); p.pipe(rows[-1], .011, "gloss", GREEN, 8)
    solid(p, [(-.80, .52), (-.80, 1.08), (.80, 1.08), (.80, .52)], -1.99, -1.92, .026, "gloss", GREEN, axis="x")
    # The bonnet: wider at the dashboard, round shoulders, a low bump along the middle.
    def nose(P):
        Q = P.copy(); t = np.clip((P[:, 0] - .5) / 1.3, 0, 1)
        Q[:, 1] *= 1. - .13 * t
        up = P[:, 2] > .9
        Q[up, 2] += .018 * np.exp(-(P[up, 1] / .22) ** 2) - .02 * (np.abs(P[up, 1]) / .7) ** 3 * 1.4
        return Q
    cols = np.linspace(-.70, .70, 15)
    ring = [(-.70, .60)] + [(y, TOP(.5)) for y in cols] + [(.70, .60)]
    rows = []
    xs = [.50, .52, .70, .95, 1.20, 1.45, 1.66, 1.74, 1.785, 1.80]
    drop = [0, 0, 0, 0, 0, 0, .006, .022, .055, .10]
    for x, d in zip(xs, drop):
        w = (.70 - .10 * (x - .5) / 1.3) - d * .55
        top = TOP(x) - d
        line = [(x, -w, .58)]
        for k in range(8): a_ = PI * .5 * k / 7; line.append((x, -w + .10 * (1 - math.cos(a_)), top - .10 + .10 * math.sin(a_) - .0))
        for y in np.linspace(-w + .10, w - .10, 13)[1:-1]: line.append((x, y, top + .020 * math.exp(-(y / .20) ** 2) + .012 * math.cos(y / w * PI / 2)))
        for k in range(8): a_ = PI * .5 * k / 7; line.append((x, w - .10 * (1 - math.sin(a_)), top - .10 + .10 * math.cos(a_)))
        line.append((x, w, .58)); rows.append(line)
    p.sheet(np.array(rows), "gloss", GREEN, two=True)
    # The face: a rounded plate with the lamps and the grin in it.
    solid(p, [(-.50, .56), (-.60, .66), (-.60, .98), (-.52, 1.045), (.52, 1.045), (.60, .98), (.60, .66), (.50, .56)], 1.755, 1.83, .030, "gloss", GREEN, axis="x")
    # The frame of the windscreen, leaning back a little, and the dashboard's hood.
    for s in (-1, 1): p.pipe([(.575, s * .74, 1.08), (.53, s * .735, 1.22), (.385, s * .70, 1.62), (.37, s * .66, 1.655)], .032, "gloss", GREEN, 12)
    p.pipe([(.37, -.67, 1.655), (.368, 0, 1.665), (.37, .67, 1.655)], .032, "gloss", GREEN, 12)
    p.pipe([(.565, -.74, 1.13), (.575, 0, 1.15), (.565, .74, 1.13)], .034, "gloss", GREEN, 12)


def stripe(p, line, w, lift, normal, mat="gloss", col=SUN):
    """A tiger stripe: a band along the line (n,3), pointed at both ends, lying `lift` above the lacquer."""
    L = np.array(line, float); n = len(L); t = np.gradient(L, axis=0); nn = np.array([normal(q) for q in L], float)
    side = np.cross(nn, t); side /= np.linalg.norm(side, axis=1)[:, None]
    u = np.linspace(0, 1, n); h = w * np.sin(PI * np.clip(u * .93 + .07, 0, 1)) ** .75
    rows = np.stack([L - side * h[:, None] + nn * .0005, L - side * (h * .8)[:, None] + nn * lift, L + side * (h * .8)[:, None] + nn * lift, L + side * h[:, None] + nn * .0005], 1)
    p.sheet(rows, mat, col, two=False)
    p.sheet(rows[:, ::-1], mat, col, two=False) if False else None


def foot(p, c, r, u, v, size, thick, col, mat="gloss"):
    """A three-toed print on a flat place: c the middle, u and v the plane, r outward."""
    c, u, v, r = map(lambda a: np.array(a, float), (c, u, v, r))
    R = np.stack([u, v, r], 1)
    def blob(cx, cy, a, b, turn):
        t = np.linspace(0, 2 * PI, 25)[:-1]
        x, y = a * np.cos(t), b * np.sin(t) * (1 - .28 * np.sin(t))
        P = np.stack([cx + x * math.cos(turn) - y * math.sin(turn), cy + x * math.sin(turn) + y * math.cos(turn)], 1) * size
        q = Part(); q.prism(P, 0, thick, mat, col); p.put(q, (c,), R=R)
    blob(0, -.38, .30, .27, 0); blob(0, .32, .145, .50, 0); blob(-.36, .12, .13, .42, .50); blob(.36, .12, .13, .42, -.50)


def trim():
    p = parts["Trim"]
    up, W = lambda q: (0, 0, 1), .865
    # Below: floor, frame, axles.
    p.box(-1.93, .72, -.80, .80, .50, .56, "rubber", INK, .01); p.box(-1.75, 1.70, -.36, -.26, .40, .52, "rubber", INK, .01); p.box(-1.75, 1.70, .26, .36, .40, .52, "rubber", INK, .01)
    p.box(.60, 1.74, -.52, .52, .46, .80, "rubber", INK, .02)
    for x in (-AXLE, AXLE):
        p.cyl((x, -.70, WHEEL), (x, .70, WHEEL), .05, "steel", "#6a7077", 12); p.ball((x, 0, WHEEL), .14, "steel", "#6a7077", 16, 8)
        for s in (-1, 1): p.cyl((x + .12, s * .55, .44), (x + .16, s * .55, .82), .045, "gloss", DEEP, 12)
    for s in (-1, 1):
        # A step along the side, and rubber lips on the mudguards.
        p.pipe([(-.80, s * .80, .47), (-.74, s * .97, .42), (.62, s * .97, .42), (.68, s * .80, .47)], .036, "rubber", INK, 12)
        for x in np.linspace(-.5, .4, 7): p.cyl((x - .035, s * .97, .456), (x + .035, s * .97, .456), .020, "steel", "#9aa0a6", 8)
        # Stripes down the flank: from the top edge, and two on the front mudguard.
        for x, h, b in ((-1.80, .40, .10), (-1.52, .30, .07), (-1.22, .34, .09), (-.94, .42, .10), (.50, .40, .08)):
            top = 1.085 if x < 0 else 1.115
            line = [(x + b * t + .05 * math.sin(t * 5), s * (W + .001), top - h * t) for t in np.linspace(0, 1, 12)]
            if s < 0: line = line[::-1]
            stripe(p, line, .042 if x < 0 else .032, .004, lambda q: (0, s, 0))
        # Tail lamps, a reflector and a mudflap.
        p.cyl((-1.99, s * .62, .93), (-2.025, s * .62, .93), .066, "steel", "#cfd5da", 24); p.cyl((-2.02, s * .62, .93), (-2.040, s * .62, .93), .054, "glow", "#ff3a24", 24)
        p.cyl((-1.99, s * .62, .77), (-2.015, s * .62, .77), .046, "steel", "#cfd5da", 24); p.cyl((-2.01, s * .62, .77), (-2.030, s * .62, .77), .036, "gloss", "#ffa21c", 24)
        p.box(-1.80, -1.775, *sorted((s * .72, s * .98)), .24, .62, "rubber", INK, .006)
        # Lamps like eyes: a ring, a bright lens and a small dark middle.
        q = Part(); q.lathe([(.01, .02), (.150, .02), (.158, .045), (.150, .075), (.128, .080), (.122, .062)], "steel", "#e8ecef", 36)
        q.lathe([(.124, .058), (.115, .083), (.085, .105), (.045, .117), (.004, .121)], "glow", "#fff2c0", 32)
        AH = np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]])
        p.put(q, ((1.80, s * .43, .905),), R=AH)
        for k in range(3): p.pipe([(1.80 + .118 + .003, s * .43 + (k - 1) * .038, .905 - .05), (1.80 + .124 - abs(k - 1) * .008, s * .43 + (k - 1) * .038, .905), (1.80 + .118 + .003, s * .43 + (k - 1) * .038, .905 + .05)], .0035, "steel", "#c8ced4", 5)
        # Orange indicators on the mudguards, and mirrors.
        p.ball((1.86, s * .86, .885), .042, "gloss", "#ff9a1c", 16, 8)
        p.pipe([(.60, s * .84, 1.09), (.60, s * .98, 1.16), (.60, s * 1.02, 1.22)], .014, "rubber", INK, 8)
        solid(p, [(s * 1.02 - .085, 1.20), (s * 1.02 - .085, 1.34), (s * 1.02 + .085, 1.34), (s * 1.02 + .085, 1.20)], .575, .625, .022, "rubber", INK, axis="x")
        p.box(.570, .576, s * 1.02 - .066, s * 1.02 + .066, 1.219, 1.321, "darkglass", "#9fc6e0", .002)
    # Stripes on the bonnet, from both shoulders to the middle.
    for k, x in enumerate((.66, .90, 1.14, 1.38, 1.60)):
        for s in (-1, 1):
            half = .70 - .10 * (x - .5) / 1.3
            reach = (.50, .42, .46, .38, .30)[k]
            ys = np.linspace(half - .045, half - .045 - reach, 14); line = []
            for j, y in enumerate(ys):
                t = j / 13; xx = x + .10 * t + .02 * math.sin(t * 6 + k)
                w_ = .70 - .10 * (xx - .5) / 1.3; e = max(0., y - (w_ - .10)); z = TOP(xx) + (.020 * math.exp(-(y / .20) ** 2) + .012 * math.cos(y / w_ * PI / 2) if e <= 0 else -.10 + math.sqrt(max(0., .01 - e * e)))
                line.append((xx, s * y, z + .002))
            if s > 0: line = line[::-1]
            stripe(p, line, .040, .004, up)
    # The grin: a dark mouth that curls up at the corners, teeth above and below.
    curl = lambda y: .045 * (abs(y) / .5) ** 2
    ys = np.linspace(-.46, .46, 25)
    mouth = [(y, .625 + curl(y)) for y in ys] + [(y, .745 + curl(y) * 1.25 - .02 * (abs(y) / .46) ** 6) for y in ys[::-1]]
    q = Part(); q.prism(np.array(mouth), 0, .008, "rubber", "#5a1f1c"); p.put(q, ((1.8285, 0, 0),), R=np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]))
    for k in range(11):
        y = -.40 + .08 * k
        for low in (False, True):
            if low and k % 2: continue
            z = (.625 + curl(y)) if low else (.745 + curl(y) * 1.25 - .02 * (abs(y) / .46) ** 6)
            h = (.045 if low else .062) * (1 - .25 * abs(y) / .4); a = Part()
            a.lathe([(.034, 0), (.033, h * .45), (.020, h * .85), (.002, h)], "gloss", BONE, 14, squash=.5)
            a_ = np.array([[0, -1., 0], [1., 0, 0], [0, 0, 1.]]) @ (np.eye(3) if low else np.diag([1., -1., -1.]))
            p.put(a, ((1.838, y, z + (-.004 if low else .004)),), R=a_)
    for s in (-1, 1): p.ball((1.832, s * .10, .975), .020, "rubber", INK, 12, 6)               # nostrils
    # The front bumper with a winch and two hooks, the rear one.
    p.pipe([(1.70, -.92, .60), (1.93, -.80, .53), (1.985, -.45, .52), (1.99, 0, .52), (1.985, .45, .52), (1.93, .80, .53), (1.70, .92, .60)], .055, "rubber", INK, 14)
    p.cyl((1.93, -.16, .60), (1.93, .16, .60), .055, "steel", "#b9bfc4", 18)
    for s in (-1, 1): p.cyl((1.93, s * .16, .60), (1.93, s * .20, .60), .080, "gloss", DEEP, 20); p.pipe([(2.01, s * .52, .52), (2.075, s * .52, .55), (2.085, s * .52, .60), (2.05, s * .52, .625)], .016, "gloss", DEEP, 8)
    p.pipe([(-1.90, -.90, .56), (-2.06, -.82, .52), (-2.09, 0, .52), (-2.06, .82, .52), (-1.90, .90, .56)], .050, "rubber", INK, 14)
    # The roll cage, and on its spine the plates of a stegosaurus.
    bar = dict(mat="gloss", col="#3a4046", seg=14)
    for x, h in ((-.62, 1.90), (-1.78, 1.80)): p.pipe([(x - .02, -.74, .95), (x, -.735, h - .18), (x, -.66, h - .03), (x, -.55, h), (x, 0, h + .015), (x, .55, h), (x, .66, h - .03), (x, .735, h - .18), (x - .02, .74, .95)], .036, **bar)
    for s in (-1, 1):
        p.pipe([(.375, s * .66, 1.66), (.20, s * .665, 1.80), (-.10, s * .67, 1.86), (-.62, s * .67, 1.87), (-1.78, s * .67, 1.77), (-1.92, s * .70, 1.40), (-1.94, s * .74, 1.06)], .034, **bar)
    spine = lambda x: 1.925 - .105 * ((-.62 - x) / 1.16) if x < -.62 else 1.925 - .22 * max(0., (x + .62) / 1.0) ** 2
    p.pipe([(x, 0, spine(x) - .012) for x in np.linspace(.37, -1.80, 16)], .036, **bar)
    for k, (x, r) in enumerate(((.16, .13), (-.10, .17), (-.40, .215), (-.74, .25), (-1.08, .235), (-1.40, .19), (-1.66, .14))):
        n = 11
        o = [(-.46, 0), (-.62, .28), (-.70, .62), (-.52, 1.10), (-.26, 1.48), (-.02, 1.74), (.22, 1.42), (.46, 1.02), (.62, .58), (.56, .26), (.42, 0)]
        lean = (-1) ** k * .13
        def tip(P, x=x, r=r, lean=lean):
            Q = P.copy(); h = Q[:, 2] / r
            Q[:, 1] = Q[:, 1] * np.clip(1.15 - .40 * h, .35, 1.2) + h * r * lean
            Q[:, 0] += x; Q[:, 2] += spine(x) - .01
            return Q
        solid(p, [(a * r, b * r) for a, b in o], -.034, .034, .022, "gloss", DEEP, shape=tip)
        inner = [(a * r * .60, b * r * .72 + .10 * r) for a, b in o]
        def tip2(P, x=x, r=r, lean=lean):
            Q = tip(P); return Q
        solid(p, inner, -.043, .043, .010, "gloss", SUN, shape=tip2, seg=2)
    # Inside: seats with a stitched middle, a bench, the dashboard with its clocks, the wheel, the stick.
    def seat(x, y, w):
        solid(p, [(x - .24, .60), (x - .26, .76), (x - .20, .80), (x + .20, .825), (x + .25, .78), (x + .23, .60)], y - w, y + w, .045, "fabric", HIDE)
        solid(p, [(x - .27, .74), (x - .40, 1.30), (x - .36, 1.36), (x - .27, 1.34), (x - .15, .80), (x - .17, .74)], y - w, y + w, .042, "fabric", HIDE)
        for t in np.linspace(-.55, .55, 4 if w < .3 else 9): p.pipe([(x + .22, y + t * w, .826), (x - .17, y + t * w, .815), (x - .19, y + t * w, .86), (x - .285, y + t * w, 1.325)], .0065, "gloss", SUN, 5)
    seat(-.16, -.40, .22); seat(-.16, .40, .22); seat(-1.16, 0, .60)
    solid(p, [(.36, .80), (.34, 1.02), (.42, 1.10), (.58, 1.12), (.58, .80)], -.785, .785, .030, "rubber", "#33383d")
    for y, r in ((-.47, .058), (-.33, .058), (-.10, .034), (0, .034), (.10, .034)):
        p.cyl((.352, y, .995), (.338, y, .990), r, "steel", "#e3e7ea", 24); p.cyl((.340, y, .990), (.334, y, .989), r * .84, "glow", BONE, 24)
        p.pipe([(.332, y, .989), (.331, y + r * .45, .989 + r * .5)], .004, "gloss", "#e8412c", 5)
    q = Part(); q.pipe([(.175 * math.cos(t), .175 * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 33)[:-1]], .017, "rubber", INK, 10, loop=True)
    for a in (.5, PI - .5, -PI / 2): q.pipe([(0, 0, -.02), (.165 * math.cos(a), .165 * math.sin(a), 0)], .013, "steel", "#cfd5da", 8)
    q.ball((0, 0, -.01), .045, "gloss", DEEP, 18, 8)
    t = 1.10; R = np.array([[0, -math.cos(t) * -1, -math.sin(t)], [1., 0, 0], [0, math.sin(t), math.cos(t)]])
    parts["Stuur"].put(q, ((0, 0, 0),), R=R)
    p.pipe([(.40, -.40, 1.00), (.22, -.40, 1.115)], .020, "rubber", INK, 10)
    p.pipe([(.16, 0, .56), (.12, 0, .86)], .013, "steel", "#cfd5da", 8); p.ball((.118, 0, .885), .036, "gloss", BONE, 16, 8)
    p.box(-.40, .28, -.10, .10, .55, .64, "rubber", INK, .02)
    # What a ranger takes along: a jerrycan, a coil of rope and a melon crate in the back.
    solid(p, [(-1.86, .57), (-1.86, .92), (-1.80, .96), (-1.62, .96), (-1.58, .92), (-1.58, .57)], .46, .64, .022, "gloss", "#d8412f")
    p.pipe([(-1.80, .55, .95), (-1.79, .55, 1.01), (-1.66, .55, 1.01), (-1.65, .55, .95)], .014, "gloss", "#d8412f", 8); p.cyl((-1.60, .55, .95), (-1.57, .55, 1.00), .026, "steel", "#cfd5da", 12)
    for k in range(4): p.pipe([(-1.72 + (.15 - .012 * (k % 2)) * math.cos(a), -.10 + (.15 - .012 * (k % 2)) * math.sin(a), .59 + .034 * k) for a in np.linspace(0, 2 * PI, 25)[:-1]], .020, "fabric", "#e2c48c", 8, loop=True)
    for k, (x, y) in enumerate(((-1.72, -.52), (-1.66, -.36), (-1.80, -.36))): p.ball((x, y, .66), .10, "gloss", ("#3f9b3a", "#4fae42", "#358a35")[k], 20, 12)
    # A long springy aerial with a little flag.
    p.pipe([(-1.90, -.78, 1.05), (-1.93, -.78, 1.60), (-2.00, -.78, 2.25)], .006, "steel", "#cfd5da", 6)
    flag = np.array([[(-1.985 - .32 * u, -.78 + .025 * math.sin(u * 7) * (u > 0), 2.24 - .10 * u + (v - .5) * .20 * (1 - u)) for v in (0, .5, 1)] for u in np.linspace(0, .97, 9)])
    p.sheet(flag, "fabric", DEEP, two=True)


def wheel():
    """A fat tyre with blocks and a yellow rim with six round holes. The outside is +y."""
    p = parts["Wheel"]; q = Part()
    q.lathe([(.245, -.115), (.33, -.135), (.385, -.125), (.410, -.095), (.414, 0), (.410, .095), (.385, .125), (.33, .135), (.245, .115), (.235, .0), (.245, -.115)], "rubber", "#2b2e32", 48)
    for k in range(22):
        a = 2 * PI * k / 22
        for s in (-1, 1):
            b = Part(); b.box(-.040, .040, *sorted((s * .012, s * .118)), .398, .430, "rubber", "#33373b", .010)
            t = a + (PI / 22 if s > 0 else 0)
            c, d = math.cos(t), math.sin(t)
            q.put(b, ((0, 0, 0),), R=np.array([[0, 1., 0], [-d, 0, c], [c, 0, d]]).T @ np.eye(3) if False else np.array([[-d, 0, c], [c, 0, d], [0, 1., 0]]))
    q.lathe([(.246, .100), (.256, .118), (.246, .124), (.225, .112), (.205, .050), (.170, .040), (.090, .058), (.075, .085), (.050, .092), (.002, .094)], "gloss", SUN, 48)
    q.lathe([(.002, -.05), (.24, -.06), (.246, -.10)], "steel", "#767c82", 32)
    for k in range(6):
        a = 2 * PI * (k + .5) / 6; c, d = math.cos(a), math.sin(a)
        q.cyl((.150 * c, .150 * d, .035), (.150 * c, .150 * d, .0485), .034, "rubber", "#1d2023", 18)
        a = 2 * PI * k / 6; q.cyl((.082 * math.cos(a), .082 * math.sin(a), .060), (.082 * math.cos(a), .082 * math.sin(a), .078), .010, "steel", "#e8ecef", 8)
    q.lathe([(.052, .088), (.050, .104), (.030, .114), (.002, .116)], "gloss", GREEN, 24)
    AX = np.array([[1., 0, 0], [0, 0, 1.], [0, -1., 0]])                                       # the lathe's axis becomes +y
    p.put(q, ((0, 0, 0),), R=AX)
    return q


def spare(tyre):
    """The spare wheel on the tailgate in a cover with a face: big eyes, a snout with nostrils, a grin with two teeth."""
    p = parts["Trim"]; at = (-2.10, 0, .99); BACK = np.array([[0, 0, -1.], [-1., 0, 0], [0, 1., 0]])
    q = Part()
    q.lathe([(.02, -.10), (.395, -.10), (.425, -.07), (.430, .07), (.405, .115), (.33, .140), (.20, .155), (.002, .162)], "gloss", GREEN, 64)
    q.lathe([(.431, -.03), (.440, -.025), (.440, .025), (.431, .03)], "gloss", SUN, 64)
    dome = lambda x, y: .162 - .052 * (math.hypot(x, y) / .40) ** 2.6
    def oval(cx, cy, a, b, h, mat, col, sink=0., seg=28):
        o = Part(); t = np.linspace(0, PI / 2, 8)
        o.lathe([(max(.002, math.cos(v)), math.sin(v)) for v in t], mat, col, seg)
        q.put(o, ((cx, cy, dome(cx, cy) - sink),), scale=np.array([[a, b, h]]))
    oval(0, -.115, .245, .150, .055, "gloss", "#8fd06a", .012)                                 # the snout
    for s in (-1, 1):
        oval(s * .062, -.045, .017, .024, .060, "rubber", INK, .012)
        oval(s * .135, .130, .100, .115, .046, "gloss", "#ffffff", .012); oval(s * .118, .118, .054, .066, .058, "rubber", INK, .004); oval(s * .100, .150, .018, .020, .064, "gloss", "#ffffff", -.002)
        t = np.linspace(.35, PI - .35, 12)
        q.pipe([(s * .135 + .112 * math.cos(v), .130 + .128 * math.sin(v), dome(s * .135 + .112 * math.cos(v), .130 + .128 * math.sin(v)) + .014) for v in t], .016, "gloss", "#2f8a3c", 8)
        for x, y, r in ((.30, .02, .020), (.335, -.03, .014), (.285, -.05, .013)): oval(s * x, y, r, r, .010, "gloss", SUN, .002, 14)
    smile = [(x, -.185 + .26 * x * x * 4 * .42, dome(x, -.16) + .036 - .5 * x * x) for x in np.linspace(-.20, .20, 17)]
    q.pipe(smile, .011, "rubber", "#6a2320", 8)
    for x in (-.085, .085):
        o = Part(); o.lathe([(.024, 0), (.022, .022), (.012, .042), (.002, .050)], "gloss", BONE, 14, squash=.5)
        q.put(o, ((x, -.178, dome(x, -.17) + .034),), R=np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]]))
    for k in range(5):                                                                          # little horns along the crown
        a = PI * (.5 + (k - 2) * .13); o = Part(); o.lathe([(.034, 0), (.022, .05), (.002, .085)], "gloss", DEEP, 14)
        c, d = math.cos(a), math.sin(a); q.put(o, ((.415 * c, .415 * d, .045),), R=np.array([[-d, 0, c], [c, 0, d], [0, 1., 0]]))
    p.put(q, (at,), R=BACK); p.box(-2.02, -1.98, -.14, .14, .70, 1.06, "rubber", INK, .01)


def pane():
    q = parts["Pane"]
    P = np.array([[(.555 - .17 * v, -.715 + 1.43 * u + (.02 - .04 * u) * v, 1.16 + .47 * v) for u in np.linspace(0, 1, 7)] for v in (0, .5, 1)])
    q.sheet(P, "glass", "#cfe8f2", two=True)


def shots():
    obs = export("Jeep", parts, origins, fbx=False)
    if 'Cube' in bpy.data.objects: bpy.data.objects.remove(bpy.data.objects['Cube'])
    stage(0.); look.gpu(); bpy.context.scene.view_settings.exposure = -1.6
    place(obs["Stuur"], .20, -.40, 1.13)
    for x in (-AXLE, AXLE):
        for s in (-1, 1): place(obs["Wheel"], x, s * TRACK, WHEEL, 0 if s > 0 else PI, copy=True)
    obs["Wheel"].location = (0, 3000, 0)
    out = ROOT / "shots" / "jeep"
    for n, a, to, lens in (("a", (4.6, 3.6, 2.1), (0, 0, .95), 42), ("b", (-6.2, 0.4, 2.7), (0, 0, 1.0), 42), ("c", (-4.2, -4.0, 2.4), (0, 0, .95), 42), ("d", (4.4, -.6, 1.3), (0, 0, .9), 42), ("e", (-3.4, .2, 1.5), (-1.9, 0, 1.0), 42), ("f", (-.8, -2.4, 2.4), (.1, -.1, .95), 30)):
        shoot(out / ("jeep_%s.jpg" % n), a, to, lens, (900, 560), 32)


hull(); trim(); spare(wheel()); pane()
if "fbx" in argv: export("Jeep", parts, origins)
if "shots" in argv: shots()
