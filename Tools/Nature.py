"""The materials of the open world: living ground, leaves that move, windows and lamps that
wake up after dark, and textured skins for everything built from plain shapes.

The models and most textures come from our own library (Content/Generated). A
material is built again only when this file changed, in place, so nothing loses its link.
"""
import hashlib
from pathlib import Path
import unreal as u

HERE=Path(__file__).resolve()
RAW=HERE.parents[1]/"Art"/"Raw"
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]
DEST="/Game/Island"
WORLD="/Game/Generated/Textures/World"
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,3:u.CustomMaterialOutputType.CMOT_FLOAT3}
SKY=lib.load_asset(DEST+"/MPC_Sky")
SEASON=lib.load_asset("/Game/Generated/Materials/MPC_Season")
mat=None
# One more dial next to night, wet and stars: freshly fallen snow.
if "Snow" not in [str(x.get_editor_property("parameter_name")) for x in SKY.get_editor_property("scalar_parameters")]:
    entries=list(SKY.get_editor_property("scalar_parameters"))
    extra=u.CollectionScalarParameter()
    extra.set_editor_property("parameter_name","Snow"); extra.set_editor_property("default_value",0.)
    SKY.set_editor_property("scalar_parameters",entries+[extra])
    lib.save_loaded_asset(SKY)


def begin(name,two_sided=False,shading=None,blend=None,nanite=True):
    """False when this material is already up to date."""
    global mat
    path=DEST+"/"+name
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path)
        if lib.get_metadata_tag(mat,"stamp")==STAMP: return False
        ed.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property("two_sided",two_sided)
    if shading: mat.set_editor_property("shading_model",shading)
    if blend: mat.set_editor_property("blend_mode",blend)
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    if nanite: ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    return True


def end():
    ed.recompile_material(mat)
    lib.set_metadata_tag(mat,"stamp",STAMP)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError(mat.get_name())
    u.log("NATURE "+mat.get_name())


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
def dial(name,source=None): return node("CollectionParameter",collection=source or SKY,parameter_name=name)
def frost():
    """Snow here: what fell from the sky, and what always lies in the high mountains (IslandSim's Snowfield)."""
    return code("""float2 q=(WP.xy*.01+float2(300,2250))/float2(1050,880);
float heart=1.-smoothstep(.62,1.04,length(q));
return max(Fallen,smoothstep(0.,1.,(WP.z*.01-(262.-128.*heart))/62.));""",{"WP":node("WorldPosition"),"Fallen":dial("Snow")},1)
def uv(cm,turn=0.,x="WP.x",y="WP.y"):
    """Top-down coordinates: one tile every `cm`, turned a little so two layers never line up."""
    p=node("WorldPosition")
    return code("float2 p=float2(%s,%s)/%f; float s=sin(%f),c=cos(%f); return float3(p.x*c-p.y*s,p.x*s+p.y*c,0);"%(x,y,cm,turn,turn),{"WP":p})


def flat(v):
    m=node("ComponentMask",r=True,g=True,b=False,a=False)
    link(v,m,"")
    return m


KINDS={"D":u.MaterialSamplerType.SAMPLERTYPE_COLOR,"N":u.MaterialSamplerType.SAMPLERTYPE_NORMAL,"ORM":u.MaterialSamplerType.SAMPLERTYPE_MASKS}


def texture(path,coords,parameter=None):
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("missing "+path)
    n=node("TextureSampleParameter2D" if parameter else "TextureSample",texture=tex)
    if parameter: n.set_editor_property("parameter_name",parameter)
    n.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    mode=tex.get_editor_property("compression_settings")
    srgb=tex.get_editor_property("srgb")
    if mode==u.TextureCompressionSettings.TC_NORMALMAP: kind=KINDS["N"]
    elif mode==u.TextureCompressionSettings.TC_MASKS: kind=KINDS["ORM"]
    else: kind=u.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    n.set_editor_property("sampler_type",kind)
    link(flat(coords),n,"UVs")
    return n


def land(name,channel,coords): return (texture("%s/%s/T_%s_%s"%(WORLD,name,name,channel),coords),"RGB")
def raw(name,coords): return (texture(DEST+"/Scenery/"+name,coords),"RGB")


