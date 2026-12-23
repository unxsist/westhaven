# The inside of the rocket and of the capsule that brings him home (own design). Blender --python: writes SM_Capsule.fbx, metres.
# +X the way he looks, +Y to his left, +Z up; the origin on the floor in the middle. He sits at y=+.42, a friend at y=-.42.
# A slot is called C_<colour>_<name>[_r<rough %>][_m<metal %>][_g<glow, tenths>]; ImportCabin.py makes a plain surface of it.
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS, made = {}, []
def mat(name):
    if name not in MATS: MATS[name] = bpy.data.materials.new(name)
    return MATS[name]
def put(ob, m, bevel=0., seg=3, smooth=True):
    ob.data.materials.clear(); ob.data.materials.append(mat(m))
    if bevel:
        b = ob.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = .6; b.harden_normals = False
    for p in ob.data.polygons: p.use_smooth = smooth
    made.append(ob); return ob
def box(at, size, m, turn=(0, 0, 0), bevel=.01, seg=3):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at, rotation=turn); ob = bpy.context.object; ob.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return put(ob, m, min(bevel, min(size) * .49), seg)
def rod(a, b, r, m, r2=None, n=20, bevel=0.):
    a, b = Vector(a), Vector(b); d = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=r if r2 is None else r2, depth=d.length, location=(a + b) / 2, rotation=d.to_track_quat('Z', 'Y').to_euler())
    return put(bpy.context.object, m, bevel, 2)
def ball(at, size, m, turn=(0, 0, 0), n=24):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=n, ring_count=n // 2, location=at, rotation=turn); ob = bpy.context.object; ob.scale = size if hasattr(size, '__len__') else (size,) * 3
    return put(ob, m)
def ring(at, R, r, m, axis=(0, 0, 1), n=40):
    bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=r, major_segments=n, minor_segments=10, location=at, rotation=Vector(axis).to_track_quat('Z', 'Y').to_euler())
    return put(bpy.context.object, m)
def tube(points, r, m):
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 4; s = c.splines.new('NURBS'); s.points.add(len(points) - 1)
    for i, p in enumerate(points): s.points[i].co = (*p, 1)
    s.use_endpoint_u = True; s.order_u = 3; c.resolution_u = 8
    ob = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob; ob.select_set(True)
    bpy.ops.object.convert(target='MESH'); ob = bpy.context.object; ob.select_set(False); return put(ob, m)
def pol(az, r, z): return (r * math.cos(az), r * math.sin(az), z)

WHITE, CREAM, GREY, DARK = 'C_E6E9EE_wit_r45', 'C_D9D3C4_kussen_r85', 'C_8E96A3_grijs_r50', 'C_23262E_donker_r60'
STEEL, ORANGE, BLUE, RED, YELL, GREEN = 'C_AEB4BD_staal_r30_m90', 'C_F26A1B_oranje_r55', 'C_2B62C9_blauw_r50', 'C_D8231C_rood_r35', 'C_F5B81C_geel_r40', 'C_2FA84F_groen_r45'
GLOW = {'r': 'C_FF3A22_lampr_r40_g18', 'g': 'C_37F06B_lampg_r40_g14', 'b': 'C_37A8FF_lampb_r40_g18', 'y': 'C_FFC533_lampy_r40_g16', 'w': 'C_FFE9C8_lampw_r40_g30'}
R, D = 1.62, math.radians

# ---- The wall: turned on a lathe, five centimetres thick, and the windows cut out of it.
inner = [(0., 0.), (1.50, 0.), (R, .10), (R, 1.62), (1.50, 1.92), (1.22, 2.14), (.78, 2.27), (.0, 2.31)]
bm = bmesh.new(); N = 96; rows = []
def lathe(prof):
    out = []
    for r, z in prof:
        out.append([bm.verts.new((0, 0, z))] if r < 1e-4 else [bm.verts.new((r * math.cos(2 * math.pi * i / N), r * math.sin(2 * math.pi * i / N), z)) for i in range(N)])
    for a, b in zip(out, out[1:]):
        for i in range(N):
            j = (i + 1) % N
            f = [a[0], b[j], b[i]] if len(a) == 1 else [a[i], a[j], b[0]] if len(b) == 1 else [a[i], a[j], b[j], b[i]]
            bm.faces.new(f)
