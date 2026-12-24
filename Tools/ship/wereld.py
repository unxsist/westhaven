"""The little world behind the long window of the terminal: his whole archipelago as a model, 45 metres of it. In the north it is morning on the beach, in the south it is night with stars and
lit windows. A toy train runs round through the mountains, and a model of the ship sails along with him as he walks past, one more for a friend (IslandWereldShow.cpp).
u runs along the window from the big hall to the south, w from the glass into the hall. All of it is painted light: what the sun, the dusk and the moon do is in the colours of the corners."""
import math
import sys
from pathlib import Path
import numpy as np
import layout as L
from kit import *
from bak import noise, soft, blur, lin

TAU = 2 * math.pi
X0, Y0, LONG, DEEP = L.TERMINAL[0], L.HAL[3] + .22, L.TERMINAL[3] - L.HAL[3] - .44, 5.0
FLOOR, SEA = L.ZQ, L.ZQ + .66                             # the floor of the hall; the water of the little sea lies as high as his hips
TOP = 8.92
RAIL = .37                                               # the train runs so high above the water
LANES = (.98, 1.42)                                      # w of the two ships
# u, w, how long, how deep, how high, how pointed
HILLS = [(2.6, 3.7, 2.7, 1.5, .55, 2.), (5.4, 3.0, 1.0, .7, .30, 2.), (1.0, 4.6, 1.2, .8, .9, 2.),
         (9.6, 3.9, 2.5, 1.7, 1.15, 2.), (9.2, 3.5, 1.35, 1.0, 1.75, 1.3), (11.5, 4.2, 1.2, .9, 1.35, 1.4), (12.6, 2.9, .9, .6, .30, 2.),
         (17.9, 3.6, 3.3, 1.55, .62, 3.), (15.2, 2.75, .55, .42, .62, 1.6), (20.4, 4.3, 1.4, .8, .8, 2.),
         (26.0, 3.7, 2.9, 1.6, .55, 2.6), (26.3, 3.75, 1.55, 1.15, 2.15, 1.15), (23.6, 3.0, .9, .6, .45, 2.),
         (32.6, 3.7, 3.1, 1.6, .60, 2.6), (32.2, 3.75, 1.05, .85, 1.05, 2.4), (35.0, 4.3, 1.1, .8, .8, 2.),
         (40.6, 3.7, 3.5, 1.6, .55, 3.), (38.6, 4.3, 1.4, .9, 1.45, 1.4), (43.4, 4.3, 1.3, .8, 1.1, 1.5)]


def at(u, w):
    return X0 + np.asarray(w, float), Y0 + np.asarray(u, float)


# --------------------------------------------------------------------------- what time it is there
KEYS = [0., 6., 11., 22., 30., 36., 40., 46.]


def mix(u, *cols):
    c = np.stack([lin(v) if isinstance(v, str) else np.asarray(v, float) for v in cols])
    u = np.asarray(u, float)
    return np.stack([np.interp(u, KEYS, c[:, i]) for i in range(3)], -1)


def sunlight(u):
    return mix(u, (1.0, .74, .62), (1.02, .90, .80), (1.05, 1.03, .98), (1.05, 1.02, .95), (1.08, .80, .52), (.62, .42, .52), (.26, .33, .62), (.22, .30, .60))


def shade_light(u):
    return mix(u, (.46, .44, .62), (.46, .52, .66), (.44, .56, .72), (.44, .56, .70), (.42, .38, .58), (.24, .24, .48), (.13, .18, .42), (.11, .16, .40))


def skycolour(u, h):
    """h 0 at the horizon, 1 above him"""
    lo = mix(u, "#ffc39a", "#ffdcb8", "#c9eefb", "#bfe9fb", "#ffb45e", "#f0704e", "#3a4ea0", "#2b3f92")
    mi = mix(u, "#ff9fa0", "#a9d6f4", "#7cc9f6", "#74c4f6", "#f58a6a", "#8a4c98", "#1c2d78", "#16266c")
    hi = mix(u, "#7f9fe0", "#4f9fea", "#2f86e2", "#2c7fdd", "#5a62b8", "#2e2c78", "#0a1448", "#081040")
    a, b = soft(0, .42, h)[..., None], soft(.32, 1., h)[..., None]
    return (lo * (1 - a) + mi * a) * (1 - b) + hi * b


NIGHT = lambda u: soft(33., 39., np.asarray(u, float))


# --------------------------------------------------------------------------- the land
def way():
    """The loop of the train as points (u, w), a step of about 12 cm: along the front, through the mountains, back behind them."""
    front = [(u, 2.05 + .24 * math.sin(u * .62) + .10 * math.sin(u * 1.45 + 1.)) for u in np.arange(1.9, LONG - 1.9, .12)]
    back = [(u, 4.42 + .10 * math.sin(u * .5)) for u in np.arange(LONG - 1.9, 1.9, -.12)]

    def bend(a, b, side):                                 # half a ring from a to b
        c, r = (a[1] + b[1]) / 2, abs(b[1] - a[1]) / 2; n = int(PI * r / .12)
        return [(a[0] + side * r * .92 * math.sin(t), c + (a[1] - c) * math.cos(t)) for t in np.linspace(0, PI, n + 1)[1:-1]]
    p = np.array(front + bend(front[-1], back[0], 1) + back + bend(back[-1], front[0], -1))
    for _ in range(12):                                   # soft joints
        p = .25 * np.roll(p, 1, 0) + .5 * p + .25 * np.roll(p, -1, 0)
    return p


WAY = way()


def raw(u, w):
    u, w = np.asarray(u, float), np.asarray(w, float)
    h = np.full(np.broadcast(u, w).shape, -.30)
    for cu, cw, ru, rw, hh, sharp in HILLS:
        d = np.sqrt(((u - cu) / ru) ** 2 + ((w - cw) / rw) ** 2) * (1 + .22 * (noise(u * 1.3 + cu, w * 1.3, 51) - .5))
        s = np.clip(1 - d, 0, 1)
        s = 1 - (1 - s) ** 2 if sharp >= 2 else s
        h = np.maximum(h, -.30 + (hh + .30) * np.where(sharp >= 2, np.minimum(1., s * 1.25), s ** sharp * 1.05 + 0 * s))
    rough = (noise(u * 2.6, w * 2.6, 52) - .5) * .16 + (noise(u * 6., w * 6., 53) - .5) * .06
    h = h + rough * soft(-.05, .5, h) * (1 + 1.4 * soft(.8, 1.8, h))
    # the crater
    d = np.hypot(u - 26.3, w - 3.75)
    h = np.where(d < .26, np.minimum(h, 1.62 + .5 * soft(.08, .26, d)), h)
    # the lane of the ships stays open
    return np.minimum(h, -.10 + 3.2 * np.clip(w - 1.66, 0, None) ** 1.1)


def land(u, w):
    h = raw(u, w); shape = h.shape
    u, w = np.broadcast_arrays(np.asarray(u, float), np.asarray(w, float)); U, V = u.ravel(), w.ravel(); H = h.ravel().copy()
    over = raw(WAY[:, 0], WAY[:, 1]) > RAIL + .40
    open_ = WAY[~over]
    for k in range(0, len(U), 4000):                      # a cutting wherever it is not deep enough for a tunnel
        s = slice(k, k + 4000)
        d = np.sqrt(((U[s, None] - open_[None, :, 0]) ** 2 + (V[s, None] - open_[None, :, 1]) ** 2).min(1))
        most = RAIL - .035 + 2.2 * np.clip(d - .15, 0, None)
        H[s] = np.minimum(H[s], np.where(d < .6, most, 9.))
    return H.reshape(shape)