# Pictures that changed since they were imported come in again, in place.
for picture in ("Water/FlightMist.png",):
    source=HERE.parents[1]/"Art"/"Ready"/picture
    kept=lib.load_asset(DEST+"/Scenery/"+source.stem)
    mark=hashlib.md5(source.read_bytes()).hexdigest()[:12]
    if lib.get_metadata_tag(kept,"picture")==mark: continue
    task=u.AssetImportTask()
    for key,value in {"filename":str(source),"destination_path":DEST+"/Scenery","automated":True,"replace_existing":True,"replace_existing_settings":False,"save":False}.items():
        task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    kept=lib.load_asset(DEST+"/Scenery/"+source.stem)
    lib.set_metadata_tag(kept,"picture",mark)
    if not lib.save_loaded_asset(kept,False): raise RuntimeError(picture)
    u.log("NATURE picture "+source.stem)


# The ground (M_Meadow) and everything that grows on it are made by Land.py.

# ------------------------------------------------------------------ leaves
# Light shines through them and the wind goes through them. Far away they stand still.
WIND="""
float t=View.GameTime;
float h=saturate(L.z/Tall);
float gust=.55+.45*sin(t*.53+WP.x*.00031+WP.y*.00023);
float sway=sin(t*1.15+R*6.28+WP.x*.0011)*h*h*Sway*gust;
float3 flutter=float3(sin(t*4.1+WP.x*.031+WP.z*.017),sin(t*3.7+WP.y*.029),sin(t*5.2+WP.x*.023+WP.y*.027)*.7)*Flutter*(.25+.75*h)*gust;
return float3(sway,sway*.45,0.)+flutter;"""


def wind(tall,sway,flutter):
    return code(WIND,{"WP":node("WorldPosition"),"L":node("LocalPosition"),"R":node("PerInstanceRandom"),
        "Tall":number("Tall",tall),"Sway":number("Sway",sway),"Flutter":number("Flutter",flutter)})


WHITE="/Engine/EngineResources/WhiteSquareTexture"
if begin("M_Leaf",two_sided=True,shading=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE):
    coords=node("TextureCoordinate",coordinate_index=0)
    skin=node("TextureSampleParameter2D",parameter_name="BaseColor",texture=lib.load_asset(WHITE))
    link(coords,skin,"UVs")
    leaf=code("""
float3 c=T*Tint*lerp(1.,V,.85);
float grey=dot(c,float3(.3,.59,.11));
c=lerp(grey.xxx,c,1.02)*Fresh;
c*=lerp(float3(1.1,.99,.8),float3(.84,1.0,.96),frac(R*7.31));
c*=lerp(.82,1.12,frac(R*13.7));
float k=frac(R*23.7)*6.;
float3 bloom=k<1.?float3(.82,.07,.05):k<2.?float3(.16,.26,.85):k<3.?float3(.9,.9,.86):k<4.?float3(.95,.68,.08):k<5.?float3(.9,.3,.52):float3(.45,.2,.72);
c=lerp(c,bloom*saturate(grey*1.7+.2),Petals*smoothstep(.3,.5,grey));
c=lerp(c,dot(c,float3(.3,.59,.11))*float3(.72,.92,1.12),Night*.5);
float cap=saturate(Snow*1.3-.1)*smoothstep(.15,.7,N.z);
c=lerp(c,float3(.86,.9,.97),cap*Bare);
Cap=cap;
return c;""",{"T":(skin,"RGB"),"Tint":colour("Tint",1,1,1),"V":(node("VertexColor"),""),"R":node("PerInstanceRandom"),
        "Fresh":colour("Fresh",1,1,1),"Snow":frost(),"N":node("VertexNormalWS"),"Bare":number("SnowTake",1.),
        "Petals":number("Petals",0.),"Night":dial("Night")},3,{"Cap":1})
    prop((leaf,"return"),MP.MP_BASE_COLOR)
    prop(code("return C*float3(1.04,1.1,.58)*S*lerp(1.,.45,Night);",{"C":(leaf,"return"),"S":number("Through",.5),"Night":dial("Night")}),MP.MP_SUBSURFACE_COLOR)
    prop(number("Roughness",.72),MP.MP_ROUGHNESS)
    prop(number("Specular",.22),MP.MP_SPECULAR)
    prop(wind(1500.,9.,2.4),MP.MP_WORLD_POSITION_OFFSET)
    end()
