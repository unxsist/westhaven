"""The kit of the buildings with a face (Tools/gevel), inside Blender. Metres in the axes of the town kit: x to the right of
whoever looks at the front, y towards them, z up; the middle of the front stands in x 0, y 0 and the building lies behind it.
A building is an outline of straight pieces with storeys; every storey is divided into bays, and a bay is a little function that
draws a piece of wall with everything in it (window, balcony, shop). Walls get their coordinates in metres, so bricks are
bricks everywhere, also round a bend. Every part becomes Art/Gevel/SM_Gevel<Name>.fbx with stats.json; the boxes that hold him,
the lamps and the special spots go to Source/Eiland/IslandGevelVorm.inl. Tools/GevelArt.py brings it into /Game/Island/Gevel."""
import hashlib
import json
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "stad")]
from gereed import *
import gereed
from huizen import hek, hijsbalk
from achter import kleren
from woningen import kat, klimroos
from dak import watertoren, zwembad
from mathutils.geometry import tessellate_polygon
from mathutils import Vector

HERE = Path(__file__).resolve().parent            # gereed brings its own
ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Gevel"
STONE, SAND, SLATE, IRON, COPPER = "#efe8d8", "#e0d2b4", "#4a5560", "#262c31", "#6fb8a2"
BRICKS = dict(rood="#a8503a", donker="#7d3a2c", oranje="#c4683f", geel="#d8b271", zand="#cdb08a", bruin="#8a5a40", grijs="#9a938c", wit="#e6e0d6", roze="#d08a78")
MUREN = ("baksteen", "steenlicht", "blok", "stuc", "riet")          # slots with coordinates in metres
KAMERS = ("kamer", "kamerbreed", "kantoor", "ruit", "affiche")         # panes with a room behind them; every copy gets another room
for m in (*MUREN, "looplicht"):
    TILE[m] = 1.0
TEX = dict(baksteen=("Rood", 1.4, (142, 103, 80)), steenlicht=("Licht", 2.0, (160, 132, 113)), blok=("Blok", 3.0, (165, 146, 116)), riet=("Riet", 2.6, (157, 136, 104)))
COLS = (("#ff5f8f", "#ffffff", "#ffd23f"), ("#e8362f", "#ffffff", "#ff9a3f"), ("#b78af0", "#ffffff", "#ff9ad0"), ("#ffd23f", "#ff8a2e", "#ffffff"))


# ------------------------------------------------------------------ coarser high up
class GROF:
    """While `aan`, boxes have sharp edges and plants a third of their leaves: for the floors nobody stands beside (from HOOG metres)."""
    aan, HOOG = False, 21.


_groen, _bloesem, _boxes = gereed.groen, gereed.bloesem, Part.boxes


def groen(part, lo, hi, n, rng, size=.13, cols=("#3f7a2c", "#5c9a38", "#79b548"), droop=0.):
    return _groen(part, lo, hi, max(6, int(n * .30)), rng, size * 1.65, cols, droop) if GROF.aan else _groen(part, lo, hi, n, rng, size, cols, droop)


def bloesem(part, lo, hi, n, rng, cols, size=1.0):
    return _bloesem(part, lo, hi, max(3, int(n * .34)) if n else 0, rng, cols, size * 1.6) if GROF.aan else _bloesem(part, lo, hi, n, rng, cols, size)


gereed.groen, gereed.bloesem = groen, bloesem
Part.boxes = lambda self, b, mat="paint", col=WHITE, bevel=.015, R=None, uv=None: _boxes(self, b, mat, col, 0 if GROF.aan else bevel, R, uv)


# ------------------------------------------------------------------ outlines (2D, clockwise seen with x right and y up)
def blokvorm(w, d):
    """A rectangle whose front lies in y 0: front, right side, back, left side."""
    return np.array([(-w / 2, 0), (w / 2, 0), (w / 2, -d), (-w / 2, -d)], float)


def normalen(o, closed=True):
    e = np.roll(o, -1, 0) - o
    if not closed:
        e = e[:-1]
    e = e / np.linalg.norm(e, axis=1, keepdims=True)
    return np.column_stack([-e[:, 1], e[:, 0]]), e


def dij(o, d, closed=True):
    """The outline moved outwards by d, with mitred corners."""
    o = np.asarray(o, float)
    n, _ = normalen(o, closed)
    if closed:
        a, b = np.roll(n, 1, 0), n
    else:
        a, b = np.vstack([n[:1], n]), np.vstack([n, n[-1:]])
    return o + d * (a + b) / np.maximum(.25, 1 + (a * b).sum(1, keepdims=True))


def rond(o, r, corners=None, n=6):
    """Round the corners of an outline. r: one radius or one per corner; corners: only these."""
    o = np.asarray(o, float)
    k = len(o)
    r = np.broadcast_to(np.asarray(r, float), (k,))
    out = []
    for i in range(k):
        if (corners is not None and i not in corners) or r[i] <= 0:
            out.append(o[i])
            continue
        u, v = unit(o[i - 1] - o[i]), unit(o[(i + 1) % k] - o[i])
        a = math.acos(max(-1, min(1, float(u @ v))))
        t = r[i] / math.tan(a / 2)
        m = o[i] + unit(u + v) * (r[i] / math.sin(a / 2))
        p0, p1 = o[i] + u * t - m, o[i] + v * t - m
        a0, a1 = math.atan2(p0[1], p0[0]), math.atan2(p1[1], p1[0])
        da = (a1 - a0 + PI) % (2 * PI) - PI
        out += [m + r[i] * np.array([math.cos(a0 + da * s), math.sin(a0 + da * s)]) for s in np.linspace(0, 1, n + 1)]
    return np.array(out)


def cirkel(x, y, r, n=32, r2=None, start=PI / 2):
    a = start - np.arange(n) / n * 2 * PI
    return np.column_stack([x + r * np.cos(a), y + (r2 or r) * np.sin(a)])


def draai(o, a, m=(0, 0)):
    c, s = math.cos(a), math.sin(a)
    q = np.asarray(o, float) - m
    return np.column_stack([q[:, 0] * c - q[:, 1] * s, q[:, 0] * s + q[:, 1] * c]) + m


# ------------------------------------------------------------------ bands and slabs
def strook(p, o, prof, mat="stone", col=STONE, closed=True, smooth=40., z=0.0, ends=True):
    """A profile along an outline: cornice, plinth, parapet, mansard roof. prof: (outwards, up), from the wall below over the outside to the inside on top."""
    o = np.asarray(o, float)
    prof = np.asarray(prof, float)
    n, e = normalen(o, closed)
    J, K = len(prof), len(o)
    R = np.stack([np.column_stack([dij(o, d, closed), np.full(K, z + h)]) for d, h in prof])
    E = K if closed else K - 1
    L = np.concatenate([[0], np.cumsum(np.linalg.norm((np.roll(o, -1, 0) - o)[:E], axis=1))])
    W = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(prof, axis=0), axis=1))])
    ch = math.cos(math.radians(smooth))
    P, T, N, U = [], [], [], []
    size = TILE.get(mat, 1.0)
    for i in range(E):
        i1 = (i + 1) % K
        prev, nxt = (i - 1) % E if closed else max(0, i - 1), (i + 1) % E if closed else min(E - 1, i + 1)
        na = unit(n[i] + n[prev]) if n[i] @ n[prev] > ch else n[i]
        nb = unit(n[i] + n[nxt]) if n[i] @ n[nxt] > ch else n[i]
        for j in range(J - 1):
            do, dz = prof[j + 1] - prof[j]
            l = math.hypot(do, dz)
            if l < 1e-6:
                continue
            q = np.array([R[j, i], R[j, i1], R[j + 1, i1], R[j + 1, i]])
            A, B = np.append(na * dz / l, -do / l), np.append(nb * dz / l, -do / l)
            face = np.append(n[i] * dz / l, -do / l)
            uv = np.array([(L[i], W[j]), (L[i + 1], W[j]), (L[i + 1], W[j + 1]), (L[i], W[j + 1])]) / size
            if mat in MUREN and abs(do) < 1e-6:
                uv[:, 1] = q[:, 2]
            for t in ((0, 1, 2), (0, 2, 3)):
                a, b, c = q[t[0]], q[t[1]], q[t[2]]
                f = np.cross(b - a, c - a)
                if np.linalg.norm(f) < 1e-9:
                    continue
                if f @ face < 0:
                    t = t[::-1]
                w = {0: A, 1: B, 2: B, 3: A}
                k = len(P)
                P += [q[s] for s in t]
                T.append((k, k + 1, k + 2))
                N.append([w[s] for s in t])
                U.append([uv[s] for s in t])
    if T:
        p.add(mat, np.array(P), np.array(T), np.array(N), np.array(U), rgb(col) if isinstance(col, str) else col)
    if not closed and ends:
        t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in prof]]))
        for i, s in ((0, -1), (K - 1, 1)):
            Q = R[:, i]
            want = np.append(e[0] if s < 0 else e[-1], 0) * s
            tt = [a if np.cross(Q[a[1]] - Q[a[0]], Q[a[2]] - Q[a[0]]) @ want > 0 else a[::-1] for a in t]
            p.add(mat, Q, np.array(tt), None, None, rgb(col) if isinstance(col, str) else col)
    return p


def plaat(p, o, z0, z1, mat="stone", col=STONE, holes=()):
    """A slab of any outline."""
    p.plate(o, holes, z1, z1 - z0, mat, col)
    return p


def muurring(p, o, z0, z1, mat, col, closed=True):
    """A plain wall along an outline."""
    return strook(p, o, [(0, z0), (0, z1)], mat, col, closed)


def kroon(p, o, z, h=.9, uit=.55, col=STONE, tanden=True, closed=True, mat="stone"):
    """A cornice with a row of small blocks under it."""
    strook(p, o, [(0, 0), (.06, 0), (.06, h * .30), (.14, h * .34), (.14, h * .52), (uit * .72, h * .62), (uit * .78, h * .80), (uit, h * .86), (uit, h), (-.3, h)], mat, col, closed, z=z)
    if tanden:
        langs(p, o, .42, lambda q: q.box(-.10, .10, .10, uit * .62, h * .38, h * .62, mat, col, .01), z, closed)


def langs(p, o, step, maak, z=0.0, closed=True, rand=.0):
    """The same small thing at even distances along every piece of an outline, looking outwards."""
    q = Part()
    maak(q)
    o = np.asarray(o, float)
    n, e = normalen(o, closed)
    at, yaw = [], []
    for i in range(len(n)):
        a, b = o[i], o[(i + 1) % len(o)]
        L = np.linalg.norm(b - a) - 2 * rand
        k = max(1, int(round(L / step)))
        for s in (np.arange(k) + .5) / k:
            at.append((*(a + e[i] * (rand + s * L)), z))
            yaw.append(math.atan2(e[i][1], e[i][0]))
    if at:
        zet(p, q, at, yaw)
    return p


def plint(p, o, h=.8, col="#a9a39a", uit=.08, closed=True, mat="stone"):
    strook(p, o, [(uit, 0), (uit, h - .08), (uit * .3, h), (-.2, h)], mat, col, closed)


# ------------------------------------------------------------------ copies of a bay
def bak(q):
    """Coordinates in metres for everything that is a wall."""
    for m in MUREN:
        for c in q.mats.get(m, ()):
            if c[3] is None:
                P, T = c[0], c[1]
                c[3] = np.asarray(project(P, T, np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), 1.0), F)
    return q


