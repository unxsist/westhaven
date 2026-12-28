"""What comes out of the hands of the three suits: thread, knot, hook, sail, net. Metres, x ahead, y to the right, z up.
   blender -b --factory-startup --python Tools/held/modellen.py -- [name...]      writes Art/Held/SM_Held<Name>.fbx and stats/<Name>.json when something changed; Tools/HeldArt.py brings them into /Game/Island/Held.
The game gives thread and cloth their colour (custom data 0 to 2), times the colour here."""
import hashlib, json, math, sys
from pathlib import Path
import numpy as np
HIER = Path(__file__).resolve().parent
ROOT = HIER.parents[1]
sys.path[:0] = [str(ROOT / "Tools/ship")]
from kit import Part, rgb, unit, to_blender
PI = math.pi
UIT = ROOT / "Art" / "Held"
WIT = rgb("#ffffff")


def grijs(v): return np.array([v, v, v, 1.], np.float32)


def draad():
    """One metre of twined thread along z, three strands. Its thickness is the scale in x and y."""
    p = Part(); t = np.linspace(0, 1, 25)
    for k in range(3):
        a = 2 * PI * (t * 2 + k / 3)
        p.pipe(np.stack([.0105 * np.cos(a), .0105 * np.sin(a), t], 1), .0118, "garen", grijs((1., .86, .94)[k]), 7, caps=True)
    return p


def lus(p, r, dik, n, uit, mat="garen", col=WIT, z=.0):
    """A closed loop of thread that goes in and out n times, a flower or a star, in the plane across x."""
    h = np.linspace(0, 2 * PI, 14 * n, endpoint=False)
    q = r * (1 + uit * np.cos(n * h))
    p.pipe(np.stack([np.full_like(h, z) + dik * .9 * np.sin(n * h * 1.), q * np.cos(h), q * np.sin(h)], 1), dik, mat, col, 7, loop=True)


def knoop():
    """Where a thread holds: a wound button with a star of loops round it, as if somebody sewed it on. Looks along -x."""
    p = Part(); lus(p, .125, .017, 5, .34); lus(p, .060, .017, 5, .10, z=-.012)
    p.ball((-.02, 0, 0), .040, "garen", grijs(.85), 14, 9); p.cyl((.0, 0, 0), (.022, 0, 0), .075, "garen", grijs(.8), 20)
    return p


def klauw():
    """The hook of the owl: three round toes of copper round an eye, on a sleeve of wood. The rope comes in at the origin, the toes look ahead."""
    p = Part(); koper, donker, hout = rgb("#d08a4a"), rgb("#8a5a34"), rgb("#7a4f30")
    p.lathe([(0, -.02), (.022, -.02), (.030, .02), (.030, .10), (.024, .13), (0, .13)], "hout", hout, 14)
    out = Part(); out.merge(p); q = Part()
    for m, lagen in out.mats.items():
        for P, T, N, U, C in lagen: q.add(m, P[:, [2, 0, 1]], T, None if N is None else N[..., [2, 0, 1]], U, C)      # along x
    p = q
    p.cyl((.115, 0, 0), (.145, 0, 0), .038, "metaal", donker, 16); p.ball((.165, 0, 0), .036, "metaal", koper, 14, 10)
    for k in range(3):
        a = 2 * PI * k / 3; R = np.array([0, math.cos(a), math.sin(a)]); X = np.array([1., 0, 0]); w = np.linspace(0, 1, 11)
        pad = np.array([X * (.16 + .15 * math.sin(s * PI * .62)) + R * (.02 + .135 * math.sin(s * PI * .55)) - X * (.125 * max(0, s - .55) ** 1.2) for s in w]); dik = np.interp(w, [0, .5, .93, 1], [.020, .017, .013, .016])
        o = np.arange(9) / 9 * 2 * PI; p.sweep(pad, np.stack([np.cos(o), np.sin(o)], 1), "metaal", koper, hard=80, scale=dik); p.ball(pad[-1], .0185, "metaal", donker, 10, 7)
    return p


