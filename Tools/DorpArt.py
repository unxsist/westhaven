"""The villages and the country of round six: materials and models (Art/Dorp, made by Tools/dorp) in /Game/Island/Dorp.
Runs inside the Unreal editor, after StadArt.py and KerstArt.py: it borrows the helpers of StadArt and the paint, wood, windows and leaves it made.
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/DorpArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: DORP_TEXTURE, DORP_MATERIAL, DORP_MESH, DORP_READY; anything wrong says DORP_FAILED and raises at the end."""
from pathlib import Path
_stad=Path(__file__).with_name("StadArt.py")
_text=_stad.read_text(encoding="utf8")
_real=__file__
exec(compile(_text[:_text.index('@material("M_StadVast")')],str(_stad),"exec"))
exec(compile(_text[_text.index("def import_mesh("):_text.index("stats=json.loads(")],str(_stad),"exec"))
STAD="/Game/Island/Stad"
KERST="/Game/Kerst"
DEST="/Game/Island/Dorp"
ART=ROOT/"Art"/"Dorp"
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Island"/"Dorp"
lib.make_directory(DEST); content.mkdir(parents=True,exist_ok=True)
marks_file=content/"DorpArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
problems=[]
BOOK.clear()
# The picture of the snow line belongs to StadArt.py: without it every material with snow on it would come out broken, so stop before one is made.
GRENS=STAD+"/T_StadSneeuwgrens"
if not lib.does_asset_exist(GRENS): raise RuntimeError("DORP_FAILED missing "+GRENS)

for f in sorted((ART/"Tex").glob("T_Dorp*.*")):
    mark=digest(f)
    if fresh(f.stem,mark): continue
    item=bring(f)
    if f.stem.endswith("_N"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
    elif f.stem.endswith("_M"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(item,False); keep(f.stem,mark); u.log("DORP_TEXTURE "+f.stem)


def make(name):
    """As in StadArt, but its version is the text of this file's piece: inspect does not know code that came out of exec."""
    global mat
    f,settings,mark=BOOK[name]
    mark=digest("grens",HELPERS,mark,ROOM_,LUMPS_,sorted((k,str(v)) for k,v in settings.items()))
    path=DEST+"/"+name
    if fresh(name,mark): return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path); ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    nanite=settings.get("nanite",True)
    for k,v in settings.items():
        if k!="nanite": mat.set_editor_property(k,v)
    for use in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,)+((u.MaterialUsage.MATUSAGE_NANITE,) if nanite else ()): ed.set_base_material_usage(mat,use)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("DORP_FAILED "+name)
    keep(name,mark); u.log("DORP_MATERIAL "+name)
    return mat
_mine=Path(_real).read_text(encoding="utf8")
def material(name,**settings):
    def wrap(f):
        start=_mine.index('@material("%s"'%name); ends=[e for e in (_mine.find("\n@material(",start+5),_mine.find("\n# ----",start+5)) if e>0]
        BOOK[name]=(f,settings,_mine[start:min(ends)]); return f
    return wrap
def painted():
    """The colour on the corners of a model, made linear, and its fourth number."""
    vc=node("VertexColor")
    return code("Rest=A; return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Rest":1})
def view():
    """From the glass to the eye, along the picture and out of the wall."""
    t=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    link(node("CameraVectorWS"),t,"")
    return t
LUMPS_="""float n1=sin(q.x*1.7+2.1*sin(q.y*1.3))*sin(q.y*1.9+1.7*sin(q.z*.8)), n2=sin(q.x*4.1+1.3*sin(q.z*3.1))*sin(q.z*3.7+q.y*4.3);"""


