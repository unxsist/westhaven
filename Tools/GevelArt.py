"""The new buildings of round six: wall pictures, materials and models (Art/Gevel, made by Tools/gevel) in /Game/Island/Gevel.
Runs inside the Unreal editor, after StadArt.py: it borrows the helpers of that script and the paint, wood, windows and leaves it made.
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/GevelArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: STAD_MATERIAL, GEVEL_TEXTURE, GEVEL_MESH, GEVEL_READY; anything wrong says GEVEL_FAILED and raises at the end."""
from pathlib import Path
_stad=Path(__file__).with_name("StadArt.py")
_text=_stad.read_text(encoding="utf8")
_real=__file__
# Only its helpers, up to the first material, and the importer of models.
exec(compile(_text[:_text.index('@material("M_StadVast")')],str(_stad),"exec"))
exec(compile(_text[_text.index("def import_mesh("):_text.index("stats=json.loads(")],str(_stad),"exec"))
STAD="/Game/Island/Stad"
DEST="/Game/Island/Gevel"
ART=ROOT/"Art"/"Gevel"
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Island"/"Gevel"
lib.make_directory(DEST); content.mkdir(parents=True,exist_ok=True)
marks_file=content/"GevelArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
problems=[]
BOOK.clear()

for f in sorted((ART/"Tex").glob("T_Gevel*.*")):
    mark=digest(f)
    if fresh(f.stem,mark): continue
    item=bring(f)
    if f.stem.endswith("_N"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
    elif f.stem.endswith("_M"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
    elif "Affiche" in f.stem: item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7)
    lib.save_loaded_asset(item,False); keep(f.stem,mark); u.log("GEVEL_TEXTURE "+f.stem)


def make(name):
    """As in StadArt, but its version is the text of this file's piece: inspect does not know code that came out of exec."""
    global mat
    f,settings,mark=BOOK[name]
    mark=digest(HELPERS,mark,ROOM_)
    path=DEST+"/"+name
    if fresh(name,mark): return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path); ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    for use in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,u.MaterialUsage.MATUSAGE_NANITE): ed.set_base_material_usage(mat,use)
    for k,v in settings.items(): mat.set_editor_property(k,v)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("GEVEL_FAILED "+name)
    keep(name,mark); u.log("STAD_MATERIAL "+name)
    return mat
_mine=Path(_real).read_text(encoding="utf8")
def material(name,**props):
    def wrap(f):
        start=_mine.index('@material("%s"'%name); ends=[e for e in (_mine.find("\n@material(",start+5),_mine.find("\n# ----",start+5)) if e>0]
        BOOK[name]=(f,props,_mine[start:min(ends)]); return f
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