def zeil():
    """The sail that he weaves between his hands: a half moon of thick knitted cloth, bellied by the wind, with a hem of thread. The middle of its lower edge is the origin."""
    p = Part(); nu, nv = 25, 13; u = np.linspace(-1, 1, nu); v = np.linspace(0, 1, nv)
    def op(a, b):
        breed = 1.16 * np.sqrt(np.clip(1 - (b * .82) ** 2, 0, 1)); y = a * breed; hoog = -.06 + .20 * (1 - a * a) + b * .74 * (1 - .10 * a * a)
        return np.stack(np.broadcast_arrays(.62 * (1 - a * a) * math.sin(1.) * (.45 + .55 * np.sin(b * PI * .75)) - .42 * b + .10, y, hoog), -1)
    P = op(u[:, None], v[None, :]); kl = np.ones((nu - 1, nv - 1, 4), np.float32); m = np.abs(u[:-1] + u[1:]) * .5
    kl[..., :3] *= np.where((np.arange(nv - 1) % 4 == 3)[None, :], .72, 1.)[..., None]; kl[(m > .30) & (m < .42), :, :3] *= .80
    p.sheet(P, "doek", kl, two=True)
    rand = np.concatenate([P[:, 0], P[-1, 1:], P[::-1, -1][1:], P[0, ::-1][1:-1]]); p.pipe(rand, .020, "garen", grijs(.9), 7, loop=True)
    return p


def net():
    """The ball that he throws."""
    p = Part(); g = np.random.default_rng(3)
    p.ball((0, 0, 0), .125, "garen", grijs(.75), 18, 12)
    for k in range(9):
        n = unit(g.normal(size=3)); x = unit(np.cross(n, (0, 0, 1.) if abs(n[2]) < .8 else (1., 0, 0))); y = np.cross(n, x); h = np.linspace(0, 2 * PI, 26, endpoint=False)
        p.pipe((np.cos(h)[:, None] * x + np.sin(h)[:, None] * y) * .134, .013, "garen", grijs(1. - .12 * (k % 3)), 6, loop=True)
    return p


def mat_():
    """The bouncy net, one metre round: cords crosswise as in a hammock, that sag a little, in a thick soft ring. On the ground its ring lies at z 0."""
    p = Part(); zak = lambda x, y: -.16 * (1 - np.clip(x * x + y * y, 0, 1))
    for k in np.linspace(-.86, .86, 11):
        e = math.sqrt(1 - k * k) * .985; s = np.linspace(-e, e, 15); w = .012 * np.where(np.arange(15) % 2, 1, -1)
        p.pipe(np.stack([s, np.full_like(s, k), zak(s, k) + w], 1), .017, "garen", grijs(1.), 6); p.pipe(np.stack([np.full_like(s, k), s, zak(k, s) - w], 1), .017, "garen", grijs(.86), 6)
    h = np.linspace(0, 2 * PI, 44, endpoint=False); p.pipe(np.stack([np.cos(h), np.sin(h), 0 * h], 1), .052, "garen", grijs(.8), 10, loop=True)
    for k in range(16):
        a = 2 * PI * k / 16; c = np.array([math.cos(a), math.sin(a), 0]); t = np.array([-c[1], c[0], 0]); z = np.array([0, 0, 1.]); q = np.linspace(0, 2 * PI, 10, endpoint=False)
        for d in (-.02, .02): p.pipe(c * 1. + t * d + (np.cos(q)[:, None] * c + np.sin(q)[:, None] * z) * .060, .013, "garen", grijs(1.), 5, loop=True)
    return p