@material("M_DorpMuur")
def _():
    """A wall of blocks or plaster in metres (Tools/gevel/bouw.py gives the coordinates), divided by its own mean colour, times the colour it was painted
    with; splashes at the foot, snow on what lies flat."""
    c=painted(); up=node("VertexNormalWS"); p=node("WorldPosition"); uv=node("TextureCoordinate")
    q=code("return UV/Span;",{"UV":uv,"Span":number("Span",3.)},2)
    d,n,m=texture(DEST+"/T_DorpBlok_D",q,"Map"),texture(DEST+"/T_DorpBlok_N",q,"Bump"),texture(DEST+"/T_DorpBlok_M",q,"Packed")
    broad=texture(NOISE,down(2300.,.4))
    s=code("""
float3 grain=lerp(float3(1,1,1),D/max(Mean.rgb,.02),Strength);
float3 c=C*grain*lerp(.86,1.08,saturate(Broad.r*1.8-.2));
float foot=(WP.z-OP.z)*.01;
c*=lerp(1.,.80,saturate(1.-foot/.9)*saturate(Broad.g*2.2-.1)*step(abs(N.z),.5));
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(saturate(M.g*.4+.52),.6,cap),.25,wet*.8);
Ao=lerp(1.,M.r,.8);
return lerp(saturate(c),float3(.86,.9,.97),cap)*lerp(1.,.70,wet);""",{"C":(c,"return"),"D":(d,"RGB"),"M":(m,"RGB"),"WP":p,"OP":node("ObjectPositionWS"),"N":up,"Broad":(broad,"RGB"),
        "Mean":colour("Mean",.38,.29,.19),"Strength":number("Strength",.8),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Ao":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Ao"),MP.MP_AMBIENT_OCCLUSION)
    prop(code("return normalize(float3(B.xy*K,B.z));",{"B":(n,"RGB"),"K":number("Relief",1.)}),MP.MP_NORMAL)


# The room behind a pane. A: the number of the pane in its building, so no two neighbours show the same room.
ROOM_="""
float3 r=float3(-V.xy,max(.06,V.z));
float2 S=float2(Wide,High), p=(UV-.5)*S;
float2 e=select(abs(r.xy)<1e-4,float2(1e-4,1e-4),r.xy);
float2 t2=(S*.5*sign(e)-p)/e;
float t=min(min(t2.x,t2.y),Deep/r.z);
float3 h=float3(p+r.xy*t,r.z*t);
float2 q=clamp(h.xy*(Eye/(Eye+h.z))/S+.5,0.,1.);
q.y=.5+(q.y-.5)*Crop;
float n=frac(sin(dot(floor(float3(IP.xy*.013,IP.z*.0071)),float3(12.9898,78.233,37.719))+(1.-A)*41.3)*43758.5453);
Hash=frac(n*57.31+A*3.7);
float k=floor(n*30.);
float2 cell=k<28.?float2(fmod(k,7.),floor(k/7.)):float2(7.,k-28.); float size=1.;
if(West>1.5) { cell=float2(n<.4?0.:4.,6.); size=2.; }                          // a shop with full shelves
else if(West>.5) { k=floor(n*24.); cell=k<20.?float2(fmod(k,5.),floor(k/5.)):float2(7.,1.); }   // a bed and a lamp, or the curtains closed
Fade=saturate(max(fwidth(UV.x),fwidth(UV.y))*2.2-.25);
return (cell+(q*.9+.05)*size)/8.;"""


@material("M_DorpKamer")
def _():
    """The windows of the houses: a furnished room behind every pane, curtains here and there; after dark most of them are lit, warm."""
    uv,v=node("TextureCoordinate"),view(); vc=node("VertexColor")
    q=code(ROOM_,{"V":v,"UV":uv,"IP":node("ObjectPositionWS"),"A":(vc,"A"),"Wide":number("Wide",1.5),"High":number("High",2.),"Deep":number("Deep",2.6),"Eye":number("Eye",3.6),"Crop":number("Crop",1.),"West":number("West",0.)},2,{"Hash":1,"Fade":1})
    d=texture(SHIP+"/T_ShipCabin_D",(q,"return"),None,code("return UV*.11;",{"UV":uv},2))
    s=code("""
float f=pow(1.-saturate(V.z),4.), H2=frac(H*7.77), H3=frac(H*13.31);
float3 tint=pow(max(C,0.),2.2);
float3 room=lerp(D,float3(.30,.27,.23),Fade);
float side=abs(UV.x-.5)*2., fold=.80+.20*sin(UV.x*Wide*62.);
float3 cloth=lerp(float3(.86,.80,.70),lerp(float3(.70,.26,.22),float3(.34,.46,.36),step(.5,H3)),step(.6,H2))*fold;
float curtain=step(H2,.62)*smoothstep(.72,.74,side+.05*sin(UV.y*3.));
float veil=curtain*(1.-Fade*.6);
float on=step(H,Share);
float3 warm=lerp(float3(1.25,.82,.44),float3(1.05,.92,.74),step(.7,H3));
Base=lerp(room*.25,cloth*.55,veil)*tint+float3(.010,.016,.024);
float3 day=lerp(room*.55,cloth*.05,veil), night=lerp(room*2.9*(.6+.6*H3),cloth*.8,veil)*warm*on+room*.02;
return tint*lerp(day,night,Night)*(1.-.75*f);""",{"D":(d,"RGB"),"V":v,"UV":uv,"C":(vc,""),"H":(q,"Hash"),"Fade":(q,"Fade"),"Wide":number("Wide",1.5),"Share":number("Share",.78),"Night":dial("Night")},3,{"Base":3})
    prop((s,"Base"),MP.MP_BASE_COLOR); prop((s,"return"),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.05),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR)


