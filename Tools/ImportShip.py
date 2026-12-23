"""Import the cruise ship and its terminal (Art/Ship, made by Tools/ship/build.py) into /Game/Ship.
Runs inside the Unreal editor:
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/ImportShip.py -nullrhi -unattended -nop4 -nosplash -stdout
A texture or mesh is imported again when its file changes, the materials when RECIPE or materials.json change.
Needs /Game/Island/MPC_Sky (Surfaces.py): its dial Night lights the windows, the lamps and the names.
Log lines: SHIP_MATERIAL, SHIP_TEXTURE, SHIP_MESH, SHIP_READY; anything wrong says SHIP_FAILED and raises at the end."""
import hashlib
import json
from pathlib import Path
import sys
import unreal as u

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Tools"))
import Sneeuw                                                  # noqa: E402  the snow that lies on it
source = root / "Art" / "Ship"
dest = "/Game/Ship"
assets = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
ed = u.MaterialEditingLibrary
MP = u.MaterialProperty
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Ship"
RECIPE = "1"                     # raise this to build all materials again
TABLE = json.loads((source / "materials.json").read_text(encoding="utf8"))
STATS = json.loads((source / "stats.json").read_text(encoding="utf8"))
GLASS = {k for k, v in TABLE.items() if v["kind"] in ("glass", "fall")}      # Nanite cannot draw these
problems = []

lib.make_directory(dest)
content.mkdir(parents=True, exist_ok=True)
sky = lib.load_asset("/Game/Island/MPC_Sky")
if not sky:
    raise RuntimeError("SHIP_FAILED /Game/Island/MPC_Sky is missing: run GenerateAssets.py first")


def digest(*parts):
    h = hashlib.sha1()
    for p in parts:
        h.update(p.read_bytes() if isinstance(p, Path) else str(p).encode())
    return h.hexdigest()


marks_file = content / "ImportShip.json"
marks = json.loads(marks_file.read_text()) if marks_file.exists() else {}


def fresh(name, mark):
    return marks.get(name) == mark and lib.does_asset_exist(dest + "/" + name)


def keep(name, mark):
    marks[name] = mark
    marks_file.write_text(json.dumps(marks, indent=0, sort_keys=True))


# ---------------------------------------------------------------- textures
def bring(file, options=None):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=dest, automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(k, v)
    if options:
        task.set_editor_property("options", options)
    assets.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    if not paths:
        raise RuntimeError("Unable to import " + str(file))
    return lib.load_asset(paths[0])


def settings(item, **props):
    for k, v in props.items():
        try:
            item.set_editor_property(k, v)
        except Exception as problem:
            u.log_warning("SHIP_SETTING %s %s: %s" % (item.get_name(), k, problem))


def textures():
    files = sorted(f for f in (source / "textures").iterdir() if f.suffix in (".png", ".jpg"))
    for f in files:
        mark = digest(RECIPE, f)
        if fresh(f.stem, mark):
            continue
        item = bring(f)
        kind = f.stem.rsplit("_", 1)[1]
        if kind == "N":
            settings(item, srgb=False, compression_settings=u.TextureCompressionSettings.TC_NORMALMAP)
        elif kind == "M":
            settings(item, srgb=False, compression_settings=u.TextureCompressionSettings.TC_MASKS)
        elif f.stem in ("T_ShipFlora_D", "T_ShipNet_D"):      # leaves and nets stay full in the distance
            settings(item, do_scale_mips_for_alpha_coverage=True, alpha_coverage_thresholds=u.Vector4(0, 0, 0, .4))
        elif f.stem in ("T_ShipCabin_D", "T_ShipSign_D"):
            settings(item, compression_settings=u.TextureCompressionSettings.TC_BC7)
        lib.save_loaded_asset(item, False)
        keep(f.stem, mark)
        u.log("SHIP_TEXTURE " + f.stem)


