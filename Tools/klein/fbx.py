"""In Blender: Mesh (Tools/house/kit.py) -> object, FBX with manifest, and a quick proof picture without a graphics card."""
import bpy, json, math
import numpy as np
from mathutils import Vector


def material(name, spec):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; b = t.nodes["Principled BSDF"]
    a = t.nodes.new("ShaderNodeVertexColor"); a.layer_name = "Col"; t.links.new(a.outputs["Color"], b.inputs["Base Color"])
    kind = spec.get("kind", "flat"); r = spec.get("rough", .5); b.inputs["Roughness"].default_value = r if isinstance(r, (int, float)) else .6; b.inputs["Metallic"].default_value = spec.get("metal", 0.) if kind != "pbr" else 0.
    if spec.get("coat"): b.inputs["Coat Weight"].default_value = 1.
    if kind == "glow": t.links.new(a.outputs["Color"], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 1.2
    if kind == "glass": b.inputs["Alpha"].default_value = .14; b.inputs["Roughness"].default_value = .05
    return m


def to_object(mesh, table):
    from kit import Mesh
    slots, P, I, N, U, C, MI, LS, base = [], [], [], [], [], [], [], [], 0
    for mat, (p, n, uv, c, a, q, t) in mesh.arrays().items():
        # Only whole triangles: Unreal's importer throws the whole model away for one face whose corners fell together (seen 23 December).
        q, t = np.asarray(q).reshape(-1, 4).astype(np.int64), np.asarray(t).reshape(-1, 3).astype(np.int64); t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]], t]); r = p[t].round(6)
        t = t[np.linalg.norm(np.cross(r[:, 1] - r[:, 0], r[:, 2] - r[:, 0]), axis=1) > 2e-11]
        for F in (t,):
            if len(F):
                f = F.reshape(-1); I.append(f + base); N.append(n[f]); U.append(uv[f]); C.append(c[f]); MI.append(np.full(len(F), len(slots))); LS.append(np.full(len(F), F.shape[1]))
        P.append(p); base += len(p); slots.append(mat)
    P, I, N, U, C, MI, LS = [np.concatenate(x) for x in (P, I, N, U, C, MI, LS)]
    uniq, inv = np.unique(P.round(6), axis=0, return_inverse=True); I = inv.reshape(-1)[I]
    me = bpy.data.meshes.new("SM_" + mesh.name)
    me.vertices.add(len(uniq)); me.vertices.foreach_set("co", uniq.astype(np.float32).ravel()); me.loops.add(len(I)); me.loops.foreach_set("vertex_index", I.astype(np.int32))
    me.polygons.add(len(LS)); st = np.concatenate([[0], np.cumsum(LS)[:-1]]).astype(np.int32)
    me.polygons.foreach_set("loop_start", st); me.polygons.foreach_set("material_index", MI.astype(np.int32)); me.polygons.foreach_set("use_smooth", np.ones(len(LS), bool))
    for s in slots: me.materials.append(material(s, table.get(s, {})))
    u = me.uv_layers.new(name="UVMap"); u.data.foreach_set("uv", U.astype(np.float32).ravel())
    ca = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER"); ca.data.foreach_set("color", np.concatenate([C, np.ones((len(C), 1))], 1).astype(np.float32).ravel())
    me.update(calc_edges=True)
    cn = me.attributes.new("custom_normal", "FLOAT_VECTOR", "CORNER"); cn.data.foreach_set("vector", N.astype(np.float32).ravel())
    ob = bpy.data.objects.new("SM_" + mesh.name, me); bpy.context.scene.collection.objects.link(ob); return ob


def write(models, out, whole):
    from mats import MATS
    bpy.ops.wm.read_factory_settings(use_empty=True); out.mkdir(parents=True, exist_ok=True); rows = {}
    for n, m in models.items():
        ob = to_object(m, MATS); bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        f = out / (ob.name + ".fbx"); f.unlink(missing_ok=True)
        bpy.ops.export_scene.fbx(filepath=str(f), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False, path_mode="STRIP", use_custom_props=False,
                                 mesh_smooth_type="OFF", use_tspace=False, colors_type="SRGB", use_mesh_modifiers=False)
        V = np.concatenate([v for d in m.parts.values() for v in d["P"]])
        rows[ob.name.replace("SM_Klein", "")] = dict(tris=m.tris(), box=[round(float(v), 4) for v in (*V.min(0), *V.max(0))], slots=[s.name for s in ob.data.materials])
        print("FBX %s %d tris %.2f MB" % (ob.name, m.tris(), f.stat().st_size / 1e6), flush=True); bpy.data.objects.remove(ob, do_unlink=True)
    man = out / "stats.json"; old = json.loads(man.read_text()) if man.exists() and not whole else {}; old.update(rows)
    man.unlink(missing_ok=True); man.write_text(json.dumps(old, indent=1, sort_keys=True), encoding="ascii")


def proof(placed, file, eye, aim, lens=50., size=(960, 640), samples=12, ground=0.):
    """placed: [(mesh, (x,y,z), yaw, scale)] in game coordinates (y to the south)."""
    from mats import MATS
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
    for m, at, yaw, s in placed:
        ob = to_object(m, MATS); ob.location = (at[0], -at[1], at[2]); ob.rotation_euler = (0, 0, -yaw); ob.scale = s if isinstance(s, tuple) else (s, s, s)
    if ground is not None:
        bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, ground)); g = bpy.data.materials.new("grond"); g.use_nodes = True; g.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (.45, .33, .20, 1); bpy.context.object.data.materials.append(g)
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.62, .74, .92, 1); w.node_tree.nodes["Background"].inputs[1].default_value = .8
    l = bpy.data.lights.new("zon", "SUN"); l.energy = 3.4; l.angle = .04; o = bpy.data.objects.new("zon", l); o.rotation_euler = (.75, .25, .6); sc.collection.objects.link(o)
    c = bpy.data.cameras.new("c"); c.lens = lens; c.clip_start = .002; o = bpy.data.objects.new("c", c); e, a = Vector((eye[0], -eye[1], eye[2])), Vector((aim[0], -aim[1], aim[2])); o.location = e; o.rotation_euler = (a - e).to_track_quat("-Z", "Y").to_euler(); sc.collection.objects.link(o); sc.camera = o
    sc.render.engine = "CYCLES"; sc.cycles.samples = samples; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = size; sc.view_settings.view_transform = "AgX"; sc.render.image_settings.file_format = "JPEG"; sc.render.filepath = str(file); bpy.ops.render.render(write_still=True)
