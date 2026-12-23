"""Fireworks: the materials of /Game/Vuur. The sparks and the smoke are flown by the graphics card: Tools/vuur/vonk.hlsl and rook.hlsl say where
each of them is, IslandVuurwerk.cpp only says when a shell bursts, where, and what kind (36 numbers per shell). Also the two
materials of every other effect in the game, M_Damp and M_Gloed. Runs in the Unreal editor after Surfaces.py (the dials of the sky):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/VuurArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A material is made again when a word of it changed. Log: VUUR_MATERIAL, VUUR_READY; anything wrong says VUUR_FAILED and raises."""
import hashlib
import json
from pathlib import Path
import unreal as u

HERE = Path(__file__).resolve().parent
DEST = "/Game/Vuur"
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
tools = u.AssetToolsHelpers.get_asset_tools()
SKY = lib.load_asset("/Game/Island/MPC_Sky")
OUT = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 2: u.CustomMaterialOutputType.CMOT_FLOAT2, 3: u.CustomMaterialOutputType.CMOT_FLOAT3, 4: u.CustomMaterialOutputType.CMOT_FLOAT4}
lib.make_directory(DEST)
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Vuur"
content.mkdir(parents=True, exist_ok=True)
book_file = content / "recipes.json"
book = json.loads(book_file.read_text()) if book_file.exists() else {}
whole = Path(__file__).read_text(encoding="utf8")
mat = None


def fail(words):
    raise RuntimeError("VUUR_FAILED " + words)


# ---- The dials: the clock of the game, and the light of the last bursts.
DIALS = lib.load_asset(DEST + "/MPC_Vuur") if lib.does_asset_exist(DEST + "/MPC_Vuur") else tools.create_asset("MPC_Vuur", DEST, u.MaterialParameterCollection, u.MaterialParameterCollectionFactoryNew())
WANT = ["L%d" % i for i in range(4)] + ["K%d" % i for i in range(4)]
if [str(p.get_editor_property("parameter_name")) for p in DIALS.get_editor_property("vector_parameters")] != WANT:
    one = u.CollectionScalarParameter(); one.set_editor_property("parameter_name", "Klok"); one.set_editor_property("default_value", 0.)
    DIALS.set_editor_property("scalar_parameters", [one])
    many = []
    for name in WANT:
        v = u.CollectionVectorParameter(); v.set_editor_property("parameter_name", name); v.set_editor_property("default_value", u.LinearColor(0, 0, 0, 0)); many.append(v)
    DIALS.set_editor_property("vector_parameters", many)
    if not lib.save_loaded_asset(DIALS, False):
        fail("MPC_Vuur")


# ---- Pictures: the figures are points, so never compressed, never smaller, never smoothed; the puffs are ordinary soft shapes.
def picture(name, points):
    file = HERE.parent / "Art" / "Vuur" / (name + ".png")
    mark = hashlib.sha1(file.read_bytes() + b"2").hexdigest()
    path = DEST + "/" + name
    if book.get(name) != mark or not lib.does_asset_exist(path):
        task = u.AssetImportTask()
        for k, v in dict(filename=str(file), destination_path=DEST, automated=True, replace_existing=True, save=False).items():
            task.set_editor_property(k, v)
        tools.import_asset_tasks([task])
        tex = lib.load_asset(path) or fail(name)
        want = dict(srgb=False, never_stream=True)
        if points:
            want.update(compression_settings=u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, filter=u.TextureFilter.TF_NEAREST)
        else:
            want.update(compression_settings=u.TextureCompressionSettings.TC_BC7)
        for k, v in want.items():
            tex.set_editor_property(k, v)
        lib.save_loaded_asset(tex, False)
        book[name] = mark
        u.log("VUUR_PICTURE " + name)
    return lib.load_asset(path)


def node(kind, **props):
    n = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -600, 0)
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


