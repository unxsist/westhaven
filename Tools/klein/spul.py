"""The things of tiny and gigantic. Metres, x ahead, y to the right, z up, as in the game (Tools/house/kit.py).
  blender -b -t 2 -P Tools/klein/spul.py -- fbx [names]     writes Art/Klein/SM_Klein*.fbx and stats.json (Tools/ImportKlein.py brings them in)
  python Tools/klein/spul.py los                            only the triangles of what stands still in his house: tmp/klein.npz, for bake.py"""
import sys, math, json
from pathlib import Path
HERE = Path(__file__).resolve().parent; ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "house"))
import numpy as np
from kit import Mesh, lin, shade, mix, rot, spline, circle, rounded
TAU = math.tau
BLUE, RED, GREEN, GOLD, INK, WHITE, CREAM = "#2f8fe0", "#e8452c", "#46b54a", "#f0b93a", "#22252b", "#ffffff", "#fff3da"
OUT = {}


def model(name):
    def wrap(f):
        OUT[name] = f
        return f
    return wrap


# ---------------------------------------------------------------- the bottles: glass, a drink that glows, a cork, and a label that tells it without letters
def shield(k, pts, r, z, col, off=.0012, mat="Plain"):
    """A flat drawing (polygon of side, height) bent round the belly of a bottle, on its front (+x)."""
    from kit import earclip, area
    p = np.asarray(pts, float); p = p[::-1] if area(p) < 0 else p
    e = [p[i] + (p[(i + 1) % len(p)] - p[i]) * t for i in range(len(p)) for t in np.linspace(0, 1, max(1, int(np.linalg.norm(p[(i + 1) % len(p)] - p[i]) / .006)) + 1)[:-1]]
    e = np.array(e); a = e[:, 0] / r; R = r + off
    P = np.stack([R * np.cos(a), R * np.sin(a), z + e[:, 1]], 1); N = np.stack([np.cos(a), np.sin(a), a * 0], 1)
    k._push(mat, P, N, e, lin(col), None, earclip(e))


def oval(cx, cy, rx, ry, n=22, a0=0.):
    return [(cx + rx * math.cos(a0 + TAU * i / n), cy + ry * math.sin(a0 + TAU * i / n)) for i in range(n)]


def bottle(name, col, dark):
    k = Mesh(name); r = .062
    k.lathe([(0, .004), (.044, .004), (.054, .010), (r, .030), (r, .118), (.056, .140), (.030, .163), (.024, .172), (.024, .196), (.030, .199), (.030, .208), (.024, .211)], "Clear", WHITE, 40, crease=60)
    k.lathe([(0, .008), (.046, .008), (.056, .030), (.056, .112), (.050, .131), (0, .131)], "Lamp", col, 36, crease=60)                      # the drink
    for i in range(9):
        a = i * 2.4; q = .012 + .034 * ((i * .37) % 1)
        k.ball(q * math.cos(a), q * math.sin(a), .131 + .001 * (i % 3), .004 + .003 * ((i * .61) % 1), mat="Satin", col=mix(col, WHITE, .5), n=10, m=6)
    k.lathe([(0, .190), (.0215, .190), (.024, .214), (.026, .236), (.022, .241), (0, .241)], "Wood", "#c89a63", 24)
    k.tube([(.034 * math.cos(a), .034 * math.sin(a), .170 + .002 * math.sin(3 * a)) for a in np.linspace(0, TAU, 25)[:-1]], .0032, "Fabric", dark, 8, closed=True)
    shield(k, oval(0, 0, .046, .040, 40), r, .074, CREAM); shield(k, oval(0, 0, .0425, .0365, 40), r, .074, mix(col, WHITE, .72), .0018)
    return k


@model("FlesBlauw")
def blauw():
    k = bottle("KleinFlesBlauw", "#38a8ff", "#1c4f9c"); r, z, G = .062, .070, "#6d7480"
    for s in (-1, 1): shield(k, oval(s * .0135, .0175, .0105, .0105), r, z, G, .0026); shield(k, oval(s * .0135, .0175, .0065, .0065), r, z, "#f3a7b4", .0032)      # a mouse: ears, face, eyes, nose, whiskers
    shield(k, oval(0, .000, .0185, .0165), r, z, G, .0036); shield(k, oval(0, -.007, .0100, .0080), r, z, "#a7adb6", .0042)
    for s in (-1, 1):
        shield(k, oval(s * .0075, .0045, .0030, .0036), r, z, INK, .0046); shield(k, oval(s * .0066, .0058, .0010, .0012), r, z, WHITE, .0050)
        for a in (-.2, .12): shield(k, [(s * .006, -.006 + a * .004), (s * .024, -.006 + a * .03), (s * .024, -.0053 + a * .03), (s * .006, -.0052 + a * .004)], r, z, INK, .0050)
    shield(k, oval(0, -.0035, .0028, .0022), r, z, "#e56b86", .0052); return k


