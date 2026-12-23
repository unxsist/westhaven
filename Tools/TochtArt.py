"""The long adventure: materials and models (Art/Tocht, made by Tools/tocht) in /Game/Island/Tocht.
Runs inside the Unreal editor, after StadArt.py: it borrows its helpers and the wood, steel, paint and cloth it made; the rock is that of the land (Generated/Textures/World/rock_cliff).
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/TochtArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A model comes in again when its file changed, a material when its own piece of this script changed.
Log lines: TOCHT_MATERIAL, TOCHT_MESH, TOCHT_READY; anything wrong says TOCHT_FAILED and raises at the end."""
from pathlib import Path
import re
_stad=Path(__file__).with_name("StadArt.py")
_text=_stad.read_text(encoding="utf8")
_real=__file__
exec(compile(_text[:_text.index('@material("M_StadVast")')],str(_stad),"exec"))
exec(compile(_text[_text.index("def import_mesh("):_text.index("stats=json.loads(")],str(_stad),"exec"))
STAD="/Game/Island/Stad"
ROTS="/Game/Generated/Textures/World/rock_cliff/T_rock_cliff"
DEST="/Game/Island/Tocht"
ART=ROOT/"Art"/"Tocht"
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Island"/"Tocht"
lib.make_directory(DEST); content.mkdir(parents=True,exist_ok=True)
marks_file=content/"TochtArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
problems=[]
BOOK.clear()

