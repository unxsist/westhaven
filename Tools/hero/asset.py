"""One drawable part: pieces of skin and sculpt put together, unwrapped, painted, weighted and written as a .glb with its textures."""
import json
import math
import os
import struct
import time

import bpy
import numpy as np

import geo
import paint
import studio
from rig import NB, top4


def log(*a):
    print("HERO", *a, flush=True)


class Asset:
    def __init__(self, name, rig, size=2048, shade=None):
        self.name, self.rig, self.size = name, rig, size
        self.pieces = []
        self.shade = shade
        self.strands = None      # the hairs (strands.py): their own slot
        self.dye = None          # four tints: what is added from now on is dyed for good (people of the story); None leaves one open; dict(skin=0, tints=…) for a head

    def skin(self, V, faces, W, mat, uv=None, density=1.0, N=None, flag=0.0, glass=False):
        """A piece with its own mesh (faces, hands, eyes, lenses). faces: (n, 3|4) or (counts, flat); uv per face corner (its own unwrap), or None."""
        if isinstance(faces, tuple):
            counts, flat = (np.asarray(x, int) for x in faces)
        else:
            faces = np.asarray(faces)
            counts, flat = np.full(len(faces), faces.shape[1]), faces.ravel()
        st = np.concatenate([[0], np.cumsum(counts)[:-1]])
        corner = []
        for k in range(1, counts.max() - 1):
            s = st[counts >= k + 2]
            corner.append(np.stack([s, s + k, s + k + 1], 1))
        corner = np.concatenate(corner)
        tri = flat[corner]
        if uv is not None:
            uv = np.asarray(uv, float).reshape(-1, 2)[corner]
        self.pieces.append(dict(V=np.asarray(V, float), tri=tri, uv=uv, W=W, mat=mat, density=density, N=N, flag=flag, glass=glass, field=None, dye=self.dye))
        return self.pieces[-1]

    def sculpt(self, field, voxel, tris, density=1.0, weights=None, flag=0.0, snap=0.0, keep=0.004, symmetry=False):
        """A piece cut from a distance field."""
        t0 = time.time()
        D, lo = field.grid(voxel, band=voxel * 4)
        V, tri = geo.to_mesh(D, lo, voxel)
        del D
        V, tri = geo.keep_big(V, tri, keep)
        n0 = len(tri)
        V, tri = geo.decimate(V, tri, tris, symmetry=symmetry)
        # the sculpt's own normals, finer than the triangles'
        N = geo.vertex_normals(V, tri)
        P = V.astype(np.float32)
        G = np.zeros((len(V), 3), np.float32)
        for idx in geo.chunks(P):
            q = P[idx]
            for a in range(3):
                h = np.zeros(3, np.float32)
                h[a] = 0.003
                G[idx, a] = field.eval(q + h) - field.eval(q - h)
        l = np.linalg.norm(G, axis=1, keepdims=True)
        G = G / np.maximum(l, 1e-9)
        flip = np.einsum("ij,ij->i", G, N)
        if np.median(flip) < 0:
            tri = tri[:, ::-1]
            N = -N
            flip = -flip
        good = (l[:, 0] > 0.0015) & (flip > 0.35)
        N[good] = G[good]
        W = weights(V) if weights else field_weights(field, V, self.rig)
        log(f"{self.name}: sculpt {n0} -> {len(tri)} triangles, {time.time() - t0:.1f} s")
        self.pieces.append(dict(V=V, tri=tri, uv=None, W=W, mat=None, density=density, N=N, flag=flag, glass=False, field=field, dye=self.dye))
        return self.pieces[-1]

    # ------------------------------------------------------------ putting it together
    def build(self, margin=0.0026):
        t0 = time.time()
        main = [p for p in self.pieces if not p["glass"]]
        uvs = unwrap(main, margin)
        for p, u in zip(main, uvs):
            p["UV"] = u
        size = self.size
        img = {k: np.zeros((size, size, n), np.float32) for k, n in (("rgb", 3), ("orm", 3), ("mask", 4), ("nrm", 3))}
        cov = np.zeros((size, size), bool)
        V, tri, UV, N, W, flag, off = [], [], [], [], [], [], 0
        for p in main:
            V.append(p["V"])
            tri.append(p["tri"] + off)
            UV.append(p["UV"])
            N.append(p["N"] if p["N"] is not None else geo.vertex_normals(p["V"], p["tri"]))
            W.append(p["W"])
            flag.append(np.broadcast_to(np.asarray(p["flag"], float), (len(p["V"]),)))
            p["t0"] = sum(len(t) for t in tri[:-1])
            off += len(p["V"])
        V, tri, UV, N, W, flag = np.concatenate(V), np.concatenate(tri), np.concatenate(UV), np.concatenate(N), np.concatenate(W), np.concatenate(flag)
        T = tangents(V, tri, UV, N)
        r, c, t, b = paint.raster(UV, size)
        P = np.einsum("ij,ijk->ik", b, V[tri[t]]).astype(np.float32)
        Nt = np.einsum("ij,ijk->ik", b, N[tri[t]]).astype(np.float32)
        Nt /= np.maximum(np.linalg.norm(Nt, axis=1, keepdims=True), 1e-9)
        Tt = np.einsum("ij,ijk->ik", b, T[t][:, :, :3]).astype(np.float32)
        sgn = T[t][:, 0, 3].astype(np.float32)
        for p in main:
            i = np.flatnonzero((t >= p["t0"]) & (t < p["t0"] + len(p["tri"])))
            if not len(i):
                continue
            if p["field"] is not None:
                o = paint.paint_field(p["field"], P[i], Nt[i], self.shade)
            else:
                o = paint.paint_skin(p["mat"], P[i], Nt[i], self.shade) if not getattr(p["mat"], "wants_uv", False) else \
                    paint.paint_skin(p["mat"].at(p, t[i] - p["t0"], b[i]), P[i], Nt[i], self.shade)
            if p.get("dye") is not None:
                # dyed for good, except the skin (the material must know where it is: it lets light in) and what is left open (None)
                d, sk = (p["dye"]["tints"], p["dye"]["skin"]) if isinstance(p["dye"], dict) else (p["dye"], 3)
                shut = np.array([i != sk and x is not None for i, x in enumerate(d)], np.float32)
                was = o["mask"].copy()
                o["rgb"] = paint.compose(o["rgb"], was * shut, [x if x is not None else (.5, .5, .5) for x in d]).astype(np.float32)
                o["mask"] = was * (1 - shut)
                if sk != 3:
                    o["mask"] = np.stack([np.zeros(len(was)), np.zeros(len(was)), np.zeros(len(was)), was[:, sk]], 1).astype(was.dtype)
            n = o["nrm"]
            tt = Tt[i] - Nt[i] * np.einsum("ij,ij->i", Tt[i], Nt[i])[:, None]
            tt /= np.maximum(np.linalg.norm(tt, axis=1, keepdims=True), 1e-9)
            bb = np.cross(Nt[i], tt) * sgn[i][:, None]
            ts = np.stack([np.einsum("ij,ij->i", n, tt), np.einsum("ij,ij->i", n, bb), np.maximum(np.einsum("ij,ij->i", n, Nt[i]), 0.05)], 1)
            ts /= np.linalg.norm(ts, axis=1, keepdims=True)
            rr, cc = r[i], c[i]
            img["nrm"][rr, cc] = ts * 0.5 + 0.5
            img["rgb"][rr, cc] = o["rgb"]
            img["mask"][rr, cc] = o["mask"]
            img["orm"][rr, cc] = np.stack([0.25 + 0.75 * o["ao"], o["rough"], o["metal"]], 1)
            cov[rr, cc] = True
        for k in img:
            img[k] = paint.bleed(img[k], cov)
        self.img = img
        self.cover = float(cov.mean())
        self.mesh = dict(V=V, tri=tri, UV=UV, N=N, T=T, W=W, flag=flag)
        g = [p for p in self.pieces if p["glass"]]
        self.glass = None
        if g:
            off, vv, tt, nn, ww = 0, [], [], [], []
            for p in g:
                vv.append(p["V"])
                tt.append(p["tri"] + off)
                nn.append(p["N"] if p["N"] is not None else geo.vertex_normals(p["V"], p["tri"]))
                ww.append(p["W"])
                off += len(p["V"])
            self.glass = dict(V=np.concatenate(vv), tri=np.concatenate(tt), N=np.concatenate(nn), W=np.concatenate(ww))
        log(f"{self.name}: {len(tri)} triangles, {len(V)} vertices, texture cover {self.cover:.2f}, {time.time() - t0:.1f} s")
        return self

    def tris(self):
        return len(self.mesh["tri"]) + (len(self.glass["tri"]) if self.glass else 0)

    # ------------------------------------------------------------ files
    def write(self, folder, lods=(0.45, 0.16), info=None):
        os.makedirs(folder, exist_ok=True)
        f = lambda s: os.path.join(folder, self.name + s)  # noqa: E731
        save_image(f("_col.jpg"), paint.srgb(self.img["rgb"]), q=94)
        save_image(f("_orm.jpg"), self.img["orm"], q=93)
        save_image(f("_nrm.png"), self.img["nrm"])
        mask = self.img["mask"]
        h = self.size // 2
        save_image(f("_mask.png"), mask.reshape(h, 2, h, 2, 4).mean((1, 3)))
        m = self.mesh
        meshes = [(m, self.glass)]
        write_glb(f(".glb"), m, self.glass, self.strands)
        L = []
        for i, k in enumerate(lods, 1):
            d = lod(m, int(len(m["tri"]) * k))
            gl = lod(self.glass, int(len(self.glass["tri"]) * max(k, 0.3)), True) if self.glass else None
            st = None
            if self.strands and i == 1:
                import strands
                st = strands.lighter(self.strands, 0.45, 1.45)
            write_glb(f(f"_lod{i}.glb"), d, gl, st)
            L.append(dict(mesh=self.name + f"_lod{i}.glb", tris=len(d["tri"])))
        lo, hi = m["V"].min(0), m["V"].max(0)
        side = dict(name=self.name, tris=self.tris(), verts=len(m["V"]), size=self.size, glass=bool(self.glass), strands=0 if self.strands is None else len(self.strands["tri"]), lods=L, rest=dict(min=lo.round(4).tolist(), max=hi.round(4).tolist()))
        side.update(info or {})
        with open(f(".json"), "w") as fh:
            json.dump(side, fh, indent=1)
        # what the proof pictures and the bounds need: the mesh as arrays
        np.savez_compressed(os.path.join(work(folder), self.name + "_mesh.npz"), V=m["V"].astype(np.float32), tri=m["tri"], UV=m["UV"].astype(np.float32), N=m["N"].astype(np.float32),
                            W=top4(m["W"])[2].astype(np.float32), flag=m["flag"].astype(np.float32),
                            **({} if not self.glass else dict(gV=self.glass["V"].astype(np.float32), gtri=self.glass["tri"], gN=self.glass["N"].astype(np.float32), gW=self.glass["W"].astype(np.float32))))
        del meshes
        return side


