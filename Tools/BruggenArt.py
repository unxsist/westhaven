"""The crossings of the country roads: materials and models (Art/Bruggen, made by Tools/bruggen) in /Game/Bruggen.
Runs inside the Unreal editor, after PlekArt.py (it wears the stone, wood, gold and flags of the great buildings and the paint of the town):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/BruggenArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: BRUG_TEXTURE, BRUG_MATERIAL, BRUG_MESH, BRUG_READY; anything wrong says BRUG_FAILED and raises at the end."""
import hashlib
import inspect
import json
from pathlib import Path
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/"Art"/"Bruggen"
DEST="/Game/Bruggen"
PLEK="/Game/Plek"
STAD="/Game/Island/Stad"
SKINS="/Game/Island/Skins"
SHIP="/Game/Ship"
POOL="/Game/Island/M_Pool"
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,2:u.CustomMaterialOutputType.CMOT_FLOAT2,3:u.CustomMaterialOutputType.CMOT_FLOAT3}
SKY=lib.load_asset("/Game/Island/MPC_Sky")
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Bruggen"
lib.make_directory(DEST)
content.mkdir(parents=True,exist_ok=True)
marks_file=content/"BruggenArt.json"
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


# ---------------------------------------------------------------- pictures
def bring(file,options=None):
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=DEST,automated=True,replace_existing=True,save=False).items(): task.set_editor_property(k,v)
    if options: task.set_editor_property("options",options)
    tools.import_asset_tasks([task])
    paths=task.get_editor_property("imported_object_paths")
    if not paths: raise RuntimeError("BRUG_FAILED import "+str(file))
    return lib.load_asset(paths[0])


for f in sorted((ART/"Tex").glob("T_Brug*.*")):
    mark=digest(f)
    if fresh(f.stem,mark): continue
    item=bring(f)
    if f.stem.endswith("_N"):
        item.set_editor_property("srgb",False)
        item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
    elif f.stem.endswith("_M"):
        item.set_editor_property("srgb",False)
        item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(item,False)
    keep(f.stem,mark)
    u.log("BRUG_TEXTURE "+f.stem)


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
def number(name,value): return node("ScalarParameter",parameter_name=name,default_value=value)
def colour(name,r,g,b): return node("VectorParameter",parameter_name=name,default_value=u.LinearColor(r,g,b,1))
def dial(name): return node("CollectionParameter",collection=SKY,parameter_name=name)
def custom(index,default):
    return node("PerInstanceCustomData",data_index=index,const_default_value=default)
def flat(v):
    m=node("ComponentMask",r=True,g=True,b=False,a=False)
    link(v,m,"")
    return m
def texture(path,coords=None,parameter=None,slope=None):
    """slope: coordinates whose change over the screen picks the size, for coordinates that jump."""
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("BRUG_FAILED missing "+path)
    n=node("TextureSampleParameter2D" if parameter else "TextureSample",texture=tex)
    if parameter: n.set_editor_property("parameter_name",parameter)
    n.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    mode=tex.get_editor_property("compression_settings")
    if mode==u.TextureCompressionSettings.TC_NORMALMAP: kind=u.MaterialSamplerType.SAMPLERTYPE_NORMAL
    elif mode==u.TextureCompressionSettings.TC_MASKS: kind=u.MaterialSamplerType.SAMPLERTYPE_MASKS
    else: kind=u.MaterialSamplerType.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    n.set_editor_property("sampler_type",kind)
    if slope:
        n.set_editor_property("mip_value_mode",u.TextureMipValueMode.TMVM_DERIVATIVE)
        dx,dy=node("DDX"),node("DDY")
        link(slope,dx,""); link(slope,dy,"")
        names=[str(x) for x in ed.get_material_expression_input_names(n)]
        for source,want in ((dx,"DDX"),(dy,"DDY")):
            slot=next((x for x in names if want in x.upper().replace(" ","").replace("(","").replace(")","")),None)
            if not slot: raise RuntimeError("BRUG_FAILED no input %s in %s"%(want,names))
            link(source,n,slot)
    if coords: link(coords,n,"UVs" if "UVs" in [str(x) for x in ed.get_material_expression_input_names(n)] else "Coordinates")
    return n
def eigen_(name,coords=None,**more): return (texture("%s/T_Brug%s"%(DEST,name),coords,**more),"RGB")
NOISE="/Game/Island/Scenery/aerial_rocks_02_Diffuse"
def down(cm,turn=0.):
    """Coordinates seen from above: one tile every `cm`."""
    return flat(code("float2 p=WP.xy/%f; float s=sin(%f),c=cos(%f); return float3(p.x*c-p.y*s,p.x*s+p.y*c,0);"%(cm,turn,turn),{"WP":node("WorldPosition")}))
