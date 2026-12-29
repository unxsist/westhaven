"""Import the models of the railway (Art/Rail, made by Tools/rail/build.py) or the launch centre (Art/Space, made by
Tools/space/build.py) into /Game/Rail or /Game/Space. They wear the materials of the cruise ship (/Game/Ship/MI_Ship_<slot>,
made by ImportShip.py), so ImportShip.py must have run first. Used by ImportRail.py and ImportSpace.py:
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/ImportRail.py -nullrhi -unattended -nop4 -nosplash -stdout
A mesh is imported again when its file changes. Log lines: <KIND>_MESH, <KIND>_READY; anything wrong says <KIND>_FAILED
and raises at the end."""
import hashlib
import json
from pathlib import Path
import unreal as u

RECIPE = "1"


def run(kind, own=(), clear=(), other=None):
    """own: slots with a material of this kit itself, /Game/<kind>/MI_<slot>, instead of the ship's. clear: those you look through.
    other: slots that wear something else than the ship has."""
    tag = kind.upper()
    root = Path(__file__).resolve().parents[1]
    source = root / "Art" / kind
    dest = "/Game/" + kind
    lib = u.EditorAssetLibrary
    assets = u.AssetToolsHelpers.get_asset_tools()
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / kind
    stats = json.loads((source / "stats.json").read_text(encoding="utf8"))
    table = json.loads((root / "Art" / "Ship" / "materials.json").read_text(encoding="utf8"))
    glass = {k for k, v in table.items() if v["kind"] in ("glass", "fall")} | set(clear)
    problems = []
    lib.make_directory(dest)
    content.mkdir(parents=True, exist_ok=True)
    marks_file = content / ("Import%s.json" % kind)
    marks = json.loads(marks_file.read_text()) if marks_file.exists() else {}

    def digest(*parts):
        h = hashlib.sha1()
        for p in parts:
            h.update(p.read_bytes() if isinstance(p, Path) else str(p).encode())
        return h.hexdigest()

    def material(slot):
        return lib.load_asset(dest + "/MI_" + slot if slot in own else (other or {}).get(slot) or "/Game/Ship/MI_Ship_" + slot)

    # The kits stand in instanced rows (FIslandBuilder::KitRow), but the ship's master materials only ever
    # drew single meshes. A cooked game has no shaders for a use nobody declared, and shows its grey grid.
    ed = u.MaterialEditingLibrary
    used = sorted({s for v in stats.values() for s in v["slots"]})

    # Nanite draws nothing you can see through: a mesh that wears such a material (the water of a pool, say) gets the grey default instead.
    # So the material itself is asked, not only the names of the ship's kinds of glass.
    def see_through(m):
        return m is not None and m.get_base_material().get_editor_property("blend_mode") not in (u.BlendMode.BLEND_OPAQUE, u.BlendMode.BLEND_MASKED)
    glass |= {s for s in used if see_through(material(s))}
    for base in sorted({m.get_base_material().get_path_name() for m in map(material, used) if m}):
        parent = lib.load_asset(base)
        if parent.get_editor_property("used_with_instanced_static_meshes"):
            continue
        ed.set_base_material_usage(parent, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        ed.recompile_material(parent)
        lib.save_loaded_asset(parent, False)
        u.log("%s_USAGE %s instanced" % (tag, base))

    def bring(file, opts):
        task = u.AssetImportTask()
        for k, v in dict(filename=str(file), destination_path=dest, automated=True, replace_existing=True, save=False, options=opts).items():
            task.set_editor_property(k, v)
        assets.import_asset_tasks([task])
        done = task.get_editor_property("imported_object_paths")
        return lib.load_asset(done[0]) if done else None

    def import_mesh(file, scale):
        opts = u.FbxImportUI()
        for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False,
                         automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
            opts.set_editor_property(k, v)
        data = opts.get_editor_property("static_mesh_import_data")
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=scale,
                         normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                         vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():
            data.set_editor_property(k, v)
        return bring(file, opts)

    def off(model, want):
        b = model.get_bounding_box()
        got = (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)
        return max(abs(g - 100. * w) for g, w in zip(got, want))

    count = 0
    for name in sorted(stats):
        mesh = "SM_%s%s" % (kind, name)
        file = source / (mesh + ".fbx")
        if not file.exists():
            problems.append("%s is missing" % file)
            continue
        mark = digest(RECIPE, file)
        path = dest + "/" + mesh
        if marks.get(mesh) == mark and lib.does_asset_exist(path):
            if any(s in glass for s in stats[name]["slots"]):                 # brought in by an older importer, with Nanite on
                model = lib.load_asset(path)
                n = model.get_editor_property("nanite_settings")
                if n.get_editor_property("enabled"):
                    n.set_editor_property("enabled", False)
                    model.set_editor_property("nanite_settings", n, u.PropertyAccessChangeNotifyMode.ALWAYS)
                    lib.save_loaded_asset(model, False)
                    u.log("%s_NANITE_OFF %s" % (tag, mesh))
            count += 1
            continue
        if lib.does_asset_exist(path) and not lib.delete_asset(path):
            problems.append("%s: the old mesh could not be removed" % mesh)
            continue
        want = stats[name]["box"]
        model = import_mesh(file, 1.0)
        if not model:
            problems.append("%s did not import" % mesh)
            continue
        if off(model, want) > 2.:
            b = model.get_bounding_box()
            span, real = max(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z), max(want[i + 3] - want[i] for i in range(3)) * 100.
            model = import_mesh(file, real / span)
        miss = off(model, want)
        if miss > 2.:
            problems.append("%s lies %.0f cm from where the plan wants it" % (mesh, miss))
        entries = model.get_editor_property("static_materials")
        slots = [str(e.material_slot_name) for e in entries]
        solid = not any(s in glass for s in slots)
        n = model.get_editor_property("nanite_settings")
        n.set_editor_property("enabled", solid)
        model.set_editor_property("nanite_settings", n, u.PropertyAccessChangeNotifyMode.NEVER)
        kept = u.Array(u.StaticMaterial)
        whole = True
        for e, slot in zip(entries, slots):
            m = material(slot)
            if not m:
                whole = False
                problems.append("%s has a slot %s that the ship does not have" % (mesh, slot))
            else:
                e.set_editor_property("material_interface", m)
            kept.append(e)
        model.set_editor_property("static_materials", kept, u.PropertyAccessChangeNotifyMode.ALWAYS)
        lib.save_loaded_asset(model, False)
        if whole:                                          # with a material missing it is not done: marked all the same it was passed over the next time and stayed grey (28 Dec, 20 models)
            marks[mesh] = mark
        else:
            marks.pop(mesh, None)
        marks_file.write_text(json.dumps(marks, indent=1, sort_keys=True))
        count += 1
        u.log("%s_MESH %s %d slots, %d tris, nanite %d, off by %.1f cm" % (tag, mesh, len(slots), model.get_num_triangles(0), solid, miss))
    for p in problems:
        u.log_error("%s_FAILED %s" % (tag, p))
    if problems:
        raise RuntimeError("%s_FAILED %d problems" % (tag, len(problems)))
    u.log("%s_READY %d" % (tag, count))
