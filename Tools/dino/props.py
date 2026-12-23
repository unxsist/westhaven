"""What stands on the island of the dinosaurs: the gate and its doors, the palisade, torches, the nest and the eggs, melons, and signs with a picture on them.

    blender -b --factory-startup --python Tools/dino/props.py -- <names|all> [--draft] [--look]
Made with the same tools as the animals (kit.py). A thing has no bones. One unit is S metres; it looks at -Y. The reliefs are pressed from the finished
animals themselves (Art/Dino/work/dino_*_mesh.npz), so those have to be built first."""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from kit import *  # noqa: F401,F403,E402
import kit  # noqa: E402

OUT = os.path.join(kit.ROOT, "Art", "Dino")
ONE = lambda P: np.ones((len(P), 1))  # noqa: E731
rnd = np.random.RandomState(12)
BARK, PLANK, PALE, ROPE = (.36, .24, .15), (.62, .42, .24), (.86, .68, .42), (.80, .66, .42)


class One:
    names, i = ["root"], {"root": 0}

    def weights(self, P):
        return np.ones((len(P), 1))


# ================================================================ materials
def grain(rgb, axis=0, f=1.0, dark=.34, rough=.72, amp=.0022, streak=(3.2, 42)):
    """Wood whose grain runs along an axis."""
    s = [streak[1] * f] * 3
    s[axis] = streak[0] * f
    s = np.float32(s)

    def det(P, N, o):
        g = NOISE.fbm(P * s, 3)
        k = NOISE(P * s * np.float32(.32) + 7)
        crack = np.exp(-(NOISE(P * s * np.float32(.7) + 3) / .05) ** 2)
        o["rgb"][:] = lin(rgb) * (1 + dark * g + .16 * k + .12 * NOISE(P * F(2.2)))[:, None]
        o["rgb"] *= (1 - .45 * crack)[:, None]
        o["rough"][:] = rough + .08 * g
    return Mat((1, 1, 1), rough, detail=det, grain=0., wash=1., bump=lambda P: F(amp) * (NOISE.fbm(P * s, 2) - .8 * np.exp(-(NOISE(P * s * np.float32(.7) + 3) / .05) ** 2)).astype(F))


def bark(rgb=BARK, axis=2, f=1.0, amp=.007):
    s = [26 * f] * 3
    s[axis] = 5.5 * f
    s = np.float32(s)

    def ridge(P):
        q = P * s
        q = q + F(.9) * np.stack([NOISE(P * F(5 * f)), NOISE(P * F(5 * f) + 9), NOISE(P * F(5 * f) + 17)], 1)
        return (1 - np.abs(NOISE.fbm(q, 2)) * 2.2).astype(F)

    def det(P, N, o):
        r = ridge(P)
        o["rgb"][:] = lin(rgb) * (.62 + .62 * np.clip(r, 0, 1) + .22 * NOISE(P * F(3)))[:, None]
        moss = ramp(NOISE.fbm(P * F(2.6) + 4, 3) + .55 * N[:, 2] + .25 * N[:, 1], .28, .55)
        mixc(o, (.36, .50, .16), .72 * moss)
        o["rough"][:] = .86
    return Mat((1, 1, 1), .86, detail=det, grain=0., wash=1.1, bump=lambda P: F(amp) * np.clip(ridge(P), -.2, 1).astype(F))


def cut(c, axis=0, rgb=(.86, .66, .40)):
    """The sawn end of a log: rings."""
    c = np.asarray(c, F)
    ax = [i for i in range(3) if i != axis]

    def det(P, N, o):
        r = np.hypot(P[:, ax[0]] - c[ax[0]], P[:, ax[1]] - c[ax[1]])
        w = np.sin(r * F(420) + 2 * NOISE(P * F(9)))
        o["rgb"][:] = lin(rgb) * (1 + .22 * w * (r > .004) + .15 * NOISE.fbm(P * F(30), 2))[:, None]
    return Mat((1, 1, 1), .75, detail=det, grain=0.)


def rope(axis_of, f=120.):
    """Twisted rope; axis_of(P) gives how far along it a point is."""
    def det(P, N, o):
        w = np.sin(axis_of(P) * F(f))
        o["rgb"][:] = lin(ROPE) * (1 + .30 * w + .16 * NOISE.fbm(P * F(60), 2))[:, None]
    return Mat((1, 1, 1), .85, detail=det, grain=0., bump=lambda P: (F(.0030) * np.abs(np.sin(axis_of(P) * F(f * .5)))).astype(F))


STONE = Mat((.60, .58, .54), .85, grain=.16, bump=lambda P: F(.006) * NOISE.fbm(P * F(16), 3))
BRONZE = Mat((.42, .30, .16), .48, metal=.75, grain=.12, bump=lambda P: F(.0016) * NOISE.fbm(P * F(40), 2))
IVORY = horn((.95, .89, .74), (.80, .66, .46), axis=(0, 0, 1), a=(0, 0, 0), L=1.4, rough=.45)