# ---- The dials the game turns (IslandTochtShow.cpp): how full she is of breath, how hot the steam is, how loud the vault sings.
WANT={"Adem":0.,"Heet":0.,"Zing":0.}
DIALS=lib.load_asset(DEST+"/MPC_Tocht") if lib.does_asset_exist(DEST+"/MPC_Tocht") else tools.create_asset("MPC_Tocht",DEST,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
if [str(p.get_editor_property("parameter_name")) for p in DIALS.get_editor_property("scalar_parameters")]!=list(WANT):
    l=[]
    for k,v in WANT.items():
        one=u.CollectionScalarParameter(); one.set_editor_property("parameter_name",k); one.set_editor_property("default_value",v); l.append(one)
    DIALS.set_editor_property("scalar_parameters",l)
    if not lib.save_loaded_asset(DIALS,False): raise RuntimeError("TOCHT_FAILED MPC_Tocht")
def knop(name): return node("CollectionParameter",collection=DIALS,parameter_name=name)


def make(name):
    global mat
    f,settings,mark=BOOK[name]
    mark=digest(HELPERS,mark,DRIE_,sorted((k,str(v)) for k,v in settings.items()))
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
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("TOCHT_FAILED "+name)
    keep(name,mark); u.log("TOCHT_MATERIAL "+name)
    return mat
_mine=Path(_real).read_text(encoding="utf8")
def material(name,**settings):
    def wrap(f):
        start=_mine.index('@material("%s"'%name); ends=[e for e in (_mine.find("\n@material(",start+5),_mine.find("\n# ----",start+5)) if e>0]
        BOOK[name]=(f,settings,_mine[start:min(ends)]); return f
    return wrap
def painted():
    """The colour on the corners of a model, made linear, and how much light it gives itself."""
    vc=node("VertexColor")
    return code("Gloed=saturate(1.-A); return pow(max(C,0.),2.2);",{"C":(vc,""),"A":(vc,"A")},3,{"Gloed":1})
def beeld(path):
    """A picture as an object, for pieces of code that look at it more than once."""
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("TOCHT_FAILED missing "+path)
    mode=tex.get_editor_property("compression_settings"); K=u.MaterialSamplerType
    kind=K.SAMPLERTYPE_NORMAL if mode==u.TextureCompressionSettings.TC_NORMALMAP else K.SAMPLERTYPE_MASKS if mode==u.TextureCompressionSettings.TC_MASKS else K.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else K.SAMPLERTYPE_LINEAR_COLOR
    return node("TextureObject",texture=tex,sampler_type=kind)
# From three sides: no stretching on walls and vaults. Two sizes, so that nothing repeats in sight.
DRIE_="""
float3 w=pow(abs(N),6.); w/=(w.x+w.y+w.z);
float3 q=WP/Span; float2 a=q.yz,b=q.xz,c=q.xy;
"""


@material("M_TochtRots")
def _():
    """Rock, stone and ground of the mountain: the painted colour times a rock laid on from three sides, in two sizes; what glows breathes slowly and lights up when she sneezes."""
    c=painted(); p=node("WorldPosition"); n=node("VertexNormalWS")
    s=code(DRIE_+"""
float3 d=D.Sample(DSampler,a).rgb*w.x+D.Sample(DSampler,b).rgb*w.y+D.Sample(DSampler,c).rgb*w.z;
float3 g=D.Sample(DSampler,a*.23+.37).rgb*w.x+D.Sample(DSampler,b*.23+.11).rgb*w.y+D.Sample(DSampler,c*.23+.71).rgb*w.z;
float3 r=d/max(Mean.rgb,.02), r2=g/max(Mean.rgb,.02);
float3 grain=lerp(1.,r*lerp(1.,r2,.55),Strength);
float beat=.78+.22*sin(T*.9+WP.x*.004+WP.y*.0031);
float hot=saturate(G*1.25-.12*dot(r,.33));
Glow=C*float3(1.,.86,.8)*hot*Power*beat*(1.+2.2*Heet);
Rough=lerp(Matte+.10*(r.g-1.),.6,hot);
return saturate(C*grain)*(1.-.75*hot);""",{"C":(c,"return"),"G":(c,"Gloed"),"WP":p,"N":n,"D":beeld(ROTS+"_D"),"T":node("Time"),"Heet":knop("Heet"),"Mean":colour("Mean",.155,.130,.108),"Span":number("Span",420.),"Strength":number("Strength",.85),"Power":number("Power",9.),"Matte":number("Matte",.82)},3,{"Rough":1,"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.3),MP.MP_SPECULAR)
    # The bumps, turned from the three sides into the world.
    mat.set_editor_property("tangent_space_normal",False)
    prop(code(DRIE_+"""
float3 x=B.Sample(BSampler,a).xyz*2.-1., y=B.Sample(BSampler,b).xyz*2.-1., z=B.Sample(BSampler,c).xyz*2.-1.;
float3 bump=float3(0.,x.x,x.y)*w.x+float3(y.x,0.,y.y)*w.y+float3(z.x,z.y,0.)*w.z;
return normalize(N+bump*Relief);""",{"WP":p,"N":n,"B":beeld(ROTS+"_N"),"Span":number("Span",420.),"Relief":number("Relief",.75)}),MP.MP_NORMAL)


@material("M_TochtHuid")
def _():
    """Her skin: painted scales; the warmth between them swells and sinks with her breath."""
    c=painted(); p=node("WorldPosition"); n=node("VertexNormalWS")
    s=code(DRIE_+"""
float3 d=D.Sample(DSampler,a).rgb*w.x+D.Sample(DSampler,b).rgb*w.y+D.Sample(DSampler,c).rgb*w.z;
float l=dot(d,.333)/max(dot(Mean.rgb,.333),.02);
float moss=smoothstep(.0,.10,C.g-max(C.r,C.b)*1.05);
Glow=C*float3(1.,.85,.75)*G*Power*(.35+1.5*Adem*Adem+3.*Heet);
Rough=lerp(.52,.92,moss)+.12*(l-1.);
return saturate(C*lerp(1.,l,.45));""",{"C":(c,"return"),"G":(c,"Gloed"),"WP":p,"N":n,"D":beeld(ROTS+"_D"),"Mean":colour("Mean",.155,.130,.108),"Span":number("Span",190.),"Adem":knop("Adem"),"Heet":knop("Heet"),"Power":number("Power",5.)},3,{"Rough":1,"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.45),MP.MP_SPECULAR)


@material("M_TochtOog")
def _():
    """Her eye: amber rays round a tall pupil, a dark rim, a spark of light; it shines a little by itself, so that one sees it in the dusk of the hall."""
    uv=node("TextureCoordinate")
    s=code("""
float2 q=(UV-.5)*2.; float r=length(q), h=atan2(q.y,q.x);
float ray=.5+.5*sin(h*46.+3.*sin(h*7.)); float iris=1.-smoothstep(.70,.76,r);
float slit=smoothstep(.020,.05,abs(q.x)-.17*sqrt(saturate(1.-q.y*q.y/.40)));
float3 am=lerp(float3(1.,.52,.05),float3(.95,.20,.01),smoothstep(.15,.72,r))*(.75+.5*ray*smoothstep(.15,.6,r));
am=lerp(am,float3(.65,1.,.25),.55*smoothstep(.36,.16,r));
float3 c=lerp(float3(.92,.86,.70),am*slit,iris)*(1.-.75*smoothstep(.60,.70,r)*iris);
float spark=smoothstep(.13,.09,length(q-float2(-.22,-.26)))+.6*smoothstep(.07,.04,length(q-float2(.20,.20)));
Glow=c*iris*slit*1.6+spark*3.;
return saturate(c+spark);""",{"UV":uv},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.06),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)


@material("M_TochtKristal")
def _():
    """Crystal: light from inside, brightest seen edge on, each bunch breathing in its own time; when the vault sings they all swell."""
    c=painted(); p=node("WorldPosition")
    s=code("""float3 k=floor(WP*.006); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
float f=pow(1.-saturate(dot(N,V)),2.); float beat=.74+.26*sin(T*(.5+.6*h)+h*20.);
return C*(.35+G)*(.9+3.*f)*beat*Power*(1.+1.6*Zing);""",{"C":(c,"return"),"G":(c,"Gloed"),"WP":p,"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time"),"Zing":knop("Zing"),"Power":number("Power",2.2)})
    prop((c,"return"),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.12),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)


@material("M_TochtKam")
def _():
    """The plates on her back: dim crystal that fills with light as she breathes in, from her head to her tail."""
    c=painted(); p=node("WorldPosition")
    s=code("""float f=pow(1.-saturate(dot(N,V)),2.); return C*(.10+G*(.25+2.6*Adem*Adem)+3.*Heet)*(.8+1.6*f)*Power;""",{"C":(c,"return"),"G":(c,"Gloed"),"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"Adem":knop("Adem"),"Heet":knop("Heet"),"Power":number("Power",1.8)})
    prop((c,"return"),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.2),MP.MP_ROUGHNESS); prop(node("Constant",r=.7),MP.MP_SPECULAR)


@material("M_TochtKlank")
def _():
    """A singing crystal: the game gives each its own colour (custom data 0 to 2) and how hard it rings (3)."""
    r,g,b,a=(custom(i,v) for i,v in enumerate((.35,.8,1.,.0)))
    c=code("return float3(R,G,B);",{"R":r,"G":g,"B":b})
    s=code("""float f=pow(1.-saturate(dot(N,V)),2.); return C*(.55+1.8*f+A*(9.+6.*f))+A*A*2.2;""",{"C":c,"A":a,"N":node("VertexNormalWS"),"V":node("CameraVectorWS")})
    prop(c,MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.10),MP.MP_ROUGHNESS); prop(node("Constant",r=.8),MP.MP_SPECULAR)


@material("M_TochtVonk")
def _():
    """A little spark: a drop of soft fire that flickers, brighter towards its tip and round its rim."""
    c=painted(); p=node("ObjectPositionWS")
    s=code("""float f=pow(1.-saturate(dot(N,V)),2.); float k=.88+.12*sin(T*9.+OP.x*.7)*sin(T*5.3+OP.y); return C*(.35+2.4*G+1.2*f)*k*Power;""",{"C":(c,"return"),"G":(c,"Gloed"),"OP":p,"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time"),"Power":number("Power",1.25)})
    prop(code("return C*.5;",{"C":(c,"return")}),MP.MP_BASE_COLOR); prop(s,MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.4),MP.MP_ROUGHNESS)


