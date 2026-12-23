"""The towns: pictures, materials and models of streets, shops and houses (Art/Stad, made by Tools/stad) in /Game/Island/Stad.
Runs inside the Unreal editor, after ImportShip.py (it uses the plain textures and the leaves of the ship):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/StadArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: STAD_TEXTURE, STAD_MATERIAL, STAD_MESH, STAD_READY; anything wrong says STAD_FAILED and raises at the end."""
import hashlib
import inspect
import json
from pathlib import Path
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/"Art"/"Stad"
DEST="/Game/Island/Stad"
SKINS="/Game/Island/Skins"
SHIP="/Game/Ship"
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,2:u.CustomMaterialOutputType.CMOT_FLOAT2,3:u.CustomMaterialOutputType.CMOT_FLOAT3}
SKY=lib.load_asset("/Game/Island/MPC_Sky")
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Island"/"Stad"
lib.make_directory(DEST)
content.mkdir(parents=True,exist_ok=True)
marks_file=content/"StadArt.json"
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
    if not paths: raise RuntimeError("STAD_FAILED import "+str(file))
    return lib.load_asset(paths[0])


for f in sorted((ART/"Tex").glob("T_Stad*.*")):
    mark=digest(f)
    if fresh(f.stem,mark): continue
    item=bring(f)
    if f.stem.endswith("_N"):
        item.set_editor_property("srgb",False)
        item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
    elif any(k in f.stem for k in ("Ruit","Bord","Affiche")): item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7)
    elif "Sneeuwgrens" in f.stem:
        for k,v in dict(srgb=False,compression_settings=u.TextureCompressionSettings.TC_GRAYSCALE,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP).items(): item.set_editor_property(k,v)
    lib.save_loaded_asset(item,False)
    keep(f.stem,mark)
    u.log("STAD_TEXTURE "+f.stem)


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
def frost():
    """Snow here: what fell from the sky, and what always lies in the snow country and high up (IslandSim's Snowline, as a picture: Tools/gevel/sneeuwgrens.cpp)."""
    where=lib.load_asset("/Game/Island/Stad/T_StadSneeuwgrens")
    if not where: raise RuntimeError("STAD_FAILED missing T_StadSneeuwgrens")          # without it every street and front turns into the engine's grey squares
    line=node("TextureObject",texture=where,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    return code("""float line_=Line.SampleLevel(LineSampler,(WP.xy*.01+float2(6400,4900))/float2(12800,9800),0).r*900.-100.;
return max(Fallen,smoothstep(0.,1.,(WP.z*.01-line_)/62.));""",{"WP":node("WorldPosition"),"Line":line,"Fallen":dial("Snow")},1)
def custom(index,default):
    return node("PerInstanceCustomData",data_index=index,const_default_value=default)
def flat(v):
    m=node("ComponentMask",r=True,g=True,b=False,a=False)
    link(v,m,"")
    return m
def texture(path,coords=None,parameter=None,slope=None):
    """slope: coordinates whose change over the screen picks the size, for coordinates that jump."""
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("STAD_FAILED missing "+path)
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
            if not slot: raise RuntimeError("STAD_FAILED no input %s in %s"%(want,names))
            link(source,n,slot)
    if coords: link(coords,n,"UVs" if "UVs" in [str(x) for x in ed.get_material_expression_input_names(n)] else "Coordinates")
    return n
def own(name,coords=None,**more): return (texture("%s/T_Stad%s"%(DEST,name),coords,**more),"RGB")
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
HELPERS=digest(*[inspect.getsource(f) for f in (node,code,frost,texture,down,tri)],TRI)
def make(name):
    global mat
    f,settings=BOOK[name]
    mark=digest(HELPERS,inspect.getsource(f),*[text for key,text in (("STREETS",globals().get("STREETS","")),("ROOM",globals().get("ROOM",""))) if key in inspect.getsource(f)],sorted((k,str(v)) for k,v in settings.items()))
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
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("STAD_FAILED "+name)
    keep(name,mark)
    u.log("STAD_MATERIAL "+name)
    return mat


def painted():
    """The colour on the corners of a model, made linear, and how much it shines."""
    vc=node("VertexColor")
    return code("Shine=saturate(1.-A); return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Shine":1})