@material("M_DorpPad")
def _():
    """The ground of a place. The fourth number of a corner says how much the hard ground shows (cobbles, ruts, clay); over it lies the soft: trodden snow or dust,
    which fills the joints first. Feet and runners have left marks in it."""
    c=painted(); p=node("WorldPosition"); up=node("VertexNormalWS")
    q=code("return WP.xy/Span;",{"WP":p,"Span":number("Span",240.)},2)
    d,n=texture(STAD+"/T_StadStoep3_D",q,"Map"),texture(STAD+"/T_StadStoep3_N",q,"Bump")
    broad,fine=texture(NOISE,down(1700.,.7)),texture(NOISE,down(310.,2.1)); grain=texture(NOISE,down(43.,.4)); wave=number("Waves",1.)      # Waves 0: hard and flat, asphalt; 1: snow and sand
    s=code("""
float3 q=WP*.03; """+LUMPS_+"""
float hard=saturate(A), low=1.-dot(D,float3(.33,.34,.33))/max(dot(Mean.rgb,float3(.33,.34,.33)),.02)*.55;
float show=smoothstep(.30,.62,hard*1.05+(Broad.g-.42)*.75+(Fine.r-.45)*.35-low*.42)*Stones;
float steps=smoothstep(.52,.70,Fine.g+.30*n2+.12*n1)*saturate(1.2-hard);
float3 soft=Soft.rgb*(1.+(.055*n1-.10*steps)*Waves+(Broad.r-.45)*.16+(Grain.g-.45)*.5*(1.-Waves))*C;
float g=frac(sin(dot(floor(WP*.7),float3(12.9898,78.233,37.719)))*43758.5453);
float3 stone=saturate(D*Tint.rgb)*(1.-.12*Wet);
Rough=lerp(lerp(SoftRough,.34,step(.988,g)*Glitter),lerp(.62,.34,Wet),show);
Show=show; Step=steps;
return lerp(soft,stone,show);""",{"WP":p,"D":(d,"RGB"),"C":(c,"return"),"A":(c,"Rest"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Mean":colour("Mean",.30,.27,.24),"Soft":colour("Soft",.80,.845,.92),"Tint":colour("Tint",1.2,1.2,1.25),
        "SoftRough":number("SoftRough",.78),"Glitter":number("Glitter",1.),"Wet":dial("Wet"),"Stones":number("Stones",1.),"Waves":wave,"Grain":(grain,"RGB")},3,{"Rough":1,"Show":1,"Step":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop(node("Constant",r=.3),MP.MP_SPECULAR)
    prop(code("""float3 q=WP*.045; """+LUMPS_+"""float2 e=float2(cos(q.x*2.1+n2),sin(q.y*2.3+n1))*.10*(1.-.5*Show)*Waves+(Fine.rg-Fine.gb)*.8*(1.-Show)*lerp(.22,1.,Waves)+(Grain.rg-Grain.gb)*.4*(1.-Waves);
return normalize(float3(B.xy*Show*1.1+e,1.));""",{"B":(n,"RGB"),"Show":(s,"Show"),"WP":p,"Fine":(fine,"RGB"),"Waves":wave,"Grain":(grain,"RGB")}),MP.MP_NORMAL)


@material("M_DorpStof")
def _():
    """Loose sand and clay against walls and on floors."""
    c=painted(); p=node("WorldPosition"); broad,fine=texture(NOISE,down(900.,.3)),texture(NOISE,down(170.,1.4))
    s=code("""float3 q=WP*.05; """+LUMPS_+"""Rough=.92; return C*(1.+(B.r-.45)*.35+(F.g-.45)*.30+.05*n1)*lerp(1.,.62,Wet);""",{"C":(c,"return"),"WP":p,"B":(broad,"RGB"),"F":(fine,"RGB"),"Wet":dial("Wet")},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop(node("Constant",r=.2),MP.MP_SPECULAR)


@material("M_DorpIjs")
def _():
    """Polished ice and still water: the colour of the corners, clear and glossy, scratched by runners along its way, a cold light in it by night."""
    c=painted(); p=node("WorldPosition"); fine=texture(NOISE,down(260.,.9))
    s=code("""float3 q=WP*.02; """+LUMPS_+"""
float blue=saturate((C.b-C.r)*2.2), frosty=smoothstep(.38,.62,F.r+.18*n1)*(.35+.65*(1.-blue));
Rough=lerp(.09+.10*F.g,.62,frosty);
float f=pow(1.-saturate(dot(N,V)),3.);
Glow=C*float3(.35,.75,1.)*(.05+.10*f)*blue*lerp(1.,.55,Night);
return lerp(C*(.92+.12*n2),float3(.84,.90,.97),frosty*.55);""",{"C":(c,"return"),"WP":p,"F":(fine,"RGB"),"N":node("PixelNormalWS"),"V":node("CameraVectorWS"),"Night":dial("Night")},3,{"Rough":1,"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.7),MP.MP_SPECULAR)


@material("M_DorpGlas",nanite=False,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True)
def _():
    """Clean glass: one sees through it, and it catches the sky at a slant; at night a little of the light inside."""
    c=painted(); f=code("return pow(1.-abs(dot(N,V)),3.);",{"N":node("VertexNormalWS"),"V":node("CameraVectorWS")},1)
    mat.set_editor_property("translucency_lighting_mode",u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    prop(code("return C*.35;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.07),MP.MP_ROUGHNESS)
    prop(code("return saturate(.10+.55*F);",{"F":f},1),MP.MP_OPACITY)


@material("M_DorpKristal")
def _():
    """Crystal: light from inside, brighter where it is seen edge on, breathing slowly, each bunch in its own time."""
    c=painted(); p=node("WorldPosition")
    s=code("""float3 k=floor(WP*.012); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
float f=pow(1.-saturate(dot(N,V)),2.); float beat=.72+.28*sin(T*(.5+.6*h)+h*20.);
return C*(1.1+3.4*f)*beat*Power;""",{"C":(c,"return"),"WP":p,"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time"),"Power":number("Power",1.6)})
    prop((c,"return"),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.12),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)


@material("M_DorpLoop")
def _():
    """Bulbs that run round a sign or a roof: the fourth number of a bulb is its turn, six groups after each other. By day a soft gleam."""
    c=painted()
    s=code("""
float k=frac(A-T*Speed); float on=smoothstep(.55,.95,cos(k*6.2831853)*.5+.5);
return C*lerp(Day,Dark,Night)*(.10+on);""",{"C":(c,"return"),"A":(c,"Rest"),"T":node("Time"),"Speed":number("Speed",.7),"Day":number("Day",3.),"Dark":number("Dark",11.),"Night":dial("Night")})
    prop((c,"return"),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.35),MP.MP_ROUGHNESS)


# --------------------------------------------------------------- what the parts of a model wear
for name in BOOK: make(name)
def instance(name,parent,scalars={},maps={},vectors={}):
    path=DEST+"/"+name
    mark=digest(parent,sorted(scalars.items()),sorted(maps.items()),sorted(vectors.items()))
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    if marks.get(name)==mark: return item
    ed.set_material_instance_parent(item,lib.load_asset(parent))
    for k,v in scalars.items(): ed.set_material_instance_scalar_parameter_value(item,k,float(v))
    for k,v in maps.items():
        tex=lib.load_asset(v)
        if not tex: raise RuntimeError("DORP_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item
def lin(r,g,b): return tuple((x/255.)**2.2 for x in (r,g,b))
WEAR={}
WEAR["blok"]=instance("MI_Dorp_blok",DEST+"/M_DorpMuur",dict(Span=3.,Strength=.8),{},{"Mean":lin(165,146,116)})
WEAR["stuc"]=instance("MI_Dorp_stuc",DEST+"/M_DorpMuur",dict(Span=3.,Strength=.55,Relief=.5),{"Map":STAD+"/T_StadStuc_D","Bump":STAD+"/T_StadStuc_N"},{"Mean":(.42,.42,.42)})
WEAR["kamer"]=instance("MI_Dorp_kamer",DEST+"/M_DorpKamer")
WEAR["kamerbreed"]=instance("MI_Dorp_kamerbreed",DEST+"/M_DorpKamer",dict(Wide=3.,High=2.6,Deep=3.4,Eye=4.6,Crop=.62))
WEAR["kamerwest"]=instance("MI_Dorp_kamerwest",DEST+"/M_DorpKamer",dict(West=1.,Share=.7)); WEAR["kamerwinkel"]=instance("MI_Dorp_kamerwinkel",DEST+"/M_DorpKamer",dict(West=2.,Wide=3.,High=2.6,Deep=3.4,Eye=4.6,Crop=.8,Share=.95))
WEAR["padwinter"]=instance("MI_Dorp_padwinter",DEST+"/M_DorpPad",dict(Span=240.),{},{"Tint":(1.25,1.22,1.25)})
WEAR["padgoud"]=instance("MI_Dorp_padgoud",DEST+"/M_DorpPad",dict(Span=260.,SoftRough=.94,Glitter=0.),{},{"Soft":(.50,.27,.145),"Tint":(.95,.62,.40)})
WEAR["grond"]=lib.load_asset(DEST+"/M_DorpStof"); WEAR["ijs"]=lib.load_asset(DEST+"/M_DorpIjs"); WEAR["kristal"]=lib.load_asset(DEST+"/M_DorpKristal"); WEAR["looplicht"]=lib.load_asset(DEST+"/M_DorpLoop")
WEAR["padboer"]=instance("MI_Dorp_padboer",DEST+"/M_DorpPad",dict(Span=230.,SoftRough=.95,Glitter=0.,Waves=.25),{},{"Soft":(.26,.19,.115),"Tint":(1.10,.66,.50)})
WEAR["padzon"]=instance("MI_Dorp_padzon",DEST+"/M_DorpPad",dict(Span=225.,SoftRough=.90,Glitter=0.,Waves=.35),{},{"Soft":(.44,.32,.17),"Tint":(1.16,.93,.62)})
for place in ("padrace","padkart"): WEAR[place]=instance("MI_Dorp_"+place,DEST+"/M_DorpPad",dict(Span=210.,SoftRough=.86,Glitter=0.,Waves=0.,Stones=0.),{},{"Soft":(.115,.122,.13),"Tint":(.92,.95,1.02)})
WEAR["sneeuw"]=lib.load_asset(KERST+"/MI_snow")
WEAR["glass"]=lib.load_asset(DEST+"/M_DorpGlas")
WEAR["riet"]=lib.load_asset("/Game/Island/Gevel/MI_Gevel_riet") or lib.load_asset(STAD+"/MI_Stad_wood")      # thatch and straw: coordinates in metres
for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","concrete","teak","darkglass","rock","mosaic","glow","lamp",*["ruit%02d"%i for i in range(1,17)]):
    WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+slot)
WEAR["dakpan"]=lib.load_asset(SKINS+"/M_RoofClay"); WEAR["leisteen"]=lib.load_asset(SKINS+"/M_RoofSlate"); WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf")
for slot,item in WEAR.items():
    if not item: problems.append("nothing to wear for "+slot)


# ------------------------------------------------------------------ models
count=0
for plan_file in sorted((ART/"stats").glob("*.json")):
    name=plan_file.stem; plan=json.loads(plan_file.read_text(encoding="utf8"))
    mesh,path="SM_Dorp"+name,DEST+"/SM_Dorp"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],"2" if "sneeuw" in plan["slots"] else "3" if "riet" in plan["slots"] else "1"); before=len(problems)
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
    n.set_editor_property("enabled","glass" not in plan["slots"])
    if "leaf" in plan["slots"]:
        try: n.set_editor_property("shape_preservation",u.NaniteShapePreservation.PRESERVE_AREA)
        except Exception as e: u.log("DORP_NOTE no shape preservation: %s"%e)
    model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in entries:
        slot=str(e.material_slot_name)
        if not WEAR.get(slot): problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",WEAR[slot])
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    if len(problems)==before: keep(mesh,mark)
    count+=1
    u.log("DORP_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("DORP_FAILED "+problem)
if problems: raise RuntimeError("DORP_FAILED %d problems"%len(problems))
u.log("DORP_READY %d"%count)