def log(fld, a, b, r, mat, disp=.10):
    """A trunk that is not quite round."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = (b - a) / np.linalg.norm(b - a)
    L = np.linalg.norm(b - a)
    seed = rnd.uniform(0, 50)

    def fn(P):
        h = (P - a.astype(F)) @ d.astype(F)
        q = P - a.astype(F) - np.clip(h, 0, L)[:, None] * d.astype(F)
        rr = r * (1 + disp * NOISE(np.stack([P[:, 0], P[:, 1], P[:, 2]], 1) * F(2.4) + F(seed)))
        side = np.linalg.norm(q - ((q @ d.astype(F))[:, None] * d.astype(F)), axis=1) - rr
        return np.maximum(side, np.maximum(-h, h - L)).astype(F)
    e = r * 1.2
    return fld.add(fn, np.minimum(a, b) - e, np.maximum(a, b) + e, mat, k=0.)


def coil(fld, c, r, axis, n, thick, mat=None):
    """Rope wound round a log at c, along the axis (0, 1 or 2)."""
    R = {0: geo.ry(90), 1: geo.rx(90), 2: np.eye(3)}[axis]
    for i in range(n):
        p = np.array(c, float)
        p[axis] += (i - (n - 1) / 2) * thick * 1.85
        ax = [k for k in range(3) if k != axis]
        fld.ring(p, r + thick * .5, thick, mat or rope(lambda P, p=p, ax=ax: np.arctan2(P[:, ax[0]] - F(p[ax[0]]), P[:, ax[1]] - F(p[ax[1]])) * F(.16) + F(.8) * P[:, axis]), R=R)


# ================================================================ a relief pressed from an animal
def press(breed, window=None, n=700):
    """The animal seen from its side: how far it stands out (0..1), where it is, its colours. window (y, z, wide, thick): a round piece of it, metres; `thick` is as far as it stands out."""
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    z = np.load(os.path.join(OUT, "work", f"dino_{breed}_mesh.npz"))
    info = json.load(open(os.path.join(OUT, f"dino_{breed}.json")))
    V, tri, UV, W = z["V"], z["tri"], z["UV"], z["W"]
    ft = np.arange(len(tri))
    T = tri
    lo, hi = V.min(0), V.max(0)
    wide = max(hi[1] - lo[1], hi[2] - lo[2]) * 1.06
    cy, cz = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    if window:
        cy, cz, wide = window[:3]
    bvh = BVHTree.FromPolygons([tuple(p) for p in V.tolist()], [tuple(t) for t in T.tolist()])
    import bpy
    im = bpy.data.images.load(os.path.join(OUT, f"dino_{breed}_col.jpg"))
    px = np.empty(im.size[0] * im.size[1] * 4, F)
    im.pixels.foreach_get(px)
    px = px.reshape(im.size[1], im.size[0], 4)[:, :, :3]
    H, M, C = np.zeros((n, n), F), np.zeros((n, n), F), np.zeros((n, n, 3), F)
    uv = UV.reshape(-1, 3, 2) if UV.size == len(tri) * 6 else UV[tri]
    far = float(hi[0]) + 1
    for j in range(n):
        for i in range(n):
            y, zz = cy - (i / (n - 1) - .5) * wide, cz + (j / (n - 1) - .5) * wide          # it looks to the right
            p, _, k, _ = bvh.ray_cast(Vector((far, y, zz)), Vector((-1, 0, 0)))
            if p is None:
                continue
            H[j, i], M[j, i] = p[0], 1
            a, b, c = V[T[k]]
            t = np.linalg.lstsq(np.stack([b - a, c - a], 1), np.array(p) - a, rcond=None)[0] if False else None
            v0, v1, v2 = b - a, c - a, np.array(p) - a
            d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1
            q = d00 * d11 - d01 * d01
            s_ = (d11 * d20 - d01 * d21) / q if abs(q) > 1e-16 else 0.
            t_ = (d00 * d21 - d01 * d20) / q if abs(q) > 1e-16 else 0.
            u = uv[ft[k]]
            w = u[0] * (1 - s_ - t_) + u[1] * s_ + u[2] * t_
            C[j, i] = px[int(np.clip(w[1], 0, .9999) * px.shape[0]), int(np.clip(w[0], 0, .9999) * px.shape[1])]
    m = M > 0
    if window:
        g = np.linspace(-1, 1, n)
        M *= (np.hypot(*np.meshgrid(g, g)) < .985)
        m = M > 0
        H = np.where(m, np.tanh(np.maximum(H, 0) / window[3] * 1.3), 0)
    a, b = (0., 1.) if window else (np.percentile(H[m], 2), H[m].max())
    H = np.where(m, np.clip((H - a) / (b - a), 0, 1), 0)
    # a soft edge
    e = M.copy()
    for _ in range(5):
        e = (e + np.roll(e, 1, 0) + np.roll(e, -1, 0) + np.roll(e, 1, 1) + np.roll(e, -1, 1)) / 5
    return dict(h=(.42 + .58 * H) * np.clip((e - .35) / .6, 0, 1), m=M, c=C, n=n)


def sample(G, u, w):
    """Bilinear; u, w from -1 to 1."""
    n = G.shape[0]
    a = np.clip((u * .5 + .5) * (n - 1), 0, n - 1.001)
    b = np.clip((w * .5 + .5) * (n - 1), 0, n - 1.001)
    i, j = a.astype(int), b.astype(int)
    f, g = (a - i).astype(F), (b - j).astype(F)
    if G.ndim == 3:
        f, g = f[:, None], g[:, None]
    return (G[j, i] * (1 - f) + G[j, i + 1] * f) * (1 - g) + (G[j + 1, i] * (1 - f) + G[j + 1, i + 1] * f) * g


def relief(A, R, c, half, deep, face=-1, tris=9000, wash=.18, light=1.15):
    """The relief on the face of a board: middle c, half its size, how far it stands out; face: which way (-1 the front)."""
    k = 230
    g = np.linspace(-1, 1, k)
    U, Wd = np.meshgrid(g, g, indexing="xy")
    h = sample(R["h"], U.ravel(), Wd.ravel())
    s = 1. if face < 0 else -1.
    V = np.stack([c[0] + s * U.ravel() * half, c[1] + face * (h * deep - .004), c[2] + Wd.ravel() * half], 1)
    i = np.arange(k * k).reshape(k, k)
    a, b, d, e = i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()
    f = np.concatenate([np.stack([a, b, d], 1), np.stack([a, d, e], 1)])
    f = f[(h[f] > .02).any(1)]
    if face > 0:
        pass          # mirrored in x and turned in y: still the right way out
    use, inv = np.unique(f, return_inverse=True)
    V, f = V[use], inv.reshape(-1, 3)
    V, f = geo.decimate(V, f, tris)

    def uw(P):
        return s * (P[:, 0] - F(c[0])) / F(half), (P[:, 2] - F(c[2])) / F(half)

    def det(P, N, o):
        u, w = uw(P)
        q = np.clip(sample(R["c"], u, w), 0, 1)
        m = sample(R["m"], u, w)
        col = lin(q) * light
        n_ = NOISE.fbm(P * np.float32((9, 40, 60)), 3)
        o["rgb"][:] = col * (1 + .20 * n_)[:, None]
        mixc(o, (.30, .19, .11), 1 - ramp(m, .55, .95))
        mixc(o, PLANK, wash * ramp(n_, .05, .4))           # the paint has worn off here and there
        o["rough"][:] = .58
    mat = Mat((1, 1, 1), .58, detail=det, grain=0., wash=.9, bump=lambda P: (F(deep * .55) * sample(R["h"], *uw(P)) + F(.0012) * NOISE.fbm(P * np.float32((9, 60, 60)), 2)).astype(F))
    A.skin(V, f, ONE(V), mat, density=1.5)


def letters(A, text, c, high, deep, mat, face=-1, tris=9000):
    """Fat letters out of the game's own font."""
    import bpy
    cu = bpy.data.curves.new("w", "FONT")
    for p in (os.path.join(kit.ROOT, "Art", "Fonts"), os.path.join(kit.ROOT, "..", "Art", "Fonts")):
        f = os.path.join(p, "Barlow-ExtraBold.ttf")
        if os.path.exists(f):
            cu.font = bpy.data.fonts.load(os.path.abspath(f))
            break
    else:
        print("DINO no font", flush=True)
    cu.body, cu.align_x, cu.align_y = text, "CENTER", "CENTER"
    cu.size, cu.extrude, cu.bevel_depth, cu.bevel_resolution, cu.space_character = high * 1.40, deep * .5, deep * .22, 1, 1.05
    cu.resolution_u = 3
    ob = bpy.data.objects.new("w", cu)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    me.calc_loop_triangles()
    V = np.array([tuple(q.co) for q in me.vertices])
    f = np.array([tuple(t.vertices) for t in me.loop_triangles])
    m = (V[:, 1].max() + V[:, 1].min()) / 2
    s = 1. if face < 0 else -1.
    V = np.stack([c[0] + s * V[:, 0], c[1] + face * V[:, 2], c[2] + V[:, 1] - m], 1)
    bpy.data.objects.remove(ob)
    N = geo.vertex_normals(V, f)
    A.skin(V, f, ONE(V), mat, density=1.2, N=N)
    print("DINO letters", len(f), V.min(0).round(2), V.max(0).round(2), flush=True)


