"""Write a list of every library model: path, size, material slots. Read by a Linux PC when placing them."""
import json, unreal as u
ar=u.AssetRegistryHelpers.get_asset_registry()
ar.scan_paths_synchronous(["/Game/Generated"],True)
out=[]
for d in ar.get_assets_by_path("/Game/Generated/Assets",True):
    if str(d.asset_class_path.asset_name)!="StaticMesh": continue
    m=u.load_asset(str(d.package_name))
    if not m:
        out.append({"p":str(d.package_name),"bad":1}); continue
    b=m.get_bounding_box()
    s=[]
    for x in m.get_editor_property("static_materials"):
        i=x.material_interface
        s.append([str(x.material_slot_name),i.get_name() if i else None,i.get_base_material().get_name() if i else None])
    try: n=bool(m.get_editor_property("nanite_settings").get_editor_property("enabled"))
    except Exception: n=None
    out.append({"p":str(d.package_name),"lo":[round(v/100,3) for v in (b.min.x,b.min.y,b.min.z)],"hi":[round(v/100,3) for v in (b.max.x,b.max.y,b.max.z)],"tri":m.get_num_triangles(0),"nan":n,"s":s})
open(u.Paths.project_saved_dir()+"catalogue.json","w").write(json.dumps(out))
u.log("CATALOGUE %d"%len(out))