if begin("M_Frond",two_sided=True,shading=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE):
    tint=colour("Tint",.12,.22,.07)
    c=code("float v=frac(sin(floor(dot(L,float3(.021,.017,.009))*9.)*12.9)*437.5); return T*lerp(.72,1.3,v)*lerp(.86,1.16,R);",
        {"T":tint,"L":node("LocalPosition"),"R":node("PerInstanceRandom")})
    prop(c,MP.MP_BASE_COLOR)
    prop(code("return C*float3(1.1,1.25,.45)*.7;",{"C":c}),MP.MP_SUBSURFACE_COLOR)
    prop(number("Roughness",.55),MP.MP_ROUGHNESS)
    prop(wind(1100.,16.,5.),MP.MP_WORLD_POSITION_OFFSET)
    end()

# ------------------------------------------------------------------ after dark
# A window: dark glass by day. At night a share of the rooms lights up, each in its own
# colour, and every building keeps its own pattern.
if begin("M_Pane"):
    p,up=node("WorldPosition"),node("VertexNormalWS")
    pane=code("""
float along=abs(N.x)>abs(N.y)?WP.y:WP.x;
float2 cell=floor(float2(along/Wide,WP.z/High));
float2 f=frac(float2(along/Wide,WP.z/High));
float3 q=frac(float3(cell.xyx+R*91.7)*float3(.1031,.1030,.0973)); q+=dot(q,q.yxz+33.33);
float3 h=frac((q.xxy+q.yzz)*q.zyx);
float storey=frac(sin(cell.y*12.9898+floor(R*97.)*4.1)*43758.5453);
float share=Share*lerp(.35,1.65,storey);
float on=step(h.x,share);
float3 warm=h.y<.62?float3(1.,.62,.3):h.y<.86?float3(1.,.8,.54):h.y<.95?float3(.7,.85,1.):float3(1.,.42,.2);
float room=lerp(.3,1.2,f.y)*smoothstep(0.,.14,f.x)*smoothstep(1.,.86,f.x);
float lit=.1+1.35*h.z*h.z*h.z+.3*h.z;
float tiny=saturate(max(fwidth(along/Wide),fwidth(WP.z/High))*1.6-.35);
Glow=lerp(warm*on*room*lit,float3(1.,.72,.44)*share*.34,tiny*.75)*Night*Power;
// By day a city of many kinds of glass, each building its own, with blinds here and there.
float3 glass=R<.2?float3(.3,.46,.6):R<.4?float3(.26,.48,.5):R<.55?float3(.52,.4,.28):R<.75?float3(.46,.53,.57):float3(.3,.44,.38);
float blind=step(.86,h.z)*(1.-Night);
Metal=lerp(.82,.15,max(blind,on*Night))*Mirror;
Rough=lerp(.06+.05*h.y,.55,blind);
return lerp(lerp(Tint*.12,float3(.012,.017,.024),.75),lerp(glass*lerp(.8,1.12,h.y),float3(.5,.48,.43),blind),Mirror);""",
        {"WP":p,"N":up,"R":node("PerInstanceRandom"),"Night":dial("Night"),"Tint":colour("Tint",.5,.6,.65),
         "Share":number("Share",.42),"Wide":number("Wide",310.),"High":number("High",330.),"Power":number("Power",1.9),"Mirror":number("Mirror",0.)},3,{"Glow":3,"Metal":1,"Rough":1})
    prop((pane,"return"),MP.MP_BASE_COLOR)
    prop((pane,"Glow"),MP.MP_EMISSIVE_COLOR)
    prop((pane,"Metal"),MP.MP_METALLIC)
    prop((pane,"Rough"),MP.MP_ROUGHNESS)
    prop(number("Specular",.9),MP.MP_SPECULAR)
    end()
