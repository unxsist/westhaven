"""Re-import a converted vehicle's FBX files into an empty Blender scene and print what an importer will see.

    blender -b --factory-startup --python check_fbx.py -- <folder with SM_*.fbx>
"""
import bpy, sys, os, glob, json
import numpy as np
folder = sys.argv[sys.argv.index('--') + 1]
man = json.load(open(os.path.join(folder, 'manifest.json'), encoding='utf-8'))
print('CHECK %s  %s  %.2f x %.2f x %.2f m' % (man['id'], man['class'], man['length'], man['width'], man['height']))
slots = {m['slot'] for m in man['materials']}
for path in sorted(glob.glob(os.path.join(folder, 'SM_*.fbx'))):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    for ob in bpy.data.objects:
        if ob.type != 'MESH': continue
        me = ob.data
        co = np.array([ob.matrix_world @ v.co for v in me.vertices])
        tris = sum(len(p.vertices) - 2 for p in me.polygons)
        uv = np.zeros(len(me.loops) * 2, np.float32)
        if me.uv_layers: me.uv_layers[0].data.foreach_get('uv', uv)
        uv = uv.reshape(-1, 2)
        names = [m.name.split('.')[0] for m in me.materials if m]
        unknown = [n for n in names if n not in slots]
        print('CHECK  %-26s tris %6d  x %.2f..%.2f  y %.2f..%.2f  z %.2f..%.2f  scale %s  uv %.2f..%.2f  custom normals %s  slots %d%s' % (
            os.path.basename(path), tris, co[:, 0].min(), co[:, 0].max(), co[:, 1].min(), co[:, 1].max(), co[:, 2].min(), co[:, 2].max(),
            tuple(round(s, 3) for s in ob.scale), uv.min() if len(uv) else 0, uv.max() if len(uv) else 0,
            getattr(me, 'has_custom_normals', '?'), len(names), ('  NOT IN MANIFEST: %s' % unknown) if unknown else ''))
for m in man['materials']:
    for key in ('texture', 'normal'):
        if m.get(key) and not os.path.exists(os.path.join(folder, m[key])): print('CHECK  missing texture', m[key])
