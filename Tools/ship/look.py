"""The materials of the ship. One table for both sides: Blender shows them here, Tools/ImportShip.py makes
the same ones in Unreal from Art/Ship/materials.json."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TEX = ROOT / "Art" / "Ship" / "textures"
NIGHT = 0.0                      # 0 day, 1 night, for the renders

# slot: kind, texture set, roughness factor, metal. Colours come from the model (vertex colours).
TABLE = {
    "paint": dict(kind="solid", tex="Paint"),
    "glowpaint": dict(kind="solid", tex="Paint", glow=3.0),
    "gloss": dict(kind="solid", tex="Paint", rough=.35, glow=1.5, clear=True),
    "plate": dict(kind="solid", tex="Plate"),
    "hull": dict(kind="solid", tex="Hull"),
    "guest": dict(kind="guest"),                                                                 # who stands at the rail
    "wet": dict(kind="solid", tex="Wet"),
    "teak": dict(kind="solid", tex="Teak"),
    "rubber": dict(kind="solid", tex="Rubber"),
    "mosaic": dict(kind="solid", tex="Mosaic"),
    "stone": dict(kind="solid", tex="Stone"),
    "fabric": dict(kind="solid", tex="Fabric"),
    "wood": dict(kind="solid", tex="Wood"),
    "steel": dict(kind="solid", tex="Steel", metal=1.0),
    "turf": dict(kind="solid", tex="Turf"),
    "rock": dict(kind="solid", tex="Rock"),
    "bark": dict(kind="solid", tex="Bark"),
    "paving": dict(kind="solid", tex="Paving"),
    "concrete": dict(kind="solid", tex="Concrete"),
    "asphalt": dict(kind="solid", tex="Asphalt"),
    "leaf": dict(kind="leaf"),
    "flora": dict(kind="flora", tex="Flora"),
    "glow": dict(kind="light", day=1.6, dark=9.0),             # bright after dark; by day it is on as well, for the halls have no windows
    "lamp": dict(kind="light", day=3.0, dark=5.0),             # always on
    "bak": dict(kind="light", day=1.15, dark=1.35),             # the water of the great aquarium, that gives light itself
    "cabin": dict(kind="window", tex="Cabin", power=3.2),      # pictures behind glass, lit at night
    "balcony": dict(kind="window", tex="Cabin", power=1.2, tint=(.62, .78, .86), lift=1.0),      # the glass in front of a balcony
    "shop": dict(kind="picture", tex="Cabin", day=1.0, dark=2.4),    # the same sheet, always lit
    "sign": dict(kind="picture", tex="Sign", day=.35, dark=1.6),
    "screen": dict(kind="picture", tex="Sign", day=2.2, dark=2.2),
    "darkglass": dict(kind="mirror"),                          # opaque tinted panes
    "glass": dict(kind="glass", opacity=.16),
    "domeglass": dict(kind="glass", opacity=.22),
    "tubeglass": dict(kind="glass", opacity=.42),
    "net": dict(kind="net", tex="Net"),
    "fall": dict(kind="fall", tex="Fall"),
    "water": dict(kind="water"),                               # only in the renders, the game has its own water
}


def write():
    (ROOT / "Art" / "Ship" / "materials.json").write_text(json.dumps(TABLE, indent=1))


def gpu():
    import bpy
    prefs = bpy.context.preferences.addons["cycles"].preferences
    on = False
    try:
        prefs.compute_device_type = "HIP"
        prefs.get_devices()
        for d in prefs.devices:
            d.use = d.type == "HIP" and "RX" in d.name
            on = on or d.use
    except Exception:
        pass
    bpy.context.scene.cycles.device = "GPU" if on else "CPU"
    return on


def image(name, data=False):
    import bpy
    for ext in (".jpg", ".png"):
        f = TEX / ("T_Ship%s%s" % (name, ext))
        if f.exists():
            im = bpy.data.images.load(str(f), check_existing=True)
            im.colorspace_settings.name = "Non-Color" if data else "sRGB"
            return im
    return None


def material(slot):
    import bpy
    m = bpy.data.materials.get(slot)
    if m:
        return m
    spec = TABLE[slot]
    kind = spec["kind"]
    m = bpy.data.materials.new(slot)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    new, link = nt.nodes.new, nt.links.new

    def tex(name, data=False):
        t = new("ShaderNodeTexImage")
        t.image = image(name, data)
        return t

    def math(op, a, c, clamp=False):
        n = new("ShaderNodeMath")
        n.operation, n.use_clamp = op, clamp
        for s, v in zip(n.inputs, (a, c)):
            if isinstance(v, (int, float)):
                s.default_value = v
            else:
                link(v, s)
        return n.outputs[0]

    def mul(a, c):
        n = new("ShaderNodeMix")
        n.data_type, n.blend_type = "RGBA", "MULTIPLY"
        n.inputs[0].default_value = 1
        link(a, n.inputs[6])
        link(c, n.inputs[7])
        return n.outputs[2]
    vc = new("ShaderNodeVertexColor")
    vc.layer_name = "col"
    shine = math("SUBTRACT", 1.0, vc.outputs["Alpha"])
    if kind in ("solid", "flora"):
        t = tex(spec["tex"] + "_D")
        link(mul(t.outputs["Color"], vc.outputs["Color"]), b.inputs["Base Color"])
        o = tex(spec["tex"] + "_M", True)
        s = new("ShaderNodeSeparateColor")
        link(o.outputs["Color"], s.inputs[0])
        link(math("MULTIPLY", s.outputs[1], spec.get("rough", 1.0)), b.inputs["Roughness"])
        b.inputs["Metallic"].default_value = spec.get("metal", 0.0)
        n = tex(spec["tex"] + "_N", True)
        sep = new("ShaderNodeSeparateColor")
        link(n.outputs["Color"], sep.inputs[0])
        com = new("ShaderNodeCombineColor")
        link(sep.outputs[0], com.inputs[0])
        link(math("SUBTRACT", 1.0, sep.outputs[1]), com.inputs[1])
        link(sep.outputs[2], com.inputs[2])
        nm = new("ShaderNodeNormalMap")
        link(com.outputs[0], nm.inputs["Color"])
        link(nm.outputs[0], b.inputs["Normal"])
        if spec.get("glow"):
            link(vc.outputs["Color"], b.inputs["Emission Color"])
            link(math("MULTIPLY", shine, NIGHT * spec["glow"]), b.inputs["Emission Strength"])
        if spec.get("clear"):
            b.inputs["Coat Weight"].default_value = .6
        if kind == "flora":
            link(t.outputs["Alpha"], b.inputs["Alpha"])
    elif kind == "leaf":
        link(vc.outputs["Color"], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = .5
    elif kind == "light":
        link(vc.outputs["Color"], b.inputs["Base Color"])
        link(vc.outputs["Color"], b.inputs["Emission Color"])
        b.inputs["Emission Strength"].default_value = spec["day"] + (spec["dark"] - spec["day"]) * NIGHT
    elif kind == "window":
        t = tex(spec["tex"] + "_D")
        n = new("ShaderNodeMix")
        n.data_type, n.blend_type = "RGBA", "MULTIPLY"
        n.inputs[0].default_value = 1
        link(t.outputs["Color"], n.inputs[6])
        n.inputs[7].default_value = (*[c * spec.get('lift', .30) for c in spec.get('tint', (.55, .66, .75))], 1)
        link(n.outputs[2], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = .07
        b.inputs["Specular IOR Level"].default_value = 1.0
        link(mul(t.outputs["Color"], vc.outputs["Color"]), b.inputs["Emission Color"])
        link(math("MULTIPLY", shine, NIGHT * spec["power"]), b.inputs["Emission Strength"])
    elif kind == "picture":
        t = tex(spec["tex"] + "_D")
        c = mul(t.outputs["Color"], vc.outputs["Color"])
        link(c, b.inputs["Base Color"])
        link(c, b.inputs["Emission Color"])
        b.inputs["Roughness"].default_value = .3
        b.inputs["Emission Strength"].default_value = spec["day"] + (spec["dark"] - spec["day"]) * NIGHT
    elif kind == "mirror":
        link(vc.outputs["Color"], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = .05
        b.inputs["Specular IOR Level"].default_value = 1.0
        link(vc.outputs["Color"], b.inputs["Emission Color"])
        link(math("MULTIPLY", shine, NIGHT * 2.0), b.inputs["Emission Strength"])
    elif kind == "glass":
        tr, gl, mx = new("ShaderNodeBsdfTransparent"), new("ShaderNodeBsdfGlossy"), new("ShaderNodeMixShader")
        link(vc.outputs["Color"], tr.inputs[0])
        gl.inputs["Roughness"].default_value = .03
        fr = new("ShaderNodeLayerWeight")               # one thin pane, the same from both sides
        link(math("ADD", math("MULTIPLY", math("POWER", fr.outputs["Facing"], 4.0), .75), .045), mx.inputs[0])
        link(tr.outputs[0], mx.inputs[1])
        link(gl.outputs[0], mx.inputs[2])
        link(mx.outputs[0], nt.nodes["Material Output"].inputs["Surface"])
    elif kind == "net":
        t = tex("Net_D")
        link(vc.outputs["Color"], b.inputs["Base Color"])
        link(t.outputs["Alpha"], b.inputs["Alpha"])
    elif kind == "fall":
        t = tex("Fall_D")
        b.inputs["Base Color"].default_value = (.85, .95, 1, 1)
        link(math("MULTIPLY", t.outputs["Color"], 1.1, True), b.inputs["Alpha"])
        b.inputs["Roughness"].default_value = .2
    elif kind == "water":
        b.inputs["Base Color"].default_value = (.55, .88, .95, 1)
        b.inputs["Transmission Weight"].default_value = 1
        b.inputs["IOR"].default_value = 1.33
        b.inputs["Roughness"].default_value = .02
        w = new("ShaderNodeTexNoise")
        w.inputs["Scale"].default_value = 1.6
        c = new("ShaderNodeTexCoord")
        link(c.outputs["Object"], w.inputs["Vector"])
        bp = new("ShaderNodeBump")
        bp.inputs["Strength"].default_value = .25
        link(w.outputs[0], bp.inputs["Height"])
        link(bp.outputs[0], b.inputs["Normal"])
    return m


if __name__ == "__main__":
    write()