# A lamp, a lit shop, a neon sign: a little by day, bright at night.
if begin("M_Bulb"):
    bulb=code("return Tint*lerp(Day,Dark,Night);",{"Tint":colour("Tint",1,.8,.5),"Day":number("Day",.7),"Dark":number("Dark",7.),"Night":dial("Night")})
    prop(bulb,MP.MP_EMISSIVE_COLOR)
    prop(code("return Tint*.25;",{"Tint":colour("Tint",1,.8,.5)}),MP.MP_BASE_COLOR)
    prop(number("Roughness",.45),MP.MP_ROUGHNESS)
    end()

# Words on a sign: paint by day, neon after dark. The text component fills in the font.
if begin("M_Sign",blend=u.BlendMode.BLEND_MASKED,nanite=False):
    font=node("FontSampleParameter",parameter_name="Font",font=lib.load_asset("/Engine/EngineFonts/RobotoDistanceField"),font_texture_page=0)
    ink=node("VertexColor")
    prop(code("return Ink*lerp(.35,Glow,Night);",{"Ink":ink,"Night":dial("Night"),"Glow":number("Glow",5.)}),MP.MP_EMISSIVE_COLOR)
    prop(code("return Ink*.8;",{"Ink":ink}),MP.MP_BASE_COLOR)
    prop(number("Roughness",.5),MP.MP_ROUGHNESS)
    prop((font,"A"),MP.MP_OPACITY_MASK)
    mat.set_editor_property("opacity_mask_clip_value",.5)
    end()
# A frozen pond: deep blue under a polished skin, with white cracks and blown snow.
if begin("M_Ice"):
    ice=code("""
float drift=smoothstep(.5,.78,Broad.r);
float crack=pow(saturate(1.-abs(Fine.r-.46)*9.),3.);
float3 c=lerp(float3(.2,.42,.56),float3(.46,.66,.76),Deep.g);
c=lerp(c,float3(.86,.93,.97),saturate(crack*.55+drift*.8));
Rough=lerp(.07+.16*Deep.r,.7,saturate(drift+crack*.3));
return c;""",{"Broad":raw("aerial_rocks_02_Diffuse",uv(2900,.4)),"Fine":raw("aerial_rocks_02_Diffuse",uv(760,1.)),"Deep":raw("concrete_wall_004_Diffuse",uv(1500,.7))},3,{"Rough":1})
    prop((ice,"return"),MP.MP_BASE_COLOR)
    prop((ice,"Rough"),MP.MP_ROUGHNESS)
    prop(number("Specular",.8),MP.MP_SPECULAR)
    end()

# Lava: a black crust that drifts along and tears open over the fire.
if begin("M_Lava"):
    p=node("WorldPosition")
    drift=lambda span,x,y: code("return float3(WP.xy/%f+float2(%f,%f)*View.GameTime,0);"%(span,x,y),{"WP":p})
    lava=code("""
float n=(A.r*.55+B.r*.45)*1.9-.35;
float tear=smoothstep(.36,.02,n);
float3 fire=lerp(float3(1.,.045,.003),float3(1.,.19,.012),tear*tear);
Glow=fire*(.16+tear*lerp(2.2,2.5,Night))*(.86+.14*sin(View.GameTime*1.7+WP.x*.004));
return lerp(float3(.035,.028,.026),float3(.3,.08,.02),tear);""",
        {"A":raw("aerial_rocks_02_Diffuse",drift(1150.,.012,.007)),"B":raw("aerial_rocks_02_Diffuse",drift(2700.,-.005,.009)),"WP":p,"Night":dial("Night")},3,{"Glow":3})
    prop((lava,"return"),MP.MP_BASE_COLOR)
    prop((lava,"Glow"),MP.MP_EMISSIVE_COLOR)
    prop(number("Roughness",.8),MP.MP_ROUGHNESS)
    end()