def zet(p, q, at, yaw=0.0, su=None, rng=None, scale=1.0):
    """Copies of q at (k,3), turned by yaw. su: metres along the wall where each copy begins. rng: every pane another room."""
    bak(q)
    q.pack()
    at = np.asarray(at, float).reshape(-1, 3)
    k = len(at)
    for m, l in q.mats.items():
        one = Part()
        one.mats[m] = l
        t = Part().put(one, at, yaw, scale)
        for c, o in zip(t.mats[m], l):
            if m in MUREN and su is not None and c[3] is not None:
                n = len(o[1])
                c[3] = c[3] + np.repeat(np.column_stack([np.broadcast_to(su, (k,)), at[:, 2]]), n, 0)[:, None, :].astype(F)
            if m in KAMERS and rng is not None:
                c[4][:, 3] = np.repeat(rng.random(len(c[4]) // 2 + 1), 2)[:len(c[4])]
        p.mats.setdefault(m, []).extend(t.mats[m])
    return p


BETON = ("Ziekenhuis", "Terras", "Draai", "Tuin", "Bol", "Naald", "Golf", "Kleur", "Trap", "Bocht", "Vin", "Rijhuis", "Rijhuis2", "Rijhuis3", "Rijhuis4", "Kaas", "Blokken", "Aqua", "Taart", "Robot", "Zeil", "Kiezel", "Poortflat", "Terrasblok", "Politie", "Raket", "Slank", "Regen", "Potlood", "Twee", "Stapel", "Kristal", "Muziek", "Garage", "Loods")


class Gebouw:
    """One building: its parts, the boxes that hold him, its lamps and spots."""

    def __init__(s, naam, front, diep, seed=1):
        s.naam, s.front, s.diep = naam, front, diep
        s.p, s.rng = Part(), np.random.default_rng(seed)
        s.vakken, s.dozen, s.lampen, s.plek, s.top, s.binnen, s.zalen, s.spel, s.volk, s.bekken = {}, [], [], {}, None, [], [], [], [], []
        s.grond, s.voet, s.voetkleur, s.deuren = None, "beton" if naam in BETON else "steen", None, []        # the outlines on the ground, what the foot under them is made of, and (x, y, width, yaw) of the doors

    def vak(s, maak, w, h, at, yaw, su, soorten=3):
        k = (id(maak), round(w, 2), round(h, 2))
        s.vakken.setdefault(k, (maak, w, h, soorten, []))[4].append((*at, yaw, su))

    def wand(s, a, b, z, h, rij, su=0.0, soorten=3):
        """One storey of one wall, seen from outside from a (left) to b (right). rij: bays from left to right, each a function
        or (function, width); the ones without a width share what is left."""
        a, b = np.asarray(a, float), np.asarray(b, float)
        L = np.linalg.norm(b - a)
        d = (b - a) / L
        rij = [r if isinstance(r, tuple) else (r, None) for r in rij]
        vast = sum(w for _, w in rij if w)
        vrij = [1 for _, w in rij if not w]
        deel = (L - vast) / len(vrij) if vrij else 0.
        schaal = 1.0 if vrij else L / vast
        x, yaw = 0.0, math.atan2(d[1], d[0])
        for f, w in rij:
            w = (w or deel) * schaal
            if f is not None:
                m = a + d * (x + w / 2)
                if abs(z) < .01 and hasattr(f, "deur"):
                    u, b_ = f.deur(w)
                    s.deuren.append((float(m[0] + d[0] * u), float(m[1] + d[1] * u), float(b_), yaw))
                s.vak(f, w, h, (m[0], m[1], z), yaw, su + x + w / 2, soorten)
            x += w
        return s

    def ring(s, o, z, h, rijen, closed=True, soorten=3):
        """One storey all round. rijen: one list of bays per piece of the outline (or a function that gives it: index, length)."""
        o = np.asarray(o, float)
        if closed and s.grond is None and abs(z) < .01:
            s.grond = [o]
        n = len(o) if closed else len(o) - 1
        su = 0.0
        for i in range(n):
            a, b = o[i], o[(i + 1) % len(o)]
            L = float(np.linalg.norm(b - a))
            r = rijen(i, L) if callable(rijen) else rijen[i % len(rijen)]
            if r:
                s.wand(a, b, z, h, r, su, soorten)
            su += L
        return s

    def doos(s, x0, x1, y0, y1, top, low=0.0, deck=False):
        s.dozen.append((x0, x1, y0, y1, low, top, deck))

    def speel(s, soort, x, y, z=.05, draai=0., maat=1., noot=0):
        """A toy of the hamlets that stands in this model (IslandHamletSpel.h): Drum, Jelly, Key, Tulip, Honk ... draai: which way it looks, 0 to the street."""
        s.spel.append((soort, float(x), float(y), float(z), float(draai), float(maat), int(noot)))

    def bek(s, doet, x, y, z, naar=(0., 0., 1.)):
        """Where the garden answers whoever has slid: the blowhole of the whale, the chimney of the train (IslandHof.h, Act)."""
        s.bekken.append((doet, float(x), float(y), float(z), *(float(v) for v in unit(np.array(naar, float)))))

    def mens(s, kind, x, y, naar, doet, z=.05):
        """Somebody who is there: a child or a grown-up who looks at a place (x, y) and does what IslandTown::EDo calls so. Only in the play gardens (IslandHof.inl)."""
        s.volk.append((int(bool(kind)), float(x), float(y), float(z), -math.atan2(naar[0] - x, naar[1] - y), doet))

    def lamp(s, x, y, z, kracht=300., col="#ffd39a", maat=.3):
        s.lampen.append((x, y, z, kracht, *[c ** 2.2 for c in rgb(col)[:3]], maat))

    def onder(s):
        """What a building needs on a slope: a foot of DIEP metres under its floor, and where its doors are."""
        if s.voet:
            vlakken = s.grond
            if vlakken is None:
                s.grond = vlakken = [np.array([(a, y1), (b, y1), (b, y0), (a, y0)], float) for a, b, y0, y1, low, top, dek in s.dozen if low == 0 and not dek and (b - a) * (y1 - y0) > 6]
            for o in vlakken:
                voet(s, o, s.voet, s.voetkleur)
        if not s.deuren:
            trap = [q for q in s.dozen if q[6] and q[4] == 0]
            if trap:
                a, b, y0, y1 = max(trap, key=lambda q: q[3])[:4]
                s.deuren = [((a + b) / 2, y1, b - a, 0.)]
            else:
                s.deuren = [(0., 0., min(3., s.front * .5), 0.)]

    def klaar(s):
        s.onder()
        if DROOG:
            print("GROND", s.naam, [(len(o), [round(float(v), 1) for v in (*o.min(0), *o.max(0))]) for o in (s.grond or [])], "deur", [[round(float(v), 2) for v in d] for d in s.deuren], flush=True)
        for maak, w, h, soorten, l in s.vakken.values():
            l = np.array(l)
            if len(l) < 6:
                soorten = min(soorten, 2) if len(l) > 1 else 1
            kies = s.rng.integers(0, soorten, len(l)) if soorten > 1 else np.zeros(len(l), int)
            for v in range(soorten):
                for grof in (False, True):
                    m = l[(kies == v) & ((l[:, 2] >= GROF.HOOG) == grof)]
                    if len(m):
                        q, GROF.aan = Part(), grof
                        maak(q, w, h, s.rng)
                        GROF.aan = False
                        zet(s.p, q, m[:, :3], m[:, 3], m[:, 4], s.rng)
        s.vakken = {}
        s.bladen = bladen(s.p)
        s.hallen = kuilen(s)
        bak(s.p)
        return s


def bladen(p):
    """The marks of deurblad() out of a model: every door once, with one leaf or two: middle of its threshold, where it looks
    (yaw as in deuren), wide, high, colour, kind, leaves."""
    los = []
    for P, T, N, U, C in p.mats.pop("_blad", ()):
        T, C = np.asarray(T), np.asarray(C)
        for k in range(0, len(T), 2):
            a, b, c, d = P[T[k][0]], P[T[k][1]], P[T[k][2]], P[T[k + 1][2]]
            code = int(C[k][3] * 16)
            los.append(dict(a=a, b=b, h=float(np.linalg.norm(d - a)), col=[float(v) for v in C[k][:3]], soort=code // 2, rechts=code % 2))
    uit = []
    for l in [q for q in los if not q["rechts"]]:
        d = l["b"][:2] - l["a"][:2]
        w = float(np.linalg.norm(d))
        maat = [r for r in los if r["rechts"] and np.linalg.norm(r["b"] - l["b"]) < .08]
        eind = maat[0]["a"] if maat else l["b"]
        m = (l["a"] + eind) / 2
        uit.append([*[round(float(v), 3) for v in m], round(math.atan2(d[1], d[0]), 4), round(float(np.linalg.norm((eind - l["a"])[:2])), 3), round(l["h"], 3), *[round(v, 3) for v in l["col"]], l["soort"], 2 if maat else 1])
    return uit


def kuil(p, b, diep, h, deur, soort=0):
    """A hall he can walk into: it takes the box of the building away behind this bay (lobby in torens.py). The game hangs sliding
    doors in it and wakes what is inside (IslandGevelHal.cpp). soort 0: the hall of a tower; 1: only room, always open."""
    p.add("_kuil", np.array([(-b / 2, 0, 0), (b / 2, 0, 0), (b / 2, -diep, h), (-deur / 2, 0, 0)], float), np.array([(0, 1, 2), (0, 2, 3)]), None, np.zeros((2, 3, 2)), rgb(WHITE, (soort + .5) / 16))


def kuilen(g):
    """Takes the marks of kuil() out and cuts the halls out of the boxes; [x, y, z, yaw, wide, deep, high, door] for the game."""
    uit = []
    for P, T, N, U, C in g.p.mats.pop("_kuil", ()):
        T, C = np.asarray(T), np.asarray(C)
        for k in range(0, len(T), 2):
            soort = int((1 - C[k][3]) * 16)
            a, b, c, d = P[T[k][0]], P[T[k][1]], P[T[k][2]], P[T[k + 1][2]]
            m, e = (a + b) / 2, unit((b - a)[:2])
            breed, diep, h, deur = float(np.linalg.norm((b - a)[:2])), float(np.linalg.norm((c - b)[:2])), float(c[2] - a[2]), 2 * float(np.linalg.norm((d - m)[:2]))
            if max(abs(e)) < .985:
                print("SCHEEF", g.naam, round(math.degrees(math.atan2(e[1], e[0])), 1), "a hall that is not square to the building stays shut", flush=True)
                continue
            n = np.array([-e[1], e[0]])                    # out of the house
            q = np.array([a[:2] + n * (.05 if soort else 1.2), b[:2] - n * diep])
            h += float(a[2])
            (x0, y0), (x1, y1) = q.min(0), q.max(0)
            nieuw = []
            for bx in g.dozen:
                X0, X1, Y0, Y1, low, top, dek = bx
                u0, u1, v0, v1 = max(X0, x0), min(X1, x1), max(Y0, y0), min(Y1, y1)
                if low > h - .5 or top < .6 or u1 - u0 < .02 or v1 - v0 < .02:
                    nieuw.append(bx)
                    continue
                for r in ((X0, u0, Y0, Y1), (u1, X1, Y0, Y1), (u0, u1, Y0, v0), (u0, u1, v1, Y1)):
                    if r[1] - r[0] > .03 and r[3] - r[2] > .03:
                        nieuw.append((*r, low, top, dek))
                if top > h + .1:
                    nieuw.append((u0, u1, v0, v1, h, top, dek))
            def erin(xa, xb, ya, yb, top, dek=False, low=0.):      # in the coordinates of the bay
                p_ = np.array([m[:2] + e * xa + n * ya, m[:2] + e * xb + n * yb])
                lo, hi = p_.min(0), p_.max(0)
                nieuw.append((float(lo[0]), float(hi[0]), float(lo[1]), float(hi[1]), low, top, dek))
            for s_ in (-1, 1) if breed - deur > .06 else ():
                erin(*sorted((s_ * deur / 2, s_ * breed / 2)), -.18, .06, h)
            if soort == 0:                                 # what stands in the hall of a tower (the same sums as in lobby and in the game)
                w_ = breed + .3
                ax, sx = -max(1.55, min(2.2, w_ / 2 - .85)), max(1.95, min(2.5, w_ / 2 - 1.15))
                erin(ax - .36, ax + .36, -diep + .30, -diep + 1.02, 1.9)
                erin(sx - .88, sx + .88, -diep + .16, -diep + 1.08, .47, True)
            g.dozen = [tuple(float(v) for v in q_[:6]) + (q_[6],) for q_ in nieuw]
            uit.append([round(float(v), 3) for v in (*m[:2], a[2], math.atan2(e[1], e[0]), breed, diep, h - float(a[2]), deur)] + [soort])
    g.dozen += g.binnen
    return uit + [[*map(float, z[:8]), z[8]] for z in g.zalen]     # rooms that were open already, with something of their own in them


# ------------------------------------------------------------------ the foot
DIEP = 3.8
DROOG = "grond" in sys.argv


def voetvak(mat, col, soort, raam_=True):
    def maak(p, w, h, rng):
        beton = soort == "beton"
        if raam_:
            z = h - (1.75 if beton else 1.55)
            hoog = 0. if beton else .22
            b = .8 if beton else .46
            slab(p, w, h - .02, mat, col, [gat(-b, b, z, z + .75, hoog)], dik=.30)
            p.box(-b, b, -.30, -.22, z, z + .75 + hoog, "darkglass", rgb("#1c2730"), 0)
            if beton:
                for k in range(5):
                    p.box(-b, b, -.20, -.04, z + .06 + k * .15, z + .10 + k * .15, "paint", "#cfd6da", .01)
            else:
                for x in np.linspace(-b + .14, b - .14, 5):
                    p.cyl((x, -.10, z), (x, -.10, z + .75 + hoog * .6), .017, "paint", IRON, 6)
                p.box(-b - .10, b + .10, -.05, .09, z - .14, z, "stone", tone(col, 1.12), .015)
        else:
            slab(p, w, h - .02, mat, col, (), dik=.30)
        if beton:
            for z in (h * .33, h * .66):
                p.box(-w / 2, w / 2, -.01, .035, z, z + .07, "stone", tone(col, .86), 0)
        else:
            # a buttress between two windows, wider at its foot
            p.box(-w / 2 - .30, -w / 2 + .30, -.02, .34, 0, h * .52, "stone", tone(col, .90), .05)
            p.box(-w / 2 - .24, -w / 2 + .24, -.02, .16, h * .52 - .02, h - .42, "stone", tone(col, .94), .04)
        if rng.random() < .30:                             # ivy that climbs up it
            x = rng.uniform(-w * .3, w * .3)
            groen(p, (x - .7, .02, h * .1), (x + .7, .16, h - .35), 90, rng, .17)
            groen(p, (x - .35, .02, h - .8), (x + .5, .14, h - .1), 26, rng, .15)
    return maak


def voet(g, o, soort="steen", col=None):
    """Under the floor: on a slope he sees a cellar with little barred windows and buttresses, on flat ground nothing of it."""
    col = col or ("#b7b9b6" if soort == "beton" else "#b9ae9c")
    mat = "concrete" if soort == "beton" else "blok"
    o = dij(o, .045)
    a, b = voetvak(mat, col, soort), voetvak(mat, col, soort, False)
    g.ring(o, -DIEP, DIEP, lambda i, L: [a] * max(1, int(round(L / 3.3))) if L > 2.2 else [b] if L > 1.4 else [kaal(mat, col)], soorten=2)
    strook(g.p, o, [(-.02, -.16), (.07, -.16), (.09, -.13), (.09, -.035), (.05, -.006), (-.02, -.006)], "stone", tone(col, 1.14))


def stoep(g, x0, x1, y0, y1, soort="steen", col=None, top=.05, diep=1.9, doos=True):
    """The terrace before a door, a stair or a hall of a house without a foot: flagstones on a low wall, planks on posts, or clay
    with a round edge. On flat ground he sees a finger of it, on a slope a real little terrace; it always carries him."""
    p, rng = g.p, g.rng
    if soort == "hout":
        col = col or "#b98a5c"
        n = max(1, int(round((x1 - x0) / .2)))
        for k in range(n):
            a = x0 + (x1 - x0) * k / n
            p.box(a + .006, a + (x1 - x0) / n - .006, y0, y1 + rng.uniform(-.03, .03), top - .05, top + rng.uniform(-.004, .004), "wood", tone(col, rng.uniform(.9, 1.08)), .008)
        p.box(x0 + .02, x1 - .02, y1 - .16, y1 - .06, top - .25, top - .05, "wood", tone(col, .7), .012)
        for x in np.linspace(x0 + .12, x1 - .12, max(2, int(round((x1 - x0) / 1.8)) + 1)):
            for y in (y0 + .12, y1 - .12):
                p.cyl((x, y, -diep), (x, y, top - .05), .075, "wood", tone(col, .62), 8)
    elif soort == "leem":
        col = col or "#c48a5a"
        p.box(x0, x1, y0, y1, -diep, top, "stuc", col, .05)
    else:
        col = col or "#b9ae9c"
        p.box(x0 + .03, x1 - .03, y0, y1 - .03, -diep, top - .05, "blok", tone(col, .92), .02)
        y, m = y0, max(1, int(round((y1 - y0) / .62)))
        for k in range(m):
            d, x = (y1 - y0) / m, x0
            while x < x1 - .02:
                b = rng.uniform(.55, 1.05)
                b = x1 - x if x1 - x - b < .4 else b
                p.box(x + .009, x + b - .009, y + .009, y + d - .009, top - .07, top + rng.uniform(-.006, .004), "stone", tone(col, rng.uniform(.88, 1.12)), .014)
                x += b
            y += d
    if doos:
        g.doos(x0, x1, y0, y1, top, 0. if soort != "hout" else -.3, True)


def kaal(mat, col):
    return lambda p, w, h, rng: slab(p, w, h - .02, mat, col, (), dik=.30)


# ------------------------------------------------------------------ windows
def boog(x0, x1, z1, hoog=None, n=12):
    """The arch on top of an opening, from left to right. hoog: how high it rises (half a circle when left out)."""
    w = (x1 - x0) / 2
    hoog = w if hoog is None else hoog
    a = np.linspace(PI, 0, n + 1)
    return [((x0 + x1) / 2 + w * math.cos(t), z1 + hoog * math.sin(t)) for t in a]


def gat(x0, x1, z0, z1, hoog=0.):
    """The outline of an opening; z1 is where the arch begins."""
    if not hoog:
        return rect(x0, x1, z0, z1)
    return np.array([(x0, z0)] + boog(x0, x1, z1, hoog) + [(x1, z0)])


def ruit(p, x0, x1, z0, z1, y, mat=None, col=(1., 1., 1.), nr=.5):
    """A pane with a room behind it."""
    if mat is None:
        mat = "kamerbreed" if (x1 - x0) > 1.9 * (z1 - z0) / 2. and x1 - x0 > 1.9 else "kamer"
    p.quad(((x0 + x1) / 2, y, (z0 + z1) / 2), RIGHT, UP, x1 - x0, z1 - z0, mat, (0, 0, 1, 1), rgb(col, nr))


def lijn(p, pts, w, d, y, mat="paint", col=WHITE):
    """A flat bar along points (x, z) in the plane of the front, w wide in that plane, from y back d."""
    q = np.array([(x, y - d / 2, z) for x, z in pts])
    p.sweep(q, rect(-d / 2, d / 2, -w / 2, w / 2), mat, col, up=(0, 1, 0), hard=20)


HUID = ("#f1c7a5", "#e0a878", "#8d5a3a", "#5a3726", "#f6d5b8")
HAAR = ("#2b1a12", "#6b3f1f", "#d8a53a", "#1c1c20", "#a8532a", "#c9c4bc")
TRUI = ("#d8332a", "#2f7fd0", "#ffc52e", "#2f9f5a", "#f4f1e8", "#8a5bd0", "#ff8a3d")


def mens(p, x, y, z, rng, zwaai=False, s=1.0, trui=None, pet=None):
    """Somebody from the waist up, looking out."""
    h, k, t = HUID[rng.integers(0, 5)], HAAR[rng.integers(0, 6)], TRUI[rng.integers(0, 7)]
    t = trui or t
    if pet:                                                # a cap with a peak and a badge
        p.lathe([(.158 * s, 0), (.165 * s, .035 * s), (.21 * s, .085 * s), (.17 * s, .125 * s), (0, .135 * s)], "fabric", pet, 18, (x, y - .01 * s, z + .845 * s))
        p.lathe([(.160 * s, 0), (.163 * s, .032 * s)], "gloss", GOLD, 18, (x, y - .01 * s, z + .842 * s))
        ell(p, (x, y + .15 * s, z + .855 * s), (.12 * s, .075 * s, .014 * s), "#1c1c20", "gloss", 14, 5)
    ell(p, (x, y, z + .20 * s), (.23 * s, .13 * s, .34 * s), t, "fabric", 14, 8)
    p.cyl((x, y, z + .48 * s), (x, y, z + .60 * s), .06 * s, "paint", h, 8)
    ell(p, (x, y + .01 * s, z + .74 * s), (.135 * s, .14 * s, .165 * s), h, "paint", 16, 10)
    ell(p, (x, y - .03 * s, z + .80 * s), (.15 * s, .14 * s, .145 * s), k, "fabric", 14, 8)
    for q in (-1, 1):
        ell(p, (x + q * .05 * s, y + .135 * s, z + .755 * s), (.018 * s, .012 * s, .024 * s), "#1c1c20", "gloss", 8, 5)
    p.pipe(curve([(x - .05 * s, y + .137 * s, z + .675 * s), (x, y + .148 * s, z + .655 * s), (x + .05 * s, y + .137 * s, z + .675 * s)], 5), .008 * s, "paint", "#a8433a", 4)
    arm = [(x + .20 * s, y, z + .40 * s), (x + .32 * s, y + .06 * s, z + .52 * s), (x + .30 * s, y + .08 * s, z + .82 * s)] if zwaai else [(x + .20 * s, y, z + .40 * s), (x + .28 * s, y + .05 * s, z + .16 * s), (x + .14 * s, y + .14 * s, z + .04 * s)]
    p.pipe(curve(arm, 8), .05 * s, "fabric", t, 7)
    p.ball(arm[-1], .06 * s, "paint", h, 8, 6)
    arm = [(x - .20 * s, y, z + .40 * s), (x - .28 * s, y + .05 * s, z + .16 * s), (x - .14 * s, y + .14 * s, z + .04 * s)]
    p.pipe(curve(arm, 8), .05 * s, "fabric", t, 7)
    p.ball(arm[-1], .06 * s, "paint", h, 8, 6)


def achterglas(p, x0, x1, z0, z1, y, rng, kans=.62):
    """What stands in the window: curtains, a blind, plants, a lamp, a cat, somebody who looks out."""
    w, h = x1 - x0, z1 - z0
    if rng.random() > kans or w < .5:
        return
    k = rng.random()
    if k < .50:                                            # curtains on both sides
        col = ("#f6f1e6", "#e9ddc6", "#f2d9d0", "#d6e3ea", "#f3e3ae", "#e2ecd8")[rng.integers(0, 6)]
        for s, x in ((1, x0), (-1, x1)):
            b = w * rng.uniform(.13, .24)
            u = np.linspace(0, 1, 9)
            rows = [[(x + s * b * t * (1 if v else 1.12), y + .035 + .018 * math.sin(t * 22), z0 + h * (1 - v) if v == 0 else z0 + .02) for t in u] for v in (0, 1)]
            p.sheet(np.array(rows), "fabric", col, two=True)
    elif k < .64:                                          # a blind, half down
        d = h * rng.uniform(.25, .6)
        p.box(x0 + .05, x1 - .05, y + .02, y + .04, z1 - d, z1, "fabric", ("#f6f1e6", "#e8d9b8", "#cfdde6")[rng.integers(0, 3)], 0)
        p.box(x0 + .05, x1 - .05, y + .015, y + .05, z1 - d - .03, z1 - d, "paint", WHITE, 0)
    elif k < .82:                                          # plants on the sill
        for x in np.linspace(x0 + .2, x1 - .2, max(1, int(w / .45))):
            if rng.random() < .75:
                c = ("#d8703a", "#f4f1e8", "#3f8fc0", "#ffc52e")[rng.integers(0, 4)]
                p.lathe([(0, 0), (.06, 0), (.085, .14), (0, .14)], "gloss", c, 10, (x, y + .11, z0 + .02))
                groen(p, (x - .13, y + .03, z0 + .14), (x + .13, y + .19, z0 + .45), 26, rng, .11)
    elif k < .90:
        x = rng.uniform(x0 + .22, x1 - .22)
        kat(p, x, y + .12, z0 + .01, ("#e8923a", "#2a2a2e", "#f1ece2", "#8d8880")[rng.integers(0, 4)], .95)
    elif w > .8:
        mens(p, rng.uniform(x0 + .35, x1 - .35), y + .10, z0 - .02, rng, rng.random() < .5, min(1., h / 1.35))


def raam(p, x0, x1, z0, z1, y=-.24, frame=WHITE, soort="schuif", hoog=0., sill=STONE, lintel=None, rng=None, w=.075, uit=.12, glas=None, kans=.62):
    """A window in its opening. soort: schuif (sash), stolp (two wings), kruis (four), roeden (many small panes), strak (one pane), hoog (a tall one)."""
    b, h = x1 - x0, z1 - z0
    top = z1 + hoog
    ruit(p, x0, x1, z0, top, y, glas)
    if rng is not None:
        achterglas(p, x0 + w, x1 - w, z0 + w, z1 - w, y, rng, kans)
    v = y + .13                                            # the front of the frame
    d = .10
    for a, c in ((x0, x0 + w), (x1 - w, x1)):
        p.box(a, c, v - d, v, z0, z1, "paint", frame, .012)
    p.box(x0, x1, v - d, v, z0, z0 + w, "paint", frame, .012)
    if hoog:
        lijn(p, boog(x0 + w / 2, x1 - w / 2, z1, hoog - w / 2, 14), w, d, v, "paint", frame)
        p.box(x0, x1, v - d, v - .01, z1 - w / 2, z1 + w / 2, "paint", frame, .01)
        if b > 1.0:
            for t in (PI / 3, 2 * PI / 3) if hoog > b * .3 else (PI / 2,):
                p.sweep([((x0 + x1) / 2, v - d / 2, z1), ((x0 + x1) / 2 + b / 2 * math.cos(t), v - d / 2, z1 + hoog * math.sin(t))], rect(-.02, .02, -.022, .022), "paint", frame, up=(0, 1, 0))
    else:
        p.box(x0, x1, v - d, v, z1 - w, z1, "paint", frame, .012)
    s = .026
    m = (x0 + x1) / 2
    bars, rows = [], []
    if soort == "schuif":
        zz = z0 + h * .52
        p.box(x0 + w, x1 - w, v - d - .01, v - .02, zz - .04, zz + .04, "paint", frame, .01)
        n = max(2, int(round(b / .42)))
        bars = [(x0 + b * k / n, zz, z1) for k in range(1, n)]
        rows = [zz + (z1 - zz) * .5]
        if b > 1.5:
            bars.append((m, z0, zz))
    elif soort == "stolp":
        zz = z0 + h * .72
        p.box(m - .055, m + .055, v - d, v + .012, z0, zz, "paint", frame, .012)
        p.box(x0, x1, v - d, v + .015, zz - .045, zz + .045, "paint", frame, .012)
    elif soort == "kruis":
        zz = z0 + h * .66
        p.box(m - .06, m + .06, v - d, v + .012, z0, z1, "paint", frame, .012)
        p.box(x0, x1, v - d, v + .012, zz - .05, zz + .05, "paint", frame, .012)
        bars = [(x0 + b * .25, zz, z1), (x0 + b * .75, zz, z1)]
    elif soort == "roeden":
        n, r = max(2, int(round(b / .5))), max(2, int(round(h / .55)))
        bars = [(x0 + b * k / n, z0, z1) for k in range(1, n)]
        rows = [z0 + h * k / r for k in range(1, r)]
    elif soort == "hoog":
        n = max(2, int(round(b / .8)))
        for k in range(1, n):
            p.box(x0 + b * k / n - .035, x0 + b * k / n + .035, v - d, v, z0, z1, "paint", frame, .008)
        for z in np.arange(z0 + 1.5, z1 - .6, 1.5):
            p.box(x0, x1, v - d, v - .01, z - .03, z + .03, "paint", frame, .008)
    elif soort == "strak":
        if b > 1.7:
            p.box(x0 + b * .36 - .035, x0 + b * .36 + .035, v - d, v, z0, z1, "paint", frame, .008)
    for x, a, c in bars:
        p.box(x - s / 2, x + s / 2, v - d + .02, v - .015, a, c, "paint", frame, 0)
    for z in rows:
        p.box(x0 + w, x1 - w, v - d + .02, v - .015, z - s / 2, z + s / 2, "paint", frame, 0)
    if sill:
        p.box(x0 - .09, x1 + .09, y, uit, z0 - .10, z0 + .005, "stone", sill, .015)
    if lintel:
        if hoog:
            lijn(p, boog(x0 - .11, x1 + .11, z1, hoog + .11, 16), .22, .20, .045, "stone", lintel)
            k = z1 + hoog
            p.add("stone", *wig((x0 + x1) / 2, .15, .21, k - .02, k + .36, -.1, .10), None, None, rgb(lintel))
        else:
            p.box(x0 - .13, x1 + .13, -.12, .05, z1, z1 + .24, "stone", lintel, .012)
            p.add("stone", *wig(m, .11, .16, z1 - .01, z1 + .30, -.1, .09), None, None, rgb(lintel))


def wig(x, w0, w1, z0, z1, y0, y1):
    """A keystone: narrow below, wide on top."""
    P = np.array([(x - w0, y, z0) for y in (y0,)] + [(x + w0, y0, z0), (x + w1, y0, z1), (x - w1, y0, z1), (x - w0, y1, z0), (x + w0, y1, z0), (x + w1, y1, z1), (x - w1, y1, z1)])
    m = P.mean(0)
    T = []
    for f in ((0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (3, 2, 6, 7), (0, 3, 7, 4), (1, 2, 6, 5)):
        for t in ((f[0], f[1], f[2]), (f[0], f[2], f[3])):
            a, b, c = P[list(t)]
            T.append(t if np.cross(b - a, c - a) @ ((a + b + c) / 3 - m) > 0 else t[::-1])
    return P, np.array(T)


def luik(p, x0, x1, z0, z1, col, b=.5):
    """A pair of shutters with slats."""
    for s, x in ((-1, x0), (1, x1)):
        a, c = sorted((x + s * .06, x + s * (.06 + b)))
        p.box(a, c, .01, .055, z0, z1, "paint", col, .01)
        z = np.arange(z0 + .12, z1 - .1, .085)
        z = z[np.abs(z - (z0 + z1) / 2) > .07]
        p.boxes(np.column_stack([np.full(len(z), a + .07), np.full(len(z), c - .07), np.full(len(z), .05), np.full(len(z), .072), z, z + .05]), "paint", tone(col, 1.22), 0)


def slab(p, w, h, mat, col, gaten=(), dik=.34, y=0.0):
    """The wall of a bay with its openings."""
    upright(p, rect(-w / 2, w / 2, 0, h), [g if len(g) > 4 or np.asarray(g).ndim == 2 else rect(*g) for g in gaten], y, dik, mat, col)


# ------------------------------------------------------------------ bays
def raamvak(mat, col, b=1.2, z0=.8, z1=2.65, n=1, tussen=.5, soort="schuif", hoog=0., sill=STONE, lintel=STONE, luiken=None, bloem=0., frame=WHITE, extra=None, diep=.24, kans=.62, rand=None):
    """A piece of wall with n windows."""
    def maak(p, w, h, rng):
        bb = min(b, (w - .3 - (n - 1) * tussen) / n)
        t = n * bb + (n - 1) * tussen
        ws = [(-t / 2 + k * (bb + tussen), -t / 2 + k * (bb + tussen) + bb) for k in range(n)]
        slab(p, w, h, mat, col, [gat(a, c, z0, z1, hoog) for a, c in ws])
        for a, c in ws:
            raam(p, a, c, z0, z1, -diep, frame, soort, hoog, sill, lintel, rng, kans=kans)
            if luiken:
                luik(p, a, c, z0 - .02, z1 + .02, luiken, min(.5, bb * .46))
            if rng.random() < bloem:
                bloembak(p, a, c, .12, .32, z0 - .10, .18, rng, ("#3a5a40", "#5a3d28", "#e9e4d8")[rng.integers(0, 3)], COLS[rng.integers(0, 4)], .9)
        if rand:
            p.box(-w / 2, w / 2, -.1, .07, 0, .14, "stone", rand, .012)
        if extra:
            extra(p, w, h, rng)
    return maak


def blind(mat, col, extra=None, nis=False):
    def maak(p, w, h, rng):
        if nis and w > 1.2:
            slab(p, w, h, mat, col, [(-w / 2 + .35, w / 2 - .35, .5, h - .5)])
            p.box(-w / 2 + .3, w / 2 - .3, -.2, -.08, .4, h - .4, mat, tone(col, .93), 0)
        else:
            slab(p, w, h, mat, col)
        if extra:
            extra(p, w, h, rng)
    return maak


def erker(mat, col, trim=WHITE, uit=.85, boven=True, frame=WHITE):
    """A bay window that leans out over the street."""
    def maak(p, w, h, rng):
        b = min(w - .3, 3.0) / 2
        slab(p, w, h, mat, col, [(-b + .1, b - .1, .2, h - .3)])
        o = np.array([(-b, 0), (-b + uit * .55, uit), (b - uit * .55, uit), (b, 0)])
        g = np.vstack([o, [(b, -.1), (-b, -.1)]])
        for z0, z1, d in ((.0, .14, .08), (h - .34, h - .16, .10), (h - .16, h - .02, .02)):
            q = dij(g, d)
            q[-2:, 1] = -.1
            p.plate(q, (), z1, z1 - z0, "paint", trim)
        n, e = normalen(o, False)
        for i in range(3):
            a, c = o[i], o[i + 1]
            L = np.linalg.norm(c - a)
            q = Part()
            ruit(q, -L / 2 + .03, L / 2 - .03, .85, h - .38, -.08)
            achterglas(q, -L / 2 + .08, L / 2 - .08, .87, h - .5, -.08, rng, .5)
            q.box(-L / 2, L / 2, -.08, .02, .14, .85, "paint", trim, .01)
            m = max(1, int(round(L / .62)))
            for k in range(m):
                x0, x1 = -L / 2 + L * k / m + .07, -L / 2 + L * (k + 1) / m - .07
                q.box(x0, x1, .02, .04, .26, .74, "paint", tone(trim, .95), .01)
            for k in range(m + 1):
                x = -L / 2 + L * k / m
                q.box(x - .035, x + .035, -.06, .035, .85, h - .34, "paint", frame, .008)
            q.box(-L / 2, L / 2, -.05, .05, .82, .89, "paint", frame, .01)
            q.box(-L / 2, L / 2, -.05, .03, h - 1.02, h - .95, "paint", frame, .008)
            zet(p, q, [(*((a + c) / 2), 0)], math.atan2(e[i][1], e[i][0]))
        if rng.random() < .5:
            bloembak(p, -b + uit * .6, b - uit * .6, uit + .03, uit + .22, .60, .18, rng, "#3a5a40", COLS[rng.integers(0, 4)], .9)
    return maak


def spullen(p, x0, x1, y0, y1, z, rng, vol=1.0):
    """What people put on a balcony: plants, a chair, washing, a parasol, a bicycle, a lounger, toys."""
    w = x1 - x0
    k = rng.random()
    if k < .22 * vol and w > 1.7 and y1 - y0 > .8:
        kleren(p, x0 + .15, x1 - .15, (y0 + y1) / 2 + .15, z + 1.85, rng)
        for x in (x0 + .15, x1 - .15):
            p.cyl((x, (y0 + y1) / 2 + .15, z), (x, (y0 + y1) / 2 + .15, z + 1.95), .018, "steel", "#cfd6da", 6)
    elif k < .50 * vol:
        c = ("#ffcf2e", "#e8573a", "#36a6c8", "#ffffff", "#3f9f6a")[rng.integers(0, 5)]
        m = rng.uniform(x0 + .5, x1 - .5) if w > 1.2 else (x0 + x1) / 2
        m = max(x0 + .70, min(m, x1 - 1.13)) if w > 1.9 else max(x0 + .70, min(m, x1 + .10))      # the whole set stays on the balcony
        p.put(chair(c), [(m - .42, (y0 + y1) / 2, z)], .25)
        if w > 1.9:
            p.put(table(.28, .62), [(m + .25, (y0 + y1) / 2, z)])
            p.put(chair(c), [(m + .85, (y0 + y1) / 2, z)], PI - .2)
    elif k < .64 * vol and w > 2.2 and y1 - y0 > .9:
        a = [("#e8452e", "#fff6e2"), ("#2f8fd0", "#ffffff"), ("#ffc52e", "#ffffff"), ("#3fa06a", "#fff6e2")][rng.integers(0, 4)]
        p.put(parasol(*a, .95, 2.15), [((x0 + x1) / 2 + .3, (y0 + y1) / 2, z)])
        p.put(chair("#ffffff"), [((x0 + x1) / 2 - .5, (y0 + y1) / 2, z)], 0)
    elif k < .72 * vol and w > 1.9:
        ell(p, ((x0 + x1) / 2, (y0 + y1) / 2, z + .34), (.33, .33, .33), TRUI[rng.integers(0, 7)], "gloss", 18, 10)
    if rng.random() < .75 * vol:
        s = 1 if rng.random() < .5 else -1
        x, r = (x1 - .30 if s > 0 else x0 + .30), rng.uniform(.18, .28)
        p.lathe([(0, 0), (r * .8, 0), (r, .36), (r * .86, .36), (0, .32)], "gloss", ("#d8703a", "#f4f1e8", "#33393f", "#3f8fc0")[rng.integers(0, 4)], 14, (x, y1 - .34, z))
        groen(p, (x - r * 1.3, y1 - .34 - r * 1.3, z + .3), (x + r * 1.3, y1 - .34 + r * 1.2, z + rng.uniform(.9, 1.6)), 90, rng, .19)


def glashek(p, x0, x1, y0, y1, z, h=1.0, col="#8fc4d2", rail="#cfd6da"):
    """A railing of tinted glass on three sides."""
    p.box(x0, x1, y1 - .03, y1, z + .06, z + h, "darkglass", rgb(col), 0)
    for x in (x0, x1 - .03):
        p.box(x, x + .03, y0, y1 - .03, z + .06, z + h, "darkglass", rgb(col), 0)
        p.box(x - .01, x + .04, y0, y1, z + h, z + h + .05, "steel", rail, 0)
    p.box(x0 - .01, x1 + .01, y1 - .045, y1 + .015, z + h, z + h + .05, "steel", rail, .01)


def balkon(mat, col, uit=1.15, soort="hek", b=2.0, frame=WHITE, z1=2.65, lintel=STONE, vloer=STONE, hekcol=IRON, vol=1.0, bloem=.7, soortraam="stolp", consoles=True, breed=None, ramen=0):
    """French doors on a balcony, with somebody's things on it. ramen: a small window on both sides as well."""
    def maak(p, w, h, rng):
        bb = min(b, w - .5) / 2
        gaten = [gat(-bb, bb, .12, z1)]
        zij = []
        if ramen and w > 2 * bb + 2.2:
            m, r = (w / 2 + bb) / 2 + .05, ramen / 2
            zij = [(-m - r, -m + r), (m - r, m + r)]
        slab(p, w, h, mat, col, gaten + [(a, c, .8, z1) for a, c in zij])
        for a, c in zij:
            raam(p, a, c, .8, z1, frame=frame, lintel=lintel, rng=rng)
        raam(p, -bb, bb, .12, z1, frame=frame, soort=soortraam, sill=None, lintel=lintel, rng=rng, kans=.4)
        B = min(breed or (2 * bb + .9), w - .1) / 2
        p.box(-B, B, -.1, uit, -.08, .10, "stone", vloer, .02)
        p.box(-B - .03, B + .03, uit - .12, uit + .03, -.02, .06, "stone", tone(vloer, .92), .01)
        if consoles:
            for x in (-B + .3, B - .3):
                p.sweep(curve([(x, .02, -.75), (x, .22, -.62), (x, uit * .72, -.10)], 8), rrect(-.07, .07, -.09, .09, .02, 1), "stone", vloer)
        if soort == "glas":
            glashek(p, -B, B, 0, uit, .10)
        elif soort == "dicht":                             # a closed parapet with a rail on it
            p.box(-B, B, uit - .12, uit, .10, .82, mat if mat != "baksteen" else "paint", col if mat != "baksteen" else WHITE, .02)
            for x in (-B, B - .12):
                p.box(x, x + .12, 0, uit - .12, .10, .82, mat if mat != "baksteen" else "paint", col if mat != "baksteen" else WHITE, .02)
            p.box(-B, B, uit - .09, uit - .03, 1.02, 1.07, "steel", "#cfd6da", .01)
            for x in np.linspace(-B + .1, B - .1, 4):
                p.box(x - .015, x + .015, uit - .075, uit - .045, .82, 1.02, "steel", "#cfd6da", 0)
        else:
            hek(p, -B + .04, B - .04, uit - .05, .10, .95, hekcol, sides=uit - .07)
        if rng.random() < bloem:
            bloembak(p, -B + .12, B - .12, uit - .02, uit + .17, .62, .20, rng, ("#7a4a2a", "#3a5a40", "#e9e4d8")[rng.integers(0, 3)], COLS[rng.integers(0, 4)], 1.)
        spullen(p, -B + .08, B - .08, .05, uit - .08, .10, rng, vol)
    return maak


def loggia(mat, col, diep=1.7, frame="#2f363c", rail="glas", railcol="#9fd0d8", vol=1.0, plafond=WHITE, uit=0.0, dicht=.18, vloer="#e9ecee"):
    """A modern balcony that lies inside the wall: side walls, ceiling, wide glass behind it."""
    def maak(p, w, h, rng):
        b = w / 2 - dicht
        for s in (-1, 1):
            p.box(s * w / 2, s * b, -diep - .1, .0, 0, h, mat, col, 0)
        p.box(-w / 2, w / 2, -diep - .1, uit, h - .30, h, mat, col, 0)
        p.box(-b, b, -diep, -.02, h - .32, h - .30, "paint", plafond, 0)
        p.box(-w / 2, w / 2, -diep - .1, uit, -.02, .10, "paint", vloer, .012)
        ruit(p, -b, b, .10, h - .30, -diep, "kamerbreed")
        achterglas(p, -b, b, .12, h - .35, -diep, rng, .5)
        for x in np.linspace(-b, b, 4 if b > 1.6 else 3):
            p.box(x - .04, x + .04, -diep, -diep + .09, .10, h - .30, "paint", frame, .008)
        p.box(-b, b, -diep, -diep + .09, h - .38, h - .30, "paint", frame, .008)
        p.box(-b, b, -diep, -diep + .09, .10, .20, "paint", frame, .008)
        y = uit - .06 if uit else -.10
        if rail == "glas":
            p.box(-b, b, y - .03, y, .14, 1.05, "darkglass", rgb(railcol), 0)
            p.box(-b, b, y - .05, y + .02, 1.05, 1.10, "steel", "#dfe5e8", .01)
        elif rail == "hout":
            z = np.arange(.2, 1.05, .16)
            p.boxes(np.column_stack([np.full(len(z), -b), np.full(len(z), b), np.full(len(z), y - .04), np.full(len(z), y), z, z + .11]), "wood", "#c08a52", .008)
        else:
            hek(p, -b, b, y - .03, .10, .95, railcol)
        if rng.random() < .45:
            bloembak(p, -b + .1, b - .1, y - .36, y - .08, .10, .42, rng, ("#ffffff", "#33393f", "#c8703f")[rng.integers(0, 3)], COLS[rng.integers(0, 4)], 1.)
        spullen(p, -b + .1, b - .1, -diep + .15, y - .1, .10, rng, vol)
        ell(p, (0, -diep * .5, h - .36), (.14, .14, .05), rgb("#ffe7bd"), "glow", 12, 6)
    return maak


def glasvak(vin="#dfe5e8", borst="#7fb4c4", glas="kantoor", tint=(1., 1., 1.), n=2, vinuit=.10, band=.75, bandmat="gloss", open_=.0):
    """Glass of a modern tower: panes between slender fins, a coloured band under them."""
    def maak(p, w, h, rng):
        ruit(p, -w / 2, w / 2, band, h - .10, -.10, glas, tint)
        p.box(-w / 2, w / 2, -.3, -.03, 0, band, bandmat, borst, 0)
        p.box(-w / 2, w / 2, -.3, .02, h - .10, h, "paint", vin, 0)
        p.box(-w / 2, w / 2, -.12, .02, band - .04, band + .05, "paint", vin, .008)
        for k in range(n):
            x = -w / 2 + w * k / n
            p.box(x - .035, x + .035, -.12, vinuit if k == 0 else .03, 0, h, "paint", vin, .008)
        if open_ and rng.random() < open_:                 # a window that stands open
            x = -w / 2 + w / n * rng.integers(0, n)
            q = Part().box(.04, w / n - .04, 0, .04, .0, h - band - .3, "darkglass", rgb("#a9d3de"), 0)
            p.put(q, [(x, 0, band + .1)], R=rotx(.22))
    return maak


def pui(nr, tekst, main, dark, trim, c0="#e8452e", c1="#fff6e6", letter=GOLD, luifel=True, hoog=None, deur=True, bloem=True):
    """A shop on the ground floor of any width: wooden front, window with its painted interior, awning and lettered board."""
    from winkels import awning, gooseneck

    def maak(p, w, h, rng):
        H = hoog or h
        t = H - 1.15
        a = w / 2 - .38
        td = t * .80
        x_ = -w / 2 if not deur else -a + 1.42
        p.box(x_, w / 2, -.7, -.62, 0, H, "paint", dark, 0)
        if deur:
            p.box(-w / 2, x_, -.7, -.62, td + .08, H, "paint", dark, 0)
        for s in (-1, 1):
            p.box(s * w / 2, s * a, -.64, .10, 0, t + .05, "paint", main, .015)
            p.box(s * (w / 2 - .09), s * (a + .09), .10, .125, .75, t - .25, "paint", tone(main, 1.22), .012)
            p.box(s * w / 2, s * (a - .03), -.64, .15, 0, .48, "paint", dark, .02)
        slot = "ruit%02d" % nr
        x0 = -a if not deur else -a + 1.45
        z0 = .62
        if deur:                      # the painted shop beside the door and above it; behind the door a shop that is real
            f, k_ = (x0 + a) / (2 * a), (td - .12) / (t - .12)
            p.quad(((x0 + a) / 2, -.22, (.12 + t) / 2), RIGHT, UP, a - x0, t - .12, slot, (f, 0, 1, 1))
            p.quad(((x0 - a) / 2, -.22, (td + t) / 2), RIGHT, UP, x0 + a, t - td, slot, (0, k_, f, 1))
        else:
            p.quad((0, -.22, (.12 + t) / 2), RIGHT, UP, 2 * a, t - .12, slot, (0, 0, 1, 1))
        p.box(x0, a, -.5, -.02, 0, z0, "paint", main, .01)
        m = max(2, int(round((a - x0) / 1.1)))
        for k in range(m):
            u0, u1 = x0 + (a - x0) * k / m, x0 + (a - x0) * (k + 1) / m
            p.box(u0 + .07, u1 - .07, -.02, .012, .14, z0 - .10, "paint", tone(main, 1.25), .012)
        p.box(x0 - .02, a + .02, -.3, .11, z0, z0 + .07, "paint", trim, .015)
        for k in range(m + 1):
            x = x0 + (a - x0) * k / m
            p.box(x - .035, x + .035, -.2, .0, z0, t, "paint", trim, .01)
        p.box(-a, a, -.2, .0, t * .80, t * .80 + .07, "paint", trim, .01)
        p.box(-a, a, -.2, .03, t - .07, t, "paint", trim, .01)
        if deur:
            x1 = x0 - .05
            for x in (-a, x1 - .10):
                p.box(x, x + .10, -.2, .04, .12, t, "paint", trim, .01)
            n_ = soort_(main, nr)
            winkeltje(p, -a + .04, x1 - .04, .12, td + .06, -.20, 2.1, n_, main, c0, rng)
            deurblad(p, -a + .108, x1 - .108, .135, td - .005, -.15, main, 4)
            p.box(-a - .02, x1, -.6, .32, 0, .12, "stone", "#d9d2c4", .02)
        p.box(-w / 2, w / 2, -.64, .12, t + .02, H - .22, "paint", dark, .01)
        for z in (t + .12, H - .36):
            p.box(-w / 2 + .06, w / 2 - .06, .12, .16, z, z + .045, "gloss", GOLD, .01)
        if tekst:
            words(p, tekst, 0, .12, (t + H - .16) / 2, .72, letter, .06, wide=w - 1.0)
        p.box(-w / 2, w / 2, -.64, .26, H - .22, H - .08, "paint", trim, .025)
        p.box(-w / 2, w / 2, -.64, .18, H - .08, H, "paint", trim, .015)
        if luifel:
            awning(p, -a - .02, a + .02, t + .08, 1.25, .62, c0, c1, max(5, int(round(a * 2 / .55))))
        for x in np.linspace(-a * .75, a * .75, max(2, int(round(w / 2.4)))):
            gooseneck(p, x, H - .40)
        if bloem and a - x0 > 1.5:
            bloembak(p, x0 + .1, a - .1, .12, .36, .34, .22, rng, dark, COLS[rng.integers(0, 4)], .9)
    if deur:
        maak.deur = lambda w: (-w / 2 + 1.10, 1.7)
    return maak


JAS = ("#e8362f", "#2f7fb8", "#ffc52e", "#3f9a5a", "#ff7a3a", "#8a5ac8", "#22b0b8")
HALMUUR = ("#f3dcae", "#bfe0d6", "#f0c3b0", "#c9d6ee", "#e9e2c4", "#d8c6e6", "#f6d88a", "#cfe3b4")


def hal(p, x0, x1, z0, z1, y, diep, soort, dubbel=False):
    """What is behind a front door: a little hall with coats on their pegs, boots, a lamp and at the end stairs, a glass door or a
    painting. The leaf itself is not in the model (deurblad below): the game hangs it and opens it."""
    muur = HALMUUR[soort % 8]
    m, y0, w, h = (x0 + x1) / 2, y - diep, x1 - x0, z1 - z0
    licht = lambda c, g=.30: rgb(c, g)
    p.quad((m, y0, z0 + h / 2), RIGHT, UP, w, h, "glowpaint", (0, 0, 1, 1), licht(muur, .42))
    for x, r in ((x0, (0, -1, 0)), (x1, (0, 1, 0))):
        p.quad((x, y - diep / 2, z0 + h / 2), r, UP, diep, h, "glowpaint", (0, 0, 1, 1), licht(muur))
        p.quad((x + (.012 if x == x0 else -.012), y - diep / 2, z0 + .45), r, UP, diep, .9, "glowpaint", (0, 0, 1, 1), licht(WHITE, .22))
    p.quad((m, y - diep / 2, z0 + .012), RIGHT, (0, -1, 0), w, diep, "wood", (0, 0, w, diep), "#b98a5a")
    p.quad((m, y - diep / 2, z1), RIGHT, (0, 1, 0), w, diep, "glowpaint", (0, 0, 1, 1), licht(WHITE, .5))
    kl = JAS[(soort // 8) % 7]
    p.box(m - w * .30, m + w * .30, y - diep * .92, y - .25, z0 + .012, z0 + .03, "fabric", kl, 0)
    p.box(m - w * .24, m + w * .24, y - diep * .88, y - .31, z0 + .03, z0 + .034, "fabric", "#fff1d0", 0)
    p.cyl((m, y - diep * .5, z1), (m, y - diep * .5, z1 - .30), .012, "paint", IRON, 5)
    p.ball((m, y - diep * .5, z1 - .38), .10 if not dubbel else .17, "glow", rgb("#ffe2ad"), 9, 6)
    eind = (soort // 3) % 3
    if dubbel:
        p.box(m - w * .30, m + w * .30, y0, y0 + .5, z0, z0 + .85, "wood", "#8a5a34", .02)
        p.box(m - w * .33, m + w * .33, y0, y0 + .56, z0 + .85, z0 + .91, "stone", "#f2ece0", .01)
        for s in (-1, 1):
            p.lathe([(0, 0), (.09, 0), (.13, .2), (.08, .28), (0, .28)], "gloss", kl, 9, (m + s * w * .24, y0 + .28, z0 + .91))
            groen(p, (m + s * w * .24 - .2, y0 + .1, z0 + 1.15), (m + s * w * .24 + .2, y0 + .5, z0 + 1.6), 40, np.random.default_rng(soort), .13)
        p.box(m - .55, m + .55, y0, y0 + .05, z0 + 1.3, z0 + 2.05, "gloss", GOLD, .01)
        p.quad((m, y0 + .055, z0 + 1.675), RIGHT, UP, 1.0, .65, "glowpaint", (0, 0, 1, 1), licht("#4f9fd0", .4))
        p.box(m - .5, m + .5, y0 + .056, y0 + .06, z0 + 1.35, z0 + 1.6, "glowpaint", licht("#5fa348", .3), 0)
        return
    if eind == 0:                     # stairs that go up into the light
        for k in range(5):
            p.box(x0 + .02, x1 - w * .12, y0, y0 + .22 * (5 - k), z0 + .17 * k, z0 + .17 * (k + 1), "wood", "#c89a64" if k % 2 else "#d6a873", 0)
            p.box(x0 + w * .2, x1 - w * .3, y0, y0 + .22 * (5 - k) + .006, z0 + .17 * k + .02, z0 + .17 * (k + 1) + .006, "fabric", kl, 0)
        p.pipe([(x1 - .07, y0 + 1.2, z0 + .95), (x1 - .07, y0 + .02, z0 + 1.85)], .028, "wood", "#7a4a2c", 6)
        p.quad((m, y0 + .006, z1 - h * .2), RIGHT, UP, w * .9, h * .36, "glowpaint", (0, 0, 1, 1), licht("#ffe9b8", .85))
    elif eind == 1:                   # a glass door with a room behind it
        p.box(m - w * .38, m + w * .38, y0, y0 + .04, z0, z0 + min(2.05, h - .15), "paint", WHITE, .01)
        ruit(p, m - w * .28, m + w * .28, z0 + .75, z0 + min(1.95, h - .25), y0 + .045)
        p.ball((m + w * .33, y0 + .09, z0 + 1.0), .03, "gloss", GOLD, 7, 5)
    else:                             # a chest with a plant, a round mirror above it
        p.box(m - w * .32, m + w * .32, y0, y0 + .34, z0 + .06, z0 + .78, "gloss", kl, .015)
        for k in (0, 1):
            p.box(m - w * .27, m + w * .27, y0 + .34, y0 + .355, z0 + .14 + k * .32, z0 + .40 + k * .32, "gloss", tone(kl, 1.25), .01)
        p.lathe([(0, 0), (.08, 0), (.11, .16), (0, .16)], "gloss", WHITE, 9, (m - w * .16, y0 + .17, z0 + .78))
        groen(p, (m - w * .16 - .15, y0 + .05, z0 + .9), (m - w * .16 + .15, y0 + .32, z0 + 1.3), 26, np.random.default_rng(soort), .11)
        p.cyl((m + w * .06, y0 + .0, z0 + 1.5), (m + w * .06, y0 + .03, z0 + 1.5), w * .26, "gloss", GOLD, 18)
        p.cyl((m + w * .06, y0 + .028, z0 + 1.5), (m + w * .06, y0 + .034, z0 + 1.5), w * .22, "glowpaint", licht("#dff0f4", .4), 18)
    # the wall on the right: pegs with coats, a child's low down, boots under them
    p.box(x1 - .03, x1, y - diep * .80, y - diep * .28, z0 + 1.55, z0 + 1.63, "wood", "#7a4a2c", 0)
    for k in range(3):
        yy, c = y - diep * (.74 - .20 * k), JAS[(soort + k * 3) % 7]
        lang = (.75, .5, .62)[(soort + k) % 3]
        p.sweep([(x1 - .09, yy, z0 + 1.58 - lang), (x1 - .08, yy, z0 + 1.35), (x1 - .04, yy, z0 + 1.57)], rect(-.10, .10, -.05, .05), "fabric", c, up=(0, 1, 0), scale=np.array([1.1, .95, .35]))
    for k in range(2):
        yy, c = y - diep * (.66 - .16 * k), JAS[(soort // 2 + 5) % 7]
        p.box(x1 - .16, x1 - .08, yy, yy + .09, z0 + .012, z0 + .26, "gloss", c, .01)
        p.box(x1 - .25, x1 - .08, yy, yy + .09, z0 + .012, z0 + .09, "gloss", c, .01)


def winkeltje(p, x0, x1, z0, z1, y, diep, soort, main, c0, rng):
    """What is behind a shop door: shelves full of coloured things to the ceiling, a rug, a lamp and a bell on a counter."""
    muur = HALMUUR[(soort + 3) % 8]
    m, y0, w, h = (x0 + x1) / 2, y - diep, x1 - x0, z1 - z0
    licht = lambda c, g=.30: rgb(c, g)
    p.quad((m, y0, z0 + h / 2), RIGHT, UP, w, h, "glowpaint", (0, 0, 1, 1), licht(muur, .42))
    for x, r in ((x0, (0, -1, 0)), (x1, (0, 1, 0))):
        p.quad((x, y - diep / 2, z0 + h / 2), r, UP, diep, h, "glowpaint", (0, 0, 1, 1), licht(muur))
    n = max(2, int(w / .36))
    for k in range(3 * n):                                 # tiles like a chess board
        i, j = k % n, k // n
        p.box(x0 + w * i / n, x0 + w * (i + 1) / n, y - diep * (j + 1) / 3, y - diep * j / 3, z0, z0 + .014, "gloss", "#fff6e6" if (i + j) % 2 else tone(c0, .9), 0)
    p.quad((m, y - diep / 2, z1), RIGHT, (0, 1, 0), w, diep, "glowpaint", (0, 0, 1, 1), licht(WHITE, .5))
    p.cyl((m, y - diep * .45, z1), (m, y - diep * .45, z1 - .22), .012, "paint", IRON, 5)
    p.lathe([(.17, 0), (.05, .13), (0, .13)], "gloss", main, 12, (m, y - diep * .45, z1 - .36))
    p.ball((m, y - diep * .45, z1 - .35), .075, "glow", rgb("#ffe2ad"), 9, 6)
    p.box(x0 + .02, x1 - .02, y0 + .02, y0 + .55, z0, z0 + .82, "wood", tone(main, 1.1), .02)
    p.box(x0, x1, y0, y0 + .62, z0 + .82, z0 + .88, "wood", "#c8935a", .01)
    p.lathe([(.075, 0), (.075, .012), (.06, .045), (.02, .065), (0, .066)], "gloss", GOLD, 12, (m + w * .28, y0 + .48, z0 + .88))
    p.ball((m + w * .28, y0 + .48, z0 + .955), .012, "gloss", GOLD, 6, 4)
    vorm_ = soort % 4
    for e in range(4):
        z = z0 + 1.18 + e * .32
        if z + .3 > z1:
            break
        p.box(x0 + .02, x1 - .02, y0, y0 + .26, z - .03, z, "wood", "#a8703c", 0)
        k = max(4, int(w / .19))
        for i in range(k):
            x = x0 + w * (i + .5) / k
            c = JAS[(i * 3 + e * 2 + soort) % 7]
            if vorm_ == 0:                                 # jars of sweets
                p.lathe([(0, 0), (.062, 0), (.07, .03), (.07, .15), (.045, .17), (.045, .20), (0, .205)], "gloss", c, 9, (x, y0 + .14, z))
            elif vorm_ == 1:                               # books
                p.box(x - .07, x + .06, y0 + .04, y0 + .22, z, z + .17 + .05 * ((i * 5 + e) % 3), "paint", c, .004)
            elif vorm_ == 2:                               # balls and boxes
                if (i + e) % 2:
                    p.ball((x, y0 + .14, z + .08), .08, "gloss", c, 10, 7)
                else:
                    p.box(x - .07, x + .07, y0 + .06, y0 + .21, z, z + .13, "paint", c, .008)
                    p.box(x - .074, x + .074, y0 + .12, y0 + .15, z, z + .134, "paint", WHITE, 0)
            else:                                          # pots with a plant
                p.lathe([(0, 0), (.045, 0), (.06, .09), (0, .085)], "gloss", c, 8, (x, y0 + .14, z))
                groen(p, (x - .06, y0 + .07, z + .10), (x + .06, y0 + .21, z + .22), 5, rng, .08, LOOF[e % 3])


def deurblad(p, x0, x1, z0, z1, y, col, soort, rechts=False):
    """Where a leaf hangs (hinge first). The marks are taken out of the model in klaar() and end in the table of the game."""
    a, b = (x1, x0) if rechts else (x0, x1)
    c = rgb(col, 1 - (soort * 2 + rechts + .5) / 16)
    p.add("_blad", np.array([(a, y, z0), (b, y, z0), (b, y, z1), (a, y, z1)], float), np.array([(0, 1, 2), (0, 2, 3)]), None, np.zeros((2, 3, 2)), c)


def soort_(col, x=0):
    return int(sum(int(round(v * 255)) * k for v, k in zip(rgb(col)[:3], (3, 7, 13)))) + int(abs(x) * 10)


def voordeur(p, x, w, z0, z1, col, y=-.32, hoog=0., licht=True, dubbel=True, trim=WHITE, diep=None):
    """A tall front door of panels, with a light above it; it opens (hal, deurblad)."""
    top = z1 - (.62 if licht and not hoog else 0)
    n = soort_(col, w)
    for a, b in ((x - w / 2, x - w / 2 + .10), (x + w / 2 - .10, x + w / 2)):
        p.box(a, b, y - .02, y + .16, z0, z1, "paint", trim, .012)
    hal(p, x - w / 2 + .05, x + w / 2 - .05, z0, top + .04, y, diep or (2.4 if dubbel else 1.7), n, dubbel)
    leaves = [(x - w / 2 + .10, x), (x, x + w / 2 - .10)] if dubbel else [(x - w / 2 + .10, x + w / 2 - .10)]
    for i, (a, b) in enumerate(leaves):
        deurblad(p, a + .008, b - .008, z0 + .015, top - .005, y + .035, col, 3 if not dubbel and n % 3 == 0 else 1, i == 1)
    p.box(x - w / 2, x + w / 2, y - .02, y + .16, top, top + .10, "paint", trim, .012)
    if licht and not hoog:
        p.box(x - w / 2, x + w / 2, y - .1, y + .0, top + .1, z1, "paint", dark_(col), 0)
        ruit(p, x - w / 2 + .1, x + w / 2 - .1, top + .1, z1, y + .03)
    if hoog:
        upright(p, gat(x - w / 2, x + w / 2, z1 + .04, z1 + .05, hoog), (), y, .1, "paint", dark_(col))
        ruit(p, x - w / 2 + .05, x + w / 2 - .05, z1 + .05, z1 + hoog, y + .02)
        for t in np.linspace(0, PI, 7)[1:-1]:
            p.sweep([(x, y + .08, z1 + .05), (x + w / 2 * math.cos(t), y + .08, z1 + hoog * math.sin(t))], rect(-.02, .02, -.022, .022), "paint", trim, up=(0, 1, 0))


def dark_(col):
    return tone(col, .55)


def treden(p, x0, x1, n, h=.155, d=.30, y=0.0, col="#cfc8ba", wang=True):
    """Steps up to a door: n steps towards the street from y."""
    for k in range(n):
        p.box(x0 - .0, x1 + .0, y - .3, y + d * (n - k), h * k, h * (k + 1), "stone", col, .02)
    if wang:
        for s, x in ((-1, x0), (1, x1)):
            a, b = sorted((x, x + s * .36))
            p.box(a, b, y - .2, y + d * n + .12, 0, h * n + .12, "stone", tone(col, .95), .025)


def zuil(p, x, y, z0, z1, r=.30, col=STONE, mat="stone", kap="ionisch"):
    """A column with a foot and a head."""
    h = z1 - z0
    p.lathe([(0, 0), (r * 1.45, 0), (r * 1.45, .16), (r * 1.2, .20), (r * 1.28, .32), (r * 1.05, .40), (r, .5), (r * .98, h * .35), (r * .84, h - .55), (r * .95, h - .50), (r * .88, h - .44), (r * .90, h - .30), (r * 1.25, h - .18), (0, h - .18)], mat, col, 24, (x, y, z0))
    p.box(x - r * 1.45, x + r * 1.45, y - r * 1.45, y + r * 1.45, z1 - .20, z1, mat, col, .02)
    if kap == "ionisch":
        for s in (-1, 1):
            p.cyl((x + s * r * 1.18, y - r * 1.2, z1 - .34), (x + s * r * 1.18, y + r * 1.25, z1 - .34), r * .42, mat, col, 12)


def pilaster(p, x, z0, z1, b=.6, uit=.14, col=STONE, mat="stone"):
    p.box(x - b / 2, x + b / 2, -.1, uit, z0, z1, mat, col, .015)
    p.box(x - b / 2 - .07, x + b / 2 + .07, -.1, uit + .07, z0, z0 + .45, mat, col, .02)
    p.box(x - b / 2 - .06, x + b / 2 + .06, -.1, uit + .08, z1 - .32, z1, mat, col, .02)
    p.box(x - b / 2 - .03, x + b / 2 + .03, -.1, uit + .04, z1 - .48, z1 - .40, mat, col, .01)


def fronton(p, x0, x1, z, h, y0=-.4, y1=.35, col=STONE, mat="stone", veld=None):
    """A flat triangle over a portico or a door."""
    m = (x0 + x1) / 2
    upright(p, np.array([(x0 + .25, z), (x1 - .25, z), (m, z + h - .18)]), (), y1 - .28, y1 - .28 - y0, mat if veld is None else "stuc", col if veld is None else veld)
    for s in (-1, 1):
        a = np.array([(m + s * (x1 - m), z + .06), (m, z + h)])
        lijn(p, a, .34, y1 - y0, y1, mat, col)
    p.box(x0 - .1, x1 + .1, y0, y1 + .06, z - .22, z + .06, mat, col, .02)


# ------------------------------------------------------------------ roofs
def daknok(o):
    """The middle of an outline."""
    return np.asarray(o, float).mean(0)


def schilddak(p, o, z, h, uit=.45, mat="dakpan", col=WHITE, nok=None):
    """A hipped roof on a rectangle (front, right, back, left): ridge along the longer side. nok: half the length of the ridge."""
    q = dij(o, uit)
    x0, x1, y0, y1 = q[:, 0].min(), q[:, 0].max(), q[:, 1].min(), q[:, 1].max()
    w, d = x1 - x0, y1 - y0
    mx, my = (x0 + x1) / 2, (y0 + y1) / 2
    if w >= d:
        l = max(0., (w - d * .8) / 2) if nok is None else nok
        A, B = (mx - l, my, z + h), (mx + l, my, z + h)
        c = [(x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z)]
        F_ = [(c[0], c[1], B, A), (c[1], c[2], B), (c[2], c[3], A, B), (c[3], c[0], A)]
    else:
        l = max(0., (d - w * .8) / 2) if nok is None else nok
        A, B = (mx, my + l, z + h), (mx, my - l, z + h)
        c = [(x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z)]
        F_ = [(c[0], c[1], A), (c[1], c[2], B, A), (c[2], c[3], B), (c[3], c[0], A, B)]
    mid = np.array([mx, my, z])
    for f in F_:
        vlak(p, f, mid, mat, col)
    if np.linalg.norm(np.subtract(A, B)) > .3:
        p.cyl(A, B, .14, mat, col, 8)
    for k, e in enumerate(c):
        t = A if np.linalg.norm(np.subtract(e, A)) < np.linalg.norm(np.subtract(e, B)) else B
        p.cyl(e, t, .11, mat, col, 7)
    strook(p, q, [(-.5, -.16), (0, -.16), (.06, -.10), (.06, .04), (-.05, .05)], "paint", WHITE, z=z)


def vlak(p, pts, mid, mat, col, dik=0.):
    """One flat face of a roof, looking away from `mid`."""
    P = np.array(pts, float)
    n = np.cross(P[1] - P[0], P[2] - P[0])
    T = [(0, i, i + 1) for i in range(1, len(P) - 1)]
    if n @ (P.mean(0) - mid) < 0:
        T = [t[::-1] for t in T]
        n = -n
    p.add(mat, P, np.array(T), None, dakuv(P, T, n, mat), rgb(col) if isinstance(col, str) else col)


def dakuv(P, T, n, mat):
    """Coordinates that run down the slope, so that tiles lie the right way."""
    n = unit(n)
    u = unit(np.cross([0, 0, 1.0], n)) if abs(n[2]) < .999 else np.array([1.0, 0, 0])
    v = np.cross(n, u)
    q = P[np.array(T)]
    return np.stack([q @ u, q @ v], 2) / TILE.get(mat, 1.0)


def dakkapel(p, x, y, z, w=1.5, h=1.7, d=1.9, rng=None, dak="zadel", mat="dakpan", col=WHITE, wang=WHITE, yaw=0.0, frame=WHITE):
    """A dormer: front at y, body behind it into the roof."""
    q = Part()
    b = w / 2
    upright(q, rect(-b, b, 0, h), [rect(-b + .16, b - .16, .28, h - .14)], 0, .2, "paint", wang)
    raam(q, -b + .16, b - .16, .28, h - .14, -.16, frame, "stolp", 0., wang, None, rng, w=.055, uit=.08)
    for s in (-1, 1):
        q.box(s * b, s * (b - .10), -d, -.05, 0, h, mat if mat == "leisteen" else "paint", wang if mat != "leisteen" else col, 0)
    if dak == "zadel":
        t = b * .72
        upright(q, np.array([(-b - .02, h), (b + .02, h), (0, h + t)]), (), .0, .15, "paint", wang)
        for s in (-1, 1):
            m = np.array([0, -d / 2, h - 1.])
            vlak(q, [(s * (b + .16), .14, h - .06), (0, .14, h + t + .06), (0, -d, h + t + .06), (s * (b + .16), -d, h - .06)], m, mat, col)
            lijn(q, [(s * (b + .18), h - .10), (0, h + t + .02)], .15, .16, .16, "paint", wang)
    elif dak == "rond":
        a = np.linspace(PI, 0, 13)
        o = np.array([((b + .14) * math.cos(t), h + (b * .62) * math.sin(t)) for t in a])
        upright(q, np.vstack([o, [(b, h), (-b, h)]])[:-2], (), .02, .15, "paint", wang)
        P = np.array([[(x_, .16, z_), (x_, -d, z_)] for x_, z_ in o])
        q.sheet(P, mat, col, np.stack([np.repeat(np.linspace(0, w * 1.3, 13)[:, None], 2, 1), np.tile([0, d], (13, 1))], 2) / TILE.get(mat, 1.), flip=False, two=True)
        lijn(q, [(x_ * 1.02, z_ + .02) for x_, z_ in o], .14, .16, .18, "paint", wang)
    else:                                                  # flat
        q.box(-b - .14, b + .14, -d, .20, h, h + .16, "paint", wang, .02)
        q.box(-b - .08, b + .08, -d, .12, h + .16, h + .20, "steel", "#8c969c", 0)
    zet(p, q, [(x, y, z)], yaw, 0., rng)


def schoorsteen(p, x, y, z0, z1, mat="baksteen", col=BRICKS["rood"], b=.8, d=.6, n=3):
    p.box(x - b / 2, x + b / 2, y - d / 2, y + d / 2, z0, z1, mat, col, 0)
    p.box(x - b / 2 - .08, x + b / 2 + .08, y - d / 2 - .08, y + d / 2 + .08, z1 - .30, z1 - .16, mat, col, 0)
    p.box(x - b / 2 - .10, x + b / 2 + .10, y - d / 2 - .10, y + d / 2 + .10, z1, z1 + .12, "stone", STONE, .02)
    for k in range(n):
        u = x - b / 2 + b * (k + .5) / n
        p.lathe([(.09, 0), (.12, .06), (.10, .34), (.13, .42), (.09, .42)], "paint", "#b5552f", 10, (u, y, z1 + .12))


def airco(p, x, y, z, yaw=0.0, s=1.0):
    """An air conditioner with a fan on top."""
    q = Part()
    q.box(-.9, .9, -.5, .5, .15, 1.15, "paint", "#d5dade", .03)
    for u in (-.45, .45):
        q.lathe([(.34, 1.15), (.38, 1.15), (.38, 1.24), (.34, 1.24), (.34, 1.15)], "paint", "#8c969c", 18, (u, 0, 0))
        q.lathe([(.33, 1.16), (0, 1.16)], "paint", "#3a4248", 18, (u, 0, 0))
        q.boxes([[u - .32, u + .32, -.02, .02, 1.20, 1.22], [u - .02, u + .02, -.32, .32, 1.20, 1.22]], "steel", "#c2cace", 0)
    q.boxes([[-.84, .84, .5, .515, v, v + .05] for v in np.arange(.28, 1.05, .12)], "paint", "#9aa4aa", 0)
    for u in (-.75, .75):
        q.box(u - .06, u + .06, -.45, .45, 0, .15, "paint", "#5a6268", 0)
    p.put(q, [(x, y, z)], yaw, s)


def dakrand(p, o, z, h=.55, mat="stuc", col=STONE, kap=STONE, binnen="#8f959a", dik=.28):
    """A flat roof behind a low wall with a stone cap."""
    strook(p, o, [(0, 0), (0, h)], mat, col, z=z)
    strook(p, o, [(-dik, h), (-dik, 0)], mat, tone(col, .9) if isinstance(col, str) else col, z=z)
    strook(p, o, [(.0, h - .02), (.07, h), (.07, h + .10), (-dik - .05, h + .10), (-dik - .05, h)], "stone", kap, z=z)
    p.plate(dij(o, -dik), (), z + .06, 0, "concrete", binnen)


def zonnepanelen(p, x0, x1, y0, y1, z, rijen=3):
    """Solar panels, looking at the street."""
    a = math.radians(24)
    n = max(1, int((x1 - x0) / 1.75))
    q = Part()
    q.box(-.82, .82, -.75, .75, 0, .05, "gloss", "#dfe6ea", 0)
    q.box(-.78, .78, -.71, .71, .045, .056, "gloss", "#12306e", 0)
    q.boxes([[u - .004, u + .004, -.71, .71, .056, .058] for u in np.linspace(-.78, .78, 7)[1:-1]] + [[-.78, .78, u - .004, u + .004, .056, .058] for u in np.linspace(-.71, .71, 6)[1:-1]], "gloss", "#8fb0e0", 0)
    R = rotx(-a)
    at = [(x0 + (i + .5) * (x1 - x0) / n, y, z + .62) for y in np.linspace(y0 + .8, y1 - .8, rijen) for i in range(n)]
    p.put(q, at, R=np.broadcast_to(R, (len(at), 3, 3)))
    p.cyls([(x, y - .62, z) for x, y, _ in at], [(x, y - .62, z + .88) for x, y, _ in at], .025, "steel", "#9aa4aa", 5)
    p.cyls([(x, y + .62, z) for x, y, _ in at], [(x, y + .62, z + .34) for x, y, _ in at], .025, "steel", "#9aa4aa", 5)


def boompje(p, x, y, z, r, h, rng, cols=("#3f7a2c", "#5c9a38", "#79b548"), stam=.07, dicht=1.0):
    """A small tree of real leaves."""
    p.cyl((x, y, z), (x, y, z + h), stam, "bark", "#7a5a3a", 8)
    for a in np.arange(3) * 2.1 + rng.uniform(0, 2):
        p.cyl((x, y, z + h * .8), (x + r * .5 * math.cos(a), y + r * .5 * math.sin(a), z + h + r * .5), stam * .55, "bark", "#7a5a3a", 6)
    groen(p, (x - r, y - r, z + h - r * .25), (x + r, y + r, z + h + 1.55 * r), int(430 * r * r * dicht) + 40, rng, .26 + .05 * r, cols)


LOOF = (("#3f7a2c", "#5c9a38", "#79b548"), ("#e88fb8", "#f4b6d0", "#ffffff"), ("#4f8f3a", "#8fc04a", "#b8d85a"), ("#d8702a", "#e89a3a", "#c84f2a"))


def plantenbak(p, x0, x1, y0, y1, z, h, rng, col="#ffffff", hoog=.5, boom=False, mat="paint"):
    """A long trough with a hedge, flowers and now and then a tree."""
    p.box(x0, x1, y0, y1, z, z + h, mat, col, .03)
    a = (x1 - x0) * (y1 - y0)
    groen(p, (x0 + .02, y0, z + h - .05), (x1 - .02, y1, z + h + hoog), int(110 * a * (1 + hoog)) + 20, rng, .19)
    bloesem(p, (x0 + .1, y0, z + h + hoog * .5), (x1 - .1, y1, z + h + hoog), int(16 * a) + 6, rng, COLS[rng.integers(0, 4)], 1.5)
    if boom:
        n = max(1, int(max(x1 - x0, y1 - y0) / 3.2))
        for k in range(n):
            t = (k + .5) / n
            x, y = (x0 + (x1 - x0) * t, (y0 + y1) / 2) if x1 - x0 > y1 - y0 else ((x0 + x1) / 2, y0 + (y1 - y0) * t)
            boompje(p, x, y, z + h, rng.uniform(.7, 1.0), rng.uniform(1.1, 1.6), rng, LOOF[rng.integers(0, 3)])


def dakterras(p, x0, x1, y0, y1, z, rng, zitjes=2, licht=True):
    """Wooden boards with tables, parasols, loungers, plants and strings of light."""
    p.box(x0, x1, y0, y1, z, z + .10, "teak", WHITE, 0)
    n = 0
    for k in range(zitjes):
        x, y = x0 + (x1 - x0) * (k + .5) / zitjes, (y0 + y1) / 2 + rng.uniform(-.5, .5)
        a = [("#e8452e", "#fff6e2"), ("#2f8fd0", "#ffffff"), ("#ffc52e", "#ffffff"), ("#3fa06a", "#fff6e2"), ("#ff7fa8", "#ffffff")][(k + int(rng.integers(0, 5))) % 5]
        p.put(parasol(*a, 1.5, 2.5), [(x, y, z + .1)])
        p.put(table(.45), [(x, y, z + .1)])
        c = ("#36a6c8", "#ffcf2e", "#ffffff", "#e8573a")[rng.integers(0, 4)]
        for b in (0, 1, 2):
            g = b * 2 * PI / 3 + k
            p.put(chair(c), [(x + .85 * math.cos(g), y + .85 * math.sin(g), z + .1)], g + PI)
    for x in (x0 + .3, x1 - .3):
        plantenbak(p, x - .28, x + .28, y0 + .3, y1 - .3, z + .1, .45, rng, ("#ffffff", "#c8703f", "#33393f")[rng.integers(0, 3)], .55, y1 - y0 > 3.)
    if licht:
        for y in (y0 + .1, y1 - .1):
            for x in (x0 + .1, x1 - .1):
                p.cyl((x, y, z), (x, y, z + 2.9), .035, "paint", IRON, 7)
        for a, b in (((x0 + .1, y0 + .1), (x1 - .1, y1 - .1)), ((x0 + .1, y1 - .1), (x1 - .1, y0 + .1)), ((x0 + .1, y1 - .1), (x1 - .1, y1 - .1))):
            garland(p, (*a, z + 2.85), (*b, z + 2.85), .45, .5, ("#ffdca0", "#ffb0d0", "#a8ecff"), .05)


def koepel(p, x, y, z, r, h=None, col=COPPER, mat="gloss", ribben=16, lantaarn=True, bol=True):
    """A dome with ribs and a lantern on top."""
    h = h or r * 1.05
    a = np.linspace(0, PI / 2 - .10, 14)
    prof = [(r * math.cos(t), h * math.sin(t)) for t in a]
    p.lathe(prof + [(0, prof[-1][1] + .02)], mat, col, 48, (x, y, z), 80)
    for k in range(ribben):
        b = k * 2 * PI / ribben
        p.sweep([(x + (d + .03) * math.cos(b), y + (d + .03) * math.sin(b), z + e) for d, e in prof], rrect(-.07, .07, -.05, .06, .03, 1), mat, tone(col, .9), up=(0, 0, 1))
    p.lathe([(r - .1, -.25), (r + .22, -.25), (r + .30, -.12), (r + .30, .06), (r - .05, .10)], "stone", STONE, 48, (x, y, z))
    if lantaarn:
        q = r * .20
        top = z + prof[-1][1] - .1
        p.lathe([(q * 1.3, 0), (q * 1.3, .2), (q, .25)], "stone", STONE, 20, (x, y, top))
        for k in range(8):
            b = k * PI / 4
            p.cyl((x + q * math.cos(b), y + q * math.sin(b), top + .2), (x + q * math.cos(b), y + q * math.sin(b), top + q * 2.4), .06 + .02 * r / 4, "stone", STONE, 8)
        p.lathe([(0, .2), (q * .75, .2), (q * .75, q * 2.3), (0, q * 2.3)], "glow", rgb("#ffdfa0"), 16, (x, y, top))
        p.lathe([(q * 1.35, q * 2.4), (q * 1.35, q * 2.6), (q * 1.0, q * 3.2), (q * .3, q * 3.9), (0, q * 4.0)], mat, col, 20, (x, y, top), 60)
        if bol:
            p.ball((x, y, top + q * 4.0 + .2), .10 + q * .22, "gloss", GOLD, 14, 8)
            p.cyl((x, y, top + q * 4.), (x, y, top + q * 4.0 + 1.2 + q), .035, "gloss", GOLD, 8)


def vlaggetje(p, x, y, z, h=3.2, c=("#d8332a", "#ffffff", "#2f64c0"), b=1.5):
    """A flag on a pole, blown to the right."""
    p.cyl((x, y, z), (x, y, z + h), .04, "paint", WHITE, 8)
    p.ball((x, y, z + h + .06), .08, "gloss", GOLD, 10, 6)
    for k, col in enumerate(c):
        a, d = z + h - .1 - k * .32, z + h - .1 - (k + 1) * .32
        rows = [[(x + .05 + u * b, y + .12 * math.sin(u * 7), v - .10 * u) for v in (a, d)] for u in np.linspace(0, 1, 9)]
        p.sheet(rows, "fabric", col, None, True, two=True)


def bordje(p, x0, x1, z0, z1, y, tekst, col, letter=WHITE, rand=WHITE, size=None, mat="gloss"):
    """A lettered board on the front."""
    p.box(x0, x1, y - .12, y, z0, z1, mat, col, .03)
    p.box(x0 - .08, x1 + .08, y - .16, y - .06, z0 - .08, z1 + .08, "paint", rand, .03)
    words(p, tekst, (x0 + x1) / 2, y, (z0 + z1) / 2, size or (z1 - z0) * .78, letter, .08, wide=(x1 - x0) * .9)


def klokplaat(p, x, z, r, y, col="#f7f3e6", rand=GOLD):
    """The face of a clock without its hands (the game turns those)."""
    q = Part()
    q.lathe([(0, 0), (r, 0), (r, .06), (0, .06)], "glowpaint", rgb(col, .55), 40)
    q.lathe([(r * .97, -.02), (r * 1.10, -.02), (r * 1.10, .12), (r * .97, .12), (r * .97, -.02)], "gloss", rand, 40)
    for k in range(12):
        a = k * PI / 6
        l = .20 if k % 3 == 0 else .12
        b = Part().box(-r * .035 * (1.6 if k % 3 == 0 else 1), r * .035 * (1.6 if k % 3 == 0 else 1), r * (.90 - l), r * .90, .06, .08, "paint", "#1f2a3a", 0)
        q.put(b, [(0, 0, 0)], a)
    p.put(q, [(x, y, z)], R=STAND)


# ------------------------------------------------------------------ larger pieces
def pad(o, uit, closed=False):
    """A path along an outline, at a distance."""
    return dij(np.asarray(o, float), uit, closed)


def leuning(p, o, z, h=.95, col=IRON, closed=False, stap=.14, mat="paint", boven=None):
    """A railing along a path."""
    o = np.asarray(o, float)
    q = [(x, y, z + h) for x, y in o]
    p.pipe(q, .028, mat, boven or col, 7, loop=closed)
    p.pipe([(x, y, z + .10) for x, y in o], .018, mat, col, 5, loop=closed)
    s = np.vstack([o, o[:1]]) if closed else o
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(s, axis=0), axis=1))])
    t = np.arange(0, L[-1], stap)
    P = np.column_stack([np.interp(t, L, s[:, 0]), np.interp(t, L, s[:, 1])])
    p.cyls(np.column_stack([P, np.full(len(P), z + .04)]), np.column_stack([P, np.full(len(P), z + h)]), .011, mat, col, 4, caps=False)
    return p


def glaswand(p, o, z, h=1.0, col="#8fc4d2", rail="#cfd6da", closed=False):
    """A railing of tinted glass along a path."""
    o = np.asarray(o, float)
    strook(p, o, [(0, 0), (0, h)], "darkglass", col, closed, z=z, ends=False)
    strook(p, o, [(-.03, h), (-.03, 0)], "darkglass", col, closed, z=z, ends=False)
    p.pipe([(x, y, z + h) for x, y in pad(o, -.015, closed)], .032, "steel", rail, 7, loop=closed)
    return p


def galerij(p, o, uit, z, dik=.18, col=STONE, mat="stone", closed=False, hek_="hek", hekcol=IRON, h=1.0, band=None):
    """A balcony that goes along an outline (also round a corner): slab, edge and railing."""
    o = np.asarray(o, float)
    a = pad(o, uit, closed)
    if closed:
        p.plate(a, (), z, dik, mat, col)
    else:
        p.plate(np.vstack([a, pad(o, -.15)[::-1]]), (), z, dik, mat, col)
    if band:
        strook(p, a, [(0, -dik), (.05, -dik), (.05, .02), (-.02, .02)], "gloss", band, closed, z=z)
    e = pad(o, uit - .07, closed)
    if not closed:
        e = np.vstack([o[:1] + (e[0] - o[0]) * .04, e, o[-1:] + (e[-1] - o[-1]) * .04])
    if hek_ == "glas":
        glaswand(p, e, z, h, hekcol, closed=closed)
    elif hek_ == "dicht":
        strook(p, e, [(0, 0), (.05, 0), (.05, h * .72), (-.09, h * .72), (-.09, 0)], "stuc", hekcol, closed, z=z)
        p.pipe([(x, y, z + h) for x, y in pad(e, -.02, closed)], .03, "steel", "#e2e7ea", 7, loop=closed)
        langs(p, pad(e, -.02, closed), 1.2, lambda q: q.cyl((0, 0, h * .7), (0, 0, h), .02, "steel", "#e2e7ea", 6), z, closed)
    elif hek_:
        leuning(p, e, z, h, hekcol, closed)
    return p


def brandtrap(p, x, z0, h, n, col="#2a3036", kant=1, uit=1.35, breed=3.4):
    """An iron fire escape on the front: a landing at every storey with stairs between them, the lowest ladder drawn up."""
    q = Part()
    for k in range(n):
        z = z0 + h * k
        q.box(-breed / 2, breed / 2, .02, uit, z - .05, z, "steel", col, 0)
        for y in np.linspace(.15, uit - .1, 4):
            q.box(-breed / 2, breed / 2, y - .02, y + .02, z - .12, z - .05, "paint", col, 0)
        hek(q, -breed / 2, breed / 2, uit - .03, z, .95, col, .16, sides=uit - .05)
        for u in (-breed / 2 + .1, breed / 2 - .1):
            q.cyl((u, .03, z - .9), (u, uit - .15, z - .1), .025, "paint", col, 6)
        if k < n - 1:
            s = 1 if k % 2 == 0 else -1
            a, b = np.array([-s * (breed / 2 - .45), .72, z]), np.array([s * (breed / 2 - .75), .72, z + h])
            m = 11
            for t in np.linspace(.05, .97, m):
                c = a + (b - a) * t
                q.box(c[0] - .13, c[0] + .13, .42, 1.02, c[2] - .02, c[2] + .02, "steel", col, 0)
            for y in (.42, 1.02):
                q.cyl((a[0], y, a[2]), (b[0], y, b[2]), .035, "paint", col, 6)
                q.cyl((a[0], y, a[2] + .85), (b[0], y, b[2] + .85), .02, "paint", col, 6)
    for u in (-.2, .2):
        q.cyl((breed / 2 - .6 + u, uit + .06, z0 - 1.9), (breed / 2 - .6 + u, uit + .06, z0 + .9), .022, "paint", col, 6)
    q.cyls([(breed / 2 - .8, uit + .06, v) for v in np.arange(z0 - 1.8, z0 + .8, .3)], [(breed / 2 - .4, uit + .06, v) for v in np.arange(z0 - 1.8, z0 + .8, .3)], .016, "paint", col, 5)
    p.put(q, [(x, 0, 0)])
    return p


def looplicht(p, pts, r=.075, cols=("#ffd97a",), groepen=6, eerste=0):
    """Bulbs that run: the alpha of a bulb is its turn in the row (Tools/GevelArt.py, M_GevelLoop)."""
    pts = np.asarray(pts, float)
    for k in range(groepen):
        m = pts[(k - eerste) % groepen::groepen]
        if len(m):
            c = rgb(cols[k % len(cols)])
            c[3] = (k + .5) / groepen
            p.put(Part().ball((0, 0, 0), r, "looplicht", c, 8, 5), m)
    return p


def punten(path, step):
    """Points at even distances along a path in space."""
    q = np.asarray(path, float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    s = np.linspace(0, L[-1], max(2, int(round(L[-1] / step)) + 1))
    return np.column_stack([np.interp(s, L, q[:, k]) for k in range(3)])


def buig(pts, n):
    """A smooth line through points, with exactly n points at even distances."""
    q = np.asarray(curve(pts, 60), float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    t = np.linspace(0, L[-1], n)
    return np.column_stack([np.interp(t, L, q[:, k]) for k in range(3)])


def rijen(b, *l):
    """A row of bays that is the same on the left and on the right of the middle one."""
    return list(l) + [b] + list(l)[::-1]


def rechthoek(x0, x1, y1, y0):
    """An outline from its left, right, front and back."""
    return np.array([(x0, y1), (x1, y1), (x1, y0), (x0, y0)], float)


# ------------------------------------------------------------------ out
def material(slot):
    m = bpy.data.materials.get(slot)
    if m:
        return m
    if slot in ("kamer", "kamerbreed", "kantoor", "ruit"):
        m = bpy.data.materials.new(slot)
        m.use_nodes = True
        nt = m.node_tree
        b = nt.nodes["Principled BSDF"]
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(str(look.TEX / "T_ShipCabin_D.jpg"), check_existing=True)
        uv, v = nt.nodes.new("ShaderNodeUVMap"), nt.nodes.new("ShaderNodeVertexColor")
        v.layer_name = "col"
        # one of the rooms, picked by the alpha of the pane
        k = nt.nodes.new("ShaderNodeMath"); k.operation = "MULTIPLY"; k.inputs[1].default_value = 27.9
        nt.links.new(v.outputs[1], k.inputs[0])
        fl = nt.nodes.new("ShaderNodeMath"); fl.operation = "FLOOR"; nt.links.new(k.outputs[0], fl.inputs[0])
        mx = nt.nodes.new("ShaderNodeMath"); mx.operation = "MODULO"; mx.inputs[1].default_value = 7; nt.links.new(fl.outputs[0], mx.inputs[0])
        dv = nt.nodes.new("ShaderNodeMath"); dv.operation = "DIVIDE"; dv.inputs[1].default_value = 7; nt.links.new(fl.outputs[0], dv.inputs[0])
        fy = nt.nodes.new("ShaderNodeMath"); fy.operation = "FLOOR"; nt.links.new(dv.outputs[0], fy.inputs[0])
        iy = nt.nodes.new("ShaderNodeMath"); iy.operation = "SUBTRACT"; iy.inputs[0].default_value = 7; nt.links.new(fy.outputs[0], iy.inputs[1])
        co = nt.nodes.new("ShaderNodeCombineXYZ"); nt.links.new(mx.outputs[0], co.inputs[0]); nt.links.new(iy.outputs[0], co.inputs[1])
        sc = nt.nodes.new("ShaderNodeVectorMath"); sc.operation = "SCALE"; sc.inputs[3].default_value = .9; nt.links.new(uv.outputs[0], sc.inputs[0])
        ad = nt.nodes.new("ShaderNodeVectorMath"); nt.links.new(sc.outputs[0], ad.inputs[0]); nt.links.new(co.outputs[0], ad.inputs[1])
        s2 = nt.nodes.new("ShaderNodeVectorMath"); s2.operation = "SCALE"; s2.inputs[3].default_value = .125; nt.links.new(ad.outputs[0], s2.inputs[0])
        nt.links.new(s2.outputs[0], t.inputs[0])
        nt.links.new(t.outputs[0], b.inputs["Base Color"])
        nt.links.new(t.outputs[0], b.inputs["Emission Color"])
        b.inputs["Emission Strength"].default_value = .35
        b.inputs["Roughness"].default_value = .04
        return m
    if slot == "stuc" or slot in TEX or slot in ("dakpan", "leisteen"):
        m = bpy.data.materials.new(slot)
        m.use_nodes = True
        nt = m.node_tree
        b = nt.nodes["Principled BSDF"]
        b.inputs["Roughness"].default_value = .85
        v = nt.nodes.new("ShaderNodeVertexColor")
        v.layer_name = "col"
        if slot in ("dakpan", "leisteen"):
            c = nt.nodes.new("ShaderNodeRGB")
            c.outputs[0].default_value = (.42, .13, .06, 1) if slot == "dakpan" else (.07, .085, .11, 1)
            nt.links.new(c.outputs[0], b.inputs["Base Color"])
            return m
        if slot == "stuc":
            nt.links.new(v.outputs[0], b.inputs["Base Color"])
            return m
        naam, span, mean = TEX[slot]
        uv, mp = nt.nodes.new("ShaderNodeUVMap"), nt.nodes.new("ShaderNodeVectorMath")
        mp.operation = "SCALE"
        mp.inputs[3].default_value = 1 / span
        nt.links.new(uv.outputs[0], mp.inputs[0])
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(str(ART / "Tex" / ("T_Gevel%s_D.jpg" % naam)), check_existing=True)
        nt.links.new(mp.outputs[0], t.inputs[0])
        g = nt.nodes.new("ShaderNodeVectorMath")
        g.operation = "DIVIDE"
        g.inputs[1].default_value = [(x / 255.) ** 2.2 for x in mean]
        nt.links.new(t.outputs[0], g.inputs[0])
        x = nt.nodes.new("ShaderNodeVectorMath")
        x.operation = "MULTIPLY"
        nt.links.new(g.outputs[0], x.inputs[0])
        nt.links.new(v.outputs[0], x.inputs[1])
        nt.links.new(x.outputs[0], b.inputs["Base Color"])
        return m
    return gereed.material("lamp" if slot == "looplicht" else "fabric" if slot == "doek" else slot)


def tel(p):
    return p.tris()


def schrijf_vorm(gebouwen):
    """What the game has to know about the buildings: boxes, lamps, spots. Tools/gevel/vorm.py makes the .inl of it."""
    V = ART / "vorm"
    V.mkdir(parents=True, exist_ok=True)
    import blind
    for g in gebouwen:
        (V / (g.naam + ".json")).write_text(json.dumps(dict(blind=blind.blind(g.p), front=g.front, diep=g.diep, dozen=g.dozen, spel=g.spel, volk=g.volk, bekken=g.bekken, lampen=g.lampen, plek={k: list(v) for k, v in g.plek.items()}, top=g.top, bladen=getattr(g, "bladen", []), hallen=getattr(g, "hallen", []), deuren=[[round(float(v), 3) for v in d] for d in g.deuren],
                                                                 vloer=[[[round(float(v), 3) for v in q] for q in o] for o in g.grond] if g.voet and g.grond is not None else []), default=float))


def export(parts, fbx=True, loose=()):
    """Unchanged parts keep their file and are not checked again. Every part has its own lines in Art/Gevel/stats, so that several
    of these can run side by side. Returns the Blender objects."""
    S = ART / "stats"
    S.mkdir(parents=True, exist_ok=True)
    obs, bad = {}, 0
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        if not name.startswith("Flank") and "zonderkant" not in sys.argv:        # pictures on a wall have no behind
            from kant import kant
            p = parts[name] = kant(p, name)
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
        new["bad"] = old.get("bad", 0) if same else shell_check({name: p}, loose)
        new["fbx"] = old.get("fbx") if same else None
        bad += new["bad"]
        print("PART %-18s %8d tris %s %s  %s" % (name, p.tris(), "same" if same else "NEW ", new["box"], " ".join(new["slots"])), flush=True)
        path = ART / ("SM_Gevel%s.fbx" % name)
        if fbx is None or (fbx and not new["bad"] and (new["fbx"] != new["digest"] or not (path.exists() or "alleennieuw" in sys.argv))):
            ob = to_blender(p, "SM_Gevel" + name, material)
            obs[name] = ob
            if fbx:
                bpy.ops.object.select_all(action="DESELECT")
                ob.select_set(True)
                bpy.context.view_layer.objects.active = ob
                bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                         bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
                new["fbx"] = new["digest"]
        file.write_text(json.dumps(new, indent=1, default=float))
    print("BAD %d" % bad, flush=True)
    return obs