# ================================================================ the things
def footprint(fld, c, r, face, mat, deep=.012, turn=0.):
    """Three toes and a heel."""
    a0 = math.radians(turn)

    def at(x, z):
        return (c[0] + x * math.cos(a0) - z * math.sin(a0), c[1], c[2] + x * math.sin(a0) + z * math.cos(a0))
    fld.ell(at(0, -.40 * r), (.25 * r, deep, .36 * r), mat, k=.03)
    for q, x, z, ln, w in ((-40, -.40, .14, .40, .185), (0, 0, .34, .52, .205), (40, .40, .14, .40, .185)):
        R = geo.ry(q - turn)
        fld.ell(at(x * r, z * r), (w * r, deep, ln * r), mat, R=R, k=.03)
        tip = np.array((math.sin(math.radians(q)), math.cos(math.radians(q))))          # a claw
        a, b = np.array((x, z)) * r + tip * ln * r * .80, np.array((x, z)) * r + tip * (ln + .30) * r
        fld.cap(at(*a), at(*b), .075 * r, .012 * r, mat=mat, k=.004)

def gate(A):
    """12 m wide, 11 m high: two trunks, two beams, the name, and over it all the head of the king."""
    PX, PR = 1.475, .150
    Fd = geo.Field()
    for q in (1, -1):
        log(Fd, (q * PX, 0, -.12), (q * PX, 0, 2.13), PR, bark(axis=2))
        log(Fd, (q * PX, .0, 2.125), (q * PX, .0, 2.135), PR * .97, cut((q * PX, 0, 0), axis=2))
        for i in range(9):      # stones round the foot
            a = i * .698 + .3 * q
            rr = rnd.uniform(.085, .13)
            Fd.ell((q * PX + math.cos(a) * .20, math.sin(a) * .20, rnd.uniform(.0, .07)), (rr, rr * rnd.uniform(.8, 1.1), rr * rnd.uniform(.7, 1.25)), STONE, R=geo.rz(rnd.uniform(0, 180)), k=.004, disp=lambda P: F(.012) * NOISE(P * F(14)))
        # a slanting strut to the beam, on the outside
        log(Fd, (q * (PX + .52), 0, -.10), (q * (PX + .06), 0, 1.10), .066, bark((.42, .29, .18), axis=2, f=1.4))
    A.sculpt(Fd, .0125, 17000, weights=ONE, keep=.01)
    Fd = geo.Field()
    for z, r, w in ((1.485, .075, 1.86), (1.975, .100, 2.02)):
        log(Fd, (-w, -.015, z), (w, -.015, z), r, bark((.44, .30, .19), axis=0, f=1.3))
        for q in (1, -1):
            log(Fd, (q * (w - .002), -.015, z), (q * (w + .008), -.015, z), r * .96, cut((0, -.015, z), axis=0))
    A.sculpt(Fd, .011, 11000, weights=ONE, keep=.01)
    Fd = geo.Field()
    for q in (1, -1):
        coil(Fd, (q * PX, 0, 1.485), PR + .012, 2, 1, .022)
        for z, r in ((1.485, .075), (1.975, .100)):
            for t in (-1, 1):
                coil(Fd, (q * PX + t * .185, -.015, z), r, 0, 3, .016)
        for t in (-1, 0, 1):
            coil(Fd, (q * PX, 0, 1.76 + t * .034), PR, 2, 1, .017)
        coil(Fd, (q * PX, 0, .46), PR, 2, 4, .017)
    A.sculpt(Fd, .0065, 12000, weights=ONE, keep=.002)
    # the board between the beams
    Fd = geo.Field()
    zs = np.linspace(1.605, 1.865, 3)
    for i, z in enumerate(zs):
        w = 1.16 + .05 * (i % 2) - .02 * i
        Fd.box((.015 * (i - 1), -.045, z), (w, .026, .0595), .010, grain(PLANK, 0, f=.9), R=geo.ry(.35 * (i - 1)))
    for q in (1, -1):
        Fd.box((q * .98, -.045, 1.735), (.040, .040, .235), .010, grain((.44, .29, .17), 2))
        for i, z in enumerate(zs):
            for f in (-1, 1):
                Fd.ell((q * .98, -.045 + f * .040, z), (.013, .010, .013), BRONZE)
    A.sculpt(Fd, .0075, 7000, weights=ONE, keep=.004)
    cream = Mat((.99, .86, .52), .5, grain=.05, detail=lambda P, N, o: mixc(o, (.93, .62, .20), ramp(-P[:, 2] + F(1.735), -.14, .16) * .75))
    for f in (-1, 1):
        letters(A, "DINO-EILAND", (0, -.045 + f * .036, 1.735), .275, .044, cream, face=f)
    # the round shield with the head, two and a half metres to the rim
    Fd = geo.Field()
    cz, R0 = 2.52, .585
    for i in range(9):
        x = (i - 4) * .1285
        h = math.sqrt(max(.0, R0 ** 2 - x * x))
        Fd.box((x, -.02, cz), (.0618, .036, h), .010, grain((.70, .49, .28), 2, f=1.1))
    Fd.ring((0, -.02, cz), R0 + .022, .044, rope(lambda P: np.arctan2(P[:, 0], P[:, 2] - F(cz)) * F(R0), 74.), R=geo.rx(90), sx=1., sy=1.)
    for q in (1, -1):
        Fd.box((q * .30, -.010, 2.03), (.045, .030, .12), .008, grain((.44, .29, .17), 2))
    A.sculpt(Fd, .0085, 10000, weights=ONE, keep=.004)
    R = press("rex", window=(-3.28, 4.62, 3.75, .62), n=760)
    relief(A, R, (0., -.056, cz), R0 - .012, .150, -1, 22000, wash=.10, light=1.25)
    relief(A, R, (0., .016, cz), R0 - .012, .150, 1, 12000, wash=.10, light=1.25)
    # tusks that curve up on both sides
    Fd = geo.Field()
    for q in (1, -1):
        pts, rad = [], []
        for t in np.linspace(0, 1, 18):
            a = t * 1.9
            pts.append((q * (PX + .10 + .40 * math.sin(a) - .10 * t), -.03 - .10 * math.sin(t * 3.1), 2.10 + .62 * t + .10 * math.sin(a)))
            rad.append(.066 * (1 - t) ** .75 + .007)
        Fd.tube(pts, rad, IVORY)
        coil(Fd, (q * (PX + .13), -.03, 2.13), .058, 2, 3, .014)
    A.sculpt(Fd, .0075, 5000, weights=ONE, keep=.004)
    # bowls of fire on brackets, in front and behind
    Fd = geo.Field()
    for q in (1, -1):
        for f in (-1, 1):
            y = f * .36
            Fd.cap((q * PX, f * .14, 1.02), (q * PX, y, 1.09), .017, mat=BRONZE)
            Fd.cap((q * PX, f * .14, .90), (q * PX, y, 1.07), .011, mat=BRONZE)
            c = np.array((q * PX, y, 1.17), F)
            Fd.add(lambda P, c=c: np.maximum(np.abs(np.linalg.norm((P - c) * np.float32((1, 1, 1.15)), axis=1) - F(.098)) - F(.010), P[:, 2] - c[2] - F(.006)).astype(F), c - .12, c + .12, BRONZE)
            Fd.ring((c[0], c[1], c[2] + .006), .098, .013, BRONZE)
            for i in range(7):
                a = i * .9
                Fd.cap(c + (math.cos(a) * .055, math.sin(a) * .055, -.045), c + (math.cos(a + 2.4) * .045, math.sin(a + 2.4) * .045, .050), .015, mat=Mat((.10, .07, .05), .9, grain=.2))
    A.sculpt(Fd, .0060, 7000, weights=ONE, keep=.002)