# --------------------------------------------------------------- materials
class Graph:
    """Small helper around one material."""

    def __init__(self, mat):
        self.mat, self.y = mat, 0

    def node(self, kind, **props):
        item = ed.create_material_expression(self.mat, getattr(u, "MaterialExpression" + kind), -700, self.y)
        self.y += 140
        for k, v in props.items():
            item.set_editor_property(k, v)
        return item

    def wire(self, a, b, slot):
        a, pin = a if isinstance(a, tuple) else (a, "")
        if not ed.connect_material_expressions(a, pin, b, slot):
            raise RuntimeError("input " + slot)

    def out(self, a, prop):
        a, pin = a if isinstance(a, tuple) else (a, "")
        if not ed.connect_material_property(a, pin, prop):
            raise RuntimeError("property " + str(prop))

    def two(self, kind, a, b, **props):
        item = self.node(kind, **props)
        self.wire(a, item, "A")
        self.wire(b, item, "B")
        return item

    def times(self, a, b):
        return self.two("Multiply", a, b)

    def value(self, v):
        return self.node("Constant", r=float(v))

    def number(self, name, v):
        return self.node("ScalarParameter", parameter_name=name, default_value=float(v))

    def mix(self, a, b, t):
        item = self.two("LinearInterpolate", a, b)
        self.wire(t, item, "Alpha")
        return item

    def night(self):
        return self.node("CollectionParameter", collection=sky, parameter_name="Night")

    def picture(self, name, sheet, kind="D", uv=None):
        item = self.node("TextureSampleParameter2D", parameter_name=name, texture=lib.load_asset("%s/T_Ship%s_%s" % (dest, sheet, kind)))
        item.set_editor_property("sampler_type", {"D": u.MaterialSamplerType.SAMPLERTYPE_COLOR, "N": u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                                                  "M": u.MaterialSamplerType.SAMPLERTYPE_MASKS}[kind])
        if uv:
            self.wire(uv, item, "Coordinates" if "Coordinates" in [str(n) for n in ed.get_material_expression_input_names(item)] else "UVs")
        return item

    def snowy(self, kind, a, cap):
        """A colour (WHITE), a roughness (DULL) or a metal (PLAIN) with the snow on it."""
        slot = {"WHITE": "C", "DULL": "R", "PLAIN": "M"}[kind]
        item = self.node("Custom", code=getattr(Sneeuw, kind), output_type=u.CustomMaterialOutputType.CMOT_FLOAT3 if slot == "C" else u.CustomMaterialOutputType.CMOT_FLOAT1)
        pins = []
        for name in (slot, "Cap"):
            p = u.CustomInput()
            p.set_editor_property("input_name", name)
            pins.append(p)
        item.set_editor_property("inputs", pins)
        self.wire(a, item, slot)
        self.wire(cap, item, "Cap")
        return item

    def tint(self):
        """The colour painted on the corners. It is kept as it looks on a screen, so make it linear; the rest of alpha is the glow."""
        c = self.node("VertexColor")
        p = self.node("Power", const_exponent=2.2)
        self.wire((c, ""), p, "Base")
        s = self.node("OneMinus")
        self.wire((c, "A"), s, "")
        return p, s


def solid(g, spec):
    d, n, m = g.picture("Map", "Paint"), g.picture("Bump", "Paint", "N"), g.picture("Packed", "Paint", "M")
    c, glow = g.tint()
    cap = Sneeuw.cap(g.node, g.wire, sky)
    g.out(g.snowy("WHITE", g.times((d, "RGB"), c), cap), MP.MP_BASE_COLOR)
    g.out((n, "RGB"), MP.MP_NORMAL)
    g.out((m, "R"), MP.MP_AMBIENT_OCCLUSION)
    g.out(g.snowy("DULL", g.times((m, "G"), g.number("Rough", 1)), cap), MP.MP_ROUGHNESS)
    g.out(g.snowy("PLAIN", g.number("Metal", 0), cap), MP.MP_METALLIC)
    g.out(g.times(g.times(c, glow), g.times(g.night(), g.number("Glow", 0))), MP.MP_EMISSIVE_COLOR)


def leaf(g, spec):
    c, glow = g.tint()
    g.out(g.snowy("WHITE", c, Sneeuw.cap(g.node, g.wire, sky)), MP.MP_BASE_COLOR)
    g.out(g.value(.5), MP.MP_ROUGHNESS)
    g.out(g.times(c, g.value(.6)), MP.MP_SUBSURFACE_COLOR)


def flora(g, spec):
    d, n, m = g.picture("Map", "Flora"), g.picture("Bump", "Flora", "N"), g.picture("Packed", "Flora", "M")
    c, glow = g.tint()
    b = g.times((d, "RGB"), c)
    g.out(g.snowy("WHITE", b, Sneeuw.cap(g.node, g.wire, sky)), MP.MP_BASE_COLOR)
    g.out((n, "RGB"), MP.MP_NORMAL)
    g.out((m, "G"), MP.MP_ROUGHNESS)
    g.out(g.times(b, g.value(.7)), MP.MP_SUBSURFACE_COLOR)
    g.out((d, "A"), MP.MP_OPACITY_MASK)