# Still water in ponds, basins and streams: dark, with small ripples that catch the sky.
# Off: Tools/Tale.py makes M_Pool (single-layer water) and replaces whatever is there. Rebuilding it here
# first left it "in use", so Tale could not delete it and every package after the first one failed.
if False and begin("M_Pool"):
    p=node("WorldPosition")
    ripple=lambda span,x,y: raw("coast_sand_01_nor_dx",code("return float3(WP.xy/%f+float2(%f,%f)*View.GameTime,0);"%(span,x,y),{"WP":p}))
    prop(code("return normalize(float3(A.xy*.2+B.xy*.26,1.));",{"A":ripple(310.,.03,.012),"B":ripple(820.,-.011,.02)}),MP.MP_NORMAL)
    prop(code("return lerp(float3(.018,.15,.17),float3(.03,.21,.2),saturate(B.r*1.6-.2));",{"B":raw("aerial_rocks_02_Diffuse",uv(1900,.3))}),MP.MP_BASE_COLOR)
    prop(number("Roughness",.07),MP.MP_ROUGHNESS)
    prop(number("Specular",.7),MP.MP_SPECULAR)
    end()

# ------------------------------------------------------------------ the sky
# The dome draws the air itself with the stars behind it. Everything comes from the direction you
# look in, so any sphere will do. It has to be a static mesh: the light of the sky is captured
# from static meshes only, and without the dome that capture is black.
if begin("M_Heaven",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,nanite=False):
    mat.set_editor_property("is_sky",True)
    p=node("WorldPosition")
    tile="""float3 d=normalize(WP); float up=asin(clamp(d.z,-1.,1.));
float2 q=d.xy/max(length(d.xy),1e-5)*(1.-up/1.5707963)*1.5;
return float3(q+float2(%f,%f)*View.GameTime,up);"""
    place=code(tile%(0.,0.),{"WP":p})
    glow=code("return Air+Disc+Star*Stars*smoothstep(.03,.24,Place.z)*lerp(.35,2.6,Twinkle.r);",
        {"Air":node("SkyAtmosphereViewLuminance"),"Disc":node("SkyAtmosphereLightDiskLuminance"),"Star":raw("Stars",place),
         "Stars":dial("Stars"),"Place":place,"Twinkle":raw("aerial_rocks_02_Diffuse",code(tile%(.011,.019),{"WP":p}))})
    prop(glow,MP.MP_EMISSIVE_COLOR)
    end()

# ------------------------------------------------------------------ skins for plain shapes
# The surface is laid over the world, so a box of any size shows bricks of one size.
TRI="""
float3 a=abs(N);
float2 flat2=a.z>max(a.x,a.y)?(a.x>a.y+.04?float2(WP.y,WP.x):WP.xy):(a.x>a.y?float2(WP.y,-WP.z):float2(WP.x,-WP.z));
return float3(flat2.x/SpanX,flat2.y/SpanY,0);"""
if begin("M_Skin"):
    p,up=node("WorldPosition"),node("VertexNormalWS")
    coords=code(TRI,{"WP":p,"N":up,"SpanX":number("SpanX",240.),"SpanY":number("SpanY",240.)})
    d=texture(WORLD+"/paving_flagstone/T_paving_flagstone_D",coords,"D")
    n=texture(WORLD+"/paving_flagstone/T_paving_flagstone_N",coords,"N")
    o=texture(WORLD+"/paving_flagstone/T_paving_flagstone_ORM",coords,"ORM")
    broad=raw("aerial_rocks_02_Diffuse",uv(2300,.4))
    skin=code("""
float3 c=D*Tint*lerp(.84,1.12,saturate(Broad.r*1.8-.2));
float cap=saturate(Snow*1.3-.1)*smoothstep(.5,.8,N.z);
c=lerp(c,float3(.86,.9,.97),cap);
float wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(saturate(O.g*Gloss),.6,cap),.2,wet*.8);
return c*lerp(1.,.62,wet)*lerp(1.,O.r,.7);""",{"D":(d,"RGB"),"O":(o,"RGB"),"Broad":broad,"Tint":colour("Tint",1,1,1),"N":up,
        "Wet":dial("Wet"),"Snow":frost(),"Gloss":number("Gloss",1.)},3,{"Rough":1})
    prop((skin,"return"),MP.MP_BASE_COLOR)
    prop((skin,"Rough"),MP.MP_ROUGHNESS)
    prop((n,"RGB"),MP.MP_NORMAL)
    end()