@model("FlesRood")
def rood():
    k = bottle("KleinFlesRood", "#ff6a2a", "#9c2f1c"); r, z = .062, .072
    # a boy as high as a tower: he stands with his feet between two little houses and holds up his arms
    for s in (-1, 1):
        shield(k, [(s * .034, -.024), (s * .018, -.024), (s * .018, -.013), (s * .026, -.006), (s * .034, -.013)], r, z, "#5b86b8" if s > 0 else "#d8a24a", .0026)
        shield(k, [(s * .0090, -.026), (s * .0025, -.026), (s * .0025, -.006), (s * .0090, -.006)], r, z, "#2d4a78", .0032)
        shield(k, [(s * .006, .012), (s * .021, .025), (s * .0245, .021), (s * .009, .004)], r, z, "#e8b38c", .0030)
    shield(k, [(-.011, -.008), (.011, -.008), (.012, .013), (-.012, .013)], r, z, "#e33b30", .0036); shield(k, oval(0, .021, .0085, .0088), r, z, "#f0c09a", .0042)
    shield(k, [(-.0088, .021), (.0088, .021), (.0075, .0295), (0, .0322), (-.0075, .0295)], r, z, "#5a3a22", .0048)
    for s in (-1, 1): shield(k, oval(s * .0032, .0190, .0011, .0014), r, z, INK, .0052)
    return k


@model("FlesGroen")
def groen():
    k = bottle("KleinFlesGroen", "#58e25c", "#1f6d2c"); r, z = .062, .074
    # himself: a face that laughs
    shield(k, oval(0, -.001, .021, .022), r, z, "#f0c09a", .0026); shield(k, [(-.0225, .002), (-.020, .015), (-.010, .025), (.004, .0265), (.016, .021), (.0225, .008), (.0215, .003), (.012, .011), (-.004, .008), (-.015, .012)], r, z, "#5a3a22", .0034)
    for s in (-1, 1): shield(k, oval(s * .0078, .0005, .0030, .0040), r, z, INK, .0036); shield(k, oval(s * .0070, .0022, .0010, .0013), r, z, WHITE, .0042); shield(k, oval(s * .0135, -.0075, .0036, .0026), r, z, "#ef9a86", .0036)
    shield(k, [(-.0095, -.0085), (.0095, -.0085), (.0065, -.0145), (0, -.0168), (-.0065, -.0145)], r, z, "#b9382f", .0036); shield(k, [(-.0080, -.0085), (.0080, -.0085), (.0070, -.0108), (-.0070, -.0108)], r, z, WHITE, .0042); return k


# A dandelion as a parachute. In his own metres: the hands hold the stem at z 0.
@model("Paraplu")
def paraplu():
    k = Mesh("KleinParaplu"); k.tube([(0, 0, -.25), (.01, 0, .3), (0, 0, .86)], .017, "Plain", "#b9cf7c", 10, smooth=4); k.ball(0, 0, -.30, .035, .035, .075, "Plain", "#8a6a3c", 12, 8)
    rng = np.random.default_rng(4)
    for i in range(72):
        a = i * 2.39996; t = (i + .5) / 72; out = .22 + .86 * math.sqrt(t); up = .86 + .46 * (1 - t) + .05 * rng.random(); d = np.array([math.cos(a), math.sin(a)])
        q = [(0, 0, .84), (d[0] * out * .5, d[1] * out * .5, .84 + (up - .84) * .8), (d[0] * out, d[1] * out, up)]
        k.tube(q, .0055, "Plain", "#f4f2e6", 5, r1=.003, smooth=3, caps=False)
        for j in range(9):
            b = j * TAU / 9 + a; e = np.array([math.cos(b), math.sin(b)]) * (.085 + .02 * rng.random())
            k.tube([q[2], (q[2][0] + e[0], q[2][1] + e[1], up + .055)], .0034, "Lamp", "#fffdf4", 4, r1=.0012, caps=False)
    return k


# ---------------------------------------------------------------- his racing car: a wind-up toy, thirty centimetres long, open, with a key that turns
AUTO = dict(as_voor=.093, as_achter=-.092, spoor=.066, wiel=.034, breed=.036)