def door(A):
    """One leaf, 5.1 by 5.5 m, its hinge at x = 0. The same on both sides, so that it serves left and right."""
    W, H, T = 1.275, 1.375, .030
    Fd = geo.Field()
    n = 9
    for i in range(n):
        x = W * (i + .5) / n
        top = H - .03 * abs(math.sin(i * 2.1)) - .012 * (i % 2)
        Fd.box((x, 0, (top + .035) / 2), (W / n / 2 - .0035, T, (top - .035) / 2), .010, grain((.60 + .05 * math.sin(i * 1.7), .40 + .04 * math.sin(i * 1.7), .23), 2, f=.9))
    A.sculpt(Fd, .0085, 9000, weights=ONE, keep=.01)
    Fd = geo.Field()
    for f in (-1, 1):
        y = f * (T + .016)
        for z in (.19, 1.17):
            Fd.box((W / 2, y, z), (W / 2 - .02, .022, .062), .012, grain((.42, .28, .17), 0, f=1.1))
            for x in np.linspace(.09, W - .09, 7):
                Fd.ell((x, y + f * .020, z), (.018, .013, .018), BRONZE)
        for z in (.19, 1.17):
            Fd.box((.12, y + f * .004, z), (.115, .024, .036), .008, BRONZE)
        # a ring of rope to pull it with
        Fd.ring((W - .13, y + f * .012, .62), .072, .014, rope(lambda P: np.arctan2(P[:, 0] - F(W - .13), P[:, 2] - F(.62)) * F(.072), 160.), R=geo.rx(90))
        Fd.ell((W - .13, y - f * .004, .70), (.030, .020, .030), BRONZE)
    A.sculpt(Fd, .0080, 8000, weights=ONE, keep=.004)
    Fd = geo.Field()
    for f in (-1, 1):
        footprint(Fd, (W * .47, f * (T + .002), .69), .37, f, Mat((.98, .80, .36), .5, grain=.10, detail=lambda P, N, o: mixc(o, (.60, .38, .18), .5 * ramp(NOISE.fbm(P * np.float32((40, 40, 6)), 3), .05, .35))), deep=.017, turn=-7. * f)
    A.sculpt(Fd, .0060, 5000, weights=ONE, keep=.004)


