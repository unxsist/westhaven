"""The Boemterrein: the press that is a hungry mouth, the flat with its face and the chimney that come down and stand up again, the bunker with its two
plungers, the paint cannons with the white wall that is a colouring picture, the ground, and scrap to dress it all. The measures are read from
Source/Eiland/IslandSloop.h. Metres: x east, y south, z up. What stands still has its origin in the middle of the ground (BoomX, BoomY) at its height;
what moves has its origin where it turns. Panels of the flat look along +x."""
import re
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from kade import smooth, boogje
from lanceer import opvlak, rand, lampje, schijnwerper
from vlucht import vorm
_t = (ROOT / "Source" / "Eiland" / "IslandSloop.h").read_text(encoding="utf8")
M = {}
for _k, _v in re.findall(r"\b([A-Z]\w+)=(-?[\d.]+)", _t):
    M.setdefault(_k, float(_v))
HX, HY, HH, HD, HT, HW = M["HapX"], M["HapY"], M["HapHalf"], M["HapDeep"], M["HapHigh"], M["HapWall"]
FX, FY, BAY, ST, FD = M["FlatX"], M["FlatY"], M["Bay"], M["Storey"], M["FlatDeep"]
PX, PY, PH, RINGS = M["PipeX"], M["PipeY"], M["PipeHigh"], int(M["Rings"])
KX, KY, KG = M["KnobX"], M["KnobY"], M["KnobGap"]
GX, GY, GZ, GL, GH = M["GunX"], (42.0, 54.0), M["GunZ"], M["GunLong"], M["GunHigh"]
MX, M0, M1, MH = M["WallX"], M["WallFrom"], M["WallTo"], M["WallHigh"]
GEEL, INKT, WIT2, ROOD, TONG, PAARS, GROEN, BLAUW = "#f3b61f", "#1d2126", "#f6f4ec", "#d5402b", "#e8697c", "#6b4a9c", "#4f9d4a", "#2f7fc4"
VERF = ["#e63b2e", "#2f86e0", "#ffc21e", "#46b04a", "#e0559f", "#7a4fc0"]
OWN_ = OWNPAINT
dice = np.random.default_rng(27)


def strepen(p, x0, x1, y0, y1, z, n=0, mat="lijnhof"):
    """Yellow and black, slanting, on the ground."""
    strook(p, x0, x1, y0, y1, z, mat, GEEL)
    w = min(x1 - x0, y1 - y0)
    long_x = x1 - x0 > y1 - y0
    L = (x1 - x0) if long_x else (y1 - y0)
    step = w * 1.15
    for k in np.arange(0, L - w * .5, step):
        a = [(k, 0), (k + step * .5, 0), (k + step * .5 + w * .6, w), (k + w * .6, w)]
        a = [(min(u, L), v) for u, v in a]
        flatten(p, [(x0 + u, y0 + v) if long_x else (x0 + v, y0 + u) for u, v in a], z + .004, mat, "#22252a")


# ------------------------------------------------------------ the ground
def grond():
    p = Part()
    # gravel with an edge that wanders
    o = []
    for (ax, ay), (bx, by) in zip([(-57, -114), (57, -114), (57, 114), (-57, 114)], [(57, -114), (57, 114), (-57, 114), (-57, -114)]):
        L = math.hypot(bx - ax, by - ay)
        n = int(L / 3.2)
        for k in range(n):
            t = k / n
            q = 1.4 * math.sin(k * 1.7 + ax) * math.sin(k * .61 + by) + .5 * math.sin(k * 3.1)
            nx, ny = (by - ay) / L, -(bx - ax) / L
            o.append((ax + (bx - ax) * t + nx * q, ay + (by - ay) * t + ny * q))
    flatten(p, o, .020, "grondpuin")
    # floors of concrete where something stands or drives
    for x0, x1, y0, y1 in ((-8.5, 8.5, -113.6, -64), (HX - 8.6, HX + 11.6, HY - 19, HY + 19), (-9.5, 39.5, 34, 63.5), (FX - 16.5, FX + 16.5, FY - 7.2, FY + 7.2), (PX - 4.2, PX + 4.2, PY - 4.2, PY + 4.2)):
        flatten(p, rrect(x0, x1, y0, y1, 1.2, 5), .034, "grondhof")
    # where the flat and the chimney come down
    a, b = FX - 17.5, FX + 17.5
    for x0, x1, y0, y1 in ((a, b, FY - 16.8, FY - 16.2), (a, a + .6, FY - 16.2, FY - 7.4), (b - .6, b, FY - 16.2, FY - 7.4)):
        strepen(p, x0, x1, y0, y1, .042)
    for q in (-1, 1):
        strepen(p, PX - 29, PX - 4.5, PY + q * 4.4 - .3, PY + q * 4.4 + .3, .042)
    strepen(p, PX - 29.6, PX - 29, PY - 4.7, PY + 4.7, .042)
    cijfers(p, "PLAT", HX, HY - 14.2, .044, 3.2, "lijnhof", GEEL, PI, 1.3)
    # arrows into the mouth, shoes at the plungers, a big star where the run begins
    for k in range(3):
        y = HY - 10.6 + k * 1.75
        flatten(p, [(HX - 1.5, y), (HX, y + 1.0), (HX + 1.5, y), (HX + 1.5, y + .62), (HX, y + 1.62), (HX - 1.5, y + .62)], .044, "lijnhof", WIT2)
    for w, c in ((-1, ROOD), (1, BLAUW)):
        flatten(p, circle(KX + w * KG / 2, KY - .15, .98, 40), .044, "lijnhof", c)
        flatten(p, circle(KX + w * KG / 2, KY - .15, .84, 40), .048, "lijnhof", WIT2)
        for s in (-1, 1):
            f = np.array(smooth([(-.06, .26), (.07, .22), (.09, .02), (.055, -.12), (.07, -.24), (0, -.31), (-.07, -.24), (-.055, -.10), (-.09, .06)]))
            flatten(p, np.column_stack([f[:, 0] * -1 + KX + w * KG / 2 + s * .17, f[:, 1] - .10 + KY - .45]), .052, "lijnhof", c)
    flatten(p, np.array(ster(4.2)) + (0, -104), .044, "lijnhof", GEEL)
    flatten(p, np.array(ster(3.2)) + (0, -104), .048, "lijnhof", ROOD)
    for q in (-1, 1):
        lijn(p, [(q * 7.4, -112), (q * 7.4, -66)], .25, .042, "lijnhof", WIT2, (3.0, 2.0))
    # black circles where something went off
    for x, y, r in ((0, 18, 5.5), (-7, 21, 3.4), (9, 20, 3.0), (-22, 6, 3.6), (17, 8, 4.2), (4, 32, 2.8)):
        n = 40
        a = np.linspace(0, 2 * PI, n + 1)[:-1]
        rr = r * (1 + .22 * np.sin(a * 5 + x) + .16 * np.sin(a * 9 + y) + .10 * np.sin(a * 17))
        flatten(p, np.column_stack([x + rr * np.cos(a), y + rr * np.sin(a)]), .026, "lijnpuin", "#2b2724")
        flatten(p, np.column_stack([x + rr * .62 * np.cos(a + .2), y + rr * .62 * np.sin(a + .2)]), .030, "lijnpuin", "#191716")
    return p


def rand_blok():
    """A block of the fence: 4 m, concrete with slanting stripes, a loop of steel to lift it, an old tyre on it now and then. Colour of the copy."""
    p = Part()
    prof = [(-.36, 0), (.36, 0), (.36, .14), (.16, .42), (.12, .98), (-.12, .98), (-.16, .42), (-.36, .14)]
    p.sweep([(-1.98, 0, 0), (1.98, 0, 0)], [(u, v) for u, v in prof], "beton", "#d3cfc4")
    for q in (-1, 1):
        for k in range(5):
            x = -1.75 + k * .78
            pts = np.array([(x, .46), (x + .36, .46), (x + .56, .94), (x + .20, .94)])
            for col, d in ((OWN_, 0),):
                V, T = vorm(pts)
                y = q * (.16 - (V[:, 1] - .42) * (.04 / .56) + .004)
                P = np.column_stack([V[:, 0], y, V[:, 1]])
                n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
                T = np.where((n[:, 1] * q < 0)[:, None], T[:, ::-1], T)
                p.add("lak", P, T, None, None, col)
    for x in (-1.2, 1.2):
        p.pipe([(x - .12, 0, .95), (x - .12, 0, 1.08), (x + .12, 0, 1.08), (x + .12, 0, .95)], .016, "lakroest", "#6b6259", 6)
    return p


# ------------------------------------------------------------ the press
def tand(p, x, y, z, w, h, up=False, out=-1):
    """A tooth with a round edge. Points down, or up."""
    s = -1 if not up else 1
    q = Part()
    prof = smooth([(-w / 2, 0), (-w / 2, -h * .55), (-w * .30, -h * .95), (0, -h), (w * .30, -h * .95), (w / 2, -h * .55), (w / 2, 0)], 4) if False else [(-w / 2, 0), (-w / 2, -h * .55), (-w * .38, -h * .86), (-w * .16, -h), (w * .16, -h), (w * .38, -h * .86), (w / 2, -h * .55), (w / 2, 0)]
    o = [(a, b * (-1 if up else 1)) for a, b in prof]
    q.prism(o, -.16, .16, "laknieuw", WIT2)
    p.put(Part().put(q, R=rotx(PI / 2)), [(x, y, z)])


