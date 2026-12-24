"""Surfaces that fight for the same place: two faces of one model in (nearly) the same plane, looking the same way, overlapping, and to be seen from outside.
The card cannot choose between them, so the picture shows jagged pieces of both that change when he moves.
  blender -b --factory-startup --python Tools/keur/vecht.py -- <out.txt> <part i> <of n> <folder with fbx> ...
A line per model: name, square metres that fight closer than 2 mm, than 8 mm, than 25 mm, and the worst places (metres, gap, materials)."""
import sys, time
from pathlib import Path
import bpy, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
out, part, of, *folders = sys.argv[sys.argv.index("--")+1:]; part = int(part); of = int(of)
files = sorted((f for d in folders for f in Path(d).rglob("*.fbx")), key=lambda f: -f.stat().st_size)[part::of]
rng = np.random.default_rng(7)
STEPS = (.002, .008, .025)

def check(f):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(f))
    V, T, M, C, names = [], [], [], [], []; base = 0
    for o in bpy.context.scene.objects:
        if o.type != "MESH" or o.name.startswith(("UCX", "UBX", "UCP", "USP")): continue
        me = o.data; me.calc_loop_triangles(); n = len(me.vertices); v = np.empty(n*3); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3)
        m = np.array(o.matrix_world); v = v@m[:3, :3].T+m[:3, 3]
        t = np.empty(len(me.loop_triangles)*3, np.int64); me.loop_triangles.foreach_get("vertices", t); t = t.reshape(-1, 3)
        k = np.empty(len(t), np.int64); me.loop_triangles.foreach_get("material_index", k)
        l = np.empty(len(t)*3, np.int64); me.loop_triangles.foreach_get("loops", l)
        col = np.full((len(t), 3), .5)
        if me.color_attributes:
            a = me.color_attributes[0]; c = np.empty(len(a.data)*4); a.data.foreach_get("color", c); c = c.reshape(-1, 4)[:, :3]
            col = c[l if a.domain == "CORNER" else t.reshape(-1)].reshape(-1, 3, 3).mean(1)
        own = [(s.material.name if s.material else "?") for s in o.material_slots] or ["?"]
        at = len(names); names += own; V.append(v); T.append(t+base); M.append(np.minimum(k, len(own)-1)+at); C.append(col); base += n
    if not V: return None
    V = np.concatenate(V); T = np.concatenate(T); M = np.concatenate(M); C = np.concatenate(C); names = [x.split(".")[0] for x in names]
    P = V[T]; N = np.cross(P[:, 1]-P[:, 0], P[:, 2]-P[:, 0]); A = np.linalg.norm(N, axis=1)/2
    big = A > .02
    if big.sum() < 2: return None
    I = np.where(big)[0]; N = N[I]/(2*A[I, None]); D = np.einsum("ij,ij->i", N, P[I, 0]); order = np.argsort(D); I, N, D = I[order], N[order], D[order]
    tree = None; found = []
    # by direction, so that only faces that look the same way meet
    key = np.round(N*40).astype(np.int64); _, g = np.unique(key, axis=0, return_inverse=True); g = g.reshape(-1)
    for h in np.unique(g):
        J = np.where(g == h)[0]
        if len(J) < 2: continue
        n0 = N[J].mean(0); n0 /= np.linalg.norm(n0); u = np.cross(n0, [0, 0, 1.] if abs(n0[2]) < .9 else [1., 0, 0]); u /= np.linalg.norm(u); w = np.cross(n0, u)
        Q = np.stack([P[I[J]]@u, P[I[J]]@w], -1); d = D[J]; lo = Q.min(1); hi = Q.max(1)
        for a in range(len(J)):
            end = np.searchsorted(d, d[a]+STEPS[-1], "right")
            if end-a < 2: continue
            B = np.arange(a+1, end); B = B[(lo[B] < hi[a]-.01).all(1) & (hi[B] > lo[a]+.01).all(1)]
            if not len(B): continue
            ia = I[J[a]]; B = B[(M[I[J[B]]] != M[ia]) | (np.abs(C[I[J[B]]]-C[ia]).max(1) > .06)]
            for b in B:
                ib = I[J[b]]
                # points spread over the smaller of the two, those that lie in the other as well
                s, o = (a, b) if A[ia] < A[ib] else (b, a); k = int(np.clip(A[I[J[s]]]*40, 12, 160)); r = rng.random((k, 2)); fl = r.sum(1) > 1; r[fl] = 1-r[fl]
                q = Q[s, 0]+r[:, :1]*(Q[s, 1]-Q[s, 0])+r[:, 1:]*(Q[s, 2]-Q[s, 0]); e1 = Q[o, 1]-Q[o, 0]; e2 = Q[o, 2]-Q[o, 0]; det = e1[0]*e2[1]-e1[1]*e2[0]
                if abs(det) < 1e-9: continue
                z = q-Q[o, 0]; x = (z[:, 0]*e2[1]-z[:, 1]*e2[0])/det; y = (e1[0]*z[:, 1]-e1[1]*z[:, 0])/det; inside = (x > .002) & (y > .002) & (x+y < .998)
                if not inside.any(): continue
                p3 = P[I[J[s]], 0]+r[:, :1]*(P[I[J[s]], 1]-P[I[J[s]], 0])+r[:, 1:]*(P[I[J[s]], 2]-P[I[J[s]], 0]); p3 = p3[inside][:12]
                nn = N[J[a]]; gap = np.abs(p3@nn-D[J[o]] if o == a else p3@N[J[o]]-D[J[o]]).mean()
                if gap > STEPS[-1]: continue
                if tree is None: tree = BVHTree.FromPolygons([Vector(x) for x in V], [tuple(map(int, x)) for x in T], epsilon=0.)
                free = np.mean([tree.ray_cast(Vector(x+nn*(STEPS[-1]+.012)), Vector(nn), 1.2)[0] is None for x in p3])
                if free < .3: continue
                found.append((A[I[J[s]]]*inside.mean()*free, gap, *p3.mean(0), names[M[ia]], names[M[ib]], *nn))
    if not found: return (0, 0, 0, [])
    s = [sum(x[0] for x in found if x[1] < q) for q in STEPS]
    places = {}
    for x in found: q = (tuple(sorted(x[5:7])), tuple(np.round(x[7:10], 1)), round(x[1], 3)); y = places.setdefault(q, [0., x]); y[0] += x[0]
    return (*s, sorted(places.values(), key=lambda y: -y[0])[:6])

with open(out, "w") as log:
    for f in files:
        t = time.time()
        try: r = check(f)
        except Exception as e: log.write("FAILED %s %s: %s\n" % (f.stem, type(e).__name__, e)); log.flush(); continue
        if r and r[2] > .05: log.write("%-28s %-10s %7.2f %7.2f %7.2f  %s\n" % (f.stem, f.parent.name, *r[:3], "; ".join("%.2f m2 gap %.1f mm at %.1f %.1f %.1f towards %.0f %.0f %.0f (%s, %s)" % (y[0], y[1][1]*1000, *y[1][2:5], *y[1][7:10], *y[1][5:7]) for y in r[3]))); log.flush()
        if time.time()-t > 40: log.write("SLOW %s %.0f s\n" % (f.stem, time.time()-t)); log.flush()
    log.write("READY %d models\n" % len(files))
