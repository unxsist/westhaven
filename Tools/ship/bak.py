"""The window on the sea: the corner of the terminal where he arrives is one great aquarium, 13 metres along the quay and 25 along the north side. A wall of deep blue at the back with
rays of light and, far away, whales and weed; sand with ripples of light, rocks, the silver ceiling of the water. The fishes, the turtle, the crab and the coral are the game's
(IslandBak.cpp says where they swim, IslandBakShow.cpp draws them). u runs along the window from the hall round the corner to the east, w from the back wall (0) to the glass (5)."""
import math
import sys
from pathlib import Path
import numpy as np
import layout as L
import mural
from kit import *

Z, TAU = L.ZQ, 2 * math.pi
X0, X1, Y0, Y1 = L.TERMINAL
WALLX, WALLY, ROUND, SOUTH, EAST, LEG, BEND, DEEP = 56.0, -37.0, 1.6, -28.5, 75.9, 6.9, 6.0, 5.0              # the same as in IslandBak.h
LONG = LEG + BEND + EAST - WALLX - ROUND
TOP = 8.78                                               # the ceiling of water; the band with the name hides its edge
W = "#f4f7f8"
ROCKS = [(2.0, .9, 1.0, 1.25), (5.9, .7, .8, .75), (9.9, .5, 1.25, 2.5), (15.6, .8, 1.15, 1.35), (19.6, 1.3, .8, .75), (24.4, .7, 1.45, 2.0), (28.9, 1.0, 1.1, 1.0)]      # u, w, how wide, how high: also in IslandBak.h


def at(u, w):
    u, w = np.broadcast_arrays(np.asarray(u, float), np.asarray(w, float))
    a = np.clip((u - LEG) / BEND, 0, 1) * PI / 2
    x = np.where(u < LEG, WALLX - w, np.where(u < LEG + BEND, WALLX + ROUND - (ROUND + w) * np.cos(a), WALLX + ROUND + u - LEG - BEND))
    y = np.where(u < LEG, SOUTH - u, np.where(u < LEG + BEND, WALLY + ROUND - (ROUND + w) * np.sin(a), WALLY - w))
    return x, y


def soft(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(u, v, seed):
    """Smooth noise 0..1 on two arrays."""
    rng = np.random.default_rng(seed)
    g = rng.random((64, 64))
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)
    a, b = u - i, v - j
    a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
    q = lambda k, l: g[k % 64, l % 64]
    return (q(i, j) * (1 - a) + q(i + 1, j) * a) * (1 - b) + (q(i, j + 1) * (1 - a) + q(i + 1, j + 1) * a) * b


def ripples(u, v, s=1.):
    """The net of light on the floor of clear water, 0..1."""
    a = noise(u * .9 * s + 1.7 * noise(u * .7 * s, v * .7 * s, 3), v * .9 * s + 1.7 * noise(u * .7 * s + 9, v * .7 * s, 4), 5)
    b = noise(u * 1.5 * s + 7, v * 1.5 * s + 1.2 * noise(u * s, v * s, 6), 7)
    return np.clip(1 - np.abs(a - .5) * 7, 0, 1) ** 1.5 * .8 + np.clip(1 - np.abs(b - .5) * 8, 0, 1) ** 1.5 * .5


def painted(t, P, C, flip):
    """A sheet of points with a colour per point."""
    a, b = P.shape[:2]
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij")
    i, j = i.ravel(), j.ravel()
    q = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    if flip:
        T = T[:, ::-1]
    V, C = P.reshape(-1, 3), C.reshape(-1, 3)
    t.add("bak", V, T, vertex_normals(V, T)[T], None, np.concatenate([C, np.ones((len(C), 1))], 1)[T])


def lin(c):
    return rgb(c)[:3]


