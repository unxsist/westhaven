"""The island of blocks in the engine: its little pictures (Art/Blok, made by Tools/blok/plaatjes.py) in one pile, and what they are painted with. All of it goes to /Game/Blok.

What the points of a piece carry (IslandBlokVel.cpp): colour = daylight, and the red, green and blue of the lamps near by, each kept as a root; the first set of coordinates the place on
the picture, the second the number of the picture and how much it waves, the third how much it shines by itself, and a shade of its own for every block with so many metres of water added as stand on it.
"""
import hashlib,inspect
from pathlib import Path
import unreal as u

HERE=Path(__file__).resolve(); ART=HERE.parents[1]/"Art/Blok"; DEST="/Game/Blok"
tools=u.AssetToolsHelpers.get_asset_tools(); lib=u.EditorAssetLibrary; ed=u.MaterialEditingLibrary; MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,2:u.CustomMaterialOutputType.CMOT_FLOAT2,3:u.CustomMaterialOutputType.CMOT_FLOAT3,4:u.CustomMaterialOutputType.CMOT_FLOAT4}
lib.make_directory(DEST); SKY=lib.load_asset("/Game/Island/MPC_Sky"); mat=None
if not SKY: raise RuntimeError("BLOK_FAILED /Game/Island/MPC_Sky is missing")

def digest(*files):
    h=hashlib.md5()
    for f in files: h.update(Path(f).read_bytes())
    return h.hexdigest()[:12]
def picture(file,name,folder,looks):
    path="%s/%s/%s"%(DEST,folder,name) if folder else "%s/%s"%(DEST,name); mark=digest(file)+repr(sorted((k,str(v)) for k,v in looks.items()))
    if lib.does_asset_exist(path):
        tex=lib.load_asset(path)
        if lib.get_metadata_tag(tex,"stamp")==mark: return tex
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=path.rsplit("/",1)[0],destination_name=name,automated=True,replace_existing=True,save=False).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task]); tex=lib.load_asset(path)
    if not tex: raise RuntimeError("BLOK_FAILED import "+str(file))
    for k,v in looks.items(): tex.set_editor_property(k,v)
    lib.set_metadata_tag(tex,"stamp",mark)
    if not lib.save_loaded_asset(tex,False): raise RuntimeError(path)
    return tex
def pile(name,files):
    path=DEST+"/"+name; mark=digest(*files)+"-1"; array=None
    if lib.does_asset_exist(path):
        array=lib.load_asset(path)
        if lib.get_metadata_tag(array,"stamp")==mark: return array
    # Not squeezed: sixteen pixels in a row are few enough, and squeezing them shows.
    parts=[picture(f,"T_Blok"+f.stem,"Bron",dict(srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)) for f in files]
    if not array: array=tools.create_asset(name,DEST,u.Texture2DArray,u.Texture2DArrayFactory())
    array.set_editor_property("source_textures",parts[:1])          # first another list, then the real one: or it keeps what it had (Land.py)
    array.set_editor_property("source_textures",parts)
    for k,v in dict(srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,never_stream=True).items(): array.set_editor_property(k,v)
    array.set_editor_property("source_textures",parts); lib.set_metadata_tag(array,"stamp",mark)
    if not lib.save_loaded_asset(array,False): raise RuntimeError(path)
    u.log("BLOK pile %s %d"%(name,len(parts))); return array

FILES=sorted((ART/"tegel").glob("T*.png"))
if len(FILES)<80: raise RuntimeError("BLOK_FAILED only %d pictures: run Tools/blok/plaatjes.py"%len(FILES))
TEGELS=pile("TA_Blok",FILES)
picture(ART/"T_BlokKaart.png","T_BlokKaart","",dict(srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,lod_group=u.TextureGroup.TEXTUREGROUP_UI,never_stream=True,filter=u.TextureFilter.TF_TRILINEAR))

# ---- making materials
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
    n=node("Custom",code=text,output_type=OUT[width]); entries=[]
    for name in inputs: e=u.CustomInput(); e.set_editor_property("input_name",name); entries.append(e)
    n.set_editor_property("inputs",entries)
    if extra:
        more=[]
        for name,size in extra.items(): o=u.CustomOutput(); o.set_editor_property("output_name",name); o.set_editor_property("output_type",OUT[size]); more.append(o)
        n.set_editor_property("additional_outputs",more)
    for name,source in inputs.items(): link(source,n,name)
    return n
