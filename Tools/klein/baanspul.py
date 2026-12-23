"""The great course, drawn: ten pieces of road with all that carries it, the gate at the start, the lamps, the sugar, and the three toys that race with him.
Metres of the house; the pieces lie where they lie (their middle is the middle of the house). spul.py takes the models from here."""
import math, sys
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "house"))
from kit import Mesh, lin, shade, mix, rot, spline, circle, rounded
import baan
from baan import TURBO, OPEN, SPRONG, LUS, PIANO, MEET
TAU = math.tau
RED, BLUE, YELLOW, GREEN, ORANGE, PURPLE, WHITE, INK = "#e8402c", "#2b7de0", "#ffc629", "#3fae4a", "#ff7a1a", "#8a4fd0", "#ffffff", "#22252b"
BRICKS = [RED, BLUE, YELLOW, GREEN, ORANGE, "#19b5c4", "#ff6fa8"]
STUKKEN = ["Slaapkamer", "Overloop", "Lichter", "Woonkamer", "Piano", "Tafel", "Keuken", "Hal", "Trap", "Terug", "Lus"]
_b = None


def course():
    global _b
    if _b is None:
        _b = baan.lay(); baan.dress(_b); b = _b; n = b["n"]; X = b["x"]; at = lambda *p: baan.near(b, *p)
        cuts = [0, at(3.5, 7.25, 5.06), at(-3.75, 2.3, 6.3), at(-3.5, -3.19, .94), at(baan.KEY_X, -2.1, .4), at(9.2, -7.3, 1.1), at(5.15, -13.4, 1.05), at(2.35, -7.3, .05), at(-10.8, 5.3, .15), at(0., 5.3, 5.05), int(np.flatnonzero(b["kind"] & LUS)[0]), n]
        # the living room part from the opening to the keys; the return through the living room and the hall is one piece
        b["cuts"] = cuts; b["right"] = np.cross(b["u"], b["t"])
    return _b


def rainbow(h, s=.82, v=1.):
    i = (h % 1.) * 6; f = i - int(i); p, q, t = v * (1 - s), v * (1 - s * f), v * (1 - s * (1 - f)); r = [(v, t, p), (q, v, p), (p, v, t), (p, q, v), (t, p, v), (v, p, q)][int(i) % 6]
    return np.array([c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in r])


def colours(k, i):
    """Colour of the road, of its edge, and whether the edge glows, for piece k at point i."""
    b = course(); s = i * b["long"] / b["n"]
    if k == 2: return rainbow(s / 9.), rainbow(s / 9. + .5, .7), True
    if k == 8: return rainbow(s / 5.), lin(WHITE), True
    if k == 10: return lin("#2b7de0"), lin(YELLOW), True
    road, edge = {0: (ORANGE, BLUE), 1: ("#19b5c4", ORANGE), 3: (RED, YELLOW), 4: ("#ff6fa8", WHITE), 5: ("#ffd54a", RED), 6: ("#7ccf6b", "#ff6fa8"), 7: (BLUE, ORANGE), 9: (ORANGE, BLUE)}[k]
    return lin(road), lin(edge), False


def strip(k, mat, P, N, C):
    P = np.asarray(P, float); r, c = P.shape[:2]; k.grid(P, np.broadcast_to(np.asarray(N, float), P.shape), P[..., :2], mat, np.broadcast_to(np.asarray(C, float), P.shape))


