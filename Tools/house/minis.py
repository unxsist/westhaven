"""Small toys: every toy_* prop again with about 3000 triangles, for the shelves. Run in Blender after props.py:
blender -b -P minis.py   (reads and writes Art/House/Props)"""
import bpy, json
from pathlib import Path
import numpy as np
OUT = Path(__file__).resolve().parents[2] / "Art" / "House"; WANT = 3000
table = json.loads((OUT / "props.json").read_text()); made = {}
for f in sorted((OUT / "Props").glob("toy_*.npz")):
    z = np.load(f); name = f.stem; slots = table["props"][name]["slots"]; bpy.ops.wm.read_factory_settings(use_empty=True)
    total = sum(len(z["P%d" % i]) // 3 for i in range(len(slots))); keep = {}
    for i, s in enumerate(slots):
        p, c = z["P%d" % i], z["C%d" % i] if "C%d" % i in z.files else np.ones((len(z["P%d" % i]), 3)); size = np.ptp(p, 0).max()
        key = np.round(p / size * 4000).astype(np.int64); u, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1, 3); ok = (inv[:, 0] != inv[:, 1]) & (inv[:, 1] != inv[:, 2]) & (inv[:, 0] != inv[:, 2]); inv = inv[ok]; c = c.reshape(-1, 3, 3)[ok]
        me = bpy.data.meshes.new("m"); me.from_pydata(p[first].tolist(), [], inv.tolist()); n = len(me.polygons); a = me.color_attributes.new("Col", "FLOAT_COLOR", "CORNER")
        if n != len(inv):
            raise SystemExit("faces lost in " + name)
        a.data.foreach_set("color", np.concatenate([c.reshape(-1, 3), np.ones((n * 3, 1))], 1).astype(np.float32).ravel()); o = bpy.data.objects.new("m", me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
        m = o.modifiers.new("d", "DECIMATE"); m.ratio = min(1., WANT / total); bpy.ops.object.modifier_apply(modifier="d"); me = o.data; me.calc_loop_triangles()
        try:
            bpy.ops.object.shade_smooth_by_angle(angle=.7)
        except Exception:
            pass
        me = o.data; me.calc_loop_triangles(); L = np.array([t.loops[:] for t in me.loop_triangles]).reshape(-1); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3); vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi)
        nn = np.array([v.vector[:] for v in me.corner_normals]); cc = np.empty(len(me.loops) * 4); me.color_attributes["Col"].data.foreach_get("color", cc); cc = cc.reshape(-1, 4)[:, :3]
        keep["P%d" % i], keep["N%d" % i], keep["U%d" % i], keep["C%d" % i] = co[vi[L]].astype(np.float32), nn[L].astype(np.float32), np.zeros((len(L), 2), np.float32), np.clip(cc[L], 0, 1).astype(np.float32); bpy.data.objects.remove(o, do_unlink=True)
    n = "mini_" + name[4:]; np.savez_compressed(OUT / "Props" / (n + ".npz"), **keep); made[n] = dict(size=table["props"][name]["size"], slots=slots); print("MINI %s %d -> %d" % (n, total, sum(len(v) // 3 for k, v in keep.items() if k[0] == "P")), flush=True)
(OUT / "minis.json").write_text(json.dumps(made, indent=1, sort_keys=True), encoding="ascii")

# the heavy CC0 models again with fewer triangles, textures stay
LIGHT = dict(ship_pinnace=22000, treasure_chest=11000, chess_set=12000, wicker_basket_01=6000, tea_set_01=7000, Camera_01=4000, horse_statue_01=9000, tool_cart=9000, strawberry_chocolate_cake=5000, carrot_cake=5000, book_encyclopedia_set_01=6000, binoculars=6000,
             wooden_bowl_02=1800, food_apple_01_01=1200, dirty_football=2600, alarm_clock_01=3500, desk_lamp_arm_01=7000, ceramic_vase_01=2500, ceramic_vase_02=2500, ceramic_vase_04=2500, rubber_duck_toy=2000, lemon=700, gamepad=3500, modern_wooden_cabinet=9000, boombox=4000,
             pachira_aquatica_01_d=15000, periwinkle_plant_01=3200, periwinkle_plant_02=3000, periwinkle_plant_04=2000, anthurium_botany_01_a=6500, anthurium_botany_01_c=5000, anthurium_botany_01_d=5500, calathea_orbifolia_01_a=3600, shrub_04_04=8000, pachira_aquatica_01_c=11000, pachira_aquatica_01_a=12000, potted_plant_01=18000, potted_plant_02=16000, anthurium_botany_01_b=6000, potted_plant_04=5000, modern_arm_chair_01=6000, classic_laptop=7000, metal_tool_chest=5000, bronze_whale_statue=7000)
KEEP = OUT / "PropsFull"; KEEP.mkdir(exist_ok=True)
for name, want in LIGHT.items():
    f = OUT / "Props" / (name + ".npz"); full = KEEP / (name + ".npz")
    if not f.exists():
        print("MISSING", name); continue
    if not full.exists():
        full.write_bytes(f.read_bytes())
    z = np.load(full); n = len(table["props"][name]["slots"]); total = sum(len(z["P%d" % i]) // 3 for i in range(n)); keep = {}
    if total <= want * 1.15:
        continue
    for i in range(n):
        p = z["P%d" % i]; uv = z["U%d" % i]; size = np.ptp(p, 0).max(); key = np.round(p / size * 20000).astype(np.int64); u, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1, 3); ok = (inv[:, 0] != inv[:, 1]) & (inv[:, 1] != inv[:, 2]) & (inv[:, 0] != inv[:, 2]); inv = inv[ok]; uv = uv.reshape(-1, 3, 2)[ok].reshape(-1, 2)
        bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new("m"); me.from_pydata(p[first].tolist(), [], inv.tolist()); l = me.uv_layers.new(name="U"); l.data.foreach_set("uv", uv.astype(np.float32).ravel()); o = bpy.data.objects.new("m", me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
        m = o.modifiers.new("d", "DECIMATE"); m.ratio = min(1., want / total); bpy.ops.object.modifier_apply(modifier="d")
        try:
            bpy.ops.object.shade_smooth_by_angle(angle=.7)
        except Exception:
            pass
        me = o.data; me.calc_loop_triangles(); L = np.array([t.loops[:] for t in me.loop_triangles]).reshape(-1); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3); vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi)
        nn = np.array([v.vector[:] for v in me.corner_normals]); uu = np.empty(len(me.loops) * 2); me.uv_layers["U"].data.foreach_get("uv", uu); uu = uu.reshape(-1, 2)
        keep["P%d" % i], keep["N%d" % i], keep["U%d" % i] = co[vi[L]].astype(np.float32), nn[L].astype(np.float32), uu[L].astype(np.float32)
        if "C%d" % i in z.files:
            print("has colours", name)
    np.savez_compressed(f, **keep); print("LIGHT %s %d -> %d" % (name, total, sum(len(v) // 3 for k, v in keep.items() if k[0] == "P")), flush=True)