# Painted things that stand still: brushed, a little uneven, wet in the rain, white in the snow.
if begin("M_Coat"):
    p,up=node("WorldPosition"),node("VertexNormalWS")
    coords=code(TRI,{"WP":p,"N":up,"SpanX":number("SpanX",420.),"SpanY":number("SpanY",420.)})
    coat=code("""
float3 c=Tint*lerp(.82,1.1,saturate(Fine.g*1.7-.12))*lerp(.9,1.08,saturate(Broad.r*1.8-.2));
float cap=saturate(Snow*1.3-.1)*smoothstep(.5,.8,N.z);
float wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(R*lerp(.82,1.2,Fine.r),.6,cap),.22,wet*.8);
return lerp(c,float3(.86,.9,.97),cap)*lerp(1.,.68,wet);""",
        {"Tint":colour("Tint",.7,.7,.7),"Fine":raw("concrete_wall_004_Diffuse",coords),"Broad":raw("aerial_rocks_02_Diffuse",uv(2300,.4)),
         "N":up,"R":number("Roughness",.6),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((coat,"return"),MP.MP_BASE_COLOR)
    prop((coat,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(float3(N.xy*.45,N.z));",{"N":raw("concrete_wall_004_nor_dx",coords)}),MP.MP_NORMAL)
    end()

# Poured concrete: slabs with joints between them, stains where it has lain for years.
if begin("M_Slab"):
    p,up=node("WorldPosition"),node("VertexNormalWS")
    coords=code(TRI,{"WP":p,"N":up,"SpanX":number("SpanX",540.),"SpanY":number("SpanY",540.)})
    slab=code("""
float3 c=dot(D,float3(.3,.5,.2))*float3(1.02,1.04,1.05)*1.36;
c*=lerp(.78,1.1,saturate(Broad.r*1.9-.25));
float2 edge=abs(frac(WP.xy/620.)-.5)*620.;
float line_=step(.75,N.z)*saturate(1.-min(310.-edge.x,310.-edge.y)/5.);
float2 cell=floor(WP.xy/620.);
c*=lerp(1.,lerp(.93,1.05,frac(sin(dot(cell,float2(12.99,78.23)))*43758.5)),step(.75,N.z));
c*=lerp(1.,.45,line_);
float cap=saturate(Snow*1.3-.1)*smoothstep(.5,.8,N.z);
float wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(.8,.6,cap),.18,wet*.8);
return lerp(c,float3(.86,.9,.97),cap)*lerp(1.,.6,wet);""",
        {"D":raw("concrete_wall_004_Diffuse",coords),"Broad":raw("aerial_rocks_02_Diffuse",uv(2600,.4)),"WP":p,"N":up,"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((slab,"return"),MP.MP_BASE_COLOR)
    prop((slab,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(float3(N.xy*.5,N.z));",{"N":raw("concrete_wall_004_nor_dx",coords)}),MP.MP_NORMAL)
    end()
# Circus canvas: broad stripes that run up to the top of a tent, or along an awning.
if begin("M_Stripe"):
    canvas=code("""
float turn=lerp(atan2(L.y,L.x)/6.2831853*Count,L.x/100.*Count,Straight);
float w=max(fwidth(turn)*(abs(fwidth(turn))<.5?1.:0.),.004);
float s=smoothstep(.25-w,.25+w,abs(frac(turn)-.5));
float3 c=lerp(Tint,Second,s)*lerp(.84,1.06,saturate(Broad.r*1.8-.2))*lerp(.9,1.04,abs(sin(turn*6.2831853)));
return lerp(c,float3(.86,.9,.97),saturate(Snow*1.3-.1)*smoothstep(.4,.8,N.z))*lerp(1.,.72,Wet*saturate(N.z));""",
        {"L":node("LocalPosition"),"N":node("VertexNormalWS"),"Tint":colour("Tint",.75,.04,.03),"Second":colour("Second",.86,.82,.72),
         "Count":number("Count",10.),"Straight":number("Straight",0.),"Broad":raw("aerial_rocks_02_Diffuse",uv(900,.4)),"Wet":dial("Wet"),"Snow":frost()})
    prop(canvas,MP.MP_BASE_COLOR)
    prop(code("return C*Night*.16;",{"C":canvas,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(number("Roughness",.74),MP.MP_ROUGHNESS)
    end()

# Asphalt: darker than before, cracks and patches, puddles in the rain, snow at the edges.
for name,source,span,dark in (("M_Avenue","asphalt_02",660.,.44),("M_Tarmac","asphalt_track",1420.,.5)):
    if begin(name):
        p,up=node("WorldPosition"),node("VertexNormalWS")
        road=code("""
float patch=saturate(Broad.r*1.9-.3);
float3 c=D*Dark*lerp(.82,1.16,patch);
c=lerp(dot(c,float3(.33,.34,.33)).xxx*float3(.96,.99,1.05),c,.35);
float soak=Wet*lerp(.5,1.,patch);
float cap=saturate(Snow*1.15-.35+(Fine.r-.5)*.5)*.75;
c=lerp(c*lerp(1.,.86,soak)+float3(.024,.026,.03)*Wet,float3(.8,.85,.92),cap);      // a wet road by day is grey and mirrors: it was nearly black
Rough=lerp(lerp(.82,lerp(.3,.04,patch),Wet),.6,cap);
Level=soak*.85;
return c;""",{"D":raw(source+"_Diffuse",uv(span)),"Broad":raw("aerial_rocks_02_Diffuse",uv(5200,.4)),"Fine":raw("aerial_rocks_02_Diffuse",uv(1300,1.)),
            "Dark":number("Dark",dark),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1})
        prop((road,"return"),MP.MP_BASE_COLOR)
        prop((road,"Rough"),MP.MP_ROUGHNESS)
        prop(code("return normalize(lerp(N,float3(0,0,1),L));",{"N":raw(source+"_nor_dx",uv(span)),"L":(road,"Level")}),MP.MP_NORMAL)
        end()

# One instance per texture set the plain shapes can wear.
SKINS={   # name: (folder, texture, tile in cm, tint)
    "Paving":("World","paving_flagstone",321.,358.,(1.5,1.6,1.82)),
    "Cobble":("World","cobblestone",188.,210.,(1.1,1.05,1.)),
    "Soil":("World","soil_lane",630.,630.,(1.12,.98,.8)),
    "Path":("World","earth_path",540.,540.,(1.1,1.,.85)),
    "Ploughed":("World","field_ploughed",990.,990.,(1.,.9,.78)),
    "Wheat":("World","field_wheat_gold",1080.,1080.,(1.15,1.05,.8)),
    "Rape":("World","field_rapeseed",810.,810.,(1.1,1.1,.8)),
    "Stubble":("World","field_stubble",1080.,1080.,(1.1,1.,.8)),
    "Crop":("World","field_wheat_green",1080.,1080.,(1.,1.2,.8)),
    "Cliff":("World","rock_cliff",540.,540.,(1.1,1.05,1.)),
    "Snow":("World","snow",540.,540.,(1.,1.,1.)),
    "Lawn":("World","grass_flock_a",720.,720.,(.8,1.06,.56)),
    "Gravel":("World","ballast_fine",300.,300.,(1.2,1.12,1.)),
}
FILES={   # from the texture library itself: (tile across, tile up, tint)
    "BrickRed":("brick_red_b",245.,234.,(1.05,1.,1.)),"BrickBuff":("brick_buff",233.,225.,(1.08,1.05,1.)),
    "BrickYellow":("brick_yellow_b",233.,225.,(1.05,1.02,1.)),"BrickPurple":("brick_purple_b",245.,234.,(1.,1.,1.)),
    "Ashlar":("limestone_ashlar",237.,259.,(1.18,1.14,1.06)),"Rubble":("stone_rubble",270.,270.,(1.15,1.1,1.02)),
    "Plaster":("plaster_cream",216.,216.,(1.15,1.13,1.08)),"Ochre":("plaster_ochre",216.,216.,(1.05,1.02,1.)),
    "RoofClay":("roof_tile_clay_b",233.,218.,(1.1,1.02,1.)),"RoofClayDark":("roof_tile_clay_c",233.,218.,(1.,1.,1.)),
    "RoofSlate":("roof_slate_b",252.,259.,(1.05,1.05,1.08)),"Thatch":("thatch",250.,250.,(1.2,1.1,.95)),
    "TimberDark":("timber_dark",190.,180.,(1.2,1.12,1.05)),"Timber":("timber_weathered",200.,190.,(1.15,1.02,.88)),
    "PlanksRed":("planks_painted_red",180.,180.,(1.15,1.,1.)),"PlanksCream":("planks_painted_cream_b",175.,180.,(1.05,1.04,1.)),
    "PlanksGreen":("planks_painted_green_b",180.,180.,(1.05,1.1,1.05)),"PlanksBlue":("planks_painted_blue",180.,180.,(1.05,1.05,1.1)),
    "Bark":("bark_oak",180.,180.,(1.15,1.08,1.)),
}


def ingest(path,name,normal=False,mask=False):
    target=DEST+"/Skins/"+name
    if lib.does_asset_exist(target): return lib.load_asset(target)
    task=u.AssetImportTask()
    for k,v in (("filename",str(path)),("destination_path",DEST+"/Skins"),("destination_name",name),("automated",True),("save",True)):
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    tex=lib.load_asset(target)
    if not tex: raise RuntimeError("import "+str(path))
    if normal:
        tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb",False)
        tex.set_editor_property("flip_green_channel",True)
        lib.save_loaded_asset(tex)
    if mask:
        tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb",False)
        lib.save_loaded_asset(tex)
    return tex


def instance(name,textures,spanx,spany,tint):
    path=DEST+"/Skins/M_"+name
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset("M_"+name,DEST+"/Skins",u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    ed.set_material_instance_parent(item,lib.load_asset(DEST+"/M_Skin"))
    for slot,tex in textures.items(): ed.set_material_instance_texture_parameter_value(item,slot,tex)
    ed.set_material_instance_scalar_parameter_value(item,"SpanX",spanx)
    ed.set_material_instance_scalar_parameter_value(item,"SpanY",spany)
    ed.set_material_instance_vector_parameter_value(item,"Tint",u.LinearColor(*tint,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)


lib.make_directory(DEST+"/Skins")
for name,(folder,source,x,y,tint) in SKINS.items():
    sheets={c:lib.load_asset("/Game/Generated/Textures/%s/%s/T_%s_%s"%(folder,source,source,c)) for c in ("D","N","ORM")}
    if not all(sheets.values()): raise RuntimeError("skin "+name)
    instance(name,sheets,x,y,tint)
LIBRARY=Path("C:/ttd/textures/world")
for name,(source,x,y,tint) in FILES.items():
    if LIBRARY.exists() or lib.does_asset_exist(DEST+"/Skins/T_%s_D"%name):
        instance(name,{"D":ingest(LIBRARY/source/"albedo.png","T_%s_D"%name),"N":ingest(LIBRARY/source/"normal.png","T_%s_N"%name,normal=True),
            "ORM":ingest(LIBRARY/source/"orm.png","T_%s_ORM"%name,mask=True)},x,y,tint)
palm=lib.load_asset(DEST+"/Scenery/SM_Coconut")
if palm and lib.get_metadata_tag(palm,"stamp")!="nanite":
    setup=palm.get_editor_property("nanite_settings")
    setup.set_editor_property("enabled",True)
    palm.set_editor_property("nanite_settings",setup)
    lib.set_metadata_tag(palm,"stamp","nanite")
    lib.save_loaded_asset(palm,False)
    u.log("NATURE palm %d triangles"%palm.get_num_triangles(0))
# The plain paints also go on library models, which are drawn by Nanite.
for name in ("M_Paint","M_Coat"):
    plain=lib.load_asset(DEST+"/"+name)
    if plain and not plain.get_editor_property("used_with_nanite"):
        ed.set_base_material_usage(plain,u.MaterialUsage.MATUSAGE_NANITE)
        ed.recompile_material(plain)
        lib.save_loaded_asset(plain,False)
        u.log("NATURE nanite "+name)
u.log("WESTHAVEN_NATURE_READY")
