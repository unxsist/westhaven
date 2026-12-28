"""The three suits (workshop helden): thread, knot, hook, sail and net (Art/Held, made by Tools/held/modellen.py) in /Game/Island/Held, and the yarn they are of.
Runs inside the Unreal editor, after StadArt.py and TochtArt.py: it borrows their helpers and the steel and wood of the first.
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/HeldArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A model comes in again when its file changed, a material when its own piece of this script changed. Log lines: TOCHT_MATERIAL (its helper), HELD_MESH, HELD_READY; anything wrong says HELD_FAILED and raises at the end."""
from pathlib import Path
import re
_tocht=Path(__file__).with_name("TochtArt.py").read_text(encoding="utf8")
_tocht=_tocht[:_tocht.index("# From three sides: no stretching")]
for a,b in (('DEST="/Game/Island/Tocht"','DEST="/Game/Island/Held"'),('ART=ROOT/"Art"/"Tocht"','ART=ROOT/"Art"/"Held"'),('/"Island"/"Tocht"','/"Island"/"Held"'),('content/"TochtArt.json"','content/"HeldArt.json"'),('DEST+"/MPC_Tocht"','"/Game/Island/Tocht/MPC_Tocht"')):
    if a not in _tocht: raise RuntimeError("HELD_FAILED TochtArt.py changed: "+a)
    _tocht=_tocht.replace(a,b)
exec(compile(_tocht,"TochtArt.py","exec"))
DRIE_=ROTS_=KORST_=ZEELICHT_=""

GAREN_="""
// Three strands that turn round each other, and little hairs that catch the light: so it is yarn, near and far.
float3 k=float3(R,G,B)*C; float f=pow(1.-saturate(abs(dot(N,V))),2.4);
float a=Ruis.Sample(RuisSampler,P.xz*.031+P.y*.011).g, b=Ruis.Sample(RuisSampler,P.xy*.083+P.z*.029).r; float pluis=saturate((a*.55+b*.45)*2.1-.1);
Glow=k*(.05+.22*f)+k*Zelf;
return saturate(k*lerp(.78,1.12,pluis)+k*f*.30);"""
def garen(zelf):
    r,g,b=(custom(i,v) for i,v in enumerate((1.,1.,1.))); c=painted()
    s=code(GAREN_,{"R":r,"G":g,"B":b,"C":(c,"return"),"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"P":node("LocalPosition"),"Ruis":beeld(NOISE),"Zelf":number("Zelf",zelf)},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.80),MP.MP_ROUGHNESS); prop(node("Constant",r=.25),MP.MP_SPECULAR)


@material("M_HeldGaren",nanite=False)
def _():
    """The thread: the colour of his suit, with a little light of its own, so that he can see it in the evening too."""
    garen(.12)


@material("M_HeldDoek",nanite=False)
def _():
    """The knitted cloth of the sail; the sun shines through it a little."""
    garen(.05)


# --------------------------------------------------------------- what the parts of a model wear
for name in BOOK: make(name)
WEAR=dict(garen=lib.load_asset(DEST+"/M_HeldGaren"),doek=lib.load_asset(DEST+"/M_HeldDoek"),metaal=lib.load_asset(STAD+"/MI_Stad_steel"),verf=lib.load_asset(STAD+"/MI_Stad_paint"),hout=lib.load_asset(STAD+"/MI_Stad_wood"),stof=lib.load_asset(STAD+"/MI_Stad_fabric"))
for slot,item in WEAR.items():
    if not item: problems.append("nothing to wear for "+slot)

count=0
for plan_file in sorted((ART/"stats").glob("*.json")):
    name=plan_file.stem; plan=json.loads(plan_file.read_text(encoding="utf8")); mesh,path="SM_Held"+name,DEST+"/SM_Held"+name; file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],"1"); before=len(problems); count+=1
    if fresh(mesh,mark): continue
    if lib.does_asset_exist(path) and not lib.delete_asset(path):
        problems.append("%s: the old mesh could not be removed"%mesh); continue
    want=plan["box"]; model=import_mesh(file,1.)
    if off(model,want)>2.:
        b=model.get_bounding_box(); span,real=max(b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z),max(want[i+3]-want[i] for i in range(3))*100.
        model=import_mesh(file,real/span)
    miss=off(model,want)
    if miss>1.: problems.append("%s lies %.1f cm from where the plan wants it"%(mesh,miss))
    n=model.get_editor_property("nanite_settings"); n.set_editor_property("enabled",False); model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in model.get_editor_property("static_materials"):
        slot=re.sub(r"_\d{3}$","",str(e.material_slot_name))
        if not WEAR.get(slot): problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",WEAR[slot])
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS); lib.save_loaded_asset(model,False)
    if len(problems)==before: keep(mesh,mark)
    u.log("HELD_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(worn),model.get_num_triangles(0),miss))
# ---- his face in each suit, for the wheel and the dressing room (Tools/hero/pakfoto.py)
for i in (1,2,3):
    name="T_HeldGezicht%d"%i; file=ART/(name+".png")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(__import__("hashlib").sha1(file.read_bytes()).hexdigest(),"1")
    if fresh(name,mark): continue
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=DEST,destination_name=name,automated=True,replace_existing=True,save=False).items(): task.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); tex=u.load_asset(DEST+"/"+name)
    if not isinstance(tex,u.Texture2D):
        problems.append("%s did not come in"%name); continue
    for k,v in dict(srgb=True,compression_settings=u.TextureCompressionSettings.TC_BC7,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,lod_group=u.TextureGroup.TEXTUREGROUP_UI,never_stream=True).items(): tex.set_editor_property(k,v)
    lib.save_loaded_asset(tex,False); keep(name,mark); count+=1
for problem in problems: u.log_error("HELD_FAILED "+problem)
if problems: raise RuntimeError("HELD_FAILED %d problems"%len(problems))
u.log("HELD_READY %d"%count)
