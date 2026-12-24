"""Pictures of the models in Blender, on the card of the big PC: blender -b --factory-startup --python foto.py -- <out> [names] [nacht] [dicht] [hoog]
Per building: from his camera on the pavement across the street, and from above. `dicht`: close to the door. `nacht`: in the dark."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
argv = sys.argv[sys.argv.index("--") + 1:]
uit, wil = argv[0], [a for a in argv[1:] if a not in ("nacht", "dicht", "hoog", "rij", "deur", "klein", "achter", "kant")]
kant_ = "kant" in argv                         # (build has an argv of its own)
nacht, dicht, hoog, klein, deur_, achter_ = "nacht" in argv, "dicht" in argv, "hoog" in argv, "klein" in argv, "deur" in argv, "achter" in argv
sys.argv = sys.argv[:sys.argv.index("--") + 1] + wil + ["nofbx"]
from build import *
from maker import stage, shoot
import os
stage(0.0, night=nacht)
sc = bpy.context.scene
sc.view_settings.exposure = -.6 if nacht else -2.6
pr = bpy.context.preferences.addons["cycles"].preferences
try:
    pr.compute_device_type = "HIP"
    pr.get_devices()
    for d in pr.devices:
        d.use = d.type == "HIP" and "RX" in d.name
    sc.cycles.device = "GPU"
except Exception as e:
    print("CPU", e)
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 88
if kant_:                          # turned and doubled as the export does it
    from kant import kant
    for name in list(parts):
        if not name.startswith("Flank"):
            parts[name] = kant(parts[name].pack(), name, stil=True)
    # A sheet with two sides is two faces on one spot, and here the wrong one may win: every twin a millimetre to its own side.
    from kant import lappen
    for name, p in parts.items():
        for m in p.mats:
            L = [[None if a is None else np.asarray(a) for a in c] for c in p.mats[m]]
            na = np.cumsum([0] + [len(c[0]) for c in L])
            twin = lappen(np.concatenate([c[0] for c in L]), np.concatenate([c[1] + n for c, n in zip(L, na)]))[2]
            uit_, k = [], 0
            for P, T, N, U, C in L:
                w = twin[k:k + len(T)]
                k += len(T)
                if not w.any():
                    uit_.append((P, T, N, U, C))
                    continue
                Q = P[T]
                n = np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0])
                n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
                Q = Q + np.where(w[:, None, None], n[:, None, :] * .0012, 0.)
                i = T.reshape(-1)
                uit_.append((Q.reshape(-1, 3), np.arange(len(i)).reshape(-1, 3), N if N is None or N.ndim == 3 else N[i], U if U is None or U.ndim == 3 else U[i], C))
            p.mats[m] = uit_
obs = {}
s_ = "-n" if nacht else ""
def parts_blad(kind):
    import bezoek
    return (bezoek.blad1, bezoek.blad2, bezoek.blad3)[kind - 1]()
for name, p in parts.items():
    if name.startswith("Flank"):                   # what hangs on a wall: with a wall behind it
        q = Part(); q.put(p, [(0, 0, 1.2)]); slab(q, 12, 12.6, "baksteen", BRICKS["geel" if "geel" in BRICKS else "rood"]); p = parts[name] = q
    if name.startswith(("Lijn", "Lang")):                    # what hangs over a street
        q = Part(); q.put(p, [(0, 0, 3.4)]); p = parts[name] = q
    obs[name] = to_blender(p.pack(), "SM_Gevel" + name, material)
if achter_:                                 # (a test of the test: a slab with its wrong side up beside every model)
    for name, p in parts.items():
        x_ = max(float(c[0][:, 0].max()) for l in p.mats.values() for c in l) + .4      # proefvlak
        q = Part(); [q.sheet(np.array([[(u, 1.5, .2), (u, 1.5, 1.2)], [(u + 1., 1.5, .2), (u + 1., 1.5, 1.2)]]), 'paint', '#ffffff', flip=f_) for u, f_ in ((-2.5, False), (-1.2, True))]; q.put(p, [(0, 0, 0)]); parts[name] = q
        bpy.data.objects.remove(obs[name]); obs[name] = to_blender(q.pack(), "SM_Gevel" + name, material)
if achter_:                                 # what is seen from behind, and so is a hole or black in the game: red
    for m_ in bpy.data.materials:
        if not m_.use_nodes or any(k in m_.name.lower() for k in ("leaf", "flora", "doek")):
            continue
        nt = m_.node_tree
        for o_ in [n_ for n_ in nt.nodes if n_.type == "OUTPUT_MATERIAL" and n_.inputs[0].links]:
            van = o_.inputs[0].links[0].from_socket
            geo, em, mix = nt.nodes.new("ShaderNodeNewGeometry"), nt.nodes.new("ShaderNodeEmission"), nt.nodes.new("ShaderNodeMixShader")
            em.inputs[0].default_value, em.inputs[1].default_value = (1., 0., 1., 1.), 1.6
            nt.links.new(geo.outputs["Backfacing"], mix.inputs[0]), nt.links.new(van, mix.inputs[1]), nt.links.new(em.outputs[0], mix.inputs[2]), nt.links.new(mix.outputs[0], o_.inputs[0])
vormen = {g.naam: g for g in gebouwen}
for name, ob in obs.items():
    for o in obs.values():
        o.hide_render = o is not ob
    P = np.concatenate([c[0] for l in parts[name].mats.values() for c in l])
    lo, hi = P.min(0), P.max(0)
    w, h = max(hi[0] - lo[0], 6), hi[2]
    m = (lo[0] + hi[0]) / 2
    d = max(w * .95, h * .8, 11)
    s = "-n" if nacht else ""
    if name.startswith("Flank"):
        q = Part(); [q.mats.setdefault(k, []).extend(v) for k, v in parts[name].mats.items()]
        shoot(os.path.join(uit, name + "-a%s.jpg" % s), (3.2, 13.5, 3.4), (0, 0, 5.3), 24, (820, 860), 36)
        shoot(os.path.join(uit, name + "-b%s.jpg" % s), (2.4, 4.6, 2.6), (0, 0, 2.3), 26, (820, 860), 36)
        continue
    if name.startswith("Hof"):                     # a play garden: from the street, from above, and from his camera at the edge
        r = w / 2
        if h > 20:                                 # the giraffe: whole, on its back, and at the gates of its crown
            shoot(os.path.join(uit, name + "-d%s.jpg" % s), (24, 26, 6.), (0, -r, 16.5), 24, (900, 1200), 40)
            shoot(os.path.join(uit, name + "-e%s.jpg" % s), (-20, -34, 32.), (0, -r, 22.), 28, (1100, 1000), 40)
            shoot(os.path.join(uit, name + "-f%s.jpg" % s), (2.6, -r + 4.0, 20.4), (-1.5, -r - 3., 19.4), 18, (1280, 860), 40)
            shoot(os.path.join(uit, name + "-g%s.jpg" % s), (.6, -r + 3.6, 30.3), (0, -r - 4., 29.3), 18, (1280, 860), 40)
        shoot(os.path.join(uit, name + "-a%s.jpg" % s), (r * .85, r * .55, 2.8), (0, -r * .9, min(2.4, h * .32)), 24, (1280, 860), 40)
        shoot(os.path.join(uit, name + "-b%s.jpg" % s), (-r * 1.1, r * .5, 11.5), (0, -r, 1.0), 30, (1280, 860), 36)
        shoot(os.path.join(uit, name + "-c%s.jpg" % s), (r * 1.15, -r * 2.1, 6.5), (0, -r, 1.4), 26, (1280, 860), 36)
        continue
    if klein:
        d = max(hi - lo)
        c = (lo + hi) / 2
        shoot(os.path.join(uit, name + ".jpg"), (c[0] + d * .9, c[1] + d * 1.9, c[2] + d * .55), tuple(c), 40, (640, 640), 40)
        continue
    if deur_:                      # every front door from where he stands, its leaves open
        for k, b in enumerate(vormen[name].bladen[:2] if name in vormen else []):
            x, y, z, yaw, wide, high, r, g_, bl, kind, n = b
            q = Part()
            blad = parts_blad(kind)
            tint = {"deurverf": np.array([[r * 1.3, g_ * 1.3, bl * 1.3, 1.]])}
            for e in range(n):
                W = wide / n
                s = 1 if e == 0 else -1
                hx = np.array([math.cos(yaw), math.sin(yaw)]) * (-s * wide / 2)
                open_ = 1.45
                q.put(blad, [(x + hx[0], y + hx[1], z)], [yaw - open_ if e == 0 else yaw + PI + open_], np.array([[W, 1., high / 2.2]]), tint=tint)
            lo_ = to_blender(q.pack(), "Blad", material)
            uitw = np.array([math.sin(yaw) * -1, math.cos(yaw)])
            zij = np.array([math.cos(yaw), math.sin(yaw)])
            C = np.array([x, y]) + uitw * 4.2 - zij * .9
            shoot(os.path.join(uit, "%s-%d%s.jpg" % (name, k, s_)), (C[0], C[1], z + 1.9), (x, y, z + 1.15), 30, (760, 860), 48)
            bpy.data.objects.remove(lo_)
        for k, b in enumerate([h for h in vormen[name].hallen if h[8] != 1] if name in vormen else []):        # the hall, from its doors
            x, y, z, yaw = b[:4]
            uitw, zij = np.array([-math.sin(yaw), math.cos(yaw)]), np.array([math.cos(yaw), math.sin(yaw)])
            groot_ = b[8] > 1
            if k and not groot_:
                break
            C = np.array([x, y]) + uitw * (-.3 if groot_ else 3.4) + zij * .5
            shoot(os.path.join(uit, "%s-hal%s.jpg" % (name, s_)), (C[0], C[1], z + 1.8), tuple(np.array([x, y]) - uitw * (6. if groot_ else 2.)) + (z + 1.4,), 17 if groot_ else 20, (1280, 860), 48)
            if groot_:
                C = np.array([x, y]) - uitw * (b[5] - 1.6) + zij * (b[4] * .30)
                shoot(os.path.join(uit, "%s-hbl%s.jpg" % (name, s_)), (C[0], C[1], z + 2.3), tuple(np.array([x, y]) - uitw * 3. - zij * 2.) + (z + 1.2,), 17, (1280, 860), 48)
        continue
    if dicht:
        shoot(os.path.join(uit, name + "-c%s.jpg" % s), (m + w * .12, max(9., w * .28), 2.6), (m, 0, min(4.6, h * .35)), 24, (1280, 800), 40)
        continue
    shoot(os.path.join(uit, name + "-a%s.jpg" % s), (m + d * .55, d * .95, 3.0), (m, -2, h * .43), 24, (1280, 860), 40)
    if hoog or not nacht:
        shoot(os.path.join(uit, name + "-b%s.jpg" % s), (m - d * 1.0, d * .95, h * 1.05 + 8), (m, (lo[1]) * .4, h * .45), 32, (1100, 800), 32)