def pale(A):
    """Six pointed logs side by side, 4 m wide, 3.6 to 4.4 m high."""
    Fd = geo.Field()
    n = 6
    for i in range(n):
        x, r = (i - (n - 1) / 2) * .2222, .1165
        h = 1.22 + .15 * math.sin(i * 2.6 + .4)
        y = .012 * math.sin(i * 1.9)
        m = bark((.40, .27, .17), axis=2, f=1.5, amp=.005)
        log(Fd, (x, y, -.16), (x, y, h), r, m)
        c = np.array((x, y, h + .20), F)
        tip = grain((.80, .60, .36), 2)
        Fd.add(lambda P, c=c, r=r, h=h: np.maximum((np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) * F(.87) + (P[:, 2] - c[2]) * F(.50)), F(h - .02) - P[:, 2]).astype(F), (x - r, y - r, h - .03), (x + r, y + r, h + .22), tip)
    for z in (.42, 1.02):
        for f in (-1, 1):
            Fd.cap((-.70, f * .118, z), (.70, f * .118, z + .01), .030, mat=grain((.50, .34, .20), 0))
        for i in range(n):
            Fd.ring(((i - 2.5) * .2222 + .02, 0, z), .132, .013, rope(lambda P: P[:, 0] + P[:, 2], 260.), R=geo.rx(68))
    A.sculpt(Fd, .0095, 11000, weights=ONE, keep=.004)


def torch(A):
    """A stake with a basket of fire, 2.4 m."""
    Fd = geo.Field()
    log(Fd, (0, 0, -.15), (.02, 0, 1.02), .052, bark(axis=2, f=2.))
    c = np.array((.02, 0, 1.15), F)
    Fd.add(lambda P: np.maximum(np.abs(np.linalg.norm((P - c) * np.float32((1, 1, .95)), axis=1) - F(.135)) - F(.011), P[:, 2] - c[2] - F(.02)).astype(F), c - .16, c + .16, BRONZE)
    Fd.ring((c[0], c[1], c[2] + .02), .134, .016, BRONZE)
    coil(Fd, (.018, 0, .93), .054, 2, 4, .013)
    for i in range(8):
        a = i * .785
        Fd.cap(c + (math.cos(a) * .075, math.sin(a) * .075, -.06), c + (math.cos(a + 2.4) * .06, math.sin(a + 2.4) * .06, .075), .020, mat=Mat((.10, .07, .05), .9, grain=.2))
    for i in range(6):
        a = i * 1.05
        Fd.ell((math.cos(a) * .10, math.sin(a) * .10, .02), (.075, .065, .06), STONE, R=geo.rz(i * 40), k=.004)
    A.sculpt(Fd, .0065, 6000, weights=ONE, keep=.004)


def rind(P, N, o):
    a = np.arctan2(P[:, 1], P[:, 2])
    w = np.sin(a * F(11) + 1.5 * NOISE.fbm(P * F(7), 3))
    o["rgb"][:] = lin((.20, .47, .13))
    mixc(o, (.56, .76, .25), ramp(w, .0, .45))
    mixc(o, (.88, .88, .50), .7 * np.exp(-((P[:, 0] - .2) / .25) ** 2) * ramp(-P[:, 2], .25, .50))
    o["rough"][:] = .34