def auto(R="#e3261f", W="#fbfaf5", Y="#ffc629", lak="Gloss"):
    k = Mesh("KleinAuto")
    k.ball(.005, 0, .043, .140, .047, .022, lak, R, 40, 14, e=(.55, .5)); k.ball(.092, 0, .047, .062, .034, .020, lak, R, 32, 12, e=(.8, .8))          # belly and nose
    k.ball(-.078, 0, .060, .058, .040, .026, lak, R, 32, 12, e=(.7, .7))                                                                                       # the tail behind him
    for s in (-1, 1):
        k.ball(-.018, s * .043, .044, .062, .016, .019, "Gloss", W, 28, 10, e=(.6, .6))                                                                             # side boxes with a stripe
        k.ball(.036, s * .0435, .045, .010, .0145, .0125, "Plain", INK, 20, 8, e=.6)
        for q in (-1, 1): k.tube([(AUTO["as_voor"] + q * .012, s * .026, .036), (AUTO["as_voor"], s * .050, .034)], .0026, "Chrome", WHITE, 8)
    k.box(.060, .150, -.0085, .0085, .0662, .0672, "Gloss", W, .0004); k.box(-.128, -.030, -.0085, .0085, .0852, .0862, "Gloss", W, .0004)
    k.ball(-.012, 0, .061, .036, .029, .012, "Plain", INK, 28, 10, e=.6); k.tube([(-.012 + .040 * math.cos(a), .032 * math.sin(a), .0665) for a in np.linspace(0, TAU, 33)[:-1]], .0036, "Gloss", W, 10, closed=True)       # where he sits
    k.box(.148, .166, -.066, .066, .020, .024, lak, Y, .0015); [k.box(.140, .168, s * .066 - .0025, s * .066 + .0025, .016, .034, lak, R, .0012) for s in (-1, 1)]        # wings
    k.box(-.166, -.140, -.060, .060, .098, .102, lak, Y, .0015); [k.box(-.168, -.134, s * .060 - .0025, s * .060 + .0025, .078, .108, lak, R, .0012) for s in (-1, 1)]; [k.box(-.150, -.140, s * .020 - .002, s * .020 + .002, .066, .099, "Plain", INK, .001) for s in (-1, 1)]
    for s in (-1, 1):
        k.ball(.128, s * .020, .056, .010, .010, .010, "Lamp", "#fff2c0", 16, 10); k.tube([(-.100, s * .018, .044), (-.150, s * .024, .044), (-.160, s * .024, .050)], .006, "Chrome", WHITE, 12)
    k.ball(.150, 0, .046, .010, .010, .008, "Plain", INK, 14, 8)
    # his number, a five-pointed star, on the nose and on both sides
    star = [(math.sin(i * math.pi / 5) * (.0135 if i % 2 == 0 else .006), math.cos(i * math.pi / 5) * (.0135 if i % 2 == 0 else .006)) for i in range(10)]
    for s in (-1, 1):
        with k.at(-.018, s * .0592, .045, yaw=s * math.pi / 2): k.plate(star, .002, lak, Y)
    k.tube([(-.140, 0, .066), (-.158, 0, .066)], .004, "Chrome", WHITE, 12)
    # the wheel his hands hold (IslandHero.inl: WheelAt, WheelRadius, WheelTilt, a fifteenth as big), and a little screen before it
    c, t = np.array((.0035, 0, .0747)), math.radians(28); e = np.array((math.sin(t), 0, math.cos(t))); k.tube([c + .0068 * (math.cos(a) * np.array((0, 1, 0)) + math.sin(a) * e) for a in np.linspace(0, TAU, 21)[:-1]], .0011, "Satin", INK, 8, closed=True)
    k.rod(tuple(c), (.017, 0, .0655), .0010, "Metal", "#c9ced1", 8); k.box(c[0] - .0006, c[0] + .0006, -.0062, .0062, c[2] - .0008, c[2] + .0008, "Satin", INK, .0003)
    k.tube([(.026 - .010 * (y / .020) ** 2, y, .0665 + .0125 * (1 - (y / .022) ** 2)) for y in np.linspace(-.021, .021, 15)], .0011, "Chrome", WHITE, 8)
    P = np.array([[(.028 - .010 * (y / .020) ** 2 - .002 * h, y, .0665 + (.0125 * (1 - (y / .022) ** 2)) * h) for h in (0, 1)] for y in np.linspace(-.021, .021, 15)]); k.grid(P, np.broadcast_to((.95, 0, .3), P.shape), P[..., 1:], "Clear", "#cfe9f5")
    return k


