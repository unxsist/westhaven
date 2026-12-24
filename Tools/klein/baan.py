"""The great course through his house, for a toy car of thirty centimetres. Metres of the house: x east, y south, z up from its floor.
  python Tools/klein/baan.py            lays it, checks it against the map and writes Source/Eiland/IslandKleinBaan.inl, tmp/baan.npz (for baanspul.py)
The road is one closed line. Round the corner it is a polygon with round corners; its height hangs on named places. One loop, one jump, one helix."""
import os, sys, math, subprocess
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent; ROOT = HERE.parents[1]; TMP = ROOT / "tmp"
STAP = .05; HALF = .19; PI = math.pi
TURBO, OPEN, SPRONG, LUS, PIANO, MEET = 1, 2, 4, 8, 16, 32
LOOP = dict(x=7.15, y0=11.45, y1=10.93, r=.70)          # he drives west, goes over the top, and comes down one road further to the north
KEY_X, KEY_Y, KEY_W = 9.745, -4.7, .65                  # the row of keys of the grand piano
STEPS = lambda x: 5. * (x + 10.9) / 8.5                 # the stairs in the hall

# x, y, radius of the corner there, {name: height} at the corner; a plain row (x, y, None, name, z) is a place on a straight
WEG = [
    (LOOP["x"], LOOP["y1"], 0, .03), (5.2, 10.93, None, .03),
    (3.5, 10.93, 1.05, .03), (3.5, 8.2, None, .05), (3.5, 7.25, None, .06), (3.5, 6.2, None, .08),
    (3.5, 2.3, 1.15, .42), (0.2, 2.3, None, .86), (-1.6, 2.3, None, 1.25), (-2.45, 2.3, None, 1.42), (-3.75, 2.3, None, 1.34), (-4.8, 2.3, None, 1.17),
    ("helix", -7.4, -.1, 2.4, 1.5, .96, -4.03),
    # South of the glass lift, and with a bend through the gap between two walls: the ball pit fills the middle of the living room.
    (-6.1, -2.5, 1.1, -4.04), (-4.75, -3.21, 1.1, -4.05), (-3.35, -3.19, 1.5, -4.06), (-1.02, -2.72, .8, -4.08), (.30, -3.42, 1.1, -4.12), (2.9, -3.42, 1.15, -4.45),
    (4.5, -.9, 1.1, -4.90), (5.7, -.9, None, -4.45), (6.9, -.9, None, -4.92), (8.1, -.9, None, -4.80),
    (KEY_X, -.9, 1.15, -4.72), (KEY_X, -2.5, None, -4.46), (KEY_X, -3.75, None, -4.225), (KEY_X, -3.96, None, -4.220), (KEY_X, -4.09, None, -4.278), (KEY_X, -5.31, None, -4.278), (KEY_X, -5.44, None, -4.220),
    (KEY_X, -6.0, 1.6, -4.05), (9.2, -7.25, 1.6, -3.90), (9.2, -9.4, None, -3.84), (9.2, -10.6, None, -3.90),
    (9.2, -12.0, .85, -3.91), (8.4, -12.0, None, -3.89), (7.6, -12.0, None, -3.90), (6.3, -12.0, None, -3.90),
    (5.15, -12.0, 1.05, -3.92), (5.15, -14.0, None, -3.96), (5.15, -14.95, .85, -4.03), (4.1, -14.95, None, -4.045), (3.3, -14.95, None, -4.045),
    (2.35, -14.95, .85, -4.00), (2.35, -13.3, None, -3.98), (2.35, -11.6, None, -4.55), (2.35, -10.2, None, -4.93), (2.35, -7.25, None, -4.965),
    (2.35, -4.55, 1.2, -4.965), (.10, -3.33, 1.2, -4.965), (-1.02, -2.72, .8, -4.965), (-3.35, -3.19, 1.5, -4.965), (-4.75, -3.21, 1.1, -4.965), (-6.1, -2.6, 1.1, -4.965),
    (-11.75, -2.6, 1.25, -4.965), (-11.75, 5.3, 1.05, -4.955),
    *[(x, 5.3, None, STEPS(x) - 5. + .22) for x in np.linspace(-10.35, -3.1, 9)], (-2.72, 5.3, None, .085), (-2.0, 5.3, None, .075), (0., 5.3, None, .04),
    (2.3, 5.3, 1.0, .03), (2.3, 7.25, None, .05), (2.3, 9., None, .03), (2.3, 11.3, 1.5, .03), (3.15, 12.7, 1.5, .018), (3.15, 13.4, None, .010), (3.15, 15.2, None, .010), (3.15, 16.8, None, .010),       # under his bed, that is a car: there are fourteen centimetres
    (3.15, 18.4, 1.25, .03), (6.6, 18.4, None, .30), (8.6, 18.4, None, .03), (11.1, 18.4, 1.3, .03), (11.1, 15.6, None, .03), (11.1, LOOP["y0"], 1.2, .03), (LOOP["x"], LOOP["y0"], 0, .03)]


