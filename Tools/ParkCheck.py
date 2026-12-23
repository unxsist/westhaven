"""Does every material that the fair wears say what it is used for? A cooked game has no shaders for a use nobody declared
and shows its grey grid; the editor quietly makes them, so no picture taken there tells. Reads only. Prints PARK_CHECK."""
import unreal as u

lib = u.EditorAssetLibrary
bad, seen, solid = [], {}, 0
for path in sorted(lib.list_assets("/Game/Park", False)):
    mesh = lib.load_asset(path)
    if not isinstance(mesh, u.StaticMesh):
        continue
    nanite = mesh.get_editor_property("nanite_settings").get_editor_property("enabled")
    solid += bool(nanite)
    for k, slot in enumerate(mesh.static_materials):
        m = slot.material_interface
        if not m:
            bad.append("%s slot %d has no material" % (mesh.get_name(), k))
            continue
        base = m.get_base_material()
        seen.setdefault(base.get_path_name(), set()).add(m.get_name())
        if not base.get_editor_property("used_with_instanced_static_meshes"):
            bad.append("%s: %s not for instanced meshes" % (mesh.get_name(), base.get_name()))
        clear = m.get_blend_mode() not in (u.BlendMode.BLEND_OPAQUE, u.BlendMode.BLEND_MASKED)
        if nanite and not clear and not base.get_editor_property("used_with_nanite"):
            bad.append("%s: %s not for Nanite" % (mesh.get_name(), base.get_name()))
        if nanite and clear:
            bad.append("%s: %s is see-through in a Nanite mesh" % (mesh.get_name(), m.get_name()))
for base, users in seen.items():
    b = lib.load_asset(base)
    u.log("PARK_CHECK %s nanite %d instanced %d <- %s" % (base, b.get_editor_property("used_with_nanite"), b.get_editor_property("used_with_instanced_static_meshes"), ", ".join(sorted(users))))
for line in sorted(set(bad)):
    u.log("PARK_CHECK BAD " + line)
u.log("PARK_CHECK %d bases, %d Nanite meshes, %d bad" % (len(seen), solid, len(set(bad))))