def work(folder):
    """What only the proof pictures and the table need lives apart: this folder may be thrown away after a build."""
    w = os.path.join(folder, "work")
    os.makedirs(w, exist_ok=True)
    return w


def field_weights(field, V, rig):
    """Every vertex follows its part: the rig's own weights, one bone, or a function."""
    W = rig.weights(V)
    own = np.zeros(len(V), np.int32)
    P = V.astype(np.float32)
    for idx in geo.chunks(P):
        own[idx] = field.eval(P[idx], True)[1]
    from rig import BI
    for pi in np.unique(own):
        w = field.parts[pi]["W"]
        if w is None:
            continue
        i = np.flatnonzero(own == pi)
        W[i] = 0
        if isinstance(w, str):
            W[i, BI[w]] = 1
        else:
            r = w(V[i])
            if isinstance(r, dict):
                for b, v in r.items():
                    W[i, BI[b]] += v
            else:
                W[i] = r
    return W / np.maximum(W.sum(1, keepdims=True), 1e-9)


def unwrap(pieces, margin):
    """One layout for all pieces: each piece keeps its own unwrap or gets a smart one, all at the same scale times its density."""
    obs = []
    for k, p in enumerate(pieces):
        ob = studio.mesh(f"_u{k}", p["V"], p["tri"])
        l = ob.data.uv_layers.new(name="uv")
        if p["uv"] is not None:
            l.data.foreach_set("uv", p["uv"].astype(np.float32).ravel())
        else:
            bpy.context.view_layer.objects.active = ob
            for o in bpy.context.selected_objects:
                o.select_set(False)
            ob.select_set(True)
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT")
            bpy.ops.uv.smart_project(angle_limit=math.radians(74), island_margin=0.0, area_weight=0.3, correct_aspect=False, scale_to_bounds=False)
            bpy.ops.object.mode_set(mode="OBJECT")
        obs.append(ob)
    out = []
    for p, ob in zip(pieces, obs):
        uv = np.empty(len(p["tri"]) * 6, np.float32)
        ob.data.uv_layers["uv"].data.foreach_get("uv", uv)
        uv = uv.reshape(-1, 3, 2).astype(float)
        a3 = 0.5 * np.linalg.norm(np.cross(p["V"][p["tri"][:, 1]] - p["V"][p["tri"][:, 0]], p["V"][p["tri"][:, 2]] - p["V"][p["tri"][:, 0]]), axis=1)
        e1, e2 = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]
        au = 0.5 * np.abs(e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0])
        s = math.sqrt(a3.sum() / max(au.sum(), 1e-12)) * p["density"]
        uv = uv * s
        ob.data.uv_layers["uv"].data.foreach_set("uv", uv.astype(np.float32).ravel())
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for ob in obs:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    if len(obs) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, margin_method="FRACTION", margin=margin, shape_method="AABB" if len(ob.data.polygons) > 60000 else "CONCAVE")
    bpy.ops.object.mode_set(mode="OBJECT")
    uv = np.empty(len(ob.data.loops) * 2, np.float32)
    ob.data.uv_layers["uv"].data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 3, 2)
    k = 0
    for p in pieces:
        out.append(uv[k:k + len(p["tri"])].astype(float))
        k += len(p["tri"])
    me = ob.data
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.meshes.remove(me)
    return out