def light(g, spec):
    c, glow = g.tint()
    g.out(c, MP.MP_BASE_COLOR)
    g.out(g.times(c, g.mix(g.number("Day", 1), g.number("Dark", 5), g.night())), MP.MP_EMISSIVE_COLOR)


def window(g, spec):
    d = g.picture("Map", "Cabin")
    c, glow = g.tint()
    shade = g.node("VectorParameter", parameter_name="Shade", default_value=u.LinearColor(.16, .2, .22, 1))
    g.out(g.times((d, "RGB"), shade), MP.MP_BASE_COLOR)
    g.out(g.value(.07), MP.MP_ROUGHNESS)
    g.out(g.value(1), MP.MP_SPECULAR)
    g.out(g.times(g.times((d, "RGB"), c), g.times(glow, g.times(g.night(), g.number("Power", 2)))), MP.MP_EMISSIVE_COLOR)


def picture(g, spec):
    d = g.picture("Map", "Sign")
    c, glow = g.tint()
    b = g.times((d, "RGB"), c)
    g.out(b, MP.MP_BASE_COLOR)
    g.out(g.value(.35), MP.MP_ROUGHNESS)
    g.out(g.times(b, g.mix(g.number("Day", 1), g.number("Dark", 2), g.night())), MP.MP_EMISSIVE_COLOR)


def mirror(g, spec):
    c, glow = g.tint()
    g.out(c, MP.MP_BASE_COLOR)
    g.out(g.value(.05), MP.MP_ROUGHNESS)
    g.out(g.value(1), MP.MP_SPECULAR)
    g.out(g.times(g.times(c, glow), g.times(g.night(), g.value(2))), MP.MP_EMISSIVE_COLOR)


def glass(g, spec):
    # One thin pane: look through it head-on, see the sky in it along its length. From both sides the same.
    c, glow = g.tint()
    g.out(g.times(c, g.value(.25)), MP.MP_BASE_COLOR)
    g.out(g.value(.04), MP.MP_ROUGHNESS)
    g.out(g.value(1), MP.MP_SPECULAR)
    f = g.node("Fresnel", exponent=4.0, base_reflect_fraction=.0)
    g.out(g.mix(g.number("Opacity", .16), g.value(.72), f), MP.MP_OPACITY)


def net(g, spec):
    d = g.picture("Map", "Net")
    c, glow = g.tint()
    g.out(c, MP.MP_BASE_COLOR)
    g.out(g.value(.8), MP.MP_ROUGHNESS)
    g.out((d, "A"), MP.MP_OPACITY_MASK)


def fall(g, spec):
    # The water runs down: two layers of streaks at their own speed.
    def layer(tile, speed):
        uv = g.node("TextureCoordinate", u_tiling=tile, v_tiling=tile)
        p = g.node("Panner", speed_x=0.0, speed_y=-speed)
        g.wire(uv, p, "Coordinate")
        return p
    a, b = g.picture("Map", "Fall", uv=layer(1.0, .55)), g.picture("Map2", "Fall", uv=layer(1.7, .8))
    s = g.two("Add", (a, "R"), (b, "R"))
    full = g.node("Constant3Vector", constant=u.LinearColor(.80, .92, 1, 1))
    g.out(full, MP.MP_BASE_COLOR)
    g.out(g.value(.25), MP.MP_ROUGHNESS)
    g.out(g.times(full, g.mix(g.value(.04), g.value(.10), g.night())), MP.MP_EMISSIVE_COLOR)
    k = g.node("Clamp")
    g.wire(g.times(s, g.value(.62)), k, "")
    g.out(k, MP.MP_OPACITY)


