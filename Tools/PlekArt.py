"""The great buildings of the island: surfaces, materials and models (Art/Plek, made by Tools/plek) in /Game/Plek.
Runs inside the Unreal editor, after StadArt.py (it wears the paint, wood, windows and posters of the town):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/PlekArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: PLEK_TEXTURE, PLEK_MATERIAL, PLEK_MESH, PLEK_READY; anything wrong says PLEK_FAILED and raises at the end."""
import hashlib
import inspect
import json
from pathlib import Path
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/"Art"/"Plek"
DEST="/Game/Plek"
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
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Plek"
lib.make_directory(DEST)
content.mkdir(parents=True,exist_ok=True)
marks_file=content/"PlekArt.json"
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
    if not paths: raise RuntimeError("PLEK_FAILED import "+str(file))
    return lib.load_asset(paths[0])


for f in sorted((ART/"Tex").glob("T_Plek*.*")):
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
    u.log("PLEK_TEXTURE "+f.stem)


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
    """Snow here: what fell from the sky, and what always lies in the high mountains (IslandSim's Snowfield)."""
    return code("""float2 q=(WP.xy*.01+float2(300,2250))/float2(1050,880);
float heart=1.-smoothstep(.62,1.04,length(q));
return max(Fallen,smoothstep(0.,1.,(WP.z*.01-(262.-128.*heart))/62.));""",{"WP":node("WorldPosition"),"Fallen":dial("Snow")},1)
def custom(index,default):
    return node("PerInstanceCustomData",data_index=index,const_default_value=default)
def flat(v):
    m=node("ComponentMask",r=True,g=True,b=False,a=False)
    link(v,m,"")
    return m
def texture(path,coords=None,parameter=None,slope=None):
    """slope: coordinates whose change over the screen picks the size, for coordinates that jump."""
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("PLEK_FAILED missing "+path)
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
            if not slot: raise RuntimeError("PLEK_FAILED no input %s in %s"%(want,names))
            link(source,n,slot)
    if coords: link(coords,n,"UVs" if "UVs" in [str(x) for x in ed.get_material_expression_input_names(n)] else "Coordinates")
    return n
def own(name,coords=None,**more): return (texture("%s/T_Plek%s"%(DEST,name),coords,**more),"RGB")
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
    mark=digest(HELPERS,inspect.getsource(f),WALLS if "WALLS" in inspect.getsource(f) else "",sorted((k,str(v)) for k,v in settings.items()))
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
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("PLEK_FAILED "+name)
    keep(name,mark)
    u.log("PLEK_MATERIAL "+name)
    return mat


def painted():
    """The colour on the corners of a model, made linear, and how much it shines."""
    vc=node("VertexColor")
    return code("Shine=saturate(1.-A); return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Shine":1})


