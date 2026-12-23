"""Rocks, cliffs, stumps and trunks from Poly Haven (CC0) made ready: one stone per model, foot at zero, fewer triangles.
blender -b --factory-startup --disable-autoexec --python stones.py -- <folder with the downloads>
Writes Art/Land/Stone/SM_<name>.fbx, T_<set>_{D,N,R}.jpg and stones.json (size and how solid it is).
Names after the folder: only those are made again."""
import bpy,sys,json,shutil,tempfile,os
from pathlib import Path
import numpy as np
from mathutils import Matrix
ARGS=sys.argv[sys.argv.index("--")+1:]; SRC=Path(ARGS[0]); ONLY=set(ARGS[1:]); OUT=Path(__file__).resolve().parents[2]/"Art"/"Land"/"Stone"; OUT.mkdir(parents=True,exist_ok=True)
# source: (name of what comes out, most triangles each, sink: how much of its height is under the ground, keep the largest n)
WANT={"rock_moss_set_01":("moss_a",9000,.12,8),"rock_moss_set_02":("moss_b",9000,.12,8),"boulder_01":("boulder_a",26000,.06,1),"namaqualand_boulder_03":("boulder_b",26000,.08,1),
 "namaqualand_boulder_04":("boulder_c",26000,.08,1),"namaqualand_boulder_05":("boulder_d",20000,.08,1),"namaqualand_cliff_01":("redcliff_a",60000,.03,1),"namaqualand_cliff_02":("redcliff_b",90000,.03,1),
 "rock_face_01":("face_a",20174,.0,1),"rock_face_02":("face_b",29566,.0,1),"coastal_cliff_02":("coast_a",140000,.02,1),"mountainside":("crag_a",110000,.03,1),"tree_stump_01":("stump_a",22000,.04,1),"tree_stump_02":("stump_b",24000,.04,1),
 "dead_tree_trunk":("trunk_a",30000,.10,1),"dead_tree_trunk_02":("trunk_b",40000,.08,1),"root_cluster_01":("roots_a",40000,.05,1),"lambis_shell":("shell_a",3000,.05,1),"stone_01":("stone_a",5000,.10,1),"rock_07":("stone_b",6000,.10,1),"coast_land_rocks_04":("coastrock_a",90000,.05,6)}
book=json.loads((OUT/"stones.json").read_text()) if ONLY else {}
for src,(name,most,sink,keep) in WANT.items():
    d=SRC/src
    if not d.exists() or (ONLY and name not in ONLY): continue
    g=json.loads((d/(src+".gltf")).read_text())
    for k in ("images","textures","samplers","materials"): g.pop(k,None)
    for m in g["meshes"]:
        for p in m["primitives"]: p.pop("material",None)
    g.pop("extensionsUsed",None); g.pop("extensionsRequired",None)
    f=d/"_plain.gltf"; f.write_text(json.dumps(g))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o,do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=str(f)); obs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
    sizes=[(o,max(o.dimensions)) for o in obs]; sizes.sort(key=lambda s:-s[1]); print("STONES",src,[(o.name,len(o.data.polygons),[round(x,2) for x in o.dimensions]) for o,_ in sizes[:12]],flush=True)
    for i,(o,_) in enumerate(sizes[:keep]):
        bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active=o
        o.data=o.data.copy(); o.data.transform(o.matrix_world); o.parent=None; o.matrix_world=Matrix()
        n=sum(len(p.vertices)-2 for p in o.data.polygons)
        if n>most: m=o.modifiers.new("d","DECIMATE"); m.ratio=most/n; bpy.ops.object.modifier_apply(modifier="d")
        P=np.array([v.co[:] for v in o.data.vertices]); lo,hi=P.min(0),P.max(0); mid=(lo+hi)/2; o.data.transform(Matrix.Translation((-mid[0],-mid[1],-(lo[2]+(hi[2]-lo[2])*sink)))); 
        while len(o.data.uv_layers)>1: o.data.uv_layers.remove(o.data.uv_layers[-1])
        o.data.uv_layers[0].name="UVMap"; o.data.materials.clear(); o.data.materials.append(bpy.data.materials.get("stone_"+name) or bpy.data.materials.new("stone_"+name))
        full="SM_stone_"+name+(str(i+1) if keep>1 else ""); o.name=full; o.data.name=full
        bpy.ops.export_scene.fbx(filepath=str(OUT/(full+".fbx")),use_selection=True,add_leaf_bones=False,object_types={"MESH"},bake_anim=False,path_mode="STRIP",mesh_smooth_type="OFF",colors_type="NONE",use_custom_props=False)
        s=(hi-lo).tolist(); book[full[3:]]=dict(size=[round(x,3) for x in s],top=round(s[2]*(1-sink),3),tris=sum(len(p.vertices)-2 for p in o.data.polygons))
    for m,k in (("Diffuse","D"),("nor_dx","N"),("Rough","R")): shutil.copyfile(d/(m+".jpg"),OUT/("T_%s_%s.jpg"%(name,k)))
    f.unlink()
(OUT/"stones.json").write_text(json.dumps(book,indent=1))
