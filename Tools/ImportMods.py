"""Import the converted mod vehicles (Art/Mods/<Id>) into /Game/Island/Mods with real materials.
Runs inside the Unreal editor, from GenerateAssets.py. A vehicle is imported again when its
manifest or files change."""
import hashlib, json, re
from pathlib import Path
import sys
import unreal as u

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Tools"))
import Sneeuw                                                  # noqa: E402  the snow that lies on it
source = root / "Art" / "Mods"
dest = "/Game/Island/Mods"
assets = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
ed = u.MaterialEditingLibrary
MP = u.MaterialProperty
lib.make_directory(dest)
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Island" / "Mods"
# Raise this to rebuild the shared materials and every vehicle.
RECIPE = "8"
# Raise this one to rebuild only the shared materials, in place: the vehicles keep what they have.
LOOK = "6"
# Models that are too big for the island at their true size. GenerateMods.py reads the same file.
SCALES = json.loads(next(f for f in (root / "Art" / "Mods" / "ModScales.json", root / "Tools" / "ModScales.json") if f.exists()).read_text(encoding="utf8"))


def node(mat, kind, y=0, **props):
    item = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -520, y)
    for key, value in props.items():
        item.set_editor_property(key, value)
    return item


def wire(a, b, slot, pin=""):
    if not ed.connect_material_expressions(a, pin, b, slot):
        raise RuntimeError("input " + slot)


def out(a, prop, pin=""):
    if not ed.connect_material_property(a, pin, prop):
        raise RuntimeError("property " + str(prop))


def colour(mat, name, r, g, b, y=0):
    return node(mat, "VectorParameter", y, parameter_name=name, default_value=u.LinearColor(r, g, b, 1))


def number(mat, name, value, y=0):
    return node(mat, "ScalarParameter", y, parameter_name=name, default_value=value)


def picture(mat, name, y=0, bump=False):
    item = node(mat, "TextureSampleParameter2D", y, parameter_name=name)
    if bump:
        item.set_editor_property("texture", u.load_asset("/Engine/EngineMaterials/DefaultNormal"))
        item.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    return item


def times(mat, a, b, y=0, pin_a="", pin_b=""):
    item = node(mat, "Multiply", y)
    wire(a, item, "A", pin_a)
    wire(b, item, "B", pin_b)
    return item


def nanite(mat, name):
    """Nanite meshes fall back to the grey default material unless their material says it may be used there."""
    if mat.get_editor_property("blend_mode") == u.BlendMode.BLEND_TRANSLUCENT or mat.get_editor_property("used_with_nanite"):
        return False
    mat.set_editor_property("used_with_nanite", True)
    u.log("MOD_MATERIAL_NANITE " + name)
    return True


def master(name, build, **settings):
    path = dest + "/" + name
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        if not fresh_look:
            ed.delete_all_material_expressions(mat)
            build(mat)
            ed.recompile_material(mat)
            if not lib.save_loaded_asset(mat, False):
                raise RuntimeError(path)
            u.log("MOD_MATERIAL_AGAIN " + name)
        elif nanite(mat, name):
            ed.recompile_material(mat)
            if not lib.save_loaded_asset(mat, False):
                raise RuntimeError(path)
        return mat
    mat = assets.create_asset(name, dest, u.Material, u.MaterialFactoryNew())
    for key, value in settings.items():
        mat.set_editor_property(key, value)
    nanite(mat, name)
    build(mat)
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat):
        raise RuntimeError(path)
    u.log("MOD_MATERIAL " + name)
    return mat


SKY = lib.load_asset("/Game/Island/MPC_Sky")
WIDTH = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 3: u.CustomMaterialOutputType.CMOT_FLOAT3, 4: u.CustomMaterialOutputType.CMOT_FLOAT4}
# What a ride tells its own materials, one number per place (IslandShine.h uses the same order).
SIGNALS = ("Head", "Brake", "Tail", "Reverse", "Left", "Right", "Dirt", "Vrij")


