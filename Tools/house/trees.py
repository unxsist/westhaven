"""Two lighter versions of the jacaranda: a for the tree house, b for the patio. Run in Blender after minis.py."""
import bpy, json
from pathlib import Path
import numpy as np
OUT = Path(__file__).resolve().parents[2] / "Art" / "House"; props = json.loads((OUT / "props.json").read_text())["props"]; T = props["jacaranda_tree"]; z = np.load(OUT / "Props" / "jacaranda_tree.npz"); made = json.loads((OUT / "minis.json").read_text())
for name, part, grow, branch, trunk in (("jacaranda_a", .205, 1.95, 30000, 18000), ("jacaranda_b", .11, 2.6, 12000, 9000)):
    keep = {}
    for i, s in enumerate(T["slots"]):
        P, N, U = z["P%d" % i], z["N%d" % i], z["U%d" % i]
        if "leaves" in s:
            q = len(P) // 6; P, N, U = [x[:q * 6].reshape(q, 6, -1) for x in (P, N, U)]; pick = np.random.default_rng(3).random(q) < part; P, N, U = P[pick], N[pick], U[pick]; c = P.mean(1, keepdims=True); keep["P%d" % i], keep["N%d" % i], keep["U%d" % i] = [x.reshape(-1, x.shape[-1]).astype(np.float32) for x in ((P - c) * grow + c, N, U)]; continue
        key = np.round(P * 4000).astype(np.int64); _, f, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1, 3); ok = (inv[:, 0] != inv[:, 1]) & (inv[:, 1] != inv[:, 2]) & (inv[:, 0] != inv[:, 2]); inv = inv[ok]; uv = U.reshape(-1, 3, 2)[ok]
        lab = np.arange(inv.max() + 1)                                          # twigs that the leaves hide go first
        while True:
            lo = lab[inv].min(1); new = lab.copy(); np.minimum.at(new, inv.reshape(-1), np.repeat(lo, 3)); new = new[new]
            if (new == lab).all():
                break
            lab = new
        tri = lab[inv[:, 0]]; ids, back, num = np.unique(tri, return_inverse=True, return_counts=True); V = P[f]; far = np.zeros(len(ids)); e = np.linalg.norm(V[inv[:, 1]] - V[inv[:, 0]], axis=1) * np.linalg.norm(V[inv[:, 2]] - V[inv[:, 0]], axis=1); np.add.at(far, back, e); order = np.argsort(-far); keepn = np.cumsum(num[order]) <= 2.2 * (trunk if "trunk" in s else branch); keepn[0] = True; good = np.isin(back, order[keepn]); print(s, len(inv), "in", len(ids), "pieces, kept", int(good.sum())); inv, uv = inv[good], uv[good].reshape(-1, 2)
        bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new("m"); me.from_pydata(P[f].tolist(), [], inv.tolist()); me.uv_layers.new(name="U").data.foreach_set("uv", uv.astype(np.float32).ravel()); o = bpy.data.objects.new("m", me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
        m = o.modifiers.new("d", "DECIMATE"); m.ratio = min(1., (trunk if "trunk" in s else branch) / len(inv)); bpy.ops.object.modifier_apply(modifier="d"); me = o.data; me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool)); me.calc_loop_triangles()
        L = np.array([t.loops[:] for t in me.loop_triangles]).reshape(-1); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3); vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi); F = vi[L].reshape(-1, 3); lab = np.arange(len(me.vertices))
        for _ in range(400):                                                    # stumps of a few triangles look like thorns
            lo = lab[F].min(1); new = lab.copy(); np.minimum.at(new, F.reshape(-1), np.repeat(lo, 3)); new = new[new]
            if (new == lab).all():
                break
            lab = new
        _, b, c = np.unique(lab[F[:, 0]], return_inverse=True, return_counts=True); V3 = co[F]; e = np.linalg.norm(V3 - np.roll(V3, 1, 1), axis=2); wide = np.linalg.norm(np.cross(V3[:, 1] - V3[:, 0], V3[:, 2] - V3[:, 0]), axis=1) / np.maximum(1e-9, e.max(1)); ok = (c[b] >= 14) & ((wide < .055) | ("trunk" in s)); print("   thorns", int((~ok).sum()), "of", len(ok)); L = L.reshape(-1, 3)[ok].reshape(-1); nn = np.array([v.vector[:] for v in me.corner_normals]); uu = np.empty(len(me.loops) * 2); me.uv_layers["U"].data.foreach_get("uv", uu)
        keep["P%d" % i], keep["N%d" % i], keep["U%d" % i] = co[vi[L]].astype(np.float32), nn[L].astype(np.float32), uu.reshape(-1, 2)[L].astype(np.float32)
    np.savez_compressed(OUT / "Props" / (name + ".npz"), **keep); made[name] = dict(size=T["size"], slots=T["slots"]); print("TREE %s %d" % (name, sum(len(v) // 3 for k, v in keep.items() if k[0] == "P")), flush=True)
(OUT / "minis.json").write_text(json.dumps(made, indent=1, sort_keys=True), encoding="ascii")
