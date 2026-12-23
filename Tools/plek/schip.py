"""The pirate ship: Poly Haven's ship_pinnace (CC0), its bow towards +x, one and a quarter times as big, light sails; the flag, a wheel,
a bell and a chest full of gold are our own. usage: blender -b --factory-startup --disable-autoexec --python schip.py -- <folder with downloads>/mod
Also writes Art/Plek/Tex/T_PlekSchip<Part>_{D,N,M}.jpg (2K). Parts: SchipRomp (all that is fixed), SchipZeil (what the wind moves)."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from PIL import Image, ImageEnhance

SCALE, LIFT = 1.25, 3.0
NAMES = dict(aft="Achter", deck="Dek", details="Detail", hull="Romp", interior="Binnen", rigging="Tuig", sails="Zeil")


def beelden(down):
    out = ART / "Tex"
    for a, b in NAMES.items():
        for k, s in (("diff", "D"), ("nor_gl", "N"), ("arm", "M")):
            f = down / "ship_pinnace" / "textures" / ("ship_pinnace_%s_%s_4k.jpg" % (a, k))
            to = out / ("T_PlekSchip%s_%s.jpg" % (b, s))
            if to.exists():
                continue
            im = Image.open(f).convert("RGB")
            size = 1024 if a in ("interior",) or (a == "sails" and k != "diff") else 2048
            im = im.resize((size, size), Image.LANCZOS)
            if s == "N":                                    # OpenGL to DirectX: green upside down
                r, g, bl = im.split()
                im = Image.merge("RGB", (r, g.point(lambda v: 255 - v), bl))
            im.save(to, quality=92)
            print("TEX", to.name, flush=True)


def lees(ob, slot, col="#ffffff"):
    """A mesh of the downloaded file as a part of ours, in the game's axes."""
    me = ob.data
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    M = np.array(ob.matrix_world)
    V = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get("co", V)
    V = V.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]
    loops = np.empty(n * 3, int)
    me.loop_triangles.foreach_get("loops", loops)
    vi = np.empty(n * 3, int)
    me.loop_triangles.foreach_get("vertices", vi)
    N = np.empty(len(me.loops) * 3)
    me.corner_normals.foreach_get("vector", N)
    N = N.reshape(-1, 3) @ np.linalg.inv(M[:3, :3])
    U = np.empty(len(me.loops) * 2)
    me.uv_layers[0].uv.foreach_get("vector", U)
    U = U.reshape(-1, 2)
    turn = lambda P: np.column_stack([-P[:, 1], -P[:, 0], P[:, 2]])      # the bow (-y) to +x, mirrored into the game's axes
    P = turn(V) * SCALE + [0, 0, LIFT]
    T = vi.reshape(-1, 3)[:, ::-1]
    L = loops.reshape(-1, 3)[:, ::-1]
    p = Part()
    uv = U[L].copy()
    p.add(slot, P, T, unit(turn(N)[L.ravel()]).reshape(-1, 3, 3), uv, rgb(col))
    return p


GAT = (3.5, 5.9, -4.0, 7.5)                                 # where the plank comes over the side: x from, x to, y below, z above


def zaag(p):
    """Saws the way in out of the rail: what lies inside GAT goes, triangles on its edge are cut along it. Returns how many went."""
    x0, x1, y1, z0 = GAT
    away = 0

    def deel(poly, axis, at, sign):
        """The polygon in two along a plane: (the side where sign * (v - at) > 0, the rest)."""
        a, b = [], []
        for i in range(len(poly)):
            u, v = poly[i], poly[(i + 1) % len(poly)]
            du, dv = sign * (u[axis] - at), sign * (v[axis] - at)
            (a if du >= 0 else b).append(u)
            if (du >= 0) != (dv >= 0):
                w = u + (v - u) * (du / (du - dv))
                a.append(w)
                b.append(w)
        return a, b
    for m, l in p.mats.items():
        for k, (P, T, N, U, C) in enumerate(l):
            Q = P[T]
            hit = (Q[..., 0].max(1) > x0) & (Q[..., 0].min(1) < x1) & (Q[..., 1].min(1) < y1) & (Q[..., 2].max(1) > z0)
            if not hit.any():
                continue
            rows = np.concatenate([Q, N, U], 2)
            keep, cols = [], []
            for t in np.flatnonzero(hit):
                rest = list(rows[t])
                for axis, at, sign in ((2, z0, 1), (0, x0, 1), (0, x1, -1), (1, y1, -1)):
                    rest, out = deel(rest, axis, at, sign)
                    for i in range(1, len(out) - 1):
                        keep.append([out[0], out[i], out[i + 1]])
                        cols.append(C[t])
                    if len(rest) < 3:
                        break
                else:
                    away += 1
            A = np.concatenate([rows[~hit], np.array(keep).reshape(-1, 3, 8)])
            C = np.concatenate([C[~hit], np.array(cols).reshape((-1,) + C.shape[1:])])
            l[k] = [A[..., :3].reshape(-1, 3), np.arange(len(A) * 3).reshape(-1, 3), A[..., 3:6], A[..., 6:8], C]
    return away


if __name__ == "__main__":
    down = Path(sys.argv[sys.argv.index("--") + 1])
    beelden(down)
    bpy.ops.import_scene.gltf(filepath=str(down / "ship_pinnace" / "ship_pinnace.gltf"))
    parts = Parts()
    obs = {o.name.split("_")[-1]: o for o in bpy.context.scene.objects if o.type == "MESH"}
    for a, o in sorted(obs.items()):
        q = lees(o, "schip" + NAMES[a].lower())
        if a not in ("sails", "rigging"):
            print("GAT", a, zaag(q), flush=True)
        name = "SchipZeil" if a == "sails" else "SchipRomp"
        parts[name] = parts[name].merge(q) if name in parts else q
        P = np.concatenate([c[0] for l in q.mats.values() for c in l])
        print("LAY", a, P.min(0).round(2), P.max(0).round(2), flush=True)
    if "--meet" in sys.argv:
        # the height of the deck along the middle and at the sides, for the plan
        import mathutils
        from mathutils.bvhtree import BVHTree
        P, T = [], []
        for a in ("deck", "aft", "hull", "interior", "details"):
            q = lees(obs[a], "x")
            for l in q.mats.values():
                for c in l:
                    T.append(np.asarray(c[1]) + sum(len(x) for x in P))
                    P.append(c[0])
        tree = BVHTree.FromPolygons(np.vstack(P).tolist(), np.vstack(T).tolist())
        for x in np.arange(-24, 24.1, 1.5):
            row = []
            for y in (-5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5):
                h = tree.ray_cast(mathutils.Vector((x, y, 13.5)), mathutils.Vector((0, 0, -1)))
                row.append("%5.1f" % h[0].z if h[0] else "    -")
            print("DECK %6.1f " % x, " ".join(row), flush=True)
    else:
        export(parts, True, ("SchipRomp", "SchipZeil"))