def plan():
    """The line from above, every centimetre, and the length at which each height hangs."""
    pts, hang = [], []; v = []
    for w in WEG:
        if w[0] == "helix":
            _, cx, cy, r, turns, z0, z1 = w; v.append(("helix", cx, cy, r, turns, z0, z1))
        elif w[2] is not None:
            v.append(("v", w[0], w[1], w[2], w[3]))
        else:
            v.append(("h", w[0], w[1], w[3]))
    out, L = [], 0.
    def put(p):
        nonlocal L
        if out:
            L += math.dist(out[-1], p)
        out.append(p)
    def line(a, b):
        d = math.dist(a, b); n = max(1, int(d / .01))
        for i in range(1, n + 1):
            put((a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n))
    corners = [(i, w) for i, w in enumerate(v) if w[0] != "h"]
    cur = None; loose = []
    def places(a, b, La, done):
        """Heights that hang on the straight from a to b."""
        d = math.dist(a, b)
        for q in loose:
            t = ((q[1] - a[0]) * (b[0] - a[0]) + (q[2] - a[1]) * (b[1] - a[1])) / max(1e-9, d * d); hang.append((La + t * d, q[3]))
        loose.clear()
    k = 0
    for w in v:
        if w[0] == "h":
            loose.append(w); continue
        if w[0] == "helix":
            _, cx, cy, r, turns, z0, z1 = w; a = (cx, cy + r); La = L; places(cur, a, La, None); line(cur, a)
            n = int(turns * 2 * PI * r / .01); h0 = L
            for i in range(1, n + 1):
                t = PI / 2 + 2 * PI * turns * i / n; put((cx + r * math.cos(t), cy + r * math.sin(t)))
            hang.append((h0, z0)); hang.append((L, z1)); hang.append((h0 + (L - h0) * .5, (z0 + z1) / 2)); cur = out[-1]; continue
        _, x, y, r, z = w
        i = v.index(w); nxt = next((q for q in v[i + 1:] if q[0] != "h"), None)
        if cur is None:
            put((x, y)); hang.append((0., z)); cur = (x, y); continue
        if nxt is None or r == 0:
            La = L; places(cur, (x, y), La, None); line(cur, (x, y)); hang.append((L, z)); cur = (x, y); continue
        n2 = (nxt[1], nxt[2] + nxt[3]) if nxt[0] == "helix" else (nxt[1], nxt[2]); A = np.array(cur); B = np.array((x, y)); C = np.array(n2)
        u = (B - A) / np.linalg.norm(B - A); w2 = (C - B) / np.linalg.norm(C - B); turn = math.atan2(u[0] * w2[1] - u[1] * w2[0], u @ w2); t = r * math.tan(abs(turn) / 2)
        assert t <= np.linalg.norm(B - A) + 1e-6, ("corner too wide", w, t, np.linalg.norm(B - A)); assert t <= np.linalg.norm(C - B), ("corner too wide", w)
        p, q = B - u * t, B + w2 * t; La = L; places(cur, tuple(p), La, None); line(cur, tuple(p)); a0 = L
        s = math.copysign(1, turn); c = p + r * s * np.array((-u[1], u[0])); n = max(2, int(abs(turn) * r / .01))
        for j in range(1, n + 1):
            f = turn * j / n; d = p - c; put(tuple(c + np.array((d[0] * math.cos(f) - d[1] * math.sin(f), d[0] * math.sin(f) + d[1] * math.cos(f)))))
        hang.append((.5 * (a0 + L), z)); cur = tuple(out[-1])
    return np.array(out), sorted(hang)


def pchip(x, y, q):
    h = np.diff(x); d = np.diff(y) / h; m = np.zeros(len(x))
    for i in range(1, len(x) - 1):
        if d[i - 1] * d[i] > 0:
            a, b = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; m[i] = (a + b) / (a / d[i - 1] + b / d[i])
    i = np.clip(np.searchsorted(x, q) - 1, 0, len(x) - 2); t = (q - x[i]) / h[i]
    return (2 * t**3 - 3 * t**2 + 1) * y[i] + (t**3 - 2 * t**2 + t) * h[i] * m[i] + (-2 * t**3 + 3 * t**2) * y[i + 1] + (t**3 - t**2) * h[i] * m[i + 1]


