"""The base of the country kit (Tools/dorp): villages, farm, summit, circuits, roadside. It borrows the building kit of gevel (Tools/gevel/bouw.py:
outlines, bays, windows, roofs, boxes that hold him) and keeps its own output: Art/Dorp/SM_Dorp<Name>.fbx, stats/, vorm/. Same axes: x to the right
of whoever looks at the front, y towards them, z up. Tools/dorp/vorm.py makes Source/Eiland/IslandDorpVorm.inl, Tools/DorpArt.py brings it into
/Game/Island/Dorp."""
import os
import sys
from pathlib import Path
_hier = Path(__file__).resolve().parent
_gevel = next(p for p in (_hier.parent / "gevel", _hier.parents[2] / "gevel/Tools/gevel") if (p / "bouw.py").exists())
sys.path[:0] = [str(_hier), str(_gevel)]
import bouw
from bouw import *
from villa import kapdak, laarzen, topraam, bank
from verre import paal, touw, touwleuning, balkenmuur, sneeuwdak, sneeuwhoop, vuurpot, vacht, lampion, golfdak, HOUT, SNEEUW, SNEEUW_D
from oever import goot, glij
import bezoek
sys.path.append(str(Path(__file__).resolve().parents[1] / "werf"))
from kant import kant
sys.path[:] = [str(_hier)] + [q for q in sys.path if q != str(_hier)]        # other kits have modules with the same names

DORP = _hier.parents[1]
UIT = DORP / "Art" / "Dorp"
ROOD, GROEN, BLAUW, CREME = "#c8302f", "#2f7a4a", "#2f6fb0", "#fff3e0"
KNIEHOOG = .45


def hexa(c, k=1.):
    """A colour as text, for helpers that ask `if colour`."""
    return "#%02x%02x%02x" % tuple(int(round(float(np.clip(v * k, 0, 1)) * 255)) for v in rgb(c)[:3])


class Huis(Gebouw):
    """A building of this kit. No foot of three metres under it: the places are laid out flat."""

    def __init__(s, naam, front, diep, seed=1, voet=None):
        super().__init__(naam, front, diep, seed)
        s.voet = voet

    def dicht(s):
        """The leaves of the front doors, closed, as part of the model: only on pictures out of Blender. In the game they hang loose (IslandDorpDeur.inl)."""
        for x, y, z, yaw, wide, high, r, g_, bl, kind, n in getattr(s, "bladen", []):
            blad = (bezoek.blad1, bezoek.blad2, bezoek.blad3)[kind - 1]()
            verf = Part()                                                      # the leaf itself in its colour; its knob, ring and letter slot stay gold
            verf.mats = {"gloss": blad.mats.pop("deurverf")}
            for e in range(n):
                W, k = wide / n, 1 if e == 0 else -1
                h = np.array([math.cos(yaw), math.sin(yaw)]) * (-k * wide / 2)
                hoe = [(x + h[0], y + h[1], z)], [yaw if e == 0 else yaw + PI], np.array([[W, 1. if e == 0 else -1., high / 2.2]])
                s.p.put(verf, *hoe, tint={"gloss": np.array([[r * 1.3, g_ * 1.3, bl * 1.3, 1.]])})
                s.p.put(blad, *hoe)
        s.bladen = []
        return s

    def klaar(s):
        super().klaar()
        return s.dicht() if os.environ.get("DORP_DEUR") else s


# ------------------------------------------------------------------ snow and wood that come back
def planken(p, x0, x1, y0, y1, z, rng, langs_="y", b=.24, col="#b98a5a", dik=.06, mat="wood"):
    """A floor of boards; z is its top. langs_: the way the boards run."""
    L = (x1 - x0) if langs_ == "y" else (y1 - y0)
    n = max(1, int(round(L / b)))
    for k in range(n):
        a, c = L * k / n + .006, L * (k + 1) / n - .006
        t, u = tone(col, rng.uniform(.86, 1.10)), z + rng.uniform(-.004, .004)
        if langs_ == "y":
            p.box(x0 + a, x0 + c, y0, y1, u - dik, u, mat, t, .008)
        else:
            p.box(x0, x1, y0 + a, y0 + c, u - dik, u, mat, t, .008)