for _n, _c in (("Rood", ("#e3261f", "#fbfaf5", "#ffc629")), ("Blauw", ("#1f6fe0", "#fbfaf5", "#ff8a1f")), ("Geel", ("#ffc21a", "#22252b", "#e3261f")), ("Groen", ("#35a845", "#fbfaf5", "#8a4fd0")), ("Goud", ("#f2b632", "#fff6dc", "#ffd76a", "Metal"))):
    OUT["Auto" + _n] = (lambda c: (lambda: auto(*c)))(_c)


@model("Wiel")
def wiel():
    """One wheel round y, the outside at +y."""
    k = Mesh("KleinWiel"); r, w = AUTO["wiel"], AUTO["breed"] / 2
    with k.at(0, 0, 0, roll=math.pi / 2):
        pass
    prof = [(r * .62, -w), (r * .90, -w), (r * .985, -w * .78), (r, -w * .5), (r, w * .5), (r * .985, w * .78), (r * .90, w), (r * .62, w)]
    t = Mesh("t"); t.lathe(prof, "Satin", INK, 40, crease=50)
    for i in range(24):
        a = i * TAU / 24; t.boxes([(0, 0, 0)], [(.0032, .004, 2 * w * .84)], "Satin", INK, .0008, Rm=rot(a), uvoff=None) if False else None
    t.lathe([(0, w * .55), (r * .30, w * .62), (r * .40, w * .30), (r * .60, w * .42), (r * .64, w * .86), (r * .62, w)], "Gloss", "#ffc629", 32, crease=30); t.lathe([(r * .62, -w), (r * .60, -w * .6), (0, -w * .5)], "Gloss", "#ffc629", 32, crease=30)
    for i in range(5):
        a = i * TAU / 5; t.ball(r * .47 * math.cos(a), r * .47 * math.sin(a), w * .42, .0036, .0036, .003, "Chrome", WHITE, 10, 6)
    t.ball(0, 0, w * .62, .0060, .0060, .004, "Chrome", WHITE, 14, 8)
    # lying round z it was made; upright round y it goes along
    M = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], float)
    k.stack.append((M, np.zeros(3), 1.)); k.add(t); k.stack.pop(); return k


@model("Sleutel")
def sleutel():
    """The key in its back: turns round x."""
    k = Mesh("KleinSleutel"); k.tube([(0, 0, 0), (-.022, 0, 0)], .0036, "Chrome", WHITE, 12)
    for s in (-1, 1): k.tube([(-.026, s * (.004 + .013 + .012 * math.cos(a)), .012 * math.sin(a)) for a in np.linspace(0, TAU, 21)[:-1]], .0034, "Chrome", WHITE, 10, closed=True)
    return k


# ---------------------------------------------------------------- the great course
import baanspul, dieren, reus, huisspul, tuin
OUT.update(baanspul.ALL); OUT.update(dieren.ALL); OUT.update(reus.ALL); OUT.update(huisspul.ALL); OUT.update(tuin.ALL)


def los(file):
    """Everything that stands still in his house while he is small, as bare triangles: what bake.py lays on the map."""
    T = []
    def take(m):
        for d in m.parts.values():
            P = np.concatenate(d["P"]); q = np.concatenate(d["q"]) if d["q"] else np.zeros((0, 4), int); t = np.concatenate(d["t"]) if d["t"] else np.zeros((0, 3), int); T.append(P[np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]], t])])
    for n in baanspul.STUKKEN: take(baanspul.ALL["Baan" + n]())
    x, y, z, yaw = baanspul.poort_plek(); g = Mesh("g")
    with g.at(x, y, z, yaw): g.add(baanspul.poort())
    take(g); [take(f()) for f in (*huisspul.VAST, tuin.vast)]; v = np.concatenate(T).astype(np.float32); np.savez(file, v=v); print("los", len(v), "triangles")


# ----------------------------------------------------------------
def bake(names=None):
    made = {}
    for n, f in OUT.items():
        if names and n not in names: continue
        m = f(); m.name = "Klein" + n; made[n] = m
    return made


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    if argv[:1] == ["fbx"]:
        import fbx; fbx.write(bake(argv[1:]), ROOT / "Art" / "Klein", whole=not argv[1:])
    elif argv[:1] == ["los"]:
        los(ROOT / "tmp" / "klein.npz")
    else:
        for n, m in bake(argv).items():
            V = np.concatenate([v for d in m.parts.values() for v in d["P"]]); print("%-14s %7d tris  %s .. %s  %s" % (n, m.tris(), V.min(0).round(3), V.max(0).round(3), sorted(m.parts)))