def tangents(V, tri, UV, N):
    """MikkTSpace tangents per triangle corner (n, 3, 4), from Blender."""
    ob = studio.mesh("_t", V, tri)
    me = ob.data
    l = me.uv_layers.new(name="uv")
    l.data.foreach_set("uv", UV.astype(np.float32).ravel())
    me.normals_split_custom_set_from_vertices([tuple(x) for x in N.tolist()])
    me.calc_tangents(uvmap="uv")
    t = np.empty(len(me.loops) * 3, np.float32)
    s = np.empty(len(me.loops), np.float32)
    me.loops.foreach_get("tangent", t)
    me.loops.foreach_get("bitangent_sign", s)
    me.free_tangents()
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.meshes.remove(me)
    return np.concatenate([t.reshape(-1, 3), s[:, None]], 1).reshape(-1, 3, 4)


def lod(m, target, glass=False):
    """A lighter copy: decimated, with the weights and the place in the texture of the full mesh."""
    from mathutils.kdtree import KDTree
    ob = studio.mesh("_l", m["V"], m["tri"])
    me = ob.data
    l = me.uv_layers.new(name="uv")
    if not glass:
        l.data.foreach_set("uv", m["UV"].astype(np.float32).ravel())
    bpy.context.view_layer.objects.active = ob
    d = ob.modifiers.new("d", "DECIMATE")
    d.ratio = min(1.0, target / len(m["tri"]))
    d.use_collapse_triangulate = True
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier="d")
    me = ob.data
    V = np.empty(len(me.vertices) * 3, np.float32)
    me.vertices.foreach_get("co", V)
    V = V.reshape(-1, 3).astype(float)
    me.calc_loop_triangles()
    tri = np.array([t.vertices[:] for t in me.loop_triangles], np.int32).reshape(-1, 3)
    lo = np.array([t.loops[:] for t in me.loop_triangles], np.int32).reshape(-1, 3)
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers["uv"].data.foreach_get("uv", uv)
    UV = uv.reshape(-1, 2)[lo].astype(float)
    kd = KDTree(len(m["V"]))
    for i, v in enumerate(m["V"]):
        kd.insert(v, i)
    kd.balance()
    near = np.array([kd.find(v)[1] for v in V], int)
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.meshes.remove(me)
    out = dict(V=V, tri=tri, N=m["N"][near], W=m["W"][near])
    if not glass:
        out.update(UV=UV, flag=m["flag"][near], T=tangents(V, tri, UV, m["N"][near]))
    return out


