"""The working places of round six (airfield, ports, oil rig, launch centre, explosives ground): pictures, materials and models (Art/Werf, made by
Tools/werf) in /Game/Werf. Runs inside the Unreal editor, after StadArt.py and PlekArt.py: it borrows the helpers of the first and what both made.
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/WerfArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: WERF_TEXTURE, STAD_MATERIAL, WERF_MESH, WERF_READY; anything wrong says WERF_FAILED and raises at the end."""
from pathlib import Path
_stad=Path(__file__).with_name("StadArt.py")
_text=_stad.read_text(encoding="utf8")
_real=__file__
exec(compile(_text[:_text.index('@material("M_StadVast")')],str(_stad),"exec"))
exec(compile(_text[_text.index("def import_mesh("):_text.index("stats=json.loads(")],str(_stad),"exec"))
STAD="/Game/Island/Stad"; PLEK="/Game/Plek"
DEST="/Game/Werf"
ART=ROOT/"Art"/"Werf"
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Werf"
lib.make_directory(DEST); content.mkdir(parents=True,exist_ok=True)
marks_file=content/"WerfArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
problems=[]
BOOK.clear()

for f in sorted((ART/"Tex").glob("T_Werf*.*")):
    mark=digest(f)
    if fresh(f.stem,mark): continue
    item=bring(f)
    if f.stem.endswith("_N"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
    elif f.stem.endswith("_M"):
        item.set_editor_property("srgb",False); item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
    elif "Beeld" in f.stem: item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7)
    lib.save_loaded_asset(item,False); keep(f.stem,mark); u.log("WERF_TEXTURE "+f.stem)

SHARED={}
def make(name):
    """As in StadArt, but its version is the text of this file's piece and of the shader code it shares."""
    global mat
    f,settings,mark=BOOK[name]
    if "sneeuw()" in mark or "lak(" in mark:                       # without gevel's picture of the snow line it would come out without snow, and stay so
        if not lib.does_asset_exist(STAD+"/T_StadSneeuwgrens"): raise RuntimeError("WERF_FAILED no snow line: ./op-zes.sh werf beeld first")
        mark+=" snow line, but not in the air"
    mark=digest(HELPERS,mark,*[SHARED[k] for k in sorted(SHARED) if k in mark],sorted((k,str(v)) for k,v in settings.items()))
    path=DEST+"/"+name
    if fresh(name,mark): return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path); ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    nanite=settings.get("nanite",True)
    for k,v in settings.items():
        if k!="nanite": mat.set_editor_property(k,v)
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    if nanite: ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("WERF_FAILED "+name)
    keep(name,mark); u.log("STAD_MATERIAL "+name)
    return mat
_mine=Path(_real).read_text(encoding="utf8")
def material(name,**settings):
    def wrap(f):
        start=_mine.index('@material("%s"'%name); ends=[e for e in (_mine.find("\n@material(",start+5),_mine.find("\n# ----",start+5)) if e>0]
        BOOK[name]=(f,settings,_mine[start:min(ends)]); return f
    return wrap


