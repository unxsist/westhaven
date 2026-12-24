"""What the hidden director puts on the stage: the models of Art/Wonder (made by Tools/wonder) with their paint, in /Game/Wonder.
Runs inside the Unreal editor, needs nothing of the others but the settings of the sky (/Game/Island/MPC_Sky):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/WonderArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A model comes in again when its file changed, a material when its own piece of this script changed.
The colour is on the corners. Where the alpha of that colour is 0 the story paints it: custom data 0, 1 and 2 of the instance; 3 is how much light it gives.
Log lines: WONDER_MATERIAL, WONDER_MESH, WONDER_READY; anything wrong says WONDER_FAILED and raises at the end."""
import hashlib
import inspect
import json
from pathlib import Path
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/"Art"/"Wonder"
DEST="/Game/Wonder"
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,2:u.CustomMaterialOutputType.CMOT_FLOAT2,3:u.CustomMaterialOutputType.CMOT_FLOAT3}
SKY=lib.load_asset("/Game/Island/MPC_Sky")
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Wonder"
lib.make_directory(DEST)
content.mkdir(parents=True,exist_ok=True)
marks_file=content/"WonderArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
problems=[]
mat=None


def digest(*parts):
    h=hashlib.sha1()
    for p in parts: h.update(p.read_bytes() if isinstance(p,Path) else str(p).encode())
    return h.hexdigest()
def fresh(name,mark): return marks.get(name)==mark and lib.does_asset_exist(DEST+"/"+name)
def keep(name,mark):
    marks[name]=mark
    marks_file.write_text(json.dumps(marks,indent=0,sort_keys=True))


# --------------------------------------------------------------- materials
def node(kind,**props):
    n=ed.create_material_expression(mat,getattr(u,"MaterialExpression"+kind),-600,0)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n
def link(a,b,slot):
    out=""
    if isinstance(a,tuple): a,out=a
    if not ed.connect_material_expressions(a,out,b,slot): raise RuntimeError("%s: input %s"%(mat.get_name(),slot))
def prop(a,slot):
    out=""
    if isinstance(a,tuple): a,out=a
    if not ed.connect_material_property(a,out,slot): raise RuntimeError("%s: property %s"%(mat.get_name(),slot))
def code(text,inputs,width=3,extra=None):
    """A piece of shader code. inputs: {name: node or (node, output)}; extra: more outputs {name: width}."""
    n=node("Custom",code=text,output_type=OUT[width])
    entries=[]
    for name in inputs:
        e=u.CustomInput(); e.set_editor_property("input_name",name); entries.append(e)
    n.set_editor_property("inputs",entries)
    if extra:
        more=[]
        for name,size in extra.items():
            o=u.CustomOutput(); o.set_editor_property("output_name",name); o.set_editor_property("output_type",OUT[size]); more.append(o)
        n.set_editor_property("additional_outputs",more)
    for name,source in inputs.items(): link(source,n,name)
    return n
def dial(name): return node("CollectionParameter",collection=SKY,parameter_name=name)
def custom(index,default): return node("PerInstanceCustomData",data_index=index,const_default_value=default)


BOOK={}
def material(name,**settings):
    """Remembers how a material is made; the piece of script itself is its version."""
    def wrap(f):
        BOOK[name]=(f,settings)
        return f
    return wrap
def verfd():
    """The colour of the corners, or of the story, made linear; A: how thick (only for light and beams); G: how much light it gives now."""
    vc=node("VertexColor")
    return code("""A=V; G=Glow;
float3 k=pow(max(C,0.),2.2);
return lerp(k*pow(max(float3(R1,G1,B1),0.),2.2),k,step(.01,V));""",{"C":(vc,""),"V":(vc,"A"),"R1":custom(0,1.),"G1":custom(1,1.),"B1":custom(2,1.),"Glow":custom(3,0.)},3,{"A":1,"G":1})
def stof(rough,wet_,snow_,veeg):
    """Something you could hold: its own colour, dark and shining when it rains, white on top after snow, and a little light of its own at night so that it stays to be seen."""
    c=verfd(); n=node("VertexNormalWS")
    kleur=code("return lerp(C*(1.-.16*Wet*%.2f),float3(.84,.89,.95),saturate(Snow*%.2f*smoothstep(.55,.9,N.z)));"%(wet_,snow_),{"C":(c,"return"),"Wet":dial("Wet"),"Snow":dial("Snow"),"N":n})
    prop(kleur,MP.MP_BASE_COLOR)
    prop(code("return lerp(%.3f,%.3f,Wet*%.2f);"%(rough,min(rough,.2),wet_),{"Wet":dial("Wet")},1),MP.MP_ROUGHNESS)
    prop(code("return C*(.02+%.3f*Night+1.4*G);"%veeg,{"C":(c,"return"),"Night":dial("Night"),"G":(c,"G")}),MP.MP_EMISSIVE_COLOR)