@material("M_TochtOogwit")
def _():
    """The eyes of the little ones: white and black that stay readable in their own light."""
    c=painted(); prop((c,"return"),MP.MP_BASE_COLOR); prop(code("return C*.55;",{"C":(c,"return")}),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.12),MP.MP_ROUGHNESS)


LAVA_="""
float2 p=WP.xy*.01; float2 w=float2(sin(p.y*.21+T*.11),cos(p.x*.19-T*.09))*1.6;
float3 A=R.Sample(RSampler,(p+w)*.043+T*float2(.0016,.0009)).rgb, B=R.Sample(RSampler,(p-w*.6)*.105-T*float2(.0011,.0021)).rgb, Q=R.Sample(RSampler,(p+w*.3)*.31+T*float2(.0032,-.0018)).rgb;
float n=(A.g*.50+B.g*.34+Q.g*.16)*Schaal-Nul;
"""
@material("M_TochtLava",nanite=False)
def _():
    """The lake: a dark crust that drifts and tears open; bright in the cracks and along the shore, and everywhere brighter when she sneezes. Soft to look at: more honey than fire."""
    c=painted(); p=node("WorldPosition")
    s=code(LAVA_+"""
float open=smoothstep(.62,.30,n-G*.35-Heet*.25);
float core=smoothstep(.40,.12,n-G*.25-Heet*.2);
float3 hot=lerp(float3(.55,.012,.001),float3(1.,.115,.006),open); hot=lerp(hot,float3(1.,.40,.045),core);
Glow=hot*(.10+3.2*open+7.*core*core)*(.92+.08*sin(T*1.1+p.x*.15))*Power*(1.+Heet);
return lerp(float3(.040,.028,.026),float3(.35,.08,.02),open);""",{"WP":p,"G":(c,"Gloed"),"T":node("Time"),"R":beeld(NOISE),"Heet":knop("Heet"),"Schaal":number("Schaal",2.3),"Nul":number("Nul",.25),"Power":number("Power",1.)},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.55),MP.MP_ROUGHNESS)