def hap_lijf():
    """The head with its two cheeks: a big yellow machine with a mouth. The mouth is open to the north (-y) and to the south."""
    p = Part()
    X = HH + HW
    huid, donker = "#f5a81c", "#3b3f45"
    # cheeks: a frame of steel with a round front, plates, rivets
    for q in (-1, 1):
        a, b = sorted((q * HH, q * X))
        p.box(a, b, -HD, HD, 0, HT + .3, "laknieuw", huid, .22)
        p.box(a - (.06 if q < 0 else 0), b + (.06 if q > 0 else 0), -HD - .12, HD + .12, 0, .55, "lak", donker, .10)
        # the lips: a thick rubber roll round the opening
        for y in (-HD, HD):
            p.pipe([(q * (HH + .12), y, .5), (q * (HH + .12), y, HT * .5), (q * (HH + .12), y, HT + .2)], .30, "rubber", "#b2323c", 14)
        # big springs and hoses on the outside, a gauge
        for y in (-2.6, 2.6):
            n = 9 * 14
            t = np.linspace(0, 9 * 2 * PI, n)
            p.pipe(np.column_stack([q * (X + .42) + .34 * np.cos(t), y + .34 * np.sin(t), .9 + 2.6 * t / t[-1]]), .062, "staal", "#c9ced2", 8)
            p.cyl((q * (X + .42), y, .35), (q * (X + .42), y, .9), .46, "lak", donker, 20)
            p.cyl((q * (X + .42), y, 3.5), (q * (X + .42), y, 4.0), .46, "lak", donker, 20)
            p.cyl((q * (X + .42), y, .9), (q * (X + .42), y, 3.5), .15, "steel", "#dfe3e6", 14)
        for k in range(3):
            z = 5.2 + .5 * k
            p.pipe([(q * (X - .1), -1.6 + k * .3, z), (q * (X + .55 + .1 * k), -1.0 + k * .3, z - .3), (q * (X + .55 + .1 * k), .8 + k * .3, z - .8), (q * (X - .1), 1.6 + k * .2, z - 1.0)], .09, "rubber", "#22262a", 9)
        p.cyl((q * X, 0, 2.2), (q * (X + .12), 0, 2.2), .62, "laknieuw", WIT2, 32)
        p.cyl((q * X, 0, 2.2), (q * (X + .09), 0, 2.2), .74, "steel", "#8b9298", 32)
        r, u = ((0, -1, 0), (0, 0, 1)) if q < 0 else ((0, 1, 0), (0, 0, 1))
        r = (0, 1, 0) if q < 0 else (0, -1, 0)
        opvlak(p, [(-.03, 0), (.03, 0), (.012, .5), (-.012, .5)], (q * (X + .125), 0, 2.2), r, u, "laknieuw", ROOD, .004)
    # the head: rounded, with a brow over the mouth
    prof = [(-HD - .2, HT + .1), (-HD - .75, HT + .55), (-HD - .85, HT + 1.4), (-HD - .3, HT + 3.6), (-HD + 1.0, HT + 4.7), (HD - 1.0, HT + 4.7), (HD + .3, HT + 3.6), (HD + .85, HT + 1.4), (HD + .75, HT + .55), (HD + .2, HT + .1)]
    prof = np.array(oval(prof))
    grid = []
    xs = np.array([-X - .25, -X - .10, -X + .15, X - .15, X + .10, X + .25])
    ins = np.array([.55, .22, 0, 0, .22, .55])
    mid = np.array([0, HT + 2.3])
    for x, i in zip(xs, ins):
        d = prof - mid
        L = np.linalg.norm(d, axis=1)[:, None]
        q = mid + d * (1 - i / np.maximum(L, 1))
        grid.append(np.column_stack([np.full(len(q), x), q]))
    p.sheet(np.array(grid), "laknieuw", huid, None, True, False, True, False)      # was inside out: he looked into its head
    for x, i, f in ((xs[0], ins[0], False), (xs[-1], ins[-1], True)):
        d = prof - mid
        q = mid + d * (1 - i / np.maximum(np.linalg.norm(d, axis=1)[:, None], 1))
        V, T = vorm(q)
        P = np.column_stack([np.full(len(V), x), V])
        n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])[:, 0]
        T = np.where((n * (1 if f else -1) < 0)[:, None], T[:, ::-1], T)
        p.add("laknieuw", P, T, None, None, huid)
    # stripes of the brow, bolts, spots
    for y, s in ((-HD - .86, -1), (HD + .86, 1)):
        n = 13
        for k in range(n):
            x = -X + (2 * X) * (k + .5) / n
            if k % 2:
                continue
            w = X / n
            o = [(-w - .22, -.42), (w - .22, -.42), (w + .22, .42), (-w + .22, .42)]
            opvlak(p, o, (x, y + s * .015, HT + 1.02), (1 if s > 0 else -1, 0, 0), (0, 0, 1), "laknieuw", INKT, .005)
    # sockets for the eyes, nostrils, horns that are exhausts, a tuft of cables
    for q in (-1, 1):
        p.lathe([(1.62, -.5), (1.66, .1), (1.52, .42), (1.40, .46)], "lak", donker, 36, (q * 2.05, -3.3, HT + 4.75))
        p.lathe([(.36, 0), (.42, .10), (.30, .16), (.22, .05), (.20, -.20), (.001, -.22)], "rubber", "#4a2f12", 22, (q * .75, -HD - .52, HT + 2.35), turn=(0, 2 * PI)) if False else None
        c = Part().lathe([(.40, 0), (.44, .12), (.32, .20), (.23, .06), (.20, -.25), (.001, -.27)], "rubber", "#5a3413", 22)
        p.put(c, [(q * .78, -HD - .56, HT + 2.35)], R=rotx(PI / 2 - .32))
        h = np.array([(q * (X - .6), 1.6, HT + 4.3), (q * (X - .4), 1.8, HT + 5.4), (q * (X + .1), 1.9, HT + 6.3), (q * (X + .15), 1.8, HT + 7.3)])
        p.pipe(boog3(h, 14), .32, "steel", "#aab1b6", 18)
        p.lathe([(.32, 0), (.42, .02), (.42, .30), (.30, .32), (.27, .05)], "staal", "#6d7378", 20, tuple(h[-1] - (0, 0, .15)))
    for k in range(9):
        a = -PI / 2 + (k - 4) * .30
        t = np.linspace(0, 1, 9)
        p.pipe(np.column_stack([(.25 + 1.3 * t) * math.cos(a) * .7 + .1 * np.sin(6 * t + k), 1.2 + (.2 + .8 * t) * .5 * math.sin(a * 1.7 + k), HT + 4.6 + 1.5 * t - 1.1 * t * t]), .05 + .02 * (k % 2), "rubber", [ROOD, PAARS, BLAUW][k % 3], 7)
    # its name, and what it says when somebody comes out
    write_on(p, "HAP!", (0, -HD - .60, HT + 3.0 - .35), (-1, 0, 0), unit(np.array([0, .24, 1.0])), 1.5, .10, "laknieuw", WIT2) if False else None
    b = Part().box(-3.5, 3.5, -.14, .14, 0, 2.1, "laknieuw", BLAUW, .12)
    write_on(b, "HAP!", (0, -.15, .42), (-1, 0, 0), (0, 0, 1), 1.75, .07, "laknieuw", WIT2)
    write_on(b, "LEKKER!", (0, .15, .55), (1, 0, 0), (0, 0, 1), 1.25, .07, "laknieuw", WIT2)
    for k in range(40):                                                    # little lamps all round, on both sides
        t = k / 40 * 18.0
        x, z = (-3.4 + t, .10) if t < 6.8 else (3.4, .10 + t - 6.8) if t < 8.7 else (3.4 - (t - 8.7), 2.0) if t < 15.5 else (-3.4, 2.0 - (t - 15.5) / 2.5 * 1.9)
        for s in (-1, 1):
            b.ball((x, s * .16, z), .075, "bordlicht", ["#ffd24a", "#ff7a4a"][k % 2], 8, 4)
    p.put(b, [(0, .6, HT + 9.0)])                                          # above the eyes: from the ground they hide whatever stands lower
    for q in (-1, 1):
        p.cyl((q * 2.4, .6, HT + 4.4), (q * 2.4, .6, HT + 9.1), .10, "lak", donker, 10)
        p.cyl((q * 2.4, .6, HT + 8.6), (q * 2.4, 2.6, HT + 4.4), .06, "lak", donker, 8)
    # the housing of the jaw from below, dark, with lamps
    p.box(-HH, HH, -HD + .1, HD - .1, HT + .28, HT + .34, "lak", "#24282c", 0)
    for x in (-2.3, 2.3):
        for y in (-3.4, 0, 3.4):
            p.cyl((x, y, HT + .28), (x, y, HT + .20), .16, "bordlicht", "#ffd9a0", 14)
    # the tongue: a red mat over the bed of the press that hangs out, with a groove
    n = 26
    y = np.linspace(-HD - 2.6, HD - .3, n)
    w = np.where(y < -HD, 1.55 + .55 * np.sqrt(np.clip((y + HD + 2.6) / 2.6, 0, 1)), 2.1)
    w[0] = .75
    u = np.linspace(-1, 1, 15)
    z = .055 + .055 * np.sqrt(np.clip((y + HD + 2.6) / 1.0, 0, 1))
    g = np.array([np.column_stack([w[i] * u, np.full(15, y[i]), z[i] * np.sqrt(np.clip(1 - u ** 4, 0, 1)) - .03 * np.exp(-(u / .07) ** 2)]) for i in range(n)])
    p.sheet(g, "rubber", TONG, None, True, flip=True)
    # bed: plates of steel beside the tongue
    p.box(-HH, HH, -HD, HD, 0, .035, "traanplaat", "#8d949a", 0)
    # stumps of teeth at the sides below
    for y0 in (-HD - .05, HD + .05):
        for q in (-1, 1):
            tand(p, q * (HH - .36), y0, .02, .52, .46, True)
    return p


def oval(o, n=6):
    """Rounds the corners of a closed outline a little (Chaikin)."""
    o = np.asarray(o, float)
    for _ in range(2):
        a, b = o, np.roll(o, -1, 0)
        o = np.stack([a * .75 + b * .25, a * .25 + b * .75], 1).reshape(-1, 2)
    return o