@material("M_StadVast")
def _():
    """Everything solid of the kit: a plain texture under the painted colour. Shines at night where the paint says so, and a lettered sign a little by day too (Dayglow)."""
    c=painted(); up=node("VertexNormalWS")
    d,n,m=texture(SHIP+"/T_ShipPaint_D",None,"Map"),texture(SHIP+"/T_ShipPaint_N",None,"Bump"),texture(SHIP+"/T_ShipPaint_M",None,"Packed")
    s=code("""
float3 c=D*C;
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z)*(1.-Shine);
float wet=Wet*saturate(N.z+.35)*(1.-cap);
Rough=lerp(lerp(saturate(M.g*Gloss),.6,cap),.16,wet*.75);
Glow=C*Shine*(Night*Power+Day);
return lerp(c,float3(.86,.9,.97),cap)*lerp(1.,.72,wet);""",{"D":(d,"RGB"),"C":(c,"return"),"Shine":(c,"Shine"),"M":(m,"RGB"),"N":up,"Wet":dial("Wet"),"Snow":frost(),
        "Night":dial("Night"),"Gloss":number("Rough",1.),"Power":number("Glow",0.),"Day":number("Dayglow",0.)},3,{"Rough":1,"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR)
    prop((n,"RGB"),MP.MP_NORMAL); prop((m,"R"),MP.MP_AMBIENT_OCCLUSION); prop(number("Metal",0.),MP.MP_METALLIC)


@material("M_StadGevel")
def _():
    """The wall of a house. The game gives each house a number (custom data 0): brick or plaster in one of sixteen colours."""
    up=node("VertexNormalWS"); p=node("WorldPosition")
    bd,bn=texture(SKINS+"/T_BrickBuff_D",tri(233.,225.)),texture(SKINS+"/T_BrickBuff_N",tri(233.,225.))
    sd,sn=own("Stuc_D",tri(300.,300.)),own("Stuc_N",tri(300.,300.))
    broad=texture(NOISE,down(2300.,.4))
    w=code("""
static const float3 Hue[16]={float3(.50,.13,.075),float3(.60,.27,.12),float3(.78,.60,.36),float3(.33,.10,.075),float3(.70,.42,.22),float3(.86,.80,.68),float3(.42,.17,.13),float3(.62,.50,.38),
 float3(.90,.80,.58),float3(.82,.42,.30),float3(.45,.62,.66),float3(.90,.66,.26),float3(.52,.66,.46),float3(.88,.86,.82),float3(.86,.55,.50),float3(.36,.46,.62)};
int k=int(Pick+.5); if(Pick<-.5) k=int(R*15.99);
k=clamp(k,0,15);
Brick=k<8?1.:0.;
float lum=dot(B,float3(.3,.55,.15))/.30;
float3 brick=Hue[k]*lerp(.35,1.5,saturate(lum*.62))*lerp(.88,1.1,frac(sin(dot(floor(float2(WP.x+WP.y,WP.z)/7.5),float2(12.9,78.2)))*43758.5));
float3 joint=float3(.55,.50,.44);
brick=lerp(joint*.7,brick,smoothstep(.45,.85,lum));
float3 stuc=Hue[k]*S/.68;
float3 c=lerp(stuc,brick,Brick)*lerp(.84,1.08,saturate(Broad.r*1.8-.2));
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z);
float wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(.86,.6,cap),.25,wet*.8);
return lerp(c,float3(.86,.9,.97),cap)*lerp(1.,.68,wet);""",{"Pick":custom(0,-1.),"R":node("PerInstanceRandom"),"B":(bd,"RGB"),"S":sd,"Broad":(broad,"RGB"),"WP":p,"N":up,"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Brick":1})
    prop((w,"return"),MP.MP_BASE_COLOR); prop((w,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(float3(S.xy*.6,S.z),B,K));",{"S":sn,"B":(bn,"RGB"),"K":(w,"Brick")}),MP.MP_NORMAL)


def view():
    """From the glass to the eye, along the picture and out of the wall."""
    t=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    link(node("CameraVectorWS"),t,"")
    return t


ROOM="""
float3 r=float3(-V.xy,max(.06,V.z));
float2 S=float2(Wide,High), p=(UV-.5)*S;
float2 e=select(abs(r.xy)<1e-4,float2(1e-4,1e-4),r.xy);
float2 t2=(S*.5*sign(e)-p)/e;
float t=min(min(t2.x,t2.y),Deep/r.z);
float3 h=float3(p+r.xy*t,r.z*t);
float2 q=h.xy*(Eye/(Eye+h.z))/S+.5;
"""


@material("M_StadRuit")
def _():
    """A shop window: one painting of the inside, folded into a room behind the glass, so it shifts when he walks past."""
    uv,v=node("TextureCoordinate"),view()
    q=code(ROOM+"return q;",{"V":v,"UV":uv,"Wide":number("Wide",6.84),"High":number("High",3.17),"Deep":number("Deep",3.4),"Eye":number("Eye",5.)},2)
    d=texture(DEST+"/T_StadRuit01_D",q,"Map",uv)
    f=code("return pow(1.-saturate(V.z),4.);",{"V":v},1)
    prop(code("return D*.22*(1.-F);",{"D":(d,"RGB"),"F":f}),MP.MP_BASE_COLOR)
    prop(code("return D*lerp(Day,Dark,Night)*(1.-.7*F);",{"D":(d,"RGB"),"F":f,"Day":number("Day",1.1),"Dark":number("Dark",2.6),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.05),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)


@material("M_StadKamer")
def _():
    """The rooms above the shops: every window looks into one of the furnished rooms of the ship, with a depth of its own."""
    uv,v,p=node("TextureCoordinate"),view(),node("WorldPosition")
    vc=node("VertexColor")
    q=code(ROOM+"""
float n=frac(sin(dot(floor(float3(IP.xy*.013,IP.z*.0071)),float3(12.9898,78.233,37.719))+(1.-A)*41.3)*43758.5453);
Hash=frac(n*57.31+A*3.7);
float k=floor(n*30.);
float2 cell=k<28.?float2(fmod(k,7.),floor(k/7.)):float2(7.,k-28.);
return (cell+clamp(q,.0,1.)*float2(.9,.9)+.05)/8.;""",{"V":v,"UV":uv,"IP":node("ObjectPositionWS"),"A":(vc,"A"),"Wide":number("Wide",1.5),"High":number("High",2.),"Deep":number("Deep",2.6),"Eye":number("Eye",3.6)},2,{"Hash":1})
    small=code("return UV*.11;",{"UV":uv},2)
    d=texture(SHIP+"/T_ShipCabin_D",(q,"return"),None,small)
    f=code("return pow(1.-saturate(V.z),4.);",{"V":v},1)
    prop(code("return D*.25+float3(.012,.018,.026);",{"D":(d,"RGB")}),MP.MP_BASE_COLOR)
    prop(code("""float on=step(H,.62);
float3 warm=lerp(float3(1.15,.86,.55),float3(.95,1.,1.1),step(.52,H)*on);
return D*lerp(.55,lerp(.03,3.4*(.6+H),on),Night)*lerp(float3(1,1,1),warm,Night)*(1.-.7*F);""",{"D":(d,"RGB"),"F":f,"H":(q,"Hash"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.04),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR)


@material("M_StadLicht")
def _():
    """Bulbs and lines of light: a little by day, bright after dark."""
    c=painted()
    prop((c,"return"),MP.MP_BASE_COLOR); prop(node("Constant",r=.4),MP.MP_ROUGHNESS)
    prop(code("return C*lerp(Day,Dark,Night);",{"C":(c,"return"),"Day":number("Day",.12),"Dark":number("Dark",9.),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_StadPlaat")
def _():
    """Posters and paintings: one sheet with many, each copy its own (custom data 1, or by chance)."""
    uv=node("TextureCoordinate")
    q=code("""float k=Pick<-.5?floor(R*Count*.999):fmod(Pick,Count);
return (float2(fmod(k,Across),floor(k/Across))+clamp(UV,.004,.996))/float2(Across,Down)*Part;""",{"UV":uv,"Pick":custom(1,-1.),"R":node("PerInstanceRandom"),
        "Count":number("Count",6.),"Across":number("Across",3.),"Down":number("Down",2.),"Part":colour("Part",.99976,1.,1.)},2)
    small=code("return UV/float2(Across,Down);",{"UV":uv,"Across":number("Across",3.),"Down":number("Down",2.)},2)
    d=texture(DEST+"/T_StadAffiche_D",q,"Map",small)
    prop((d,"RGB"),MP.MP_BASE_COLOR); prop(number("Roughness",.45),MP.MP_ROUGHNESS)
    prop(code("return D*lerp(Day,Dark,Night);",{"D":(d,"RGB"),"Day":number("Day",.12),"Dark":number("Dark",1.6),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_StadScherm")
def _():
    """A wall of lights that shows one picture after another, sliding, fading or in tiles; up close you see its lamps."""
    uv=node("TextureCoordinate")
    q=code("""
float beat=T/5.5+R*10.; float k=floor(beat), f=frac(beat);
float way=fmod(k,3.);
float go=smoothstep(.86,1.,f);
if(way>1.5) { float2 g=floor(UV*float2(12.,6.)); go=step(frac(sin(dot(g,float2(12.9,78.2)))*43758.5),saturate((f-.84)/.15)); }
float2 a=UV; float w=0.;
if(way<.5) { a.x+=go; w=step(1.,a.x); a.x=frac(a.x); }
else if(way<1.5) { a.y+=go; w=step(1.,a.y); a.y=frac(a.y); }
else w=go;
float n=fmod(k*3.+w*3.,10.);
return (float2(fmod(n,2.),floor(n/2.))+clamp(a,.004,.996))*float2(.5,.19995);""",{"UV":uv,"T":node("Time"),"R":node("PerInstanceRandom")},2)
    small=code("return UV*float2(.5,.2);",{"UV":uv},2)
    d=texture(DEST+"/T_StadBord_D",q,None,small)
    glow=code("""
float2 g=UV*float2(Lamps,Lamps*.5), f=frac(g)-.5;
float far=saturate(max(fwidth(g.x),fwidth(g.y))*1.6-.2);
float dot_=lerp(smoothstep(.5,.28,length(f))*1.7,1.,far);
return D*dot_*lerp(Day,Dark,Night);""",{"D":(d,"RGB"),"UV":uv,"Lamps":number("Lamps",420.),"Day":number("Day",1.9),"Dark":number("Dark",3.2),"Night":dial("Night")})
    prop(code("return float3(.01,.01,.012);",{}),MP.MP_BASE_COLOR); prop(glow,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.3),MP.MP_ROUGHNESS)


# The plan of both cities, the same as District() draws: streets every 92 m, every third one wide, the boulevard in the middle.
STREETS="""
float2 P=WP.xy*.01;
float2 u_=(P-float2(P.x<0.?-2070.:2210.,-90.))/92.;
float2 k_=floor(u_+.5), d=(u_-k_)*92.;
float wx=fmod(abs(k_.x),3.)<.5?11.5:8., wy=abs(k_.y)<.5?11.7:(fmod(abs(k_.y),3.)<.5?11.5:8.);
#define H1(a) frac(sin(dot(a,float2(12.9898,78.233)))*43758.5453)
"""


@material("M_StadStraat")
def _():
    """The streets of the two cities. Lines, crossings, arrows, cycle paths, manholes, drains, patches and cracks are all
    drawn here from the place on the map, so nothing lies on top of the road and nothing flickers."""
    p=node("WorldPosition")
    a_d,a_n=own("Asfalt_D",down(420.)),own("Asfalt_N",down(420.))
    old=texture("/Game/Island/Scenery/asphalt_02_Diffuse",down(700.,.3))
    broad,fine=texture(NOISE,down(5200.,.4)),texture(NOISE,down(900.,1.))
    s=code(STREETS+"""
bool ns=abs(d.x)<wx, ew=abs(d.y)<wy, cross_=ns&&ew;
// a: metres to the right of whoever looks along the street, b: metres from the edge of the crossing, g: along the street
bool along=ns&&!ew;
float a=along?d.x:d.y, half_=along?wx:wy, b=along?abs(d.y)-wy:abs(d.x)-wx, g=along?P.y:P.x;
float near_=along?(a*d.y>0.?1.:0.):(a*d.x<0.?1.:0.);     // on the side that comes up to the crossing
float w=max(length(fwidth(P)),.006), A=abs(a);
#define LINE(v,m,h) saturate((h-abs((v)-(m)))/w+.5)
#define SPAN(v,lo,hi) (saturate(((v)-(lo))/w+.5)*saturate(((hi)-(v))/w+.5))
float noise=saturate(Fine.g*1.9-.28), wide=saturate(Broad.r*1.9-.3);
bool main_=!along && wy>11.6, big=half_>11.;
float lane=main_?(A>5.35?7.53:3.18):3.12;
float in_=A-lane;
// --- the asphalt itself
float3 c=D*lerp(float3(.45,.465,.50),float3(.58,.595,.625),wide)*lerp(.86,1.12,noise);
c=lerp(c,O*float3(.60,.615,.66),smoothstep(.35,.8,wide)*.55);
float track=cross_?0.:exp(-pow((abs(in_)-.82)/.30,2.))*(big||A<6.?1.:0.);
c*=1.-.16*track;
c*=1.-.12*exp(-pow(in_/.35,2.))*(cross_?0.:1.);
// patches where the road was opened, with a seam of tar round them
float2 cell=float2(floor(g/9.),floor((a+20.)/3.4));
float h=H1(cell+k_*7.);
if(!cross_ && h<.17) {
    float2 f=float2(frac(g/9.)*9.,frac((a+20.)/3.4)*3.4), s_=float2(2.2+h*28.,1.4+H1(cell+3.)*1.6), m=abs(f-s_*.5-float2(.4,.2))-s_*.5;
    float e=max(m.x,m.y);
    c=lerp(c,c*lerp(.62,1.35,H1(cell+9.)),saturate(-e/w+.5));
    c=lerp(c,float3(.018,.018,.02),LINE(e,0.,.035)*.85);
}
// long seams between the lanes, cracks here and there
c=lerp(c,float3(.022,.022,.024),LINE(A,big?5.62:.42,.018)*step(.25,noise)*(cross_?0.:.7));
float2 cp=P*.38+float2(noise,wide)*1.1, ci=floor(cp); float2 best=float2(0.,9.);
[branch] if(wide>.52 && noise>.3 && w<.05) { best=9.; [loop] for(int i=0;i<9;i++) { float2 o=float2(i%3-1,i/3-1), r=o+float2(H1(ci+o),H1(ci+o+17.))-frac(cp); float q=dot(r,r); if(q<best.x) { best.y=best.x; best.x=q; } else if(q<best.y) best.y=q; } }
float crack=saturate(1.-(sqrt(best.y)-sqrt(best.x))/.022)*smoothstep(.52,.8,wide)*step(.3,noise)*saturate((.05-w)/.02);
c*=1.-.72*crack;
// oil under where the cars wait, and black streaks of tyres
float wait=near_*SPAN(b,5.8,24.)*(cross_?0.:1.);
c*=1.-.45*wait*exp(-pow(in_/.42,2.))*smoothstep(.35,.75,noise);
float skid=near_*smoothstep(17.,8.,b)*step(5.6,b)*saturate((.10-abs(abs(in_)-.80))/.05)*step(.55,H1(k_+float2(along,near_)*3.))*(cross_?0.:1.);
c*=1.-.55*skid*lerp(.5,1.,noise);
Rough=lerp(.86,.70,track);
// --- red cycle paths on the wide streets
float path0=main_?9.42:8.45, path1=main_?11.34:11.12;
float pa=0.;
if(cross_) { float ax=abs(d.x),ay=abs(d.y);
    if(wy>11.) pa=max(pa,SPAN(ay,wy>11.6?9.42:8.45,wy>11.6?11.34:11.12)*step(.42,frac(P.x*.5))); if(wx>11.) pa=max(pa,SPAN(ax,8.45,11.12)*step(.42,frac(P.y*.5))); }
else if(big) pa=SPAN(A,path0,path1);
float3 red=D*float3(.62,.115,.07)*lerp(.85,1.15,noise);
c=lerp(c,red,pa*.93); Rough=lerp(Rough,.8,pa);
// --- paint
float paint=0.;
if(!cross_) {
    float free=step(5.9,b);
    if(main_) { paint=max(paint,(LINE(A,.17,.07))*free); paint=max(paint,LINE(A,5.35,.075)*free*step(frac(g/9.),.34)); }
    else paint=max(paint,LINE(a,0.,.075)*free*(b<16.?1.:step(frac(g/6.),.5)));
    if(big) { paint=max(paint,LINE(A,path0-.14,.06)*free*step(frac(g/2.),.6)); }
    paint=max(paint,LINE(A,half_-.42,.05)*step(5.9,b)*(big?0.:1.));
    // zebra: broad bars along the street
    float zebra=SPAN(b,1.3,4.5)*step(A,half_-.7)*SPAN(frac(a*.92+.25)/.92,0.,.54);
    paint=max(paint,zebra);
    // the line to stop at
    paint=max(paint,near_*SPAN(b,5.35,5.85)*SPAN(A,.28,big?path0-.25:half_-.5));
    // arrows for the lanes
    float t=(b-9.)/4.6, l=abs(in_);
    if(near_>.5 && t>0. && t<1. && A<9.3) paint=max(paint,saturate((t<.36?t*1.35-l:.085-l)/w+.5));
    // a bicycle on the red path, every block twice
    if(pa>0. && frac(g/46.+.25*near_)<.06) { float2 e=float2(frac(g/46.+.25*near_)*46.-1.4,A-(path0+path1)*.5)*float2(1.,1.); e.x*=1.; 
        float o1=abs(length(e-float2(-.62,0.))-.36),o2=abs(length(e-float2(.62,0.))-.36);
        float fr=min(abs(e.y+.0)+max(0.,abs(e.x)-.62)*4.,abs(e.y-.38)+max(0.,abs(e.x-.05)-.42)*4.); 
        float s1=abs((e.x+.62)*.55-(e.y)*.83)+max(0.,abs(e.y-.2)-.2)*4., s2=abs((e.x-.62)*.6+(e.y)*.8)+max(0.,abs(e.y-.2)-.2)*4.;
        paint=max(paint,saturate((.055-min(min(o1,o2),min(fr,min(s1,s2))))/w+.5)); }
}
float worn=smoothstep(.16,.5,noise+.28-.30*track-.12*wide);
paint*=lerp(.18,1.,worn);
c=lerp(c,float3(.74,.75,.73)*lerp(.8,1.05,D.g*1.6),paint); Rough=lerp(Rough,.55,paint);
// --- the gutter with its drains, and manholes
if(!cross_) {
    float gut=saturate((A-half_+.36)/w+.5);
    float3 gc=D*float3(.72,.71,.68)*lerp(.9,1.05,H1(floor(g/.6)+k_.x))*(1.-.6*LINE(frac(g/.6)*.6,.0,.012));
    c=lerp(c,gc,gut); c*=1.-.35*LINE(A,half_-.36,.014);
    float dg=abs(frac(g/23.)*23.-9.); 
    if(A>half_-.56 && dg<.5) { float bars=step(.45,frac(A/.07)); float in2=SPAN(A,half_-.54,half_-.06)*SPAN(dg,-1.,.42);
        c=lerp(c,lerp(float3(.006,.006,.007),float3(.10,.10,.11),bars),in2); Rough=lerp(Rough,.45,in2); }
    float2 mc=float2(floor(g/31.),step(0.,a)); float mh=H1(mc+k_*3.1);
    float2 mp=float2(frac(g/31.)*31.-6.-mh*18.,A-(lane+(mh-.5)*2.4));
    float mr=length(mp);
    if(mr<.40 && mh>.25) { float ringd=SPAN(mr,.27,.30); float2 mq=abs(frac(mp*9.)-.5); float stud=step(.28,max(mq.x,mq.y))*step(mr,.26);
        float3 iron=lerp(float3(.075,.07,.066),float3(.16,.15,.14),max(ringd,stud)); c=lerp(c,iron,saturate((.36-mr)/w+.5)); c*=1.-.6*LINE(mr,.37,.012); Rough=lerp(Rough,.42,step(mr,.36)); }
}
// --- rain and snow
float soak=Wet*lerp(.45,1.,wide);
float pool=Wet*saturate(smoothstep(.62,.9,wide)+(cross_?0.:smoothstep(half_-1.3,half_-.3,A)*.6)-.35*track*0.);
float cap=saturate(Snow*1.2-.3-track*.8+(noise-.5)*.5)*.8;
c=lerp(c*lerp(1.,.46,soak),float3(.8,.85,.92),cap);
Rough=lerp(lerp(Rough,lerp(.26,.035,saturate(pool*1.3)),Wet),.6,cap);
Level=max(pool,paint*.4);
return c;""",{"WP":p,"D":a_d,"O":(old,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(N,float3(0,0,1),saturate(L)));",{"N":a_n,"L":(s,"Level")}),MP.MP_NORMAL)


@material("M_StadWeg")
def _():
    """Every other road on the map: asphalt with patches, seams of tar, cracks and drying puddles. Its lines lie on top."""
    p=node("WorldPosition")
    a_d,a_n=own("Asfalt_D",down(420.)),own("Asfalt_N",down(420.))
    old=texture("/Game/Island/Scenery/asphalt_02_Diffuse",down(700.,.3))
    broad,fine=texture(NOISE,down(5200.,.4)),texture(NOISE,down(900.,1.))
    s=code("""
#define H1(q) frac(sin(dot(q,float2(127.1,311.7)))*43758.5453)
float2 P=WP.xy*.01;
float w=max(length(fwidth(P)),.006);
float noise=saturate(Fine.g*1.9-.28), wide=saturate(Broad.r*1.9-.3);
float3 c=D*lerp(float3(.45,.46,.485),float3(.59,.595,.61),wide)*lerp(.86,1.12,noise);
c=lerp(c,O*float3(.62,.625,.66),smoothstep(.35,.8,wide)*.6);
float2 cell=floor(P/float2(8.4,7.6)), f=(P/float2(8.4,7.6)-cell)*float2(8.4,7.6);
float h=H1(cell);
if(h<.22) {
    float2 s_=float2(1.6+h*22.,1.2+H1(cell+3.)*3.2), m=abs(f-s_*.5-float2(.5,.6))-s_*.5;
    float e=max(m.x,m.y);
    c=lerp(c,c*lerp(.62,1.3,H1(cell+9.)),saturate(-e/w+.5));
    c=lerp(c,float3(.018,.018,.02),saturate((.035-abs(e))/w+.5)*.85);
}
float2 cp=P*.36+float2(noise,wide)*1.1, ci=floor(cp); float2 best=float2(0.,9.);
[branch] if(wide>.45 && noise>.3 && w<.05) { best=9.; [loop] for(int i=0;i<9;i++) { float2 o=float2(i%3-1,i/3-1), r=o+float2(H1(ci+o),H1(ci+o+17.))-frac(cp); float q=dot(r,r); if(q<best.x) { best.y=best.x; best.x=q; } else if(q<best.y) best.y=q; } }
float crack=saturate(1.-(sqrt(best.y)-sqrt(best.x))/.022)*smoothstep(.45,.75,wide)*step(.3,noise)*saturate((.05-w)/.02);
c*=1.-.7*crack;
Rough=lerp(.88,.74,noise);
float soak=Wet*lerp(.45,1.,wide), pool=Wet*smoothstep(.62,.9,wide), cap=saturate(Snow*1.2-.35+(noise-.5)*.5)*.75;
c=lerp(c*lerp(1.,.46,soak),float3(.8,.85,.92),cap);
Rough=lerp(lerp(Rough,lerp(.28,.035,saturate(pool*1.3)),Wet),.6,cap);
Level=pool;
return c;""",{"WP":p,"D":a_d,"O":(old,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(N,float3(0,0,1),saturate(L)));",{"N":a_n,"L":(s,"Level")}),MP.MP_NORMAL)


@material("M_StadRaam")
def _():
    """The glass of the tall buildings: behind every pane a furnished room with its own depth, seen from the place in the
    world and the side the wall looks to. Every building has its own tint of glass; after dark a share of the rooms is lit."""
    p,n=node("WorldPosition"),node("VertexNormalWS")
    q=code("""
float3 F=abs(N.z)>.7?float3(0,1,0):normalize(float3(N.xy,0)), T=float3(-F.y,F.x,0), D=-C;
float2 S=float2(Wide,High), w=float2(dot(WP,T),WP.z), id=floor(w/S), p=w-(id+.5)*S;
Side=S.x;
float3 r=float3(dot(D,T),D.z,max(.06,-dot(D,F)));
float2 e=select(abs(r.xy)<1e-4,float2(1e-4,1e-4),r.xy), t2=(S*.5*sign(e)-p)/e;
float Deep=S.x*1.15, t=min(min(t2.x,t2.y),Deep/r.z);
float3 h=float3(p+r.xy*t,r.z*t);
float Eye=S.x*2.2;
float2 u=h.xy*(Eye/(Eye+h.z))/S+.5; u.y=1.-u.y;
float n=frac(sin(dot(float3(id,floor(dot(WP,F)*.0021)),float3(12.9898,78.233,37.719)))*43758.5453);
Hash=frac(n*57.31+.37);
Fade=saturate(max(fwidth(w.x)/S.x,fwidth(w.y)/S.y)*2.2-.25);
float k=floor(n*30.);
float2 cell=k<28.?float2(fmod(k,7.),floor(k/7.)):float2(7.,k-28.);
Small=float2(w.x,-w.y)/S*.11;
return (cell+saturate(u)*.9+.05)/8.;""",{"N":n,"WP":p,"C":node("CameraVectorWS"),"Wide":number("Wide",340.),"High":number("High",380.)},2,{"Hash":1,"Fade":1,"Small":2,"Side":1})
    d=texture(SHIP+"/T_ShipCabin_D",(q,"return"),None,(q,"Small"))
    s=code("""
static const float3 Tone[6]={float3(.62,.86,1.),float3(.55,.92,.86),float3(.92,.95,1.),float3(1.,.86,.66),float3(.74,.78,1.),float3(.70,.95,.98)};
float3 g=Tone[clamp(int(frac(max(Pick,0.)*.37+.1)*6.),0,5)];
float f=pow(1.-saturate(dot(C,N)),4.);
float3 room=lerp(D,float3(.30,.27,.23),Fade);
// curtains and blinds in some of the windows
float on=step(H,Share), day=lerp(.34,.75,frac(H*7.7));
float3 warm=lerp(float3(1.2,.80,.42),lerp(float3(1.1,.95,.72),float3(.80,.95,1.15),step(.85,frac(H*13.1))),frac(H*5.3));
Base=lerp(room*g*.30,g*float3(.24,.40,.52),.45+.3*Mirror);
return room*g*day*(1.-.75*f)*(1.-.45*Mirror)*(1.-Night)+room*(.35+.9*frac(H*3.3))*warm*on*Power*Night;""",{"D":(d,"RGB"),"C":node("CameraVectorWS"),"N":n,"H":(q,"Hash"),"Fade":(q,"Fade"),"Pick":custom(0,2.),"Night":dial("Night"),
        "Share":number("Share",.45),"Power":number("Power",2.),"Mirror":number("Mirror",1.)},3,{"Base":3})
    prop((s,"Base"),MP.MP_BASE_COLOR); prop((s,"return"),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.07),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR)
    prop(code("return .55*Mirror;",{"Mirror":number("Mirror",1.)},1),MP.MP_METALLIC)


@material("M_StadToren")
def _():
    """Concrete, plaster and panels of the tall buildings in the light colours of a holiday town (custom data 0 picks one)."""
    up=node("VertexNormalWS"); p=node("WorldPosition")
    sd,sn=own("Stuc_D",tri(420.,420.)),own("Stuc_N",tri(420.,420.))
    broad=texture(NOISE,down(2900.,.4))
    bd,bn=texture(SKINS+"/T_BrickBuff_D",tri(233.,225.)),texture(SKINS+"/T_BrickBuff_N",tri(233.,225.))
    s=code("""
static const float3 Hue[12]={float3(.88,.88,.86),float3(.93,.90,.83),float3(.86,.50,.36),float3(.54,.71,.83),float3(.62,.81,.71),float3(.92,.90,.87),float3(.95,.84,.60),float3(.90,.70,.64),
 float3(.85,.87,.89),float3(.46,.70,.72),float3(.92,.82,.72),float3(.74,.72,.85)};
static const float3 Panel[12]={float3(.88,.89,.90),float3(.86,.84,.82),float3(.90,.89,.86),float3(.60,.74,.84),float3(.86,.90,.90),float3(.78,.82,.86),float3(.92,.88,.80),float3(.90,.88,.87),
 float3(.70,.79,.86),float3(.84,.90,.90),float3(.92,.91,.88),float3(.80,.82,.88)};
static const float3 Gay[12]={float3(.86,.30,.20),float3(.95,.62,.12),float3(.12,.52,.60),float3(.22,.50,.82),float3(.46,.66,.26),float3(.93,.46,.18),float3(.78,.36,.50),float3(.12,.56,.50),
 float3(.94,.72,.28),float3(.38,.40,.70),float3(.88,.42,.32),float3(.28,.62,.78)};
static const float3 Stone[12]={float3(.66,.21,.12),float3(.76,.36,.18),float3(.86,.68,.44),float3(.90,.82,.70),float3(.64,.27,.21),float3(.82,.48,.31),float3(.88,.74,.57),float3(.60,.33,.27),
 float3(.84,.42,.27),float3(.92,.86,.78),float3(.70,.29,.16),float3(.78,.55,.42)};
static const float3 Crate_[7]={float3(.68,.03,.02),float3(.02,.16,.62),float3(.86,.42,.01),float3(.02,.36,.10),float3(.82,.80,.74),float3(.80,.14,.01),float3(.01,.40,.46)};
int k=clamp(int(fmod(max(Pick,0.),12.)),0,11);
float3 h=Part_>.5?Panel[k]:Hue[k];
float3 c=k%3==0?h:lerp(h,float3(.86,.85,.82),.12);
if(Gaudy>.5) c=lerp(Gay[(k*5+3)%12],float3(.92,.90,.86),.16);
if(Crate>.5) c=Crate_[int(fmod(Pick*3.+Crate*2.+floor((WP.z-318.)/262.)*4.+70.,7.))];
float streak=saturate(Broad.r*1.7-.2)*lerp(1.,saturate(frac(WP.z*.0026)*1.2+.35),.18);
if(Bricks>.5) {
    float lum=dot(B,float3(.3,.55,.15))/.30;
    float3 stone=Stone[(k*7+2)%12]*lerp(.45,1.4,saturate(lum*.62))*lerp(.90,1.1,frac(sin(dot(floor(float2(WP.x+WP.y,WP.z)/7.5),float2(12.9,78.2)))*43758.5));
    c=lerp(float3(.48,.45,.40),stone,smoothstep(.45,.85,lum))*lerp(.84,1.06,streak);
} else c*=S/.62*lerp(.86,1.06,streak);
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(lerp(.78,.36,Part_),.6,cap),.25,wet*.8);
return lerp(c,float3(.86,.9,.97),cap)*lerp(1.,.72,wet);""",{"Pick":custom(0,0.),"S":sd,"Broad":(broad,"RGB"),"WP":p,"N":up,"Part_":number("Part",0.),"Crate":number("Crate",0.),"Gaudy":number("Gaudy",0.),"Bricks":number("Bricks",0.),"B":(bd,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(float3(S.xy*lerp(.6,.1,P),S.z),N,K));",{"S":sn,"P":number("Part",0.),"N":(bn,"RGB"),"K":number("Bricks",0.)}),MP.MP_NORMAL)


@material("M_StadStoep")
def _():
    """The pavement of a block: slabs in the pattern of that block, brick where cars stand, a kerb of granite stones."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    span=node("ScalarParameter",parameter_name="Span",default_value=300.)
    own_uv=code("return WP.xy/Span;",{"WP":p,"Span":span},2)
    d,n=texture(DEST+"/T_StadTegel_D",own_uv,"Map"),texture(DEST+"/T_StadTegel_N",own_uv,"Bump")
    bd,bn=own("Visgraat_D",down(210.)),own("Visgraat_N",down(210.))
    broad,fine=texture(NOISE,down(3700.,.7)),texture(NOISE,down(800.,1.3))
    s=code(STREETS+"""
float ax=abs(d.x)-wx, ay=abs(d.y)-wy, e=min(ax,ay);     // metres from the kerb
bool side=ax<ay; float g=side?P.y:P.x, b=side?ay:ax, half_=side?wx:wy;
float w=max(length(fwidth(P)),.006), wide=saturate(Broad.r*1.9-.3), noise=saturate(Fine.g*1.9-.28);
#define LINE(v,m,h) saturate((h-abs((v)-(m)))/w+.5)
#define SPAN(v,lo,hi) (saturate(((v)-(lo))/w+.5)*saturate(((hi)-(v))/w+.5))
float3 c=D*Tint*lerp(.86,1.12,wide);
Mix=0.; Rough=.84;
if(N.z<.5) e=0.;
// where cars stand beside a narrow street, and a band of brick along a wide one
bool bay=half_<9. && b>13. && e<2.95;
float band=bay?SPAN(e,.5,2.95):half_>9.?SPAN(e,.5,1.5):SPAN(e,.5,1.1);
float3 brick=B*(bay?float3(1.75,.86,.62):float3(1.2,1.08,1.));
c=lerp(c,brick*lerp(.86,1.12,noise),band); Mix=band;
if(bay) { float line_=max(LINE(frac((g+3.)/6.)*6.,3.,.05)*SPAN(e,.5,2.9),0.); c=lerp(c,float3(.72,.73,.71),line_*smoothstep(.15,.5,noise+.2)); }
c*=1.-.5*max(LINE(e,.5,.014),LINE(e,bay?2.95:half_>9.?1.5:1.1,.014));
// ribbed white slabs where a crossing begins
if(b>1.1 && b<4.7 && e>.5 && e<1.3) { float2 q=frac(float2(e,b)/.3); c=lerp(c,float3(.70,.70,.67)*(.8+.2*step(.3,frac(e/.075))),1.-.6*step(.95,max(q.x,q.y))); Mix=0.; }
// the kerb: grey stones a metre long, lighter where wheels never come
float kerb=saturate((.30-e)/w+.5);
float3 stone=float3(.50,.50,.49)*lerp(.82,1.08,H1(floor(float2(g,3.+half_)))) *lerp(.86,1.08,noise);
stone*=1.-.62*LINE(frac(g),.5,.012);
c=lerp(c,stone,kerb); c*=1.-.45*LINE(e,.30,.012); Mix*=1.-kerb; Kerb=kerb;
// gum, stains and what falls from the trees
float2 sp=floor(P*2.3); float sh=H1(sp); float2 so=frac(P*2.3)-.5-(float2(H1(sp+2.),H1(sp+5.))-.5)*.7;
c*=1.-.30*step(sh,.16)*smoothstep(.055,.03,length(so));
c*=lerp(1.,.80,smoothstep(.62,.9,wide));
float cap=saturate(Snow*1.3-.2+(noise-.5)*.5)*smoothstep(.5,.8,N.z);
float soak=Wet*lerp(.5,1.,wide)*(1.-cap), pool=Wet*smoothstep(.70,.95,wide);
c=lerp(c*lerp(1.,.55,soak),float3(.84,.88,.95),cap);
Rough=lerp(lerp(Rough,lerp(.34,.05,pool),Wet),.6,cap);
Level=max(pool,kerb*.8);
return c;""",{"WP":p,"N":up,"D":(d,"RGB"),"B":bd,"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Tint":colour("Tint",1.5,1.55,1.6),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1,"Mix":1,"Kerb":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(lerp(A,B,saturate(M)),float3(0,0,1),saturate(L)));",{"A":(n,"RGB"),"B":bn,"M":(s,"Mix"),"L":(s,"Level")}),MP.MP_NORMAL)


@material("M_StadPlein")
def _():
    """Squares: one of the stone patterns from above, on the sides plain."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    q=tri(260.,260.)
    d,n=texture(DEST+"/T_StadPatroon_D",q,"Map"),texture(DEST+"/T_StadPatroon_N",q,"Bump")
    broad,fine=texture(NOISE,down(3700.,.7)),texture(NOISE,down(800.,1.3))
    s=code("""
float wide=saturate(Broad.r*1.9-.3), noise=saturate(Fine.g*1.9-.28);
float3 c=D*Tint*lerp(.84,1.14,wide)*lerp(.92,1.06,noise);
float cap=saturate(Snow*1.3-.2+(noise-.5)*.5)*smoothstep(.5,.8,N.z);
float pool=Wet*smoothstep(.66,.92,wide)*step(.5,N.z);
c=lerp(c*lerp(1.,.55,Wet*lerp(.5,1.,wide)*(1.-cap)),float3(.84,.88,.95),cap);
Rough=lerp(lerp(.82,lerp(.32,.05,pool),Wet),.6,cap); Level=pool;
return c;""",{"N":up,"D":(d,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Tint":colour("Tint",1.4,1.4,1.4),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(N,float3(0,0,1),L));",{"N":(n,"RGB"),"L":(s,"Level")}),MP.MP_NORMAL)


@material("M_StadGras")
def _():
    """A lawn in town: short, bright, mown in lanes."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    d=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(300.,.2))
    e=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(97.,1.1))
    broad=texture(NOISE,down(1900.,.7))
    s=code("""
float lum=dot(D+E,float3(.3,.6,.1));
float lane=smoothstep(-.12,.12,sin(WP.x*.01*2.618));
float3 c=lerp(float3(.082,.215,.026),float3(.13,.295,.040),lane)*lerp(.55,1.5,saturate(lum*1.55))*lerp(.88,1.14,Broad.r);
float cap=saturate(Snow*1.3-.15+(lum-.4)*.5)*smoothstep(.5,.8,N.z);
c=lerp(c*lerp(1.,.72,Wet*(1.-cap)),float3(.84,.88,.95),cap);
Rough=lerp(lerp(.92,.6,Wet),.6,cap);
return c;""",{"WP":p,"N":up,"D":(d,"RGB"),"E":(e,"RGB"),"Broad":(broad,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)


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
        if not tex: raise RuntimeError("STAD_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item


# What the parts of a model wear.
WEAR={}
def plain(slot,sheet,**scalars):
    WEAR[slot]=instance("MI_Stad_"+slot,"M_StadVast",scalars,{"Map":SHIP+"/T_Ship%s_D"%sheet,"Bump":SHIP+"/T_Ship%s_N"%sheet,"Packed":SHIP+"/T_Ship%s_M"%sheet})
plain("paint","Paint"); plain("glowpaint","Paint",Glow=3.2,Dayglow=.8); plain("gloss","Paint",Rough=.38,Glow=1.5); plain("rubber","Rubber"); plain("stone","Stone"); plain("fabric","Fabric",Glow=.6)
plain("wood","Wood"); plain("steel","Steel",Metal=1.); plain("turf","Turf"); plain("bark","Bark"); plain("concrete","Concrete"); plain("teak","Teak"); plain("darkglass","Paint",Rough=.12); plain("rock","Rock"); plain("mosaic","Mosaic",Rough=.7)
WEAR["gevel"]=lib.load_asset(DEST+"/M_StadGevel"); WEAR["kamer"]=lib.load_asset(DEST+"/M_StadKamer")
WEAR["glow"]=instance("MI_Stad_glow","M_StadLicht",{"Day":.35,"Dark":9.}); WEAR["lamp"]=instance("MI_Stad_lamp","M_StadLicht",{"Day":1.6,"Dark":5.})
WEAR["dakpan"]=lib.load_asset(SKINS+"/M_RoofClay"); WEAR["leisteen"]=lib.load_asset(SKINS+"/M_RoofSlate")
WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf"); WEAR["flora"]=lib.load_asset(SHIP+"/MI_Ship_flora")
WEAR["affiche"]=lib.load_asset(DEST+"/M_StadPlaat"); WEAR["scherm"]=lib.load_asset(DEST+"/M_StadScherm")
WEAR["bord"]=instance("MI_Stad_bord","M_StadPlaat",{"Count":10,"Across":2,"Down":5,"Day":.25,"Dark":2.2},{"Map":DEST+"/T_StadBord_D"},{"Part":(1.,.99976,1.)})
WEAR["muurplaat"]=instance("MI_Stad_muurplaat","M_StadPlaat",{"Day":.05,"Dark":.35,"Roughness":.85})
for i in range(1,17): WEAR["ruit%02d"%i]=instance("MI_Stad_ruit%02d"%i,"M_StadRuit",{},{"Map":DEST+"/T_StadRuit%02d_D"%i})
# The patterns of the pavements, one for each kind of block, and of the squares.
for i,(sheet,span,tint) in enumerate((("Tegel",300.,(1.75,1.95,2.15)),("Stoep3",240.,(1.5,1.62,1.75)),("Visgraat",220.,(2.1,1.75,1.5)),("Zeshoek",250.,(1.05,1.1,1.18)),("Stoep5",330.,(1.65,1.7,1.72)))):
    instance("MI_StadStoep%d"%i,"M_StadStoep",{"Span":span},{"Map":DEST+"/T_Stad%s_D"%sheet,"Bump":DEST+"/T_Stad%s_N"%sheet},{"Tint":tint})
for i,(sheet,span,tint) in enumerate((("Patroon",280.,(1.75,1.7,1.65)),("Zeshoek",300.,(1.12,1.12,1.12)),("Visgraat",240.,(2.5,1.35,1.0)),("Klinker",400.,(1.5,1.5,1.5)))):
    instance("MI_StadPlein%d"%i,"M_StadPlein",{"SpanX":span,"SpanY":span},{"Map":DEST+"/T_Stad%s_D"%sheet,"Bump":DEST+"/T_Stad%s_N"%sheet},{"Tint":tint})


instance("MI_StadToren0","M_StadToren"); instance("MI_StadToren1","M_StadToren",{"Part":1.})
instance("MI_StadToren2","M_StadToren",{"Part":.7,"Gaudy":1.}); instance("MI_StadToren3","M_StadToren",{"Bricks":1.})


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


stats=json.loads((ART/"stats.json").read_text(encoding="utf8"))
count=0
for name,plan in sorted(stats.items()):
    mesh,path="SM_Stad"+name,DEST+"/SM_Stad"+name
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
    n.set_editor_property("enabled",True)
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
    u.log("STAD_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
# The leaves and flowers of the ship stand here by the hundred.
for slot in ("leaf","flora"):
    base=WEAR[slot].get_base_material()
    if not base.get_editor_property("used_with_instanced_static_meshes") or not base.get_editor_property("used_with_nanite"):
        for use in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,u.MaterialUsage.MATUSAGE_NANITE): ed.set_base_material_usage(base,use)
        ed.recompile_material(base); lib.save_loaded_asset(base,False); u.log("STAD_USAGE "+base.get_name())
# The parked cars are copies of the drivable ones: their paint has to know that it is worn by many at once.
for car in ("Kever","Mini","GKlasse","Porsche911","Rally","Schoolbus","Scania"):
    for part in ("","_Glass","_WheelLow","_Wheel"):
        path="/Game/Island/Mods/%s/SM_%s%s"%(car,car,part)
        if not lib.does_asset_exist(path): continue
        for e in lib.load_asset(path).get_editor_property("static_materials"):
            worn_=e.get_editor_property("material_interface")
            base=worn_.get_base_material() if worn_ else None
            if base and base.get_path_name().startswith("/Game/") and not base.get_editor_property("used_with_instanced_static_meshes"):
                ed.set_base_material_usage(base,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
                ed.recompile_material(base); lib.save_loaded_asset(base,False); u.log("STAD_USAGE "+base.get_name())
for problem in problems: u.log_error("STAD_FAILED "+problem)
if problems: raise RuntimeError("STAD_FAILED %d problems"%len(problems))
u.log("STAD_READY %d"%count)