def road(k, piece, rows):
    """The plate and its edges over the points `rows` (a run without a gap)."""
    b = course(); n = b["n"]; idx = np.array(rows) % n; X, U, R, H = b["x"][idx], b["u"][idx], b["right"][idx], b["half"][idx][:, None]; T = b["t"][idx]
    top = np.array([colours(piece, i)[0] for i in idx]); edge = np.array([colours(piece, i)[1] for i in idx]); glows = colours(piece, idx[0])[2]
    at = lambda w, h: X + R * w + U * h; two = lambda a, c: np.stack([a, c], 1); col = lambda c: np.stack([c, c], 1); nor = lambda v: np.stack([v, v], 1)
    # a hair of shade along the sides makes the plate look hollow
    lanes = [(-1., .86), (-.45, 1.0), (.45, 1.0), (1., .86)]; strip(k, "Gloss", np.stack([at(H * w, 0.) for w, _ in lanes], 1), np.stack([U] * 4, 1), np.stack([top * f for _, f in lanes], 1))
    strip(k, "Satin", two(at(-H, -.012), at(H, -.012)), nor(-U), col(top * .35))
    open_ = (b["kind"][idx] & OPEN) > 0
    for s in (-1, 1):
        runs = []; run = []
        for j in range(len(idx)):
            if open_[j]:
                if len(run) > 1: runs.append((run, False))
                run = []
            else: run.append(j)
        if len(run) > 1: runs.append((run, False))
        for run, _ in runs:
            j = np.array(run); c = edge[j]; e = lambda w, h: X[j] + R[j] * (H[j] + w) * s + U[j] * h; mat = "Neon" if glows else "Gloss"
            c2 = c.copy()
            if not glows:                                    # red and white blocks where it bends
                bend = np.abs(b["bocht"][idx[j]]) > .5; stripe = ((idx[j] // 2) % 2 == 0); c2[bend & stripe] = lin(WHITE); c2[bend & ~stripe] = lin(RED)
            strip(k, "Gloss", two(e(0, 0.), e(0, .023)), nor(-R[j] * s), col(c2 * .8)); strip(k, mat, two(e(0, .023), e(.012, .023)), nor(U[j]), col(c2)); strip(k, "Gloss", two(e(.012, .023), e(.012, -.012)), nor(R[j] * s), col(c * .7)); strip(k, "Gloss", two(e(.012, -.012), e(0, -.012)), nor(-U[j]), col(c * .4))
        if open_.any():                                     # no edge: a soft bevel down to the floor
            j = np.flatnonzero(open_); cut = np.flatnonzero(np.diff(j) > 1) + 1
            for q in np.split(j, cut):
                if len(q) > 1: e = lambda w, h: X[q] + R[q] * (H[q] + w) * s + U[q] * h; strip(k, "Gloss", two(e(0, 0.), e(.03, -.014)), nor(U[q] * .9 + R[q] * s * .4), col(top[q] * .8))
    # dashes along the middle
    for j in range(0, len(idx) - 3, 5):
        if b["kind"][idx[j]] & TURBO: continue
        q = np.arange(j, j + 3); strip(k, "Satin", two(X[q] - R[q] * .006 + U[q] * .0009, X[q] + R[q] * .006 + U[q] * .0009), nor(U[q]), lin("#fff6dc"))
    for e, d in ((0, -1), (-1, 1)):                          # both ends shut
        c = top[e]; k._push("Satin", [at(-H, 0.)[e], at(H, 0.)[e], at(H, -.012)[e], at(-H, -.012)[e]], np.broadcast_to(T[e] * d, (4, 3)), np.zeros((4, 2)), c * .6, [(0, 1, 2, 3)], None)
    # clips under the seams
    for j in range(10, len(idx) - 4, 20):
        q = np.arange(j - 1, j + 2); strip(k, "Satin", two(X[q] - R[q] * (H[q] + .016) - U[q] * .016, X[q] + R[q] * (H[q] + .016) - U[q] * .016), nor(-U[q]), lin(INK))
        for s in (-1, 1): strip(k, "Satin", two(X[q] + R[q] * s * (H[q] + .0165) - U[q] * .016, X[q] + R[q] * s * (H[q] + .0165) + U[q] * .012), nor(R[q] * s), lin(INK))


def pads(k, piece, a, z):
    """Arrows of light that push."""
    b = course(); n = b["n"]
    for i, m in b["pads"]:
        if not a <= i < z: continue
        j = (np.arange(m + 1) + i) % n; X, U, R, H = b["x"][j], b["u"][j], b["right"][j], b["half"][j] * .72; ds = b["long"] / n; T = b["t"][j]
        strip(k, "Satin", np.stack([X - R * (H * 1.1)[:, None] + U * .0012, X + R * (H * 1.1)[:, None] + U * .0012], 1), np.stack([U, U], 1), lin("#123a5c"))
        for a0 in np.arange(.0, m * ds - .13, .085):
            f = lambda along, side: (X[min(m, int((a0 + along) / ds))] + T[min(m, int((a0 + along) / ds))] * ((a0 + along) - min(m, int((a0 + along) / ds)) * ds) + R[0] * 0 + R[min(m, int((a0 + along) / ds))] * side + U[min(m, int((a0 + along) / ds))] * .0024)
            h = float(H[0])
            for s in (-1, 1): k._push("Neon", [f(.070, 0.), f(.110, 0.), f(.040, s * h), f(.000, s * h)], np.broadcast_to(U[0], (4, 3)), np.zeros((4, 2)), lin("#38f0ff"), [(0, 1, 2, 3)], None)


def bricks(k, x, y, z0, z1, yaw, i, r=.052):
    """A tower of toy bricks from z0 up to z1."""
    h = .048; m = max(1, int(round((z1 - z0) / h))); h = (z1 - z0) / m
    with k.at(x, y, z0, yaw):
        for j in range(m):
            c = BRICKS[(i * 3 + j * 2 + (j // 3)) % len(BRICKS)]; w = r * (1. if (i + j) % 3 else 1.28); k.cbox(0, 0, (j + .5) * h, w * 2, r * 2, h * .985, "Gloss", c, .004)
        for sx in (-1, 1):
            for sy in (-1, 1): k.cyl(sx * r * .5, sy * r * .5, m * h - .002, m * h + .006, r * .28, "Gloss", BRICKS[(i * 3 + (m - 1) * 2 + ((m - 1) // 3)) % len(BRICKS)], 14, b=.001)


def carry(k, piece, a, z, floors):
    """What holds the road up: bricks from the floor, or threads from above where the floor is far away."""
    b = course(); n = b["n"]; ds = b["long"] / n; last = a - 12
    for i in range(a + 4, z - 3, 2):
        if i - last < 18 or b["kind"][i] & (PIANO | SPRONG): continue
        x, u, r, h = b["x"][i], b["u"][i], b["right"][i], b["half"][i]; yaw = math.atan2(b["t"][i][1], b["t"][i][0])
        if b["kind"][i] & LUS: continue
        fl, roof = floors[i]
        if fl is None: continue
        drop = x[2] - .014 - fl
        if drop < .035: last = i; continue
        # Another road below it: then it stands with its legs on both sides of that one, a bar across.
        kruist = lambda q: any(abs((j - i + n // 2) % n - n // 2) * ds > 2. and fl - .1 < b["x"][j][2] < x[2] - .1 and math.hypot(b["x"][j][0] - q[0], b["x"][j][1] - q[1]) < b["half"][j] + .075 for j in range(0, n, 2))
        if drop < 2.3 and any(kruist(x + r * w * h) for w in (-.6, 0., .6)):
            legs = []
            for s in (-1, 1):
                for uit in (.10, .14, .19, .25, .32):
                    q = x + r * s * (h + uit); g = baan.ask([(q[0] + dx, q[1] + dy, x[2] - .03) for dx in (-.045, .045) for dy in (-.045, .045)])
                    if (g[:, 2] > .5).all() and np.ptp(g[:, 0]) < .012 and not kruist(q): legs.append((q, float(g[:, 0].max()))); break
            if len(legs) == 2:
                for m, (q, f0) in enumerate(legs): bricks(k, q[0], q[1], f0, x[2] - .040, yaw, i + m, .036)
                k.rod((legs[0][0][0], legs[0][0][1], x[2] - .028), (legs[1][0][0], legs[1][0][1], x[2] - .028), .012, "Satin", BRICKS[(i // 18) % 7], 6)
                last = i
            continue
        if drop < 2.3:
            tilt = abs(b["right"][i][2]) * h
            if drop > .16:
                s = 1 if (i // 18) % 2 else -1; bricks(k, x[0], x[1], fl, x[2] - .016, yaw, i, .052 if drop < .8 else .062); last = i
            else:
                for s in (-1, 1): q = x + r * s * h * .62; bricks(k, q[0], q[1], fl, max(fl + .012, q[2] - .016), yaw, i + s, .034)
                last = i
        else:                                                # a thread at each side, up to the turn above or to the ceiling, with a button where it holds
            for s in (-1, 1):
                q = x + r * s * (h + .018); above = [j for j in range(0, n, 1) if abs(j - i) * ds > 4. and math.hypot(b["x"][j][0] - q[0], b["x"][j][1] - q[1]) < .24 and q[2] + .5 < b["x"][j][2] < q[2] + 4.5]
                top = min([b["x"][j][2] for j in above], default=None); top = (top - .02) if top else min(roof, q[2] + 5.2)
                k.tube([(q[0], q[1], q[2] - .02), (q[0], q[1], top)], .0028, "Satin", BRICKS[(i // 18) % 7], 6); k.ball(q[0], q[1], q[2] - .024, .016, .016, .012, "Gloss", BRICKS[(i // 18 + 2) % 7], 14, 8)
            last = i


def lus(k, a, z):
    """The loop stands between two arches of pencils."""
    b = course(); L = baan.LOOP; x, y, r = L["x"], .5 * (L["y0"] + L["y1"]), L["r"]; top = b["x"][a:z, 2].max(); fl = 5.0
    for s, c in ((-1, RED), (1, GREEN)):
        yy = y + s * .56
        for q in (-1, 1):
            foot, tip = (x + q * .74, yy, fl), (x + q * .06, yy, top + .10); d = np.subtract(tip, foot); p = np.add(foot, d * .9); k.rod(foot, tuple(p), .020, "Satin", c if q > 0 else YELLOW, 6); k.rod(tuple(p), tuple(np.add(foot, d * .985)), .020, "Wood", "#e6c08c", 6, r1=.006); k.rod(tuple(np.add(foot, d * .985)), tip, .006, "Plain", INK, 6, r1=.001)
        k.tube([(x - .10, yy, top + .02), (x + .10, yy, top + .02)], .012, "Fabric", WHITE, 8)
        i = a + (z - a) // 2; k.tube([(x, yy, top + .02), (x, yy - s * .30, top + .012)], .006, "Satin", WHITE, 8)
    j = a + (z - a) // 2; k.ball(x, y, top + .16, .055, mat="Neon", col=YELLOW, n=20, m=12)
    for i in range(5):                                       # a star on top
        w = i * TAU / 5; k.ball(x + .0, y + .075 * math.sin(w), top + .16 + .075 * math.cos(w), .026, mat="Neon", col=YELLOW, n=12, m=8)


def floors():
    """Under every point the floor of the house, or None where nothing may stand."""
    b = course(); n = b["n"]; q = []
    for i in range(n):
        x, r, h = b["x"][i], b["right"][i], b["half"][i]
        for w in (0., -.6, .6): p = x + r * w * h; q.append((p[0], p[1], p[2] - .03))
    a = baan.ask(q).reshape(n, 3, 3); out = []
    for i in range(n):
        f = a[i]; out.append((None, 99.) if (f[:, 2] < .5).any() or np.ptp(f[:, 0]) > .012 else (float(max(f[:, 0])) if f[0, 0] > -8 else None, float(f[:, 1].min())))
    # above it, for the threads
    up = baan.ask([(*(b["x"][i][:2]), b["x"][i][2] + .1) for i in range(n)]); return [(f, float(u[1])) for (f, _), u in zip(out, up)]


_f = None
def piece(k_):
    def make():
        global _f
        b = course(); n = b["n"]; a, z = b["cuts"][k_], b["cuts"][k_ + 1]; k = Mesh("KleinBaan" + STUKKEN[k_])
        if _f is None: _f = floors()
        run = []
        for i in range(a, z + 1):
            if b["kind"][i % n] & (SPRONG | PIANO):
                if len(run) > 1: road(k, k_, run)
                run = []
            else: run.append(i)
        if len(run) > 1: road(k, k_, run)
        pads(k, k_, a, z); carry(k, k_, a, z, _f)
        if k_ == 10: lus(k, a, z)
        # striped lips at the jump
        for i in range(a, z):
            if (b["kind"][i] & SPRONG > 0) != (b["kind"][(i + 1) % n] & SPRONG > 0):
                x, r, u, h, t = b["x"][i], b["right"][i], b["u"][i], b["half"][i], b["t"][i]; yaw = math.atan2(t[1], t[0])
                for j in range(8): w = (j - 3.5) / 4 * h; p = x + r * w - u * .004; k.cbox(p[0], p[1], p[2], .03, h / 4 * .98, .022, "Neon", YELLOW if j % 2 else INK, .002, yaw=yaw)
        return k
    return make


def poort():
    """The gate at the start: two pencils, a ruler across, flags, and three dark holes for the lamps. Local: x the way he drives, y to the right."""
    k = Mesh("KleinPoort"); H = .58
    for s, c in ((-1, BLUE), (1, RED)):
        k.rod((0, s * .27, 0), (0, s * .27, H + .10), .021, "Satin", c, 6); k.rod((0, s * .27, H + .10), (0, s * .27, H + .15), .021, "Wood", "#e6c08c", 6, r1=.007); k.rod((0, s * .27, H + .15), (0, s * .27, H + .175), .007, "Plain", c, 6, r1=.001)
        k.cyl(0, s * .27, 0, .03, .05, "Rock", "#8f6a45", 20)
        for j in range(6): k.tube([(.018 * math.cos(q), s * .27 + .024 * math.sin(q) * 1., .035 + j * .006) for q in np.linspace(0, TAU, 13)[:-1]], .0034, "Fabric", YELLOW, 6, closed=True) if j < 3 else None
    k.box(-.006, .006, -.34, .34, H - .09, H - .005, "Wood", "#f0cf7a", .002)                           # the ruler
    for i in range(-33, 34):
        l = .024 if i % 10 == 0 else .016 if i % 5 == 0 else .010
        for sx in (-1, 1): k.box(sx * .0062 - .0002, sx * .0062 + .0002, i * .01 - .0006, i * .01 + .0006, H - .005 - l, H - .006, "Plain", INK, 0)
    k.box(-.034, -.006, -.115, .115, H - .082, H - .014, "Satin", INK, .008)                               # the box of the lamps; he comes from -x
    for j in (-1, 0, 1): k.tube([(-.036, j * .070 + .026 * math.cos(q), H - .048 + .026 * math.sin(q)) for q in np.linspace(0, TAU, 25)[:-1]], .0032, "Chrome", WHITE, 8, closed=True); k.lathe([(0, 0), (.0225, 0)], "Plain", "#0c0d0f", 20) if False else None
    for i in range(12):                                                                                   # a string of flags over it
        y = -.25 + i * .5 / 11; z = H + .085 - .05 * (1 - (y / .25) ** 2); c = lin(BRICKS[i % 7]); w = .018; a = [(0, y - w, z), (0, y + w, z), (0, y, z - .042)]
        for sx in (-1, 1): k._push("Fabric", [(sx * .0006, p[1], p[2]) for p in a], np.broadcast_to((sx, 0, 0), (3, 3)), np.zeros((3, 2)), c, None, [(0, 1, 2)])
    k.tube([(0, y, H + .085 - .05 * (1 - (y / .25) ** 2)) for y in np.linspace(-.27, .27, 15)], .0016, "Satin", WHITE, 6)
    # a chequered line on the road
    for i in range(3):
        for j in range(12): k.cbox((i - 1) * .032, (j - 5.5) * .0316, .0225, .032, .0316, .0008, "Satin", WHITE if (i + j) % 2 else INK, 0)
    return k


def lamp(name, col):
    def make():
        k = Mesh(name); k.lathe([(0, .012), (.010, .010), (.018, .005), (.0225, 0)], "Neon", col, 24); return k      # looks along +z; turned by whoever hangs it
    return make


def suiker():
    k = Mesh("KleinSuiker"); s = .042; k.cbox(0, 0, 0, s, s, s, "Satin", "#fffdf6", .006); r = np.random.default_rng(5)
    for i in range(46):
        a = int(r.integers(3)); p = r.uniform(-.42, .42, 3) * s; p[a] = (s / 2) * (1 if r.random() < .5 else -1); k.ball(*p, .0016 + .0012 * r.random(), mat="Chrome" if i % 6 == 0 else "Gloss", col=WHITE, n=6, m=4)
    return k


def toets():
    k = Mesh("KleinToets"); k.box(-.083, .083, -.0108, .0108, 0, .0012, "Neon", "#ffd84a", .0004); return k


def beer():
    """A bear at the wheel; the same place as the boy in his car: the seat at the origin, x ahead."""
    k = Mesh("KleinBeer"); c, m = "#b0713a", "#f0d3a4"
    k.ball(-.004, 0, .020, .020, .023, .026, "Plush", c, 24, 16); k.ball(.010, 0, .018, .010, .016, .018, "Plush", m, 18, 12); k.ball(0, 0, .058, .024, .026, .023, "Plush", c, 26, 18); k.ball(.020, 0, .052, .012, .014, .010, "Plush", m, 18, 12); k.ball(.032, 0, .056, .004, .006, .004, "Gloss", INK, 12, 8)
    for s in (-1, 1):
        k.ball(-.004, s * .021, .078, .007, .011, .011, "Plush", c, 16, 10); k.ball(.002, s * .021, .078, .004, .007, .007, "Plush", m, 12, 8); k.ball(.0215, s * .010, .064, .0032, .0034, .0044, "Gloss", INK, 12, 8); k.tube([(.002, s * .021, .034), (.018, s * .026, .026), (.034, s * .012, .026)], .0085, "Plush", c, 12, smooth=4)
    k.tube([(.036 + .006 * math.cos(a) * .4, .016 * math.sin(a), .026 + .016 * math.cos(a)) for a in np.linspace(0, TAU, 19)[:-1]], .0024, "Satin", INK, 8, closed=True)
    k.tube([(.018 * math.cos(a), .019 * math.sin(a), .040) for a in np.linspace(0, TAU, 21)[:-1]], .0052, "Fabric", RED, 8, closed=True); return k


def eend():
    k = Mesh("KleinEend"); c = "#ffd21f"
    k.ball(-.004, 0, .020, .026, .023, .024, "Gloss", c, 26, 16); k.ball(.004, 0, .058, .023, .022, .022, "Gloss", c, 26, 18); k.ball(.028, 0, .054, .013, .012, .0045, "Gloss", ORANGE, 18, 10); k.ball(.026, 0, .049, .010, .010, .003, "Gloss", "#e8611a", 16, 8); k.ball(-.034, 0, .034, .012, .010, .008, "Gloss", c, 14, 10, pitch=.5)
    for s in (-1, 1): k.ball(.020, s * .010, .066, .004, .0044, .0058, "Gloss", INK, 12, 8); k.ball(.0225, s * .0105, .068, .0014, mat="Gloss", col=WHITE, n=8, m=6); k.ball(-.002, s * .024, .024, .018, .006, .012, "Gloss", "#f5bd10", 16, 10)
    # a racing helmet, half over its head
    k.lathe([(.0245, -.002), (.0250, .004), (.0215, .015), (.013, .0225), (0, .0245)], "Gloss", BLUE, 26, z=.063, x=-.001); k.tube([(.0245 * math.cos(a), .0245 * math.sin(a), .062) for a in np.linspace(0, TAU, 25)[:-1]], .0022, "Gloss", WHITE, 8, closed=True); return k


def robot():
    k = Mesh("KleinRobot"); c, d = "#8fd0c8", "#3b6f78"
    k.cbox(-.004, 0, .022, .034, .040, .036, "Satin", c, .005); k.cbox(.014, 0, .024, .004, .022, .016, "Neon", "#ffd84a", .001); k.cyl(-.002, 0, .040, .047, .009, "Metal", "#c9ced1", 14, b=.001); k.cbox(0, 0, .064, .036, .044, .034, "Satin", c, .006); k.cbox(.0175, 0, .065, .004, .036, .018, "Gloss", INK, .002)
    for s in (-1, 1):
        k.ball(.0195, s * .009, .066, .0032, .0052, .0058, "Neon", "#7df0ff", 14, 8); k.cyl(0, 0, 0, .001, .001, "Metal", WHITE, 6) if False else None; k.ball(0, s * .025, .064, .008, .0045, .008, "Metal", "#c9ced1", 14, 10); k.tube([(.0, s * .023, .032), (.018, s * .026, .026), (.034, s * .012, .026)], .0055, "Satin", d, 10, smooth=4)
    k.tube([(0, 0, .080), (0, 0, .096)], .0014, "Metal", "#c9ced1", 8); k.ball(0, 0, .099, .0052, mat="Neon", col=RED, n=14, m=8)
    k.tube([(.036 + .006 * math.cos(a) * .4, .016 * math.sin(a), .026 + .016 * math.cos(a)) for a in np.linspace(0, TAU, 19)[:-1]], .0024, "Satin", INK, 8, closed=True); return k


ALL = {"Baan" + n: piece(i) for i, n in enumerate(STUKKEN)}
ALL.update(Poort=poort, LampRood=lamp("KleinLampRood", "#ff3b22"), LampGroen=lamp("KleinLampGroen", "#38ff5a"), Suiker=suiker, Toets=toets, Beer=beer, Eend=eend, Robot=robot)


def poort_plek():
    """Where the gate stands: (x, y, z, yaw), a little ahead of the place where he waits."""
    b = course(); i = (b["start"] + int(.95 / (b["long"] / b["n"]))) % b["n"]; x, t = b["x"][i], b["t"][i]; return (float(x[0]), float(x[1]), float(x[2]) - .022, math.atan2(t[1], t[0]))