def boog3(p, n):
    p = np.asarray(p, float)
    t = np.linspace(0, len(p) - 1, n)
    out = []
    for s in t:
        i = min(int(s), len(p) - 2)
        f = s - i
        a, b, c, d = p[max(0, i - 1)], p[i], p[i + 1], p[min(len(p) - 1, i + 2)]
        out.append(.5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f * f + (3 * b - a - 3 * c + d) * f ** 3))
    return np.array(out)


def hap_kaak():
    """What comes down: a block of steel with teeth, on four shining rods. Origin: the middle of its underside when it is wide open (z HapHigh)."""
    p = Part()
    w, d = HH - .10, HD - .15
    p.box(-w, w, -d, d, .10, 1.25, "laknieuw", "#c8342b", .14)
    p.box(-w - .02, w + .02, -d - .02, d + .02, .42, .62, "lak", "#3b3f45", .04)
    p.box(-w + .25, w - .25, -d + .3, d - .3, 0, .12, "traanplaat", "#a7adb2", .03)
    n = 7
    for y in (-d + .05, d - .05):
        for k in range(n):
            x = -w + .32 + (2 * w - .64) * k / (n - 1)
            tand(p, x, y, .16, .62, .54 if k % 2 else .66)
    for x in (-1.9, 1.9):
        for y in (-3.2, 3.2):
            p.cyl((x, y, 1.2), (x, y, 5.4), .27, "steel", "#e6eaed", 22)
            p.lathe([(.44, 1.24), (.44, 1.50), (.30, 1.58), (.28, 1.58)], "lak", "#3b3f45", 22, (x, y, 0))
    p.cyl((0, 0, 1.2), (0, 0, 5.4), .62, "steel", "#d9dee2", 30)
    p.lathe([(.98, 1.24), (.98, 1.62), (.72, 1.76), (.63, 1.76)], "lak", GEEL, 30)
    return p


def hap_oog():
    """An eye: looks along +x. Origin in its middle."""
    p = Part()
    r = 1.30
    t = np.linspace(-PI / 2, PI / 2, 25)
    q = Part().lathe(np.column_stack([np.maximum(.002, r * np.cos(t)), r * np.sin(t)]), "gloss", "#fbfaf5", 48, hard=80)
    p.put(q, R=roty(PI / 2))
    for ang, lift, col in ((.52, .008, "#2f7fc4"), (.47, .012, "#4aa3e8"), (.30, .016, "#101316")):
        a = np.linspace(0, ang, 7)
        g = Part().lathe(np.column_stack([np.maximum(.001, (r + lift) * np.sin(a[::-1])), (r + lift) * np.cos(a[::-1])]), "gloss", col, 40, hard=80)
        p.put(g, R=roty(PI / 2))
    a = np.linspace(0, .10, 4)
    g = Part().lathe(np.column_stack([np.maximum(.001, (r + .024) * np.sin(a[::-1])), (r + .024) * np.cos(a[::-1])]), "bordlicht", "#ffffff", 20, hard=80)
    p.put(Part().put(Part().put(g, R=roty(PI / 2)), R=roty(-.26)), R=rotz(.22))
    return p


def hap_lid():
    """The lid over an eye: half a shell with a brow; turned round y it opens (0: half shut, looking along +x)."""
    p = Part()
    r = 1.40
    a = np.linspace(0, PI, 25)
    e = np.linspace(0, PI * .5, 10)
    g = np.array([[(-r * math.cos(t) * -1 * math.cos(0) if False else r * math.cos(t), r * math.sin(t) * math.cos(k), r * math.sin(t) * math.sin(k)) for t in a] for k in np.linspace(0, PI * .98, 19)])
    # round the axis y: from the front edge (angle 0) over the top to the back
    P = np.array([[(r * math.cos(k) * math.cos(b), r * math.sin(b), r * math.sin(k) * math.cos(b)) for b in np.linspace(-PI / 2, PI / 2, 25)] for k in np.linspace(.0, PI * .95, 20)])
    p.sheet(P, "laknieuw", "#f5a81c", None, True, False, False, True, True)
    b = np.linspace(-1.25, 1.25, 17)
    p.pipe(np.column_stack([(r + .02) * np.cos(b), (r + .02) * np.sin(b), b * 0]), .085, "laknieuw", INKT, 8)
    del g, e
    return p


def hap_paal():
    """The post with the handle: whoever stands here may let it bite. Seen from the west: a big red hand."""
    p = Part()
    p.box(-.45, .45, -.45, .45, 0, .14, "lak", "#3b3f45", .04)
    p.box(-.26, .26, -.30, .30, .14, 1.02, "laknieuw", GEEL, .07)
    p.cyl((0, -.34, .92), (0, .34, .92), .13, "steel", "#c9ced2", 18)
    for q in (-1, 1):
        opvlak(p, np.array(ster(.17)), (q * .265, 0, .55), (0, q * 1.0, 0) if q > 0 else (0, -1, 0), (0, 0, 1), "laknieuw", ROOD, .004) if False else None
    p.cyl((-.30, .52, 0), (-.30, .52, 2.7), .05, "lak", "#3b3f45", 10)
    b = Part().box(-.04, .04, -.62, .62, 0, .62, "laknieuw", WIT2, .05)
    for q in (-1, 1):
        write_on(b, "HAP!", (q * .042, 0, .16), (0, q * -1.0, 0) if q > 0 else (0, 1, 0), (0, 0, 1), .42, .02, "laknieuw", ROOD)
    p.put(b, [(-.30, .52, 2.5)])
    return p