def signal(mat, name, y=0):
    """A number that belongs to one car and not to the material: no material of its own needed for a lamp."""
    item = number(mat, name, 0., y)
    item.set_editor_property("use_custom_primitive_data", True)
    item.set_editor_property("primitive_data_index", SIGNALS.index(name))
    return item


def dial(mat, name, y=0):
    return node(mat, "CollectionParameter", y, collection=SKY, parameter_name=name)


def code(mat, text, inputs, width=3, y=0):
    """Shader code. inputs: {name: node or (node, pin)}"""
    item = node(mat, "Custom", y, code=text, output_type=WIDTH[width])
    entries = []
    for name in inputs:
        entry = u.CustomInput()
        entry.set_editor_property("input_name", name)
        entries.append(entry)
    item.set_editor_property("inputs", entries)
    for name, value in inputs.items():
        a, pin = value if isinstance(value, tuple) else (value, "")
        wire(a, item, name, pin)
    return item


def local(mat, y=0):
    """Where on the car: centimetres ahead, right and up, whatever way it is facing."""
    item = node(mat, "TransformPosition", y)
    item.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    item.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    wire(node(mat, "WorldPosition", y + 80), item, "")
    return item


# Dust and mud creep up from the sills and gather behind the wheels, in patches and not as an even veil.
GRIME = """float3 q=P*.045; float n=sin(q.x*1.7+2.1*sin(q.z*1.3))*sin(q.y*1.9+1.7*sin(q.x*.8))*.5+.5;
float low=saturate(1.-(P.z-12.)/62.);
return saturate(Dirt*(low*low*1.25+.16)*(.45+.85*n));"""


def grime(mat, y=0):
    return code(mat, GRIME, {"P": local(mat, y), "Dirt": signal(mat, "Dirt", y + 160)}, 1, y)


def muddy(mat, base, pin, y=0):
    """The colour with the dirt on it, and the dirt itself."""
    dirt = grime(mat, y)
    return code(mat, "return lerp(C,float3(.115,.082,.052),Dirt*.86);", {"C": (base, pin), "Dirt": dirt}, 3, y + 200), dirt


# Rain on the car: drops that swell, stand still for a while and are gone, on what faces the sky; on the sides they are drawn out downwards. A drop is a ball
# in a grid through the car, so nothing has to be mapped. Up: which way is up for the car. It gives how far the surface leans, and w: how much drop there is.
DROPS = """float near=saturate((1500.-Depth)/700.)*saturate(Wet*1.35-.12); float4 o=0.;
if(near>.01) { [unroll] for(int k=0;k<2;k++) {
    float size=k?1.7:3.4; float3 q=P*float3(1.,1.,lerp(.42,1.,saturate(abs(Up)*1.4-.2)))/size+k*17.3, c=floor(q);
    float3 h=frac(sin(float3(dot(c,float3(12.9898,78.233,37.719)),dot(c,float3(39.346,11.135,83.155)),dot(c,float3(73.156,52.235,9.151))))*43758.5453);
    float age=frac(View.GameTime*(.10+.13*h.x)+h.y), big=(.17+.17*h.z)*lerp(1.,smoothstep(0.,.35,age)*smoothstep(1.,.86,age),saturate(Rain*2.))*step(.38,h.x);
    float3 off=q-c-(.36+.28*h.yzx); float r=length(off)/max(big*lerp(.55,1.,near),1e-3);
    float dome=saturate(1.-r); if(dome>0.) { o.xyz+=off/max(big,1e-3)*saturate(dome*5.)*(k?.55:.85); o.w=max(o.w,saturate(dome*4.)); }
} }
return o*near;"""