@material("M_TochtVal",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED)
def _():
    """The curtain of lava: strands that run down, thin where the model says so."""
    c=painted(); uv=node("TextureCoordinate")
    s=code("""
float2 p=float2(UV.x*9.5,(1.-UV.y)*78.);
float a=R.Sample(RSampler,float2(p.x*.16+.2*sin(p.y*.10),p.y*.018-T*.085)).g, b=R.Sample(RSampler,float2(p.x*.41,p.y*.045-T*.17)).g;
float n=(a*.6+b*.4)*2.2-.25; float strand=.5+.5*sin(p.x*3.3+2.2*a+.8*sin(p.y*.08));
float dik=saturate(.35+.75*strand-G*.55-n*.35);
Gat=dik-.16;
float core=smoothstep(.35,.85,dik+.25*(1.-n));
Glow=lerp(float3(.85,.045,.003),float3(1.,.36,.04),core)*(1.4+7.*core);
return float3(.4,.08,.02);""",{"UV":uv,"G":(c,"Gloed"),"T":node("Time"),"R":beeld(NOISE)},3,{"Glow":3,"Gat":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(code("return G+.3333;",{"G":(s,"Gat")},1),MP.MP_OPACITY_MASK); prop(node("Constant",r=.6),MP.MP_ROUGHNESS)


@material("M_TochtVacht",two_sided=True)
def _():
    """Fur and feathers: the painted colour with soft tufts in two sizes and a light rim, as if the sun shines through the down."""
    c=painted(); p=node("LocalPosition"); n=node("VertexNormalWS")
    s=code("""
float a=R.Sample(RSampler,P.xz*.011+P.y*.004).g, b=R.Sample(RSampler,P.xy*.037+P.z*.013).r;
float tuft=(a*.55+b*.45)*2.1-.05; float f=pow(1.-saturate(abs(dot(N,V))),3.);
Glow=C*f*.10+C*G*1.5;
return saturate(C*lerp(.80,1.18,saturate(tuft))+C*f*.35);""",{"C":(c,"return"),"G":(c,"Gloed"),"P":p,"N":n,"V":node("CameraVectorWS"),"R":beeld(NOISE)},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.86),MP.MP_ROUGHNESS); prop(node("Constant",r=.22),MP.MP_SPECULAR)


@material("M_TochtWol")
def _():
    """Wool: one hat for all, the game gives each its colour (custom data 0 to 2); knitted in little ribs."""
    r,g,b=(custom(i,v) for i,v in enumerate((.9,.2,.15))); c=painted(); p=node("LocalPosition")
    s=code("""float h=atan2(P.y,P.x); float rib=.5+.5*sin(h*34.); float rij=.5+.5*sin(P.z*2.6+rib*2.); return saturate(float3(R,G,B)*C*lerp(.70,1.12,rib*.6+rij*.4));""",{"R":r,"G":g,"B":b,"C":(c,"return"),"P":p})
    prop(s,MP.MP_BASE_COLOR); prop(code("return S*.06;",{"S":s}),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.92),MP.MP_ROUGHNESS); prop(node("Constant",r=.2),MP.MP_SPECULAR)


