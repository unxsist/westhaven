"""The Formula 1 car from his seat: the pillar of the halo, with a black box on it, stands 27 cm before his eyes, right where the road is.
Takes box and pillar out of the inside only; the ring over his head stays (from outside the car keeps everything).
blender -b -P Tools/Mods/halo.py -- [cut]   without cut it only says what it would take"""
import bpy, bmesh, sys
from pathlib import Path
from mathutils import Vector
R = Path(__file__).resolve().parents[2]; f = R / 'Art/Cabin/RedBullF1/SM_RedBullF1_In.fbx'; cut = 'cut' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(f), use_anim=False)
ob = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]; me = ob.data; M = ob.matrix_world.copy(); back = M.inverted()
bm = bmesh.new(); bm.from_mesh(me); at = {v: M @ v.co for v in bm.verts}; names = [m.name for m in me.materials]
UNDER, FOOT = .838, .742                 # metres: the underside of the ring, and where the pillar comes out of the nose
box = [p for p in bm.faces if ('Trim' in names[p.material_index] or 'baut' in names[p.material_index]) and all(.66 < at[v].x < .73 and abs(at[v].y) < .035 and at[v].z > .79 for v in p.verts)]
pillar = {v for v, c in at.items() if .64 < c.x < 1.02 and abs(c.y) < .11 and FOOT < c.z < UNDER}
gone = set(box) | {p for p in bm.faces if any(v in pillar for v in p.verts) and any(at[v].z <= FOOT for v in p.verts)}
# what lies wholly in the pillar and well before the ring goes too; what hangs on the ring is laid flat against it
gone |= {p for p in bm.faces if all(v in pillar for v in p.verts) and min(at[v].x for v in p.verts) > .76}
print('box', len(box), 'pillar corners', len(pillar), 'faces out', len(gone), 'of', len(bm.faces))
for v in pillar:
    c = at[v].copy(); c.z = UNDER; c.x = min(c.x, .78); v.co = back @ c
if cut:
    bmesh.ops.delete(bm, geom=list(gone), context='FACES'); bm.to_mesh(me); bm.free()
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    f.unlink()                           # models are hard links shared with zes/ and the others: never write into one, always make a new file
    bpy.ops.export_scene.fbx(filepath=str(f), use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP'); print('left', len(me.polygons), 'faces')
