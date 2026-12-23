"""Looking at things: a small Cycles studio. Works on the CPU (Linux, small pictures) and on the GPU of the PC."""
import math
import os

import bpy
import numpy as np
from mathutils import Vector


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def mesh(name, V, faces, uv=None, smooth=True, mats=None, mat_index=None):
    """V (n, 3); faces: (m, 3|4) array or (counts, flat indices)."""
    me = bpy.data.meshes.new(name)
    if isinstance(faces, tuple):
        counts, flat = faces
        counts = np.asarray(counts, np.int32)
        flat = np.asarray(flat, np.int32)
    else:
        faces = np.asarray(faces, np.int32)
        counts = np.full(len(faces), faces.shape[1], np.int32)
        flat = faces.ravel()
    me.vertices.add(len(V))
    me.vertices.foreach_set("co", np.asarray(V, np.float32).ravel())
    me.loops.add(len(flat))
    me.loops.foreach_set("vertex_index", flat)
    me.polygons.add(len(counts))
    st = np.concatenate([[0], np.cumsum(counts)[:-1]]).astype(np.int32)
    me.polygons.foreach_set("loop_start", st)
    me.update(calc_edges=True)
    me.polygons.foreach_set("use_smooth", np.full(len(counts), smooth))
    if uv is not None:
        l = me.uv_layers.new(name="uv")
        l.data.foreach_set("uv", np.asarray(uv, np.float32).ravel())
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for m in (mats or []):
        me.materials.append(m)
    if mat_index is not None:
        me.polygons.foreach_set("material_index", np.asarray(mat_index, np.int32))
    return ob


def clay(color=(0.75, 0.55, 0.45), rough=0.55, sss=0.0, name="clay", metallic=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*color, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metallic
    if sss:
        b.inputs["Subsurface Weight"].default_value = sss
        b.inputs["Subsurface Radius"].default_value = (0.02, 0.008, 0.004)
    return m


def vcol_material(attr="col", rough=0.6, name="vcol"):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = attr
    nt.links.new(a.outputs["Color"], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = rough
    return m


def set_vcol(ob, rgb, name="col"):
    """rgb linear (n verts, 3)"""
    a = ob.data.color_attributes.new(name, "FLOAT_COLOR", "POINT")
    rgb = np.asarray(rgb, np.float32)
    a.data.foreach_set("color", np.concatenate([rgb, np.ones((len(rgb), 1), np.float32)], 1).ravel())


def gpu():
    prefs = bpy.context.preferences.addons["cycles"].preferences
    try:
        prefs.compute_device_type = "HIP"
        prefs.get_devices()
        on = False
        for d in prefs.devices:
            d.use = d.type == "HIP" and "RX" in d.name
            on = on or d.use
        return on
    except Exception:  # noqa: BLE001
        return False


def shoot(path, target, dist, az=0.0, el=5.0, lens=85.0, res=(480, 480), samples=24, ortho=None, ground=True, bg=(0.82, 0.87, 0.93), sun=3.0, clamp=True, shadow_catcher=False):
    """az 0 = from the front (the figure looks at -Y), 90 = from its left side (+X)."""
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "GPU" if gpu() else "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = "OPENIMAGEDENOISE"
    except Exception:  # noqa: BLE001
        pass
    sc.cycles.max_bounces = 4
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = "AgX" if False else "Standard"
    sc.view_settings.look = "None"
    if sc.world is None:
        sc.world = bpy.data.worlds.new("w")
    w = sc.world
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (*bg, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 0.65
    for n in ("_key", "_rim", "_cam", "_floor"):
        o = bpy.data.objects.get(n)
        if o:
            bpy.data.objects.remove(o, do_unlink=True)

    def light(name, az_, el_, e, ang, col=(1, 1, 1)):
        L = bpy.data.lights.new(name, "SUN")
        L.energy = e
        L.angle = math.radians(ang)
        L.color = col
        o = bpy.data.objects.new(name, L)
        sc.collection.objects.link(o)
        a, b = math.radians(az_), math.radians(el_)
        d = Vector((math.sin(a) * math.cos(b), -math.cos(a) * math.cos(b), math.sin(b)))
        o.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    light("_key", az - 38, 42, sun, 8, (1.0, 0.96, 0.90))
    light("_rim", az + 150, 35, sun * 0.6, 6, (0.9, 0.95, 1.0))
    if ground:
        me = bpy.data.meshes.new("_floor")
        me.from_pydata([(-50, -50, 0), (50, -50, 0), (50, 50, 0), (-50, 50, 0)], [], [(0, 1, 2, 3)])
        f = bpy.data.objects.new("_floor", me)
        me.materials.append(bpy.data.materials.get("_floor") or clay((0.42, 0.50, 0.46), 0.9, name="_floor"))
        sc.collection.objects.link(f)
    c = bpy.data.cameras.new("_cam")
    c.lens = lens
    if ortho:
        c.type = "ORTHO"
        c.ortho_scale = ortho
    o = bpy.data.objects.new("_cam", c)
    sc.collection.objects.link(o)
    a, b = math.radians(az), math.radians(el)
    d = Vector((math.sin(a) * math.cos(b), -math.cos(a) * math.cos(b), math.sin(b)))
    t = Vector(target)
    o.location = t + d * dist
    o.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    c.clip_start = 0.01
    sc.camera = o
    sc.render.image_settings.file_format = "JPEG" if path.lower().endswith(".jpg") else "PNG"
    sc.render.image_settings.quality = 90
    sc.render.filepath = path
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.render.render(write_still=True)
