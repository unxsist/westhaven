"""The friendly dragon that sleeps on the roof of the keep, curled round the star. Body, head, eyes, eyelids and the ring of smoke are
separate parts: IslandPlekCastle.cpp lets him breathe, look and blow. The origin of the body is the middle of his curl on the roof."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

SKIN, DEEP, BELLY, FIN, CLAW = "#4fb06a", "#2f8a55", "#f6e6ae", "#ff9430", "#fff3d8"
R = 3.75
rng = np.random.default_rng(6)


def lijf():
    a = np.radians(np.linspace(138, -118, 40))
    ring = np.column_stack([R * np.cos(a), R * np.sin(a)])
    # the tail comes in a little at the end, the neck bends outwards to the head
    ring[-9:] *= np.linspace(1, .80, 9)[:, None]
    neck = np.array([(-4.75, 1.15), (-4.25, 1.35), (-3.75, 1.75)])
    P2 = np.vstack([neck, ring])
    q = curve(np.column_stack([P2, 0 * P2[:, 0]]), 220)[:, :2]
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    s = L / L[-1]
    r = np.interp(s, [0, .06, .14, .24, .40, .54, .64, .76, .90, 1], [.46, .50, .66, 1.05, 1.30, 1.16, .84, .46, .20, .03])
    r = np.convolve(np.pad(r, 6, mode="edge"), np.ones(13) / 13, "valid")
    zc = np.maximum(r * .80, .03) + np.interp(s, [0, .05, .16], [.30, .22, 0])
    d = unit(np.gradient(q, axis=0))
    side = np.column_stack([-d[:, 1], d[:, 0]])
    n = 72
    t = np.arange(n) / n * 2 * PI
    w, h = r[:, None] * 1.10 * np.cos(t), r[:, None] * np.sin(t)
    h = np.where(h < 0, h * .82, h)
    P = np.stack([q[:, :1] + side[:, :1] * w, q[:, 1:] + side[:, 1:] * w, zc[:, None] + h], 2)
    # scales: rows that lie half over each other, each with a light heart and a dark edge
    m = len(q)
    i, j = np.meshgrid(np.arange(m - 1), np.arange(n), indexing="ij")
    u, v = (L[:-1] / .30)[i], j / n * 24
    row = np.floor(u)
    fu, fv = u - row, (v + .5 * (row % 2)) % 1 - .5
    edge = np.clip(1.25 * np.hypot(fv * 1.25, (fu - .35) * .9) ** 1.6, 0, 1)
    up = np.sin((j + .5) / n * 2 * PI)
    base = np.where((up < -.05)[..., None], rgb(BELLY)[None, None, :3], (rgb(SKIN)[None, None, :3] * (1 - np.clip(up, 0, 1)[..., None] * .55) + rgb(DEEP)[None, None, :3] * np.clip(up, 0, 1)[..., None] * .55))
    k = np.where(up < -.05, 1 - .18 * (np.abs(((u * 1.0) % 1) - .5) > .42), 1.12 - .42 * edge)
    col = np.concatenate([np.clip(base * k[..., None], 0, 1), np.ones((m - 1, n, 1))], 2).astype(F)
    p = Part()
    p.sheet(P, "paint", col, None, True, False, True, flip=True)
    p.ball((*q[-1], zc[-1]), .05, "paint", DEEP, 10, 6)
    # fins along his back, big in the middle
    for x in np.arange(.045, .97, .030):
        i = int(x * (m - 1))
        size = .16 + .52 * r[i] ** .9
        c, f = np.array([*q[i], zc[i] + r[i] - .06]), np.array([*d[i], 0])
        o = np.array([(-.55, 0), (.45, 0), (.62, .30), (.86, 1.0), (.10, .62), (-.35, .25)]) * size
        k = np.column_stack([c[0] + f[0] * o[:, 0], c[1] + f[1] * o[:, 0], c[2] + o[:, 1]])
        e = np.array([*side[i], 0]) * size * .13
        V = np.vstack([k + e * [[1]] * 1, k - e]) if False else np.vstack([k + e, k - e])
        V[3], V[9] = k[3], k[3]
        T = [(0, 1, 2), (0, 2, 4), (2, 3, 4), (0, 4, 5)]
        U = [tuple(6 + y for y in t_[::-1]) for t_ in T]
        S = [(a_, b_, b_ + 6) for a_, b_ in zip(range(6), [1, 2, 3, 4, 5, 0])] + [(a_, b_ + 6, a_ + 6) for a_, b_ in zip(range(6), [1, 2, 3, 4, 5, 0])]
        two = [t_[::-1] for t_ in T + U + S]
        p.add("paint", V, two, None, None, rgb(tone(FIN, .92 + .16 * ((int(x * 100) // 3) % 2))))
    # an arrow at the end of his tail
    i = m - 2
    f, e, c = np.array([*d[i], 0]), np.array([*side[i], 0]), np.array([*q[-1], .09])
    o = np.array([(-.10, 0), (-.18, .34), (.62, 0), (-.18, -.34)])
    V = np.vstack([[c + f * a_ + e * b_ + [0, 0, .05] for a_, b_ in o], [c + f * a_ + e * b_ - [0, 0, .05] for a_, b_ in o]])
    p.add("paint", V, [(0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7)] + [t_ for a_, b_ in ((0, 1), (1, 2), (2, 3), (3, 0)) for t_ in ((a_, b_, b_ + 4), (a_, b_ + 4, a_ + 4))], None, None, rgb(FIN))
    # a paw under his chin and one behind
    for x, dist, turn in ((.13, -.72, .5), (.21, -1.08, .1), (.60, -1.16, .3)):
        i = int(x * (m - 1))
        c = np.array([*(q[i] + side[i] * dist), 0])
        yaw = math.atan2(d[i][1], d[i][0]) + PI + turn
        g = Part()
        ell(g, (0, 0, .24), (.42, .27, .24), SKIN, "paint", 20, 12)
        ell(g, (-.42, 0, .42), (.40, .34, .40), SKIN, "paint", 20, 12)
        for k in (-1, 0, 1):
            ell(g, (.36, k * .19, .15), (.20, .115, .14), tone(SKIN, 1.08), "paint", 14, 9)
            g.lathe([(.055, 0), (.04, .07), (.004, .15)], "gloss", CLAW, 8)
            q2 = g.mats["gloss"].pop()
            A = roty(1.75)
            g.add("gloss", q2[0] @ A.T + [.52, k * .19, .12], q2[1], q2[2] @ A.T, None, CLAW)
        p.put(g, [c], yaw)
    # wings, folded over his flanks: three fingers with skin between them
    for s, x in ((1, .30), (-1, .33)):
        i = int(x * (m - 1))
        o = np.array([*(q[i] + side[i] * s * r[i] * .55), zc[i] + r[i] * .72])
        back, out = np.array([*d[i], 0]), np.array([*side[i], 0]) * s
        tips = [o + back * b + out * c_ + [0, 0, z] for b, c_, z in ((.35, .95, .75), (1.7, 1.05, .15), (2.5, .72, -.35), (2.9, .15, -.42))]
        root = o + back * .1
        wrist = o + back * .25 + out * .55 + [0, 0, .85]
        p.sweep(curve([root - [0, 0, .2], (root + wrist) / 2 + [0, 0, .15], wrist], 12), circle(0, 0, .11, 10), "paint", DEEP, scale=np.linspace(1.3, .8, 13))
        for tp in tips[1:]:
            mid = (wrist + tp) / 2 + [0, 0, .34] + out * .12
            p.sweep(curve([wrist, mid, tp], 12), circle(0, 0, .055, 8), "paint", DEEP, scale=np.linspace(1.2, .4, 13))
        p.ball(wrist, .14, "paint", DEEP, 12, 8)
        p.cyl(wrist, wrist + [0, 0, .28] + out * .1, .06, "gloss", CLAW, 8, r2=.01)
        fan = [root + back * .2] + tips[1:][::-1]
        lines = [np.array(curve([wrist, (wrist + tp) / 2 + [0, 0, .34] + out * .12, tp], 12)) for tp in tips[1:]]
        lines.append(np.array(curve([wrist, (root + wrist) / 2 + [0, 0, .1] + back * .5, root + back * 1.3 - [0, 0, .05]], 12)))
        for A, B_ in zip(lines[:-1], lines[1:]):
            g = np.stack([A + (B_ - A) * t_ - np.array([0, 0, 1.0]) * (.22 * math.sin(PI * t_)) * np.linspace(0, 1, len(A))[:, None] for t_ in np.linspace(0, 1, 7)])
            p.sheet(g, "paint", tone(FIN, 1.0), None, True, two=True)
    return p


def meta(blobs, res=.055):
    """Soft blobs that flow together: (x, y, z, rx, ry, rz)."""
    mb = bpy.data.metaballs.new("m")
    mb.resolution = mb.render_resolution = res
    mb.threshold = .35
    ob = bpy.data.objects.new("m", mb)
    bpy.context.scene.collection.objects.link(ob)
    for x, y, z, rx, ry, rz in blobs:
        e = mb.elements.new(type="ELLIPSOID")
        k = max(rx, ry, rz)
        e.co = (x, y, z)
        e.radius = k * 1.45
        e.size_x, e.size_y, e.size_z = rx / k, ry / k, rz / k
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    me.calc_loop_triangles()
    P = np.array([v.co[:] for v in me.vertices])
    T = np.array([t_.vertices[:] for t_ in me.loop_triangles])
    bpy.data.objects.remove(ob)
    c = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    if (np.einsum("ij,ij->i", c, P[T[:, 0]] - P.mean(0))).sum() < 0:
        T = T[:, ::-1]
    return P, T


EYE = (.92, .40, .50)                       # where his eyes are (and at -y), how big: IslandPlekCastle.cpp knows it too
EYER = .235


def kop():
    """His head, the neck in the origin, his nose towards +x."""
    p = Part()
    P, T = meta([(.55, 0, .30, .62, .56, .50), (.10, 0, .12, .55, .46, .42), (-.35, 0, .0, .5, .44, .42), (1.20, 0, .16, .52, .42, .32), (1.62, 0, .16, .38, .40, .30), (1.80, .17, .28, .17, .15, .15), (1.80, -.17, .28, .17, .15, .15),
                 (.55, .40, .12, .34, .24, .26), (.55, -.40, .12, .34, .24, .26), (.90, .40, .66, .32, .20, .16), (.90, -.40, .66, .32, .20, .16), (1.15, 0, -.12, .60, .38, .20)])
    c = P[T].mean(1)
    n = unit(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]))
    low = c[:, 2] < np.interp(c[:, 0], [-.6, .4, 1.0, 2.0], [-.16, -.14, -.06, .03])
    dots = np.sin(c[:, 0] * 19) * np.sin(c[:, 1] * 19 + 1) * np.sin(c[:, 2] * 19 + 2)
    top = np.clip((c[:, 2] - .3) * 1.4, 0, 1)[:, None]
    col = rgb(SKIN)[None, :3] * (1 - .5 * top) + rgb(DEEP)[None, :3] * .5 * top
    col = np.where((dots > .28)[:, None] & (c[:, 2] > .35)[:, None], rgb("#8fd67c")[None, :3], col)
    cheek = np.exp(-((c[:, 0] - .98) ** 2 + (np.abs(c[:, 1]) - .50) ** 2 * 1.3 + (c[:, 2] - .10) ** 2) / .022)[:, None]
    col = col * (1 - .7 * cheek) + rgb("#ff9aa8")[None, :3] * .7 * cheek
    col = np.where(low[:, None], rgb(BELLY)[None, :3], col)
    p.add("paint", P, T, vertex_normals(P, T)[T], None, np.column_stack([np.clip(col, 0, 1), np.ones(len(T))]).astype(F))
    # nostrils, a smile
    for s in (-1, 1):
        ell(p, (2.0, s * .19, .31), (.045, .055, .05), "#1d3a2a", "paint", 12, 8)
        x = np.linspace(0, 1, 15)
        line = np.column_stack([2.03 - 1.12 * x, s * (.10 + .42 * np.sin(x * 1.45) ** .8), .035 - .075 * np.sin(PI * x * .9) + .23 * np.clip(x - .72, 0, 1) ** 1.2])
        # lay it on the skin
        for k in range(len(line)):
            d = np.linalg.norm((P - line[k]) * [1, 1, 1.6], axis=1)
            line[k, 1] = P[d.argmin(), 1] * .7 + line[k, 1] * .3 if k > 2 else line[k, 1]
            near = P[np.argsort(d)[:6]].mean(0)
            line[k] = near
        line = np.array(curve(line[::2], 28))
        p.pipe(line, .022, "paint", "#1d5a3a", 7)
        # horns and ears
        h = curve([(.18, s * .28, .62), (-.05, s * .38, .98), (-.42, s * .42, 1.20), (-.80, s * .34, 1.24)], 18)
        p.sweep(h, circle(0, 0, .125, 14), "gloss", CLAW, scale=np.linspace(1, .10, len(h)))
        for k in (3, 6, 9):
            p.sweep(h[k:k + 2], circle(0, 0, .137, 14), "gloss", "#e8cf9a", scale=np.linspace(1, .10, len(h))[k:k + 2])
        fan = np.array([(.10, s * .52, .30), (-.28, s * .92, .62), (-.38, s * .98, .30), (-.52, s * .86, .04), (.02, s * .50, .02)])
        T2 = [(0, 1, 2), (0, 2, 3), (0, 3, 4)]
        p.add("paint", fan, T2, None, None, rgb(FIN))
        p.add("paint", fan, [t_[::-1] for t_ in T2], None, None, rgb(FIN))
        for tip in fan[1:4]:
            p.cyl(fan[0], tip, .035, "paint", DEEP, 7, r2=.012)
    for k, x in enumerate((.42, .14, -.14, -.40)):
        z = .80 - .1 * k - .06 * k * k * .4
        size = .30 - .03 * k
        for s in (1, -1):
            V = [(x + .16 * size * 3, s * .045, z - .08), (x - .16 * size * 3, s * .045, z - .10), (x - .28, 0, z + size)]
            p.add("paint", V, [(0, 1, 2)] if s < 0 else [(0, 2, 1)], None, None, rgb(FIN))
    return p


def oog():
    """An eye that looks along +x: gold, with a big round pupil and a star of light in it."""
    p = Part()
    p.ball((0, 0, 0), EYER, "gloss", "#fff6d0", 28, 18)
    ell(p, (.052, 0, 0), (EYER * .82, EYER * .78, EYER * .78), "#ffb21c", "gloss", 26, 16)
    ell(p, (.082, 0, 0), (EYER * .70, EYER * .40, EYER * .60), "#14110c", "gloss", 22, 14)
    ell(p, (.235, .045, .075), (.02, .035, .035), rgb("#ffffff", .8), "glowpaint", 10, 7)
    ell(p, (.236, -.04, -.05), (.014, .018, .018), rgb("#ffffff", .8), "glowpaint", 8, 6)
    return p


def lid():
    """The eyelid: a cap that covers the front of the eye. Turned up round y it is gone under his brow."""
    p = Part()
    r = EYER + .025
    a, b = np.linspace(-PI / 2, PI / 2, 25), np.linspace(-PI * .42, PI * .5, 17)
    A, B_ = np.meshgrid(a, b, indexing="ij")
    for q, flip in ((r, False), (r - .015, True)):
        P = np.stack([q * np.cos(B_) * np.cos(A), q * np.cos(B_) * np.sin(A), q * np.sin(B_)], 2)
        p.sheet(P, "paint", tone(SKIN, 1.06) if not flip else DEEP, None, True, flip=flip)
    low = [(r * math.cos(-PI * .42) * math.cos(x), r * math.cos(-PI * .42) * math.sin(x), r * math.sin(-PI * .42)) for x in a]
    p.pipe(low, .022, "paint", DEEP, 7)
    return p


def rookring():
    """A ring of smoke, one metre across, round the x axis."""
    p = Part()
    n, m = 40, 16
    u, v = np.arange(n + 1) / n * 2 * PI, np.arange(m + 1) / m * 2 * PI
    U, V = np.meshgrid(u, v, indexing="ij")
    r = .13 * (1 + .16 * np.sin(U * 7) + .08 * np.sin(U * 13 + 1))
    P = np.stack([r * np.sin(V), (.5 + r * np.cos(V)) * np.cos(U), (.5 + r * np.cos(V)) * np.sin(U)], 2)
    p.sheet(P, "rook", WHITE, np.stack([U / (2 * PI) * 4, V / (2 * PI)], 2), True, flip=False)
    return p


LOOSE = ("KDraak", "KDraakKop", "KDraakLid", "KRook")


def alle(parts):
    for name, f in dict(KDraak=lijf, KDraakKop=kop, KDraakOog=oog, KDraakLid=lid, KRook=rookring).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = sys.argv[sys.argv.index("--foto") + 1]
        obs = export(parts, False, LOOSE)
        obs["KRook"].hide_render = True
        yaw = math.radians(165)
        M = Matrix.Translation((-4.75, -1.15, .78)) @ Matrix.Rotation(-yaw, 4, "Z")
        obs["KDraakKop"].matrix_world = M
        for s in (-1, 1):
            for n in ("KDraakOog", "KDraakLid"):
                o = obs[n] if s > 0 else obs[n].copy()
                if s < 0:
                    bpy.context.scene.collection.objects.link(o)
                E = M @ Matrix.Translation((EYE[0], -s * EYE[1], EYE[2])) @ Matrix.Rotation(-s * math.radians(28), 4, "Z")
                if n == "KDraakLid" and "--wakker" in sys.argv:
                    E = E @ Matrix.Rotation(math.radians(-95), 4, "Y")
                o.matrix_world = E
        stage(0)
        shoot(Path(out) / "draak1.png", (-10.5, 4.2, 2.2), (-3.5, .8, .9), 34, (1000, 640), 12)
        shoot(Path(out) / "draak2.png", (-8, -7, 6), (0, 0, .6), 30, (1000, 640), 12)
    else:
        export(parts, True, LOOSE)