def one_melon(fld, c, r, R):
    c = np.asarray(c, float)

    def mine(P, N, o):
        rind((((P - c.astype(F)) @ R.astype(F)) / F(r)).astype(F), N, o)
    fld.ell(c, (r * 1.18, r, r), Mat((1, 1, 1), .34, detail=mine, grain=.05), R=R)
    e = c + R @ np.array((r * 1.16, 0, 0))
    fld.cap(e, e + R @ np.array((r * .16, 0, r * .10)), r * .055, r * .04, mat=Mat((.45, .36, .16), .8))


def melon(A):
    """What he throws: 48 cm."""
    Fd = geo.Field()
    one_melon(Fd, (0, 0, 0), .5, np.eye(3))
    A.sculpt(Fd, .012, 1800, weights=ONE)


def crate(A):
    """A cart without wheels, full of melons: 2.6 by 1.7 m."""
    Fd = geo.Field()
    W, D, H = 1.08, .70, .52
    for f in (-1, 1):
        for i in range(3):
            z = .10 + (i + .5) * H / 3
            Fd.box((0, f * D, z), (W, .028, H / 6 - .010), .010, grain(PLANK, 0, f=1.2))
            Fd.box((f * W, 0, z), (.028, D, H / 6 - .010), .010, grain(PLANK, 1, f=1.2))
        for g in (-1, 1):
            Fd.box((f * W, g * D, .36), (.055, .055, .36), .012, grain((.44, .29, .17), 2))
    Fd.box((0, 0, .11), (W, D, .03), .008, grain((.44, .29, .17), 0))
    A.sculpt(Fd, .0105, 7000, weights=ONE, keep=.004)
    Fd = geo.Field()
    k = 0
    for z, nx, ny in ((.36, 5, 3), (.60, 4, 3), (.80, 3, 2)):
        for i in range(nx):
            for j in range(ny):
                x = (i - (nx - 1) / 2) * .41 + rnd.uniform(-.03, .03)
                y = (j - (ny - 1) / 2) * .40 + rnd.uniform(-.03, .03)
                one_melon(Fd, (x, y, z + rnd.uniform(-.02, .02)), .185 + .02 * math.sin(k * 2.2), geo.rz(rnd.uniform(0, 360)) @ geo.ry(rnd.uniform(-25, 25)))
                k += 1
    A.sculpt(Fd, .0105, 15000, weights=ONE, keep=.004)


def zig(P):
    a = np.arctan2(P[:, 1], P[:, 0])
    w = np.abs(((a * F(9 / (2 * np.pi)) + .25 * np.sin(a * 2)) % 1) - .5) * 2
    return (F(.60) + F(.13) * (w - .5) + F(.03) * np.sin(a * 3)).astype(F)


def eggy(P):
    """1 high, .76 wide, thicker below."""
    q = P - np.float32((0, 0, .46))
    r = F(.385) * (1 - F(.16) * np.clip(q[:, 2], -.5, .6))
    b = np.where(q[:, 2] > 0, F(.54), F(.45))
    k = np.sqrt((q[:, 0] / r) ** 2 + (q[:, 1] / r) ** 2 + (q[:, 2] / b) ** 2)
    return ((k - 1) * F(.36)).astype(F)


def shell_paint(crack=False):
    dots_ = kit.CELLS

    def det(P, N, o):
        o["rgb"][:] = lin((.98, .92, .76))
        d, n = dots_(P * F(13) + 3)
        w = NOISE.fbm(P * F(9), 3)
        mixc(o, (.26, .58, .60), .92 * (n > .62) * ramp(d + .3 * w, .35, .62))
        d, n = dots_(P * F(31) + 11)
        mixc(o, (.36, .50, .42), .75 * (n > .74) * ramp(d + .2 * w, .3, .6))
        mixc(o, (.80, .68, .46), .45 * ramp(.30 - P[:, 2] + .1 * w, 0, .3))
        o["rough"][:] = .42 + .1 * w
        inside = (N * np.stack([P[:, 0], P[:, 1], P[:, 2] - F(.46)], 1)).sum(1) < 0
        mixc(o, (1., .97, .90), inside.astype(F))
        if crack:
            e = np.abs(P[:, 2] - zig(P))
            mixc(o, (.20, .13, .08), 1 - ramp(e, .007, .013))
            a = np.arctan2(P[:, 1], P[:, 0])
            for a0 in (-2.6, -1.4, -.2, .9, 2.1):
                b = np.abs((a - a0 + .10 * np.sin(P[:, 2] * F(34)) + np.pi) % (2 * np.pi) - np.pi) * F(.36)
                mixc(o, (.20, .13, .08), (1 - ramp(b, .004, .009)) * ramp(P[:, 2], .60, .62) * (1 - ramp(P[:, 2], .74, .80)))
    return Mat((1, 1, 1), .42, detail=det, grain=.02, wash=.6, bump=lambda P: F(.002) * NOISE.fbm(P * F(24), 2) - (F(.012) * np.exp(-((P[:, 2] - zig(P)) / F(.010)) ** 2) if crack else 0))


BOX = ((-.45, -.45, -.02), (.45, .45, 1.04))


def egg(A):
    Fd = geo.Field()
    Fd.add(eggy, *BOX, shell_paint())
    A.sculpt(Fd, .012, 2600, weights=ONE)


def crack(A):
    Fd = geo.Field()
    Fd.add(eggy, *BOX, shell_paint(True))
    A.sculpt(Fd, .012, 3000, weights=ONE)


def shell(A):
    Fd = geo.Field()
    Fd.add(lambda P: np.maximum(np.abs(eggy(P) + F(.013)) - F(.013), P[:, 2] - zig(P)).astype(F), *BOX, shell_paint())
    A.sculpt(Fd, .0075, 4200, weights=ONE)