def tunnel():
    return raw(WAY[:, 0], WAY[:, 1]) > RAIL + .40


class Little:
    """Small things with one colour per triangle, shaded here: sun from the front left, soft light from above, and the hour of the place where they stand."""
    def __init__(self):
        self.V, self.T, self.C, self.G, self.n = [], [], [], [], 0

    def add(self, V, T, col, glow=0.):
        V, T = np.asarray(V, float), np.asarray(T, int)
        c = np.asarray(lin(col) if isinstance(col, str) else col, float)
        self.V.append(V); self.T.append(T + self.n); self.C.append(np.broadcast_to(c, (len(T), 3)).copy()); self.G.append(np.full(len(T), glow)); self.n += len(V)

    def cone(self, u, w, z0, z1, r0, r1, col, n=6, glow=0., cap=True, turn=0.):
        a = np.arange(n) * TAU / n + turn
        lo = np.stack([u + r0 * np.cos(a), w + r0 * np.sin(a), np.full(n, z0)], 1); hi = np.stack([u + r1 * np.cos(a), w + r1 * np.sin(a), np.full(n, z1)], 1)
        i = np.arange(n); j = (i + 1) % n
        T = np.concatenate([np.stack([i, j, n + j], 1), np.stack([i, n + j, n + i], 1)] if r1 > 1e-4 else [np.stack([i, j, n + i], 1)])
        V = np.concatenate([lo, hi, [[u, w, z1]]])
        if cap and r1 > 1e-4:
            T = np.concatenate([T, np.stack([n + i, n + j, np.full(n, 2 * n)], 1)])
        self.add(V, T, col, glow)

    def box(self, u, w, z0, z1, su, sw, col, yaw=0., glow=0.):
        c, s = math.cos(yaw), math.sin(yaw); q = [(-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)]
        p = [(u + a * su * c - b * sw * s, w + a * su * s + b * sw * c) for a, b in q]
        V = [(*v, z0) for v in p] + [(*v, z1) for v in p]
        T = [(0, 1, 5), (0, 5, 4), (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7), (4, 5, 6), (4, 6, 7)]
        self.add(V, T, col, glow)

    def roof(self, u, w, z0, z1, su, sw, col, yaw=0.):
        c, s = math.cos(yaw), math.sin(yaw); f = lambda a, b, z: (u + a * c - b * s, w + a * s + b * c, z)
        a, b = su / 2, sw / 2
        V = [f(-a, -b, z0), f(a, -b, z0), f(a, b, z0), f(-a, b, z0), f(-a, 0, z1), f(a, 0, z1)]
        self.add(V, [(0, 1, 5), (0, 5, 4), (2, 3, 4), (2, 4, 5), (1, 2, 5), (3, 0, 4)], col)

    def ball(self, u, w, z, ru, rw, rz, col, n=8, m=5, glow=0., yaw=0.):
        a, b = np.arange(n) * TAU / n, np.linspace(-PI / 2, PI / 2, m)
        c, s = math.cos(yaw), math.sin(yaw)
        P = np.array([[(ru * math.cos(t) * math.cos(v), rw * math.cos(t) * math.sin(v), rz * math.sin(t)) for v in a] for t in b]).reshape(-1, 3)
        P = np.stack([u + P[:, 0] * c - P[:, 1] * s, w + P[:, 0] * s + P[:, 1] * c, z + P[:, 2]], 1)
        T = []
        for i in range(m - 1):
            for j in range(n):
                k, l = i * n + j, i * n + (j + 1) % n
                T += [(k, l, l + n), (k, l + n, k + n)]
        self.add(P, T, col, glow)

    def rod(self, a, b, r, col, glow=0., n=4):
        a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; d /= np.linalg.norm(d)
        s = np.cross(d, (0, 0, 1.) if abs(d[2]) < .9 else (1., 0, 0)); s /= np.linalg.norm(s); q = np.cross(d, s)
        i = np.arange(n); t = i * TAU / n; ring = np.cos(t)[:, None] * s * r + np.sin(t)[:, None] * q * r; j = (i + 1) % n
        self.add(np.concatenate([a + ring, b + ring]), np.concatenate([np.stack([i, j, n + j], 1), np.stack([i, n + j, n + i], 1)]), col, glow)

    def out(self, t, hour=True):
        V, T, C, G = np.concatenate(self.V), np.concatenate(self.T), np.concatenate(self.C), np.concatenate(self.G)
        # outward: the solids are wound for a right-handed (u, w, z); in the ship's places (w is x, u is y) that turns round, so it is settled by the normals here
        P = V[T]; N = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); size = np.linalg.norm(N, axis=1); ok = size > 1e-10
        P, N, C, G = P[ok], N[ok] / size[ok][:, None], C[ok], G[ok]
        mid = P.mean(1)[:, 0]; u = mid if hour else np.full(len(mid), 15.)
        sun = np.clip(N @ (np.array([-.42, -.62, .66]) / np.linalg.norm([-.42, -.62, .66])), 0, 1)[:, None]; up = (.72 + .28 * N[:, 2])[:, None]
        K = C * (sunlight(u) * sun * .92 + shade_light(u) * up)
        K = np.where(G[:, None] > 0, C * np.maximum(G[:, None], .01), K)
        emit(t, P, N, np.repeat(np.clip(K, 0, 1)[:, None], 3, 1), hour)


def emit(t, P, N, C, place=True):
    """Triangles in (u, w, z above the little sea) into the part, in the ship's places (or, for the things that move, along their own +x)."""
    Q = np.stack([X0 + P[..., 1], Y0 + P[..., 0], SEA + P[..., 2]], -1) if place else np.stack([P[..., 0], P[..., 1], P[..., 2]], -1)
    M = np.stack([N[:, 1], N[:, 0], N[:, 2]], -1) if place else N
    if place:
        Q, C = Q[:, ::-1], C[:, ::-1]                      # u and w change places: turn the corners round as well
    n = len(Q); V = Q.reshape(-1, 3); T = np.arange(3 * n).reshape(-1, 3)
    t.add("bak", V, T, np.repeat(M[:, None], 3, 1), None, np.concatenate([C.reshape(-1, 3), np.ones((3 * n, 1))], 1)[T])


def sheet(t, P, C, flip=False):
    a, b = P.shape[:2]
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij"); i, j = i.ravel(), j.ravel()
    q = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    if flip:
        T = T[:, ::-1]
    V, C = P.reshape(-1, 3), np.clip(C, 0, 1).reshape(-1, 3)
    t.add("bak", V, T, vertex_normals(V, T)[T], None, np.concatenate([C, np.ones((len(C), 1))], 1)[T])


# --------------------------------------------------------------------------- sky, sea, land
def disc(l, u, w, z, r, col, n=48):
    a = np.arange(n) * TAU / n; i = np.arange(n); j = (i + 1) % n
    l.add(np.concatenate([np.stack([u + r * np.cos(a), np.full(n, w), z + r * np.sin(a)], 1), [[u, w, z]]]), np.stack([i, j, np.full(n, n)], 1), col, 1.)