def number(name,value): return node("ScalarParameter",parameter_name=name,default_value=value)
def dial(name): return node("CollectionParameter",collection=SKY,parameter_name=name)
def sheet(): return node("TextureObject",texture=TEGELS,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
RECIPES=[]
def recipe(name,uses=(),helpers=(),**looks):
    """The function under this builds the material `name`; again only when it, or what it uses, changed."""
    def take(make):
        def run():
            global mat
            text=inspect.getsource(make)+"".join(h if isinstance(h,str) else inspect.getsource(h) for h in helpers)+repr(sorted((k,str(v)) for k,v in looks.items()))+repr(uses)
            mark=hashlib.md5(text.encode()).hexdigest()[:12]; path=DEST+"/"+name
            if lib.does_asset_exist(path):
                mat=lib.load_asset(path)
                if lib.get_metadata_tag(mat,"stamp")==mark: return
                ed.delete_all_material_expressions(mat)
            else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
            settings=dict(two_sided=False,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,blend_mode=u.BlendMode.BLEND_OPAQUE,tangent_space_normal=True); settings.update(looks)
            for k,v in settings.items(): mat.set_editor_property(k,v)
            for use in uses: ed.set_base_material_usage(mat,getattr(u.MaterialUsage,"MATUSAGE_"+use))
            make(); ed.recompile_material(mat); lib.set_metadata_tag(mat,"stamp",mark)
            if not lib.save_loaded_asset(mat,False): raise RuntimeError(name)
            u.log("BLOK "+name)
        RECIPES.append(run); return run
    return take

# A pixel stays a crisp little square close by, and far away it melts into its smaller picture: the step from one to the next is as wide as one point of the screen.
PIXEL="""float2 px=UV*16.,at0=floor(px+.5),wide=max(fwidth(px),.0001); float2 uv0=(at0+clamp((px-at0)/wide,-.5,.5))/16.-floor(UV*.9999);
float4 C=TA.SampleGrad(TASampler,float3(uv0,floor(Tegel.x+.5)),ddx(UV)*.7,ddy(UV)*.7);
"""
# What the light on it is: `dag` from the sky, `lampen` from what burns near by. Kept as roots.
LICHT="""float diep_=floor(Eigen.y); Eigen.y-=diep_; float dag=VC.r*VC.r; float3 lampen=float3(VC.gb,VA)*float3(VC.gb,VA); lampen=lerp(dot(lampen,float3(.34,.46,.20)).xxx,lampen,.68);      // the colour of the lamps, but the stone stays stone
"""
def blokpunt(**more):
    punt=node("VertexColor")
    d=dict(TA=sheet(),UV=node("TextureCoordinate",coordinate_index=0),Tegel=node("TextureCoordinate",coordinate_index=1),Eigen=node("TextureCoordinate",coordinate_index=2),VC=(punt,""),VA=(punt,"A"),
        Night=dial("Night"),Lamp=number("Lamp",1.15),LampNacht=number("LampNacht",2.2),Gloed=number("Gloed",1.6),GloedNacht=number("GloedNacht",4.),Diep=number("Diep",.022)); d.update(more); return d
# The colour of the lamps and of what shines by itself, and a hint of blue where no light comes at all: a gallery is dark, but he never walks in black.
# Under water: the deeper the bluer, and by day the light of the waves dances over the bottom, in little squares too.
ONDER="""if(diep_>.5) { float2 q=floor(WP.xy*.08)*.125; float t8=View.GameTime; float golf=1.-abs(sin(q.x*1.9+t8*.8+sin(q.y*1.3-t8*.5)*1.4)+sin(q.y*2.2-t8*.9+sin(q.x*1.1+t8*.6)*1.3))*.75;
C.rgb*=exp(-diep_*float3(.34,.085,.03))*float3(.60,.97,1.05); C.rgb+=C.rgb*smoothstep(.55,1.,golf)*.6*dag*(1.-Night); }
"""
GLOED="""float3 licht=C.rgb*(lampen*lerp(Lamp,LampNacht,Night)+float3(.8,.95,1.3)*Diep*saturate(1.-dag*3.)); licht+=C.rgb*C.rgb*Eigen.x*lerp(Gloed,GloedNacht,Night);
"""
WEER="""float open_=saturate(dag*1.6-.75)*saturate(N.z*2.-1.); float wit=open_*saturate(Snow*1.5-.1)*saturate(1.-diep_); float nat=Wet*saturate(dag*1.4-.3)*(1.-wit);
C.rgb*=lerp(1.,.62,nat); C.rgb=lerp(C.rgb,float3(.86,.91,.98)*(.93+.07*Eigen.y),wit);
"""

@recipe("M_BlokVol",helpers=(blokpunt,PIXEL,LICHT,ONDER,GLOED,WEER))
def vol():
    k=code(PIXEL+LICHT+"C.rgb*=.93+.11*Eigen.y;\n"+WEER+ONDER+GLOED+"""Emis=licht; Ruw=lerp(.93,.42,nat); Ao=saturate(dag*1.15);
return C.rgb*lerp(Schaduw,1.,sqrt(dag));""",blokpunt(N=node("VertexNormalWS"),WP=node("WorldPosition"),Snow=dial("Snow"),Wet=dial("Wet"),Schaduw=number("Schaduw",.10)),3,{"Emis":3,"Ruw":1,"Ao":1})
    prop((k,"return"),MP.MP_BASE_COLOR); prop((k,"Emis"),MP.MP_EMISSIVE_COLOR); prop((k,"Ruw"),MP.MP_ROUGHNESS); prop((k,"Ao"),MP.MP_AMBIENT_OCCLUSION); prop(number("Glans",.28),MP.MP_SPECULAR)

@recipe("M_BlokGaten",two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.42,helpers=(blokpunt,PIXEL,LICHT,GLOED))
def gaten():
    # What grows bends in the wind: not its points but its picture moves, so that its shadow can stay where it was drawn.
    k=code("""float buig=Tegel.y*(1.-UV.y); UV.x+=buig*(.055*sin(View.GameTime*1.7+WP.x*.011+WP.y*.007)+.03*sin(View.GameTime*4.3+WP.x*.02-WP.y*.017));
"""+PIXEL+LICHT+"C.rgb*=.92+.13*Eigen.y; if(Tegel.y>.001) C.rgb*=lerp(C.rgb,1.,.42)*.84;      // it catches the whole sun, so its own colour is a little deeper\n"+GLOED+"""if(Tegel.y>.001) licht+=C.rgb*dag*dag*lerp(float3(.7,.7,.7),float3(.040,.060,.080),Night);      // thin things find no light of the sky in the shade: this is what the grass beside them has
Emis=licht; Gat=C.a; Ao=saturate(dag*1.15); Op=float3(0.,0.,abs(N.z)>.9?Kant:1.);      // what grows takes the light as the grass under it does, on both of its sides: never a black flower against the sun
return C.rgb*lerp(.10,1.,sqrt(dag));""",blokpunt(WP=node("WorldPosition"),N=node("VertexNormalWS"),Kant=node("TwoSidedSign")),3,{"Emis":3,"Gat":1,"Ao":1,"Op":3}); prop((k,"Op"),MP.MP_NORMAL)
    # What throws the shadow of a plant stands a foot further from the sun than what he sees: the shadow falls on the same grass, and no longer on the side of the plant itself.
    schaduw=node("ShadowReplace"); link(code("return float3(0.,0.,0.);",dict(N=node("VertexNormalWS"))),schaduw,"Default")
    link(code("return abs(N.z)>.9?-Zon*28.:float3(0.,0.,0.);",dict(N=node("VertexNormalWS"),Zon=node("SkyAtmosphereLightDirection"))),schaduw,"Shadow"); prop(schaduw,MP.MP_WORLD_POSITION_OFFSET)
    prop((k,"return"),MP.MP_BASE_COLOR); prop((k,"Emis"),MP.MP_EMISSIVE_COLOR); prop((k,"Gat"),MP.MP_OPACITY_MASK); prop((k,"Ao"),MP.MP_AMBIENT_OCCLUSION); prop(number("Ruw",.8),MP.MP_ROUGHNESS); prop(number("Glans",.25),MP.MP_SPECULAR)

@recipe("M_BlokNat",two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,helpers=(blokpunt,PIXEL,LICHT,GLOED))
def nat():
    # Water, in the same little squares: two pictures of it that slide over each other, and foam that glitters on top. It runs down where it falls.
    k=code("""float t9=View.GameTime; float3 M=WP*.01; bool plat=abs(N.z)>.5; float2 q0=plat?M.xy:float2(abs(N.x)>.5?M.y:M.x,-M.z+0.*t9); float2 loop_=plat?float2(.14,.09)*t9:float2(0.,-1.9*t9);
float2 a=floor((q0+loop_)*16.)/16., b=floor((q0*1.3+(plat?float2(-.10,.12)*t9:float2(.3,-2.6*t9)))*16.)/16.; float dak=floor(Tegel.x+.5);
float4 C=TA.SampleLevel(TASampler,float3(frac(a)+.5/16.,dak),max(0.,log2(length(Cam-WP)*.0011))),D=TA.SampleLevel(TASampler,float3(frac(b)+.5/16.,dak),max(0.,log2(length(Cam-WP)*.0011))); C.rgb=lerp(C.rgb,D.rgb,.45);
float schit=smoothstep(plat?.74:.62,.92,dot(C.rgb,float3(.3,.5,.2))*1.25);
"""+LICHT+"""float3 naar=normalize(Cam-WP); float rand=pow(1.-saturate(abs(dot(naar,N))),3.);
// Flat water is a clear blue skin: what lies under it has the colour of its depth already. Falling water is thicker.
if(plat) C.rgb=lerp(float3(.02,.17,.33)+.10*C.rgb,float3(.60,.88,1.),schit*.42); else C.rgb=lerp(C.rgb*float3(.34,.80,1.06),C.rgb,schit*.8);
"""+GLOED+"""Emis=licht*.8+C.rgb*.02; Door=plat?lerp(Dicht,.78,saturate(rand*.9+schit*.30)):lerp(.44,.86,saturate(rand*.8+schit*.35)); Ruw=lerp(.5,.16,saturate(dag*2.))+.25*schit; Spiegel=.24*saturate(dag*1.6-.1);      // no sky to be seen in it under the ground
return C.rgb*lerp(.12,1.,sqrt(dag));""",blokpunt(WP=node("WorldPosition"),N=node("VertexNormalWS"),Cam=node("CameraPositionWS"),Dicht=number("Dicht",.30)),3,{"Emis":3,"Door":1,"Ruw":1,"Spiegel":1})
    prop((k,"return"),MP.MP_BASE_COLOR); prop((k,"Emis"),MP.MP_EMISSIVE_COLOR); prop((k,"Door"),MP.MP_OPACITY); prop((k,"Ruw"),MP.MP_ROUGHNESS); prop((k,"Spiegel"),MP.MP_SPECULAR)

@recipe("M_BlokKruim",uses=("INSTANCED_STATIC_MESHES",))
def kruim():
    # Crumbs: little cubes with a corner of the picture of their block. Their own numbers: which picture, which corner, how light it is there, and how much they shine.
    k=code("""float2 uv=(floor(UV*4.)+.5)/16.+float2(frac(Hoek*4.),floor(Hoek*4.)*.25)*.75; float4 C=TA.SampleLevel(TASampler,float3(uv,floor(Soort+.5)),0); Emis=C.rgb*(Schijn*lerp(1.2,3.,Night)+.05); return C.rgb*lerp(.25,1.,Licht);""",
        dict(TA=sheet(),UV=node("TextureCoordinate"),Night=dial("Night"),Soort=node("PerInstanceCustomData",data_index=0),Hoek=node("PerInstanceCustomData",data_index=1),Licht=node("PerInstanceCustomData",data_index=2),Schijn=node("PerInstanceCustomData",data_index=3)),3,{"Emis":3})
    prop((k,"return"),MP.MP_BASE_COLOR); prop((k,"Emis"),MP.MP_EMISSIVE_COLOR); prop(number("Ruw",.9),MP.MP_ROUGHNESS); prop(number("Glans",.25),MP.MP_SPECULAR)

@recipe("M_BlokPoort",two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def poort():
    # The shimmer in a gate: squares of light that drift inwards. Nearer by it wakes up (Wakker).
    k=code("""float t9=View.GameTime; float2 q=floor(UV*float2(48.,64.)); float2 c=(q+.5)/float2(48.,64.)-.5; float r=length(c*float2(1.,1.33)); float a=atan2(c.y,c.x);
float s=sin(a*3.+r*16.-t9*1.6)+sin(a*2.-r*11.+t9*1.1+1.7)*.8; float2 h=frac(sin(float2(dot(q,float2(127.1,311.7)),dot(q,float2(269.5,183.3))))*43758.5453); float fonkel=smoothstep(.965,1.,h.x*.35+.65*frac(h.y+t9*(.12+.3*h.x)));
float v=saturate(.5+.28*s); float3 kleur=lerp(float3(.10,.42,.95),float3(.62,.22,.95),v); kleur=lerp(kleur,float3(.35,1.,.92),smoothstep(.72,1.,v)); 
Door=saturate(.46+.30*v+fonkel)*lerp(.75,1.,Wakker)*smoothstep(250.,1000.,length(Cam-WP)); return kleur*lerp(.9,1.5,Wakker)*lerp(1.,1.25,Night)+fonkel*float3(1.6,1.9,2.);""",dict(UV=node("TextureCoordinate"),Night=dial("Night"),Wakker=number("Wakker",0.),WP=node("WorldPosition"),Cam=node("CameraPositionWS")),3,{"Door":1})
    prop((k,"return"),MP.MP_EMISSIVE_COLOR); prop((k,"Door"),MP.MP_OPACITY)

@recipe("M_BlokLijn",shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
def lijn():
    prop(code("return lerp(Kleur,Kleur*2.,.5+.5*sin(View.GameTime*4.))*Sterk;",dict(Kleur=(node("VectorParameter",parameter_name="Kleur",default_value=u.LinearColor(.95,.97,1.,1.)),""),Sterk=number("Sterk",1.))),MP.MP_EMISSIVE_COLOR)
    # Three centimetres thick from three metres on; closer by it gets thinner, or it would be a beam before his own eyes.
    prop(code("return N*2.12*(clamp(length(Cam-WP)/300.,.12,1.)-1.);",dict(N=node("VertexNormalWS"),WP=node("WorldPosition"),Cam=node("CameraPositionWS"))),MP.MP_WORLD_POSITION_OFFSET)

@recipe("M_BlokSpook",shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,helpers=(PIXEL,))
def spook():
    # Where the block in his hand would come: its own picture, see-through, breathing.
    k=code(PIXEL+"Door=C.a*(.30+.12*sin(View.GameTime*5.))*Sterk; return C.rgb*lerp(.9,.5,Night)+.06;",dict(TA=sheet(),UV=node("TextureCoordinate",coordinate_index=0),Tegel=node("TextureCoordinate",coordinate_index=1),Night=dial("Night"),Sterk=number("Sterk",1.)),3,{"Door":1})
    prop((k,"return"),MP.MP_EMISSIVE_COLOR); prop((k,"Door"),MP.MP_OPACITY)

@recipe("M_BlokLos",uses=("INSTANCED_STATIC_MESHES",),helpers=(PIXEL,WEER))
def los():
    # A block that lies by itself, of the road that comes up before the block car. Its own numbers: the picture on top, the one on its sides, a shade of its own, and how much it shines at night.
    k=code("float dag=1.,diep_=0.; float2 Tegel=float2(N.z>.5?Boven:Zij,0.),Eigen=float2(0.,Tint);\n"+PIXEL+"C.rgb*=.93+.11*Eigen.y;\n"+WEER+"""Emis=C.rgb*Schijn*Night*.55; Ruw=lerp(.93,.42,nat); return C.rgb;""",
        dict(TA=sheet(),UV=node("TextureCoordinate"),N=node("VertexNormalWS"),Snow=dial("Snow"),Wet=dial("Wet"),Night=dial("Night"),Boven=node("PerInstanceCustomData",data_index=0),Zij=node("PerInstanceCustomData",data_index=1),Tint=node("PerInstanceCustomData",data_index=2),Schijn=node("PerInstanceCustomData",data_index=3)),3,{"Emis":3,"Ruw":1})
    prop((k,"return"),MP.MP_BASE_COLOR); prop((k,"Emis"),MP.MP_EMISSIVE_COLOR); prop((k,"Ruw"),MP.MP_ROUGHNESS); prop(number("Glans",.28),MP.MP_SPECULAR)

@recipe("M_BlokLak",uses=("NANITE",))
def lak():
    # The coat of the block car and the block robot: the colour he chose, in the little squares that are painted on its points (Tools/wagens/acht.py).
    prop(code("return pow(max(VC,0.),2.2)*Tint*Meer;",dict(VC=(node("VertexColor"),""),Tint=(node("VectorParameter",parameter_name="Tint",default_value=u.LinearColor(.03,.21,.67,1.)),""),Meer=number("Meer",1.))),MP.MP_BASE_COLOR)
    prop(number("Ruw",.42),MP.MP_ROUGHNESS); prop(number("Glans",.5),MP.MP_SPECULAR)

@recipe("M_BlokWolk",uses=("INSTANCED_STATIC_MESHES",))
def wolk():
    prop(code("return float3(.93,.95,.98);",dict(N=node("VertexNormalWS"))),MP.MP_BASE_COLOR); prop(number("Ruw",1.),MP.MP_ROUGHNESS); prop(number("Glans",.1),MP.MP_SPECULAR)
    prop(code("return float3(.62,.72,.88)*lerp(Licht,.012,Night)*(1.-.35*saturate(N.z));",dict(N=node("VertexNormalWS"),Night=dial("Night"),Licht=number("Licht",.42))),MP.MP_EMISSIVE_COLOR)

for run in RECIPES: run()
u.log("BLOK_READY %d pictures, %d materials"%(len(FILES),len(RECIPES)))