lathe(inner); lathe([(0., -.07), (1.52, -.07), (R + .07, .07), (R + .07, 1.65), (1.55, 1.98), (1.25, 2.21), (.80, 2.34), (.0, 2.38)])
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
me = bpy.data.meshes.new('wand'); bm.to_mesh(me); bm.free()
wall = bpy.data.objects.new('wand', me); bpy.context.collection.objects.link(wall)
# Two closed skins, one within the other: turn the inner one inside out, so that together they are one thick wall.
bpy.context.view_layer.objects.active = wall
half = len(me.polygons) // 2
for p in list(me.polygons)[:half]:
    c = Vector(p.center); n = p.normal
    if n.dot(Vector((0, 0, 1.1)) - c) < 0: p.flip()
for p in list(me.polygons)[half:]:
    c = Vector(p.center); n = p.normal
    if n.dot(Vector((0, 0, 1.1)) - c) > 0: p.flip()
put(wall, WHITE)
wall.data.polygons.foreach_set('use_smooth', [True] * len(wall.data.polygons))
def cutter(az, z, w, h, deep=.5, round_=.12, lean=0.):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pol(az, R, z), rotation=(0, lean, az)); ob = bpy.context.object; ob.scale = (deep, w, h)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    # Only the corners of the window are round.
    b = bmesh.new(); b.from_mesh(ob.data); e = [x for x in b.edges if abs((x.verts[0].co - x.verts[1].co).normalized().x) > .9]
    bmesh.ops.bevel(b, geom=e, offset=round_, segments=8, profile=.5, affect='EDGES'); b.to_mesh(ob.data); b.free(); return ob