def smooth(a, w):
    k = np.exp(-.5 * (np.arange(-3 * w, 3 * w + 1) / w) ** 2); k /= k.sum(); return np.convolve(np.pad(a, 3 * w, mode="edge"), k, "valid")


def lay():
    p, hang = plan(); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
    hx, hz = np.array([h[0] for h in hang]), np.array([h[1] for h in hang]); keep = np.concatenate([[True], np.diff(hx) > 1e-6]); z = 5. + pchip(hx[keep], hz[keep], L)
    # Soft bends in height, but the keys stay where they are.
    sz = smooth(z, 12); keys = (np.abs(p[:, 0] - KEY_X) < .02) & (p[:, 1] < -3.6) & (p[:, 1] > -5.8); f = smooth(keys.astype(float), 5); z = sz * (1 - f) + smooth(z, 4) * f
    P = np.column_stack([p, z])
    # The loop closes the ring: from the end of the line back to its beginning.
    r, n = LOOP["r"], 900; a = np.linspace(0, 2 * PI, n + 1)[1:-1]; side = (a - np.sin(a)) / (2 * PI)
    grow = 1 - .10 * np.cos(a)                                                       # a little like an egg
    lus = np.column_stack([LOOP["x"] - r * np.sin(a) * grow, LOOP["y0"] + (LOOP["y1"] - LOOP["y0"]) * side, P[-1, 2] + (P[0, 2] - P[-1, 2]) * a / (2 * PI) + r * (1 - np.cos(a))])
    Q = np.concatenate([P, lus]); inlus = np.concatenate([np.zeros(len(P)), np.ones(len(lus))])
    R = np.concatenate([Q, Q[:1]]); S = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(R, axis=0), axis=1))]); N = int(round(S[-1] / STAP)); s = np.arange(N) * S[-1] / N
    X = np.column_stack([np.interp(s, S, R[:, i]) for i in range(3)]); lusje = np.interp(s, S, np.concatenate([inlus, inlus[:1]])) > .5
    T = np.roll(X, -1, 0) - np.roll(X, 1, 0); T /= np.linalg.norm(T, axis=1)[:, None]
    flat = np.unwrap(np.arctan2(T[:, 1], T[:, 0])); d = (np.roll(T, -1, 0) - np.roll(T, 1, 0)) / (2 * STAP); up0 = np.tile((0., 0., 1.), (N, 1))
    if lusje.any():                                                                  # upside down in the loop
        aa = np.interp(s, S, np.concatenate([np.zeros(len(P)), a, [2 * PI]])); up0[lusje] = np.column_stack([np.sin(aa) * 1., aa * 0, np.cos(aa)])[lusje]
        up0[lusje, 0] = np.sin(aa[lusje])
    right = np.cross(up0, T); right /= np.linalg.norm(right, axis=1)[:, None]; up = np.cross(T, right)
    curve = np.where(lusje, 0., (d * right).sum(1)); ring = lambda q, w: smooth(np.concatenate([q[-60:], q, q[:60]]), w)[60:-60]; curve = ring(curve, 3)
    lean = ring(np.clip(curve * .42, -.36, .36), 7); lean[lusje] = 0
    half = np.full(N, HALF); y, x = X[:, 1], X[:, 0]; keys = (np.abs(x - KEY_X) < .03) & (y < KEY_Y + .92) & (y > KEY_Y - .92); half[(np.abs(x - KEY_X) < .3) & (np.abs(y - KEY_Y) < 1.3)] = .12; half[keys] = .10; half[(x > -4.7) & (x < .5) & (y < -2.3) & (y > -4.) & (X[:, 2] < 1.4)] = .125; half = ring(half, 5); lean[(np.abs(x - KEY_X) < .05) & (np.abs(y - KEY_Y) < 1.)] = 0
    U = up * np.cos(lean)[:, None] + right * np.sin(lean)[:, None]                      # leaning into the bend
    X = X + np.column_stack([lean * 0, lean * 0, half * np.abs(np.sin(lean))])
    kind = np.zeros(N, int); kind[lusje] |= LUS
    kind[(x < -2.62) & (x > -3.78) & (np.abs(y - 2.3) < .05) & (X[:, 2] > 5.9)] |= SPRONG
    kind[keys & (np.abs(y - KEY_Y) < KEY_W + .02)] |= PIANO; kind[keys] |= OPEN
    return dict(x=X, t=T, u=U, half=half, bocht=curve, kind=kind, long=S[-1], n=N)