def hap_hendel():
    """The handle: up is off. Turns round y."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, .92), .042, "steel", "#dfe3e6", 14)
    p.ball((0, 0, 1.0), .14, "gloss", ROOD, 22, 12)
    return p


# ------------------------------------------------------------ the flat
def paneel(kind):
    """A piece of the front: 4.4 wide, a storey high, .36 thick, outside +x, origin in its middle. Colour of the copy on its concrete."""
    p = Part()
    w, h, t = BAY / 2 - .015, ST / 2 - .012, .18
    grijs = "#cfcabd"
    if kind == "Dicht":
        p.box(-t, t, -w, w, -h, h, "beton", grijs, .02)
        for z in (-h * .34, h * .34):
            p.box(t - .01, t + .015, -w + .12, w - .12, z - h * .30, z + h * .30, "lak", OWN_, .02)
        return p
    if kind == "Vloer":
        p.box(-BAY + .02, BAY - .02, -FD / 2 + .3, FD / 2 - .3, -.14, .14, "beton", "#b9b4a7", .02)
        for y in (-FD / 2 + .3, FD / 2 - .3):
            for x in np.arange(-BAY + .5, BAY, .6):
                s = 1 if y > 0 else -1
                p.pipe([(x, y - s * .02, 0), (x + .02, y + s * .10, .02), (x + .05, y + s * .16, -.09)], .012, "lakroest", "#6b4a35", 5)
        return p
    if kind == "Dak":
        p.box(-BAY + .02, BAY - .02, -FD / 2 + .3, FD / 2 - .3, -.14, .14, "beton", "#a19c90", .02)
        for y0, y1 in ((-FD / 2, -FD / 2 + .32), (FD / 2 - .32, FD / 2)):
            p.box(-BAY + .01, BAY - .01, y0, y1, -.05, .80, "beton", "#cfcabd", .03)
        p.box(-1.9, -.5, -1.2, .4, .14, 1.1, "lak", "#9aa1a6", .04)
        p.cyl((1.2, .6, .14), (1.2, .6, 1.0), .22, "lak", "#7c8388", 18)
        p.lathe([(.36, 1.0), (.36, 1.18), (.001, 1.36)], "lak", "#7c8388", 18, (1.2, .6, 0))
        p.cyl((2.6, -.8, .14), (2.6, -.8, 3.4), .03, "steel", "#c9ced2", 8)
        for z in (2.4, 2.8, 3.2):
            p.cyl((2.6, -.8 - .55, z), (2.6, -.8 + .55, z), .016, "steel", "#c9ced2", 6)
        return p
    hole = (-1.18, 1.18, -.62, .92) if kind != "Deur" else (-1.0, 1.0, -h, .95)
    a, b, c, d = hole
    for y0, y1, z0, z1 in ((-w, a, -h, h), (b, w, -h, h), (a, b, d, h)) + (((a, b, -h, c),) if c > -h + .01 else ()):
        p.box(-t, t, y0, y1, z0, z1, "beton", grijs, .012)
    p.box(t - .01, t + .02, -w + .10, a - .22, -h + .14, h - .14, "lak", OWN_, .02)
    p.box(t - .01, t + .02, b + .22, w - .10, -h + .14, h - .14, "lak", OWN_, .02)
    kozijn, glas = "#f1efe8", "#22384a"
    if kind == "Deur":
        p.box(-.06, .02, a, b, -h, d, "darkglass", "#2a4256", 0)
        for y in (a + .05, -.0, b - .05):
            p.box(-.05, .10, y - .05, y + .05, -h, d, "laknieuw", ROOD, .01)
        p.box(-.05, .10, a, b, d - .10, d, "laknieuw", ROOD, .01)
        for y in (-.22, .22):
            p.cyl((.10, y, -.5), (.10, y, .1), .022, "steel", "#dfe3e6", 8)
        p.box(t, t + 1.1, a - .4, b + .4, d + .12, d + .26, "laknieuw", ROOD, .04)
        for y in (a - .2, b + .2):
            p.cyl((t, y, d + .5), (t + .95, y, d + .26), .02, "steel", "#8b9298", 6)
        return p
    p.box(-.08, -.02, a, b, c, d, "raam" if False else "darkglass", glas, 0)
    for y0, y1, z0, z1 in ((a, a + .08, c, d), (b - .08, b, c, d), (a, b, c, c + .08), (a, b, d - .08, d), (-.04, .04, c, d)):
        p.box(-.10, .04, y0, y1, z0, z1, "laknieuw", kozijn, .01)
    p.box(t - .06, t + .16, a - .10, b + .10, c - .10, c, "beton", "#e2ded2", .02)
    if kind == "Raam":                                                              # curtains, a cat on the sill
        for s in (-1, 1):
            y = np.linspace(0, .62, 13)
            z = np.array([c + .08, d - .08])
            g = np.array([np.column_stack([np.full(13, -.012) + .018 * np.sin(y * 34), s * (b - .10 - y), np.full(13, q)]) for q in z])
            p.sheet(g, "fabric", "#e9a04a" if s > 0 else "#e9a04a", None, True, False, False, s > 0, True)
    if kind == "Bloem":
        p.box(t + .02, t + .34, a + .05, b - .05, c - .30, c - .02, "laknieuw", "#8a5a34", .03)
        for k in range(22):
            y = a + .16 + (b - a - .32) * (k + .5) / 22
            x = t + .18 + .09 * math.sin(k * 2.1)
            z = c + .06 + .10 * (.5 + .5 * math.sin(k * 3.7))
            p.cyl((x, y, c - .05), (x, y, z), .010, "leaf" if False else "paint", "#4f8a3a", 5)
            p.ball((x, y, z + .05), .075, "paint", ["#e63b2e", "#ffc21e", "#e0559f", "#ffffff"][k % 4], 8, 5)
            p.ball((x + .04, y + .05, c - .01), .085, "paint", "#4c8f3d", 7, 4)
    if kind == "Balkon":
        p.box(t, t + 1.15, -w + .12, w - .12, -h + .02, -h + .20, "beton", "#c4bfb2", .02)
        q = [(t + .02, -w + .16, -h + .20), (t + 1.10, -w + .16, -h + .20), (t + 1.10, w - .16, -h + .20), (t + .02, w - .16, -h + .20)]
        reling(p, q, 1.0, .55, "laknieuw", WIT2, .02, False, False)
        g = np.array([np.column_stack([np.full(9, t + 1.12), np.linspace(-w + .2, w - .2, 9), np.full(9, z)]) for z in (-h + .28, -h + 1.05)])
        p.sheet(g, "lak", OWN_, None, False, False, False, False, True)
        for y, col in ((-1.2, "#e63b2e"), (-.75, "#2f86e0"), (-.2, "#ffffff")):                 # washing on a line
            p.box(t + .50, t + .53, y - .17, y + .17, .15, .62, "fabric", col, 0)
        p.cyl((t + .515, -w + .2, .66), (t + .515, w - .2, .66), .008, "touw" if False else "paint", "#e8e4da", 5)
    return p


def gezicht(wat):
    """Pieces of its face, outside +x, origin at the plane of the wall."""
    p = Part()
    vl = lambda o, x, col, mat="laknieuw": opvlak(p, o, (x, 0, 0), (0, -1, 0), (0, 0, 1), mat, col)
    def schijf(o, x0, x1, col, mat="laknieuw"):
        o = np.asarray(o, float)
        q = Part().prism([(a, b) for a, b in o], 0, x1 - x0, mat, col)
        # prism in x-y, thickness z -> right (0,-1,0), up (0,0,1), out +x
        R = np.array([[0, 0, 1.0], [-1.0, 0, 0], [0, 1.0, 0]])
        p.put(q, [(x0, 0, 0)], R=R)
    if wat == "Oog":
        schijf(circle(0, 0, 1.88, 56), 0, .16, INKT)
        schijf(circle(0, 0, 1.68, 56), .10, .24, "#fbfaf5", "gloss")
    if wat == "Pupil":
        schijf(circle(0, 0, .82, 44), 0, .05, "#13161a", "gloss")
        schijf(circle(.26, .28, .24, 24), .04, .07, "#ffffff", "bordlicht")
        schijf(circle(-.24, -.30, .11, 18), .04, .07, "#ffffff", "bordlicht")
    if wat == "Brauw":
        o = smooth([(-1.9, -.10), (-1.2, .26), (0, .42), (1.2, .30), (1.95, -.02), (1.75, -.30), (.9, -.10), (0, 0), (-1.0, -.12), (-1.75, -.42)])
        schijf(o, 0, .26, INKT)
    if wat.startswith("Mond"):
        k = wat[4:]
        if k == "Boos":
            o = smooth([(-3.4, -.75), (-2.2, .15), (0, .55), (2.2, .15), (3.4, -.75), (3.15, -1.15), (2.0, -.38), (0, -.05), (-2.0, -.38), (-3.15, -1.15)])
            schijf(o, 0, .24, INKT)
        if k == "O":
            schijf(circle(0, 0, 1.25, 48, 1.45), 0, .18, INKT)
            schijf(circle(0, -.05, .98, 48, 1.16), .10, .22, "#7c1f2a")
            schijf(np.array(smooth([(-.62, -.62), (0, -.30), (.62, -.62), (.42, -.98), (0, -1.1), (-.42, -.98)])), .20, .25, TONG)
        if k == "Blij":
            a = np.linspace(PI, 2 * PI, 33)
            o = np.r_[np.column_stack([3.3 * np.cos(a), .75 + 2.25 * np.sin(a)]), [(3.3, .95), (-3.3, .95)]]
            schijf(o, 0, .18, INKT)
            b = np.linspace(PI, 2 * PI, 29)
            schijf(np.column_stack([3.0 * np.cos(b), .62 + 1.88 * np.sin(b)]), .10, .22, "#7c1f2a")
            schijf([(-2.72, .62), (2.72, .62), (2.6, .10), (0, -.08), (-2.6, .10)], .20, .26, "#fbfaf5")
            c = np.linspace(0, 2 * PI, 25)[:-1]
            schijf(np.column_stack([1.35 * np.cos(c), -.82 + .40 * np.sin(c)]), .20, .25, TONG)
    return p


def flat_voet():
    """What stays when it is gone: its foundation, just above the ground, and the pavement."""
    p = Part()
    x, y = BAY * 3, FD / 2
    p.box(-x - .1, x + .1, -y - .1, y + .1, .0, .05, "beton", "#a9a497", .01)
    for a, b in ((-x, x),):
        for k in range(7):
            q = a + (b - a) * k / 6
            for s in (-1, 1):
                p.cyl((q + .1, s * (y - .2), .05), (q + .16, s * (y - .2), .22), .014, "lakroest", "#6b4a35", 5)
    return p


def puinhoop():
    """The heap that is left where it stood: broken slabs, stones, bent iron, dust. Never higher than a kerb or two; its height is turned up and down."""
    p = Part()
    n, m = 60, 26
    x, y = np.linspace(-BAY * 3 - .6, BAY * 3 + .6, n), np.linspace(-FD / 2 - .8, FD / 2 + .8, m)
    X, Y = np.meshgrid(x, y, indexing="ij")
    e = np.clip(np.minimum(BAY * 3 + .6 - np.abs(X), FD / 2 + .8 - np.abs(Y)) / 1.6, 0, 1)
    Z = e ** .7 * (.17 + .07 * np.sin(X * 1.9 + Y) * np.sin(Y * 2.3) + .05 * np.sin(X * 5.1) * np.sin(Y * 4.3 + X)) + .01
    p.sheet(np.stack([X, Y, Z], -1), "rock" if False else "beton", "#9b958a", None, True)
    r = np.random.default_rng(4)
    for k in range(150):
        a, b = r.uniform(-BAY * 3, BAY * 3), r.uniform(-FD / 2 - .2, FD / 2 + .2)
        s = r.uniform(.12, .42)
        q = Part().box(-s, s, -s * r.uniform(.5, .9), s * r.uniform(.5, .9), -.06, .06 + .05 * r.uniform(), "beton", ["#b9b4a7", "#a19c90", "#cfcabd", "#8f6a55"][int(r.integers(4))], .012)
        R = rotz(r.uniform(0, 6.28)) @ rotx(r.normal() * .22) @ roty(r.normal() * .22)
        p.put(q, [(a, b, .22 + r.uniform(0, .10))], R=R)
    for k in range(34):
        a, b, t = r.uniform(-12, 12), r.uniform(-4, 4), r.uniform(0, 6.28)
        L = r.uniform(.6, 1.6)
        p.pipe([(a, b, .18), (a + L * .5 * math.cos(t), b + L * .5 * math.sin(t), .34), (a + L * math.cos(t + .4), b + L * math.sin(t + .4), .26)], .012, "lakroest", "#6b4a35", 5)
    return p


def pijpring(band):
    """A piece of the chimney, its axis along z, origin in its middle, radius 1.35: brick; with a white band, or the crown."""
    p = Part()
    h = PH / RINGS / 2
    r, n = 1.35, 40
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    rows = 13
    dh = 2 * h / rows
    steen = ["#a4513a", "#95452f", "#b05c43", "#8c3f2c"]
    seed = np.random.default_rng(7 if not band else 9)
    p.lathe([(r - .02, -h), (r - .02, h)], "stone", "#b9ab98", n)                      # the mortar
    for k in range(rows):
        z0, z1 = -h + k * dh + .012, -h + (k + 1) * dh - .012
        c = np.linspace(0, 2 * PI, 19)[:-1] + (k % 2) * PI / 18
        for t in c:
            wit = band == "Band" and 4 <= k <= 8
            w = 2 * PI / 18 / 2 * .955
            g = np.linspace(t - w, t + w, 4)
            q = np.array([[(r * math.cos(u), r * math.sin(u), z) for u in g] for z in (z0, z1)])
            p.sheet(q, "stone", "#efece4" if wit else steen[int(seed.integers(4))], None, True, flip=True)
    p.lathe([(r - .30, h), (r, h)], "stone", "#8c3f2c", n)
    p.lathe([(r, -h), (r - .30, -h)], "stone", "#8c3f2c", n)
    p.lathe([(r - .30, h), (r - .30, -h)], "stone", "#4a332c", n)                      # black from the inside
    if band == "Kroon":
        p.lathe([(r + .02, h - .85), (r + .16, h - .70), (r + .16, h - .30), (r + .26, h - .18), (r + .26, h + .12), (r - .28, h + .12), (r - .30, h - .3)], "stone", "#e9e4d8", n)
        for t in np.linspace(0, 2 * PI, 5)[:-1] + .3:
            p.ball(((r + .30) * math.cos(t), (r + .30) * math.sin(t), h - .02), .10, "knipper", "#ff3b1e", 10, 6)
    for t in (PI * .5,):                                                                # rungs
        for z in np.arange(-h + .2, h, .4):
            p.pipe([((r - .02) * math.cos(t - .14), (r - .02) * math.sin(t - .14), z), ((r + .20) * math.cos(t - .12), (r + .20) * math.sin(t - .12), z), ((r + .20) * math.cos(t + .12), (r + .20) * math.sin(t + .12), z), ((r - .02) * math.cos(t + .14), (r - .02) * math.sin(t + .14), z)], .016, "lakroest", "#6b4a35", 5)
    return p


# ------------------------------------------------------------ the bunker
def zandzak(p, x, y, z, yaw, col="#c9b48a"):
    u = np.linspace(-PI / 2, PI / 2, 7)
    v = np.linspace(0, 2 * PI, 15)[:-1]
    c = lambda t, e: np.sign(np.cos(t)) * np.abs(np.cos(t)) ** e
    s = lambda t, e: np.sign(np.sin(t)) * np.abs(np.sin(t)) ** e
    g = np.array([[(.36 * c(a, .55) * c(b, .55), .20 * c(a, .55) * s(b, .55), .105 * s(a, .8)) for b in v] for a in u])
    q = Part().sheet(g, "fabric", col, None, True, False, True, True)
    p.put(q, [(x, y, z)], yaw)


def bunker():
    """Where the plungers stand: a wall of sandbags to hide behind, the mast with the siren, the board that counts."""
    p = Part()
    r = np.random.default_rng(3)
    y0 = 2.35
    line = [(-4.6, -1.6), (-4.6, y0 - .8), (-3.8, y0), (3.8, y0), (4.6, y0 - .8), (4.6, -1.6)]
    P = np.array(line)
    seg = np.linalg.norm(np.diff(P, axis=0), axis=1)
    cum = np.r_[0, np.cumsum(seg)]
    for lay in range(6):
        for s in np.arange(.36 + .36 * (lay % 2), cum[-1] - .2, .72):
            i = min(np.searchsorted(cum, s) - 1, len(seg) - 1)
            i = max(0, i)
            f = (s - cum[i]) / seg[i]
            q = P[i] + (P[i + 1] - P[i]) * f
            d = P[i + 1] - P[i]
            for w in (-.20, .20) if lay < 5 else (0,):
                o = np.array([-d[1], d[0]]) / seg[i] * w
                zandzak(p, q[0] + o[0], q[1] + o[1], .10 + lay * .185, math.atan2(d[1], d[0]) + r.normal() * .05, ["#c9b48a", "#bfa97d", "#d3c096"][int(r.integers(3))])
    # thick glass on top of the bags to look through
    for k in range(4):
        x = -2.7 + 1.8 * k
        p.box(x - .86, x + .86, y0 - .03, y0 + .03, 1.12, 2.05, "glass", "#cfe4ee", 0)
        for s in (-1, 1):
            p.box(x + s * .88 - .03, x + s * .88 + .03, y0 - .07, y0 + .07, 1.0, 2.12, "laknieuw", GEEL, .01)
        p.box(x - .9, x + .9, y0 - .07, y0 + .07, 2.06, 2.14, "laknieuw", GEEL, .01)
    # planks underfoot, reels of wire, a helmet that hangs there, binoculars
    for k in range(13):
        p.box(-4.2 + k * .645, -4.2 + k * .645 + .60, -1.2, y0 - .45, .035, .075, "plank" if False else "wood", "#a5793f", .008)
    for x, c in ((-3.6, ROOD), (3.6, BLAUW)):
        q = Part().lathe([(.42, -.30), (.42, -.25), (.17, -.25), (.17, .25), (.42, .25), (.42, .30), (.05, .30)], "wood", "#c79a5c", 26)
        q.lathe([(.05, -.30), (.42, -.30)], "wood", "#c79a5c", 26)
        q.lathe([(.18, -.25), (.31, -.22), (.33, 0), (.31, .22), (.18, .25)], "rubber", c, 26)
        p.put(q, [(x, .2, .52)], R=rotx(PI / 2) if False else roty(PI / 2))
        s = 1 if x > 0 else -1
        p.pipe(boog3([(x, .35, .25), (x - s * .9, .8, .10), (s * KG / 2 + s * .5, .5, .10), (s * KG / 2, .28, .30)], 14), .018, "rubber", c, 6)
    # the mast
    p.cyl((-5.6, y0, 0), (-5.6, y0, 6.2), .11, "laknieuw", "#e9ecee", 16)
    for z in (1.2, 2.4, 3.6):
        p.cyl((-5.6, y0, z), (-5.6, y0, z + .6), .115, "laknieuw", ROOD, 16)
    for t in (0, PI * 2 / 3, PI * 4 / 3):
        h = Part().lathe([(.05, -.12), (.10, -.10), (.14, .10), (.34, .46), (.36, .46), (.16, .08), (.12, -.14)], "laknieuw", "#c9ced2", 22)
        p.put(Part().put(h, R=roty(PI / 2)), [(-5.6 + .10 * math.cos(t), y0 + .10 * math.sin(t), 5.5)], t)
    # the frame of the board that counts: three rows of lamps and a clock of stripes
    bx, by, bz = 8.2, y0 + 1.4, 3.0
    for s in (-1, 1):
        p.box(bx + s * 1.75 - .09, bx + s * 1.75 + .09, by + .10, by + .30, 0, bz + 3.2, "lak", "#3b3f45", .02)
    p.box(bx - 2.0, bx + 2.0, by - .16, by + .16, bz, bz + 3.3, "lak", "#24282c", .06)
    p.box(bx - 1.75, bx + 1.75, by - .175, by - .15, bz + .25, bz + 3.05, "lak", "#101316", 0)
    n = 22
    for k in range(n):
        t = 2 * PI * k / n
        x, z = bx + 1.86 * np.clip(1.25 * math.cos(t), -1, 1), bz + 1.65 + 1.52 * np.clip(1.25 * math.sin(t), -1, 1)
        p.ball((x, by - .18, z), .065, "knipper", GEEL if k % 2 else ROOD, 10, 5)
    write_on(p, "BOEM!", (bx, by + .165, bz + 1.1), (1, 0, 0), (0, 0, 1), 1.0, .03, "laknieuw", GEEL)
    return p


def knopkast():
    """The box under a plunger. Colour of the copy."""
    p = Part()
    p.box(-.36, .36, -.28, .28, .03, .70, "laknieuw", OWN_, .04)
    p.box(-.40, .40, -.32, .32, .03, .12, "wood", "#8a5a34", .02)
    p.box(-.40, .40, -.32, .32, .64, .74, "wood", "#8a5a34", .02)
    for x in (-.25, .25):
        p.cyl((x, 0, .74), (x, 0, .80), .055, "goud", "#ffffff", 12)
    p.lathe([(.11, .74), (.11, .84), (.06, .86)], "goud", "#ffffff", 18)
    write_on(p, "BOEM", (0, -.285, .30), (-1, 0, 0), (0, 0, 1), .22, .012, "laknieuw", WIT2)
    write_on(p, "BOEM", (0, .285, .30), (1, 0, 0), (0, 0, 1), .22, .012, "laknieuw", WIT2)
    return p


def knop():
    """The plunger: pulled out at 0, pushed in 35 cm lower. Origin where it goes into its box."""
    p = Part()
    p.cyl((0, 0, -.5), (0, 0, .52), .035, "steel", "#dfe3e6", 14)
    p.cyl((-.36, 0, .52), (.36, 0, .52), .055, "wood", "#c79a5c", 14)
    for q in (-1, 1):
        p.ball((q * .36, 0, .52), .085, "gloss", OWN_, 16, 9)
    p.lathe([(.05, .44), (.10, .47), (.10, .57), (.05, .60)], "goud", "#ffffff", 16)
    return p


def cijfer(t):
    p = Part()
    write_on(p, t, (0, 0, 0), (-1, 0, 0), (0, 0, 1), 2.5 if len(t) == 1 else .98, .04, "bordlicht", "#ff8a1e" if len(t) == 1 else "#ffe14a")
    return p


# ------------------------------------------------------------ paint
def terras():
    """The platform of the two cannons: steel on legs, steps on the west side, pots of paint. Origin (GunX, 48) on the ground."""
    p = Part()
    x0, x1, y0, y1 = -4.0, 4.0, -12.0, 12.0
    p.box(x0, x1, y0, y1, GZ - .10, GZ, "traanplaat", "#8d949a", .01)
    p.box(x0 - .04, x1 + .04, y0 - .04, y1 + .04, GZ - .34, GZ - .08, "laknieuw", BLAUW, .02)
    for x in (x0 + .3, 0, x1 - .3):
        for y in np.linspace(y0 + .3, y1 - .3, 6):
            p.box(x - .10, x + .10, y - .10, y + .10, 0, GZ - .3, "lak", "#3b3f45", .02)
    reling(p, [(x0 + .05, y0 + .05, GZ), (x1 - .05, y0 + .05, GZ), (x1 - .05, y1 - .05, GZ), (x0 + .05, y1 - .05, GZ)], .62, 1.6, "laknieuw", GEEL, .03, True, False)
    reling(p, [(x0 + .05, y0 + .05, GZ), (x0 + .05, -3.2, GZ)], .62, 1.6, "laknieuw", GEEL, .03, True, False)
    reling(p, [(x0 + .05, 3.2, GZ), (x0 + .05, y1 - .05, GZ)], .62, 1.6, "laknieuw", GEEL, .03, True, False)
    for k in range(6):                                                                  # steps over the whole opening
        z = GZ * (k + 1) / 7
        p.box(x0 - 2.1 + .35 * k, x0 - 2.1 + .35 * k + .37, -3.1, 3.1, z - .05, z, "traanplaat", "#8d949a", .01)
        p.box(x0 - 2.1 + .35 * k, x0 - 2.1 + .35 * k + .03, -3.1, 3.1, z - .05, z + .002, "laknieuw", GEEL, 0)
    for q in (-1, 1):
        V = [(x0 - 2.15, 0), (x0, 0), (x0, GZ), (x0 - .1, GZ), (x0 - 2.15, .16)]
        g = Part().prism(V, -.05, .05, "laknieuw", BLAUW)
        p.put(g, [(0, q * 3.15, 0)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]) if False else rotx(PI / 2))
    # pots of paint and what was spilled
    for k in range(6):
        y = -10.6 + k * 1.05 if k < 3 else 10.6 - (k - 3) * 1.05
        x = -2.9 if k % 2 else -3.3
        p.lathe([(.30, 0), (.32, .02), (.32, .60), (.33, .62), (.31, .64), (.29, .60), (.29, .52), (.001, .52)], "laknieuw", WIT2, 24, (x, y, GZ))
        p.lathe([(.29, .53), (.001, .54)], "gloss", VERF[k], 24, (x, y, GZ))
        a = np.linspace(0, 2 * PI, 30)[:-1]
        rr = .42 * (1 + .3 * np.sin(a * 3 + k) + .2 * np.sin(a * 7))
        flatten(p, np.column_stack([x + .3 + rr * np.cos(a), y + .1 + rr * np.sin(a)]), GZ + .006, "gloss", VERF[k])
        for t in (.4, 1.3, 2.6):
            p.box(x + .325 * math.cos(t) - .02, x + .325 * math.cos(t) + .02, y + .325 * math.sin(t) - .02, y + .325 * math.sin(t) + .02, GZ + .2 + .1 * math.sin(t * 5), GZ + .62, "gloss", VERF[k], .01)
    return p


def kanonvoet():
    p = Part()
    p.lathe([(1.25, 0), (1.25, .10), (1.05, .16), (.001, .16)], "lak", "#3b3f45", 40)
    for k in range(12):
        t = 2 * PI * k / 12
        p.cyl((1.13 * math.cos(t), 1.13 * math.sin(t), .1), (1.13 * math.cos(t), 1.13 * math.sin(t), .17), .05, "steel", "#c9ced2", 6)
    return p


def kanontoren():
    """What turns with him: the fork, the shield with its window, the six glass jars of paint, the step he stands on. Looks along +x."""
    p = Part()
    p.lathe([(.98, .16), (.98, .26), (.001, .26)], "laknieuw", ROOD, 36)
    p.box(-2.35, -.55, -.50, .50, .10, .17, "traanplaat", "#8d949a", .02)
    for q in (-1, 1):
        o = [(-.55, .2), (.55, .2), (.30, GH + .12), (.12, GH + .30), (-.12, GH + .30), (-.30, GH + .12)]
        g = Part().prism(o, -.07, .07, "laknieuw", BLAUW)
        p.put(g, [(0, q * .72, 0)], R=rotx(PI / 2))
        p.cyl((0, q * .64, GH), (0, q * .86, GH), .17, "goud", "#ffffff", 20)
        # the jars: three on each side, on a rack behind the fork
        for k in range(3):
            x, y = -.72 - .36 * k, q * .84
            p.lathe([(.001, .0), (.155, .0), (.155, .52), (.10, .60), (.10, .64)], "glass", "#e6f2f7", 20, (x, y, .62))
            p.lathe([(.001, .015), (.140, .015), (.140, .42), (.001, .42)], "gloss", VERF[k + (3 if q > 0 else 0)], 20, (x, y, .62))
            p.lathe([(.11, .63), (.12, .63), (.12, .70), (.001, .70)], "goud", "#ffffff", 16, (x, y, .62))
            p.pipe([(x, y, 1.32), (x, y, 1.46), (x + .30 + .1 * k, y - q * .10, 1.54), (-.30, q * .30, GH + .05)], .022, "gloss", VERF[k + (3 if q > 0 else 0)], 7)
        p.box(-1.65, -.5, q * .84 - .20, q * .84 + .20, .55, .62, "lak", "#3b3f45", .02)
        p.box(-1.62, -1.54, q * .84 - .05, q * .84 + .05, .17, .55, "lak", "#3b3f45", .01)
    return p


def kanonloop():
    """The barrel: lies along +x, turns up and down round its origin. Behind it two handles; a mouth like a trumpet, with teeth marks of paint."""
    p = Part()
    q = Part().lathe([(.001, -.78), (.16, -.76), (.22, -.66), (.12, -.56), (.34, -.44), (.40, -.30), (.40, .30), (.33, .42), (.29, GL - .75), (.33, GL - .62), (.52, GL - .10), (.55, GL), (.47, GL + .02), (.25, GL - .5), (.24, GL - 1.4), (.001, GL - 1.4)], "laknieuw", GEEL, 40)
    for z in (-.30, .30, 1.0, GL - .75):
        r = {-.30: .42, .30: .42, 1.0: .335}.get(z, .31)
        q.lathe([(r - .03, z - .05), (r + .02, z - .035), (r + .02, z + .035), (r - .03, z + .05)], "goud", "#ffffff", 36)
    p.put(q, R=roty(PI / 2))
    for k in range(6):
        a = 2 * PI * k / 6 + .3
        g = np.linspace(a - .36, a + .36, 7)
        s = np.array([[(GL - .10 + d, (r + .006) * math.cos(u), (r + .006) * math.sin(u)) for u in g] for d, r in ((-.16 - .1 * (k % 2), .478 - .05 * (k % 2)), (0, .52), (.10, .55))])
        p.sheet(s, "gloss", VERF[k], None, True, False, False, False, True)
    for w in (-1, 1):
        p.pipe([(-.62, w * .14, 0), (-.95, w * .34, .06), (-1.12, w * .40, .10), (-1.12, w * .40, -.16)], .032, "rubber", "#22262a", 9)
    p.pipe([(-.95, -.34, .06), (-1.0, 0, .02), (-.95, .34, .06)], .026, "steel", "#c9ced2", 8)
    # a sight: a ring with a star in it
    a = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe(np.column_stack([a * 0 + .1, .16 * np.cos(a), .62 + .16 * np.sin(a)]), .014, "goud", "#ffffff", 7, loop=True)
    p.cyl((.1, 0, .40), (.1, 0, .47), .02, "goud", "#ffffff", 8)
    return p


def lijnen(p, path, w, x, mat="laknieuw", col=INKT, loop=False):
    """A black line of the colouring picture, on the wall that looks west: u to the right as he sees it is south (+y), v is up."""
    q = np.asarray(path, float)
    if loop:
        q = np.vstack([q, q[:1]])
    d = unit(np.gradient(q, axis=0))
    n = np.column_stack([-d[:, 1], d[:, 0]]) * w / 2
    g = np.array([np.column_stack([np.full(len(q), x), (q + s * n)[:, 0], (q + s * n)[:, 1]]) for s in (-1, 1)])
    p.sheet(g, mat, col, None, False)                                      # looks west: it lay face down on the wall, and nobody saw a line of it
    e = np.cross(g[0, 1] - g[0, 0], g[1, 0] - g[0, 0])
    return e


def muur():
    """The white wall, fifty metres of it, with a drawing that waits for colours: a sun, a dinosaur, a rocket, a whale, a house, a rainbow. Origin (WallX, middle)."""
    p = Part()
    L = (M1 - M0) / 2
    t = .30
    n = 10
    for k in range(n):
        a, b = -L + 2 * L * k / n, -L + 2 * L * (k + 1) / n
        p.box(-t, t, a + .01, b - .01, .0, MH - .25, "laknieuw", "#f4f3ee", .02)
    p.box(-t - .10, t + .10, -L - .1, L + .1, MH - .25, MH, "laknieuw", BLAUW, .05)
    p.box(-t - .08, t + .08, -L - .1, L + .1, 0, .22, "beton", "#bdb8ab", .03)
    for k in range(n + 1):                                                              # struts behind it
        y = -L + 2 * L * k / n
        ibeam(p, (t + .12, y, 0), (t + .12, y, MH - .3), .22, .18, .02, "lak", "#7c8388", (0, 1, 0))
        p.cyl((t + .2, y, MH * .66), (t + 2.6, y, 0), .06, "lak", "#7c8388", 8)
    x = -t - .006
    w = .15
    R = lambda cx, cy, r, a0=0, a1=2 * PI, m=48, rz=None: np.column_stack([cx + r * np.cos(np.linspace(a0, a1, m)), cy + (rz or r) * np.sin(np.linspace(a0, a1, m))])
    ln = lambda q, ww=w, loop=False: lijnen(p, q, ww, x, loop=loop)
    sm = lambda q: np.array(smooth(q))
    # the ground line and clouds
    ln(np.column_stack([np.linspace(-L + .4, L - .4, 120), .62 + .16 * np.sin(np.linspace(0, 19, 120))]), .12)
    # sun with a laughing face
    ln(R(-21.6, 5.9, 1.05), w)
    for k in range(10):
        a = 2 * PI * k / 10
        ln([(-21.6 + 1.32 * math.cos(a), 5.9 + 1.32 * math.sin(a)), (-21.6 + 1.78 * math.cos(a), 5.9 + 1.78 * math.sin(a))], w)
    for s in (-1, 1):
        ln(R(-21.6 + s * .36, 6.15, .10, 0, 2 * PI, 14), .10)
    ln(R(-21.6, 5.8, .52, PI * 1.15, PI * 1.85, 16), .11)
    # a house with smoke
    ln([(-20.2, .7), (-20.2, 3.1), (-16.4, 3.1), (-16.4, .7)], w)
    ln([(-20.7, 3.0), (-18.3, 5.1), (-15.9, 3.0)], w)
    ln([(-18.9, .7), (-18.9, 2.2), (-17.8, 2.2), (-17.8, .7)], .12)
    ln(R(-19.55, 2.25, .34, 0, 2 * PI, 20), .10)
    # dinosaur: long neck, spots, scales on its back
    dino = sm([(-13.8, 1.0), (-13.2, 2.4), (-11.4, 3.5), (-9.2, 3.8), (-7.6, 3.3), (-6.7, 4.4), (-6.4, 6.2), (-5.7, 7.1), (-4.4, 7.05), (-3.7, 6.5), (-4.1, 6.05), (-5.1, 5.9), (-5.3, 4.6), (-5.5, 3.0), (-6.2, 2.0), (-6.3, .75), (-7.3, .75), (-7.5, 1.7), (-9.8, 1.7), (-10.0, .75), (-11.0, .75), (-11.3, 1.8), (-12.4, 1.5)])
    ln(dino, w + .02, True)
    ln(R(-4.75, 6.65, .11, 0, 2 * PI, 14), .10)
    ln([(-4.35, 6.32), (-3.95, 6.38)], .09)
    for cx, cy, r in ((-10.6, 2.8, .36), (-9.2, 2.9, .46), (-7.9, 2.6, .33), (-6.1, 4.1, .24)):
        ln(R(cx, cy, r, 0, 2 * PI, 22), .10)
    for cx, cy in ((-11.6, 3.55), (-10.6, 3.85), (-9.5, 3.95), (-8.4, 3.75), (-7.25, 4.2), (-6.95, 5.3)):
        ln([(cx - .32, cy - .02), (cx, cy + .55), (cx + .34, cy - .03)], .11)
    # rainbow
    for k in range(5):
        ln(R(1.5, 1.0, 4.9 - .62 * k, 0, PI, 60), .13)
    # rocket
    ln(sm([(8.7, 1.8), (8.5, 4.2), (9.0, 6.0), (10.1, 7.3), (11.2, 6.0), (11.7, 4.2), (11.5, 1.8)]), w)
    ln([(8.7, 1.8), (11.5, 1.8)], w)
    ln(R(10.1, 4.9, .58, 0, 2 * PI, 28), .13)
    for s in (-1, 1):
        ln(sm([(10.1 + s * 1.5, 3.6), (10.1 + s * 2.4, 2.6), (10.1 + s * 2.5, 1.3), (10.1 + s * 1.4, 1.9)]), w)
    for k in range(3):
        ln(sm([(9.3 + .8 * k - .3, 1.7), (9.3 + .8 * k, .9 - .1 * (k == 1)), (9.3 + .8 * k + .3, 1.7)]), .11)
    # whale with its fountain
    ln(sm([(14.6, 2.3), (15.0, 3.6), (16.6, 4.4), (18.8, 4.3), (20.6, 3.3), (21.8, 3.2), (22.4, 4.4), (23.5, 4.9), (23.2, 3.9), (23.9, 3.2), (22.7, 2.9), (21.6, 1.9), (19.4, 1.25), (16.6, 1.2)]), w + .02, True)
    ln(R(16.0, 2.9, .12, 0, 2 * PI, 14), .10)
    ln(R(15.9, 2.5, .62, PI * 1.0, PI * 1.6, 14), .10)
    for s in (-1, 1):
        ln(sm([(17.4, 4.5), (17.4 + s * .25, 5.6), (17.4 + s * .95, 6.1), (17.4 + s * 1.35, 5.5)]), .12)
    # stars and hearts where there is room
    for cx, cy, r in ((-14.6, 6.4, .55), (-1.9, 7.0, .42), (6.6, 6.7, .50), (13.4, 6.2, .60), (20.6, 6.6, .48)):
        ln(np.array(ster(r)) + (cx, cy), .10, True)
    return p


def ballon():
    """A balloon full of paint: colour of the copy. Flies along +x."""
    p = Part()
    q = Part().lathe([(.001, -.22), (.06, -.19), (.135, -.10), (.165, .02), (.15, .11), (.09, .175), (.001, .195)], "laknieuw", OWN_, 22, hard=80)
    q.lathe([(.035, -.27), (.045, -.25), (.02, -.215)], "laknieuw", OWN_, 10)
    p.put(q, R=roty(PI / 2))
    return p


def klodder(k):
    """A splash, flat, seen along +x (its normal), a metre across; with drops round it, and one that ran down."""
    p = Part()
    r = np.random.default_rng(40 + k)
    n = 72
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    m = 7 + k * 2
    ph = r.uniform(0, 2 * PI, m)
    rr = .30 + .03 * np.sin(a * 3 + k)
    for i in range(m):
        t = 2 * PI * (i + .5 * r.uniform()) / m
        d = np.remainder(a - t + PI, 2 * PI) - PI
        rr += (.10 + .16 * r.uniform()) * np.exp(-(d / (.075 + .05 * r.uniform())) ** 2)
    o = np.column_stack([rr * np.cos(a), rr * np.sin(a)])
    opvlak(p, o, (0, 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", OWN_)
    for i in range(9):
        t, d, s = r.uniform(0, 2 * PI), r.uniform(.50, .72), r.uniform(.018, .05)
        opvlak(p, circle(d * math.cos(t), d * math.sin(t), s, 12), (0, 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", OWN_)
    return p


def feestballon():
    """A party balloon on its string. Colour of the copy."""
    p = Part()
    t = np.linspace(-PI / 2, PI / 2, 15)
    prof = [(max(.002, .30 * math.cos(u) * (1 + .10 * math.sin(u))), .36 * math.sin(u) + .36) for u in t]
    p.lathe(prof, "laknieuw", OWN_, 26, hard=80)
    p.lathe([(.05, -.06), (.055, -.045), (.02, .01)], "laknieuw", OWN_, 10)
    s = np.linspace(0, 1, 14)
    p.pipe(np.column_stack([.05 * np.sin(s * 8), .04 * np.sin(s * 6 + 1), -.05 - 1.1 * s]), .006, "fabric", "#f1efe8", 4)
    return p


def popcorn():
    p = Part()
    r = np.random.default_rng(12)
    for k in range(9):
        d = unit(r.normal(size=3)) * .13
        p.ball(tuple(d + (0, 0, .12)), .10 + .05 * r.uniform(), "paint", ["#fff6dc", "#fdeebb", "#fffaf0"][k % 3], 10, 6)
    p.ball((0, 0, .05), .08, "paint", "#d9962e", 9, 5)
    return p


# ------------------------------------------------------------ scrap
def kubus(k):
    """What is left of a car after a big bite: a cube of a metre and a quarter, crumpled plates in its own colour, a wheel, a lamp."""
    p = Part()
    r = np.random.default_rng(70 + k)
    h = .62
    n = 15
    u = np.linspace(-1, 1, n)
    q = r.uniform(0, 6.28, 12)
    def kreukel(P):
        a = .05 * np.sin(P[..., 1] * 9 + q[0] + 3 * np.sin(P[..., 2] * 5 + q[1])) + .035 * np.abs(np.sin(P[..., 2] * 13 + q[2] + P[..., 0] * 7)) + .03 * np.sin(P[..., 0] * 17 + q[3] + P[..., 1] * 3)
        return a[..., None]
    for ax in range(3):
        for s in (-1, 1):
            A, B = np.meshgrid(u, u, indexing="ij")
            P = np.zeros((n, n, 3))
            P[..., ax] = s
            P[..., (ax + 1) % 3], P[..., (ax + 2) % 3] = A, B
            N = np.zeros(3)
            N[ax] = s
            e = np.maximum(np.abs(A), np.abs(B)) ** 6
            V = P * h + N * (kreukel(P) * (1 - .8 * e[..., None])) * 1.2
            V[..., 2] += h + .06
            M = (P[:-1, :-1] + P[1:, 1:]) / 2                              # what is left of its paint, the black of its underside, its windows
            vlek = np.sin(M[..., (ax + 2) % 3] * 5 + q[4 + ax] + 1.4 * np.sin(M[..., (ax + 1) % 3] * 3 + q[8]))
            col = np.zeros((n - 1, n - 1, 4), F)
            col[...] = paint(1)
            col[..., :3] *= r.uniform(.72, 1.0, (n - 1, n - 1, 1))
            col[vlek < -.62] = rgb("#33363a")
            col[(vlek > .86) & (r.uniform(size=vlek.shape) > .25)] = rgb("#9fc3cf")
            p.sheet(V, "lakroest", col, None, False, False, False, s < 0)
    # strips of its own colour laid over it
    for i in range(16):
        ax, s = int(r.integers(3)), 1 if r.uniform() > .5 else -1
        a, b, w, l = r.uniform(-.8, .8), r.uniform(-.8, .8), r.uniform(.12, .30), r.uniform(.3, .7)
        m = 7
        t = np.linspace(-1, 1, m)
        A, B = a + w * np.array([-1, 1])[:, None], b + l * t[None, :]
        A, B = np.clip(np.broadcast_to(A, (2, m)), -.97, .97), np.clip(np.broadcast_to(B, (2, m)), -.97, .97)
        P = np.zeros((2, m, 3))
        P[..., ax], P[..., (ax + 1) % 3], P[..., (ax + 2) % 3] = s, A, B
        N = np.zeros(3)
        N[ax] = s
        V = P * h + N * (.075 + kreukel(P))
        V[..., 2] += h + .06
        p.sheet(V, "lak", OWN_ if i % 4 else "#c9ced2", None, False, False, False, False, True)
    wiel(p, .15 * k, -h - .02, .30, .16, "#c9ced2")
    p.cyl((h + .02, .2, .9), (h + .11, .2, .9), .12, "steel", "#dfe3e6", 18)
    p.cyl((h + .10, .2, .9), (h + .115, .2, .9), .10, "bordlicht", "#fff2c4", 18)
    return p


def schroot():
    """A hill of scrap: bent beams, sheets, tyres, an old bath, a fridge, a bicycle wheel. Six metres wide, two high."""
    p = Part()
    r = np.random.default_rng(21)
    n, m = 25, 11
    a, t = np.linspace(0, 2 * PI, n)[:-1], np.linspace(0, 1, m)
    g = np.array([[((.2 + 2.9 * (1 - s)) * math.cos(u) * (1 + .12 * math.sin(3 * u)), (.2 + 2.6 * (1 - s)) * math.sin(u) * (1 + .1 * math.sin(4 * u + 1)), 1.75 * math.sin(s * PI / 2) ** 1.3 + .10 * math.sin(u * 7 + s * 9)) for u in a] for s in t])
    p.sheet(g, "lakroest", "#5b4a3f", None, False, False, True, True)
    H = lambda x, y: max(0, 1.75 * math.sin((1 - min(1, math.hypot(x / 2.9, y / 2.6))) * PI / 2) ** 1.3)
    for k in range(70):
        x, y = r.normal(0, 1.3), r.normal(0, 1.15)
        if math.hypot(x / 2.9, y / 2.6) > 1:
            continue
        z = H(x, y) + .06
        R = rotz(r.uniform(0, 6.28)) @ rotx(r.normal() * .5) @ roty(r.normal() * .5)
        kind = k % 5
        q = Part()
        if kind == 0:
            q.box(-.9, .9, -.06, .06, -.06, .06, "lakroest", ["#8a4a2e", "#6d7378", "#3f6f93"][k % 3], .01)
        elif kind == 1:
            u = np.linspace(-.55, .55, 9)
            q.sheet(np.array([np.column_stack([u, np.full(9, v), .05 * np.sin(u * 9 + v * 3)]) for v in (-.4, 0, .4)]), "lakroest", ["#b3402f", "#d9a53a", "#4f7f9c", "#7c8388"][k % 4], None, False, False, False, False, True)
        elif kind == 2:
            q.lathe([(.20, -.10), (.33, -.11), (.37, 0), (.33, .11), (.20, .10), (.22, 0), (.20, -.10)], "rubber", "#1b1c1f", 22)
        elif kind == 3:
            q.pipe([(-.7, 0, 0), (-.2, .1, .1), (.2, -.05, .05), (.7, .2, .2)], .045, "lakroest", "#8b9298", 8)
        else:
            q.box(-.3, .3, -.22, .22, -.18, .18, "lakroest", ["#d5d2c8", "#c65a3a", "#5e8f6b"][k % 3], .03)
        p.put(q, [(x, y, z)], R=R)
    return p


bouw = lambda: dict(SloopGrond=grond, SloopRand=rand_blok, HapLijf=hap_lijf, HapKaak=hap_kaak, HapOog=hap_oog, HapLid=hap_lid, HapPaal=hap_paal, HapHendel=hap_hendel,
                    FlatRaam=lambda: paneel("Raam"), FlatBloem=lambda: paneel("Bloem"), FlatBalkon=lambda: paneel("Balkon"), FlatDicht=lambda: paneel("Dicht"), FlatDeur=lambda: paneel("Deur"),
                    FlatVloer=lambda: paneel("Vloer"), FlatDak=lambda: paneel("Dak"), FlatOog=lambda: gezicht("Oog"), FlatPupil=lambda: gezicht("Pupil"), FlatBrauw=lambda: gezicht("Brauw"),
                    FlatMondBoos=lambda: gezicht("MondBoos"), FlatMondO=lambda: gezicht("MondO"), FlatMondBlij=lambda: gezicht("MondBlij"), FlatVoet=flat_voet, SloopPuin=puinhoop,
                    PijpRing=lambda: pijpring(""), PijpBand=lambda: pijpring("Band"), PijpKroon=lambda: pijpring("Kroon"), SloopBunker=bunker, SloopKnopkast=knopkast, SloopKnop=knop,
                    SloopDrie=lambda: cijfer("3"), SloopTwee=lambda: cijfer("2"), SloopEen=lambda: cijfer("1"), SloopBoem=lambda: cijfer("BOEM!"),
                    VerfTerras=terras, KanonVoet=kanonvoet, KanonToren=kanontoren, KanonLoop=kanonloop, VerfMuur=muur, VerfBallon=ballon, Klodder0=lambda: klodder(0), Klodder1=lambda: klodder(1),
                    Klodder2=lambda: klodder(2), FeestBallon=feestballon, Popcorn=popcorn, PersKubus0=lambda: kubus(0), PersKubus1=lambda: kubus(1), PersKubus2=lambda: kubus(2), Schroot=schroot)
loose("SloopGrond", "Klodder0", "Klodder1", "Klodder2", "VerfMuur", "HapLijf", "HapOog", "HapLid", "SloopPuin", "Schroot", "PersKubus0", "PersKubus1", "PersKubus2", "PijpRing", "PijpBand", "PijpKroon",
      "FlatRaam", "FlatBalkon", "KanonLoop", "KanonToren", "VerfTerras", "SloopRand", "HapPaal", "SloopBunker")
G0 = 3.0


def foto(obs, out, put):
    N, S_, W = -PI / 2, PI / 2, PI
    if "SloopGrond" in obs:
        put("SloopGrond", 0, 0)
    if "HapLijf" in obs:
        put("HapLijf", HX, HY)
        put("HapKaak", HX, HY, HT)
        for q in (-1, 1):
            put("HapOog", HX + q * 2.05, HY - 3.3, HT + 5.75, N + q * .18)
            ob = put("HapLid", HX + q * 2.05, HY - 3.3, HT + 5.75, N)
            from mathutils import Matrix
            ob.matrix_world = ob.matrix_world @ Matrix.Rotation(-math.radians(58), 4, "Y")
        put("HapPaal", HX + M["LeverX"], HY + M["LeverY"])
        put("HapHendel", HX + M["LeverX"], HY + M["LeverY"], .92)
    if "FlatRaam" in obs:
        put("FlatVoet", FX, FY)
        kinds = ["FlatRaam", "FlatBloem", "FlatBalkon", "FlatRaam", "FlatDicht"]
        for row in range(5):
            z = (row + .5) * ST
            for col in range(6):
                x = FX + (col - 2.5) * BAY
                face = (row == 3 and col in (1, 4)) or (row == 1 and col in (2, 3))
                put("FlatDicht" if face else "FlatDeur" if row == 0 and col in (1, 4) else kinds[(row * 7 + col * 3) % 4], x, FY - FD / 2 + .18, z, N)
                put(kinds[(row * 5 + col * 2 + 1) % 5], x, FY + FD / 2 - .18, z, S_)
            for q in (-1, 1):
                for k in (-1, 1):
                    put(kinds[(row + k) % 2 * 4], FX + q * (BAY * 3 - .18), FY + k * FD / 4, z, 0 if q > 0 else W)
            for i in range(3):
                put("FlatDak" if row == 4 else "FlatVloer", FX + (i - 1) * BAY * 2, FY, (row + 1) * ST)
        for c in (1, 4):
            x = FX + (c - 2.5) * BAY
            put("FlatOog", x, FY - FD / 2, 3.5 * ST, N)
            put("FlatPupil", x + .3, FY - FD / 2 - .24, 3.5 * ST - .2, N)
            put("FlatBrauw", x, FY - FD / 2, 3.5 * ST + 2.2, N)
        put("FlatMondBoos", FX, FY - FD / 2, 1.55 * ST, N)
        for k in range(RINGS):
            put("PijpKroon" if k == RINGS - 1 else "PijpBand" if k in (3, 6) else "PijpRing", PX, PY, (k + .5) * PH / RINGS)
    if "SloopBunker" in obs:
        put("SloopBunker", KX, KY)
        for q in (-1, 1):
            put("SloopKnopkast", KX + q * KG / 2, KY + .55)
            put("SloopKnop", KX + q * KG / 2, KY + .55, .80)
        put("SloopTwee", KX + 8.2, KY + 2.35 + 1.4 - .2, 3.0 + .75)
    if "VerfTerras" in obs:
        put("VerfTerras", GX, 48)
        for y, a, b in ((GY[0], 0, .1), (GY[1], .3, .3)):
            put("KanonVoet", GX, y, GZ)
            put("KanonToren", GX, y, GZ, a)
            put("KanonLoop", GX, y, GZ + GH, a)
        put("VerfMuur", MX, (M0 + M1) / 2)
        r = np.random.default_rng(1)
        for k in range(26):
            put("Klodder%d" % (k % 3), MX - .31, r.uniform(M0 + 1, M1 - 1), r.uniform(1, 7), W)
        put("VerfBallon", GX + 6, GY[0], 3.2)
    for k in range(5):
        if "PersKubus0" in obs:
            put("PersKubus%d" % (k % 3), HX + 7 + k * 1.5, HY + 12, 0, k * .4)
            put("SloopRand", -20 + 4 * k, -20)
    if "Schroot" in obs:
        put("Schroot", HX + 16, HY + 15)
        put("FeestBallon", 0, 40, 2)
        put("Popcorn", 1, 40, .1)
    stage(-.05) if "SloopGrond" not in obs else stage(-.4)
    bpy.context.scene.view_settings.exposure = -1.1
    beeld(out / "b1.png", (HX + 5.0, HY - 24, 2.6), (HX, HY, 5.6), 28)
    beeld(out / "b2.png", (HX + 15, HY - 10, 6.5), (HX, HY, 4.6), 28)
    beeld(out / "b3.png", (KX - 1.3, KY - 7.5, 3.0), (FX + 4, FY - 4, 7.0), 26)
    beeld(out / "b4.png", (KX - 3.5, KY - 4.5, 2.6), (KX + .8, KY + 1.5, 1.2), 26)
    beeld(out / "b5.png", (GX - 5.2, GY[0] - 1.2, 4.0), (MX, 43, 3.2), 24)
    beeld(out / "b6.png", (GX - 4.5, GY[1] + 4.0, 3.4), (GX + .5, GY[1], 2.4), 30)
    beeld(out / "b7.png", (FX - 30, FY - 34, 14), (FX + 14, FY, 6), 28)
    beeld(out / "b8.png", (HX + 11, HY + 7, 2.0), (HX + 8.5, HY + 12.5, .7), 30)
    beeld(out / "b9.png", (-62, -96, 66), (0, 20, 0), 24)


if __name__ == "__main__":
    go(bouw(), foto)