def blad():
    """One leaf of the bud that shuts round him: stands on its stalk at the origin, 1.9 metres high, hollow towards -x (inside), with a ribbed back and a thick soft edge."""
    p = Part(); N, M = 25, 13; t = np.linspace(0, 1, N); s = np.linspace(-1, 1, M)
    breed = .46 * np.sin(PI * np.clip(t * .94 + .06, 0, 1) ** .85) ** .75 * np.interp(t, [0, .75, 1], [1, 1, .55]); buik = .52 * np.sin(PI * t ** .9)
    P = np.zeros((N, M, 3)); hol = .46 * s ** 2 * np.sin(PI * np.clip(t, .05, .98))[:, None]
    P[..., 0] = buik[:, None] - hol + .022 * np.cos(s * PI * 3)[None] * np.sin(PI * t)[:, None]; P[..., 1] = breed[:, None] * s; P[..., 2] = (1.9 * t)[:, None]
    for dik, kleur in ((0., 1.), (-.028, .74)):
        Q = P.copy(); Q[..., 0] += dik; T = []
        for i in range(N - 1):
            for j in range(M - 1):
                a, b, c, d = i * M + j, i * M + j + 1, (i + 1) * M + j + 1, (i + 1) * M + j; T += [(a, b, c), (a, c, d)] if dik == 0. else [(a, c, b), (a, d, c)]
        T, V = np.array(T), Q.reshape(-1, 3); n = np.zeros_like(V); f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
        for k in range(3): np.add.at(n, T[:, k], f)
        p.add("doek", V, T, unit(n)[T], None, grijs(kleur))
    rand = np.concatenate([P[:, 0], P[::-1, -1][1:]]); p.pipe(rand + (-.014, 0, 0), .026, "garen", grijs(.62), 7, caps=True)
    p.pipe(P[1:-1, M // 2] + (.012, 0, 0), .017, "garen", grijs(.7), 6, caps=True)
    return p


def pop():
    """What a suit stands on while he does not wear it: a round foot, a pole, a hanger for the shoulders and a wooden egg where his head would be (his own is 1.15 m up). Looks along x."""
    p = Part(); hout, licht, koper = rgb("#a9743f"), rgb("#d9b07a"), rgb("#c9914c")
    p.lathe([(0, 0), (.215, 0), (.225, .012), (.215, .030), (.17, .038), (0, .038)], "hout", hout, 40); p.cyl((-.02, 0, .03), (-.02, 0, 1.06), .013, "metaal", koper, 14)
    p.pipe(np.array([(-.02, -.12, .845), (-.02, -.07, .882), (-.02, 0, .895), (-.02, .07, .882), (-.02, .12, .845)]), .017, "hout", hout, 10, caps=True)
    p.pipe(np.array([(-.02, -.075, .52), (-.02, 0, .535), (-.02, .075, .52)]), .022, "hout", hout, 10, caps=True)
    h = np.linspace(-PI / 2, PI / 2, 17); p.lathe([(max(0., .098 * math.cos(a) * (1 + .10 * math.sin(a))), 1.158 + .122 * math.sin(a)) for a in h], "hout", licht, 30, at=(-.004, 0, 0)); p.cyl((-.012, 0, 1.00), (-.012, 0, 1.05), .040, "hout", hout, 18, r2=.052)
    return p


def kast():
    """The cupboard in his dressing room where the three suits wait: three open niches beside each other with round tops, his star over the middle one. The back is at x 0, it looks along x; 2 m wide."""
    p = Part(); creme, hout, diep, goud, wit = rgb("#f1ead9"), rgb("#b98550"), rgb("#2c5a6b"), rgb("#e3b040"), rgb("#fff3cf"); B, D, H, Vak = 2.0, .62, 2.16, 1.62
    p.box(0, D, -B / 2, B / 2, 0, .06, "hout", hout, .012); p.box(0, D + .02, -B / 2 - .02, B / 2 + .02, H, H + .05, "hout", hout, .014)
    for y in (-B / 2 + .02, -B / 6, B / 6, B / 2 - .02): p.box(0, D, y - .02, y + .02, .06, H, "verf", creme, .006)
    b = B / 3 - .02
    for k in range(3):
        m = (k - 1) * B / 3 + (.007 if k == 0 else -.007 if k == 2 else 0); p.box(0, .02, m - b / 2, m + b / 2, .06, H, "verf", diep, .002)
        # the front above each niche, cut out round
        w = b / 2 + .001; h = np.linspace(0, PI, 21); boog = [(m + w * math.cos(a), Vak + .30 * math.sin(a)) for a in h]; rand = boog + [(m - w, H), (m + w, H)]
        # as strips between the arch and the top
        for i in range(20):
            (y0, z0), (y1, z1) = boog[i], boog[i + 1]
            for x, om in ((D - .012, False), (D - .045, True)):
                q = np.array([(x, y0, z0), (x, y1, z1), (x, y1, H), (x, y0, H)]); q = q[::-1] if om else q
                p.add("verf", q, np.array([(0, 2, 1), (0, 3, 2)]), np.tile(np.array([-1. if om else 1., 0, 0]), (2, 3, 1)), None, creme)
            p.add("verf", np.array([(D - .045, y0, z0), (D - .012, y0, z0), (D - .012, y1, z1), (D - .045, y1, z1)]), np.array([(0, 1, 2), (0, 2, 3)]), np.tile(np.array([0, -math.cos((h[i] + h[i + 1]) / 2), -math.sin((h[i] + h[i + 1]) / 2)]), (2, 3, 1)), None, creme)
        p.pipe(np.array([(D - .010, y, z) for y, z in boog]), .012, "metaal", goud, 8, caps=True)
        for a in np.linspace(.35, PI - .35, 5): p.ball((D - .004, m + w * .86 * math.cos(a), Vak + .07 + .30 * math.sin(a)), .021, "verf", wit, 14, 9)
    # his star
    s = np.array([((.115 if i % 2 == 0 else .053) * math.sin(i * PI / 5), (.115 if i % 2 == 0 else .053) * math.cos(i * PI / 5)) for i in range(10)])
    ster = Part(); ster.prism([tuple(q) for q in s * 1.22], 0, .018, "verf", wit); ster.prism([tuple(q) for q in s], .012, .036, "verf", rgb("#f28c28"))
    R = np.array([(0, 0, 1.), (1., 0, 0), (0, 1., 0)]); p.put(ster, at=((D - .006, 0, H - .005),), R=R)
    return p


ALLE = dict(Blad=blad,Pop=pop, Kast=kast,  Draad=draad, Knoop=knoop, Klauw=klauw, Zeil=zeil, Net=net, Mat=mat_)


def schrijf(naam, p):
    import bpy
    p.pack(); h = hashlib.sha1()
    for m in sorted(p.mats):
        for c in p.mats[m]:
            h.update(m.encode())
            for a in c:
                if a is not None: h.update(np.ascontiguousarray(a).tobytes())
    (UIT / "stats").mkdir(parents=True, exist_ok=True); file, path = UIT / "stats" / (naam + ".json"), UIT / ("SM_Held%s.fbx" % naam)
    P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l]); assert np.isfinite(P).all()
    new = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest()); print("PART %-10s %7d tris %s %s" % (naam, p.tris(), new["box"], " ".join(new["slots"])), flush=True)
    if file.exists() and path.exists() and json.loads(file.read_text()).get("digest") == new["digest"]: return
    ob = to_blender(p, "SM_Held" + naam, lambda s: bpy.data.materials.get(s) or bpy.data.materials.new(s))
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob; path.unlink(missing_ok=True); file.unlink(missing_ok=True)
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB")
    file.write_text(json.dumps(new, indent=1))


if __name__ == "__main__":
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True); wil = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    for naam, f in ALLE.items():
        if not wil or naam in wil: schrijf(naam, f())