MASKED, SEEN = u.BlendMode.BLEND_MASKED, u.BlendMode.BLEND_TRANSLUCENT
def guest(g, spec):
    """Passengers at the rail (Tools/ship/guests.py says which corner is what). The game gives each: the way to its right (custom 0,1), a number (2)
    and where it stands on the ship in metres (3,4,5); and it turns the dials: Him, where he is, Joy when the horn sounds."""
    def custom(i, v):
        return g.node("PerInstanceCustomData", data_index=i, const_default_value=v)

    def code(text, inputs):
        item = g.node("Custom", code=text, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for name in inputs:
            p = u.CustomInput()
            p.set_editor_property("input_name", name)
            pins.append(p)
        item.set_editor_property("inputs", pins)
        for name, a in inputs.items():
            g.wire(a, item, name)
        return item
    c, uv, seed = g.node("VertexColor"), g.node("TextureCoordinate"), custom(2, .37)
    turnc, turns = g.number("TurnC", 1.), g.number("TurnS", 0.)          # the way the ship lies while she sails
    him = g.node("VectorParameter", parameter_name="Him", default_value=u.LinearColor(9999., 9999., 0., 0.))
    g.out(code("""
float d=length(float3(At.x-Him.x,At.y-Him.y,(AtZ-Him.z)*.6));
float near=saturate((Reach-d)/(Reach*.35))*step(.12,frac(Seed*7.3));
float own=smoothstep(.80,.97,sin(T*.27+Seed*61.));
float joy=Joy*smoothstep(0.,.25,Joy-.7*frac(Seed*3.7)*(1.-Joy));
float e=saturate(max(max(near,joy),own));
float both=step(.62,frac(Seed*11.7)+.5*joy), right=step(.5,frac(Seed*23.1));
float mine=lerp(abs(UV.y-right)<.5?1.:0.,1.,both);
float up=smoothstep(.05,.75,e)*mine;
float3 R=float3(Cx.x,Sx.x,0.), F=float3(Sx.x,-Cx.x,0.), Z=float3(0.,0.,1.);
float side=UV.y*2.-1.;
float sway=sin(T*(6.3+2.6*frac(Seed*2.9))+Seed*20.+UV.y*1.3);
float th=.34+.42*sway;
float3 rest=(R*side*-.035+F*.32-Z*.27)*100.;
float3 high=(R*side*sin(th)*.62+F*.10+Z*cos(th)*.62)*100.;
float3 o=C.b*saturate(UV.x)*up*(high-rest);
o+=R*C.g*C.g*sin(T*(.9+.6*frac(Seed*9.))+Seed*40.)*(1.1+2.4*e);
o+=F*C.g*C.g*3.*sin(T*.53+Seed*17.);
o+=Z*max(joy,near*step(.6,frac(Seed*5.7)))*abs(sin(T*(5.6+1.3*frac(Seed*5.1))+Seed*6.28))*11.;
return o;""", {"C": c, "UV": uv, "Cx": code("return float3(A*C-B*S,0.,0.);", dict(A=custom(0, 1.), B=custom(1, 0.), C=turnc, S=turns)), "Sx": code("return float3(A*S+B*C,0.,0.);", dict(A=custom(0, 1.), B=custom(1, 0.), C=turnc, S=turns)), "Seed": seed, "At": code("return float3(X,Y,0.);", {"X": custom(3, 0.), "Y": custom(4, 0.)}), "AtZ": custom(5, 0.),
               "T": g.node("Time"), "Him": him, "Joy": g.number("Joy", 0.), "Reach": g.number("Reach", 85.)}), MP.MP_WORLD_POSITION_OFFSET)
    skin = code("""
static const float3 Skin[5]={float3(.78,.50,.36),float3(.62,.36,.23),float3(.86,.60,.46),float3(.30,.15,.08),float3(.45,.25,.14)};
static const float3 Hair[6]={float3(.03,.018,.010),float3(.13,.058,.020),float3(.52,.32,.11),float3(.30,.12,.035),float3(.02,.02,.022),float3(.42,.40,.38)};
static const float3 Gay[8]={float3(.80,.05,.04),float3(.92,.42,.03),float3(.95,.68,.05),float3(.10,.48,.14),float3(.03,.44,.46),float3(.05,.24,.68),float3(.48,.12,.52),float3(.86,.24,.40)};
float part=C.r, h=frac(Seed*17.3), h2=frac(Seed*31.7), h3=frac(Seed*53.9);
if(part>.97) return float3(.72,.73,.72);
if(part>.85) return float3(.02,.018,.016);
if(part>.7) return h3<.4?float3(.86,.72,.44):Gay[int(h3*7.99)];
if(part>.55) return h2<.35?float3(.05,.09,.20):h2<.6?float3(.62,.55,.40):h2<.75?float3(.72,.73,.72):Gay[int(h2*7.99)];
if(part>.45) return lerp(Gay[int(h*7.99)],float3(.78,.79,.78),step(.5,frac(UV.y*11.)));
if(part>.3) return h2<.2?float3(.78,.79,.78):Gay[int(h*7.99)];
if(part>.1) return Hair[int(h3*5.99)];
return Skin[int(h*4.99)];""", {"C": c, "UV": uv, "Seed": seed})
    g.out(skin, MP.MP_BASE_COLOR)
    g.out(g.value(.8), MP.MP_ROUGHNESS)
    g.out(g.times(skin, g.mix(g.value(.10), g.value(.06), g.night())), MP.MP_EMISSIVE_COLOR)


try:
    PANE = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    PANE = u.TranslucencyLightingMode.TLM_SURFACE
FOLIAGE = u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE
MASTERS = {
    "solid": ("M_ShipSolid", solid, {}),
    "clear": ("M_ShipGloss", solid, dict(shading_model=u.MaterialShadingModel.MSM_CLEAR_COAT)),
    "guest": ("M_ShipGast", guest, dict(max_world_position_offset_displacement=150.)),
    "leaf": ("M_ShipLeaf", leaf, dict(shading_model=FOLIAGE, two_sided=True)),
    "flora": ("M_ShipFlora", flora, dict(shading_model=FOLIAGE, two_sided=True, blend_mode=MASKED)),
    "light": ("M_ShipLight", light, {}),
    "window": ("M_ShipWindow", window, {}),
    "picture": ("M_ShipPicture", picture, {}),
    "mirror": ("M_ShipMirror", mirror, {}),
    "glass": ("M_ShipGlass", glass, dict(blend_mode=SEEN, translucency_lighting_mode=PANE, two_sided=True)),
    "net": ("M_ShipNet", net, dict(blend_mode=MASKED, two_sided=True)),
    "fall": ("M_ShipFall", fall, dict(blend_mode=SEEN, translucency_lighting_mode=PANE, two_sided=True)),
}


def master(kind):
    name, build, props = MASTERS[kind]
    mark = digest(RECIPE, name, Sneeuw.CAP if kind in ("solid", "leaf", "flora") else "rows" if kind == "guest" else "")
    if fresh(name, mark):
        return lib.load_asset(dest + "/" + name)
    path = dest + "/" + name
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = assets.create_asset(name, dest, u.Material, u.MaterialFactoryNew())
    for k, v in props.items():
        mat.set_editor_property(k, v)
    if props.get("blend_mode") != SEEN:
        mat.set_editor_property("used_with_nanite", True)
    if kind == "guest":                                        # they stand in rows: without this they are grey
        ed.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    build(Graph(mat), None)
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError(path)
    keep(name, mark)
    u.log("SHIP_MATERIAL " + name)
    return mat


def materials():
    made = {}
    for slot, spec in TABLE.items():
        kind = spec["kind"]
        if kind == "water":                                    # only in the renders
            continue
        parent = master("clear" if spec.get("clear") else kind)
        name = "MI_Ship_" + slot
        path = dest + "/" + name
        item = lib.load_asset(path) if lib.does_asset_exist(path) else \
            assets.create_asset(name, dest, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        made[slot] = item
        mark = digest(RECIPE, json.dumps(spec, sort_keys=True))
        if marks.get(name) == mark:
            continue
        ed.set_material_instance_parent(item, parent)
        scalars, maps = {}, {}
        if kind == "solid":
            scalars = dict(Rough=spec.get("rough", 1.0), Metal=spec.get("metal", 0.0), Glow=spec.get("glow", 0.0))
            maps = dict(Map=spec["tex"] + "_D", Bump=spec["tex"] + "_N", Packed=spec["tex"] + "_M")
        elif kind in ("light", "picture"):
            scalars = dict(Day=spec["day"], Dark=spec["dark"])
        elif kind == "window":
            scalars = dict(Power=spec["power"])
            lift = spec.get("lift", .30)
            ed.set_material_instance_vector_parameter_value(item, "Shade", u.LinearColor(*[c * lift for c in spec.get("tint", (.55, .66, .75))], 1))
        elif kind == "glass":
            scalars = dict(Opacity=spec["opacity"])
        if kind in ("picture", "window"):
            maps = dict(Map=spec["tex"] + "_D")
        for k, v in scalars.items():
            ed.set_material_instance_scalar_parameter_value(item, k, float(v))
        for k, v in maps.items():
            ed.set_material_instance_texture_parameter_value(item, k, lib.load_asset("%s/T_Ship%s" % (dest, v)))
        ed.update_material_instance(item)
        lib.save_loaded_asset(item, False)
        keep(name, mark)
    return made


# ------------------------------------------------------------------ meshes
def import_mesh(file, scale):
    opts = u.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, automated_import_should_detect_type=False,
                     mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        opts.set_editor_property(k, v)
    data = opts.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=scale,
                     normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                     vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():
        data.set_editor_property(k, v)
    return bring(file, opts)


def off(model, want):
    """Largest difference in centimetres between the box of the model and that of the plan (metres, the game's own axes)."""
    b = model.get_bounding_box()
    got = (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)
    return max(abs(g - 100. * w) for g, w in zip(got, want))


def meshes(made):
    count = nanite = 0
    for name in sorted(STATS):
        mesh = "SM_Ship" + name
        file = source / (mesh + ".fbx")
        if not file.exists():
            problems.append("%s is missing" % file)
            continue
        mark = digest(RECIPE, STATS[name].get("digest") or file, file.stat().st_size if STATS[name].get("digest") else "")
        path = dest + "/" + mesh
        stale = False
        if lib.does_asset_exist(path):
            have = {str(e.material_slot_name) for e in lib.load_asset(path).get_editor_property("static_materials")}
            stale = have != set(STATS[name]["slots"])
        if fresh(mesh, mark) and not stale:
            count += 1
            continue
        if stale:
            # importing over it would keep the slots the model no longer has (a stale glass slot even costs Nanite): start clean.
            # The game finds its meshes by path, so a new asset at the same path is all it needs.
            if not lib.delete_asset(path):
                problems.append("%s: the old mesh with other slots could not be removed" % mesh)
                continue
            u.log("SHIP_FRESH %s: slots changed" % mesh)
        want = STATS[name]["box"]
        model = import_mesh(file, 1.0)
        if off(model, want) > 2.:                              # the exporter's units can differ: correct the scale once
            b = model.get_bounding_box()
            span, real = max(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z), max(want[i + 3] - want[i] for i in range(3)) * 100.
            model = import_mesh(file, real / span)
        miss = off(model, want)
        if miss > 2.:
            problems.append("%s lies %.0f cm from where the plan wants it" % (mesh, miss))
        # every change that is told to the editor builds the mesh again: say it once, at the end
        quiet, loud = u.PropertyAccessChangeNotifyMode.NEVER, u.PropertyAccessChangeNotifyMode.ALWAYS
        entries = model.get_editor_property("static_materials")
        slots = [str(e.material_slot_name) for e in entries]
        for i, slot in enumerate(slots):
            if slot not in made:
                problems.append("%s has an unknown slot %s" % (mesh, slot))
        solid_ = not any(s in GLASS for s in slots)
        n = model.get_editor_property("nanite_settings")
        n.set_editor_property("enabled", solid_)
        if solid_:
            for k, v in (("fallback_target", getattr(u.NaniteFallbackTarget, "PERCENT_TRIANGLES", None)), ("fallback_percent_triangles", .12 if STATS[name]["tris"] > 20000 else .5)):
                if v is not None:
                    settings(n, **{k: v})
        model.set_editor_property("nanite_settings", n, quiet)
        kept = u.Array(u.StaticMaterial)
        for e, slot in zip(entries, slots):
            if slot in made:
                e.set_editor_property("material_interface", made[slot])
            kept.append(e)
        model.set_editor_property("static_materials", kept, loud)
        body = model.get_editor_property("body_setup")
        if body:                                               # the plan has the collision, not the model
            settings(body, collision_trace_flag=u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        lib.save_loaded_asset(model, False)
        keep(mesh, mark)
        count += 1
        nanite += solid_
        u.log("SHIP_MESH %s %d slots, %d tris, nanite %d, off by %.1f cm" % (mesh, len(slots), model.get_num_triangles(0), model.get_num_nanite_triangles() if solid_ else 0, miss))
    return count


textures()
count = meshes(materials())
for p in problems:
    u.log_error("SHIP_FAILED " + p)
if problems:
    raise RuntimeError("SHIP_FAILED %d problems" % len(problems))
u.log("SHIP_READY %d" % count)
