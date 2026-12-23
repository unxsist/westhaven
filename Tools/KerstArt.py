"""Christmas: the materials and models of /Game/Kerst (Art/Kerst, made by Tools/kerst/build.py). Runs in the Unreal editor after
Surfaces.py (the dials of the sky) and ImportShip.py (its plain materials):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/KerstArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A material is made again when its piece of this script changed, a model when its file changed. Log: KERST_MATERIAL, KERST_MESH, KERST_READY."""
import hashlib
import inspect
import json
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit

DEST = "/Game/Kerst"
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
tools = u.AssetToolsHelpers.get_asset_tools()
SKY = lib.load_asset("/Game/Island/MPC_Sky")
OUT = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 2: u.CustomMaterialOutputType.CMOT_FLOAT2, 3: u.CustomMaterialOutputType.CMOT_FLOAT3}
lib.make_directory(DEST)
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Kerst"
content.mkdir(parents=True, exist_ok=True)
book_file = content / "recipes.json"
book = json.loads(book_file.read_text()) if book_file.exists() else {}
mat = None


def node(kind, **props):
    n = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -600, 0)
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


def link(a, b, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_expressions(a, pin, b, slot):
        raise RuntimeError("KERST_FAILED %s: input %s" % (mat.get_name(), slot))


def prop(a, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_property(a, pin, slot):
        raise RuntimeError("KERST_FAILED %s: property %s" % (mat.get_name(), slot))


def code(text, inputs, width=3, extra=None):
    n = node("Custom", code=text, output_type=OUT[width])
    pins = []
    for name in inputs:
        e = u.CustomInput()
        e.set_editor_property("input_name", name)
        pins.append(e)
    n.set_editor_property("inputs", pins)
    if extra:
        more = []
        for name, size in extra.items():
            o = u.CustomOutput()
            o.set_editor_property("output_name", name)
            o.set_editor_property("output_type", OUT[size])
            more.append(o)
        n.set_editor_property("additional_outputs", more)
    for name, a in inputs.items():
        link(a, n, name)
    return n


def dial(name):
    return node("CollectionParameter", collection=SKY, parameter_name=name)


def number(name, value, place=None):
    n = node("ScalarParameter", parameter_name=name, default_value=float(value))
    if place is not None:
        n.set_editor_property("use_custom_primitive_data", True)
        n.set_editor_property("primitive_data_index", place)
    return n


def world():
    return node("WorldPosition")


def frost():
    """Snow here: what fell from the sky, and what always lies in the high mountains (IslandSim's Snowfield)."""
    return code("""float2 q=(WP.xy*.01+float2(300,2250))/float2(1050,880);
float heart=1.-smoothstep(.62,1.04,length(q));
return max(Fallen,smoothstep(0.,1.,(WP.z*.01-(262.-128.*heart))/62.));""", {"WP": world(), "Fallen": dial("Snow")}, 1)


def painted():
    c = node("VertexColor")
    return code("return pow(max(C,0.),2.2);", {"C": (c, "")})


LUMPS = """float n1=sin(q.x*1.7+2.1*sin(q.y*1.3))*sin(q.y*1.9+1.7*sin(q.z*.8)), n2=sin(q.x*4.1+1.3*sin(q.z*3.1))*sin(q.z*3.7+q.y*4.3);"""


# ---------------------------------------------------------------- the materials
def needle():
    """Spruce: soft light through the needles, and white on top of the branches when it has snowed."""
    s = code("""float3 q=WP*.02; %s
float cap=saturate(Snow*1.2)*smoothstep(.05,.55,N.z+.25*n1)*smoothstep(-.5,.35,n2+n1*.6);
Sub=lerp(C*.55,float3(.35,.4,.5),cap); Rough=lerp(.72,.8,cap);
return lerp(C*lerp(1.,.72,Wet),float3(.84,.89,.96),cap*.92);""" % LUMPS, {"C": painted(), "N": node("VertexNormalWS"), "WP": world(), "Snow": frost(), "Wet": dial("Wet")}, 3, {"Sub": 3, "Rough": 1})
    prop((s, "return"), MP.MP_BASE_COLOR); prop((s, "Rough"), MP.MP_ROUGHNESS); prop((s, "Sub"), MP.MP_SUBSURFACE_COLOR)
    prop(node("Constant", r=.25), MP.MP_SPECULAR)


def bulb():
    """A little light. Each has its own rhythm; by night they shine, by day you still see that they are on."""
    c = painted()
    prop(code("return C*.35+.05;", {"C": c}), MP.MP_BASE_COLOR)
    prop(node("Constant", r=.3), MP.MP_ROUGHNESS)
    prop(code("""float3 k=floor(P*.09); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
float beat=.78+.30*sin(T*(1.3+2.2*h)+h*40.); beat*=h>.82?.45+.75*step(0.,sin(T*2.6+h*90.)):1.;
return (C+.04*dot(C,1.))*beat*lerp(Day,Dark,Night);""", {"C": c, "P": world(), "T": node("Time"), "Night": dial("Night"), "Day": number("Day", 2.6), "Dark": number("Dark", 6.5)}), MP.MP_EMISSIVE_COLOR)


SNOW = """float3 q=WP*.03; %s
float g=frac(sin(dot(floor(WP*.7),float3(12.9898,78.233,37.719)))*43758.5453);
Rough=lerp(.82,.30,step(.985,g));
return float3(.86,.90,.965)*(.955+.045*n1);""" % LUMPS


def snow():
    """Snow with a little glitter in it."""
    s = code(SNOW, {"WP": world()}, 3, {"Rough": 1})
    prop((s, "return"), MP.MP_BASE_COLOR); prop((s, "Rough"), MP.MP_ROUGHNESS)


def dek():
    """The same, but only there when it has snowed: it grows from patches to a cover."""
    s = code(SNOW, {"WP": world()}, 3, {"Rough": 1})
    prop((s, "return"), MP.MP_BASE_COLOR); prop((s, "Rough"), MP.MP_ROUGHNESS)
    prop(code("float3 q=WP*.035; %s return saturate(Snow*1.5-.08)*1.25-(.5+.3*n1+.2*n2)*.98-.02>0.?1.:0.;" % LUMPS, {"WP": world(), "Snow": frost()}, 1), MP.MP_OPACITY_MASK)


def spoor():
    """A print in the snow: the same snow, blue where it is in its own shade."""
    s = code(SNOW, {"WP": world()}, 3, {"Rough": 1})
    prop(code("return S*C;", {"S": (s, "return"), "C": painted()}), MP.MP_BASE_COLOR); prop((s, "Rough"), MP.MP_ROUGHNESS)


STRIDE = """
// One reindeer. U: which leg (1..4) and how much of its hip it follows; V: how much of its knee. Centimetres, x is ahead.
static const float3 Hip[4]={float3(44,17,86),float3(44,-17,86),float3(-44,17,88),float3(-44,-17,88)};
static const float Knee[4]={47,47,50,50}, Lag[4]={0.,.13,.52,.66};
float leg=floor(UV.x+.001), hip=saturate((UV.x-leg)/.9), kn=saturate(1.-UV.y), turn=T*Rate+Own;
float3 p=P;
if(leg>.5) {
    int i=min(3,int(leg+.5)-1);
    float a=(turn+Lag[i])*6.2831853, front=i<2?1.:-1.;
    float swing=Gait*(.62*sin(a)+.08)*hip, bend=Gait*max(0.,.95*sin(a+1.25*front))*kn*(i<2?-1.:.6);
    float s,c;
    sincos(bend,s,c);
    float2 d=float2(p.x-Hip[i].x,p.z-Knee[i]);
    p.x=Hip[i].x+d.x*c-d.y*s; p.z=Knee[i]+d.x*s+d.y*c;
    sincos(swing,s,c);
    d=float2(p.x-Hip[i].x,p.z-Hip[i].z);
    p.x=Hip[i].x+d.x*c-d.y*s; p.z=Hip[i].z+d.x*s+d.y*c;
}
float w=turn*6.2831853, pitch=Gait*.075*sin(w+.9), head=smoothstep(50.,85.,p.x)*smoothstep(95.,130.,p.z);
float nod=(1.-Gait)*(.09*sin(T*.8+Own*9.)+.05*sin(T*2.1+Own*5.))+Gait*.10*sin(w+2.6);
float s,c; sincos(nod*head,s,c);
float2 h=float2(p.x-55.,p.z-108.); p.x=55.+h.x*c-h.y*s; p.z=108.+h.x*s+h.y*c;
sincos(pitch,s,c); h=float2(p.x,p.z-95.); p.x=h.x*c-h.y*s; p.z=95.+h.x*s+h.y*c;
p.z+=Gait*5.5*sin(w*1.+2.2);
return p-P;"""


def rendier():
    """Fur, harness and bells in one, and its walk: number 0 how hard it runs, 1 its own phase. The step is a fixed rhythm, so nothing jumps."""
    s = code("""float3 q=WP*.05; Rough=.62; return C*lerp(1.,.8,Wet);""", {"C": painted(), "WP": world(), "Wet": dial("Wet")}, 3, {"Rough": 1})
    prop((s, "return"), MP.MP_BASE_COLOR); prop((s, "Rough"), MP.MP_ROUGHNESS)
    to = node("TransformPosition", transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    link(node("WorldPosition", world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), to, "")
    step = code(STRIDE, {"P": to, "UV": node("TextureCoordinate"), "T": node("Time"), "Rate": number("Rate", 1.75), "Gait": number("Gait", 0., 0), "Own": number("Own", 0., 1)})
    back = node("Transform", transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(step, back, "")
    prop(back, MP.MP_WORLD_POSITION_OFFSET)


FOLIAGE = u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE


def flake():
    """A flake in the air. It is laid over the picture after the smoothing (TSR), which would wipe out anything so small that moves.
    That pass has no depth test: the flake looks for itself whether something stands before it."""
    vc = node("VertexColor")
    f = code("""
float2 q=frac(UV*float2(4.,2.))*2.-1.;
float r=length(q)*(1.+.13*cos(6.*atan2(q.y,q.x)));
A=saturate(smoothstep(1.,.28,r)*Fade*saturate((Behind-D)/30.)*saturate((D-22.)/55.));
return VC*1.5;""", {"UV": node("TextureCoordinate", coordinate_index=0), "VC": vc, "Fade": (vc, "A"), "Behind": node("SceneDepth"), "D": node("PixelDepth")}, 3, {"A": 1})
    prop((f, "return"), MP.MP_EMISSIVE_COLOR); prop((f, "A"), MP.MP_OPACITY)


AIR = dict(two_sided=True, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT, translucency_pass=u.MaterialTranslucencyPass.MTP_AFTER_MOTION_BLUR)
SLOTS = {"flake": (flake, AIR), "needle": (needle, dict(two_sided=True, shading_model=FOLIAGE)), "bulb": (bulb, {}), "snow": (snow, {}), "dek": (dek, dict(blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True)), "rendier": (rendier, {}), "spoor": (spoor, {})}
common = "".join(inspect.getsource(f) for f in (node, code, frost, painted, number)) + LUMPS + SNOW + STRIDE
for name, (build, props) in SLOTS.items():
    mark = hashlib.sha1((common + inspect.getsource(build) + repr(sorted((k, str(v)) for k, v in props.items()))).encode()).hexdigest()
    path = DEST + "/MI_" + name
    if book.get(name) == mark and lib.does_asset_exist(path):
        continue
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("MI_" + name, DEST, u.Material, u.MaterialFactoryNew())
    for k, v in props.items():
        mat.set_editor_property(k, v)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    if name not in ("rendier", "flake"):
        mat.set_editor_property("used_with_nanite", True)
    build()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError("KERST_FAILED " + path)
    book[name] = mark
    book_file.write_text(json.dumps(book, indent=1, sort_keys=True))
    u.log("KERST_MATERIAL " + name)
ImportKit.run("Kerst", own=tuple(n for n in SLOTS if n != "flake"), clear=("rendier",))