def sky(t):
    """A wall that bends forward over his head: no corner anywhere."""
    n = 330; s = np.linspace(0, 1, 60)
    low, bow = SEA - .15, 7.2
    prof = [(DEEP, low + (bow - low) * v / .62) for v in s[s <= .62]] + [(DEEP - (DEEP - .05) * math.sin((v - .62) / .38 * PI / 2) ** 1.0, bow + (TOP - bow) * (1 - math.cos((v - .62) / .38 * PI / 2)) ** .55) for v in s[s > .62]]
    prof = np.array(prof); u = np.linspace(0, LONG, n); Uu, S = np.meshgrid(u, np.arange(len(prof)), indexing="ij")
    W_, Z_ = prof[S, 0], prof[S, 1]; h = np.clip((Z_ - SEA) / 4.6, 0, 1) * .8 + .2 * np.clip((DEEP - W_) / DEEP, 0, 1)
    C = skycolour(Uu, h)
    # soft clouds in bands, lit from below at dawn and dusk
    c = noise(Uu * .55, Z_ * 1.25, 61) * .6 + noise(Uu * 1.4, Z_ * 2.9, 62) * .3 + noise(Uu * 3.1, Z_ * 6., 63) * .16
    k = soft(.56, .74, c) * soft(.05, .3, h) * (1 - .82 * NIGHT(Uu)); tone = mix(Uu, "#ffe0d2", "#ffffff", "#ffffff", "#ffffff", "#ffd9a0", "#f58a8a", "#5a6cc0", "#4a5cb0")
    C = C * (1 - .8 * k[..., None]) + tone * .8 * k[..., None]
    # hills far away
    for z0, amp, seed, f in ((.55, .75, 64, .30), (.25, .55, 65, .20)):
        r = z0 + amp * noise(u * .55, u * 0 + 1.7, seed) + .22 * noise(u * 2.1, u * 0 + 4.2, seed); m = soft(-.04, .04, SEA + r[:, None] - Z_)[..., None] * (S[..., None] < 37)
        C = C * (1 - m) + (skycolour(Uu, np.full(Uu.shape, .12)) * (1 - f) + mix(Uu, "#7a7fb8", "#6f9fc8", "#5c9cc4", "#5a9ac0", "#8a5a80", "#3a3068", "#101c4c", "#0e1846") * f * 1.6 * .8) * m
    # sun of the morning, sun of the evening, the moon, a band of northern light
    high = soft(50, 36, S)[..., None]
    for cu, cz, col, g in ((3.4, 5.35, "#fff3cf", 1.1), (31.6, 4.75, "#ffe29a", 1.5), (42.4, 6.05, "#cfd8ff", .9)):
        C = C + lin(col) * (.55 * np.exp(-(np.hypot(Uu - cu, Z_ - cz) / g) ** 2))[..., None] * high
    a = NIGHT(Uu) * np.exp(-((Z_ - 5.9 - .55 * np.sin(Uu * .9) - .25 * np.sin(Uu * 2.3)) / .55) ** 2) * (.45 + .55 * noise(Uu * 5.5, Uu * 0 + 2.2, 66))
    C = C + (lin("#3dffb0") * .55)[None, None] * a[..., None] * high + (lin("#9a5cff") * .35)[None, None] * np.roll(a, 3, 1)[..., None] * high
    P = np.stack([X0 + W_, Y0 + Uu, Z_], -1); sheet(t, P, C, True)
    # stars: small lights in front of the sky
    g = np.random.default_rng(77); L_ = Little()
    for _ in range(230):
        cu = g.uniform(35.5, LONG - .3); 
        if g.random() > float(NIGHT(cu)) + .05:
            continue
        i = int(g.integers(16, len(prof) - 3)); w_, z_ = prof[i]; s_ = g.uniform(.008, .026)
        if math.hypot(cu - 42.4, z_ - 6.05) < .6 and w_ > 4.5:
            continue
        L_.ball(cu, w_ - .03, z_ - .03 - SEA, s_, s_, s_, "#fff6d8", 4, 3, 1.)
    for cu, cz, r_, col in ((3.4, 5.35, .36, "#fff6da"), (31.6, 4.75, .52, "#fff0b8"), (42.4, 6.05, .42, "#fffbe8")):
        disc(L_, cu, DEEP - .04, cz - SEA, r_, col)
    for du, dz, r_ in ((-.13, .12, .09), (.12, .04, .06), (-.02, -.17, .075), (.16, -.16, .04), (-.22, -.06, .045)):       # the moon has seas
        disc(L_, 42.4 + du, DEEP - .055, 6.05 + dz - SEA, r_, "#e2dcc6", 20)
    L_.out(t)
    # the two ends
    for uu, fl in ((0., True), (LONG, False)):
        w_ = np.linspace(0, DEEP, 24); z_ = np.linspace(low, TOP, 40); A, B = np.meshgrid(w_, z_, indexing="ij"); C = skycolour(np.full(A.shape, uu), np.clip((B - SEA) / 4.6, 0, 1) * .8)
        sheet(t, np.stack([X0 + A, np.full(A.shape, Y0 + uu), B], -1), C, fl)