def cap(A):
    up = np.float32((0, 0, .74))
    m = shell_paint()
    m.detail, m.bump = (lambda P, N, o, d=m.detail: d(P + up, N, o)), (lambda P, b=m.bump: b(P + up))
    Fd = geo.Field()
    Fd.add(lambda P: np.maximum(np.abs(eggy(P + up) + F(.013)) - F(.013), zig(P + up) - (P + up)[:, 2]).astype(F), (-.45, -.45, -.35), (.45, .45, .32), m)
    A.sculpt(Fd, .0075, 3000, weights=ONE)


def nest(A):
    """Twigs woven in a ring, straw and leaves inside: 2.7 m across."""
    Fd = geo.Field()
    for i in range(150):
        a = rnd.uniform(0, 2 * np.pi)
        r = rnd.uniform(.62, .84)
        z = rnd.uniform(.02, .24) * (1 - .8 * abs(r - .74) / .14)
        L = rnd.uniform(.20, .42)
        off = rnd.uniform(-.34, .34)
        pts = []
        for t in np.linspace(-1, 1, 6):
            b = a + t * L * 1.05
            pts.append((math.cos(b) * (r + off * t * .28), math.sin(b) * (r + off * t * .28), max(.012, z + .10 * t * math.sin(i * 1.3) + .012 * math.sin(t * 9 + i))))
        c = rnd.uniform(.75, 1.2)
        Fd.tube(pts, np.linspace(.021, .010, 6) * rnd.uniform(.7, 1.25), Mat((.46 * c, .32 * c, .19 * c), .85, grain=.22, bump=lambda P: F(.0016) * NOISE.fbm(P * F(70), 2)))
    A.sculpt(Fd, .0062, 26000, weights=ONE, keep=.002)
    Fd = geo.Field()

    def straw(P, N, o):
        a = NOISE.fbm(P * np.float32((60, 9, 30)) + 2, 3)
        b = NOISE.fbm(P * np.float32((9, 60, 30)) + 8, 3)
        o["rgb"][:] = lin((.82, .68, .36)) * (1 + .45 * np.where(NOISE(P * F(6)) > 0, a, b))[:, None]
        mixc(o, (.46, .58, .20), .8 * ramp(NOISE.fbm(P * F(5) + 5, 3), .10, .30))
    Fd.ell((0, 0, .015), (.72, .72, .085), Mat((1, 1, 1), .9, detail=straw, grain=.1, bump=lambda P: F(.012) * np.maximum(NOISE.fbm(P * np.float32((60, 9, 30)), 2), NOISE.fbm(P * np.float32((9, 60, 30)), 2))), disp=lambda P: F(.020) * NOISE(P * F(9)))
    A.sculpt(Fd, .012, 3000, weights=ONE)


def sign(breed):
    def make(A):
        """A stake with a round board, and the animal on it."""
        Fd = geo.Field()
        log(Fd, (0, .045, -.20), (0, .045, 1.62), .055, bark(axis=2, f=2.))
        for i in range(5):
            x = (i - 2) * .192
            h = math.sqrt(.50 ** 2 - x * x)
            Fd.box((x, -.020, 1.20), (.0925, .026, h), .008, grain((.86, .66, .40), 2, f=1.4))
        Fd.ring((0, -.020, 1.20), .505, .032, rope(lambda P: np.arctan2(P[:, 0], P[:, 2] - F(1.20)) * F(.505), 110.), R=geo.rx(90))
        A.sculpt(Fd, .0085, 7000, weights=ONE, keep=.004)
        if breed == "egg":
            Fd = geo.Field()
            m = shell_paint()
            g = lambda P: np.stack([P[:, 0] / F(.62), P[:, 1] * 0, (P[:, 2] - F(.90)) / F(.62)], 1)  # noqa: E731
            m2 = Mat((1, 1, 1), .5, detail=lambda P, N, o: m.detail(g(P).astype(F), N, o), grain=.02)
            Fd.add(lambda P: np.maximum(eggy(g(P).astype(F)) * F(.62), np.abs(P[:, 1] + F(.05)) - F(.03)).astype(F), (-.3, -.09, .88), (.3, -.01, 1.56), m2)
            A.sculpt(Fd, .0065, 1500, weights=ONE)
        else:
            relief(A, press(breed, n=420), (0, -.045, 1.20), .45, .085, -1, 7000, wash=.10)
    return make