# ------------------------------------------------------------------ ground
# One floor for all working places, drawn from the place on the map: slabs with tar between them, every slab its own tone, some of them newer,
# cracks, oil, the dirt that wheels leave, rubber where planes come down, puddles after rain. Nothing lies on top, so nothing flickers.
SHARED["GROUND_CODE"]=GROUND_CODE="""
struct H_ { float h(float2 q) { q=frac(q*float2(.1031,.1030)); q+=dot(q,q.yx+33.33); return frac((q.x+q.y)*q.x); } } R_;
#define LINE(v,m,h_) (saturate(((h_)-abs((v)-(m)))/w+.5)*min(1.,2.*(h_)/w))
float2 P=WP.xy*.01-At.xy; float w=max(length(fwidth(P))*.7,.004);
float noise=saturate(Fine.g*1.9-.28), wide=saturate(Broad.r*1.9-.3), far_=saturate(w*3.-.1);
float3 grain=lerp(D/max(Mean.rgb,.004),1.,.22);
float2 id=floor(P/Size.xy), f=P-id*Size.xy, e=min(f,Size.xy-f);
float one=R_.h(id+3.7), two=R_.h(id*1.7+91.);
float3 c=Tone.rgb*lerp(1.,grain,.75*(1.-far_*.5));
c*=lerp(1.-Vary,1.+Vary*.7,one);
c=lerp(c,Tone.rgb*float3(1.22,1.21,1.17)*lerp(.9,1.1,noise),step(.93,two)*Vary*3.);          // a slab that was laid anew
c*=lerp(.80,1.14,wide)*lerp(.93,1.06,noise);
// the dirt of years, from the air: the photograph of a yard of thirty metres
float yard=dot(Y,float3(.3,.55,.15))/.1345; c*=lerp(1.,saturate(yard),Dirt)*lerp(1.,yard*yard,Dirt*.35);
// tar in the joints; along them the slab is a little darker, and here and there a corner broke off
float joint=max(LINE(e.x,0.,Tar),LINE(e.y,0.,Tar));
c*=1.-.20*Joint*exp(-min(e.x,e.y)/.11)*(.5+.5*noise);
float chip=saturate((.16*R_.h(id+floor(f/Size.xy+.5)*17.)-length(e)*lerp(.6,1.4,noise))/max(w,.02))*Joint;
c=lerp(c,float3(.020,.020,.022),saturate(joint*Joint*lerp(.72,1.,noise)+chip*.8));
// cracks
float crack=0.;
[branch] if(w<.045 && wide>.50) {
    float2 cp=P*.31+float2(noise,wide)*1.1, ci=floor(cp); float a1=9.,a2=9.;
    [loop] for(int i=0;i<9;i++) { float2 o=float2(i%3-1,i/3-1), r=o+float2(R_.h(ci+o),R_.h(ci+o+17.))-frac(cp); float q=dot(r,r); if(q<a1) { a2=a1; a1=q; } else if(q<a2) a2=q; }
    crack=saturate(1.-(sqrt(a2)-sqrt(a1))/.020)*smoothstep(.50,.80,wide)*step(.3,noise)*saturate((.045-w)/.02);
}
c*=1.-.66*crack;
// oil that dripped, in round spots
float2 oc=floor(P/5.3), of=P/5.3-oc-.5; float oh=R_.h(oc+.5);
float spot=step(.62,oh)*saturate(1.-(length(of-(float2(R_.h(oc+5.),R_.h(oc+9.))-.5)*.6)-.05*oh+(noise-.5)*.09)/.085);
c*=1.-.62*Oil*spot*smoothstep(.1,.6,noise+.25);
// wheels: soft dark lanes along the map's axes
float2 lane=abs(frac(P/float2(11.3,13.1)+.13)-.5)*float2(11.3,13.1);
c*=1.-.16*Oil*(exp(-pow((lane.x-.9)/.35,2.))+exp(-pow((lane.y-.9)/.35,2.)))*smoothstep(.25,.75,wide);
// rubber where planes touch down: long black strokes on both sides of the middle
float black=0.;
[branch] if(Strip.y>0.) {
    float d=Strip.y-abs(P.x-Strip.x), zone=smoothstep(24.,52.,d)*smoothstep(128.,66.,d), a=abs(P.y);
    float strokes=saturate(Long.g*2.3-.35);
    black=zone*(exp(-pow((a-2.6)/1.5,2.))+.55*exp(-pow((a-5.4)/2.0,2.)))*lerp(.35,1.2,strokes);
    black+=.28*exp(-pow((a-2.7)/1.2,2.))*strokes;
    c*=lerp(1.,.23,saturate(black));
    c*=1.-.25*LINE(frac(P.y/3.8)*3.8,1.9,.02)*(1.-far_);
}
// a gutter with a grate here and there
float grate=0.;
[branch] if(Drain>0.) {
    float2 g=abs(frac(P/Drain+.5)-.5)*Drain; grate=saturate((.30-max(g.x-.35,g.y))/w+.5);
    float bars=step(.45,frac(P.x*9.)); c=lerp(c,lerp(float3(.012,.012,.013),float3(.16,.16,.165),lerp(bars,.55,far_)),grate);
}
Oily=saturate(spot*Oil+black*.6);
Rough=lerp(lerp(saturate(M.g*.45+.48),.42,Oily*.6),.55,grate);
Bump=lerp(1.,.35,far_)*(1.-grate);
"""
SHARED["WEATHER_CODE"]=WEATHER_CODE="""
float cap=saturate(Snow*1.35-.12-.25*Swept*saturate(1.2-wide*1.6)), low=saturate((.60-wide)*5.+(1.-noise)*.5-.2);
float wet=Wet*(1.-cap), pool=wet*smoothstep(.35,.75,low);
Rough=lerp(lerp(Rough,.33,wet*.75),.045,pool);
Bump*=1.-pool; Bump*=1.-cap*.6;
Rough=lerp(Rough,.62,cap);
return lerp(lerp(c,float3(.86,.9,.97)*lerp(.93,1.,noise),cap*.96)*lerp(1.,.62,wet),float3(.020,.024,.028),pool*.35);"""
def ground(paint):
    down_=lambda cm,turn=0.: down(cm,turn)
    span=lambda k: code("return WP.xy/(Span*%f);"%k,{"WP":node("WorldPosition"),"Span":number("Span",400.)},2)
    q=span(1.)
    d,n,m=texture(DEST+"/T_WerfBeton_D",q,"Map"),texture(DEST+"/T_WerfBeton_N",q,"Bump"),texture(DEST+"/T_WerfBeton_M",q,"Packed")
    yard=texture(DEST+"/T_WerfBaan_D",down_(3000.,.22)); broad,fine=texture(NOISE,down_(3700.,.4)),texture(NOISE,down_(760.,1.))
    long_=texture(NOISE,code("return WP.xy*float2(.000085,.0021);",{"WP":node("WorldPosition")},2))
    extra=""
    inputs={"WP":node("WorldPosition"),"D":(d,"RGB"),"M":(m,"RGB"),"Y":(yard,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Long":(long_,"RGB"),
        "At":node("VectorParameter",parameter_name="At",default_value=u.LinearColor(0,0,0,0)),"Size":node("VectorParameter",parameter_name="Size",default_value=u.LinearColor(6.,6.,0,0)),
        "Strip":node("VectorParameter",parameter_name="Strip",default_value=u.LinearColor(0,0,0,0)),
        "Mean":colour("Mean",.030,.026,.0226),"Tone":colour("Tone",.30,.295,.28),"Vary":number("Vary",.10),"Dirt":number("Dirt",.45),"Tar":number("Tar",.016),"Joint":number("Joint",1.),
        "Oil":number("Oil",.7),"Drain":number("Drain",0.),"Swept":number("Swept",1.),"Wet":dial("Wet"),"Snow":dial("Snow")}
    if paint:
        vc=node("VertexColor"); inputs.update(C=(vc,""),Worn=number("Worn",.5))
        extra="""
float keep=saturate(1.15-Worn*(smoothstep(.40,.85,wide)*.7+smoothstep(.55,.25,noise)*.55+crack+joint*.8+yard*.12-.1));
keep*=1.-.72*saturate(black); keep=lerp(keep,saturate(keep),1.);
c=lerp(c,pow(max(C,0.),2.2)*.86*lerp(.80,1.05,noise)*lerp(1.,saturate(yard),.35),keep); Rough=lerp(Rough,.62,keep*.7);
"""
    s=code(GROUND_CODE+extra+WEATHER_CODE,inputs,3,{"Rough":1,"Bump":1,"Oily":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(float3(N.xy*B*Relief,N.z));",{"N":(n,"RGB"),"B":(s,"Bump"),"Relief":number("Relief",.8)}),MP.MP_NORMAL)
    prop(code("return lerp(.5,.8,1.-O);",{"O":(s,"Oily")},1),MP.MP_SPECULAR)


@material("M_WerfGrond")
def _():
    """GROUND_CODE WEATHER_CODE: floors of concrete and asphalt."""
    ground(False)


@material("M_WerfLijn")
def _():
    """GROUND_CODE WEATHER_CODE: paint on those floors (thin sheets on top of them): it wears through to the very same floor below it."""
    ground(True)


# ---------------------------------------------------------------- things
SHARED["OWN_CODE"]=OWN_CODE="""
float3 a_=abs(N); return (a_.z>.62?L.xy:a_.x>a_.y?float2(L.y,-L.z):float2(L.x,-L.z))/Span;"""
def sneeuw():
    """frost() of StadArt.py says snow for all that is above the snow line; what flies or hangs in the sky (planes, the space station, the way through the earth) has none."""
    return code("return Snow*(1.-smoothstep(440.,520.,WP.z*.01));",{"Snow":frost(),"WP":node("WorldPosition")},1)


def lak(corrugated=False):
    """The paint of machines and containers. Fourth number of a colour 0: the copy brings its own colour (custom data 0 to 2, or Tint)."""
    loc=node("LocalPosition"); up=node("VertexNormalWS"); vc=node("VertexColor"); vn=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    link(up,vn,"")
    seed=node("PerInstanceRandom")
    q=lambda span: code("float3 L=P+R*float3(731.,417.,0.);"+OWN_CODE,{"P":loc,"N":vn,"R":seed,"Span":node("Constant",r=span)},2)
    fine,streak=texture(NOISE,q(210.)),texture(NOISE,code("float3 L=P+R*float3(731.,417.,0.); float3 a=abs(N); return (a.x>a.y?float2(L.y,L.z*.09):float2(L.x,L.z*.09))/170.;",{"P":loc,"N":vn,"R":seed},2))
    rust=texture(PLEK+"/T_PlekRoest_D",q(260.))
    s=code("""
float grey=dot(Fine,float3(.3,.55,.15)), wild=saturate(Fine.g*2.1-.45), run=saturate(Streak.g*2.-.4);
float3 paint=pow(max(C,0.),2.2)*lerp(Own*Tint,1.,step(.5,A));
paint=lerp(paint,dot(paint,float3(.3,.59,.11)).xxx*1.05+.02,Fade*.35*wild);
float side=1.-abs(N.z);
float k=Rust*(wild*1.1+run*side*.5)+Rust*.25*saturate(1.-L.z/40.);
float r=smoothstep(.40,.52,k), halo=smoothstep(.27,.42,k)*(1.-r);
float3 c=lerp(paint*lerp(.92,1.05,wild)*lerp(1.,.66,halo),RustD*float3(1.3,1.,.85),r);
c=lerp(c,c*float3(.55,.50,.46),Grime*side*smoothstep(.45,.95,run)*.75);
c*=lerp(1.,.80,Grime*saturate(1.-L.z/55.)*side);
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.45)*(1.-cap);
Rough=lerp(lerp(lerp(Base,.86,r),.6,cap),.14,wet*.7);
Metal=0.;
return lerp(c*lerp(1.,.78,wet),float3(.86,.9,.97),cap);""",{"Fine":(fine,"RGB"),"Streak":(streak,"RGB"),"RustD":(rust,"RGB"),"C":(vc,""),"A":(vc,"A"),"L":loc,"N":up,
        "Own":code("return float3(X,Y,Z);",{"X":custom(0,1.),"Y":custom(1,1.),"Z":custom(2,1.)}),"Tint":colour("Tint",1.,1.,1.),"Rust":number("Rust",.18),"Grime":number("Grime",.7),"Fade":number("Fade",.5),"Base":number("Base",.40),
        "Wet":dial("Wet"),"Snow":sneeuw()},3,{"Rough":1,"Metal":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Metal"),MP.MP_METALLIC)


@material("M_WerfLak")
def _():
    """OWN_CODE: painted steel out in the weather: scratches, runs below, rust at the foot; every copy its own spots."""
    lak()


@material("M_WerfHout")
def _():
    """Planks of a jetty that lie in the salt: grey where nobody walks, worn brown in the middle, dark ends."""
    vc=node("VertexColor"); p=node("WorldPosition"); up=node("VertexNormalWS"); uv=node("TextureCoordinate")
    d,n,m=texture(DEST+"/T_WerfHout_D",uv),texture(DEST+"/T_WerfHout_N",uv),texture(DEST+"/T_WerfHout_M",uv)
    broad=texture(NOISE,down(1500.,.4))
    s=code("""
float lum=dot(D,float3(.3,.59,.11)), wide=saturate(Broad.r*1.9-.3);
float3 c=lerp(D*1.5,lum.xxx*float3(1.95,1.9,1.8),lerp(.35,.8,wide))*pow(max(C,0.),2.2)*lerp(.8,1.15,wide);
float cap=saturate(Snow*1.3-.1)*smoothstep(.55,.85,N.z), wet=Wet*saturate(N.z+.35)*(1.-cap);
Rough=lerp(lerp(M.g*.5+.42,.6,cap),.17,wet*.8);
return lerp(c*lerp(1.,.52,wet),float3(.86,.9,.97),cap);""",{"D":(d,"RGB"),"M":(m,"RGB"),"C":(vc,""),"N":up,"Broad":(broad,"RGB"),"Wet":dial("Wet"),"Snow":sneeuw()},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((n,"RGB"),MP.MP_NORMAL); prop((m,"R"),MP.MP_AMBIENT_OCCLUSION)


@material("M_WerfBord")
def _():
    """A board of lamps or a lit panel: the colour of the model shines, by day a little, after dark more. Blink: how often a second, Phase: when."""
    vc=node("VertexColor")
    s=code("float on=Blink>0.?smoothstep(.45,.55,.5+.5*sin((T*Blink+Phase+A)*6.2831853)):1.; return pow(max(C,0.),2.2)*lerp(Day,Dark,Night)*lerp(.04,1.,on)*Gain;",
        {"C":(vc,""),"A":(vc,"A"),"T":node("Time"),"Blink":number("Blink",0.),"Phase":number("Phase",0.),"Day":number("Day",1.6),"Dark":number("Dark",5.),"Gain":number("Gain",1.),"Night":dial("Night")})
    prop(s,MP.MP_EMISSIVE_COLOR); prop(code("return pow(max(C,0.),2.2)*.25;",{"C":(vc,"")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.28),MP.MP_ROUGHNESS)


@material("M_WerfBand")
def _():
    """A belt that runs: rubber with ribs that travel along its first coordinate (metres). Run: metres that passed."""
    uv=node("TextureCoordinate"); up=node("VertexNormalWS")
    s=code("""float x=UV.x-Run, w=max(fwidth(UV.x)*2.,.004), f=abs(frac(x/.42)-.5)*.42;
float rib=saturate((f-.17)/w+.5)*saturate(1.2-w*6.), plate=step(.94,frac(x/2.1));
Rough=lerp(.62,.42,rib);
return lerp(float3(.026,.027,.030),float3(.055,.056,.060),rib)*lerp(1.,1.7,plate*.6)*lerp(.8,1.,saturate(min(UV.y,1.-UV.y)*14.));""",{"UV":uv,"Run":number("Run",0.)},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)


@material("M_WerfGaas",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED)
def _():
    """Wire mesh of a fence: threads drawn on the sheet (coordinates in metres), dithered, so it never shimmers from afar."""
    uv=node("TextureCoordinate"); vc=node("VertexColor")
    prop(code("""
float2 g=float2(UV.x/Wide,UV.y/High), w=fwidth(g)+1e-4, d=.5-abs(frac(g)-.5);
float2 t=float2(.5*Thread/Wide,.5*Thread/High), l=saturate((t-d)/w+.5); l=lerp(l,2.*t,saturate(w*1.5-.5));
float k=1.-(1.-l.x)*(1.-l.y);
float n=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+View.StateFrameIndexMod8*5.588238,float2(.06711056,.00583715))));
return k*1.1>n?1.:0.;""",{"UV":uv,"Wide":number("Wide",.055),"High":number("High",.21),"Thread":number("Thread",.0065)},1),MP.MP_OPACITY_MASK)
    prop(code("return pow(max(C,0.),2.2);",{"C":(vc,"")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.5),MP.MP_ROUGHNESS)


@material("M_WerfVlam",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """Fire of an engine: a drop of light (red of the model: 0 at the bell, 1 at the tip) with a white heart, rings of light in it, and licks at the edge."""
    vc=node("VertexColor"); up=node("VertexNormalWS"); eye=node("CameraVectorWS"); p=node("WorldPosition")
    prop(code("""
float t=saturate(C.r), rim=saturate(abs(dot(normalize(N),normalize(V))));
float2 q=float2(atan2(N.y,N.x)*1.3,P.z*.004+T*7.);
float lick=.5+.25*sin(q.x*5.+q.y*2.3)+.25*sin(q.x*9.-q.y*3.7+1.3);
float heart=pow(rim,1.6), body=pow(rim,.7)*saturate((1.-t)*1.35)*lerp(1.,lick,saturate(t*1.6));
float rings=1.+.6*pow(.5+.5*cos((t*34.-T*2.)),6.)*saturate(1.-t*2.2);
float3 hot=lerp(float3(1.,.86,.62),float3(1.,.34,.07),saturate(t*1.5+.35*(1.-rim)));
return (hot*body*2.4+float3(1.,.93,.82)*heart*saturate(1.-t*2.6)*5.*rings)*Gain;""",{"C":(vc,""),"N":up,"V":eye,"P":p,"T":node("Time"),"Gain":number("Gain",2.6)}),MP.MP_EMISSIVE_COLOR)


@material("M_WerfMaan")
def _():
    """The dust of the moon, and the cheese: the colour of the model, a photograph of moon dust in two sizes, a little light at the edge as dust has it. Coordinates in pieces of 3.2 m."""
    uv=node("TextureCoordinate"); vc=node("VertexColor"); up=node("VertexNormalWS"); eye=node("CameraVectorWS")
    big=code("return UV*.137+.37;",{"UV":uv},2)
    d,e,n,f=texture(DEST+"/T_WerfMaan_D",uv),texture(DEST+"/T_WerfMaan_D",big),texture(DEST+"/T_WerfMaan_N",uv),texture(DEST+"/T_WerfMaan_N",big)
    prop(code("""
float g=dot(D,float3(.3,.59,.11))/.215, h=dot(E,float3(.3,.59,.11))/.215, w=saturate(max(fwidth(UV.x),fwidth(UV.y))*1.6);
float3 c=pow(max(C,0.),2.2)*lerp(pow(max(g,.05),2.1),1.,w)*lerp(1.,pow(max(h,.05),1.8),.8);
float rim=1.-saturate(dot(normalize(N),normalize(V)));
return c*(1.+.30*rim*rim);""",{"D":(d,"RGB"),"E":(e,"RGB"),"C":(vc,""),"UV":uv,"N":up,"V":eye}),MP.MP_BASE_COLOR)
    prop(node("Constant",r=.94),MP.MP_ROUGHNESS); prop(node("Constant",r=.18),MP.MP_SPECULAR)
    prop(code("return normalize(float3(A.xy*1.3+B.xy*1.6,A.z*B.z));",{"A":(n,"RGB"),"B":(f,"RGB")}),MP.MP_NORMAL)


@material("M_WerfLava")
def _():
    """The fire on the way through the earth: pieces of dark crust that drift, light only in the seams between them, and an open bright heart where it is hottest. Of the model: red how
    hot (0 crust with a glimmer in its seams, 1 the heart), green how it runs down, blue how great the pieces are. It knows no night: down there it is always as dark."""
    vc=node("VertexColor"); loc=node("LocalPosition")
    s=code("""
struct L_ {
  float3 h(float3 p) { p=frac(p*float3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return frac((p.xxy+p.yxx)*p.zyx); }
  float seam(float3 p,float t) {
    float3 i=floor(p), f=p-i; float a=9., b=9.;
    [loop] for(int z=-1;z<=1;z++) for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) { float3 o=float3(x,y,z), d=o+.5+.36*sin(t+6.2832*h(i+o))-f; float n=dot(d,d); if(n<a) { b=a; a=n; } else b=min(b,n); }
    return sqrt(b)-sqrt(a);
  }
} S_;
float heat=saturate(C.r), run=saturate(C.g); float3 q=P*.01; q.z=q.z*lerp(1.,.38,run)+T*.6*run;
float3 w=q*lerp(2.6,.36,saturate(C.b)); float far_=saturate(max(max(fwidth(w.x),fwidth(w.y)),fwidth(w.z))*5.-.5);
w+=.22*sin(w.yzx*1.9+T*.21)+.09*sin(w.zxy*4.7-T*.17);
float fine=.35; [branch] if(far_<1.) fine=lerp(S_.seam(w*3.1+7.,T*.2),.35,far_);
float big=S_.seam(w,T*.25)+(fine-.35)*.22;
float open_=.045+.50*pow(heat,1.4), fire=smoothstep(open_,open_*.2,big)*lerp(.42,1.,heat), hair=.45*smoothstep(.20,.03,fine)*lerp(.15,1.,heat);
float c=saturate(max(fire,hair)), hot=smoothstep(open_*.42,0.,big+.10*(1.-fine))*pow(heat,1.3);
Glow=(float3(c*(1.+2.2*hot),.045*c+.34*c*c+.85*hot*hot,.004*c+.03*c*c+.13*hot*hot)+float3(.012,0.,0.)*(.3+heat))*Power;
return float3(.045,.030,.027)*(.5+1.1*saturate(fine))*(1.-saturate(c*1.6));""",{"C":(vc,""),"P":loc,"T":node("Time"),"Power":number("Power",1.15)},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.72),MP.MP_ROUGHNESS)


@material("M_WerfHemel")
def _():
    """For what hangs above the clouds (the space station, the moon, the rooms on the way through the earth): the colour of the model and nothing of the weather. The
    materials of the towns lay snow on everything that is higher than the snow line."""
    vc=node("VertexColor"); loc=node("LocalPosition")
    prop(code("""
float3 c=pow(max(C,0.),2.2)*Tint;
float g=.5+.5*sin((P.x+P.y)*.55+sin(P.z*.05)*2.6+P.z*.31);
return c*lerp(1.,.74+.42*g,Grain);""",{"C":(vc,""),"P":loc,"Tint":colour("Tint",1.,1.,1.),"Grain":number("Grain",0.)}),MP.MP_BASE_COLOR)
    prop(number("Rough",.6),MP.MP_ROUGHNESS); prop(number("Metal",0.),MP.MP_METALLIC)


@material("M_WerfDruppel",nanite=False,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE)
def _():
    """A ball of water that floats: clear in the middle, bright at its edge, never quite round."""
    vc=node("VertexColor"); up=node("VertexNormalWS"); eye=node("CameraVectorWS"); loc=node("LocalPosition")
    rim=code("return pow(1.-saturate(abs(dot(normalize(N),normalize(V)))),2.2);",{"N":up,"V":eye},1)
    prop(code("return pow(max(C,0.),2.2)*lerp(.5,1.,R);",{"C":(vc,""),"R":(rim,"")}),MP.MP_BASE_COLOR)
    prop(code("return lerp(float3(.02,.05,.07),float3(.25,.42,.5),R)*.55;",{"R":(rim,"")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return lerp(.20,.88,R);",{"R":(rim,"")},1),MP.MP_OPACITY); prop(node("Constant",r=.03),MP.MP_ROUGHNESS); prop(node("Constant",r=1.),MP.MP_SPECULAR)
    prop(code("return N*(sin(P.x*.045+T*2.3)+sin(P.y*.051-T*1.9)+sin(P.z*.048+T*2.7))*1.1;",{"N":up,"P":loc,"T":node("Time")}),MP.MP_WORLD_POSITION_OFFSET)


@material("M_WerfHelder",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE)
def _():
    """The glass of the wind tube: as good as nothing in the middle, a cool edge where it bends away, and threads of wind that run up along it."""
    up=node("VertexNormalWS"); eye=node("CameraVectorWS"); loc=node("LocalPosition")
    rim=code("return pow(1.-saturate(abs(dot(normalize(N),normalize(V)))),3.);",{"N":up,"V":eye},1)
    wind=code("float a=atan2(P.y,P.x)*9.; float s=sin(a*3.1+sin(P.z*.004-T*1.3)*1.7)*.5+.5; float z=frac(P.z*.0011-T*.55+sin(floor(a*1.7))*7.3); return pow(s,14.)*smoothstep(0.,.25,z)*smoothstep(1.,.45,z);",{"P":loc,"T":node("Time")},1)
    prop(code("return lerp(float3(.75,.88,.95),float3(.55,.78,.88),R);",{"R":(rim,"")}),MP.MP_BASE_COLOR)
    prop(code("return lerp(.022,.34,R)+W*.10;",{"R":(rim,""),"W":(wind,"")},1),MP.MP_OPACITY); prop(node("Constant",r=.06),MP.MP_ROUGHNESS); prop(node("Constant",r=.6),MP.MP_SPECULAR)


@material("M_WerfVlies",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """The skin of light in a door of the station (red of the model: 1 in the middle, 0 at the rim): threads of light that drift, and rings that run outwards after somebody went through."""
    vc=node("VertexColor"); loc=node("LocalPosition")
    prop(code("""
float m=1.-saturate(C.r); float2 q=P.xy*.021;
float veil=.5+.25*sin(q.x*3.1+T*.9+sin(q.y*2.3-T*.6)*1.6)+.25*sin(q.y*3.7-T*.7+sin(q.x*2.9+T*.5)*1.4);
float r=length(P.xy)/176., ring=exp(-pow((r-Ripple*.85)/.09,2.))+.6*exp(-pow((r-Ripple*.85+.28)/.08,2.));
float glow=.05+.22*pow(saturate(veil),4.)+.75*pow(m,2.2)+ring*1.6*saturate(1.6-Ripple);
return lerp(float3(.10,.85,.55),float3(.35,.75,1.),veil)*glow*Gain;""",{"C":(vc,""),"P":loc,"T":node("Time"),"Ripple":number("Ripple",9.),"Gain":number("Gain",1.1)}),MP.MP_EMISSIVE_COLOR)


@material("M_WerfStraal",nanite=False,two_sided=False,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """The beam of a great lamp (Schijn): along u its length, soft at its edge from whatever side one looks (also along it), full of drifting haze; by day only a breath of it."""
    wp=node("WorldPosition"); uv=node("TextureCoordinate")
    prop(code("""
float3 ax=normalize(Axis); float along=dot(ax,V), across=sqrt(saturate(1.-along*along));
float h=saturate(UV.x), e=saturate(abs(dot(normalize(N),V))/max(across,.05)), deep=min(2.4,.75+.25/max(across,.08)); float3 q=WP*.01;
float haze=.72+.28*sin(q.x*.13+q.z*.21+T*.35+sin(q.y*.11-T*.2)*1.7);
float fall=pow(1.-h,1.5)*.9+.10*(1.-h)+.05*smoothstep(1.,.86,h);
return Tint*pow(e,2.2)*deep*fall*haze*Power*lerp(Day,Dark,saturate(Night));""",{"WP":wp,"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"UV":uv,"T":node("Time"),"Axis":colour("Axis",1.,0.,0.),"Tint":colour("Tint",1.,.95,.84),"Power":number("Power",1.),"Day":number("Day",.10),"Dark":number("Dark",.20),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_WerfBeeld",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """A picture of light on the clouds (Schijn): the colour of the model, u says how faint; it lies on something that drifts, so it lives a little."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); loc=node("LocalPosition")
    prop(code("""
float m=pow(saturate(1.-UV.x),1.5); float2 q=P.yz*.01;
float cloud=.80+.20*sin(q.x*5.3+T*.5+Phase+sin(q.y*4.1-T*.33)*1.5)*sin(q.y*6.1-T*.41+sin(q.x*3.7+T*.27)*1.6);
float grain=.94+.06*sin(q.x*31.+T*1.1)*sin(q.y*27.-T*.9);
return C.rgb*m*cloud*grain*Power*lerp(Day,Dark,saturate(Night));""",{"C":(vc,""),"UV":uv,"P":loc,"T":node("Time"),"Phase":number("Phase",0.),"Power":number("Power",1.),"Day":number("Day",1.7),"Dark":number("Dark",1.5),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


# ------------------------------------------------------ what the parts wear
for name in BOOK: make(name)
def instance(name,parent,scalars={},maps={},vectors={}):
    path=DEST+"/"+name
    parent=parent if parent.startswith("/") else DEST+"/"+parent
    mark=digest(parent,sorted(scalars.items()),sorted(maps.items()),sorted(vectors.items()))
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    if marks.get(name)==mark: return item
    ed.set_material_instance_parent(item,lib.load_asset(parent))
    for k,v in scalars.items(): ed.set_material_instance_scalar_parameter_value(item,k,float(v))
    for k,v in maps.items():
        tex=lib.load_asset(v if v.startswith("/") else DEST+"/"+v)
        if not tex: raise RuntimeError("WERF_FAILED missing "+v)
        ed.set_material_instance_texture_parameter_value(item,k,tex)
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,*([1] if len(v)==3 else [])))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item,False)
    keep(name,mark)
    return item
WEAR={}
BETON=dict(maps={"Map":"T_WerfBeton_D","Bump":"T_WerfBeton_N","Packed":"T_WerfBeton_M"},vectors={"Mean":(.0301,.026,.0226)})
ASFALT=dict(maps={"Map":"T_WerfAsfalt_D","Bump":"T_WerfAsfalt_N","Packed":"T_WerfAsfalt_M"},vectors={"Mean":(.0143,.0105,.0095)})
PUIN=dict(maps={"Map":"T_WerfPuin_D","Bump":"T_WerfPuin_N","Packed":"T_WerfPuin_M"},vectors={"Mean":(.2966,.233,.1431)})
KADE=dict(maps={"Map":"T_WerfKade_D","Bump":"T_WerfKade_N","Packed":"T_WerfKade_M"},vectors={"Mean":(.0915,.0934,.0874)})
# name of the floor, its photograph, its numbers, its slabs and colour, and the runway it is (middle, half length)
FLOORS=dict(
    Plaat=(BETON,dict(Span=420.),(6.,6.),(.285,.28,.265),None),                                   # aprons and stands
    Baan0=(ASFALT,dict(Span=300.,Joint=.35,Vary=.05,Oil=.15,Dirt=.6,Tar=.012),(62.,3.8),(.080,.082,.088),(-187.,125.)),
    Baan1=(ASFALT,dict(Span=300.,Joint=.35,Vary=.05,Oil=.15,Dirt=.6,Tar=.012),(62.,3.8),(.080,.082,.088),(462.,160.)),
    Taxi=(ASFALT,dict(Span=300.,Joint=.5,Vary=.10,Oil=.35,Dirt=.6,Tar=.012),(24.,4.25),(.105,.106,.110),None),
    Kade=(KADE,dict(Span=520.,Vary=.12,Oil=1.,Dirt=.65,Tar=.014,Drain=24.),(8.,5.),(.215,.215,.208),None),       # container port
    Hof=(BETON,dict(Span=420.,Vary=.16,Oil=.9,Dirt=.7,Drain=18.),(4.,4.),(.24,.23,.215),None),       # yards of the launch centre and the explosives ground
    Puin=(PUIN,dict(Span=430.,Vary=0.,Oil=.55,Dirt=.55,Tar=0.,Joint=0.),(37.,41.),(.235,.205,.160),None))   # gravel that lorries drove over
for name,(sheet,numbers,size,tone,strip) in FLOORS.items():
    vectors=dict(sheet["vectors"],Size=(*size,0,0),Tone=tone)
    if strip: vectors["Strip"]=(*strip,0,0)
    for kind in ("Grond","Lijn"): WEAR[(kind+name).lower()]=instance("MI_Werf%s%s"%(kind,name),"M_Werf"+kind,dict(numbers,**({"Worn":.75 if strip else .55} if kind=="Lijn" else {})),sheet["maps"],vectors)
WEAR["lak"]=instance("MI_Werf_lak","M_WerfLak",{"Rust":.10,"Grime":.5}); WEAR["laknieuw"]=instance("MI_Werf_laknieuw","M_WerfLak",{"Rust":0.,"Grime":.25,"Fade":.1,"Base":.30})
WEAR["lakroest"]=instance("MI_Werf_lakroest","M_WerfLak",{"Rust":.42,"Grime":1.}); WEAR["pierhout"]=lib.load_asset(DEST+"/M_WerfHout")
WEAR["bordlicht"]=lib.load_asset(DEST+"/M_WerfBord"); WEAR["knipper"]=instance("MI_Werf_knipper","M_WerfBord",{"Blink":.9,"Day":4.,"Dark":12.}); WEAR["band"]=lib.load_asset(DEST+"/M_WerfBand"); WEAR["gaas"]=lib.load_asset(DEST+"/M_WerfGaas")
stone=lambda slot,sheet,mean,span,**more: WEAR.__setitem__(slot,instance("MI_Werf_"+slot,PLEK+"/M_PlekMuur",dict(SpanX=span,SpanY=span,Moss=.1,Grey=.4,**more),{"Map":"T_Werf%s_D"%sheet,"Bump":"T_Werf%s_N"%sheet,"Packed":"T_Werf%s_M"%sheet},{"Tint":mean}))
stone("beton","Wand",(1.35,1.38,1.45),420.,Deep=.5); stone("kadewand","Wand",(.95,.95,.95),620.)
WEAR["traanplaat"]=instance("MI_Werf_traanplaat",STAD+"/M_StadVast",{"Metal":.6,"Rough":.5},{"Map":"T_WerfPlaat_D","Bump":"T_WerfPlaat_N","Packed":"T_WerfPlaat_M"})
for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","mosaic","concrete","teak","darkglass","rock","glow","lamp","bord"): WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+slot)
WEAR["goud"]=lib.load_asset(PLEK+"/M_PlekGoud"); WEAR["leaf"]=lib.load_asset(SHIP+"/MI_Ship_leaf"); WEAR["raam"]=lib.load_asset(STAD+"/M_StadRaam"); WEAR["scherm"]=lib.load_asset(STAD+"/M_StadScherm"); WEAR["glass"]=lib.load_asset(SHIP+"/MI_Ship_glass")
for slot,name in dict(golf="MI_Plek_golf",staal="MI_Plek_staal",roest="M_PlekStaal",doek="M_PlekDoek",touw="MI_Plek_touw",plank="MI_Plek_plank",plankdonker="MI_Plek_plankdonker",steen="MI_Plek_steen",steenrond="MI_Plek_steenrond",leien="MI_Plek_leien",brugbol="M_PlekBol",beeld="M_PlekBeeld").items(): WEAR[slot]=lib.load_asset(PLEK+"/"+name)
WEAR["vlam"]=lib.load_asset(DEST+"/M_WerfVlam")
WEAR["maan"]=lib.load_asset(DEST+"/M_WerfMaan"); WEAR["druppel"]=lib.load_asset(DEST+"/M_WerfDruppel"); WEAR["helder"]=lib.load_asset(DEST+"/M_WerfHelder"); WEAR["vlies"]=lib.load_asset(DEST+"/M_WerfVlies"); WEAR["wolkstraal"]=lib.load_asset(DEST+"/M_WerfStraal"); WEAR["wolkbeeld"]=lib.load_asset(DEST+"/M_WerfBeeld")
# In the sky: slot, how it is tinted, rough, metal, grain. (lak and laknieuw stay: sneeuw() leaves them clean up there, and some copies bring their own colour.)
HEMEL={slot:instance("MI_Werf_hemel_"+slot,"M_WerfHemel",{"Rough":rough,"Metal":metal,"Grain":grain},{},{"Tint":tint}) for slot,tint,rough,metal,grain in (
    ("gloss",(1.,1.,1.),.16,0.,0.),("fabric",(1.,1.,1.),.92,0.,0.),("paint",(1.,1.,1.),.55,0.,0.),("rubber",(1.,1.,1.),.82,0.,0.),("stone",(.9,.9,.88),.88,0.,0.),
    ("teak",(.75,.55,.40),.62,0.,1.),("wood",(.75,.55,.40),.66,0.,1.),("bark",(.55,.45,.38),.9,0.,1.),("touw",(.85,.70,.50),.9,0.,.5),("beton",(.35,.34,.31),.85,0.,0.),("goud",(1.,.62,.16),.24,1.,0.),("staal",(.62,.63,.65),.34,1.,0.),("steel",(.62,.63,.65),.34,1.,0.))}
# Under the ground there is no night: what shines there is as bright at ten in the evening as at noon.
WEAR["lava"]=lib.load_asset(DEST+"/M_WerfLava"); DIEP={"bordlicht":instance("MI_Werf_diep_bordlicht","M_WerfBord",{"Day":1.6,"Dark":1.6})}
AARDS=("AardePijp","AardeDeksel","AardeHoop","AardeHendel","AardeArm","AardeBord","AardeBoor","AardeKind")       # these stand on the ground
def zweeft(name): return name.startswith(("Ster","Maan","Aarde")) and name not in AARDS
def diep(name): return name.startswith("Aarde") and name not in AARDS
SHEETS=("gaas","glass","helder","vlam","druppel","vlies","wolkstraal","wolkbeeld")      # masked or see-through: not for Nanite
for slot,item in WEAR.items():
    if not item: problems.append("nothing to wear for "+slot)


# ------------------------------------------------------------------ models
count=0
for plan_file in sorted((ART/"stats").glob("*.json")):
    name=plan_file.stem; plan=json.loads(plan_file.read_text(encoding="utf8"))
    mesh,path="SM_Werf"+name,DEST+"/SM_Werf"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],sorted(plan["slots"]),"3" if {"plankdonker","steen","steenrond","leien"}&set(plan["slots"]) else "2",*(["in the sky"] if zweeft(name) else []),*(["no night"] if diep(name) and "bordlicht" in plan["slots"] else []))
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
    worn=u.Array(u.StaticMaterial); bare=False
    for e in entries:
        slot=str(e.material_slot_name)
        if not WEAR.get(slot): bare=True; problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",(DIEP.get(slot) if diep(name) else None) or (HEMEL.get(slot,WEAR[slot]) if zweeft(name) else WEAR[slot]))
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    if not bare: keep(mesh,mark)
    count+=1
    u.log("WERF_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("WERF_FAILED "+problem)
if problems: raise RuntimeError("WERF_FAILED %d problems"%len(problems))
u.log("WERF_READY %d"%count)