def pegels(p, a, b, z, rng, n=None, lang=(.10, .42), r=.032):
    """Icicles along an edge from a to b (x, y)."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    n = n or max(2, int(L / .30))
    for k in range(n):
        if rng.random() < .22:
            continue
        q = a + (b - a) * ((k + rng.uniform(.2, .8)) / n)
        l = rng.uniform(*lang)
        p.cyl((*q, z + .03), (*q, z - l), r * rng.uniform(.8, 1.3), "gloss", "#d3eafa", 6, .003)


def plank(p, x0, x1, z0, z1, y, rng, b=.22, col="#a8703c", gaten=(), mat="wood", staand=False, dik=.05, speling=.012):
    """Boards on a wall, one by one, round the openings (x0, x1, z0, z1)."""
    L = (x1 - x0) if staand else (z1 - z0)
    n = max(1, int(round(L / b)))
    for k in range(n):
        u0, u1 = L * k / n + speling / 2, L * (k + 1) / n - speling / 2
        c = tone(col, rng.uniform(.86, 1.10))
        if staand:
            s = [(z0, z1)]
            for a, e, lo, hi in gaten:
                if x0 + u1 > a and x0 + u0 < e:
                    s = [t for v, w in s for t in ((v, min(w, lo)), (max(v, hi), w)) if t[1] - t[0] > .03]
            for v, w in s:
                p.box(x0 + u0, x0 + u1, y, y + dik + rng.uniform(0, .008), v, w, mat, c, .007)
        else:
            s = [(x0, x1)]
            for a, e, lo, hi in gaten:
                if z0 + u1 > lo and z0 + u0 < hi:
                    s = [t for v, w in s for t in ((v, min(w, a)), (max(v, e), w)) if t[1] - t[0] > .03]
            for v, w in s:
                p.box(v, w, y, y + dik + rng.uniform(0, .008), z0 + u0, z0 + u1, mat, c, .007)


def hartje(p, x, z, y, s=.12, col=CREME, mat="paint", dik=.03):
    """A heart on a wall."""
    t = np.linspace(0, 2 * PI, 22, endpoint=False)
    X, Z = 16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)
    upright(p, np.column_stack([x + X / 16 * s, z + Z / 16 * s])[::-1], (), y, dik, mat, col)


def houtstapel(p, x0, x1, y, z, h, rng, diep=.42, sneeuw=True):
    """Split logs in a pile, their ends to the front at y."""
    r = .10
    rij = 0
    zz = z + r
    while zz < z + h:
        n = int((x1 - x0) / (2 * r))
        for k in range(n - rij % 2):
            x = x0 + r + k * 2 * r + (rij % 2) * r
            d = rng.uniform(-.05, .04)
            p.cyl((x, y - diep, zz), (x, y + d, zz), r * rng.uniform(.86, .99), "wood", ("#c89a64", "#b98a5a", "#d6a873", "#a87848")[rng.integers(0, 4)], 8)
        zz += r * 1.74
        rij += 1
    if sneeuw:
        p.box(x0 - .03, x1 + .03, y - diep - .02, y + .02, zz - r * .85, zz + .08, "stuc", SNEEUW, .05)


def ski(p, x, y, z, col, yaw=0., h=1.75):
    """A pair of skis with poles, leaning against a wall."""
    q = Part()
    for s in (-.09, .09):
        l = [(s, .30, 0), (s, .10, h * .6), (s, .03, h * .9), (s, .10, h)]
        q.sweep(curve(l, 12), rect(-.045, .045, -.011, .011), "gloss", col, up=(0, 1, 0))
        q.pipe([(s * 2.6, .32, .0), (s * 2.2, .05, h * .68)], .012, "steel", "#5a6268", 6)
        q.cyl((s * 2.2, .05, h * .68), (s * 2.17, .035, h * .74), .02, "rubber", "#22282c", 7)
    p.put(q, [(x, y, z)], yaw)


def slee(p, x, y, z, yaw=0., rood=ROOD, R=None):
    """A wooden sledge."""
    q = Part()
    for s in (-.24, .24):
        q.pipe(curve([(s, -.55, .04), (s, .45, .04), (s, .66, .14), (s, .70, .30)], 10), .028, "gloss", rood, 6)
        for u in (-.4, .0, .35):
            q.cyl((s, u, .04), (s, u, .24), .018, "gloss", rood, 5)
    for k in range(4):
        q.box(-.30 + k * .155, -.30 + k * .155 + .135, -.55, .52, .24, .27, "wood", "#d8a868", .006)
    p.put(q, [(x, y, z)], yaw, R=None if R is None else rotz(yaw) @ R)


def lantaarnhuis(p, x, y, z, uit=.34, yaw=0., col="#2a2f33"):
    """A lantern on a curly bracket at a wall."""
    q = Part()
    q.pipe(curve([(0, 0, .30), (0, uit * .5, .42), (0, uit, .36), (0, uit, .24)], 10), .018, "steel", col, 6)
    q.box(-.02, .02, -.01, .015, .10, .44, "steel", col, .005)
    q.lathe([(0, .30), (.13, .20), (.14, .185), (.10, .185)][::-1], "steel", col, 8, (0, uit, -.04))
    q.lathe([(.075, -.10), (.105, .145)], "glow", rgb("#ffd592", .9), 8, (0, uit, 0))
    q.lathe([(0, -.13), (.085, -.10), (.085, -.085)], "steel", col, 8, (0, uit, 0))
    for k in range(4):
        a = PI / 4 + k * PI / 2
        q.cyl((.078 * math.cos(a), uit + .078 * math.sin(a), -.09), (.108 * math.cos(a), uit + .108 * math.sin(a), .15), .008, "steel", col, 4)
    p.put(q, [(x, y, z)], yaw)


def schijf(g, c, r, top, low=0., n=7):
    """A round floor that carries him: n strips side by side, a little inside the drawn edge."""
    e = np.linspace(-r, r, n + 1)
    for a, b in zip(e[:-1], e[1:]):
        m = min(abs(a), abs(b)) if a * b > 0 else 0.
        u = math.sqrt(max(0., r * r - (.6 * max(abs(a), abs(b)) + .4 * m) ** 2))
        if u > .3:
            g.doos(c[0] - u, c[0] + u, c[1] + a, c[1] + b, top, low, True)


def hanglamp(p, x, y, z, top, kap="#4a5a50", r=.15):
    """A lamp on a rod from `top`: its bulb sits at z, right where g.lamp shines, so that no light glows by itself in the air."""
    p.cyl((x, y, z + .12), (x, y, top), .011, "steel", "#3a332c", 6), p.lathe([(0, 0), (r, 0), (r * .94, .03), (.05, .15), (0, .16)], "steel", kap, 18, (x, y, z + .05)), p.ball((x, y, z), .06, "lamp", rgb("#ffe2a0"), 10, 7)


def balustrade(p, x0, x1, y, z, h=.95, col="#8a5a34", kant=(0., 0.), hart=True, rng=None):
    """The railing of a mountain house: sawn boards with a heart between them. kant: how far it goes back at the left and the right."""
    def stuk(L):
        q = Part()
        n = max(2, int(round(L / .26)))
        for k in range(n):
            a = -L / 2 + L * k / n
            b = L / n
            o = np.array([(a + .015, .10), (a + b - .015, .10), (a + b - .015, .28), (a + b - .055, .40), (a + b - .015, .55), (a + b - .015, h - .08), (a + .015, h - .08), (a + .015, .55), (a + .055, .40), (a + .015, .28)])
            upright(q, o, (), .0, .035, "wood", tone(col, 1.12 if k % 2 else 1.))
        q.box(-L / 2 - .02, L / 2 + .02, -.07, .045, h - .09, h, "wood", tone(col, .82), .015)
        q.box(-L / 2, L / 2, -.05, .02, .06, .13, "wood", tone(col, .82), .012)
        if hart:
            for k in range(1, n, 2):
                hartje(q, -L / 2 + L * (k + .5) / n, .56, .012, .052, "#fff0dc")
        return q
    p.put(stuk(x1 - x0), [((x0 + x1) / 2, y, z)])
    for s, k in ((-1, kant[0]), (1, kant[1])):
        if k:
            p.put(stuk(k), [(x0 if s < 0 else x1, y - k / 2, z)], PI / 2 * -s)
    for x in np.linspace(x0, x1, max(2, int(round((x1 - x0) / 2.4)) + 1)):
        p.box(x - .06, x + .06, y - .09, y + .03, z, z + h + .04, "wood", tone(col, .78), .012)


def groenslinger(p, a, b, zak, rng, licht=True, dik=.11):
    """A garland of fir with little lights."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    n = max(4, int(L / .16))
    for k in range(n):
        u = (k + .5) / n
        q = a + (b - a) * u - np.array([0, 0, zak * 4 * u * (1 - u)])
        groen(p, q - dik, q + dik, 9, rng, .12, ("#1f5a34", "#2c7040", "#3b8450"))
        if licht and k % 2 == 0:
            p.ball(q + [0, dik * .8, 0], .028, "lamp", rgb(("#ffd98a", "#ff8a6a", "#9fe0a8", "#9fd0ff")[(k // 2) % 4]), 6, 4)


# ------------------------------------------------------------------ out
def uitvoer(gebouwen, parts, fbx=True):
    """As bouw.export and bouw.schrijf_vorm, into Art/Dorp."""
    tex = bouw.ART
    bouw.ART = UIT
    UIT.mkdir(parents=True, exist_ok=True)
    keep = bpy.ops.export_scene.fbx
    try:
        bouw.schrijf_vorm(gebouwen)
        bouw.ART = tex
        for f in (UIT / "vorm").glob("*.json"):
            pass
        S = UIT / "stats"
        S.mkdir(parents=True, exist_ok=True)
        slecht = 0
        for name in sorted(parts):
            p = parts[name].pack()
            if not p.mats:
                continue
            if name not in LOS and "--zonderkant" not in sys.argv:             # what he only sees from behind is turned round, what he sees from both sides gets a second face
                for_ = p.tris()
                kant(p, name)
                if p.tris() > for_ * 1.25 + 40:
                    print("KANT %-18s grew from %d to %d tris" % (name, for_, p.tris()), flush=True)
            h = hashlib.sha1()
            for m in sorted(p.mats):
                for c in p.mats[m]:
                    h.update(m.encode())
                    for a in c:
                        if a is not None:
                            h.update(np.ascontiguousarray(a).tobytes())
            file = S / (name + ".json")
            old = json.loads(file.read_text()) if file.exists() else {}
            P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
            new = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
            same = old.get("digest") == new["digest"]
            new["bad"] = old.get("bad", 0) if same else shell_check({name: p}, LOS)
            new["fbx"] = old.get("fbx") if same else None
            slecht += new["bad"]
            print("PART %-18s %8d tris %s %s  %s" % (name, p.tris(), "same" if same else "NEW ", new["box"], " ".join(new["slots"])), flush=True)
            path = UIT / ("SM_Dorp%s.fbx" % name)
            if fbx and not new["bad"] and (new["fbx"] != new["digest"] or not path.exists()):
                ob = to_blender(p, "SM_Dorp" + name, materiaal)
                bpy.ops.object.select_all(action="DESELECT")
                ob.select_set(True)
                bpy.context.view_layer.objects.active = ob
                bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
                bpy.data.objects.remove(ob)
                new["fbx"] = new["digest"]
            file.write_text(json.dumps(new, indent=1))
        print("BAD %d" % slecht, flush=True)
    finally:
        bouw.ART = tex


LOS = ("GrondWinter", "GrondGoud", "GrondBoer", "GrondRace", "GrondKart", "GrondTop")                          # open sheets by nature
# what this kit wears besides the slots of gevel: name -> (colour in the renders, how rough)
EIGEN = {"sneeuw": ("#f3f7fc", .7), "ijs": ("#a9d8f0", .08), "doek": (None, .8), "grond": (None, .9)}


def materiaal(slot):
    m = bpy.data.materials.get(slot)
    if m:
        return m
    if slot in ("sneeuw", "ijs", "grond", "zeil", "rots", "kristal", "padwinter", "padgoud", "padboer", "padrace", "padkart", "padzon"):
        m = bpy.data.materials.new(slot)
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        v = m.node_tree.nodes.new("ShaderNodeVertexColor")
        v.layer_name = "col"
        m.node_tree.links.new(v.outputs[0], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = .1 if slot == "ijs" else .75
        return m
    return bouw.material(slot)