def save_image(path, a, q=95):
    """a: (rows, cols, 3|4) 0..1, top row first, written as it is (no colour management)."""
    h, w, n = a.shape
    im = bpy.data.images.new("_s", w, h, alpha=n == 4, float_buffer=False, is_data=True)
    px = np.ones((h, w, 4), np.float32)
    px[..., :n] = np.clip(a[::-1], 0, 1)
    im.alpha_mode = "CHANNEL_PACKED"
    im.pixels.foreach_set(px.ravel())
    im.filepath_raw = path
    im.file_format = "JPEG" if path.endswith(".jpg") else "PNG"
    if path.endswith(".jpg"):
        im.save(quality=q)
    else:
        im.save()
    bpy.data.images.remove(im)


def prim(m, glass=False):
    """Vertices split where the texture or the tangent changes: the streams of one glTF primitive."""
    tri = m["tri"]
    vi = tri.ravel()
    if glass or "UV" not in m:
        UV = np.zeros((len(vi), 2))
        T = None
    else:
        UV = m["UV"].reshape(-1, 2)
        T = m["T"].reshape(-1, 4)
    key = np.concatenate([vi[:, None].astype(np.int64), np.round(UV * 65536).astype(np.int64), ((T[:, 3] > 0).astype(np.int64)[:, None] if T is not None else np.zeros((len(vi), 1), np.int64))], 1)
    _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
    inv = inv.ravel()
    v = vi[first]
    i4, w4, _ = top4(m["W"][v])
    pk = (i4 + np.minimum(w4, 0.999)).astype(np.float32)
    out = dict(POSITION=m["V"][v].astype(np.float32), NORMAL=m["N"][v].astype(np.float32), idx=inv.reshape(-1, 3).astype(np.uint32),
               TEXCOORD_0=np.stack([UV[first][:, 0], 1 - UV[first][:, 1]], 1).astype(np.float32), TEXCOORD_1=pk[:, :2], TEXCOORD_2=pk[:, 2:],
               TEXCOORD_3=np.stack([m["flag"][v] if "flag" in m else np.zeros(len(v)), np.zeros(len(v))], 1).astype(np.float32))
    if T is not None:
        t = np.zeros((len(v), 4))
        np.add.at(t, inv, T)
        t[:, :3] /= np.maximum(np.linalg.norm(t[:, :3], axis=1, keepdims=True), 1e-9)
        t[:, 3] = np.where(t[:, 3] >= 0, 1, -1)
        out["TANGENT"] = t.astype(np.float32)
    return out