def drops(mat, y=0):
    """(node: xyz how the wet surface leans in the world, w how much water)."""
    mat.set_editor_property("tangent_space_normal", False)
    up = node(mat, "Transform", y)
    up.set_editor_property("transform_source_type", u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
    up.set_editor_property("transform_type", u.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    wire(node(mat, "VertexNormalWS", y + 60), up, "")
    high = node(mat, "ComponentMask", y + 120, r=False, g=False, b=True, a=False)
    wire(up, high, "")
    ball = code(mat, DROPS, {"P": local(mat, y + 200), "Up": high, "Wet": dial(mat, "Wet", y + 300), "Rain": dial(mat, "Rain", y + 360), "Depth": node(mat, "PixelDepth", y + 420)}, 4, y)
    lean = node(mat, "ComponentMask", y + 480, r=True, g=True, b=True, a=False)
    wire(ball, lean, "")
    much = node(mat, "ComponentMask", y + 540, r=False, g=False, b=False, a=True)
    wire(ball, much, "")
    world = node(mat, "Transform", y + 600)
    world.set_editor_property("transform_source_type", u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    world.set_editor_property("transform_type", u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    wire(lean, world, "")
    return code(mat, "return normalize(N+L*.8);", {"N": node(mat, "VertexNormalWS", y + 660), "L": world}, 3, y + 660), much


def lacquer(mat, mapped):
    # Metallic paint under a clear coat. The garage changes Tint. The flakes twinkle, the colour deepens at the edges.
    # The two inputs of the coat are hidden from scripts, except on the node that gathers all of them.
    mat.set_editor_property("use_material_attributes", True)
    whole = node(mat, "MakeMaterialAttributes", 3700)
    # In the garage a new colour sweeps over the car from nose to tail (Sweep, in centimetres) behind a line of light.
    where, sweep = local(mat, 4000), number(mat, "Sweep", -1.e6, 4200)
    tint = code(mat, "return lerp(From,New,smoothstep(-5.,5.,P.x-Sweep));",
                {"New": colour(mat, "Tint", .8, .1, .05), "From": colour(mat, "From", .8, .1, .05, 4100), "P": where, "Sweep": sweep}, 3, 4000)
    # Racing stripes over the middle: two broad ones with a thin line of paint between them.
    tint = code(mat, "float y=abs(P.y); return lerp(C,Band,Stripe*smoothstep(1.8,2.3,y)*(1.-smoothstep(15.,15.5,y)));",
                {"C": tint, "Band": colour(mat, "Band", 1., .55, .005, 4600), "P": where, "Stripe": number(mat, "Stripe", 0., 4700)}, 3, 4600)
    wire(code(mat, "float d=(P.x-Sweep)/9.; return (New*2.+float3(1.,.95,.8))*6.*exp(-d*d);",
              {"New": colour(mat, "Tint", .8, .1, .05), "P": where, "Sweep": sweep}, 3, 4400), whole, "EmissiveColor")
    base = tint
    if mapped:
        # Mask: the alpha of the picture says what takes the chosen colour and what stays as it was painted.
        image = picture(mat, "Map", 900)
        base = code(mat, "return C*lerp(1.,T,lerp(1.,A,Mask));", {"C": (image, "RGB"), "A": (image, "A"), "T": tint, "Mask": number(mat, "Mask", 0., 1000)}, 3, 1100)
    face = node(mat, "Fresnel", 1300)
    face.set_editor_property("exponent", 2.2)
    flop = code(mat, "return C*lerp(1.08,.56,saturate(F));", {"C": base, "F": face}, 3, 1400)
    paint, dirt = muddy(mat, flop, "", 1700)
    # Snow lies on it (Sneeuw.py) until it is driven clean: the signal Vrij.
    cap = Sneeuw.cap(lambda kind, **props: node(mat, kind, 5200, **props), wire, SKY, None)
    wire(code(mat, Sneeuw.WHITE, {"C": paint, "Cap": cap}, 3, 1650), whole, "BaseColor")
    # Flakes of a millimetre or two, gone before they could shimmer in the distance.
    flakes = code(mat, """float3 c=floor(P*5.); float h=frac(sin(dot(c,float3(12.9898,78.233,37.719)))*43758.5453);
return smoothstep(.80,1.,h)*saturate(1.-D/900.);""", {"P": local(mat, 2300), "D": node(mat, "PixelDepth", 2500)}, 1, 2300)
    wire(code(mat, "return saturate(M+K*.45)*(1.-.9*Dirt)*(1.-Cap);", {"M": number(mat, "Metal", .42, 200), "K": flakes, "Dirt": dirt, "Cap": cap}, 1, 2700), whole, "Metallic")
    wire(code(mat, "return lerp(lerp(max(.16,R-K*.16),.82,Dirt),.72,Cap);", {"R": number(mat, "Rough", .36, 400), "K": flakes, "Dirt": dirt, "Cap": cap}, 1, 2900), whole, "Roughness")
    # The coat itself: a mirror when it is clean, blind under the mud, beaded in the rain.
    wire(code(mat, "return (1.-.95*Dirt)*(1.-.96*Cap);", {"Dirt": dirt, "Cap": cap}, 1, 3100), whole, "ClearCoat")
    way, water = drops(mat, 5000)
    wire(way, whole, "Normal")
    beads = code(mat, "return lerp(.035+.4*Dirt,.03,W);", {"W": water, "Dirt": dirt}, 1, 3300)
    wire(beads, whole, "ClearCoatRoughness")
    out(whole, MP.MP_MATERIAL_ATTRIBUTES)


def flat(mat):
    paint, dirt = muddy(mat, colour(mat, "Tint", .5, .5, .5), "", 900)
    out(paint, MP.MP_BASE_COLOR)
    out(code(mat, "return M*(1.-.85*Dirt);", {"M": number(mat, "Metal", 0., 200), "Dirt": dirt}, 1, 1300), MP.MP_METALLIC)
    out(code(mat, "return lerp(R,.85,Dirt);", {"R": number(mat, "Rough", .5, 400), "Dirt": dirt}, 1, 1500), MP.MP_ROUGHNESS)


def skin(mat, bump, cut):
    image = picture(mat, "Map")
    paint, dirt = muddy(mat, times(mat, image, colour(mat, "Tint", 1, 1, 1, 200), 100, "RGB"), "", 1300)
    out(paint, MP.MP_BASE_COLOR)
    out(times(mat, image, number(mat, "Glow", 0., 400), 300, "RGB"), MP.MP_EMISSIVE_COLOR)
    out(number(mat, "Metal", 0., 600), MP.MP_METALLIC)
    out(code(mat, "return lerp(R,.85,Dirt);", {"R": number(mat, "Rough", .5, 800), "Dirt": dirt}, 1, 1700), MP.MP_ROUGHNESS)
    if bump:
        out(picture(mat, "Bump", 1000, True), MP.MP_NORMAL, "RGB")
    if cut:
        out(image, MP.MP_OPACITY_MASK, "A")


# A lamp unit is one picture for front and rear. What burns is told by its place and its colour:
# red glass behind is the tail and the brake, orange on a side blinks, white is the headlight or the reverse light.
LAMP = """float hi=max(C.r,max(C.g,C.b)),lo=min(C.r,min(C.g,C.b)); float sat=(hi-lo)/max(hi,.02);
float front=smoothstep(-8.,8.,P.x),side=step(0.,P.y);
float red=step(.42,sat)*step(C.g,C.r*.5)*step(C.b,C.r*.6);
float amber=step(.42,sat)*(1.-red)*step(C.b,C.g*.75)*step(C.g,C.r*1.02);
float white=1.-smoothstep(.22,.5,sat);
float blink=lerp(Left,Right,side);
float3 glow=0.;
glow+=float3(1.,.93,.80)*white*front*(.05+Head)*26.*C*C;
glow+=float3(1.,.95,.88)*white*(1.-front)*Reverse*9.*C;
glow+=float3(1.,.022,.010)*red*(1.-front)*(.03+Tail*1.6+Brake*13.)*(.35+C.r);
glow+=float3(1.,.30,.012)*max(amber,(1.-front)*white*.0)*blink*15.*(.3+C.r);
return glow*Glow;"""


def lamp(mat):
    image = picture(mat, "Map")
    out(image, MP.MP_BASE_COLOR, "RGB")
    names = {"C": (image, "RGB"), "P": local(mat, 300), "Glow": number(mat, "Glow", 1., 500)}
    for k, name in enumerate(("Head", "Brake", "Tail", "Reverse", "Left", "Right")):
        names[name] = signal(mat, name, 700 + 150 * k)
    out(code(mat, LAMP, names, 3, 300), MP.MP_EMISSIVE_COLOR)
    out(number(mat, "Metal", 0., 1700), MP.MP_METALLIC)
    out(number(mat, "Rough", .16, 1900), MP.MP_ROUGHNESS)


def glass(mat):
    out(colour(mat, "Tint", .012, .02, .018), MP.MP_BASE_COLOR)
    out(number(mat, "Rough", .035, 200), MP.MP_ROUGHNESS)
    out(node(mat, "Constant", 400, r=1.), MP.MP_SPECULAR)
    # The glass has two sides, and the engine does not turn a normal in world space round for the back of it: without the sign every pane seen from behind mirrors the sky.
    way, water = drops(mat, 2000)
    out(code(mat, "return N*Side;", {"N": way, "Side": node(mat, "TwoSidedSign", 2900)}, 3, 2800), MP.MP_NORMAL)
    # See the seats and the driver head-on, mirror the sky at a glancing angle. Dust and drops lie on top.
    edge = node(mat, "Fresnel", 600)
    out(code(mat, "return saturate(lerp(Opacity,.94,saturate(F))+.5*Dirt+.22*W);",
             {"W": water, "Opacity": number(mat, "Opacity", .24, 1000), "F": edge, "Dirt": grime(mat, 1300)}, 1, 800), MP.MP_OPACITY)


stamp_file = content / "recipe.txt"
if lib.does_directory_exist(dest) and (not stamp_file.exists() or stamp_file.read_text() != RECIPE):
    lib.delete_directory(dest)
    lib.make_directory(dest)
content.mkdir(parents=True, exist_ok=True)
look_file = content / "look.txt"
fresh_look = (look_file.exists() and look_file.read_text() == LOOK) or "BACK" in globals()

CLEAR = u.MaterialShadingModel.MSM_CLEAR_COAT
MASKED = u.BlendMode.BLEND_MASKED
try:
    LIT_GLASS = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    LIT_GLASS = u.TranslucencyLightingMode.TLM_SURFACE
masters = {
    "paint": master("M_ModPaint", lambda m: lacquer(m, False), shading_model=CLEAR),
    "paintmap": master("M_ModPaintMap", lambda m: lacquer(m, True), shading_model=CLEAR),
    "flat": master("M_ModFlat", flat),
    "skin": master("M_ModSkin", lambda m: skin(m, False, False)),
    "skin_n": master("M_ModSkinN", lambda m: skin(m, True, False)),
    "cut": master("M_ModCut", lambda m: skin(m, False, True), blend_mode=MASKED, two_sided=True),
    "cut_n": master("M_ModCutN", lambda m: skin(m, True, True), blend_mode=MASKED, two_sided=True),
    "lamp": master("M_ModLamp", lamp),
    "glass": master("M_ModGlass", glass, blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
                    translucency_lighting_mode=LIT_GLASS, two_sided=True),
}
stamp_file.write_text(RECIPE)


# Which glowing pictures are lamps, and which are dials and screens inside.
LAMPS = r"light|lamp|lght|lgt|lite|ta5il|tail|brake|indic|signal|focos|fari|clignot|oranje|rouge|acheruit|roodlicht|shader_rear|imp_lights"
DIALS = r"speedo|dial|gauge|int_|_int|interior|screen|dash|radio|display"


RUBBER, RIM = ("#1D1D1F", 0., .74), ("#A3A7AE", 1., .26)


def linear(hexa):
    def channel(v):
        v /= 255.
        return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
    hexa = hexa.lstrip("#")
    return u.LinearColor(*(channel(int(hexa[i:i + 2], 16)) for i in (0, 2, 4)), 1.)


def tidy(name):
    return re.sub(r"[^A-Za-z0-9_]", "_", name)


def bring(folder, file, options=None):
    task = u.AssetImportTask()
    task.set_editor_property("filename", str(file))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if options:
        task.set_editor_property("options", options)
    assets.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    if not paths:
        raise RuntimeError("Unable to import " + str(file))
    return lib.load_asset(paths[0])


def texture(folder, file, bump=False):
    name = "T_" + tidy(file.stem)
    path = folder + "/" + name
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    if file.stem == "black" and file.stat().st_size < 100 and (root / "Art" / "Cabin" / "black.png").exists():
        file = root / "Art" / "Cabin" / "black.png"          # this one had come out white (Tools/ImportCabin.py)
    item = bring(folder, file)
    here = item.get_path_name().split(".")[0]
    if here != path:
        if not lib.rename_asset(here, path):
            raise RuntimeError(path)
        item = lib.load_asset(path)
    if bump:
        item.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        item.set_editor_property("srgb", False)
    # The paint and the striping are sharp from the first moment too.
    item.set_editor_property("never_stream", True)
    lib.save_loaded_asset(item, False)
    return item


def mesh(folder, file, scale=1.):
    opts = u.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", False)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    data = opts.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("normal_import_method", u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    data.set_editor_property("import_uniform_scale", scale)
    return bring(folder, file, opts)


def finish(folder, slot, spec, info, files):
    """One material instance per slot of the converted model."""
    kind = spec.get("kind", "")
    image = spec.get("texture")
    bump = spec.get("normal")
    if image and not (files / image).exists():
        image = None
    if bump and not (files / bump).exists():
        bump = None
    tint = spec.get("color")
    scalars, vectors, maps = {}, {}, {}
    if kind in ("paint", "paint2"):
        parent = masters["paintmap" if image else "paint"]
        vectors["Tint"] = linear(info.get("default_paint2" if kind == "paint2" else "default_paint") or tint or "#C0C0C0")
        if image:
            maps["Map"] = texture(folder, files / image)
            scalars["Mask"] = 1. if spec.get("tint_mask") else 0.
    elif kind == "glass":
        parent = masters["glass"]
        if tint:
            vectors["Tint"] = linear(tint)
        scalars["Opacity"] = float(spec.get("opacity", .24))
    elif image and kind == "emissive" and slot.startswith("Light_") and re.search(LAMPS, slot.lower()) and not re.search(DIALS, slot.lower()):
        parent = masters["lamp"]
        maps["Map"] = texture(folder, files / image)
    elif image:
        cut = kind == "masked" or spec.get("alpha")
        parent = masters[("cut" if cut else "skin") + ("_n" if bump else "")]
        maps["Map"] = texture(folder, files / image)
        if bump:
            maps["Bump"] = texture(folder, files / bump, True)
        if kind == "emissive":
            scalars["Glow"] = 1.1
        scalars["Rough"] = float(spec.get("roughness", .5))
        scalars["Metal"] = float(spec.get("metallic", 0.))
    else:
        parent = masters["flat"]
        look = {"chrome": ("#E6E6EA", 1., .12), "rubber": RUBBER, "rim": RIM,
                "trim": ("#101012", 0., .55), "emissive": ("#FFFFFF", 0., .4)}.get(kind, ("#808080", 0., .5))
        vectors["Tint"] = linear(tint or look[0])
        scalars["Metal"] = float(spec.get("metallic", look[1]))
        scalars["Rough"] = float(spec.get("roughness", look[2]))
    name = "MI_" + tidy(slot)
    path = folder + "/" + name
    item = lib.load_asset(path) if lib.does_asset_exist(path) else \
        assets.create_asset(name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    ed.set_material_instance_parent(item, parent)
    for key, value in vectors.items():
        ed.set_material_instance_vector_parameter_value(item, key, value)
    for key, value in scalars.items():
        ed.set_material_instance_scalar_parameter_value(item, key, value)
    for key, value in maps.items():
        ed.set_material_instance_texture_parameter_value(item, key, value)
    ed.update_material_instance(item)
    lib.save_loaded_asset(item, False)
    return item


def simplify(model):
    """Nanite draws these dense models at whatever detail the distance asks for, shadows included.
    Returns the triangles Nanite holds, or 0 when the mesh stays an ordinary one."""
    if model.get_num_triangles(0) < 2500:
        return 0
    for entry in model.get_editor_property("static_materials"):
        item = entry.get_editor_property("material_interface")
        # Nanite cannot draw see-through surfaces.
        if item and isinstance(item, u.MaterialInstanceConstant) and item.get_editor_property("parent") == masters["glass"]:
            return 0
    try:
        settings = model.get_editor_property("nanite_settings")
        settings.set_editor_property("enabled", True)
        for name, value in (("fallback_target", getattr(u.NaniteFallbackTarget, "PERCENT_TRIANGLES", None)),
                            ("fallback_percent_triangles", .12),
                            # Keep the whole model in memory. Otherwise a car that appears is drawn from the
                            # coarsest clusters until the disk catches up: torn and crumpled for half a second.
                            ("target_minimum_residency_in_kb", 0xFFFFFFFF)):
            try:
                if value is not None:
                    settings.set_editor_property(name, value)
            except Exception as problem:
                u.log_warning("MOD_NANITE %s: %s %s" % (model.get_name(), name, problem))
        model.set_editor_property("nanite_settings", settings)
        return model.get_num_nanite_triangles()
    except Exception as problem:
        u.log_warning("MOD_NANITE %s: %s" % (model.get_name(), problem))
        return 0


def key(name):
    return re.sub(r"[^a-z0-9]", "", re.sub(r"\.\d+$", "", name).lower())


def state(files):
    """What a vehicle is made of, in one line. The same line is in its mark once it has been imported."""
    digest = hashlib.sha1()
    digest.update((RECIPE + str(SCALES.get(files.name, 1.))).encode())
    for item in sorted(files.iterdir()):
        if item.suffix.lower() in (".fbx", ".png", ".json"):
            digest.update(("%s %d %d" % (item.name, item.stat().st_size, int(item.stat().st_mtime))).encode())
    return digest.hexdigest()


def ready(files):
    mark = content / (files.name + ".txt")
    return mark.exists() and mark.read_text() == state(files)


def vehicle(files):
    info = json.loads((files / "manifest.json").read_text(encoding="utf8"))
    ident = info["id"]
    folder = dest + "/" + ident
    if lib.does_directory_exist(folder) and ready(files):
        return
    if lib.does_directory_exist(folder):
        lib.delete_directory(folder)
    lib.make_directory(folder)
    made = {}
    for spec in info.get("materials", []):
        made[key(spec["slot"])] = finish(folder, spec["slot"], spec, info, files)
    scale = size = float(SCALES.get(ident, 1.))
    for file in sorted(files.glob("SM_*.fbx")):
        model = mesh(folder, file, scale)
        if file.stem == "SM_" + ident:
            # The converter works in metres. Correct the import if the exporter's units differ.
            box = model.get_bounding_box()
            got, want = (box.max.x - box.min.x), float(info.get("length", 0.)) * 100. * size
            if want > 0. and got > 0. and abs(got / want - 1.) > .04:
                scale *= want / got
                u.log_warning("MOD_RESCALE %s %.3f" % (ident, scale))
                model = mesh(folder, file, scale)
        slots = model.get_editor_property("static_materials")
        for index, entry in enumerate(slots):
            label = key(str(entry.material_slot_name))
            item = made.get(label)
            if not item:
                # Unlisted slot: fall back on its family.
                for prefix, stand in (("paint2", "paint2"), ("paint", "paint"), ("glass", "glass"), ("rubber", "rubber"),
                                      ("rim", "rim"), ("chrome", "chrome"), ("trim", "trim")):
                    if label.startswith(prefix) and stand in made:
                        item = made[stand]
                        break
            if not item:
                item = finish(folder, str(entry.material_slot_name), {"kind": "trim"}, info, files)
                made[label] = item
                u.log_warning("MOD_SLOT %s %s has no material in the manifest" % (ident, entry.material_slot_name))
            model.set_material(index, item)
        levels = simplify(model)
        lib.save_loaded_asset(model, False)
        box = model.get_bounding_box()
        u.log("MOD_MESH %s %d slots  %.0f x %.0f x %.0f cm  nanite %d" % (model.get_name(), len(slots),
              box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z, levels))
    (content / (ident + ".txt")).write_text(state(files))
    u.log("MOD_READY " + ident)


def brush(files):
    """The rims, the rubber and the plate again, on a vehicle that is there already. For when only those changed."""
    ident = files.name
    folder, mark = dest + "/" + ident, content / (ident + ".txt")
    if not lib.does_directory_exist(folder) or not mark.exists():
        return
    info = json.loads((files / "manifest.json").read_text(encoding="utf8"))
    for spec in info.get("materials", []):
        look = {"rim": RIM, "rubber": RUBBER}.get(spec.get("kind", ""))
        path = folder + "/MI_" + tidy(spec["slot"])
        if not look or spec.get("color") or spec.get("texture") or not lib.does_asset_exist(path):
            continue
        item = lib.load_asset(path)
        ed.set_material_instance_vector_parameter_value(item, "Tint", linear(look[0]))
        ed.set_material_instance_scalar_parameter_value(item, "Metal", look[1])
        ed.set_material_instance_scalar_parameter_value(item, "Rough", look[2])
        ed.update_material_instance(item)
        lib.save_loaded_asset(item, False)
    plate, old = files / "plate.png", folder + "/T_plate"
    if plate.exists() and lib.does_asset_exist(old) and plate.stat().st_mtime > mark.stat().st_mtime:
        task = u.AssetImportTask()
        for key_, value in dict(filename=str(plate), destination_path=folder, destination_name="T_plate", automated=True, replace_existing=True, save=True).items():
            task.set_editor_property(key_, value)
        assets.import_asset_tasks([task])
        item = lib.load_asset(old)
        item.set_editor_property("never_stream", True)
        lib.save_loaded_asset(item, False)
    since = mark.stat().st_mtime
    if not any(f.stat().st_mtime > since for f in files.iterdir() if f.suffix.lower() in (".fbx", ".json")):
        mark.write_text(state(files))
    u.log("MOD_BRUSH " + ident)


count = 0
SKIP = {"F16"}   # see GenerateMods.py
line = [m for m in sorted(source.glob("*/manifest.json")) if m.parent.name not in SKIP]
# A second editor may start at the other end of the line (Tools/ModsBack.py): it stops when the two are about to meet.
back = globals().get("BACK", False)
if back:
    line.reverse()
if not fresh_look:
    for manifest in line:
        brush(manifest.parent)
for index, manifest in enumerate(line):
    if back and any(ready(m.parent) for m in line[index + 1:index + 4]):
        u.log("MODS_MET at " + manifest.parent.name)
        break
    try:
        vehicle(manifest.parent)
        count += 1
    except Exception as problem:
        u.log_error("MOD_FAILED %s: %s" % (manifest.parent.name, problem))
u.log("MODS_READY %d" % count)
if "BACK" not in globals():
    look_file.write_text(LOOK)