@material("M_GevelMuur")
def _():
    """A wall: a photographed brick, stone or plaster (Tools/gevel gives coordinates in metres) divided by its own mean colour, times the
    colour the model was painted with. Custom data 0 (0 to 15) gives a copy another colour. Rain, snow, splashes at the foot, streaks."""
    c=painted(); up=node("VertexNormalWS"); p=node("WorldPosition"); uv=node("TextureCoordinate")
    q=code("return UV/Span;",{"UV":uv,"Span":number("Span",2.)},2)
    d,n,m=texture(DEST+"/T_GevelRood_D",q,"Map"),texture(DEST+"/T_GevelRood_N",q,"Bump"),texture(DEST+"/T_GevelRood_M",q,"Packed")
    broad=texture(NOISE,down(2300.,.4)); streak=texture(NOISE,code("return UV*float2(.21,.017)+.37;",{"UV":uv},2))
    s=code("""
static const float3 Hue[16]={float3(.50,.13,.075),float3(.62,.30,.13),float3(.80,.62,.36),float3(.36,.12,.085),float3(.72,.44,.24),float3(.84,.78,.66),float3(.46,.19,.14),float3(.62,.50,.38),
 float3(.90,.78,.54),float3(.82,.42,.30),float3(.40,.60,.66),float3(.90,.64,.24),float3(.48,.64,.42),float3(.86,.84,.80),float3(.86,.52,.47),float3(.32,.44,.62)};
float top=max(C.r,max(C.g,C.b)), low=min(C.r,min(C.g,C.b));
float3 paint=C;
if(Pick>-.5) paint=lerp(C,Hue[clamp(int(Pick+.5),0,15)]*top/max(Bright,.05),smoothstep(.10,.30,(top-low)/max(top,.01)));
float3 grain=lerp(float3(1,1,1),D/max(Mean.rgb,.02),Strength);
float3 c=paint*grain*lerp(.84,1.10,saturate(Broad.r*1.8-.2))*lerp(1.,lerp(.80,1.05,saturate(Streak.g*1.9-.25)),.7);
float foot=(WP.z-OP.z)*.01;
c*=lerp(1.,.74,saturate(1.-foot/1.1)*saturate(Broad.g*2.2-.1)*step(abs(N.z),.5));
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.25)*(1.-cap);
Rough=lerp(lerp(saturate(M.g*.4+.52),.6,cap),.25,wet*.8);
Ao=lerp(1.,M.r,.8);
return lerp(saturate(c),float3(.86,.9,.97),cap)*lerp(1.,.70,wet);""",{"C":(c,"return"),"D":(d,"RGB"),"M":(m,"RGB"),"Pick":custom(0,-1.),"WP":p,"OP":node("ObjectPositionWS"),"N":up,"Broad":(broad,"RGB"),"Streak":(streak,"RGB"),
        "Mean":colour("Mean",.27,.135,.08),"Strength":number("Strength",.9),"Bright":number("Bright",.6),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Ao":1})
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
float2 cell=k<28.?float2(fmod(k,7.),floor(k/7.)):float2(7.,k-28.);
Fade=saturate(max(fwidth(UV.x),fwidth(UV.y))*2.2-.25);
return (cell+q*.9+.05)/8.;"""
def room(wide,high,deep,eye,crop):
    uv,v=node("TextureCoordinate"),view(); vc=node("VertexColor")
    q=code(ROOM_,{"V":v,"UV":uv,"IP":node("ObjectPositionWS"),"A":(vc,"A"),"Wide":number("Wide",wide),"High":number("High",high),"Deep":number("Deep",deep),"Eye":number("Eye",eye),"Crop":number("Crop",crop)},2,{"Hash":1,"Fade":1})
    d=texture(SHIP+"/T_ShipCabin_D",(q,"return"),None,code("return UV*.11;",{"UV":uv},2))
    return uv,v,q,d,vc


@material("M_GevelKamer")
def _():
    """The windows of the houses: a furnished room behind every pane, curtains here and there, a share of them lit after dark."""
    uv,v,q,d,vc=room(1.5,2.0,2.6,3.6,1.)
    s=code("""
float f=pow(1.-saturate(V.z),4.), H2=frac(H*7.77), H3=frac(H*13.31);
float3 tint=pow(max(C,0.),2.2);
float3 room=lerp(D,float3(.30,.27,.23),Fade);
// curtains: at both sides, or none; a roller blind in one in nine
float side=abs(UV.x-.5)*2., fold=.80+.20*sin(UV.x*Wide*62.);
float3 cloth=lerp(float3(.86,.80,.70),lerp(float3(.70,.34,.26),float3(.30,.46,.56),step(.5,H3)),step(.6,H2))*fold;
float curtain=step(H2,.55)*smoothstep(.72,.74,side+.05*sin(UV.y*3.)), blind=step(.89,H3)*step(UV.y,.25+.5*H2);
float veil=max(curtain,blind)*(1.-Fade*.6);
float on=step(H,Share);
float3 warm=lerp(float3(1.25,.86,.50),float3(1.,.95,.86),step(.7,H3));
Base=lerp(room*.25,cloth*.55,veil)*tint+float3(.010,.016,.024);
float3 day=lerp(room*.55,cloth*.05,veil), night=lerp(room*2.7*(.5+.7*H3),cloth*.75,veil)*warm*on+room*.02;
return tint*lerp(day,night,Night)*(1.-.75*f);""",{"D":(d,"RGB"),"V":v,"UV":uv,"C":(vc,""),"H":(q,"Hash"),"Fade":(q,"Fade"),"Wide":number("Wide",1.5),"Share":number("Share",.58),"Night":dial("Night")},3,{"Base":3})
    prop((s,"Base"),MP.MP_BASE_COLOR); prop((s,"return"),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.05),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR)


@material("M_GevelKantoor")
def _():
    """The glass of the new towers: it mirrors the sky, and behind the mirror there are rooms, some with a blind half down."""
    uv,v,q,d,vc=room(1.6,2.8,3.4,4.4,.72)
    s=code("""
float f=pow(1.-saturate(V.z),4.), H2=frac(H*7.77), H3=frac(H*13.31);
float3 tint=pow(max(C,0.),2.2);
float3 room=lerp(D,float3(.27,.27,.26),Fade);
float drop=H2<.35?.12+.55*H3:0.;
float blind=step(UV.y,drop)*(1.-Fade*.7); float3 slat=float3(.74,.72,.66)*(.82+.18*step(.35,frac(UV.y*High*9.)));
float on=step(H,Share);
float3 warm=lerp(float3(1.2,.88,.56),float3(.86,.97,1.12),step(.6,H3));
Base=lerp(tint*float3(.20,.32,.40),slat*.5,blind*.7);
float3 day=lerp(room*.36*tint,slat*.05,blind), night=lerp(room*2.4*(.5+.6*H2),slat*.9,blind)*warm*on+float3(.004,.007,.012);
return lerp(day,night,Night)*(1.-.8*f);""",{"D":(d,"RGB"),"V":v,"UV":uv,"C":(vc,""),"H":(q,"Hash"),"Fade":(q,"Fade"),"High":number("High",2.8),"Share":number("Share",.5),"Night":dial("Night")},3,{"Base":3})
    prop((s,"Base"),MP.MP_BASE_COLOR); prop((s,"return"),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.06),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR); prop(node("Constant",r=.42),MP.MP_METALLIC)


@material("M_GevelLoop")
def _():
    """Bulbs that run round a sign: the fourth number of a bulb is its turn, six groups after each other."""
    c=painted()
    s=code("""
float k=frac(A-T*Speed); float on=smoothstep(.55,.95,cos(k*6.2831853)*.5+.5);
return C*lerp(Day,Dark,Night)*(.10+on);""",{"C":(c,"return"),"A":(c,"Rest"),"T":node("Time"),"Speed":number("Speed",.9),"Day":number("Day",3.4),"Dark":number("Dark",13.),"Night":dial("Night")})
    prop((c,"return"),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.35),MP.MP_ROUGHNESS)


@material("M_GevelPlaat")
def _():
    """The posters of cinema and theatre: six on one sheet, the fourth number of the corners picks one. Lit from behind after dark."""
    uv=node("TextureCoordinate"); vc=node("VertexColor")
    q=code("""float k=clamp(floor(A*6.),0.,5.);
return (float2(fmod(k,3.),floor(k/3.))+clamp(UV,.006,.994))*float2(.33349,.5);""",{"UV":uv,"A":(vc,"A")},2)
    d=texture(DEST+"/T_GevelAffiche_D",q,None,code("return UV*float2(.333,.5);",{"UV":uv},2))
    prop((d,"RGB"),MP.MP_BASE_COLOR); prop(node("Constant",r=.32),MP.MP_ROUGHNESS)
    prop(code("return D*lerp(.10,1.5,Night);",{"D":(d,"RGB"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_GevelDeur")
def _():
    """The leaves of the front doors and the play balls: glossy paint in the colour the copy was given (custom data 0 to 2, linear),
    lighter and darker where the model was painted so."""
    c=painted(); up=node("VertexNormalWS")
    d,n,m=texture(SHIP+"/T_ShipPaint_D",None,"Map"),texture(SHIP+"/T_ShipPaint_N",None,"Bump"),texture(SHIP+"/T_ShipPaint_M",None,"Packed")
    s=code("""
float wet=Wet*saturate(N.z+.35);
Rough=lerp(saturate(M.g*.42),.16,wet*.75);
return saturate(D*C*float3(R,G,B)*1.75)*lerp(1.,.78,wet);""",{"D":(d,"RGB"),"C":(c,"return"),"R":custom(0,.55),"G":custom(1,.06),"B":custom(2,.05),"M":(m,"RGB"),"N":up,"Wet":dial("Wet")},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((n,"RGB"),MP.MP_NORMAL)


@material("M_GevelDoek",two_sided=True,max_world_position_offset_displacement=60.)
def _():
    """The wash, pennants and cut paper over the street: held where UV.y is 0, its hem moves in the wind. The sun shines through it.
    Custom data 0: how hard it was knocked just now (0 to 1)."""
    c=painted(); uv=node("TextureCoordinate"); n=node("VertexNormalWS"); p=node("ObjectPositionWS")
    t=code("return UV*float2(3.,4.);",{"UV":uv},2)
    d,b=texture(SHIP+"/T_ShipFabric_D",t,"Map"),texture(SHIP+"/T_ShipFabric_N",t,"Bump")
    w=code("""
float s=dot(P.xy,float2(.013,.021)), gust=.55+.45*sin(T*.37+s*.2)*sin(T*.83+s*.13);
float hard=lerp(gust,3.2,saturate(Kick)), f=UV.y*UV.y*.7+UV.y*.3;
return N*(sin(UV.y*4.1+UV.x*2.3-T*2.9+s+L.x*.012)*Size*hard+Size*.5*gust)*f+float3(0,0,1)*abs(sin(T*7.+L.x*.02))*Kick*f*18.;""",{"UV":uv,"N":n,"P":p,"L":node("LocalPosition"),"T":node("Time"),"Size":number("Size",9.),"Kick":custom(0,0.)})
    prop(w,MP.MP_WORLD_POSITION_OFFSET)
    s=code("return D*C*1.6;",{"D":(d,"RGB"),"C":(c,"return")})
    prop(s,MP.MP_BASE_COLOR); prop(node("Constant",r=.88),MP.MP_ROUGHNESS); prop((b,"RGB"),MP.MP_NORMAL)
    prop(code("return C*lerp(.10,.012,Night);",{"C":s,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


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
        if not tex: raise RuntimeError("GEVEL_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item
def lin(r,g,b): return tuple((x/255.)**2.2 for x in (r,g,b))
WEAR={}
def wall(slot,sheet,span,mean,**more):
    WEAR[slot]=instance("MI_Gevel_"+slot,DEST+"/M_GevelMuur",dict(Span=span,**more),{"Map":DEST+"/T_Gevel%s_D"%sheet,"Bump":DEST+"/T_Gevel%s_N"%sheet,"Packed":DEST+"/T_Gevel%s_M"%sheet},{"Mean":mean})
wall("baksteen","Rood",1.4,lin(142,103,80),Strength=.95,Relief=1.2)
wall("steenlicht","Licht",2.0,lin(160,132,113),Strength=.9)
wall("blok","Blok",3.0,lin(165,146,116),Strength=.8)
wall("riet","Riet",2.6,lin(157,136,104),Strength=1.,Relief=1.5)
WEAR["stuc"]=instance("MI_Gevel_stuc",DEST+"/M_GevelMuur",dict(Span=3.,Strength=.55,Relief=.5),{"Map":STAD+"/T_StadStuc_D","Bump":STAD+"/T_StadStuc_N","Packed":DEST+"/T_GevelBlok_M"},{"Mean":(.42,.42,.42)})
WEAR["kamer"]=instance("MI_Gevel_kamer",DEST+"/M_GevelKamer")
WEAR["kamerbreed"]=instance("MI_Gevel_kamerbreed",DEST+"/M_GevelKamer",dict(Wide=3.,High=2.6,Deep=3.4,Eye=4.6,Crop=.62))
WEAR["kantoor"]=lib.load_asset(DEST+"/M_GevelKantoor"); WEAR["looplicht"]=lib.load_asset(DEST+"/M_GevelLoop"); WEAR["affiche"]=lib.load_asset(DEST+"/M_GevelPlaat"); WEAR["doek"]=lib.load_asset(DEST+"/M_GevelDoek"); WEAR["deurverf"]=lib.load_asset(DEST+"/M_GevelDeur")
for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","concrete","teak","darkglass","rock","mosaic","glow","lamp",*["ruit%02d"%i for i in range(1,17)]):
    WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+slot)
WEAR["dakpan"]=lib.load_asset(SKINS+"/M_RoofClay"); WEAR["leisteen"]=lib.load_asset(SKINS+"/M_RoofSlate"); WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf")
for slot,item in WEAR.items():
    if not item: problems.append("nothing to wear for "+slot)


# ------------------------------------------------------------------ models
count=0
AGAIN=set((Path(__file__).parent/"gevel"/"opnieuw.txt").read_text().split()) if (Path(__file__).parent/"gevel"/"opnieuw.txt").exists() else set()    # imported once from a file that was older than its plan
for plan_file in sorted((ART/"stats").glob("*.json")):
    name=plan_file.stem; plan=json.loads(plan_file.read_text(encoding="utf8"))
    mesh,path="SM_Gevel"+name,DEST+"/SM_Gevel"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    if plan.get("fbx")!=plan["digest"]: problems.append("%s: the file is older than its plan (maakb.sh fbx %s)"%(mesh,name))
    mark=digest(plan["digest"],"3" if "leaf" in plan["slots"] else "2" if name in AGAIN else "1")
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
    # No "preserve area" for the leaves: far away it hands the surface of a thousand leaves to the one sheet of roof beside them, and a red sail of forty metres
    # stands on the house (seen over the old city, 23 December).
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
    u.log("GEVEL_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("GEVEL_FAILED "+problem)
if problems: raise RuntimeError("GEVEL_FAILED %d problems"%len(problems))
u.log("GEVEL_READY %d"%count)