def hole(ob):
    m = wall.modifiers.new('h', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.object = ob; m.solver = 'EXACT'
    bpy.context.view_layer.objects.active = wall; bpy.ops.object.modifier_apply(modifier='h'); bpy.data.objects.remove(ob)
def rim(az, z, w, h, round_, m, thick=.045, deep=.16, lean=0.):
    big, small = cutter(az, z, w + 2 * thick, h + 2 * thick, deep, round_ + thick, lean), cutter(az, z, w, h, deep * 1.5, round_, lean)
    b = big.modifiers.new('r', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = small; b.solver = 'EXACT'
    bpy.context.view_layer.objects.active = big; bpy.ops.object.modifier_apply(modifier='r'); bpy.data.objects.remove(small)
    big.location -= Vector((math.cos(az), math.sin(az), 0)) * .015
    return put(big, m, .012, 2, True)
# In front of him the island lies below: three panes from his knees to over his head. One over each shoulder, and one above.
PANES = [(D(.07), 1.13, .98, 1.02, .16), (D(43.), 1.13, .98, 1.02, .16), (D(-43.), 1.13, .98, 1.02, .16), (D(92.), 1.22, .52, .62, .24), (D(-92.), 1.22, .52, .62, .24)]
for az, z, w, h, ro in PANES: hole(cutter(az, z, w, h, .6, ro))
for az, z, w, h, ro in PANES:
    rim(az, z, w, h, ro, WHITE); rim(az, z, w - .03, h - .03, ro - .01, DARK, .022, .10)
    for i in range(14):                                                    # bolts all round
        a = 2 * math.pi * i / 14; y, q = math.cos(a), math.sin(a); s = max(abs(y) / (w / 2 + .024), abs(q) / (h / 2 + .024)); y, q = y / s, q / s
        k = min(1, .94 if abs(y) > w / 2 * .8 and abs(q) > h / 2 * .8 else 1)
        c = Vector(pol(az, R - .098, z)) + Vector((-math.sin(az), math.cos(az), 0)) * y * k + Vector((0, 0, q * k)); n = Vector((math.cos(az), math.sin(az), 0))
        rod(c, c - n * .008, .0085, STEEL, n=12)

# ---- Cushions on the wall where there is no window, with an orange seam; ribs between them.
def padded(az, z, w, h, m=CREAM): box(pol(az, R - .035, z), (.07, w, h), m, (0, 0, az), .032, 4)
for k in range(24):
    az = D(k * 15. + 7.5); deg = (k * 15. + 7.5 + 180) % 360 - 180
    if abs(deg) > 70: padded(az, .30, .40, .42)
    if abs(deg) > 112 or 72 < abs(deg) < 76: padded(az, .77, .40, .42); padded(az, 1.24, .40, .42)
    padded(az, 1.725 if abs(deg) > 112 else 1.735, .39, .11, CREAM if k % 2 else ORANGE)
    for r, z, l, tilt in ((1.40, 1.985, .30, 48.), (1.04, 2.165, .36, 22.)):
        if abs(deg) > 25 or r < 1.2: box(pol(az, r, z), (l, 2 * r * math.sin(D(7.5)) * .90, .05), CREAM, (0, D(tilt), az), .022, 3)
for z in (.535, 1.005): 
    for s in (1, -1): tube([pol(D(s * a), R - .02, z) for a in range(74, 181, 6)], .010, ORANGE)
for k in range(8):
    az = D(22.5 + 45 * k); tube([pol(az, .30, 2.27), pol(az, .78, 2.235), pol(az, 1.20, 2.105), pol(az, 1.46, 1.90), pol(az, R - .03, 1.64)], .017, STEEL)
ring((0, 0, 2.265), .30, .035, STEEL); rod((0, 0, 2.30), (0, 0, 2.255), .27, GLOW['w'], n=40)       # the lamp in the top
ring((0, 0, .02), 1.50, .04, GREY, n=80)
rod((0, 0, -.01), (0, 0, .012), 1.50, 'C_4A505C_vloer_r75', n=80)
for i in range(-6, 7): box((-.1, i * .22, .016), (2.2, .018, .012), DARK, bevel=.004, seg=1)

# ---- The desk under the window: it leans towards him, with a hood over the screen.
def arc_desk(r0, r1, z0, z1, a0, a1, m, n=28, thick=.05):
    b = bmesh.new(); rows = []
    for i in range(n + 1):
        a = D(a0 + (a1 - a0) * i / n); rows.append([b.verts.new(pol(a, r0, z0)), b.verts.new(pol(a, r1, z1)), b.verts.new(pol(a, r1, z1 - thick)), b.verts.new(pol(a, r0, z0 - thick))])
    for p, q in zip(rows, rows[1:]):
        for k in range(4): b.faces.new([p[k], q[k], q[(k + 1) % 4], p[(k + 1) % 4]])
    b.faces.new(rows[0]); b.faces.new(rows[-1][::-1]); bmesh.ops.recalc_face_normals(b, faces=b.faces)
    x = bpy.data.meshes.new('d'); b.to_mesh(x); b.free(); ob = bpy.data.objects.new('d', x); bpy.context.collection.objects.link(ob); return put(ob, m, .014, 3)
arc_desk(.86, 1.20, .50, .70, -58, 58, WHITE); arc_desk(1.19, 1.60, .70, .62, -60, 60, DARK)
arc_desk(.90, .98, .47, .47, -56, 56, GREY, thick=.44)
tube([pol(D(a), .852, .478) for a in range(-58, 59, 4)], .022, ORANGE)
# The middle screen stands up a little: IslandCapsule.cpp lays the picture on it. Middle (1.075, 0, .735), it looks at him, 1.02 wide, .34 high.
SC = Matrix.Translation((1.085, 0, .72)) @ Matrix.Rotation(D(-52.), 4, 'Y')
def onscreen(ob): ob.matrix_world = SC @ ob.matrix_world; return ob
onscreen(box((0, 0, 0), (.42, 1.12, .05), DARK, bevel=.024)); 
for y in (-1, 1):
    for x in (-1, 1): onscreen(rod((x * .185, y * .535, .02), (x * .185, y * .535, .030), .011, STEEL, n=12))
# Knobs, switches and lights on both sides: big ones, in colours.
UPS = Vector((.34, 0, .20)).normalized()
def on_desk(az, s, up=0.):                                                 # s: 0 at the front edge, 1 at the back
    r = .86 + .34 * s; z = .50 + .20 * s; n = Vector((-.5070 * math.cos(az), -.5070 * math.sin(az), .862))
    return Vector(pol(az, r, z)) + n * up, n
def button(az, s, r, m, high=.022, foot=STEEL):
    p, n = on_desk(az, s); rod(p - n * .004, p + n * .008, r * 1.35, foot, n=28, bevel=.002); rod(p + n * .006, p + n * high, r, m, r * .92, n=28, bevel=.004)
def switch(az, s, m, down=False):
    p, n = on_desk(az, s); t = Vector((math.cos(az), math.sin(az), .55)).normalized() * (-1 if down else 1); rod(p, p + n * .010, .016, STEEL, n=6); q = p + n * .010; rod(q, q + (n * .8 + t * .6).normalized() * .042, .0055, STEEL, .0085); ball(q + (n * .8 + t * .6).normalized() * .044, .0105, m, n=14)
for side in (1, -1):
    for i in range(6):
        button(D(side * (35.5 + i * 3.6)), .80, .017, GLOW['rygbyg'[i]]); switch(D(side * (35.5 + i * 3.6)), .60, (RED, YELL, GREEN, BLUE, ORANGE, WHITE)[i], i % 3 == 1)
    for i in range(3): button(D(side * (37. + i * 7.4)), .33, .034, (RED, BLUE, GREEN)[i], .032, YELL)
for i, m in enumerate('gybrg'): button(D(-9 + 4.5 * i), .10, .015, GLOW[m], .016)
# Two handles with a rubber grip for each of them, to hold on to.
GRIPS = []
for y in (.42, -.42):
    for s in (.17, -.17):
        c = Vector((.915, y + s, .50)); GRIPS.append(c); tube([c + Vector((.03, 0, -.02)), c + Vector((-.055, 0, .02)), c + Vector((-.085, 0, .085)), c + Vector((-.055, 0, .150)), c + Vector((.055, 0, .155))], .0135, YELL)
        rod(c + Vector((-.076, 0, .045)), c + Vector((-.076, 0, .125)), .0185, DARK, n=18, bevel=.004)

# ---- Over the window: a strip with lamps, and a net of straps with things in it.
for i in range(15):
    az = D(-49 + 7 * i); p = Vector(pol(az, 1.545, 1.800)); n = Vector((-math.cos(az), -math.sin(az), -.55)).normalized(); rod(p, p + n * .02, .017, STEEL, n=16); rod(p + n * .015, p + n * .026, .0125, GLOW['wgbwyw'[i % 6]], n=16)
# ---- The seats: white shells, blue cushions, a harness.
for y, tint in ((.42, BLUE), (-.42, GREEN)):
    box((-.06, y, .36), (.52, .50, .14), WHITE, (0, D(-8), 0), .05); box((-.05, y, .435), (.48, .42, .09), tint, (0, D(-8), 0), .04)
    box((-.36, y, .86), (.12, .52, .98), WHITE, (0, D(-10), 0), .055); box((-.300, y, .84), (.10, .40, .80), tint, (0, D(-10), 0), .045); box((-.385, y, 1.32), (.10, .32, .20), CREAM, (0, D(-10), 0), .045)
    rod((-.06, y, .0), (-.06, y, .32), .09, GREY, .06, bevel=.01); ring((-.06, y, .03), .15, .022, STEEL)
    for s in (1, -1):
        box((-.02, y + s * .275, .60), (.40, .085, .055), DARK, bevel=.024); rod((-.02, y + s * .275, .36), (-.02, y + s * .275, .58), .018, STEEL)
    st = Vector((.135, y - .275 * (1 if y > 0 else -1), .62)); rod(st, st + Vector((.012, 0, .115)), .013, DARK, .017, bevel=.004); ball(st + Vector((.013, 0, .125)), (.021, .021, .026), RED if y > 0 else ORANGE)
# ---- Behind him, for who looks round: bottles, pipes, the hatch, a locker, a teddy in a net, his drawings.
H = pol(D(180), R - .06, 1.0); ring(H, .43, .045, STEEL, (1, 0, 0), 56); rod((-R + .03, 0, 1.0), (-R + .085, 0, 1.0), .42, WHITE, n=56, bevel=.02); ring((-R + .115, 0, 1.0), .13, .015, RED, (1, 0, 0)); 
for a in range(0, 180, 60): v = Vector((0, math.cos(D(a)), math.sin(D(a)))) * .13; rod(Vector((-R + .115, 0, 1.0)) - v, Vector((-R + .115, 0, 1.0)) + v, .009, RED)
for s in (1, -1):
    for k, (r, m) in enumerate(((.075, ORANGE), (.06, STEEL))): p = Vector(pol(D(s * (140 + k * 9)), R - .17, 0)); rod(p + Vector((0, 0, .06)), p + Vector((0, 0, .58)), r, m, n=28, bevel=.02); ball(p + Vector((0, 0, .58)), (r * .98, r * .98, r * .7), m); rod(p + Vector((0, 0, .60)), p + Vector((0, 0, .68)), .016, STEEL)
    tube([pol(D(s * 124), R - .09, .03), pol(D(s * 124), R - .09, .9), pol(D(s * 122), R - .09, 1.55), pol(D(s * 112), R - .09, 1.63), pol(D(s * 76), R - .09, 1.64)], .020, STEEL)
    tube([pol(D(s * 127), R - .09, .03), pol(D(s * 127), R - .09, .9), pol(D(s * 126), R - .09, 1.60), pol(D(s * 116), R - .10, 1.675), pol(D(s * 76), R - .10, 1.685)], .013, ORANGE)
def flat(at, az, shape, m, size, turn=0., off=.0):
    b = bmesh.new(); v = [b.verts.new((0, size * (x * math.cos(turn) - y * math.sin(turn)), size * (x * math.sin(turn) + y * math.cos(turn)))) for x, y in shape]; b.faces.new(v); 
    f = bmesh.ops.extrude_face_region(b, geom=b.faces[:]); bmesh.ops.translate(b, verts=[e for e in f['geom'] if isinstance(e, bmesh.types.BMVert)], vec=(-.004, 0, 0)); bmesh.ops.recalc_face_normals(b, faces=b.faces)
    x = bpy.data.meshes.new('f'); b.to_mesh(x); b.free(); ob = bpy.data.objects.new('f', x); bpy.context.collection.objects.link(ob); ob.location = Vector(at) - Vector((math.cos(az), math.sin(az), 0)) * off; ob.rotation_euler = (0, 0, az); return put(ob, m, smooth=False)
star = [((1. if i % 2 == 0 else .45) * math.sin(math.pi * i / 5), (1. if i % 2 == 0 else .45) * math.cos(math.pi * i / 5)) for i in range(10)]
disc = [(math.sin(2 * math.pi * i / 28), math.cos(2 * math.pi * i / 28)) for i in range(28)]
sheet = [(-1, -.72), (1, -.72), (1, .72), (-1, .72)]
for az, z, kind in ((D(72.5), 1.42, 0), (D(-72.5), 1.42, 1)):               # stuck beside the window, where he sees them from his seat
    p = pol(az, R - .075, z); flat(p, az, sheet, 'C_FBF6E6_papier_r90', .10, .06 if kind else -.07)
    if kind == 0: flat(p, az, disc, YELL, .030, 0, .005); flat((p[0], p[1], p[2] - .035), az, [(-1, -.35), (1, -.35), (.55, .25), (-.1, .5), (-.6, .15)], GREEN, .075, 0, .006)
    else: flat(p, az, star, RED, .050, .1, .005)
bear = Vector(pol(D(70.5), R - .16, .82))
box(bear + Vector((0, 0, -.09)), (.10, .20, .02), GREY, (0, 0, D(70.5)), .008)
B1, B2 = 'C_9A6233_beer_r95', 'C_D9B079_beer2_r95'; f = Vector((-math.cos(D(70.5)), -math.sin(D(70.5)), 0)); l = Vector((-f.y, f.x, 0))
ball(bear, (.052, .052, .062), B1); ball(bear + Vector((0, 0, .088)), .046, B1); ball(bear + f * .040 + Vector((0, 0, .078)), .020, B2); ball(bear + f * .058 + Vector((0, 0, .084)), .007, DARK); ball(bear + f * .032, (.034, .034, .042), B2)
for s in (1, -1):
    ball(bear + l * s * .036 + Vector((0, 0, .126)), .017, B1); ball(bear + l * s * .017 + f * .040 + Vector((0, 0, .100)), .0055, DARK); ball(bear + l * s * .055 + f * .02 + Vector((0, 0, .02)), (.022, .022, .036), B1); ball(bear + l * s * .034 + f * .045 + Vector((0, 0, -.055)), (.026, .026, .024), B1)
for q in range(-3, 4): tube([bear + l * q * .034 + Vector((0, 0, -.085)) + f * .055, bear + l * q * .036 + f * .098 + Vector((0, 0, -.03)), bear + l * q * .034 + f * .085 + Vector((0, 0, .03))], .0028, ORANGE)
for q in range(4): tube([bear - l * .11 + f * .02 + Vector((0, 0, -.075 + q * .034)), bear + f * .105 + Vector((0, 0, -.075 + q * .034)), bear + l * .11 + f * .02 + Vector((0, 0, -.075 + q * .034))], .0028, ORANGE)

# ---- His own hands in the white gloves, each round its handle: a second model, only his.
hull = list(made); made = []
G1, G2 = 'C_F2F4F7_handschoen_r80', 'C_F26A1B_oranje_r55'
for s in (.17, -.17):
    c = Vector((.915, .42 + s, .50)) + Vector((-.076, 0, .085)); o = 1 if s > 0 else -1
    ball(c + Vector((-.022, o * .012, .0)), (.034, .032, .047), G1)
    for i in range(4):
        z = .032 - i * .021; tube([c + Vector((-.026, -o * .020, z)), c + Vector((.012, -o * .034, z)), c + Vector((.032, -o * .006, z)), c + Vector((.020, o * .020, z - .002))], .0118, G1)
    tube([c + Vector((-.030, o * .018, .020)), c + Vector((-.012, o * .034, .044)), c + Vector((.020, o * .022, .050))], .0135, G1)
    w = c + Vector((-.055, o * .020, -.012)); e = Vector((-.02, .42 + o * .30, .60)); d = (e - w).normalized()
    rod(w, w + d * .030, .038, G1, .043, 28, .006); ring(w + d * .034, .043, .008, G2, d); rod(w + d * .036, e, .046, G1, .066, 28); 
    for k in range(1, 5): ring(w + d * (.036 + k * .062), .047 + k * .0042, .0075, G1, d)
hands, made = made, hull

def save(parts, name, into):
    for ob in bpy.data.objects: ob.select_set(False)
    for ob in parts:
        ob.select_set(True); bpy.context.view_layer.objects.active = ob
        for m in list(ob.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.transform_apply(location=False, rotation=True, scale=True); bpy.ops.object.join(); ob = bpy.context.object
    bpy.context.scene.cursor.location = (0, 0, 0); bpy.ops.object.origin_set(type='ORIGIN_CURSOR'); ob.name = ob.data.name = name
    b = bmesh.new(); b.from_mesh(ob.data); bmesh.ops.triangulate(b, faces=b.faces); b.to_mesh(ob.data); b.free()
    bpy.ops.export_scene.fbx(filepath=into + '/' + name + '.fbx', use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP', mesh_smooth_type='OFF')
    print(name, len(ob.data.polygons), 'triangles', len(ob.data.materials), 'slots'); return ob
into = sys.argv[-1]; save(made, 'SM_Capsule', into); save(hands, 'SM_CapsuleHanden', into)
if '--foto' in sys.argv:                                                  # a quick look, from his own place
    sc = bpy.context.scene
    for m in bpy.data.materials:
        q = m.name.split('_'); m.use_nodes = True; n = m.node_tree.nodes.get('Principled BSDF'); h = q[1]; rgb = [((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)]
        n.inputs['Base Color'].default_value = (*rgb, 1); val = {p[0]: int(p[1:]) for p in q[3:] if p[1:].isdigit()}
        n.inputs['Roughness'].default_value = val.get('r', 55) / 100; n.inputs['Metallic'].default_value = val.get('m', 0) / 100
        if 'g' in val: n.inputs['Emission Color'].default_value = (*rgb, 1); n.inputs['Emission Strength'].default_value = val['g'] / 3
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.35, .55, .95, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.
    for at, e in (((0, 0, 2.1), 22), ((-.6, 0, 1.6), 8)): li = bpy.data.lights.new('l', 'POINT'); li.energy = e; li.shadow_soft_size = .25; lo = bpy.data.objects.new('l', li); lo.location = at; sc.collection.objects.link(lo)
    su = bpy.data.lights.new('s', 'SUN'); su.energy = 3; so = bpy.data.objects.new('s', su); so.rotation_euler = (.3, -1.0, .4); sc.collection.objects.link(so)
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 48; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = 1720, 720
    try:
        pr = bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type = 'HIP'; pr.get_devices(); [setattr(d, 'use', True) for d in pr.devices]; sc.cycles.device = 'GPU'
    except Exception as e: print('no card', e)
    ca = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', ca); sc.collection.objects.link(co); sc.camera = co; ca.clip_start = .03
    for name, at, yaw, pitch, fov in (('voor', (.06, .42, 1.12), 0, -14, 108), ('rechts', (.06, .42, 1.12), -62, -10, 108), ('links', (.06, .42, 1.12), 70, -8, 108), ('achter', (.06, .42, 1.12), 168, -6, 108), ('tafel', (.06, .42, 1.12), -12, -42, 80)):
        co.location = at; ca.lens_unit = 'FOV'; ca.angle = D(fov); co.rotation_euler = (D(90 + pitch), 0, D(yaw - 90)); sc.render.filepath = into + '/' + name + '.png'; bpy.ops.render.render(write_still=True)