def link(a, b, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_expressions(a, pin, b, slot):
        fail("%s: input %s" % (mat.get_name(), slot))


def prop(a, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_property(a, pin, slot):
        fail("%s: property %s" % (mat.get_name(), slot))


def code(text, inputs, width=3, extra=None):
    n = node("Custom", code=text, output_type=OUT[width])
    pins = []
    for name in inputs:
        e = u.CustomInput(); e.set_editor_property("input_name", name); pins.append(e)
    n.set_editor_property("inputs", pins)
    more = []
    for name, size in (extra or {}).items():
        o = u.CustomOutput(); o.set_editor_property("output_name", name); o.set_editor_property("output_type", OUT[size]); more.append(o)
    n.set_editor_property("additional_outputs", more)
    for name, a in inputs.items():
        link(a, n, name)
    return n


def dial(name, source=None):
    return node("CollectionParameter", collection=source or DIALS, parameter_name=name)


def carry(a):
    """Worked out for the four corners, and smoothly in between."""
    n = node("VertexInterpolator")
    ed.connect_material_expressions(a[0], a[1], n, "")
    return n


def place():
    """Where a corner lies before it is moved."""
    n = node("WorldPosition")
    n.set_editor_property("world_position_shader_offset", u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return n


def rows():
    """The nine rows of four numbers that IslandVuurwerk.cpp gives every shell."""
    got = {}
    for i in range(9):
        v = node("VectorParameter", parameter_name="D%d" % i, default_value=u.LinearColor(0, 0, 0, 0))
        v.set_editor_property("use_custom_primitive_data", True)
        v.set_editor_property("primitive_data_index", 4 * i)
        got["R%d" % i] = v
        got["A%d" % i] = (v, "A")
    return got


JOIN = "".join("float4 D%d=float4(R%d,A%d); " % (i, i, i) for i in range(9))
# Where the corner itself lies in the mesh (IslandVuurwerk.cpp makes it): that is taken off again.
OWN = "float3 Eigen=float3(UV.x*.5,frac(UV.y*.0078125)*64.,UV.x*.5);"


def vonk():
    """One spark. It is laid over the picture after the smoothing (TSR), which takes small moving lights for flicker. That pass has no depth test:
    the spark looks for itself whether something stands before it. The mirrored ones show only where the sea is."""
    pins = {"UV": node("TextureCoordinate", coordinate_index=0), "WP": place(), "Camera": node("CameraPositionWS"), "Klok": dial("Klok"), "Fig": node("TextureObject", texture=picture("Figuren", True), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)}
    pins.update(rows())
    fly = code(JOIN + OWN + "float3 Weg0=(Camera-(WP-Eigen))*.01;\n" + (HERE / "vuur" / "vonk.hlsl").read_text(encoding="utf8") + "\nLicht=Tint; Maat=Vorm; Spiegel=D8.y; return Schuif*100.-Eigen;", pins, 3, {"Licht": 4, "Maat": 4, "Spiegel": 1})
    prop((fly, "return"), MP.MP_WORLD_POSITION_OFFSET)
    glow = code((HERE / "vuur" / "vonkbeeld.hlsl").read_text(encoding="utf8") + """
if(Spiegel>0.) {
    // Only on the water: there where what lies behind it is as high as the sea. The flatter he looks over it, the more it shines.
    float3 kijk=(WP-Camera)/max(D,1.); float hoog=(Camera.z+kijk.z*Behind)*.01, vlak=saturate(1.-abs(kijk.z));
    // Close by only what is as flat as the water: else the show shines on his own legs when he stands in the shallows. Far off the waves need more room.
    float ruim=lerp(.26,1.1,saturate((Behind*.01-20.)/60.));
    return Licht*(step(Behind,D)*smoothstep(ruim,ruim*.45,abs(hoog-.1))*(.05+.95*vlak*vlak*vlak*vlak)*.8);
}
return Licht*saturate((Behind-D)/30.);""", {"Tint": carry((fly, "Licht")), "Vorm": carry((fly, "Maat")), "Spiegel": carry((fly, "Spiegel")), "WP": node("WorldPosition"), "Camera": node("CameraPositionWS"), "Behind": node("SceneDepth"), "D": node("PixelDepth")})
    prop(glow, MP.MP_EMISSIVE_COLOR)


def rook():
    """Smoke that hangs, drifts, and is lit by the next burst."""
    pins = {"UV": node("TextureCoordinate", coordinate_index=0), "WP": place(), "Camera": node("CameraPositionWS"), "Klok": dial("Klok"), "Zonkant4": dial("SunWay", SKY)}
    for i in range(4):
        pins["L%d" % i] = dial("L%d" % i); pins["K%d" % i] = dial("K%d" % i)
    pins.update(rows())
    fly = code(JOIN + OWN + "float3 Cam=Camera*.01, Weg0=(Camera-(WP-Eigen))*.01, Zonkant=normalize(Zonkant4.xyz+1e-5);\n" + (HERE / "vuur" / "rook.hlsl").read_text(encoding="utf8") + "\nBeeld_=Beeld; Kleur_=Kleur; Gloed_=Gloed; Kant_=Kant; Zon_=Zon; Soort_=Soort; return Schuif*100.-Eigen;", pins, 3,
               {"Beeld_": 4, "Kleur_": 3, "Gloed_": 3, "Kant_": 3, "Zon_": 3, "Soort_": 1})
    prop((fly, "return"), MP.MP_WORLD_POSITION_OFFSET)
    puffs = picture("Damp", False)
    see = code("float4 t=Texture2DSample(Tex,TexSampler,((Beeld.xy*.485+.5)+float2(Soort<.33?0.:Soort<.66?1.:3.,Soort<.33?0.:Soort<.66?2.:3.))*.25); float Diep=(Behind-D)*.01;\n" + (HERE / "vuur" / "rookbeeld.hlsl").read_text(encoding="utf8") + "\nA=Dek; return Licht;",
               {"Tex": node("TextureObject", texture=puffs, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "Beeld": carry((fly, "Beeld_")), "Kleur": carry((fly, "Kleur_")), "Gloed": carry((fly, "Gloed_")), "Kant": carry((fly, "Kant_")), "Zon": carry((fly, "Zon_")), "Soort": carry((fly, "Soort_")),
                "SunTint": dial("SunTint", SKY), "SkyTint": dial("SkyTint", SKY), "Behind": node("SceneDepth"), "D": node("PixelDepth")}, 3, {"A": 1})
    prop((see, "return"), MP.MP_EMISSIVE_COLOR); prop((see, "A"), MP.MP_OPACITY)


# All trails and puffs of the rest of the game share one picture (Tools/vuur/damp.py). They are lit by hand: the sun from its side, the sky from above, light that
# shines through when you look towards the sun, and the last bursts and explosions. They fade where they touch something, and close to the eye.
FRAME = """
float2 cell=floor(UV*4.); int kind=int(cell.x+cell.y*4.+.5);
float4 t=Texture2DSample(Tex,TexSampler,UV);
bool cloud=kind==0||kind==9||kind==14||kind==15;
float thin=cloud?90.:kind==1?50.:kind==2?5.:kind==3||kind==10?60.:kind==4||kind==13?3.:kind==5||kind==12?22.:kind==6?40.:30.;
float room=saturate((Behind-D)/thin)*saturate((D-22.)/(cloud||kind==10?140.:55.));
"""


def puffs(more):
    vc = node("VertexColor")
    pins = {"UV": node("TextureCoordinate", coordinate_index=0), "VC": vc, "Fade": (vc, "A"), "Tex": node("TextureObject", texture=picture("Damp", False), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "Behind": node("SceneDepth"), "D": node("PixelDepth")}
    pins.update(more)
    return pins


def damp():
    """What covers something: smoke, dust, water, paper, and fire with soot in it."""
    more = {"WP": node("WorldPosition"), "Cam": node("CameraPositionWS"), "SunWay": dial("SunWay", SKY), "SunTint": dial("SunTint", SKY), "SkyTint": dial("SkyTint", SKY), "Hot": number("Hot", 3.4)}
    for i in range(4):
        more["L%d" % i] = dial("L%d" % i); more["K%d" % i] = dial("K%d" % i)
    see = code(FRAME + """
float2 lean=t.rg*2.-1.;
float3 dx=ddx(WP),dy=ddy(WP); float2 ux=ddx(UV),uy=ddy(UV);
float turn=ux.x*uy.y-ux.y*uy.x<0.?-1.:1.;
float3 to=normalize(Cam-WP);
float3 n=normalize(normalize((dx*uy.y-dy*ux.y)*turn+1e-6)*lean.x+normalize((dy*ux.x-dx*uy.x)*turn+1e-6)*lean.y+to*sqrt(saturate(1.-dot(lean,lean))));
float face=saturate(dot(n,SunWay.xyz)*.62+.38), against=saturate(dot(-to,SunWay.xyz));
float through=pow(against,5.)*(1.15-t.a)+(cloud?.35*pow(against,24.)*(1.-t.a):0.);
float3 light=SkyTint.rgb*(.8+.2*n.z)+SunTint.rgb*(face+through);
if(cloud) light*=.72+.42*t.b;                   // the folds lie in the shade
// The last bursts and explosions light it from their side, and from inside.
float3 burst=0.; float4 L[4]={L0,L1,L2,L3}; float3 K[4]={K0.xyz,K1.xyz,K2.xyz,K3.xyz};
if(cloud||kind==1||kind==5||kind==7||kind==12) for(int i=0;i<4;i++) if(L[i].w>.5) { float3 d=L[i].xyz-WP*.01; float l2=dot(d,d),w=1./(1.+l2/(L[i].w*L[i].w)); burst+=K[i]*w*w*(.3+.9*saturate(dot(n,d*rsqrt(l2+.01))*.7+.3)); }
light+=burst;
if(kind==3||kind==6||kind==11||kind==13) light=1.5;     // glow, flame, snow and rain bring their own light
// It wears away in tatters, instead of just growing paler.
bool worn=cloud||kind==1||kind==5||kind==7||kind==12;
float gone=worn?1.-saturate(Fade/.4):0.;
float a=t.a*Fade*lerp(1.,smoothstep(gone*.75-.22,gone*.75+.18,t.b),saturate(gone*1.6));
float3 c=VC*light;
if(kind==2||kind==7||kind==12) c+=SunTint.rgb*pow(saturate(dot(n,normalize(SunWay.xyz+to))),42.)*(kind==7?3.:7.);
if(kind==4) { float shine=abs(dot(n,normalize(SunWay.xyz+to))); c*=.75+.7*abs(dot(n,SunWay.xyz)); c+=SunTint.rgb*pow(shine,30.)*.5; }
if(kind==10) {
    // Fire. Red says how hot it still is, green how black the soot. Deep in the folds it burns longest; what has cooled is smoke in the light of the fire beside it.
    float heat=VC.r*1.55-(1.-t.b)*.95-.10, hot=saturate(heat);
    float3 glow=float3(1.,.17,.015)*pow(hot,1.1)*.9+float3(1.,.46,.08)*pow(hot,2.4)*2.6+float3(1.,.82,.5)*pow(hot,6.)*5.;
    c=VC.g*(light+float3(1.,.30,.05)*VC.r*VC.r*2.2*(.4+.6*t.b))+glow*Hot;
    a=t.a*Fade*lerp(1.,smoothstep(gone*.75-.22,gone*.75+.18,t.b),saturate(gone*1.6)); a=saturate(a*(1.+hot));
}
A=saturate(a*room);
return c;""", puffs(more), 3, {"A": 1})
    prop((see, "return"), MP.MP_EMISSIVE_COLOR); prop((see, "A"), MP.MP_OPACITY)


def gloed():
    """What only gives light: flames, sparks, haloes, twinkles."""
    prop(code(FRAME + """
float a=t.a*Fade*room;
float3 c=VC*(kind==6?lerp(.7,1.25,t.b):kind==11?lerp(.55,1.9,t.b*t.b):1.);
float white=kind==11?saturate(t.b*1.25-.35)*saturate(Fade*1.2):pow(saturate(t.a*Fade),2.5)*.55;
c=lerp(c,dot(c,.34)*float3(1.05,1.,.92)+.12,white);
return c*a*5.5;""", puffs({})), MP.MP_EMISSIVE_COLOR)


def spoor():
    """What lies pressed into the ground: a decal on a mesh (IslandSporen.cpp). UV1 is when it was made (sixteens and rest), UV2 how long it stays and how it shines."""
    vc = node("VertexColor"); now = node("ScalarParameter", parameter_name="Nu", default_value=0.)
    now.set_editor_property("use_custom_primitive_data", True); now.set_editor_property("primitive_data_index", 0)
    see = code("""
float4 t=Texture2DSample(Tex,TexSampler,UV);
float age=Nu-(Born.x*16.+Born.y); if(age<-2048.) age+=4096.;
float left=saturate((How.x-age)/(How.x*.4+.01)), kind=floor(UV.x*8.);
bool flat_=kind==2.||kind==7.||kind==6.;
float2 lean=t.rg*2.-1.; float low=saturate((.5-t.b)*2.2), up=saturate((t.b-.5)*2.6);
Lean=float3(lean,sqrt(saturate(1.-dot(lean,lean))));
// Deep down it is dark, the sides that were pushed up are loose and light.
float3 c=flat_?VC*(kind==6.?.75+.7*t.b:1.):VC*lerp(1.18,.52,low)*(1.+.55*up);
float a=t.a*Power*left; if(!flat_) a*=saturate(.35+low*.75+up*.45);
A=saturate(a); Shine=lerp(kind==2.?.62:.92,.10,How.y*(flat_?1.:.4+.6*low));
return c;""", {"UV": node("TextureCoordinate", coordinate_index=0), "Born": node("TextureCoordinate", coordinate_index=1), "How": node("TextureCoordinate", coordinate_index=2), "VC": vc, "Power": (vc, "A"), "Nu": now,
              "Tex": node("TextureObject", texture=picture("Sporen", False), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)}, 3, {"A": 1, "Lean": 3, "Shine": 1})
    prop((see, "return"), MP.MP_BASE_COLOR); prop((see, "A"), MP.MP_OPACITY); prop((see, "Lean"), MP.MP_NORMAL); prop((see, "Shine"), MP.MP_ROUGHNESS)


def meer():
    """The lake in the crater (Tools/vuur/meer.hlsl): crust in pieces that drift about, fire in the cracks between them, and places where it wells up. Metres, seen from above.
    The crust is the lava rock of the land itself (number 24), and it drifts along with the plates."""
    land = [node("TextureObject", texture=lib.load_asset("/Game/Land/" + n) or fail(n), sampler_type=k) for n, k in (("TA_Ground", u.MaterialSamplerType.SAMPLERTYPE_COLOR), ("TA_GroundN", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))]
    lake = code("""
float Px=(WP.x-Mid.x)*.01, Py=(WP.y-Mid.y)*.01, Klok=View.GameTime, Ver=length(Cam-WP)*.01; float2 rots=WP.xy*.01+Klok*float2(.156,.104);
float4 a=TA.Sample(TASampler,float3(rots/6.5,24.)), b=TB.Sample(TBSampler,float3(rots/6.5,24.)), a2=TA.Sample(TASampler,float3(rots.yx/2.3+.37,24.)), b2=TB.Sample(TBSampler,float3(rots.yx/2.3+.37,24.));
float Ruw=saturate((a2.a-.5)*1.6+.5), Hoog=saturate(a2.a*.6+a.a*.4), Schil=saturate((a.a+a2.a)*.55);
float3 Gloed; float Korst,Rand;
""" + (HERE / "vuur" / "meer.hlsl").read_text(encoding="utf8") + """
Glow=Gloed*Kracht;
float2 lean=(b.rg*2.-1.)*.5+(b2.gr*2.-1.)*.9; Lean=normalize(float3(lean*Korst*1.2,1.));
Rough=lerp(.6,lerp(b.b,b2.b,.5),Korst);
return lerp(a.rgb,a2.rgb,.6)*Korst*lerp(.35,1.15,Hoog)*lerp(.45,1.,Rand);""", {
        "WP": node("WorldPosition"), "Mid": node("ObjectPositionWS"), "Cam": node("CameraPositionWS"), "TA": land[0], "TB": land[1],
        "Kracht": node("ScalarParameter", parameter_name="Kracht", default_value=1.2)}, 3, {"Glow": 3, "Lean": 3, "Rough": 1})
    prop((lake, "return"), MP.MP_BASE_COLOR); prop((lake, "Glow"), MP.MP_EMISSIVE_COLOR); prop((lake, "Lean"), MP.MP_NORMAL); prop((lake, "Rough"), MP.MP_ROUGHNESS)


def kegel():
    """The little cone in the lake of the crater (Tools/vuur/kegel.hlsl): the same rock, black, with the fire running down in its cracks. UV0: metres from its middle."""
    land = [node("TextureObject", texture=lib.load_asset("/Game/Land/" + n) or fail(n), sampler_type=k) for n, k in (("TA_Ground", u.MaterialSamplerType.SAMPLERTYPE_COLOR), ("TA_GroundN", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))]
    rock = code("""
float Px=UV.x, Py=UV.y, Klok=View.GameTime, Ver=length(Cam-WP)*.01; float2 rots=UV;
float4 a4=TA.Sample(TASampler,float3(rots/6.5,24.)), b4=TB.Sample(TBSampler,float3(rots/6.5,24.)), a2=TA.Sample(TASampler,float3(rots.yx/2.3+.37,24.)), b2=TB.Sample(TBSampler,float3(rots.yx/2.3+.37,24.));
float Ruw=saturate((a2.a-.5)*1.6+.5), Hoog=saturate(a2.a*.6+a4.a*.4);
float3 Gloed; float Korst,Rood;
""" + (HERE / "vuur" / "kegel.hlsl").read_text(encoding="utf8") + """
Glow=Gloed*Kracht;
float2 lean=(b4.rg*2.-1.)*.5+(b2.gr*2.-1.)*.9; Lean=normalize(normalize(N)+float3(lean*Korst*1.2,0.));
Rough=lerp(.6,lerp(b4.b,b2.b,.5),Korst);
return lerp(a4.rgb,a2.rgb,.6)*Korst*lerp(.30,1.15,Hoog)*lerp(float3(.62,.62,.62),float3(.80,.40,.30),Rood);""", {
        "UV": node("TextureCoordinate", coordinate_index=0), "WP": node("WorldPosition"), "Cam": node("CameraPositionWS"), "N": node("VertexNormalWS"), "TA": land[0], "TB": land[1],
        "Kracht": node("ScalarParameter", parameter_name="Kracht", default_value=1.2)}, 3, {"Glow": 3, "Lean": 3, "Rough": 1})
    prop((rock, "return"), MP.MP_BASE_COLOR); prop((rock, "Glow"), MP.MP_EMISSIVE_COLOR); prop((rock, "Lean"), MP.MP_NORMAL); prop((rock, "Rough"), MP.MP_ROUGHNESS)


def stroom():
    """The streams that run down the volcano (IslandLavaStroom.inl, Tools/vuur/stroom.hlsl). UV0: across (1 is where the fire ends) and how far along, less what green says (steps of four:
    these coordinates have only half the figures); UV1: half the width and how steep; vertex colour red: how hot. The black blocks are the lava ground of the land itself (number 24 of its sixteen), so that nobody sees where one ends."""
    vc = node("VertexColor"); land = [node("TextureObject", texture=lib.load_asset("/Game/Land/" + n) or fail(n), sampler_type=k) for n, k in (("TA_Ground", u.MaterialSamplerType.SAMPLERTYPE_COLOR), ("TA_GroundN", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))]
    fire = code("""
float U=UV.x, Run=UV.y+floor(Verder*255.+.5)*4., Half=How.x, Steil=How.y, Klok=View.GameTime, Ver=length(Cam-WP)*.01;
float2 grond=WP.xy*.01; float4 a=TA.Sample(TASampler,float3(grond/6.5,24.)), b=TB.Sample(TBSampler,float3(grond/6.5,24.)), a2=TA.Sample(TASampler,float3(grond.yx/2.3+.37,24.)), b2=TB.Sample(TBSampler,float3(grond.yx/2.3+.37,24.));
float Ruw=saturate((a2.a-.5)*1.6+.5), Hoog=saturate(a2.a*.6+a.a*.4);
float3 Gloed; float Korst,Gat;
""" + (HERE / "vuur" / "stroom.hlsl").read_text(encoding="utf8") + """
Glow=Gloed*lerp(Dag,Nachts,Nacht); Open_=Gat;
float2 lean=(b.rg*2.-1.)*.5+(b2.gr*2.-1.)*.9; Lean=normalize(normalize(N)+float3(lean*Korst*1.3,0.));
Rough=lerp(.55,lerp(b.b,b2.b,.5),Korst);
return lerp(a.rgb,a2.rgb,.6)*Korst*lerp(.62,1.,smoothstep(.9,1.6,abs(U)))*lerp(.45,1.15,Hoog);""", {
        "UV": node("TextureCoordinate", coordinate_index=0), "How": node("TextureCoordinate", coordinate_index=1), "Heet": (vc, "R"), "Verder": (vc, "G"), "WP": node("WorldPosition"), "Cam": node("CameraPositionWS"), "N": node("VertexNormalWS"),
        "TA": land[0], "TB": land[1], "Nacht": dial("Night", SKY), "Dag": number("Dag", 3.2), "Nachts": number("Nachts", 1.9)}, 3, {"Glow": 3, "Open_": 1, "Lean": 3, "Rough": 1})
    prop((fire, "return"), MP.MP_BASE_COLOR); prop((fire, "Glow"), MP.MP_EMISSIVE_COLOR); prop((fire, "Open_"), MP.MP_OPACITY_MASK); prop((fire, "Lean"), MP.MP_NORMAL); prop((fire, "Rough"), MP.MP_ROUGHNESS)


def kraag():
    """Water that runs over the brim of a bowl and falls (Waterkraag in IslandLavaStroom.inl, Tools/vuur/kraag.hlsl). UV0: metres along the brim and metres fallen; UV1: how far it falls."""
    see = code("""
float Boog=UV.x, Val=UV.y, Diep=How.x, Klok=View.GameTime; float3 to=Cam-WP; float Ver=length(to)*.01; to=normalize(to); float3 n=normalize(N); float Schuin=abs(dot(n,to));
float Dek,Wit,Zij;
""" + (HERE / "vuur" / "kraag.hlsl").read_text(encoding="utf8") + """
A=Dek*saturate((14000.-length(Cam-WP))/3000.);
float3 langs=normalize(cross(float3(0,0,1),n)); float3 rond=normalize(n*sqrt(saturate(1.-Zij*Zij))+langs*Zij); float against=saturate(dot(-to,SunWay.xyz));
float3 c=SkyTint.rgb*(.42+.50*Wit)+SunTint.rgb*(Wit*(.22+.30*saturate(dot(rond,SunWay.xyz)))+.9*pow(saturate(dot(rond,normalize(SunWay.xyz+to))),36.)+.5*pow(against,6.)*Wit);
return c*float3(.95,1.,1.03);""", {
        "UV": node("TextureCoordinate", coordinate_index=0), "How": node("TextureCoordinate", coordinate_index=1), "WP": node("WorldPosition"), "Cam": node("CameraPositionWS"), "N": node("VertexNormalWS"),
        "SunWay": dial("SunWay", SKY), "SunTint": dial("SunTint", SKY), "SkyTint": dial("SkyTint", SKY)}, 3, {"A": 1})
    prop((see, "return"), MP.MP_EMISSIVE_COLOR); prop((see, "A"), MP.MP_OPACITY)


def number(name, value):
    return node("ScalarParameter", parameter_name=name, default_value=float(value))


SLOTS = {"M_Vonk": (vonk, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_ADDITIVE, shading_model=u.MaterialShadingModel.MSM_UNLIT, translucency_pass=u.MaterialTranslucencyPass.MTP_AFTER_MOTION_BLUR), ("vonk", "vonkbeeld")),
         "M_Rook": (rook, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT), ("rook", "rookbeeld")),
         "M_Damp": (damp, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT), ()),
         "M_Gloed": (gloed, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_ADDITIVE, shading_model=u.MaterialShadingModel.MSM_UNLIT), ()),
         "M_Spoor": (spoor, dict(material_domain=u.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=u.BlendMode.BLEND_TRANSLUCENT), ()),
         "M_Lavameer": (meer, dict(used_with_instanced_static_meshes=True, tangent_space_normal=False), ("meer",)),
         "M_Lavakegel": (kegel, dict(tangent_space_normal=False), ("kegel",)),
         "M_LavaStroom": (stroom, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_MASKED, tangent_space_normal=False), ("stroom",)),
         "M_Kraag": (kraag, dict(two_sided=True, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT), ("kraag",))}
for name, (build, props, texts) in SLOTS.items():
    mark = hashlib.sha1((whole + "".join((HERE / "vuur" / (t + ".hlsl")).read_text(encoding="utf8") for t in texts)).encode()).hexdigest()
    path = DEST + "/" + name
    if book.get(name) == mark and lib.does_asset_exist(path):
        continue
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    for k, v in props.items():
        mat.set_editor_property(k, v)
    build()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        fail(path)
    book[name] = mark
    u.log("VUUR_MATERIAL " + name)
book_file.write_text(json.dumps(book, indent=1, sort_keys=True))
u.log("VUUR_READY")