def near(b, x, y, z, reach=.6):
    d = np.linalg.norm(b["x"] - np.array((x, y, z)), axis=1); i = int(d.argmin()); assert d[i] < reach, (x, y, z, d[i]); return i


def dress(b):
    """Pads that push, sugar, the places without edges, the start."""
    k = b["kind"]; n = b["n"]; ds = b["long"] / n; b["pads"] = []
    def pad(i, long=.35):
        m = int(long / ds); b["pads"].append((i % n, m)); k[(np.arange(m) + i) % n] |= TURBO
    for at in ((8.7, LOOP["y0"], 5.03), (3.5, 6.0, 5.1), (0.6, 2.3, 5.8), (-1.5, 2.3, 6.2), (KEY_X, -2.4, .5), (2.35, -13.0, 1.), (-9.2, -2.6, .04)):
        pad(near(b, *at))
    for x in np.linspace(-10.3, -3.6, 7):
        pad(near(b, x, 5.3, STEPS(x) + .22))
    start = near(b, 9.75, LOOP["y0"], 5.03); b["start"] = start; k[(np.arange(-3, 4) + start) % n] |= MEET
    away = lambda i, back, on: (np.arange(int(-back / ds), int(on / ds)) + i) % n
    k[away(start, .9, .35)] |= OPEN                                                  # here he can drive on and off
    for at in ((3.15, 17.0, 5.03), (7.0, -.9, .1), (2.35, -8.2, .04), (-7.9, -2.6, .04), (2.3, 9.3, 5.03)):
        k[away(near(b, *at), .5, .5)] |= OPEN
    b["sugar"] = []
    def lumps(at, count, step=.42, w=lambda i: 0.):
        i = near(b, *at)
        for j in range(count):
            b["sugar"].append((((i + j * step / ds) % n) * ds, w(j)))
    lumps((3.5, 9.8, 5.03), 3); lumps((-9.8, 0., 5.1), 5, .5, lambda j: .07 * (-1) ** j); lumps((-9.8, 0., 1.8), 5, .5, lambda j: -.07 + .035 * j); lumps((1.0, -3.5, .8), 3, .4)
    lumps((9.2, -8.6, 1.15), 4, .4, lambda j: .06 * math.sin(j * 1.6)); lumps((4.6, -14.95, .96), 4, .38, lambda j: -.06); lumps((2.35, -6., .04), 4, .45, lambda j: .08 * (-1) ** j); lumps((-6.8, -2.6, .04), 4, .5, lambda j: .07 * math.sin(j)); lumps((2.3, 8., 5.05), 3); lumps((4.6, 18.4, 5.1), 5, .5, lambda j: .08 * (-1) ** j); lumps((11.1, 15.5, 5.03), 4, .45, lambda j: -.08 + .05 * j)
    p = np.flatnonzero(k & PIANO); b["piano"] = (p.min() * ds, (p.max() + 1) * ds)