HELPERS=digest(*[inspect.getsource(f) for f in (node,code,verfd,stof)])


@material("M_WonderVerf")
def _(): stof(.42,1.,1.,.05)
@material("M_WonderMat",two_sided=True)
def _(): stof(.86,.6,.8,.05)
@material("M_WonderGlans")
def _(): stof(.12,.3,.2,.05)
@material("M_WonderLicht")
def _():
    """What gives light: its own colour, whiter in the middle as it burns harder."""
    c=verfd()
    prop(code("return C*.55;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.30),MP.MP_ROUGHNESS)
    prop(code("float s=max(max(C.r,C.g),C.b); return (C*lerp(1.4,2.6,Night)+saturate(G-.6)*.5*s)*(.10+G*lerp(5.,3.2,Night));",{"C":(c,"return"),"G":(c,"G"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
@material("M_WonderStraal",shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_ADDITIVE,two_sided=True,nanite=False)
def _():
    """A beam or a glow: only light, softer where one looks along its skin."""
    c=verfd(); n=node("VertexNormalWS"); v=node("CameraVectorWS")
    prop(code("""float f=pow(saturate(abs(dot(N,V))),1.6);
return C*f*G*max(Dik,.08)*lerp(1.5,.55,Night);""",{"C":(c,"return"),"G":(c,"G"),"Dik":(c,"A"),"N":n,"V":v,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
@material("M_WonderWater",blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,nanite=False)
def _():
    """Drops and rings of water."""
    c=verfd(); prop(code("return C*.8;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.06),MP.MP_ROUGHNESS)
    prop(node("Constant",r=.62),MP.MP_OPACITY)
    prop(code("return C*(.10+G)*lerp(.6,.06,Night);",{"C":(c,"return"),"G":(c,"G"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
@material("M_WonderMuur",nanite=False)
def _():
    """A photograph turned into paint on a wall: dabs of colour, the joints of the bricks through it, and a front that goes to and fro in five rows (wall::Show).
    Foto: what is being painted, Onder: what was there before, Klaar: how far it is, 0 to 1."""
    foto=node("TextureObjectParameter",parameter_name="Foto",texture=lib.load_asset(DEST+"/Boekje/T_Muur_0")); onder=node("TextureObjectParameter",parameter_name="Onder",texture=lib.load_asset(DEST+"/Boekje/T_Muur_0")); klaar=node("ScalarParameter",parameter_name="Klaar",default_value=1.)
    verf=code("""struct K { float h(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
 float3 dab(Texture2D t,SamplerState s,float2 uv,float2 many,float turn,float mip,float3 under) {
  float2 q=uv*many; float2 c=floor(q); float3 o=under; float best=0.;
  for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) { float2 e=c+float2(i,j); float2 m=e+.5+.7*(float2(h(e),h(e+7.3))-.5); float a=turn+(h(e+3.1)-.5)*1.5; float2 d=q-m; d=float2(d.x*cos(a)+d.y*sin(a),-d.x*sin(a)+d.y*cos(a)); float w=1.-smoothstep(.55,.78,length(d*float2(.72,1.25))+.08*sin(d.x*19.+h(e)*6.)); w*=.4+.6*h(e+1.7); if(w>best) { best=w; o=lerp(o,t.SampleLevel(s,saturate(m/many),mip).rgb,saturate(w*3.)); } }
  return o; }
 float3 paint(Texture2D t,SamplerState s,float2 uv) { float3 b=t.SampleLevel(s,uv,3.).rgb; b=dab(t,s,uv,float2(34,23),.5,3.,b); b=dab(t,s,uv,float2(78,53),-.6,2.,b); float3 f=t.SampleBias(s,uv,-.3).rgb; b=lerp(b,f,.34); float g=dot(b,float3(.3,.55,.15)); return saturate(lerp(g.xxx,b,1.28)*1.06+.01); } } k;
float2 u=float2(UV.x,UV.y); float row=min(4.,floor(u.y*5.)); float x=fmod(row,2.)<.5?u.x:1.-u.x; float f=Klaar*5.-row; f+=.035*sin(u.y*61.)+.02*sin(u.y*143.+1.); float nu=Klaar>.999?1.:step(x,f);
float3 c=lerp(k.paint(Onder,OnderSampler,u),k.paint(Foto,FotoSampler,u),nu);
float2 b=u*float2(4.4,3.)/float2(.6,.2); b.x+=fmod(floor(b.y),2.)*.5; float2 e=abs(frac(b)-.5); float joint=smoothstep(.475,.5,e.x)+smoothstep(.43,.5,e.y); c*=1.-.20*saturate(joint);
float rand=min(min(u.x,1.-u.x)*4.4,min(u.y,1.-u.y)*3.)+.03*sin(u.x*47.)+.03*sin(u.y*39.); c=lerp(float3(.93,.89,.80),c,smoothstep(.03,.07,rand)); return c;""",{"UV":node("TextureCoordinate"),"Foto":foto,"Onder":onder,"Klaar":klaar})
    prop(code("return C*(1.-.12*Wet);",{"C":verf,"Wet":dial("Wet")}),MP.MP_BASE_COLOR); prop(code("return lerp(.62,.25,Wet);",{"Wet":dial("Wet")},1),MP.MP_ROUGHNESS); prop(code("return C*(.03+.07*Night);",{"C":verf,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


# --------------------------------------------------------------- drawings: the leaves of the little book, and what hangs on the walls before he did anything
for file in sorted((ART/"boekje").glob("*.png")):
    kind,_,number=file.stem.partition("_"); name=("T_Blad_" if kind=="blad" else "T_Muur_")+number; mark=digest(file,"2")
    if marks.get("Boekje/"+name)==mark and lib.does_asset_exist(DEST+"/Boekje/"+name): continue
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=DEST+"/Boekje",destination_name=name,automated=True,replace_existing=True,save=False).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task]); item=lib.load_asset(DEST+"/Boekje/"+name)
    if not item: raise RuntimeError("WONDER_FAILED "+name)
    # 1536 by 1024 is no power of two: the leaves are drawn on the screen, the pictures on the walls are stretched to one so that they have smaller copies.
    item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7); item.set_editor_property("srgb",True)
    if kind=="blad": item.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI); item.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS); item.set_editor_property("never_stream",True)
    else: item.set_editor_property("power_of_two_mode",u.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
    lib.save_loaded_asset(item,False); keep("Boekje/"+name,mark); u.log("WONDER_PICTURE "+name)


def make(name):
    global mat
    f,settings=BOOK[name]
    mark=digest(HELPERS,inspect.getsource(f),sorted((k,str(v)) for k,v in settings.items()))
    path=DEST+"/"+name
    if fresh(name,mark): return
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    for k,v in settings.items():
        if k!="nanite": mat.set_editor_property(k,v)
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    if settings.get("nanite",True): ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("WONDER_FAILED "+name)
    keep(name,mark)
    u.log("WONDER_MATERIAL "+name)
for name in BOOK: make(name)
WEAR={slot:lib.load_asset(DEST+"/M_Wonder"+slot.capitalize()) for slot in ("verf","mat","glans","licht","straal","water")}


# ------------------------------------------------------------------ models
def import_mesh(file,scale):
    opts=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,automated_import_should_detect_type=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(k,v)
    data=opts.get_editor_property("static_mesh_import_data")
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,import_uniform_scale=scale,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                    vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): data.set_editor_property(k,v)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=DEST,automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    paths=task.get_editor_property("imported_object_paths")
    if not paths: raise RuntimeError("WONDER_FAILED import "+str(file))
    return lib.load_asset(paths[0])
def off(model,want):
    b=model.get_bounding_box()
    return max(abs(g-100.*w) for g,w in zip((b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z),want))


count=0
for plan_file in sorted((ART/"stats").glob("*.json")):
    name,plan=plan_file.stem,json.loads(plan_file.read_text(encoding="utf8"))
    mesh,path=("SM_"+name),DEST+"/SM_"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],"1")
    if fresh(mesh,mark):
        count+=1; continue
    if lib.does_asset_exist(path) and not lib.delete_asset(path):
        problems.append("%s: the old mesh could not be removed"%mesh); continue
    model=import_mesh(file,1.); want=plan["box"]
    if off(model,want)>2.:
        b=model.get_bounding_box(); span,real=max(b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z),max(want[i+3]-want[i] for i in range(3))*100.
        model=import_mesh(file,real/span)
    miss=off(model,want)
    if miss>2.: problems.append("%s lies %.0f cm from where the plan wants it"%(mesh,miss))
    # Few of each and small: ordinary triangles are cheaper here than Nanite, and squeezing and stretching never shows a seam.
    n=model.get_editor_property("nanite_settings"); n.set_editor_property("enabled",False)
    model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in model.get_editor_property("static_materials"):
        slot=str(e.material_slot_name)
        if not WEAR.get(slot): problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",WEAR[slot])
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    keep(mesh,mark); count+=1
    u.log("WONDER_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(worn),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("WONDER_FAILED "+problem)
if problems: raise RuntimeError("WONDER_FAILED %d problems"%len(problems))
u.log("WONDER_READY %d"%count)