def ground(t):
    nu, nw = 430, 52
    u, w = np.linspace(0, LONG, nu), np.linspace(1.60, DEEP, nw); Uu, Ww = np.meshgrid(u, w, indexing="ij")
    H = land(Uu, Ww); hu = np.gradient(H, u, axis=0); hw = np.gradient(H, w, axis=1)
    N = np.stack([-hu, -hw, np.ones_like(H)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); steep = 1 - N[..., 2]
    sand, grass, wood_, rock, snow = [lin(c) for c in ("#f3d9a0", "#79c04a", "#4d9a3e", "#9a8c80", "#f7fbff")]
    n1, n2 = noise(Uu * 2.2, Ww * 2.2, 71), noise(Uu * 7., Ww * 7., 72)
    C = grass * (1 - n1[..., None]) + wood_ * n1[..., None]; C = C * (.88 + .24 * n2[..., None])
    field = (Uu > 29.8) & (Uu < 36.2) & (H < .62) & (H > .2)                                      # patches of fields round the castle
    patch = noise(np.floor(Uu * 1.7) * 3.3, np.floor(Ww * 2.1) * 5.1, 73)[..., None]; stripe = (.92 + .08 * np.sign(np.sin(Uu * 40)))[..., None]
    C = np.where(field[..., None], (lin("#e8c84a") * (patch > .62) + lin("#8fce4e") * ((patch > .38) & (patch <= .62)) + lin("#b98d4a") * (patch <= .38)) * stripe, C)
    ice = soft(6.6, 7.6, Uu) * soft(0, 1, (13.9 - Uu) / .8); white = ice * soft(.02, .10, H + .05 * n1) * (1 - .85 * soft(.42, .66, steep + .16 * (n2 - .5) - .25 * soft(.9, 1.6, H)))
    C = C * (1 - white[..., None]) + snow * white[..., None]
    r = soft(.26, .42, steep + .10 * (n2 - .5)) * (1 - white); C = C * (1 - r[..., None]) + (rock * (.75 + .5 * n2[..., None])) * r[..., None]
    v = np.hypot((Uu - 26.3) / 1.45, (Ww - 3.75) / 1.05); hot = soft(1.0, .80, v) if False else soft(0, 1, (1.0 - v) / .25)
    C = C * (1 - hot[..., None]) + (lin("#5a4038") * (.7 + .5 * n2[..., None])) * hot[..., None]
    top = soft(1.25, 1.6, H) * (np.abs(Uu - 38.6) < 1.6) ; C = C * (1 - top[..., None]) + snow * top[..., None]
    s = soft(0, 1, (.13 - H + .04 * n1) / .05) * (1 - ice); C = C * (1 - s[..., None]) + sand * (.92 + .16 * n2[..., None]) * s[..., None]
    # soft shadow in the hollows
    dim = np.clip((blur(H, 9) - H) / .22, 0, 1); C = C * (1 - .42 * dim[..., None])
    sun = np.clip(N @ (np.array([-.42, -.62, .66]) / np.linalg.norm([-.42, -.62, .66])), 0, 1)[..., None]
    C = C * (sunlight(Uu) * sun * .92 + shade_light(Uu) * (.72 + .28 * N[..., 2:3]))
    # rivers of fire
    ang = np.arctan2(Ww - 3.75, Uu - 26.3); fire = np.zeros_like(H)
    for a, wd in ((-1.95, .055), (-1.12, .045), (-2.80, .040), (-.35, .040)):
        q = np.abs(np.angle(np.exp(1j * (ang - a - .30 * np.sin(v * 7 + a))))); fire = np.maximum(fire, soft(0, 1, (wd * (.7 + 1.1 * v) - q * v) / .05 + .4) * (v < .95) * (H > .5))
    fire = np.maximum(fire, 1. * (np.hypot(Uu - 26.3, Ww - 3.75) < .22)); C = C * (1 - fire[..., None]) + (lin("#ff6a14") * (1 - n2[..., None] * .6) + lin("#ffd23a") * n2[..., None] * .8) * fire[..., None]
    sheet(t, np.stack([X0 + Ww, Y0 + Uu, SEA + H], -1), C, True)
    # the water: light and green over the sand, foam along the shore, a path of light below the sun and the moon
    w = np.concatenate([np.linspace(.36, 1.6, 13)[:-1], np.linspace(1.6, DEEP, 44)]); Uu, Ww = np.meshgrid(u, w, indexing="ij"); H = np.where(Ww > 1.6, raw(Uu, np.maximum(Ww, 1.6)), -.30)
    d = np.clip(-H / .28, 0, 1)[..., None]; sea = lin("#5fe0d4") * (1 - d) + lin("#1f8fd4") * d; rip = noise(Uu * 2.4 + 1.4 * noise(Uu, Ww * 3, 81), Ww * 6.5, 82)[..., None]
    C = sea * (.86 + .30 * rip) * (sunlight(Uu) * .62 + shade_light(Uu) * .52); C = C * .78 + skycolour(Uu, np.full(Uu.shape, .25)) * .22
    foam = soft(0, 1, (.055 - np.abs(H + .035)) / .03) * (H < .02); C = C * (1 - .75 * foam[..., None]) + (sunlight(Uu) * .7 + shade_light(Uu) * .5) * .75 * foam[..., None]
    for cu, g_ in ((3.4, "#ffd7a8"), (31.6, "#ffb050"), (41.6, "#dfe6ff")):
        glint = np.exp(-((Uu - cu) / (.35 + .10 * Ww)) ** 2) * soft(.5, .75, rip[..., 0]); C = C + lin(g_) * (.8 * glint)[..., None]
    sheet(t, np.stack([X0 + Ww, Y0 + Uu, np.full(Uu.shape, SEA) + .012 * (rip[..., 0] - .5)], -1), C, True)


# --------------------------------------------------------------------------- what stands on it
def height(u, w):
    return float(land(np.array([u]), np.array([w]))[0])


def free(u, w, r):
    """not on the rails, and not in the hole of a tunnel"""
    return np.hypot(WAY[:, 0] - u, WAY[:, 1] - w).min() > r


def pine(l, u, w, z, s, snow=False, g=None):
    c = "#2f7a46" if not snow else "#4f8f6a"
    l.cone(u, w, z - .03, z + .05 * s, .014 * s, .014 * s, "#6b4a2c", 4, cap=False)
    for i, (a, b, r) in enumerate(((.03, .17, .075), (.10, .24, .058), (.18, .31, .040))):
        l.cone(u, w, z + a * s, z + b * s, r * s, 0, c, 7, turn=i)
        if snow:
            l.cone(u, w, z + (a + .055) * s, z + (b + .008) * s, r * s * .66, 0, "#ffffff", 7, turn=i)


def tree(l, u, w, z, s, col="#4aa53c"):
    l.cone(u, w, z - .03, z + .10 * s, .013 * s, .010 * s, "#7a5432", 4, cap=False); l.ball(u, w, z + .16 * s, .08 * s, .08 * s, .085 * s, col, 7, 5)


def palm_(l, u, w, z, s, g):
    lean = g.uniform(-.06, .06), g.uniform(-.06, .06); p = [(u + lean[0] * s * q * q, w + lean[1] * s * q * q, z + .30 * s * q) for q in np.linspace(0, 1, 4)]
    for a, b in zip(p, p[1:]):
        l.rod(a, b, .012 * s, "#a47a4a")
    for i in range(7):
        a = i * TAU / 7 + g.uniform(0, .4); c, s_ = math.cos(a), math.sin(a); o = np.array(p[-1])
        q = [o, o + (.09 * s * c, .09 * s * s_, .035 * s), o + (.17 * s * c, .17 * s * s_, -.03 * s)]; side = np.array([-s_, c, 0]) * .024 * s
        l.add([q[0], q[1] - side, q[1] + side, q[2]], [(0, 1, 2), (1, 3, 2), (2, 1, 0), (2, 3, 1)], "#3fae4a" if i % 2 else "#5cc24e")


def house(l, u, w, z, s, wall_, roof_, yaw, lit, floors=1):
    h = .085 * s * floors + .03 * s; l.box(u, w, z - .12, z + h, .13 * s, .10 * s, wall_, yaw); l.roof(u, w, z + h - .002, z + h + .07 * s, .15 * s, .125 * s, roof_, yaw)
    c, s_ = math.cos(yaw), math.sin(yaw)
    for f in range(floors):                               # windows on the side of the glass
        for a in (-.035, .035):
            q = (a * s, -.0515 * s); l.box(u + q[0] * c - q[1] * s_, w + q[0] * s_ + q[1] * c, z + (.03 + .085 * f) * s, z + (.068 + .085 * f) * s, .026 * s, .006, "#ffd98a" if lit else "#35506e", yaw, 1. if lit else 0.)


def sail(l, u, w, s, col):
    l.ball(u, w, .02, .10 * s, .035 * s, .045 * s, "#ffffff", 8, 4); l.rod((u, w, .03), (u, w, .30 * s), .005, "#8a6a48")
    l.add([(u + .012, w, .06 * s), (u + .012, w, .30 * s), (u + .13 * s, w, .06 * s), (u - .012, w, .07 * s), (u - .012, w, .26 * s), (u - .09 * s, w, .07 * s)], [(0, 1, 2), (0, 2, 1), (3, 4, 5), (3, 5, 4)], col)


def things(t):
    l = Little(); g = np.random.default_rng(5)

    def scatter(u0, u1, w0, w1, n, zlo, zhi, f, gap=.12, most=.9):
        k = 0
        for _ in range(n * 6):
            u, w = g.uniform(u0, u1), g.uniform(w0, w1)
            if k >= n:
                break
            if not free(u, w, .24):
                continue
            z = height(u, w)
            if zlo < z < zhi and abs(height(u + .06, w) - z) < .06 * most * 2 and abs(height(u, w + .06) - z) < .06 * most * 2:
                f(u, w, z); k += 1
    lit = lambda u: g.random() < .15 + .8 * float(NIGHT(u + 2.5))
    # morning: the beach
    scatter(.4, 6.3, 2.3, 4.9, 34, .07, .8, lambda u, w, z: palm_(l, u, w, z, g.uniform(1., 1.6), g))
    for u, w in ((2.2, 2.75), (3.1, 2.8), (3.9, 3.0)):
        if free(u, w, .25):
            z = max(.05, height(u, w)); l.box(u, w, z - .1, z + .10, .16, .13, "#e8b56a"); l.cone(u, w, z + .09, z + .24, .15, 0, "#c98f48", 8)
    for i, u in enumerate((1.4, 1.75, 4.6, 5.0, 5.35)):
        w = 2.62 if i < 2 else 2.55; z = max(.03, height(u, w)); l.rod((u, w, z), (u, w, z + .16), .005, "#ffffff"); l.cone(u, w, z + .13, z + .19, .085, 0, ("#e6392e", "#ffc928", "#2f8df0", "#ff8a1f", "#18b3a6")[i], 8)
    sail(l, .9, 1.72, 1., "#ff8a1f"); sail(l, 6.5, 2.7, 1.2, "#ffffff"); sail(l, 14.0, 3.2, 1.1, "#e6392e")
    # the snow: pines, a lift with little cabins, an igloo, a snowman, floes
    scatter(7.4, 13.2, 2.2, 4.9, 95, .10, 1.5, lambda u, w, z: pine(l, u, w, z, g.uniform(.9, 1.6), True))
    a, b = (12.3, 3.15), (9.35, 3.35); za, zb = height(*a) + .24, height(*b) + .18
    n = 4; pt = [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n) for i in range(n + 1)]; zz = [max(za + (zb - za) * i / n, height(*pt[i]) + .22) for i in range(n + 1)]
    for i in range(n + 1):
        l.rod((*pt[i], height(*pt[i]) - .05), (*pt[i], zz[i]), .010, "#8c98a4")
        if i:
            l.rod((*pt[i - 1], zz[i - 1]), (*pt[i], zz[i]), .003, "#2a3036", 0., 3)
            m = ((pt[i - 1][0] + pt[i][0]) / 2, (pt[i - 1][1] + pt[i][1]) / 2); l.box(*m, (zz[i - 1] + zz[i]) / 2 - .085, (zz[i - 1] + zz[i]) / 2 - .02, .07, .05, ("#e6392e", "#ffc928", "#2f8df0", "#5fbf3f")[i - 1])
    z = height(12.75, 2.75); l.ball(12.75, 2.75, z, .12, .12, .11, "#eaf6ff", 12, 7); l.box(12.75, 2.64, z - .02, z + .055, .055, .05, "#2c4a6a")
    z = height(11.6, 2.95); [l.ball(11.6, 2.95, z + h, r, r, r, "#ffffff", 10, 6) for h, r in ((.04, .06), (.115, .044), (.175, .032))]; l.cone(11.6, 2.915, z + .17, z + .18, .008, .004, "#ff8a1f", 5); l.cone(11.6, 2.95, z + .20, z + .245, .024, .022, "#23272e", 8); l.rod((11.63, 2.95, z + .12), (11.70, 2.93, z + .17), .004, "#6b4a2c"); l.rod((11.57, 2.95, z + .12), (11.50, 2.93, z + .16), .004, "#6b4a2c")
    for i in range(16):
        u, w = g.uniform(7.0, 13.8), g.uniform(1.75, 2.35)
        if height(u, w) < -.04 and free(u, w, .22):
            l.cone(u, w, -.01, .025, g.uniform(.05, .13), g.uniform(.04, .10), "#f2fbff", 7, turn=g.uniform(0, 6))
    # the harbour town
    walls_, roofs_ = ("#fff1dc", "#ffcf6b", "#f79a7a", "#9fd6e8", "#f7b8c4", "#c9e4a4", "#ffffff"), ("#c8482e", "#b8402c", "#3f6f9c", "#d4622e")
    spots = []
    for row, (w, z_) in enumerate(((2.55, 0), (2.95, 0), (3.35, 0), (3.8, 0))):
        for u in np.arange(15.9 + .12 * (row % 2), 20.7, .235):
            u = float(u + g.uniform(-.03, .03)); z = height(u, w)
            if z > .10 and free(u, w, .22):
                spots.append((u, w, z)); house(l, u, w, z, g.uniform(1.15, 1.45), walls_[int(g.integers(7))], roofs_[int(g.integers(4))], g.uniform(-.12, .12), lit(u), 1 + int(g.integers(3)))
    z = height(18.3, 4.15); l.box(18.3, 4.15, z - .2, z + .62, .14, .14, "#fff1dc"); l.cone(18.3, 4.15, z + .62, z + .92, .11, 0, "#3f8f7a", 8); l.ball(18.3, 4.075, z + .50, .035, .012, .035, "#ffffff", 10, 5, .9)
    z = height(15.2, 2.75)                                                                     # the lighthouse on its rock
    for i in range(5):
        l.cone(15.2, 2.75, z + i * .11 - .02, z + (i + 1) * .11 - .02, .075 - .007 * i, .068 - .007 * i, "#e6392e" if i % 2 == 0 else "#ffffff", 12, cap=False)
    l.cone(15.2, 2.75, z + .53, z + .55, .062, .062, "#23272e", 12); l.cone(15.2, 2.75, z + .55, z + .62, .034, .034, "#fff0a8", 10, 1.); l.cone(15.2, 2.75, z + .62, z + .69, .048, 0, "#e6392e", 12)
    c = (21.35, 3.05, max(.1, height(21.35, 3.05)) + .47)                                      # the big wheel
    for i in range(16):
        a, b = i * TAU / 16, (i + 1) * TAU / 16
        for d in (-.03, .03):
            l.rod((c[0] + .38 * math.cos(a), c[1] + d, c[2] + .38 * math.sin(a)), (c[0] + .38 * math.cos(b), c[1] + d, c[2] + .38 * math.sin(b)), .007, "#ffffff")
        if i % 2 == 0:
            l.rod((c[0], c[1], c[2]), (c[0] + .38 * math.cos(a), c[1], c[2] + .38 * math.sin(a)), .004, "#e8eef2", 0., 3); l.ball(c[0] + .38 * math.cos(a), c[1], c[2] + .38 * math.sin(a) - .035, .035, .035, .035, ("#e6392e", "#ff8a1f", "#ffc928", "#5fbf3f", "#18b3a6", "#2f8df0", "#7a55d8", "#ee4f9c")[i // 2], 7, 5)
    for s in (-1, 1):
        for d in (-.07, .07):
            l.rod((c[0] + s * .20, c[1] + d, c[2] - .50), (c[0], c[1] + d * .7, c[2]), .010, "#2f6fb8")
    scatter(15.6, 22.2, 3.2, 4.9, 34, .2, 1.2, lambda u, w, z: tree(l, u, w, z, g.uniform(.9, 1.4), ("#4aa53c", "#6cbb48", "#3b8f3a")[int(g.integers(3))]))
    # the island of the dinosaurs
    scatter(23.0, 29.0, 2.2, 4.9, 60, .10, .9, lambda u, w, z: palm_(l, u, w, z, g.uniform(.9, 1.5), g) if g.random() < .45 else tree(l, u, w, z, g.uniform(.9, 1.5), ("#2f8f3c", "#5cb83e", "#3aa060")[int(g.integers(3))]))
    for u, w, s, col, way_ in ((24.35, 2.62, 1.0, "#e0563c", 1), (27.9, 2.75, 1.25, "#7fbf4a", -1), (28.55, 2.62, .75, "#e8a23c", -1)):       # with long necks
        z = max(.08, height(u, w)); l.ball(u, w, z + .16 * s, .15 * s, .075 * s, .085 * s, col, 10, 7)
        for a, b in ((-.08, -.04), (-.08, .04), (.08, -.04), (.08, .04)):
            l.rod((u + a * s, w + b * s, z - .03), (u + a * s, w + b * s, z + .14 * s), .022 * s, col, 0., 6)
        p = [(u + way_ * s * q, w, z + s * h) for q, h in ((.10, .19), (.17, .29), (.20, .40), (.22, .47))]
        for i, (a, b) in enumerate(zip(p, p[1:])):
            l.rod(a, b, (.038 - .006 * i) * s, col, 0., 6)
        l.ball(p[-1][0] + way_ * .025 * s, w, p[-1][2] + .01 * s, .052 * s, .032 * s, .032 * s, col, 8, 5); l.ball(p[-1][0] + way_ * .035 * s, w - .028 * s, p[-1][2] + .022 * s, .008 * s, .006 * s, .010 * s, "#16120f", 6, 4)
        p = [(u - way_ * s * q, w, z + s * h) for q, h in ((.11, .17), (.22, .11), (.33, .08))]
        l.rod(p[0], p[1], .034 * s, col, 0., 6); l.rod(p[1], p[2], .018 * s, col, 0., 5)
    # evening: castle, windmills, balloons
    cu, cw = 32.2, 3.75; z = height(cu, cw) - .05
    l.box(cu, cw, z, z + .34, .56, .42, "#e9dcc4")
    for a, b, h, r in ((-.28, -.21, .52, .085), (.28, -.21, .52, .085), (-.28, .21, .62, .085), (.28, .21, .62, .085), (0, .05, .86, .115)):
        l.cone(cu + a, cw + b, z - .2, z + h, r, r, "#f4e8d2", 10); l.cone(cu + a, cw + b, z + h, z + h + r * 2.7, r * 1.22, 0, "#3f62b8" if a else "#d84a3a", 10); l.rod((cu + a, cw + b, z + h + r * 2.6), (cu + a, cw + b, z + h + r * 2.6 + .10), .004, "#ffffff"); l.add([(cu + a, cw + b, z + h + r * 2.6 + .10), (cu + a + .09, cw + b, z + h + r * 2.6 + .075), (cu + a, cw + b, z + h + r * 2.6 + .05)], [(0, 1, 2), (0, 2, 1)], "#ffc928")
        for q in (.16, .32):
            l.box(cu + a, cw + b - r * .98, z + q * (1.3 if not a else 1.), z + q * (1.3 if not a else 1.) + .05, .024, .012, "#ffd98a", 0., 1.)
    for i in range(7):
        l.box(cu - .21 + i * .07, cw - .205, z + .34, z + .375, .035, .02, "#e9dcc4")
    l.box(cu, cw - .213, z - .05, z + .15, .11, .012, "#5a3a22")
    for u, w in ((30.3, 3.0), (34.5, 2.95), (35.4, 3.35)):
        z = max(.05, height(u, w)); l.cone(u, w, z - .05, z + .26, .072, .048, "#fff6e6", 8); l.cone(u, w, z + .26, z + .33, .058, 0, "#8a4a2c", 8)
        for i in range(4):
            a = i * PI / 2 + .4 + u; c, s = math.cos(a), math.sin(a); o = np.array((u, w - .075, z + .26)); e = np.array((c, 0, s)); f = np.array((-s, 0, c)) * .05
            l.add([o + e * .03, o + e * .24, o + e * .24 + f, o + e * .05 + f], [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], "#ffffff")
    scatter(29.8, 36.4, 2.3, 4.9, 46, .14, 1.0, lambda u, w, z: tree(l, u, w, z, g.uniform(.8, 1.3), ("#4aa53c", "#7cbf3e", "#d8902e")[int(g.integers(3))]))
    for u, w, z, r, cols in ((29.4, 2.9, 2.35, .26, ("#e6392e", "#ffd23e")), (33.6, 2.5, 2.05, .23, ("#2f8df0", "#ffffff")), (35.3, 3.4, 2.75, .28, ("#7a55d8", "#ffb03a")), (7.2, 3.0, 2.6, .24, ("#18b3a6", "#ffffff"))):
        k = 12; b = [(-.95, .32), (-.55, .72), (0., 1.), (.45, .92), (.8, .58), (1., .0)]                                      # striped balloons
        for i in range(k):
            a0, a1 = i * TAU / k, (i + 1) * TAU / k; V = [(u + r * q * math.cos(a), w + r * q * math.sin(a), z + r * h * 1.12) for h, q in b for a in (a0, a1)]
            l.add(V, [(2 * j, 2 * j + 1, 2 * j + 3) for j in range(5)] + [(2 * j, 2 * j + 3, 2 * j + 2) for j in range(5)], cols[i % 2])
        l.box(u, w, z - r * 1.75, z - r * 1.45, r * .34, r * .34, "#a8713a")
        for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            l.rod((u + a * r * .16, w + c * r * .16, z - r * 1.45), (u + a * r * .27, w + c * r * .27, z - r * 1.02), .003, "#5a4630", 0., 3)
    # night: a village with lights, a rocket that waits, a camp fire, pines
    for w in (2.6, 3.0, 3.4):
        for u in np.arange(38.4 + .1 * w, 41.6, .33):
            u = float(u + g.uniform(-.05, .05)); z = height(u, w)
            if z > .10 and free(u, w, .22):
                house(l, u, w, z, g.uniform(1.2, 1.5), walls_[int(g.integers(7))], roofs_[int(g.integers(4))], g.uniform(-.2, .2), True, 1 + int(g.integers(2)))
    scatter(37.2, LONG - .4, 2.3, 4.9, 70, .14, 1.3, lambda u, w, z: pine(l, u, w, z, g.uniform(.9, 1.5), z > 1.0))
    cu, cw = 43.1, 2.85; z = max(.15, height(cu, cw)); l.cone(cu, cw, z - .05, z + .03, .26, .24, "#b8bec8", 14); l.cone(cu, cw, z + .06, z + .50, .075, .085, "#ffffff", 12, .8); l.cone(cu, cw, z + .50, z + .74, .085, 0, "#e6392e", 12, .85); l.ball(cu, cw - .082, z + .40, .030, .012, .030, "#7fdcff", 10, 5, 1.)
    for i in range(3):
        a = -PI / 2 + i * TAU / 3; l.add([(cu + .07 * math.cos(a), cw + .07 * math.sin(a), z + .24), (cu + .17 * math.cos(a), cw + .17 * math.sin(a), z + .04), (cu + .07 * math.cos(a), cw + .07 * math.sin(a), z + .08)], [(0, 1, 2), (0, 2, 1)], "#e6392e", .8)
    for i in range(6):
        a = i * TAU / 6; l.ball(cu + .27 * math.cos(a), cw + .27 * math.sin(a), z + .03, .015, .015, .015, "#ffe08a", 6, 4, 1.)
    u, w = 38.1, 2.55; z = max(.05, height(u, w)); l.cone(u, w, z, z + .10, .035, 0, "#ff9a2e", 6, 1.); l.cone(u, w, z, z + .06, .022, 0, "#fff0a0", 6, 1.); l.ball(u, w, z, .15, .15, .012, "#c8662a", 12, 4, .55)
    # strings of light along the quays
    for a, b in ((15.9, 20.6), (38.4, 41.8)):
        for u in np.arange(a, b, .16):
            w = 2.33; l.ball(float(u), w, max(.12, height(float(u), w)) + .10, .010, .010, .010, "#ffe6a0", 5, 4, 1.)
    rails(l)
    l.out(t)


def rails(l):
    p = WAY; n = len(p); q = np.roll(p, -1, 0); d = q - np.roll(p, 1, 0); d /= np.linalg.norm(d, axis=1)[:, None]; s = np.stack([-d[:, 1], d[:, 0]], 1); hole = tunnel(); z = RAIL
    i = np.arange(n); j = (i + 1) % n
    for a, b, z0, z1, col in ((-.085, .085, z - .055, z - .012, "#8a7058"), (-.050, -.040, z - .012, z + .004, "#dfe6ea"), (.040, .050, z - .012, z + .004, "#dfe6ea")):
        A, B = p + s * a, p + s * b; V = np.concatenate([np.column_stack([A, np.full(n, z0)]), np.column_stack([B, np.full(n, z0)]), np.column_stack([B, np.full(n, z1)]), np.column_stack([A, np.full(n, z1)])]); T = []
        for u0, u1 in ((3, 2), (0, 3), (2, 1), (1, 0)):
            T += [np.stack([u0 * n + i, u1 * n + i, u1 * n + j], 1), np.stack([u0 * n + i, u1 * n + j, u0 * n + j], 1)]
        T = np.concatenate(T); P = V[T]; N = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); mid = P.mean(1); own = np.column_stack([p.repeat(1, 0), np.full(n, (z0 + z1) / 2)])
        k = np.tile(i, 8); c = own[k] + np.column_stack([s[k] * (a + b) / 2, np.zeros(len(k))]); wrong = (N * (mid - c)).sum(1) < 0; T[wrong] = T[wrong][:, ::-1]
        l.add(V, T, col)
    for k in range(0, n, 2):
        if not hole[k]:
            l.box(p[k, 0], p[k, 1], z - .014, z - .006, .035, .15, "#5e4630", math.atan2(d[k, 1], d[k, 0]))
    under = raw(p[:, 0], p[:, 1])
    for k in range(0, n, 5):                              # the viaduct over the water
        if under[k] < z - .16:
            yaw = math.atan2(d[k, 1], d[k, 0]); l.box(p[k, 0], p[k, 1], -.12, z - .05, .07, .12, "#c9b79c", yaw); l.box(p[k, 0], p[k, 1], z - .085, z - .05, .30, .13, "#d8c8ae", yaw)
    for k in range(n):                                    # a gate of stone where it goes into the mountain
        if hole[k] != hole[(k + 1) % n]:
            m = (k + 1) % n; yaw = math.atan2(d[k, 1], d[k, 0]); o = -1 if hole[m] else 1
            for r in range(3):
                e = p[k] + d[k] * o * (-.02 + .05 * r) * -1
                for a in np.linspace(0, PI, 8):
                    c = (e[0] + s[k, 0] * .155 * math.cos(a), e[1] + s[k, 1] * .155 * math.cos(a)); zz = z + .10 + .165 * math.sin(a)
                    l.box(*c, zz - .035, zz + .035, .055, .06, "#cdbfa8", yaw)
                for a in (-1, 1):
                    l.box(e[0] + s[k, 0] * .155 * a, e[1] + s[k, 1] * .155 * a, z - .25, z + .11, .055, .055, "#cdbfa8", yaw)


def table(t):
    """The front of it: a blue skirt with a wooden rim and a line of light, so that it stands like a great table behind the glass."""
    x = X0 + .34; y0, y1 = Y0 - .1, Y0 + LONG + .1
    t.box(x - .02, x + .04, y0, y1, FLOOR, SEA - .06, "gloss", "#15508f", 0); t.box(x - .07, x + .06, y0, y1, SEA - .07, SEA + .035, "wood", "#e2b984", .02); t.box(x - .04, x - .02, y0, y1, SEA - .12, SEA - .09, "glow", rgb("#7fdcff"), 0)
    for i in range(23):                                   # waves painted on the skirt
        y = y0 + .8 + i * 2.0
        if y < y1 - .6:
            t.pipe([(x - .024, y + a, FLOOR + .30 + .05 * math.sin(a * 6.5)) for a in np.linspace(0, 1.45, 18)], .014, "paint", "#7fdcff", 5)


# --------------------------------------------------------------------------- what moves (each along its own +x, standing on z = 0)
def train(k):
    l = Little(); red, dark, gold = "#e0342a", "#23272e", "#ffc93a"
    for x in (-.14, -.02, .10):
        for s in (-1, 1):
            l.cone(0, 0, 0, 0, 0, 0, dark, 3) if 0 else l.ball(x, s * .052, .034, .034, .012, .034, dark if k else "#3a3f48", 10, 5)
    if k == 0:
        l.box(0, 0, .035, .065, .42, .11, dark); l.box(-.13, 0, .06, .21, .13, .115, red); l.box(-.13, 0, .21, .225, .16, .135, gold); l.box(-.13, -.0585, .125, .185, .07, .004, "#bfe6f7", 0., .9); l.box(-.13, .0585, .125, .185, .07, .004, "#bfe6f7", 0., .9)
        n = 12
        for x0, x1, r, c in ((-.07, .15, .050, red), (.15, .175, .053, gold), (.03, .045, .0525, gold)):                       # the boiler
            a = np.arange(n) * TAU / n; V = [(x, r * math.cos(q), .118 + r * math.sin(q)) for x in (x0, x1) for q in a] + [(x1, 0, .118)]; i = np.arange(n); j = (i + 1) % n
            l.add(V, np.concatenate([np.stack([i, j, n + j], 1), np.stack([i, n + j, n + i], 1), np.stack([n + i, n + j, np.full(n, 2 * n)], 1)]), c)
        l.cone(.11, 0, .16, .225, .017, .017, dark, 10); l.cone(.11, 0, .225, .25, .020, .034, gold, 10); l.ball(.03, 0, .172, .022, .022, .022, gold, 10, 6); l.ball(.182, 0, .118, .014, .014, .014, "#fff6c8", 8, 5, 1.)
        l.add([(.21, -.055, .065), (.21, .055, .065), (.26, 0, .02), (.21, -.055, .02), (.21, .055, .02)], [(0, 1, 2), (0, 2, 3), (1, 4, 2), (3, 2, 4)], gold)
    else:
        c = ("#ffc928", "#2f8df0", "#5fbf3f")[k - 1]; l.box(0, 0, .035, .06, .38, .10, dark)
        if k < 3:
            l.box(0, 0, .06, .175, .36, .118, c); l.box(0, 0, .175, .195, .39, .132, "#fff6e4")
            for x in (-.12, -.04, .04, .12):
                for s in (-1, 1):
                    l.box(x, s * .0605, .105, .155, .05, .004, "#ffe6a4", 0., 1.)
        else:                                             # presents in an open wagon
            l.box(0, 0, .06, .10, .36, .118, c)
            for x, w, h, q in ((-.12, .075, .09, "#e6392e"), (-.03, .08, .065, "#ffc928"), (.055, .07, .10, "#7a55d8"), (.13, .065, .06, "#ee4f9c")):
                l.box(x, 0, .09, .10 + h, w, w, q); l.box(x, 0, .101 + h, .104 + h, w + .004, .014, "#ffffff"); l.box(x, 0, .101 + h, .104 + h, .014, w + .004, "#ffffff")
    return l


def hull(l, long, wide, deep, high, col, stem=.25, line="#ffffff"):
    x = np.linspace(-long / 2, long / 2, 15); half = [wide / 2 * (1 - max(0, (abs_ - (1 - stem)) / stem) ** 1.8) if v > 0 else wide / 2 * (1 - .25 * max(0, (abs_ - .85) / .15) ** 2) for v in x for abs_ in [abs(v) / (long / 2)]]
    for z0, z1, c, f0, f1 in ((-deep, high * .30, line, .72, .92), (high * .30, high, col, .92, 1.)):
        for s in (-1, 1):
            V = [(v, s * h * f, z) for v, h in zip(x, half) for z, f in ((z0, f0), (z1, f1))]
            T = [q for i in range(14) for q in ((2 * i, 2 * i + 2, 2 * i + 3), (2 * i, 2 * i + 3, 2 * i + 1))]; l.add(V, T if s < 0 else [q[::-1] for q in T], c)
        V = [(x[0], s * half[0] * f, z) for z, f in ((z0, f0), (z1, f1)) for s in (-1, 1)]; l.add(V, [(0, 2, 3), (0, 3, 1)], c)
    V = [(v, s * h, high - .004) for v, h in zip(x, half) for s in (-1, 1)]; l.add(V, [q for i in range(14) for q in ((2 * i, 2 * i + 2, 2 * i + 3), (2 * i, 2 * i + 3, 2 * i + 1))], "#e8c890")


def ship(k):
    l = Little()
    if k == 0:                                            # his own: Icoon van de Zee
        hull(l, 1.05, .20, .05, .13, "#ffffff", .30, "#1f5fae")
        for i, (a, b, w, c) in enumerate(((-.47, .33, .185, "#ffffff"), (-.46, .30, .178, "#ffffff"), (-.45, .27, .170, "#ffffff"), (-.44, .22, .160, "#ffffff"))):
            z = .13 + i * .040; l.box((a + b) / 2, 0, z, z + .036, b - a, w, c)
            for x in np.arange(a + .03, b - .02, .034):
                for s in (-1, 1):
                    l.box(float(x), s * (w / 2 + .001), z + .010, z + .027, .021, .003, "#ffe9b0" if int(x * 100) % 3 else "#2a6db4", 0., 1. if int(x * 100) % 3 else 0.)
        z = .29; l.box(.235, 0, z - .03, z + .025, .06, .21, "#ffffff"); l.box(.268, 0, z - .008, z + .015, .004, .20, "#1f4f80"); l.box(-.02, 0, z, z + .006, .36, .13, "#38c4e6", 0., .95)
        l.cone(-.30, 0, z, z + .13, .040, .034, "#1f5fae", 12); l.cone(-.30, 0, z + .13, z + .15, .034, .034, "#ffc928", 12)
        for q, c in ((0., "#ff8a1f"), (1.6, "#ee4f9c"), (3.2, "#5fbf3f")):                                                                # its slides
            p = [(-.16 - .085 * i / 10 * 1.4 + .035 * math.cos(q + i * .9), .045 * math.sin(q + i * .9), z + .13 - .010 * i) for i in range(12)]
            for a, b in zip(p, p[1:]):
                l.rod(a, b, .010, c, 0., 5)
        for i, c in enumerate(("#e6392e", "#ff8a1f", "#ffc928", "#5fbf3f", "#2f8df0", "#7a55d8")):
            l.box(.40 - .012 * i, 0, .105 - 0 * i, .108, .010, .12, c)
        for i in range(12):                               # flags from bow to stern
            x = .46 - i * .075; zz = .16 + .19 * math.sin(min(1., (i + 1) / 6) * PI / 2) + .02 * (i % 2); l.add([(x, 0, zz + .03), (x - .035, 0, zz + .03), (x - .018, 0, zz)], [(0, 1, 2), (0, 2, 1)], ("#e6392e", "#ffc928", "#2f8df0", "#5fbf3f")[i % 4])
    else:                                                 # a friend's: a little pirate ship
        hull(l, .80, .24, .05, .15, "#9a5a2c", .34, "#5e3418"); l.box(-.30, 0, .15, .24, .19, .19, "#b06a34"); l.box(-.30, 0, .24, .25, .21, .205, "#ffc93a"); l.box(-.397, 0, .17, .215, .005, .12, "#ffe08a", 0., 1.); l.box(.27, 0, .15, .185, .13, .12, "#b06a34")
        for x, h, w in ((-.22, .50, .23), (.0, .62, .30), (.20, .48, .22)):
            l.rod((x, 0, .13), (x, 0, h), .009, "#7a4a26", 0., 6)
            for a, b, f in ((.0, .46, 1.), (.50, .86, .72)):
                z0, z1 = .20 + (h - .20) * a, .20 + (h - .20) * b; q = np.linspace(-.5, .5, 7); V = [(x + .045 * math.cos(v * PI) + .008, v * w * f, z) for v in q for z in (z0, z1)]; T = [r for i in range(6) for r in ((2 * i, 2 * i + 2, 2 * i + 3), (2 * i, 2 * i + 3, 2 * i + 1))]
                for i in range(6):
                    l.add(V[2 * i:2 * i + 4], [(0, 2, 3), (0, 3, 1), (0, 3, 2), (0, 1, 3)], "#e6392e" if i % 2 else "#fff6e4")
        l.rod((.38, 0, .15), (.52, 0, .23), .008, "#7a4a26", 0., 6); l.add([(0, 0, .70), (-.10, 0, .675), (0, 0, .64)], [(0, 1, 2), (0, 2, 1)], "#23272e"); l.rod((0, 0, .60), (0, 0, .70), .004, "#7a4a26")
        for x in (-.12, -.02, .08):
            for s in (-1, 1):
                l.ball(x, s * .121, .10, .016, .006, .016, "#ffc93a", 8, 5)
    return l


def wake():
    """Two white lines that part behind a ship."""
    l = Little()
    for s in (-1, 1):
        p = [(.40 - 1.15 * q, s * (.03 + .17 * q ** .8), .004) for q in np.linspace(0, 1, 9)]
        V = [(x, y + d * s * (.010 + .030 * (1 - i / 8)), z) for i, (x, y, z) in enumerate(p) for d in (0, 1)]; T = [r for i in range(8) for r in ((2 * i, 2 * i + 2, 2 * i + 3), (2 * i, 2 * i + 3, 2 * i + 1))]
        l.add(V, T + [r[::-1] for r in T], "#eafcff", .92)
    return l


def make(p, out):
    t = p["TerminalWereld"]; sky(t); ground(t); things(t); table(t)
    for k in range(4):
        train(k).out(p["WereldTrein%d" % k], False)
    for k in range(2):
        ship(k).out(p["WereldSchip%d" % k], False)
    wake().out(p["WereldGolf"], False)


def write(path):
    """The way of the train for the game: points at even steps, in the ship's places."""
    p = WAY; q = np.vstack([p, p[:1]]); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))]); n = int(s[-1] / .22); e = np.linspace(0, s[-1], n, endpoint=False)
    u, w = np.interp(e, s, q[:, 0]), np.interp(e, s, q[:, 1]); inside = np.interp(e, s, np.append(tunnel(), tunnel()[0]).astype(float)) > .5
    r = ["// Made by Tools/ship/wereld.py: the way of the little train behind the window of the terminal (places of the ship), and where it runs inside a mountain. Do not change by hand.", "#pragma once", "namespace island {",
         "inline constexpr double WereldLong=%.4f, WereldRail=%.3f, WereldSea=%.3f, WereldFrom=%.3f, WereldTo=%.3f, WereldLane[2]={%.3f,%.3f};" % (s[-1], SEA + RAIL, SEA, Y0, Y0 + LONG, X0 + LANES[0], X0 + LANES[1]),
         "inline constexpr double WereldFire[3]={%.3f,%.3f,%.3f};      // the mouth of the volcano" % (X0 + 3.75, Y0 + 26.3, SEA + 2.0),
         "inline constexpr float WereldWay[][3]={"]
    for i in range(0, n, 6):
        r.append("    " + "".join("{%.3ff,%.3ff,%d}," % (X0 + w[j], Y0 + u[j], inside[j]) for j in range(i, min(n, i + 6))))
    r += ["};", "inline constexpr int WereldPoints=sizeof(WereldWay)/sizeof(WereldWay[0]);", "}"]
    Path(path).write_text("\n".join(r) + "\n", encoding="ascii"); print("way of %.1f m, %d points, %d%% in the mountains" % (s[-1], n, 100 * inside.mean()))


if __name__ == "__main__":
    write(sys.argv[1] if len(sys.argv) > 1 else str(Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandWereldSpoor.inl"))