def blur(m, n):
    k = np.ones(n) / n
    m = np.apply_along_axis(lambda r: np.convolve(np.pad(r, n // 2, mode="edge"), k, "valid")[:len(r)], 0, m)
    return np.apply_along_axis(lambda r: np.convolve(np.pad(r, n // 2, mode="edge"), k, "valid")[:len(r)], 1, m)


def inside(px, py, q):
    """Points in a loop, without another library: crossing number."""
    c = np.zeros(px.shape, bool)
    x, y = q[:, 0], q[:, 1]
    for a, b, d, e in zip(x, y, np.roll(x, 1), np.roll(y, 1)):
        if b == e:
            continue
        hit = ((b > py) != (e > py)) & (px < (d - a) * (py - b) / (e - b) + a)
        c ^= hit
    return c


def wall(t):
    n, m = 380, 74
    u = np.linspace(0, LONG, n)
    z = np.linspace(Z + .1, TOP, m)
    Uu, Zz = np.meshgrid(u, z, indexing="ij")
    h = (Zz - Z) / (TOP - Z)
    deep, mid, light = lin("#0a2f72"), lin("#1273bd"), lin("#59d3ee")
    k1, k2 = soft(0, .55, h)[..., None], soft(.5, 1.02, h)[..., None]
    C = (deep * (1 - k1) + mid * k1) * (1 - k2) + light * k2
    # rays of the sun, leaning, wider below
    ray = np.zeros_like(Uu)
    rng = np.random.default_rng(12)
    for c in np.arange(-2, LONG + 6, 1.55):
        c, wd, s = c + rng.uniform(-.6, .6), rng.uniform(.16, .5), rng.uniform(.4, 1.)
        mid_ = c - (TOP - Zz) * .42
        ray += s * np.exp(-((Uu - mid_) / (wd * (1 + (TOP - Zz) * .16))) ** 2)
    C = C + (light * .55)[None, None] * (np.clip(ray, 0, 1.6) * soft(.12, 1., h) ** 1.3)[..., None]
    # far away: a whale with her calf, a school, a sunken arch, weed. Only a shade darker than the water, soft at the edges
    far = np.zeros_like(Uu)

    def put(shapes, cu, cz, size, turn=0., flip=False, only=1):
        nonlocal far
        for q, _, _ in mural.place(shapes, cu, cz, size, turn, flip)[:only]:
            q = np.asarray(q)
            a = (Uu > q[:, 0].min() - .2) & (Uu < q[:, 0].max() + .2) & (Zz > q[:, 1].min() - .2) & (Zz < q[:, 1].max() + .2)
            if a.any():
                far = np.where(a & inside(Uu, Zz, q), 1., far)
    put(mural.whale(), 21.0, 6.55, .62, .10, True, 3)
    put(mural.whale(), 25.6, 5.75, .27, .02, True, 3)
    put(mural.turtle(), 4.2, 6.6, .24, .2, False, 6)
    for i in range(26):
        a = i * 2.4
        put(mural.fish("#ffffff", "#ffffff", "#ffffff"), 13.6 + 1.5 * math.cos(a) * (.4 + .6 * (i % 5) / 4), 6.7 + .75 * math.sin(a) * (.4 + .6 * (i % 7) / 6), .085, 0, False, 2)
    reef = Z + .9 + 1.5 * noise(u * .28, u * 0 + 3.3, 21) ** 1.6 + .30 * noise(u * 1.4, u * 0 + 8.1, 22)
    low = soft(-.10, .10, reef[:, None] - Zz)
    for c, hh, wd in ((1.0, 3.4, .16), (1.5, 2.6, .13), (7.6, 4.1, .17), (8.1, 3.2, .14), (8.7, 2.5, .12), (17.4, 3.3, .15), (18.0, 4.0, .17), (27.0, 3.9, .17), (27.6, 3.1, .14), (30.2, 3.6, .16)):       # weed: tall ribbons that wave
        x = c + .20 * np.sin((Zz - Z) * 1.7 + c * 3)
        far = np.maximum(far, soft(0, .05, wd * (.55 + .45 * np.sin((Zz - Z) * 5 + c)) * soft(0, .5, Z + hh - Zz) - np.abs(Uu - x)))
    far = blur(np.clip(far, 0, 1), 3)
    C = C * (1 - .46 * far[..., None]) + deep * .10 * far[..., None]
    C = C * (1 - .55 * low[..., None]) + lin("#0b3c7c") * .35 * low[..., None]
    # the reef far away has a few soft colours of its own
    spots = soft(.62, .80, noise(Uu * 1.9, Zz * 1.9, 31)) * low * soft(Z + .2, Z + 1.2, Zz)
    tone = noise(Uu * .5, Zz * .5, 32)[..., None]
    C = C + spots[..., None] * (lin("#a03a8c") * tone + lin("#d8743a") * (1 - tone)) * .45
    x, y = at(Uu, np.zeros_like(Uu))
    painted(t, np.stack([x, y, Zz], -1), np.clip(C, 0, 1), False)


def floor_z(u, w):
    """The sand: it lies higher at the back, with ridges and heaps round the rocks."""
    z = .16 + .55 * (1 - soft(.0, 4.6, w)) + .10 * noise(np.asarray(u) * .8, np.asarray(w) * .8, 41) + .018 * np.sin(np.asarray(u) * 9 + 3 * noise(np.asarray(u) * .7, np.asarray(w) * .7, 42) * 3)
    for ru, rw, r, _ in ROCKS:
        z = z + .22 * np.exp(-((u - ru) ** 2 + (w - rw) ** 2) / (r * 1.3) ** 2)
    return z


def ground(t):
    n, m = 380, 60
    u, w = np.meshgrid(np.linspace(0, LONG, n), np.linspace(0, DEEP - .12, m), indexing="ij")
    x, y = at(u, w)
    net = ripples(x, y)
    sand = lin("#e9cf98")
    shade = .66 + .12 * noise(x * 1.1, y * 1.1, 43) - .10 * (1 - soft(0, 2.2, w))
    C = sand * shade[..., None] + lin("#bff4ff") * (net * .42 * soft(-.5, 2.0, w))[..., None]
    C = C * (1 - .45 * (1 - soft(0, 1.6, w)))[..., None] + lin("#0d4a92") * (.40 * (1 - soft(0, 1.6, w)))[..., None]
    painted(t, np.stack([x, y, Z + floor_z(u, w)], -1), np.clip(C, 0, 1), True)
    # the outer corner that the round way does not reach
    a = np.linspace(0, PI / 2, 25)
    cx, cy, r = WALLX + ROUND, WALLY + ROUND, ROUND + DEEP - .12
    arc = np.stack([cx - r * np.cos(a), cy - r * np.sin(a)], 1)
    side = np.where(np.tan(a)[:, None] < 1, np.stack([np.full(25, cx - r), cy - r * np.tan(np.minimum(a, 1.5))], 1), np.stack([cx - r / np.tan(np.maximum(a, .05)), np.full(25, cy - r)], 1))
    k = np.linspace(0, 1, 14)[None, :, None]
    P = arc[:, None] * (1 - k) + side[:, None] * k
    net = ripples(P[..., 0], P[..., 1])
    uu = LEG + BEND * a / (PI / 2)
    zz = floor_z(uu, np.full(25, DEEP - .12))[:, None] * np.ones((1, 14))
    C = sand * (.66 + .12 * noise(P[..., 0] * 1.1, P[..., 1] * 1.1, 43))[..., None] + lin("#bff4ff") * (net * .42)[..., None]
    painted(t, np.concatenate([P, Z + zz[..., None]], -1), np.clip(C, 0, 1), True)


def surface(t):
    """The water from below: silver, with the light that breaks in it."""
    for x0, x1, y0, y1 in ((X0, EAST + .05, Y0, WALLY + ROUND), (X0, WALLX + ROUND, WALLY + ROUND, SOUTH)):
        x, y = np.meshgrid(np.linspace(x0, x1, int((x1 - x0) / .1)), np.linspace(y0, y1, int((y1 - y0) / .1)), indexing="ij")
        net = ripples(x + 31, y + 17, .8)
        z = TOP - .10 + .05 * np.sin(x * 2.1 + 2 * noise(x * .6, y * .6, 51) * 3) + .04 * np.sin(y * 2.7 + x)
        C = lin("#35b6de")[None, None] * .85 + lin("#f2ffff") * (net * .8)[..., None]
        painted(t, np.stack([x, y, z], -1), np.clip(C, 0, 1), True)
    for p0, p1, seed in (((EAST, WALLY), (EAST, Y0), 91), ((X0, SOUTH - .02), (WALLX, SOUTH - .02), 92)):       # both ends of the water: the same deep blue, with rays and a far reef
        v = np.linspace(0, 1, 40); z = np.linspace(Z, TOP, 50); A, B = np.meshgrid(v, z, indexing="ij"); h = (B - Z) / (TOP - Z); m = math.hypot(p1[0] - p0[0], p1[1] - p0[1])
        k1, k2 = soft(0, .55, h)[..., None], soft(.5, 1.02, h)[..., None]; C = (lin("#0a2f72") * (1 - k1) + lin("#1273bd") * k1) * (1 - k2) + lin("#59d3ee") * k2
        ray = sum(np.exp(-((A * m - c + (TOP - B) * .42) / (.30 * (1 + (TOP - B) * .16))) ** 2) for c in (.6, 1.9, 3.3, 4.6, 6.1)); C = C + lin("#59d3ee") * .45 * (np.clip(ray, 0, 1.4) * soft(.12, 1., h) ** 1.3)[..., None]
        low = soft(-.12, .12, Z + .7 + 1.5 * noise(A * m * .5, A * 0 + 2.2, seed) ** 1.5 + .25 * noise(A * m * 2.2, A * 0 + 5.1, seed) - B)[..., None]; C = C * (1 - .5 * low) + lin("#0b3c7c") * .3 * low
        painted(t, np.stack([p0[0] + (p1[0] - p0[0]) * A, p0[1] + (p1[1] - p0[1]) * A, B], -1), np.clip(C, 0, 1), False)


def rocks(t):
    from dome import boulder
    rng = np.random.default_rng(8)
    for i, (u, w, r, h) in enumerate(ROCKS):
        for k in range(5 + int(3 * h)):
            a, f = rng.uniform(0, TAU), rng.uniform(.0, 1.)
            uu, ww = u + r * .75 * f * math.cos(a), max(.25, w + r * .6 * f * math.sin(a))
            x, y = at(uu, ww)
            s = r * rng.uniform(.52, .80) * (1.15 - .4 * f)
            zz = Z + .25 + (h * 1.2 - s * .6) * (1 - f) * rng.uniform(.6, 1.)
            c = rng.uniform(.75, 1.)
            tone = ((.52, .40, .60), (.42, .46, .62), (.60, .44, .46), (.40, .52, .56))[(i + k) % 4]
            t.put(boulder((i * 3 + k) % 12), [(float(x), float(y), zz)], rng.uniform(0, 6), np.array([[s * 1.15, s, s * .92]]), tint={"rock": [[tone[0] * c, tone[1] * c, tone[2] * c]]})


def front(t, g):
    """Great panes with few posts, below a skirt with waves on it, above the band with the name of the terminal."""
    cz = 9.0
    posts_x = [X0 + v for v in np.linspace(0, X1 - X0, 5)]
    posts_y = [Y0 + v for v in np.linspace(0, SOUTH - Y0, 3)]
    for i, x in enumerate(posts_x):
        e = .05 if i == 0 else .08                               # the corner as slim as it can be: there he sees both sides at once
        t.box(x - e, x + e, Y0 - e, Y0 + e, Z, cz, "gloss", W, .02)
    for i, y in enumerate(posts_y[1:]):
        t.box(X0 - .08, X0 + .08, y - .08, y + .08, Z, cz, "gloss", W, .02)
    g.sheet([[(X0, Y0, Z), (X1, Y0, Z)], [(X0, Y0, cz), (X1, Y0, cz)]], "glass", "#d3ecf5", flip=False)
    g.sheet([[(X0, SOUTH, Z), (X0, Y0, Z)], [(X0, SOUTH, cz), (X0, Y0, cz)]], "glass", "#d3ecf5", flip=False)
    e, q = .13, .34
    t.box(X0 - e, X1 + .05, Y0 - e, Y0 + e, Z, Z + q, "gloss", "#1c6fb8", .04)
    t.box(X0 - e, X0 + e, Y0 + e, SOUTH, Z, Z + q, "gloss", "#1c6fb8", .04)
    t.box(X0 - e - .02, X1 + .05, Y0 - e - .02, Y0 - e + .02, Z + q - .07, Z + q - .02, "glow", rgb("#7fe9ff"), 0)
    t.box(X0 - e - .02, X0 - e + .02, Y0 - e, SOUTH, Z + q - .07, Z + q - .02, "glow", rgb("#7fe9ff"), 0)
    # lamps over the water, behind the band
    for x in np.arange(X0 + 1.6, X1 - 1, 3.1):
        t.box(x - .9, x + .9, Y0 + .30, Y0 + .52, cz - .12, cz - .06, "lamp", rgb("#eafcff"), 0)
    for y in np.arange(Y0 + 2.4, SOUTH - 1, 3.1):
        t.box(X0 + .30, X0 + .52, y - .9, y + .9, cz - .12, cz - .06, "lamp", rgb("#eafcff"), 0)


def make(parts, origins):
    t, g = parts["TerminalZee"], parts["TerminalGlass"]
    wall(t)
    ground(t)
    surface(t)
    rocks(t)
    front(t, g)


DONE = set()


# ------------------------------------------------------------------ the coral: which model stands where. The game sets it down (Source/Eiland/IslandBakRif.inl)
LOW = ["koraal_hersen_a", "koraal_anemoon_a", "koraal_hersen_b", "koraal_buis_b", "koraal_blad_a", "schelp_ster_a", "koraal_gewei_c"]
MID = ["koraal_gewei_a", "koraal_blad_a", "koraal_tafel_b", "koraal_gewei_b", "koraal_buis_a", "koraal_anemoon_a", "koraal_paddestoel_a", "koraal_gewei_c"]
FAN = ["koraal_waaier_a", "koraal_waaier_b", "koraal_waaier_c"]
WIDE = dict(hersen_a=1.25, hersen_b=.95, anemoon_a=.80, buis_a=.50, buis_b=.40, blad_a=.72, gewei_a=.85, gewei_b=.65, gewei_c=.68, tafel_b=1.10, paddestoel_a=1.80, waaier_a=.95, waaier_b=.80, waaier_c=.70)      # half as wide as the model is, in metres


def plant():
    """Rows (model, u, w, how high over the quay, yaw, size). On the rocks and round them, low along the glass."""
    t = Part()
    rocks(t)
    P, T = np.concatenate([c[0] for c in t.mats["rock"]]), []
    off = 0
    for c in t.mats["rock"]:
        T.append(c[1] + off)
        off += len(c[0])
    A, B, C = (P[np.concatenate(T)[:, k]].astype(float) for k in range(3))
    d = (B[:, 1] - C[:, 1]) * (A[:, 0] - C[:, 0]) + (C[:, 0] - B[:, 0]) * (A[:, 1] - C[:, 1])
    d = np.where(np.abs(d) < 1e-9, 1e-9, d)

    def top(u, w):
        x, y = (float(v) for v in at(u, w))
        a = ((B[:, 1] - C[:, 1]) * (x - C[:, 0]) + (C[:, 0] - B[:, 0]) * (y - C[:, 1])) / d
        b = ((C[:, 1] - A[:, 1]) * (x - C[:, 0]) + (A[:, 0] - C[:, 0]) * (y - C[:, 1])) / d
        q = (a >= 0) & (b >= 0) & (a + b <= 1)
        s = float(floor_z(np.array(u), np.array(w)))
        return max(s, float((a * A[:, 2] + b * B[:, 2] + (1 - a - b) * C[:, 2])[q].max()) - Z) if q.any() else s
    rng = np.random.default_rng(77)
    out, wide = [], []

    def put(names, u, w, size, free=.55):                    # size: half as wide as it gets, in metres
        u, w = float(np.clip(u, .5, LONG - .5)), float(np.clip(w, .30, 4.45))
        if any((u - o[1]) ** 2 + (w - o[2]) ** 2 < (free * (size + q) ) ** 2 for o, q in zip(out, wide)):
            return
        wide.append(size)
        fan = names is FAN                                   # a fan shows its face to the glass
        name = names[int(rng.integers(len(names)))]
        out.append((name, u, w, top(u, w) - .06 * size, float(rng.uniform(-.4, .4) - PI / 2 if fan else rng.uniform(0, 6.28)), size / WIDE.get(name[7:], .57)))
    for ru, rw, r, h in ROCKS:
        for k in range(int(5 + 4 * h)):                      # on it
            a, f = rng.uniform(0, TAU), rng.uniform(0, .75)
            put(FAN if k % 5 == 4 else MID, ru + r * f * math.cos(a), rw + r * .8 * f * math.sin(a), float(rng.uniform(.38, .72)))
        for k in range(9):                                   # at its foot
            a = rng.uniform(-.3, PI + .3)
            f = rng.uniform(1.0, 1.45)
            put(MID if k % 2 else LOW, ru + r * f * math.cos(a), rw + r * f * math.sin(a), float(rng.uniform(.30, .55)))
    for u in np.arange(1.0, LONG, .75):                      # low ones along the glass, with sand between them for the crab
        if rng.random() < .55:
            put(LOW, u + rng.uniform(-.3, .3), rng.uniform(3.0, 3.9), float(rng.uniform(.18, .30)), .8)
        put(FAN if rng.random() < .25 else MID, u + rng.uniform(-.3, .3), rng.uniform(.35, 1.6), float(rng.uniform(.38, .75)), .6)
    return out


def write():
    rows = plant()
    text = ["// Made by Tools/ship/bak.py (python3 bak.py). Do not edit: change it there. The coral in the great aquarium: model, u along the window, w from the wall at the back, up from the quay, yaw, size.",
            "#pragma once", "namespace island", "{", "struct BakPlant { const char* model; float u,w,up,yaw,size; };", "inline constexpr BakPlant BakPlants[]={"]
    text += ["    {\"%s\",%.2ff,%.2ff,%.2ff,%.2ff,%.2ff}," % r for r in rows]
    text += ["};", "}"]
    to = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandBakRif.inl"
    to.write_text("\n".join(text) + "\n")
    print(len(rows), "corals")


if __name__ == "__main__":
    write()