def write_glb(path, m, glass=None, strands=None):
    """A plain glTF 2.0 file (metres, y up): slot 0 the part, then its glass, then its hairs (TEXCOORD_3.y: a number per card). TEXCOORD_1 and 2 hold four bones: index + weight; TEXCOORD_3.x marks hair."""
    buf = bytearray()
    views, acc = [], []

    def put(a, target, kind, minmax=False):
        while len(buf) % 4:
            buf.append(0)
        views.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes, target=target))
        buf.extend(a.tobytes())
        d = dict(bufferView=len(views) - 1, componentType=5125 if a.dtype == np.uint32 else 5126, count=a.size if kind == "SCALAR" else len(a), type=kind)
        if minmax:
            d["min"], d["max"] = a.min(0).tolist(), a.max(0).tolist()
        acc.append(d)
        return len(acc) - 1

    def yup(a):
        b = a.copy()
        b[:, 1], b[:, 2] = a[:, 2], -a[:, 1]
        return b
    prims = []
    for k, x in enumerate([m] + ([glass] if glass is not None else [])):
        s = prim(x, k == 1)
        at = {"POSITION": put(yup(s["POSITION"]), 34962, "VEC3", True), "NORMAL": put(yup(s["NORMAL"]), 34962, "VEC3")}
        if "TANGENT" in s:
            at["TANGENT"] = put(yup(s["TANGENT"]), 34962, "VEC4")
        for i in range(4):
            at[f"TEXCOORD_{i}"] = put(s[f"TEXCOORD_{i}"], 34962, "VEC2")
        prims.append(dict(attributes=at, indices=put(s["idx"].ravel(), 34963, "SCALAR"), material=k))
    names = [dict(name="skin")] + ([dict(name="glass")] if glass is not None else [])
    if strands is not None:
        k = strands
        i4, w4, _ = top4(k["W"])
        pk = (i4 + np.minimum(w4, 0.999)).astype(np.float32)
        T = np.concatenate([yup(k["T"].astype(np.float32)), np.ones((len(k["T"]), 1), np.float32)], 1)
        at = {"POSITION": put(yup(k["V"].astype(np.float32)), 34962, "VEC3", True), "NORMAL": put(yup(k["N"].astype(np.float32)), 34962, "VEC3"), "TANGENT": put(T, 34962, "VEC4"),
              "TEXCOORD_0": put(k["UV"].astype(np.float32), 34962, "VEC2"), "TEXCOORD_1": put(pk[:, :2].copy(), 34962, "VEC2"), "TEXCOORD_2": put(pk[:, 2:].copy(), 34962, "VEC2"),
              "TEXCOORD_3": put(np.stack([k["flag"], k["rnd"]], 1).astype(np.float32), 34962, "VEC2")}
        prims.append(dict(attributes=at, indices=put(k["tri"].astype(np.uint32).ravel(), 34963, "SCALAR"), material=len(names)))
        names.append(dict(name="strand"))
    name = os.path.splitext(os.path.basename(path))[0]
    g = dict(asset=dict(version="2.0", generator="Westhaven Tools/hero"), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0, name=name)], meshes=[dict(name=name, primitives=prims)],
             materials=names, buffers=[dict(byteLength=len(buf))], bufferViews=views, accessors=acc)
    js = json.dumps(g, separators=(",", ":")).encode()
    js += b" " * (-len(js) % 4)
    buf += b"\0" * (-len(buf) % 4)
    with open(path, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(buf)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(buf), 0x004E4942) + bytes(buf))