WALLS="""
float3 a=abs(N);
float2 p=a.z>.62?WP.xy:a.x>a.y?float2(WP.y,-WP.z):float2(WP.x,-WP.z);
return lerp(p/float2(SpanX,SpanY),UV*float2(ScaleU,ScaleV),Own);"""
def skin(x=400.,y=400.):
    """Where on the picture: from the place in the world, or with Own=1 from the model itself (round towers, slates)."""
    return code(WALLS,{"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"UV":node("TextureCoordinate"),"SpanX":number("SpanX",x),"SpanY":number("SpanY",y),"Own":number("Own",0.),"ScaleU":number("ScaleU",1.),"ScaleV":number("ScaleV",1.)},2)
def painted():
    """The colour on the corners of a model, made linear, and how much it shines."""
    vc=node("VertexColor")
    return code("Shine=saturate(1.-A); return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Shine":1})


@material("M_PlekMuur")
def _():
    """Old masonry, cobbles and roofs: a photographed surface times the colour on the model, with light and dark courses, moss where
    rain stays (tops of walls, the shady side, low down) and snow. The alpha of the model says how much moss: 1 none."""
    q=skin(); p=node("WorldPosition"); up=node("VertexNormalWS"); vc=node("VertexColor")
    d,n,m=texture(DEST+"/T_PlekSteen_D",q,"Map"),texture(DEST+"/T_PlekSteen_N",q,"Bump"),texture(DEST+"/T_PlekSteen_M",q,"Packed")
    broad,fine=texture(NOISE,down(2300.,.4)),texture(NOISE,tri(410.,410.))
    s=code("""
float lum=dot(D,float3(.3,.55,.15));
float3 c=lerp(D,lum.xxx,Grey)*Tint*pow(max(C,0.),2.2)*lerp(.80,1.16,saturate(Broad.r*1.9-.3));
float wild=saturate(Fine.g*2.1-.45);
float damp=saturate(1.-A)*1.25+Moss*(smoothstep(.45,.9,N.z)*.9+smoothstep(-.1,-.9,N.y)*.30);
float green=smoothstep(.55,.85,damp*.75+wild*.55-lum*.35)*step(.02,damp);
c=lerp(c,lerp(float3(.075,.135,.022),float3(.20,.27,.045),wild)*lerp(.7,1.3,lum*2.),green*.88);
float cap=saturate(Snow*1.3-.1+(wild-.5)*.3)*smoothstep(.40,.8,N.z);
float wet=Wet*saturate(N.z+.3)*(1.-cap);
Rough=lerp(lerp(lerp(saturate(M.g*Gloss),.95,green),.6,cap),.22,wet*.8);
return lerp(c*lerp(1.,.62,wet),float3(.86,.9,.97),cap);""",{"D":(d,"RGB"),"C":(vc,""),"A":(vc,"A"),"M":(m,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"N":up,"Wet":dial("Wet"),"Snow":frost(),
        "Tint":colour("Tint",1.,1.,1.),"Grey":number("Grey",0.),"Moss":number("Moss",.5),"Gloss":number("Rough",1.)},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((m,"R"),MP.MP_AMBIENT_OCCLUSION)
    prop(code("return normalize(float3(N.xy*Deep,N.z));",{"N":(n,"RGB"),"Deep":number("Deep",1.)}),MP.MP_NORMAL)
    # The gate looks north and lies in the shade all day: a little light of its own on the side the sun never sees, so that it is a friendly castle.
    prop(code("return C*Day*(1.-Night)*(.45+.55*saturate(-N.y*1.2))*saturate(1.1-N.z);",{"C":(s,"return"),"N":up,"Day":number("Day",.20),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekStaal")
def _():
    """Painted steel that has stood in the wind: the colour of the model, chipped and rusty where the photograph is. Alpha 1: Rust as set, less: more."""
    q=skin(330.,330.); p=node("WorldPosition"); up=node("VertexNormalWS"); vc=node("VertexColor")
    d,n,m=texture(DEST+"/T_PlekRoest_D",q),texture(DEST+"/T_PlekRoest_N",q),texture(DEST+"/T_PlekRoest_M",q)
    broad,fine=texture(NOISE,down(1900.,.4)),texture(NOISE,tri(620.,1500.))
    s=code("""
float lum=dot(D,float3(.3,.55,.15)), wild=saturate(Fine.g*2.1-.45), wide=saturate(Broad.r*1.9-.3);
float3 paint=pow(max(C,0.),2.2)*lerp(.88,1.08,wide)*lerp(.94,1.05,lum*2.);
float k=saturate((Rust+saturate(1.-A))*1.1+(wild-.62)*1.1+(wide-.5)*.35);
float r=smoothstep(.42,.60,k);
float edge=smoothstep(.30,.44,k)*(1.-r);
float3 c=lerp(paint*lerp(1.,.72,edge),D*float3(1.35,1.0,.85),r);
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.35)*(1.-cap);
Flat=1.-r*.9;
Rough=lerp(lerp(lerp(.42,.88,r),.6,cap),.16,wet*.75);
return lerp(c*lerp(1.,.75,wet),float3(.86,.9,.97),cap);""",{"D":(d,"RGB"),"C":(vc,""),"A":(vc,"A"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"N":up,"Rust":number("Rust",.12),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Flat":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(N,float3(0,0,1),F));",{"N":(n,"RGB"),"F":(s,"Flat")}),MP.MP_NORMAL)


@material("M_PlekVeld")
def _():
    """The football pitch: mown in lanes, all its lines drawn from the place on the map, worn in front of the goals."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    d=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(260.,.2))
    e=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(83.,1.1))
    broad,fine=texture(NOISE,down(1900.,.7)),texture(NOISE,down(520.,1.7))
    s=code("""
float2 q=WP.xy*.01-float2(761.,0.), a=abs(q);
float w=max(length(fwidth(q))*.75,.004);
#define LINE(v,m) saturate((.075-abs((v)-(m)))/w+.5)
#define SPAN(v,lo,hi) (saturate(((v)-(lo))/w+.5)*saturate(((hi)-(v))/w+.5))
float lum=dot(D+E,float3(.3,.6,.1)), wild=saturate(Fine.g*2.-.4);
// lanes across and along, so it is mown in big checks
float s1=sin(q.x*3.14159/5.25), s2=sin(q.y*3.14159/6.8);
float lane=smoothstep(-.06,.06,s1), lane2=smoothstep(-.06,.06,s2);
float inside=SPAN(a.x,-1.,52.5)*SPAN(a.y,-1.,34.);
float mown=lerp(.5,lane*.72+lane2*.28,1.);
float3 c=lerp(float3(.060,.185,.020),float3(.140,.320,.040),mown)*lerp(.60,1.42,saturate(lum*1.5))*lerp(.90,1.10,Broad.r);
c*=lerp(.86,1.,inside);
// worn grass where the keepers stand and round the middle
float worn=max(exp(-pow(length((a-float2(50.5,0.))/float2(2.6,4.2)),2.)),.55*exp(-pow(length((a-float2(41.5,0.))/float2(1.2,1.2)),2.)));
c=lerp(c,float3(.20,.17,.062)*lerp(.7,1.25,lum*1.4),saturate(worn*1.1-.25+wild*.4*worn)*.55);
// lines
float l=0.;
l=max(l,LINE(a.x,52.5)*SPAN(a.y,-1.,34.07)); l=max(l,LINE(a.y,34.)*SPAN(a.x,-1.,52.57)); l=max(l,LINE(q.x,0.)*SPAN(a.y,-1.,34.));
float r=length(q); l=max(l,LINE(r,9.15)); l=max(l,saturate((.18-r)/w+.5));
l=max(l,LINE(a.x,36.)*SPAN(a.y,-1.,20.16)); l=max(l,LINE(a.y,20.16)*SPAN(a.x,36.,52.5));
l=max(l,LINE(a.x,47.)*SPAN(a.y,-1.,9.16)); l=max(l,LINE(a.y,9.16)*SPAN(a.x,47.,52.5));
float2 s_=float2(a.x-41.5,q.y); l=max(l,saturate((.15-length(s_))/w+.5)); l=max(l,LINE(length(s_),9.15)*SPAN(a.x,-1.,36.));
float2 co=a-float2(52.5,34.); l=max(l,LINE(length(co),1.)*SPAN(a.x,51.4,52.5)*SPAN(a.y,32.9,34.));
l*=lerp(.72,1.,saturate(lum*1.6))*saturate(1.2-.7*worn);
c=lerp(c,float3(.80,.82,.79),l);
// the edge: grey tiles in front of the boards, a red mat for the teams
float tile=saturate((max(a.x-60.8,a.y-38.6))/w+.5);
float2 t=frac(q/.6); float joint=1.-SPAN(t.x*.6,.012,.588)*SPAN(t.y*.6,.012,.588);
c=lerp(c,float3(.34,.35,.35)*lerp(.85,1.12,frac(sin(dot(floor(q/.6),float2(12.9,78.2)))*43758.5))*(1.-.45*joint*saturate(1.6-w*30.)),tile);
float mat_=SPAN(q.y,-42.,-34.6)*SPAN(a.x,-1.,2.2); c=lerp(c,float3(.45,.025,.02)*lerp(.8,1.1,lum),mat_);
float cap=saturate(Snow*1.3-.15+(lum-.4)*.5)*smoothstep(.5,.8,N.z)*(1.-l*.9);
c=lerp(c*lerp(1.,.72,Wet*(1.-cap)),float3(.84,.88,.95),cap);
Rough=lerp(lerp(lerp(.92,.7,l),.55,Wet),.6,cap);
return c;""",{"WP":p,"N":up,"D":(d,"RGB"),"E":(e,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return C*.26*(1.-Night);",{"C":(s,"return"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)      # the lamps of the stadium are on by day: the shadow of the stand stays green


@material("M_PlekFan",max_world_position_offset_displacement=160.)
def _():
    """Supporters. The mesh says which corner is what (stadion.py: fan), the game gives each: the way to its right (custom 0,1), a number (2),
    where it sits seen from the centre spot in metres (3,4). The game turns the dials: Joy, the wave (WaveAt, WaveOn) and where he is (Him)."""
    vc=node("VertexColor"); uv=node("TextureCoordinate")
    him=node("VectorParameter",parameter_name="Him",default_value=u.LinearColor(9999.,9999.,0.,0.))
    v=code("""
float part=C.r, rise=C.g, arm=step(.5,C.b);
float2 at=float2(X,Y);
float ang=atan2(at.y,at.x), da=abs(frac((ang-WaveAt)/6.28318+.5)-.5)*6.28318;
float wave=WaveOn*exp(-pow(da/.24,2.));
float near=saturate((Reach-length(at-Him.xy))/(Reach*.47))*step(.18,frac(Seed*7.3));
float own=smoothstep(.72,.97,sin(T*.31+Seed*61.));
float joy=Joy*smoothstep(0.,.22,Joy-.75*frac(Seed*3.7)*(1.-Joy));
float e=saturate(max(max(wave,joy),max(near,own*.9)));
float stand=smoothstep(.12,.6,e), arms=smoothstep(.05,.8,e)*(own*.9>max(wave,max(joy,near))?step(.45,frac(Seed*11.7)):1.);
float hop=max(joy,near*.6)*abs(sin(T*(6.4+frac(Seed*5.1)*1.4)+Seed*6.28))*17.;
float2 R=float2(Cx,Sx), F=float2(Sx,-Cx);
float3 o=0.;
o.z+=rise*(stand*30.+hop); o.xy+=F*rise*stand*16.;
o.xy+=R*rise*sin(T*(1.1+frac(Seed*9.)*.7)+Seed*40.)*(1.2+3.*e);
float L=UV.x*100.;
float th=arms*(2.45+.35*sin(Seed*30.))+arms*sin(T*(7.+3.*frac(Seed*2.9))+Seed*20.)*.30*(part>.7?.25:1.);
o.xy+=arm*R*UV.y*L*sin(th); o.z+=arm*L*(1.-cos(th)); o.xy+=arm*F*L*.25*sin(min(th,1.57)*2.)*(part>.7?0.:1.);
return o;""",{"C":(vc,""),"UV":uv,"Cx":custom(0,1.),"Sx":custom(1,0.),"Seed":custom(2,.37),"X":custom(3,50.),"Y":custom(4,0.),"T":node("Time"),
        "Joy":number("Joy",0.),"WaveAt":number("WaveAt",0.),"WaveOn":number("WaveOn",0.),"Him":him,"Reach":number("Reach",15.)})
    prop(v,MP.MP_WORLD_POSITION_OFFSET)
    c=code("""
float part=C.r;
static const float3 Skin[5]={float3(.78,.50,.36),float3(.62,.36,.23),float3(.86,.60,.46),float3(.30,.15,.08),float3(.45,.25,.14)};
static const float3 Hair[6]={float3(.03,.018,.010),float3(.13,.058,.020),float3(.52,.32,.11),float3(.30,.12,.035),float3(.02,.02,.022),float3(.42,.40,.38)};
static const float3 Gay[6]={float3(.80,.06,.04),float3(.90,.55,.04),float3(.05,.28,.68),float3(.08,.42,.14),float3(.85,.30,.42),float3(.92,.40,.05)};
float h=frac(Seed*17.3), h2=frac(Seed*31.7), h3=frac(Seed*53.9);
float3 dark=float3(.014,.015,.018), light=float3(.80,.81,.80);
float arm=step(.5,C.b);
if(part>.97) return light*.8;
if(part>.925) return float3(.30,.03,.03);
if(part>.85) return dark;
if(part>.7) { float k=frac((UV.x+UV.y)*lerp(8.,2.,arm)); return h3<.12+Kleur*.72?lerp(Gay[int(h*5.99)],light,step(.5,k)):lerp(dark,light,step(.5,k)); }
if(part>.5) return lerp(float3(.03,.05,.12),float3(.10,.10,.11),step(.5,h2))*lerp(.7,1.6,h);
if(part>.3) {
    if(h2<.62-Kleur*.5) return arm>.5?(frac(h2*9.)>.5?dark:light):lerp(dark,light,step(.5,frac(UV.x*9.+.25)));
    if(h2<.76-Kleur*.58) return dark*1.6;
    if(h2<.88-Kleur*.58) return light;
    return Gay[int(h*5.99)];
}
if(part>.1) return h3<.25?(h>.5?dark:light):Hair[int(h3*5.99)];
return Skin[int(h*4.99)];""",{"C":(vc,""),"UV":uv,"Seed":custom(2,.37),"Kleur":number("Kleur",0.)})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.82),MP.MP_ROUGHNESS)
    prop(code("return C*lerp(.16,.10,Night);",{"C":c,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)      # under the roof of the stand it is never gloomy


@material("M_PlekDoek",two_sided=True,max_world_position_offset_displacement=120.)
def _():
    """Flags, banners and sails: held along U=0 (a flag on a pole) or along V=0 (Hang 1), waving with the wind."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); n=node("VertexNormalWS"); p=node("ObjectPositionWS")
    w=code("""
float s=dot(P.xy,float2(.013,.021)), free=lerp(UV.x,UV.y,Hang);
float a=lerp(UV.x*7.5+UV.y*1.4,UV.y*4.+UV.x*2.5,Hang)-T*Speed+s;
Shade=cos(a)*free;
return N*sin(a)*Size*free+float3(0,0,-1)*(1.-Hang)*free*free*Size*.6;""",{"UV":uv,"N":n,"P":p,"T":node("Time"),"Hang":number("Hang",0.),"Speed":number("Speed",4.6),"Size":number("Size",22.)},3,{"Shade":1})
    prop((w,"return"),MP.MP_WORLD_POSITION_OFFSET)
    c=code("""float s=dot(P.xy,float2(.013,.021)), free=lerp(UV.x,UV.y,Hang);
float a=lerp(UV.x*7.5+UV.y*1.4,UV.y*4.+UV.x*2.5,Hang)-T*Speed+s;
float2 q=frac(UV*float2(160.,120.));
return pow(max(C,0.),2.2)*(1.+.24*cos(a)*free)*lerp(.95,1.03,step(.5,q.x)*step(.5,q.y));""",{"C":(vc,""),"UV":uv,"P":p,"T":node("Time"),"Hang":number("Hang",0.),"Speed":number("Speed",4.6)})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.86),MP.MP_ROUGHNESS)
    prop(code("return C*(.05+.16*Night);",{"C":c,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekNet",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED)
def _():
    """The net of a goal: threads drawn on the sheet, that never shimmer from afar; it bulges round the ball and lifts for a car."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); p=node("WorldPosition")
    hit=node("VectorParameter",parameter_name="Hit",default_value=u.LinearColor(0.,0.,0.,0.)); out=node("VectorParameter",parameter_name="Out",default_value=u.LinearColor(1.,0.,0.,0.))
    prop(code("""
float d2=dot(P-H.xyz,P-H.xyz);
float3 o=O.xyz*C.r*(Push*exp(-d2/(Size*Size))+sin(T*1.7+P.y*.011+P.z*.02)*2.2+Shake*sin(T*19.+P.y*.03+P.z*.02)*9.);
o+=Lift*(O.xyz*C.g*110.+float3(0,0,1)*C.g*C.g*310.);
return o;""",{"P":p,"C":(vc,""),"H":(hit,"RGB"),"O":(out,"RGB"),"T":node("Time"),"Push":number("Push",0.),"Size":number("Size",130.),"Shake":number("Shake",0.),"Lift":number("Lift",0.)}),MP.MP_WORLD_POSITION_OFFSET)
    prop(code("""
float2 g=UV/.13, w=fwidth(g)+1e-4, d=abs(frac(g)-.5);
float2 thin=max(.055,.0), l=saturate((thin-(.5-d))/w+.5);
l=lerp(l,2.*thin,saturate(w*1.5-.5));
float k=1.-(1.-l.x)*(1.-l.y);
float n=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+View.StateFrameIndexMod8*5.588238,float2(.06711056,.00583715))));
return k*1.15>n?1.:0.;""",{"UV":uv},1),MP.MP_OPACITY_MASK)
    prop(code("return float3(.85,.86,.86);",{}),MP.MP_BASE_COLOR); prop(node("Constant",r=.8),MP.MP_ROUGHNESS)
    prop(code("return float3(.10,.10,.10)*(1.+Night);",{"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekBeeld")
def _():
    """The big screen: what the game draws on it (Map), as lamps from close by."""
    uv=node("TextureCoordinate")
    d=texture(STAD+"/T_StadBord_D",uv,"Map")
    prop(code("""
float2 g=UV*float2(Lamps,Lamps*High), f=frac(g)-.5;
float far=saturate(max(fwidth(g.x),fwidth(g.y))*1.6-.2);
float dot_=lerp(smoothstep(.5,.28,length(f))*1.7,1.,far);
return D*dot_*lerp(Day,Dark,Night);""",{"D":(d,"RGB"),"UV":uv,"Lamps":number("Lamps",420.),"High":number("High",.32),"Day":number("Day",2.2),"Dark":number("Dark",3.),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return float3(.01,.01,.012);",{}),MP.MP_BASE_COLOR); prop(node("Constant",r=.3),MP.MP_ROUGHNESS)


@material("M_PlekBol")
def _():
    """A round lamp on a bridge: burns after dark, lights up round him (At.x) and in the waves that run away from where he sounded his horn."""
    vc=node("VertexColor"); wp=node("WorldPosition")
    at=node("VectorParameter",parameter_name="At",default_value=u.LinearColor(99999.,99999.,0.,0.))
    on=code("""float x=WP.x*.01, d=abs(x-At.y);
float front=exp(-pow((d-At.z)/9.,2.)), tail=step(d,At.z)*exp(-(At.z-d)/60.)*(.35+.65*step(.5,frac(d/13.6)));
return max(Near*exp(-pow((x-At.x)/34.,2.)),Run*max(front,tail*.8));""",{"WP":wp,"At":at,"Run":number("Run",0.),"Near":number("Near",0.)},1)
    prop(code("return pow(max(C,0.),2.2)*.75+.05;",{"C":(vc,"")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.18),MP.MP_ROUGHNESS)
    prop(code("return pow(max(C,0.),2.2)*(lerp(.25,5.,Night)+On*lerp(9.,14.,Night));",{"C":(vc,""),"On":on,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekGoud")
def _():
    """Gold and brass that catches the sun."""
    vc=node("VertexColor")
    prop(code("return pow(max(C,0.),2.2)*Tint*(1.-.25*Wet);",{"C":(vc,""),"Tint":colour("Tint",1.,.72,.24),"Wet":dial("Wet")}),MP.MP_BASE_COLOR)
    prop(node("Constant",r=.72),MP.MP_METALLIC); prop(number("Rough",.30),MP.MP_ROUGHNESS)
    prop(code("return pow(max(C,0.),2.2)*Tint*(.06+.10*Night+Glow);",{"C":(vc,""),"Tint":node("VectorParameter",parameter_name="Tint",default_value=u.LinearColor(1.,.72,.24,1)),"Night":dial("Night"),"Glow":number("Glow",0.)}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekSchip",max_world_position_offset_displacement=40.,two_sided=True)
def _():
    """The pirate ship as it was photographed, a little warmer; Blow lets its sails swell in the wind."""
    uv=node("TextureCoordinate"); wp=node("WorldPosition"); up=node("VertexNormalWS")
    d,n,m=texture(DEST+"/T_PlekSchipRomp_D",uv,"Map"),texture(DEST+"/T_PlekSchipRomp_N",uv,"Bump"),texture(DEST+"/T_PlekSchipRomp_M",uv,"Packed")
    prop(code("return N*Blow*(sin(T*1.1+dot(P.xy,float2(.004,.003)))*.7+.3*sin(T*2.9+P.z*.011+P.y*.006));",{"N":up,"P":wp,"T":node("Time"),"Blow":number("Blow",0.)}),MP.MP_WORLD_POSITION_OFFSET)
    s=code("""float lum=dot(D,float3(.3,.55,.15));
float3 c=lerp(D,lum.xxx,Grey)*Tint;
float cap=saturate(Snow*1.3-.15)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.3)*(1.-cap);
Rough=lerp(lerp(M.g,.6,cap),.25,wet*.7);
return lerp(c*lerp(1.,.65,wet),float3(.86,.9,.97),cap);""",{"D":(d,"RGB"),"M":(m,"RGB"),"N":up,"Wet":dial("Wet"),"Snow":frost(),"Tint":colour("Tint",1.,1.,1.),"Grey":number("Grey",0.)},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((m,"R"),MP.MP_AMBIENT_OCCLUSION); prop((m,"B"),MP.MP_METALLIC)
    prop((n,"RGB"),MP.MP_NORMAL)
    prop(code("return D*Tint*(Glow+Day*(1.-Night)*saturate(1.1-N.z));",{"D":(d,"RGB"),"N":up,"Tint":colour("Tint",1.,1.,1.),"Glow":number("Glow",0.),"Day":number("Day",.12),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_PlekVlam",two_sided=True,max_world_position_offset_displacement=30.)
def _():
    """A flame: it licks and leans, bright at the foot, orange at the tip."""
    uv=node("TextureCoordinate"); p=node("ObjectPositionWS"); wp=node("WorldPosition"); n=node("VertexNormalWS")
    prop(code("""float s=dot(P.xy,float2(.013,.021)); float a=T*9.+s+WP.z*.05;
return float3(sin(a),cos(a*.83+1.),sin(a*1.7)*.8)*2.4*(.5+.5*sin(T*3.1+s));""",{"P":p,"WP":wp,"T":node("Time")}),MP.MP_WORLD_POSITION_OFFSET)
    prop(code("""float f=saturate(dot(N,V)); float k=.85+.15*sin(T*13.+WP.z*.1);
return lerp(float3(1.,.16,.01),float3(1.,.62,.14),f)*k*lerp(3.2,5.5,Night);""",{"N":n,"V":node("CameraVectorWS"),"WP":wp,"T":node("Time"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return float3(.2,.05,.01);",{}),MP.MP_BASE_COLOR); prop(node("Constant",r=.9),MP.MP_ROUGHNESS)


@material("M_PlekRook",nanite=False,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=False)
def _():
    """A soft white ring of smoke: thin at its edges, and it dissolves as Fade goes to 0."""
    wp=node("WorldPosition")
    fine=texture(NOISE,flat(code("return float3((WP.xy+WP.zx*.7)/190.+T*.03,0);",{"WP":wp,"T":node("Time")})))
    prop(code("return lerp(float3(.80,.84,.90),float3(1.,.97,.92),saturate(N.z*.5+.5))*lerp(1.6,.16,Night)*Tint;",{"N":node("VertexNormalWS"),"Night":dial("Night"),"Tint":colour("Tint",1.,1.,1.)}),MP.MP_EMISSIVE_COLOR)
    f=code("""float e=saturate(dot(N,V)); float w=saturate(F.g*2.-.35);
return saturate(pow(e,1.7)*1.25*lerp(.55,1.15,w)-(1.-Fade)*.35)*Fade;""",{"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"F":(fine,"RGB"),"Fade":number("Fade",.85)},1)
    prop(f,MP.MP_OPACITY)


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
        if not tex: raise RuntimeError("PLEK_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item

# What the parts of a model wear: the materials of the town, and our own.
WEAR={}
for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","concrete","teak","darkglass","rock","mosaic","glow","lamp","bord","muurplaat"): WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+slot)
WEAR["kamer"]=lib.load_asset(STAD+"/M_StadKamer"); WEAR["affiche"]=lib.load_asset(STAD+"/M_StadPlaat"); WEAR["scherm"]=lib.load_asset(STAD+"/M_StadScherm")
WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf"); WEAR["flora"]=lib.load_asset(SHIP+"/MI_Ship_flora"); WEAR["raam"]=lib.load_asset(STAD+"/M_StadRaam")
def stone(slot,sheet,tint=(1.,1.,1.),**more):
    WEAR[slot]=instance("MI_Plek_"+slot,"M_PlekMuur",more,{"Map":DEST+"/T_Plek%s_D"%sheet,"Bump":DEST+"/T_Plek%s_N"%sheet,"Packed":DEST+"/T_Plek%s_M"%sheet},{"Tint":tint})
stone("steen","Steen",(1.62,1.72,1.90),SpanX=520.,SpanY=520.,Moss=.35,Grey=.25); stone("steenblok","Blok",(2.0,2.05,2.1),SpanX=420.,SpanY=420.,Moss=.5,Grey=.3)
stone("kei","Kei",(1.35,1.32,1.28),SpanX=360.,SpanY=360.,Moss=.28); stone("leien","Lei",(1.02,1.50,2.75),Own=1.,Moss=.25,Grey=.8); stone("dak","Lei",(2.3,2.3,2.3),Own=1.,Moss=.2,Grey=1.)
stone("plank","Hout",(2.0,1.62,1.22),Own=1.,Moss=0.); stone("golf","Golf",(2.5,2.5,2.6),SpanX=260.,SpanY=260.,Moss=0.,Grey=.9); stone("muur","Muur",(1.9,1.85,1.75),SpanX=440.,SpanY=440.,Moss=.6)
stone("steenrond","Steen",(1.62,1.72,1.90),Own=1.,Moss=.35,Grey=.25); stone("plankdonker","Hout",(1.18,.86,.60),Own=1.,Moss=.05)
stone("steentrap","Steen",(1.95,2.1,2.35),Own=1.,Moss=.12,Grey=.45); stone("steentreden","Steen",(1.95,2.1,2.35),SpanX=520.,SpanY=520.,Moss=.12,Grey=.45)       # the winding stair: light, for it lies in the shadow of the tower
stone("touw","Hout",(3.,2.5,1.6),Own=1.,Moss=0.,Deep=.3)
WEAR["roest"]=lib.load_asset(DEST+"/M_PlekStaal"); WEAR["staal"]=instance("MI_Plek_staal","M_PlekStaal",{"Rust":.02})
WEAR["doek"]=lib.load_asset(DEST+"/M_PlekDoek"); WEAR["banier"]=instance("MI_Plek_banier","M_PlekDoek",{"Hang":1.,"Size":14.,"Speed":2.2}); WEAR["zeil"]=instance("MI_Plek_zeil","M_PlekDoek",{"Hang":1.,"Size":9.,"Speed":1.3})
WEAR["vlagdoek"]=instance("MI_Plek_vlagdoek","M_PlekDoek",{"Size":30.,"Speed":4.})
WEAR["goud"]=lib.load_asset(DEST+"/M_PlekGoud"); WEAR["vlam"]=lib.load_asset(DEST+"/M_PlekVlam"); WEAR["rook"]=lib.load_asset(DEST+"/M_PlekRook"); WEAR["water"]=lib.load_asset(POOL)
for part,tint,more in (("Romp",(2.1,1.75,1.45),{}),("Dek",(1.9,1.65,1.35),{}),("Achter",(1.75,1.6,1.45),{}),("Detail",(1.6,1.45,1.3),{}),("Binnen",(1.6,1.4,1.2),{}),("Tuig",(1.7,1.45,1.2),{}),("Zeil",(3.6,3.3,2.8),{"Grey":.7,"Blow":14.,"Glow":.04})):
    WEAR["schip"+part.lower()]=instance("MI_Plek_Schip"+part,"M_PlekSchip",more,{"Map":DEST+"/T_PlekSchip%s_D"%part,"Bump":DEST+"/T_PlekSchip%s_N"%part,"Packed":DEST+"/T_PlekSchip%s_M"%part},{"Tint":tint})
WEAR["brugbol"]=lib.load_asset(DEST+"/M_PlekBol")
WEAR["fan"]=lib.load_asset(DEST+"/M_PlekFan"); WEAR["net"]=lib.load_asset(DEST+"/M_PlekNet"); WEAR["beeld"]=lib.load_asset(DEST+"/M_PlekBeeld")
SHEETS=("net","rook","water")      # masked or see-through: not for Nanite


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
    mesh,path="SM_Plek"+name,DEST+"/SM_Plek"+name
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
    u.log("PLEK_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("PLEK_FAILED "+problem)
if problems: raise RuntimeError("PLEK_FAILED %d problems"%len(problems))
u.log("PLEK_READY %d"%count)