TRI="""
float3 a=abs(N);
float2 p=a.z>.62?WP.xy:a.x>a.y?float2(WP.y,-WP.z):float2(WP.x,-WP.z);
return p/float2(SpanX,SpanY);"""
def tri(x,y): return code(TRI,{"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"SpanX":number("SpanX",x),"SpanY":number("SpanY",y)},2)


BOOK={}
def material(name,**settings):
    """Remembers how a material is made; the piece of script itself is its version."""
    def wrap(f):
        BOOK[name]=(f,settings)
        return f
    return wrap
HELPERS=digest(*[inspect.getsource(f) for f in (node,code,texture,down,tri)],TRI)
def make(name):
    global mat
    f,settings=BOOK[name]
    mark=digest(HELPERS,inspect.getsource(f),sorted((k,str(v)) for k,v in settings.items()))
    path=DEST+"/"+name
    if fresh(name,mark): return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    nanite=settings.get("nanite",True)
    for k,v in settings.items():
        if k!="nanite": mat.set_editor_property(k,v)
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    if nanite: ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("BRUG_FAILED "+name)
    keep(name,mark)
    u.log("BRUG_MATERIAL "+name)
    return mat


def painted():
    """The colour on the corners of a model, made linear, and how much it shines."""
    vc=node("VertexColor")
    return code("Shine=saturate(1.-A); return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Shine":1})
def gloed():
    """How brightly this one thing shines by itself now: set by the game (custom primitive data 0)."""
    return node("ScalarParameter",parameter_name="Gloed",default_value=0.,use_custom_primitive_data=True,primitive_data_index=0)


@material("M_BrugKlei")
def _():
    """Figures of painted plaster: soft, a little rough, wet in the rain, white on top when it has snowed."""
    c=painted(); wp=node("WorldPosition"); n=node("VertexNormalWS")
    fijn=texture(NOISE,tri(170.,170.)); grof=texture(NOISE,flat(code("return float3((WP.xy+WP.zz*.6)/900.,0);",{"WP":wp})))
    kleur=code("""float a=dot(F,float3(.33,.34,.33)), b=dot(G,float3(.33,.34,.33));
float3 k=C*(.88+.24*a)*(.90+.20*b)*(1.-.18*Wet);
return lerp(k,float3(.86,.90,.95),saturate(Snow*smoothstep(.35,.8,N.z)*(.7+.6*a)));""",{"C":(c,"return"),"F":(fijn,"RGB"),"G":(grof,"RGB"),"Wet":dial("Wet"),"Snow":dial("Snow"),"N":n})
    prop(kleur,MP.MP_BASE_COLOR)
    prop(code("return saturate(lerp(.74-.10*F.g,.16+.10*F.g,Shine)-.30*Wet*(1.-Shine));",{"F":(fijn,"RGB"),"Shine":(c,"Shine"),"Wet":dial("Wet")},1),MP.MP_ROUGHNESS)
    prop(code("return C*(.035+.05*Night+1.6*G);",{"C":kleur,"Night":dial("Night"),"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugHuid",tangent_space_normal=False)
def _():
    """The skin of the big river animals: painted plaster with scales or fur pressed into it (Relief, one picture every Maat cm), laid on from three sides in the
    model's own axes, so that it stays put on a head that moves. The mouth stays smooth: what is painted red gets none."""
    c=painted(); lp=node("LocalPosition"); n=node("VertexNormalWS"); maat=number("Maat",380.); relief=DEST+"/T_BrugSchub_N"
    naar=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_LOCAL); link(n,naar,"")
    kant=[texture(relief,code("return %s/Maat;"%s,{"L":lp,"Maat":maat},2),"Relief") for s in ("float2(L.y,-L.z)","float2(L.x,-L.z)","L.xy")]
    huid=code("""float3 n=normalize(N), w=pow(abs(n),5.); w/=dot(w,1.);
float3 r=w.x*float3(0.,X.x,-X.y)+w.y*float3(Y.x,0.,-Y.y)+w.z*float3(Z.x,Z.y,0.);
r*=1.-smoothstep(.12,.32,C.r-3.*C.g); Diep=smoothstep(.22,.80,length(r)); return normalize(n+r*Kracht);""",{"N":naar,"X":(kant[0],"RGB"),"Y":(kant[1],"RGB"),"Z":(kant[2],"RGB"),"C":(c,"return"),"Kracht":number("Kracht",1.)},3,{"Diep":1})
    terug=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD); link((huid,"return"),terug,"")
    prop(terug,MP.MP_NORMAL)
    grof=texture(NOISE,code("return (L.xy+L.zz*.6)/900.;",{"L":lp},2))
    kleur=code("""float b=dot(G,float3(.33,.34,.33)); float3 k=C*(.86+.28*b)*lerp(1.,Groef,Diep)*(1.-.18*Wet);
return lerp(k,float3(.86,.90,.95),saturate(Snow*smoothstep(.35,.8,N.z)));""",{"C":(c,"return"),"G":(grof,"RGB"),"Diep":(huid,"Diep"),"Groef":number("Groef",.62),"Wet":dial("Wet"),"Snow":dial("Snow"),"N":n})
    prop(kleur,MP.MP_BASE_COLOR)
    prop(code("return saturate(lerp(.72,.24,Shine)+.22*Diep-.30*Wet*(1.-Shine));",{"Shine":(c,"Shine"),"Diep":(huid,"Diep"),"Wet":dial("Wet")},1),MP.MP_ROUGHNESS)
    prop(code("return C*(.035+.05*Night);",{"C":kleur,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugBol")
def _():
    """A round lamp: burns after dark, lights up round him (At.xy, in metres) and in the wave that runs away over the bridge when he sounds his horn (At.z)."""
    vc=node("VertexColor"); wp=node("WorldPosition")
    at=node("VectorParameter",parameter_name="At",default_value=u.LinearColor(99999.,99999.,0.,0.))
    on=code("""float d=length(WP.xy*.01-At.xy);
float front=exp(-pow((d-At.z)/9.,2.)), tail=step(d,At.z)*exp(-(At.z-d)/60.)*(.35+.65*step(.5,frac(d/13.6)));
return max(Near*exp(-pow(d/30.,2.)),Run*max(front,tail*.8));""",{"WP":wp,"At":at,"Run":number("Run",0.),"Near":number("Near",0.)},1)
    glans=code("float f=pow(1.-abs(dot(N,V)),1.4); return lerp(float3(1.,1.,1.),.62+.38*cos(6.2832*(f*1.5+float3(.02,.36,.68))),.55*saturate(f*1.6));",{"N":node("VertexNormalWS"),"V":node("CameraVectorWS")})      # mother-of-pearl: pink and blue towards the edge
    prop(code("return (pow(max(C,0.),2.2)*.62+.04)*L;",{"C":(vc,""),"L":glans}),MP.MP_BASE_COLOR); prop(node("Constant",r=.14),MP.MP_ROUGHNESS)
    prop(code("return pow(max(C,0.),2.2)*L*(lerp(.05,5.,Night)+(On+G)*lerp(.9,14.,Night));",{"C":(vc,""),"L":glans,"On":on,"Night":dial("Night"),"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugKwal",two_sided=True,max_world_position_offset_displacement=140.)
def _():
    """Jellyfish: thin skin with light behind it. V runs down the ribbons, they sway; the bell (V 0) breathes."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); n=node("VertexNormalWS"); p=node("ObjectPositionWS")
    prop(code("""float s=dot(P.xy,float2(.011,.017)), a=T*1.6+s;
float3 w=float3(sin(a-UV.y*4.6),cos(a*.83-UV.y*3.9),0.)*UV.y*UV.y*Size;
return w+N*sin(a*1.3)*Size*.03*(1.-UV.y);""",{"UV":uv,"N":n,"P":p,"T":node("Time"),"Size":number("Size",26.)}),MP.MP_WORLD_POSITION_OFFSET)
    prop(code("return pow(max(C,0.),2.2)*.85;",{"C":(vc,"")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.24),MP.MP_ROUGHNESS)
    prop(code("""float f=pow(1.-abs(dot(N,V)),1.6); float3 k=pow(max(C,0.),2.2);
float puls=.82+.18*sin(T*1.3+dot(P.xy,float2(.011,.017)));
return k*(.16+.35*f+Night*(1.5+3.2*f)*puls+G*(1.2+2.*f));""",{"C":(vc,""),"N":n,"V":node("CameraVectorWS"),"Night":dial("Night"),"T":node("Time"),"P":p,"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugGlas",nanite=False,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True)
def _():
    """Clean glass: one sees through it, and it catches the sky at a slant."""
    f=code("return pow(1.-abs(dot(N,V)),3.);",{"N":node("VertexNormalWS"),"V":node("CameraVectorWS")},1)
    mat.set_editor_property("translucency_lighting_mode",u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    prop(code("return float3(.55,.80,.86)*.35;",{}),MP.MP_BASE_COLOR); prop(node("Constant",r=.08),MP.MP_ROUGHNESS)
    prop(code("return saturate(.10+.55*F);",{"F":f},1),MP.MP_OPACITY)


@material("M_BrugGloei")
def _():
    """Figures and strips that light up when the game says so."""
    c=painted()
    prop(code("return C*.7+.02;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.3),MP.MP_ROUGHNESS)
    prop(code("return C*(.12+.9*Night+(6.+9.*Night)*G);",{"C":(c,"return"),"Night":dial("Night"),"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugNeon")
def _():
    """White paint by day; after dark it burns in its own colour."""
    c=painted()
    prop(code("return lerp(float3(.80,.80,.79),C*.4,Night);",{"C":(c,"return"),"Night":dial("Night")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.35),MP.MP_ROUGHNESS)
    prop(code("return C*(7.*Night+(6.+9.*Night)*G);",{"C":(c,"return"),"Night":dial("Night"),"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugSneeuw")
def _():
    """Snow that somebody made a figure of: it lets light through, so its shadow side stays blue-white and never goes grey."""
    c=painted(); wp=node("WorldPosition"); fijn=texture(NOISE,tri(170.,170.))
    kleur=code("return C*(.93+.12*F.g);",{"C":(c,"return"),"F":(fijn,"RGB")})
    prop(kleur,MP.MP_BASE_COLOR); prop(code("return .62-.12*F.g;",{"F":(fijn,"RGB")},1),MP.MP_ROUGHNESS)
    prop(code("return C*float3(.80,.90,1.)*(.30*(1.-Night)+.04*Night);",{"C":kleur,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugVleugel",two_sided=True,max_world_position_offset_displacement=60.)
def _():
    """The wings of a small bird: V runs from the body to the tip. It beats them, and glides now and then."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); p=node("ObjectPositionWS")
    prop(code("""float s=dot(P.xy,float2(.013,.021)); float zweef=smoothstep(.55,.8,sin(T*.9+s));
return float3(0.,0.,sin(T*24.+s*3.)*34.*pow(UV.y,1.4)*(1.-zweef)+6.*UV.y*zweef);""",{"UV":uv,"P":p,"T":node("Time")}),MP.MP_WORLD_POSITION_OFFSET)
    prop(code("return pow(max(C,0.),2.2);",{"C":(vc,"")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.8),MP.MP_ROUGHNESS)


@material("M_BrugIjs")
def _():
    """Ice: pale blue, clear at its edges, light in it."""
    c=painted(); n=node("VertexNormalWS"); wp=node("WorldPosition")
    fijn=texture(NOISE,tri(120.,300.))
    prop(code("return C*lerp(float3(.30,.55,.72),float3(.86,.95,1.),saturate(.35+F.g*.8));",{"C":(c,"return"),"F":(fijn,"RGB")}),MP.MP_BASE_COLOR)
    prop(code("return .08+.22*F.g;",{"F":(fijn,"RGB")},1),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)
    prop(code("float f=pow(1.-abs(dot(N,V)),2.2); return C*float3(.20,.55,.95)*(.05+.35*f*(1.-.75*Night)+.10*Night+G*(1.+4.*f));",{"C":(c,"return"),"N":n,"V":node("CameraVectorWS"),"Night":dial("Night"),"G":gloed()}),MP.MP_EMISSIVE_COLOR)


@material("M_BrugStraal")
def _():
    """What always gives light, by day too: crystals and mushrooms deep in a tunnel. Darker in the middle, bright at the edges."""
    c=painted(); n=node("VertexNormalWS"); wp=node("WorldPosition")
    prop(code("return C*.6+.02;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.2),MP.MP_ROUGHNESS)
    prop(code("""float f=pow(1.-abs(dot(N,V)),1.8); float puls=.85+.15*sin(T*.9+dot(WP.xy,float2(.004,.006)));
return C*(1.1+3.4*f)*puls*Sterk;""",{"C":(c,"return"),"N":n,"V":node("CameraVectorWS"),"WP":wp,"T":node("Time"),"Sterk":number("Sterk",1.)}),MP.MP_EMISSIVE_COLOR)


# ---- Under water, behind the glass of the whale tunnel. Everything goes over into blue with the distance; light plays over what lies up.
MIST="""float d=length(WP-Cam)*.01; float m=1.-exp(-d/Ver);"""
SPEL="""float2 q=WP.xy*.0045; float a=T*.35;
float2 u=q+.35*float2(sin(q.y*2.3+a),cos(q.x*2.1-a)); float2 w=q*1.7+.3*float2(cos(q.y*3.1-a*1.3),sin(q.x*2.7+a));
float k=pow(1.-abs(sin(u.x*3.1)*cos(u.y*2.9)),6.)+.7*pow(1.-abs(sin(w.x*3.3+1.)*cos(w.y*3.0)),7.);"""
def water_(c,bewogen=0.):
    wp=node("WorldPosition"); cam=node("CameraPositionWS"); n=node("VertexNormalWS")
    inputs={"C":(c,"return"),"WP":wp,"Cam":cam,"N":n,"T":node("Time"),"Ver":number("Ver",42.)}
    prop(code(MIST+"return C*float3(.55,.86,1.)*(1.-m);",{k:inputs[k] for k in ("C","WP","Cam","Ver")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.7),MP.MP_ROUGHNESS)
    prop(code(MIST+SPEL+"return float3(.035,.30,.46)*m*Licht+C*float3(.45,.85,1.)*(1.-m)*(.20+.55*saturate(N.z)+1.1*k*saturate(N.z*1.2))*Licht;",{**inputs,"Licht":number("Licht",.9)}),MP.MP_EMISSIVE_COLOR)
@material("M_BrugZee")
def _(): water_(painted())
@material("M_BrugZeewezen",two_sided=True,max_world_position_offset_displacement=160.)
def _():
    """What swims: the tail beats up and down, slower for who is bigger (Size: half its length in cm)."""
    water_(painted()); p=node("ObjectPositionWS"); lp=node("LocalPosition")
    prop(code("""float t=clamp(-L.x/Size,-.4,1.2), s=dot(P.xy,float2(.0007,.0011));
return float3(0.,0.,sin(T*Tempo+s-t*2.2)*Slag*t*t*sign(t));""",{"L":lp,"P":p,"T":node("Time"),"Size":number("Size",900.),"Tempo":number("Tempo",1.7),"Slag":number("Slag",85.)}),MP.MP_WORLD_POSITION_OFFSET)
@material("M_BrugWier",two_sided=True,max_world_position_offset_displacement=160.)
def _():
    water_(painted()); uv=node("TextureCoordinate"); wp=node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    prop(code("float s=dot(WP.xy,float2(.0031,.0043)); return float3(sin(T*.8+s-UV.y*2.4),cos(T*.63+s*1.3-UV.y*2.),0.)*110.*UV.y*UV.y;",{"UV":uv,"WP":wp,"T":node("Time")}),MP.MP_WORLD_POSITION_OFFSET)
@material("M_BrugDiep",shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
def _():
    """The water itself, far away: dark below, light above, with shafts of sunlight that wander."""
    wp=node("WorldPosition"); p=node("ObjectPositionWS")
    prop(code("""float h=saturate((WP.z-P.z+900.)/4200.); float a=atan2(WP.y-P.y,WP.x-P.x);
float s=pow(saturate(.5+.5*sin(a*23.+T*.11)*sin(a*9.-T*.07+1.)),3.)*smoothstep(.15,.9,h);
return lerp(float3(.006,.055,.12),float3(.06,.50,.66),pow(h,1.3))*Licht+float3(.25,.65,.70)*s*.55*Licht;""",{"WP":wp,"P":p,"T":node("Time"),"Licht":number("Licht",1.1)}),MP.MP_EMISSIVE_COLOR)


for name in BOOK: make(name)


def instance(name,parent,scalars={},maps={},vectors={}):
    path=DEST+"/"+name
    mark=digest(parent,sorted(scalars.items()),sorted(maps.items()),sorted(vectors.items()))
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    if marks.get(name)==mark: return item
    ed.set_material_instance_parent(item,lib.load_asset(DEST+"/"+parent))
    for k,v in scalars.items(): ed.set_material_instance_scalar_parameter_value(item,k,float(v))
    for k,v in maps.items():
        tex=lib.load_asset(v)
        if not tex: raise RuntimeError("BRUG_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item

# What the parts of a model wear: the materials of the town and the great buildings, and our own.
WEAR={}
for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","concrete","teak","darkglass","rock","mosaic","glow","lamp"): WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+slot)
for slot in ("steen","steenblok","steenrond","kei","leien","dak","plank","plankdonker","golf","muur","touw","staal","banier","zeil","vlagdoek"): WEAR[slot]=lib.load_asset(PLEK+"/MI_Plek_"+slot)
WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf"); WEAR["flora"]=lib.load_asset(SHIP+"/MI_Ship_flora"); WEAR["raam"]=lib.load_asset(STAD+"/M_StadRaam")
WEAR["roest"]=lib.load_asset(PLEK+"/M_PlekStaal"); WEAR["goud"]=lib.load_asset(PLEK+"/M_PlekGoud"); WEAR["vlam"]=lib.load_asset(PLEK+"/M_PlekVlam"); WEAR["doek"]=lib.load_asset(PLEK+"/M_PlekDoek")
WEAR["fan"]=lib.load_asset(PLEK+"/M_PlekFan"); WEAR["water"]=lib.load_asset(POOL)
WEAR["stam"]=WEAR["bark"]; WEAR["lint"]=WEAR["fabric"]; WEAR["verf"]=WEAR["paint"]; WEAR["mos"]=WEAR["turf"]; WEAR["rots"]=WEAR["rock"]
for slot,name in (("klei","Klei"),("bol","Bol"),("kwal","Kwal"),("glas","Glas"),("glasvloer","Glas"),("gloei","Gloei"),("neon","Neon"),("sneeuw","Sneeuw"),("ijs","Ijs"),("vleugel","Vleugel"),("straal","Straal"),("diepte","Diep"),("zeezand","Zee"),("zeedier","Zee"),("zeewezen","Zeewezen"),("wier","Wier")): WEAR[slot]=lib.load_asset(DEST+"/M_Brug"+name)
WEAR["schub"]=instance("MI_BrugSchub","M_BrugHuid",{"Maat":380.,"Kracht":1.,"Groef":.62},{"Relief":DEST+"/T_BrugSchub_N"})
WEAR["vacht"]=instance("MI_BrugVacht","M_BrugHuid",{"Maat":300.,"Kracht":.85,"Groef":.80},{"Relief":DEST+"/T_BrugVacht_N"})
SHEETS=("glas","glasvloer","water")      # see-through: not for Nanite


# ------------------------------------------------------------------ models
def import_mesh(file,scale):
    opts=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,automated_import_should_detect_type=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(k,v)
    data=opts.get_editor_property("static_mesh_import_data")
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,import_uniform_scale=scale,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                    vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): data.set_editor_property(k,v)
    return bring(file,opts)
def off(model,want):
    b=model.get_bounding_box()
    return max(abs(g-100.*w) for g,w in zip((b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z),want))


stats={f.stem:json.loads(f.read_text(encoding="utf8")) for f in (ART/"maat").glob("*.json")}      # one file for every part, written with its model
count=0
for name,plan in sorted(stats.items()):
    mesh,path="SM_Bruggen"+name,DEST+"/SM_Bruggen"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],"1")
    if fresh(mesh,mark):
        count+=1; continue
    if lib.does_asset_exist(path) and not lib.delete_asset(path):
        problems.append("%s: the old mesh could not be removed"%mesh); continue
    want=plan["box"]
    model=import_mesh(file,1.)
    if off(model,want)>2.:
        b=model.get_bounding_box()
        span,real=max(b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z),max(want[i+3]-want[i] for i in range(3))*100.
        model=import_mesh(file,real/span)
    miss=off(model,want)
    if miss>2.: problems.append("%s lies %.0f cm from where the plan wants it"%(mesh,miss))
    entries=model.get_editor_property("static_materials")
    n=model.get_editor_property("nanite_settings")
    n.set_editor_property("enabled",not any(s in SHEETS for s in plan["slots"]))
    model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in entries:
        slot=str(e.material_slot_name)
        if not WEAR.get(slot): problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",WEAR[slot])
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    keep(mesh,mark)
    count+=1
    slots,tris=len(entries),model.get_num_triangles(0)
    model=entries=worn=None
    if count%12==0: u.SystemLibrary.collect_garbage()          # 270 models in one go: without this the memory of the machine ran out at the 227th
    u.log("BRUG_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,slots,tris,miss))
for problem in problems: u.log_error("BRUG_FAILED "+problem)
if problems: raise RuntimeError("BRUG_FAILED %d problems"%len(problems))
u.log("BRUG_READY %d"%count)