def proof(b):
    """Not too sharp, not too steep, and nowhere over itself without room."""
    X, T = b["x"], b["t"]; n = b["n"]; ds = b["long"] / n; free = (b["kind"] & (LUS | SPRONG)) == 0
    print("long %.1f m, %d points, step %.4f; steepest %.2f, sharpest %.2f 1/m, half %.2f-%.2f" % (b["long"], n, ds, np.abs(T[free, 2]).max(), np.abs(b["bocht"]).max(), b["half"].min(), b["half"].max())); bad = 0
    for i in range(0, n, 2):
        d = X - X[i]; gap = np.abs((np.arange(n) - i + n // 2) % n - n // 2) * ds; m = (gap > 1.2) & (np.hypot(d[:, 0], d[:, 1]) < b["half"] + b["half"][i] + .04) & (np.abs(d[:, 2]) < .24)
        if m.any() and not (b["kind"][i] & LUS):
            j = int(np.flatnonzero(m)[0])
            if not b["kind"][j] & LUS:
                bad += 1; print("  over itself at", X[i].round(2), X[j].round(2))
    return bad


def ask(points):
    """Floor and roof on the baked map of the house, without anything of mine: [(floor, roof, open)]."""
    inl = TMP / os.environ.get("KAART", "kaart_huis.inl"); exe = TMP / ("vraag_" + inl.stem); src = HERE / "vraag.cpp"
    if not exe.exists() or exe.stat().st_mtime < max(src.stat().st_mtime, inl.stat().st_mtime):
        subprocess.run(["g++", "-O2", "-std=c++20", "-I" + str(ROOT / "Source/Eiland"), "-DKAART=\"%s\"" % inl, str(src), "-o", str(exe)], check=True)
    r = subprocess.run([str(exe)], input="\n".join("%.4f %.4f %.4f" % tuple(p) for p in points), capture_output=True, text=True, check=True)
    return np.array([[float(q) for q in l.split()] for l in r.stdout.splitlines()])


def clear(b):
    """The room above the road and beside it, everywhere: .20 m high, over the whole width."""
    X, T, U = b["x"], b["t"], b["u"]; right = np.cross(U, T); q, who = [], []
    for i in range(b["n"]):
        for w in (-1., -.5, 0., .5, 1.):
            q.append(X[i] + right[i] * w * (b["half"][i] + (.015 if b["half"][i] > .12 else -.01)) + U[i] * .05); who.append((i, w))
    a = ask(q); bad = {}
    for (i, w), p, r in zip(who, q, a):
        if b["kind"][i] & PIANO:
            continue
        # in the open, the floor not above the road, the roof far enough
        need = .05 if b["kind"][i] & LUS else .125
        if r[2] < .5 or r[1] - p[2] < need - .05 or r[0] > p[2] - .035:
            bad.setdefault(i, []).append((w, round(p[2] - .05, 3), round(r[0], 3), round(r[1], 3), int(r[2])))
    last = -99
    for i in sorted(bad):
        if i - last > 6:
            print("  in the way at", X[i].round(2), "kind", b["kind"][i], bad[i][:5])
        last = i
    return len(bad)


def write(b):
    n = b["n"]; f = lambda v: "%.4gf" % v if "." in "%.4g" % v or "e" in "%.4g" % v else "%.4g.f" % v
    g = lambda v: ("%.4f" % v).rstrip("0") + "f"
    o = ["// Made by Tools/klein/baan.py. The great course through his house: place, up, half as wide, how sharp it bends (above zero: to the right).",
         "constexpr int BaanN=%d; constexpr double BaanStap=%.9f,BaanStart=%.4f,PianoVan=%.4f,PianoTot=%.4f; constexpr int PianoToetsen=52;" % (n, b["long"] / n, b["start"] * b["long"] / n, *b["piano"]),
         "const float BaanP[BaanN][8]={"]
    for i in range(0, n, 4):
        o.append("".join("{%s}," % ",".join(g(v) for v in (*b["x"][j], *b["u"][j], b["half"][j], b["bocht"][j])) for j in range(i, min(n, i + 4))))
    o.append("};"); o.append("const uint8_t BaanS[BaanN]={"); k = b["kind"]
    for i in range(0, n, 80):
        o.append("".join("%d," % v for v in k[i:i + 80]))
    o.append("};"); o.append("const float BaanSuiker[][2]={%s};" % ",".join("{%s,%s}" % (g(s), g(w)) for s, w in b["sugar"]))
    from plekken import PARKEER, LIJNEN, knopen
    o.append("const float Knoop[][3]={%s};" % ",".join("{%s}" % ",".join(g(v) for v in p) for p in knopen()))
    o.append("const float Parkeer[4][4]={%s};" % ",".join("{%s}" % ",".join(g(v) for v in p) for p in PARKEER))
    for i, (name, kind, speed, p) in enumerate(LIJNEN):
        o.append("const float Lijn%dP[][3]={%s};" % (i, ",".join("{%s}" % ",".join(g(v) for v in q) for q in p)))
    o.append("struct BaanLijn1 { const char* naam; const float (*p)[3]; int n,soort; double snel; };")
    o.append("const BaanLijn1 BaanLijnen[]={%s};" % ",".join('{"%s",Lijn%dP,%d,%d,%s}' % (nm, i, len(p), kind, repr(float(v))) for i, (nm, kind, v, p) in enumerate(LIJNEN)))
    (ROOT / "Source/Eiland/IslandKleinBaan.inl").write_text("\n".join(o) + "\n")


if __name__ == "__main__":
    sys.path.insert(0, str(HERE)); b = lay(); dress(b); bad = proof(b)
    np.savez(TMP / "baan.npz", **{k: np.array(v) for k, v in b.items()})
    if "plan" not in sys.argv:
        bad += clear(b)
    write(b); print("sugar", len(b["sugar"]), "keys %.2f-%.2f" % b["piano"], "start %.2f" % (b["start"] * b["long"] / b["n"]), "BAD" if bad else "GOOD", bad)