def step(seed):
    """A flat stone to walk on through the river, 2.3 by 1.9 m: worn on top, moss along its rim, wet and dark where the water licks it (33 cm below the top)."""
    off = F(seed * 7.3)

    def split(P):                                          # short cracks, no lines all over it
        return np.exp(-(NOISE.fbm(P * np.float32((1.1, 1.9, 1.1)) + off + 5, 4) / F(.011)) ** 2) * ramp(NOISE.fbm(P * F(.9) + off + 31, 2), .08, .25)

    def stone(P):
        a = np.arctan2(P[:, 1] * F(1.2), P[:, 0])
        out = 1 + .075 * np.sin(2 * a + off) + .05 * np.sin(3 * a + 2 * off) + .035 * np.sin(5 * a - off)
        k = ((np.abs(P[:, 0]) / F(1.10)) ** 2.5 + (np.abs(P[:, 1]) / F(.90)) ** 2.5) ** F(.4) / out
        deep = np.clip(-P[:, 2], 0, 1)
        side = (k - 1) * F(.95) - F(.20) * deep + F(.050) * NOISE.fbm(P * np.float32((1.6, 1.6, 3.4)) + off, 3)
        high = P[:, 2] - F(.018) * NOISE.fbm(P * F(1.7) + off, 2) + F(.05) * np.clip(k, 0, 1.2) ** 4
        r = F(.13)
        q, z = np.maximum(side + r, 0), np.maximum(high + r, 0)
        return (np.minimum(np.maximum(side, high) + r, 0) + np.hypot(q, z) - r).astype(F)

    def det(P, N, o):
        big, fine = NOISE.fbm(P * F(1.5) + off, 3), NOISE.fbm(P * F(16), 3)
        crack = split(P)
        o["rgb"][:] = lin((.60, .57, .50)) * (1 + .34 * big + .26 * fine)[:, None]
        mixc(o, (.72, .66, .54), .5 * ramp(NOISE.fbm(P * F(2.7) + 11, 2), .05, .3))
        o["rgb"] *= (1 - .55 * crack)[:, None]
        rim = ramp(np.hypot(P[:, 0] / 1.1, P[:, 1] / .9), .62, .98)
        moss = ramp(NOISE.fbm(P * F(2.4) + 3 + off, 4) + .62 * rim - .40 + .15 * N[:, 2], .10, .32) * ramp(P[:, 2], -.27, -.17)
        mixc(o, (.25, .35, .11), .85 * moss)
        mixc(o, (.38, .47, .15), .5 * moss * ramp(fine, .0, .3))
        wet = 1 - ramp(P[:, 2] + .05 * big, -.30, -.17)
        o["rgb"] *= (1 - .52 * wet)[:, None]
        mixc(o, (.17, .20, .09), .45 * wet * ramp(big, -.1, .3))
        o["rough"][:] = .88 - .50 * wet

    def bump(P):
        return (F(.010) * NOISE.fbm(P * F(9), 3) + F(.004) * NOISE(P * F(38)) - F(.010) * split(P)).astype(F)

    def make(A):
        Fd = geo.Field()
        Fd.add(stone, (-1.62, -1.42, -1.0), (1.62, 1.42, .12), Mat((1, 1, 1), .85, detail=det, grain=.05, wash=1., bump=bump))
        A.sculpt(Fd, .022, 2600, weights=ONE)
    return make


THINGS = {"gate": (gate, 4., 4096), "door": (door, 4., 2048), "pale": (pale, 3., 2048), "torch": (torch, 2., 1024), "melon": (melon, .42, 512), "crate": (crate, 1.2, 2048),
          "egg": (egg, .56, 512), "crack": (crack, .56, 512), "shell": (shell, .56, 512), "cap": (cap, .56, 512), "nest": (nest, 1.6, 2048),
          "step1": (step(1), 1., 1024), "step2": (step(2), 1., 1024), "step3": (step(3), 1., 1024),
          **{"sign_" + b: (sign(b), 1.5, 1024) for b in ("rex", "tric", "stego", "lang", "klein", "ptero", "egg")}}


def write(A, S):
    m = A.mesh
    m["V"] = m["V"] * S
    f = lambda s: os.path.join(OUT, A.name + s)  # noqa: E731
    asset.save_image(f("_col.jpg"), paint.srgb(A.img["rgb"]), q=93)
    asset.save_image(f("_orm.jpg"), A.img["orm"], q=92)
    asset.save_image(f("_nrm.png"), A.img["nrm"])
    asset.save_image(f("_mask.png"), np.zeros((16, 16, 4), F))
    asset.write_glb(f(".glb"), m, None)
    files = []
    if len(m["tri"]) > 1500:
        for i, k in enumerate((.40, .13), 1):
            asset.write_glb(f(f"_lod{i}.glb"), asset.lod(m, int(len(m["tri"]) * k)), None)
            files.append(A.name + f"_lod{i}.glb")
    lo, hi = m["V"].min(0), m["V"].max(0)
    with open(f(".json"), "w") as fh:
        json.dump(dict(id=A.name, kind="thing", tris=len(m["tri"]), size=A.size, lods=files, low=lo.round(4).tolist(), high=hi.round(4).tolist()), fh, indent=1)
    np.savez_compressed(os.path.join(asset.work(OUT), A.name + "_mesh.npz"), V=m["V"], tri=m["tri"], UV=m["UV"], N=m["N"], W=m["W"])
    print(f"DINO {A.name}: {len(m['tri'])} triangles, {(hi - lo).round(2)} m", flush=True)
    return lo, hi


if __name__ == "__main__":
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    names = [a for a in av if not a.startswith("--")]
    names = list(THINGS) if names == ["all"] else names
    for n in names:
        t0 = time.time()
        fn, S, px = THINGS[n]
        kit.studio.reset()
        A = asset.Asset("dino_" + n, One(), px // 2 if "--draft" in av else px)
        fn(A)
        fs = [p["field"] for p in A.pieces if p["field"]]
        sh = paint.Shade(fs, voxel=.02 if n in ("gate", "door", "pale") else .014, reach=.10)
        A.shade = lambda P, N, sh=sh: .38 + .62 * sh(P, N)
        A.build(margin=.0016)
        lo, hi = write(A, S)
        if "--look" in av:
            c, d = (lo + hi) / 2, float(np.linalg.norm(hi - lo))
            kit.look(OUT, "dino_" + n, [(tuple(c), d * 1.5, 14, 6), (tuple(c), d * .85, -38, 34 if n.startswith("step") else 16)], floor=not n.startswith("step"), res=(1100, 760))
        print(f"DINO {n} ready {time.time() - t0:.0f} s", flush=True)