@material("M_TochtSneeuw")
def _():
    """Pressed snow: white with a breath of blue in the hollows, small lumps, here and there a crystal that catches the light."""
    c=painted(); p=node("LocalPosition"); n=node("VertexNormalWS")
    s=code("""
float a=R.Sample(RSampler,P.xz*.0042+P.y*.0017).g, b=R.Sample(RSampler,P.xy*.013+P.z*.006).r;
float l=saturate((a*.6+b*.4)*2.1-.1);
float3 k=floor(P*.55); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
float twinkle=step(.988,h)*pow(saturate(.5+.5*sin(h*900.+dot(V,float3(31.,47.,23.)))),12.);
Glow=twinkle*float3(1.2,1.4,1.6);
return saturate(C*lerp(float3(.80,.88,.98),float3(1.,1.,1.),l));""",{"C":(c,"return"),"P":p,"N":n,"V":node("CameraVectorWS"),"R":beeld(NOISE)},3,{"Glow":3})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop(node("Constant",r=.72),MP.MP_ROUGHNESS); prop(node("Constant",r=.35),MP.MP_SPECULAR)


@material("M_TochtGoud")
def _():
    """Gold: every coin and cup a little different in colour and polish, with sparks that jump about as he walks past."""
    c=painted(); p=node("WorldPosition")
    s=code("""
float3 k=floor(WP*.11); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
float l=R.Sample(RSampler,WP.xy*.006+WP.z*.004).g*2.-.4;
float jump=step(.93,h)*pow(saturate(.5+.5*sin(h*700.+T*1.3+dot(V,float3(17.,29.,13.)))),24.);
Rough=lerp(.20,.42,saturate(l*.6+h*.4));
Glow=C*(.05+G)+jump*float3(3.2,2.3,.9);
return saturate(C*lerp(.82,1.12,h));""",{"C":(c,"return"),"G":(c,"Gloed"),"WP":p,"V":node("CameraVectorWS"),"T":node("Time"),"R":beeld(NOISE)},3,{"Glow":3,"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Glow"),MP.MP_EMISSIVE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop(node("Constant",r=.85),MP.MP_METALLIC)


@material("M_TochtBel",nanite=False,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """The great bubble of air: almost nothing in the middle, a bright rim in which the colours of soap run round."""
    p=node("WorldPosition")
    s=code("""
float f=pow(1.-saturate(abs(dot(N,V))),2.6); float h=N.z*3.1+T*.35+sin(N.x*4.+T*.6)*.6;
float3 soap=.62+.38*cos(6.2832*(h*.32+float3(0.,.33,.67)));
float glint=pow(saturate(dot(N,normalize(float3(-.45,-.35,.82)))),70.);
Dicht=saturate(.05+.62*f+.8*glint);
return soap*(.22+1.5*f)+glint*3.;""",{"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time")},3,{"Dicht":1})
    prop((s,"return"),MP.MP_EMISSIVE_COLOR); prop((s,"Dicht"),MP.MP_OPACITY)


@material("M_TochtKwal",nanite=False,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def _():
    """The jellyfish: light that lives in her rim and runs down her arms in slow rings; soft enough to see the sea through her."""
    c=painted(); p=node("LocalPosition")
    s=code("""
float f=pow(1.-saturate(abs(dot(N,V))),1.7); float ring=.5+.5*sin(P.z*.045+T*2.1);
Dicht=saturate(.24+.50*f+.35*G+.10*ring);
return C*(.45+1.5*f+1.8*G+.55*ring*ring);""",{"C":(c,"return"),"G":(c,"Gloed"),"P":p,"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time")},3,{"Dicht":1})
    prop((s,"return"),MP.MP_EMISSIVE_COLOR); prop((s,"Dicht"),MP.MP_OPACITY)


@material("M_Rivier",nanite=False,tangent_space_normal=False,blend_mode=u.BlendMode.BLEND_MASKED)
def _():
    """The water of the rivers of the big island (IslandRivers.inl): clear over gravel, fine lines along the stream, white only where it hurries, a strip of foam along the bank, and an edge that fades over wet stones.
    First UV: across 0..1, metres from the spring. Second UV: metres of water above the ground as it is drawn, metres from the middle. Worked out as a picture in tmp/riv/proef.py."""
    c=code("""
float t=View.GameTime, across=D2.y, run=UV.y, deep=D2.x; float2 M=WP.xy*.01;
float fast=smoothstep(.010,.11,1.-N.z);
// Slow bends in the lines, so that nothing runs like a comb; then two streams of their own pace, mixed by how steep it is.
float x=across+(Noise.SampleLevel(NoiseSampler,float2(across/31.+.13,run/47.-t*.006),3.5).r-.5)*1.6, y1=run-t*1.25, y2=run-t*3.1;
#define STROOM(u,v,s1,s2,o1,o2) lerp(Noise.Sample(NoiseSampler,float2(u,y1+v)/s1+o1).g,Noise.Sample(NoiseSampler,float2(u,y2+v)/s2+o2).g,fast)
float a=STROOM(x,0.,float2(9.,27.),float2(10.,24.),0.,.2), b=STROOM(x,0.,float2(3.1,7.9),float2(3.4,7.1),.3,.5), f=Noise.Sample(NoiseSampler,float2(x,y2)/float2(1.1,2.3)+.6).g;
float2 g=float2(STROOM(x+.05,0.,float2(3.1,7.9),float2(3.4,7.1),.3,.5)-b,STROOM(x,.05,float2(3.1,7.9),float2(3.4,7.1),.3,.5)-b);
float d=deep+(b-.5)*.07+(f-.5)*.03;
// The bottom, seen through the water and moving with the ripples; the deeper, the more it is green and blue.
float3 V=normalize(Cam-WP); float2 low=M-V.xy/max(.35,V.z)*min(deep,1.)*.45+g*.35;
float3 bed=TA.Sample(TASampler,float3(low/2.6,7)).rgb; float thick=1.-exp(-max(d,0.)*1.35);
float3 c=lerp(bed*float3(.62,.66,.58)*lerp(1.,1.35,thick),Deep.rgb,thick*.86); c*=1.+.35*(a-.5)*(1.-fast*.5);
// White: along the bank, in caps where it hurries, and a few thin threads where it is quiet.
float strip=smoothstep(.02,.07,d)*smoothstep(.30,.12,d)*smoothstep(.36,.62,a*.35+b*.65);
float caps=smoothstep(.64,.90,a*.52+b*.33+f*.15+fast*.12)*fast;
float thread=smoothstep(.90,.99,1.-abs(a-.5)*2.)*smoothstep(.52,.75,b)*.30*smoothstep(.25,.6,deep);
float white=saturate(max(max(caps,strip*(.45+.4*fast)),thread*(1.-fast*.6))*(.72+.56*f));
c=lerp(c,float3(.76,.86,.89),white);
Rough=lerp(lerp(.30,.07,smoothstep(.03,.14,d)),.55,white);
Out=normalize(N+float3(-g*1.2*(1.-white*.5),0.));
// Its edge: dots that change every frame, so that it melts over the last hand of water into the ground.
float grain=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+5.588238*View.StateFrameIndexMod8,float2(.06711056,.00583715))));
Alpha=saturate(smoothstep(.0,.07,d)*1.02-grain*.66);
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"UV":node("TextureCoordinate",coordinate_index=0),"D2":node("TextureCoordinate",coordinate_index=1),"N":node("VertexNormalWS"),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"TA":beeld("/Game/Land/TA_Ground"),"Noise":beeld("/Game/Land/Sheets/Noise"),"Deep":colour("Deep",.020,.125,.135),"Night":dial("Night")},3,{"Alpha":1,"Rough":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop((c,"Rough"),MP.MP_ROUGHNESS); prop(number("Specular",.55),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL)


# --------------------------------------------------------------- what the parts of a model wear
for name in BOOK: make(name)
def instance(name,parent,scalars={},maps={},vectors={}):
    path=DEST+"/"+name
    mark=digest(parent,sorted(scalars.items()),sorted(maps.items()),sorted(vectors.items()))
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    if marks.get(name)==mark: return item
    ed.set_material_instance_parent(item,lib.load_asset(parent))
    for k,v in scalars.items(): ed.set_material_instance_scalar_parameter_value(item,k,float(v))
    for k,v in vectors.items(): ed.set_material_instance_vector_parameter_value(item,k,u.LinearColor(*v,1))
    ed.update_material_instance(item); lib.save_loaded_asset(item,False); keep(name,mark)
    return item
WEAR={k:lib.load_asset(DEST+"/M_Tocht"+v) for k,v in dict(huid="Huid",oog="Oog",kristal="Kristal",kam="Kam",klank="Klank",vonk="Vonk",oogwit="Oogwit",lava="Lava",val="Val",vacht="Vacht",sneeuw="Sneeuw",wol="Wol",goud="Goud",bel="Bel",kwal="Kwal").items()}
WEAR["rots"]=instance("MI_Tocht_rots",DEST+"/M_TochtRots",dict(Span=420.))
WEAR["grond"]=instance("MI_Tocht_grond",DEST+"/M_TochtRots",dict(Span=300.,Strength=.7,Relief=.55,Matte=.88))
WEAR["gladsteen"]=instance("MI_Tocht_gladsteen",DEST+"/M_TochtRots",dict(Span=260.,Strength=.30,Relief=.25,Matte=.55))
for slot,van in dict(hout="wood",metaal="steel",verf="paint",stof="fabric").items(): WEAR[slot]=lib.load_asset(STAD+"/MI_Stad_"+van)
for slot,item in WEAR.items():
    if not item: problems.append("nothing to wear for "+slot)


# ------------------------------------------------------------------ models
count=0; DUN={"lava","val","bel","kwal"}                                                    # these are not for Nanite: thin, see-through or moving
for plan_file in sorted((ART/"stats").glob("*.json")):
    name=plan_file.stem; plan=json.loads(plan_file.read_text(encoding="utf8"))
    mesh,path="SM_Tocht"+name,DEST+"/SM_Tocht"+name
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    mark=digest(plan["digest"],"2"); before=len(problems)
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
    n.set_editor_property("enabled",not DUN&set(plan["slots"]) and plan["tris"]>1500)
    model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in entries:
        slot=re.sub(r"_\d{3}$","",str(e.material_slot_name))      # Blender numbers a name that was there before
        if not WEAR.get(slot): problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",WEAR[slot])
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    if len(problems)==before: keep(mesh,mark)
    count+=1
    u.log("TOCHT_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("TOCHT_FAILED "+problem)
if problems: raise RuntimeError("TOCHT_FAILED %d problems"%len(problems))
u.log("TOCHT_READY %d"%count)
