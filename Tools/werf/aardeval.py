"""The fall through the earth, seen through the lens of the game: the same way (Aarde::On), the same rooms at the same height and the same camera as in IslandAardeShow.cpp,
so that what sticks out into his way or stands in front of the lens shows before anybody falls. Only for looking: ../foto.sh aardeval"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from aarde import *
from mathutils import Matrix

HIGH, SIDE_ = 140., 15.
LONG = 2 * (HIGH + SIDE_ * math.pi / 2)
TUBE = HIGH - CAVE
V = lambda *a: np.array(a, float)
STAAN = ((.8, 21.), (2.9, 16.), (4.9, 23.5), (3.9, 8.), (1.6, 9.5))


def on(q, way=0):
    q = min(max(q, 0.), LONG)
    if q < HIGH:
        at, a, up = V(-SIDE_, 0, HIGH - q), V(0, 0, -1), V(1, 0, 0)
    elif q < HIGH + math.pi * SIDE_:
        w = (q - HIGH) / SIDE_
        c, s = math.cos(w), math.sin(w)
        at, a, up = V(-SIDE_ * c, 0, -SIDE_ * s), V(s, 0, -c), V(c, 0, s)
    else:
        at, a, up = V(SIDE_, 0, q - HIGH - math.pi * SIDE_), V(0, 0, 1), V(-1, 0, 0)
    k = -1. if way else 1.
    return at, a * k, up, V(0, k, 0)


def st(a, b, x):
    x = min(max((x - a) / (b - a), 0.), 1.)
    return x * x * (3 - 2 * x)


def pace(s):
    fast = 6. + 8.5 * st(0, 18, s)
    slow = st(HIGH - 24, HIGH + 6, s) * (1 - st(LONG - HIGH - 6, LONG - HIGH + 26, s))
    return fast + (6.3 - fast) * slow + 2.5 * st(LONG - 60, LONG - 10, s)


def mxz(x, z):
    x = x / np.linalg.norm(x)
    y = np.cross(z, x)
    y /= np.linalg.norm(y)
    return np.stack([x, y, np.cross(x, y)], 1)


S_ = np.diag([1., -1., 1.])


def zet(o, at, R):
    M = Matrix((S_ @ R @ S_).tolist()).to_4x4()
    o.matrix_world = Matrix.Translation(tuple(S_ @ at)) @ M


def rz(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]])


def jongen():
    """A stand-in: he lies on the air, chest down (-z), head towards +x."""
    p = Part()
    ell(p, (0, 0, 0), (.30, .19, .13), "#e2362b")
    ell(p, (.47, 0, .05), (.15, .14, .15), "#7a4a2c")
    ell(p, (.52, 0, .10), (.16, .16, .14), "#1a1512")
    for s in (-1, 1):
        ell(p, (.22, s * .38, .06), (.07, .24, .06), "#7a4a2c")
        ell(p, (-.52, s * .20, .05), (.32, .08, .08), "#27406b")
        ell(p, (-.86, s * .24, .12), (.08, .06, .12), "#f8f5ec")
    return p


def lens(path, eye, look, top, fov, size=(960, 540), samples=28):
    if "--shot" in sys.argv and Path(path).stem not in sys.argv[sys.argv.index("--shot") + 1].split(","):
        return
    kaart()
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples, sc.cycles.use_denoising, sc.cycles.max_bounces = samples, True, 4
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = *size, 100
    sc.view_settings.view_transform = "AgX"
    c = bpy.data.objects.get("_val")
    if c is None:
        c = bpy.data.objects.new("_val", bpy.data.cameras.new("_val"))
        sc.collection.objects.link(c)
    c.data.angle, c.data.clip_start, c.data.clip_end = math.radians(fov), .05, 900
    f, u = S_ @ look, S_ @ top
    r = np.cross(f, u)
    r /= np.linalg.norm(r)
    u = np.cross(r, f)
    M = np.eye(4)
    M[:3, 0], M[:3, 1], M[:3, 2], M[:3, 3] = r, u, -f, S_ @ eye
    c.matrix_world = Matrix(M.tolist())
    sc.camera = c
    sc.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def foto2(obs, out, put):
    X = lambda k: (-SIDE_ if k < 4 else SIDE_)
    Z = lambda k: (HIGH - 30. * (k + 1) if k < 4 else CAVE + 30. * (k - 5))
    for k in (0, 1, 2, 3, 5, 6, 7, 8):
        put("AardeKamer%d" % k, X(k), 0, Z(k))
    put("AardeVissen", X(0), 0, Z(0) + 19)
    put("AardeKaak", X(1) + 6.0 * math.cos(PI * .94), 6.0 * math.sin(PI * .94), Z(1) + 17.65, PI * .94 + PI)
    put("AardeDraak", X(3) + 5.35, 0, Z(3) + 11., PI)
    put("AardeBeren", X(5), 0, Z(5) + 17)
    put("AardeSokken", X(6), 0, Z(6) + 16)
    put("AardeMol", X(7) + 6.25 - .62 * MOL, -.55 * MOL, Z(7) + 13.5 + (-1.7 + .14 + .5) * MOL, PI)
    put("AardeTrein", X(7), 0, Z(7) + 28)
    for a, z in STAAN:
        put("AardeKonijn", X(8) + 5.4 * math.cos(a), 5.4 * math.sin(a), Z(8) + z - .15, a + PI)
    put("AardeGrot", 0, 0, 0)
    hart_, wak = put("AardeHart", 0, 0, 0), put("AardeWakker", 0, 0, 0)
    g = np.random.default_rng(7)
    for k in range(32):
        room = k // 4
        q = (room * 30. if room < 4 else LONG - TUBE + (room - 4) * 30.) + 4 + (k % 4) * 6.6 + g.random() * 3
        a, r = g.random() * 6.283, .7 + 2.2 * g.random()
        at, ah, up, ri = on(q)
        n = (0, 1, 2, 3, 5, 6, 7, 8)[room]
        p = at + ri * math.cos(a) * r + up * math.sin(a) * r
        put("AardeDing%d" % n, *p, k * 1.3)
    hij = put("AardeZelf", 0, 0, 0)
    for n, o in obs.items():
        o.hide_render = not o.get("placed")
    L = []
    for n in range(2):
        l = bpy.data.lights.new("val%d" % n, "POINT")
        l.shadow_soft_size, l.use_shadow = .4, False
        o = bpy.data.objects.new("val%d" % n, l)
        bpy.context.scene.collection.objects.link(o)
        L.append(o)
    w = bpy.context.scene.world or bpy.data.worlds.new("w")
    bpy.context.scene.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (.02, .02, .025, 1)
    GLOED = ("#bfefff", "#ffe2b0", "#d8b8ff", "#ffb070", "#ffb0a0", "#fff0e0", "#ffe0b8", "#ffd8a0", "#ffe6b8")
    for way, rij in ((0, (3, 16, 28, 40, 52, 64, 78, 92, 106, 116, 126, 136, 146, 156, 164, 172, 178, 184, 190, 196, 202, 206, 212, 220, 236, 252, 268, 284, 298, 318)), (1, (20, 60, 100, 130, 164, 200, 260, 310))):
        for s in rij:
            q = LONG - s if way else s
            at, ahead, up, right = on(q, way)
            r_, u_ = .6 * math.sin(s * .07), .5 * math.cos(s * .05)
            him = at + right * r_ + up * u_
            v = pace(s)
            cave = st(HIGH - 30, HIGH + 1, s) * (1 - st(LONG - HIGH - 18, LONG - HIGH + 13, s))
            t = math.radians(71) * cave
            look, top = ahead * math.cos(t) + up * math.sin(t), up * math.cos(t) - ahead * math.sin(t)
            eye = at + right * r_ * .62 + up * u_ * .62 - look * ((4.5 + .05 * v) * (1 - cave) + 3.9 * cave) + top * (.75 * (1 - cave) + 1.05 * cave)
            d = math.radians(-4. * (1 - cave))
            look, top = look * math.cos(d) + top * math.sin(d), top * math.cos(d) - look * math.sin(d)
            T = mxz(up, -ahead)
            zet(hij, him, T)
            face = mxz(-up, -ahead)
            zet(hart_, V(0, 0, 0), face)
            zet(wak, V(0, 0, 0), face)
            wide = st(HIGH - 26, HIGH - 6, s) * (1 - st(LONG - HIGH + 6, LONG - HIGH + 26, s))
            k = min(int(q / 30), 3) if q < TUBE else 8 - min(int((LONG - q) / 30), 3) if q > LONG - TUBE else 4
            nx = on(min(max(q + (-1 if way else 1) * (13 * (1 - wide) + 7 * wide), 0), LONG), way)
            col = tuple(x ** 2.2 for x in rgb(GLOED[k])[:3])
            for o, p, e in ((L[0], him - ahead * 2.6 + up * 1.4, 1050.), (L[1], nx[0] + nx[2] * 4 * wide, 1700. * (1 + 1.1 * wide))):
                o.location, o.data.energy, o.data.color = tuple(S_ @ p), e, col
            fov = 84 + 4 * min(max((v - 10) / 8, 0), 1)
            lens(out / ("%s%03d.png" % ("t" if way else "v", s)), eye, look, top, fov)


if __name__ == "__main__":
    d = bouw()
    d["AardeZelf"] = jongen
    go(d, foto2)
