"""Hedges, balls of box, grasses: real leaves as geometry (Nanite draws them), no see-through cards."""
import math
import numpy as np
from kit import lin, put, prop, mix


def leaves(k, P, N, size, col, seed=1, var=.35, lift=.5, mat="Leaf"):
    """One folded leaf per point, lying roughly along the surface."""
    g = np.random.default_rng(seed); n = len(P); P = np.asarray(P, float); N = np.asarray(N, float)
    N = N + g.normal(0, .45, (n, 3)); N /= np.linalg.norm(N, axis=1)[:, None]
    t = g.normal(0, 1, (n, 3)); t -= N * (t * N).sum(1)[:, None]; t /= np.linalg.norm(t, axis=1)[:, None]
    t = t * (1 - lift * .5) + N * lift * .5 + np.array([0, 0, .15]); t /= np.linalg.norm(t, axis=1)[:, None]
    s = np.cross(N, t); s /= np.linalg.norm(s, axis=1)[:, None]
    L = size * g.uniform(.7, 1.3, n)[:, None]; W = L * .42
    a = P - t * L * .1; tip = a + t * L; m = a + t * L * .45
    V = np.stack([a, m + s * W * .5 + N * W * .18, tip, m - s * W * .5 + N * W * .18], 1).reshape(-1, 3)
    up = np.cross(t, s); up *= np.sign((up * N).sum(1))[:, None]
    NN = np.repeat(up * .6 + N * .6, 4, 0); NN /= np.linalg.norm(NN, axis=1)[:, None]
    c = np.array(lin(col)); f = g.uniform(1 - var, 1 + var, n)[:, None]; h = g.uniform(-.12, .12, n)[:, None]
    C = np.repeat(np.clip(c * f * (1 + np.concatenate([h * 1.6, h * .2, -h], 1)), 0, 1), 4, 0)
    i = np.arange(n)[:, None] * 4
    k._push(mat, V, NN, np.tile([(0, 0), (.02, .02), (0, .04), (-.02, .02)], (n, 1)), C, i + np.array([[0, 1, 2, 3]]), None)


def hedge(k, P, x0, x1, y0, y1, h, z=0., col="#3f6b2c", dens=162, seed=None, solid=True, size=.094):
    g = np.random.default_rng(seed or int(abs(x0 * 7 + y0 * 13 + x1) * 10) + 3)
    k.box(x0 + .07, x1 - .07, y0 + .07, y1 - .07, z, z + h - .06, "Turf", mix(col, "#16240e", .45), 0)
    faces = [((x0, x1), (y0, y1), None, (0, 0, 1)), ((x0, x1), None, (z, z + h), (0, -1, 0)), ((x0, x1), None, (z, z + h), (0, 1, 0)), (None, (y0, y1), (z, z + h), (-1, 0, 0)), (None, (y0, y1), (z, z + h), (1, 0, 0))]
    Pn, Nn = [], []
    for a, b, c, n in faces:
        A = (a[1] - a[0] if a else 1) * (b[1] - b[0] if b else 1) * (c[1] - c[0] if c else 1); m = int(A * dens * (1.25 if c is None else 1))
        p = np.empty((m, 3))
        p[:, 0] = g.uniform(*a, m) if a else (x0 if n[0] < 0 else x1); p[:, 1] = g.uniform(*b, m) if b else (y0 if n[1] < 0 else y1); p[:, 2] = g.uniform(*c, m) if c else z + h
        wob = .035 * np.sin(p[:, 0] * 2.1 + p[:, 2] * 3) * np.cos(p[:, 1] * 2.3 + 1) - g.uniform(0, .05, m)
        Pn.append(p + np.array(n) * wob[:, None]); Nn.append(np.broadcast_to(n, (m, 3)))
    leaves(k, np.concatenate(Pn), np.concatenate(Nn), size, col, seed=int(g.integers(1e6)))
    if solid:
        P.slab(x0, x1, y0, y1, z - .1, z + h, "hedge")


def ball(k, x, y, z, r, col="#4a7a32", dens=380, seed=5, size=.058):
    g = np.random.default_rng(seed); n = int(4 * math.pi * r * r * dens); v = g.normal(0, 1, (n, 3)); v /= np.linalg.norm(v, axis=1)[:, None]
    v = v[v[:, 2] > -.75]; k.ball(x, y, z, r * .93, mat="Turf", col=mix(col, "#16240e", .45), n=20, m=10)
    leaves(k, np.array([x, y, z]) + v * r * g.uniform(.95, 1.04, len(v))[:, None], v, size, col, seed=seed)


def grass(k, x, y, z, r=.35, h=.7, n=70, col="#7c8f4a", seed=1, plume=None):
    """A clump of ornamental grass."""
    g = np.random.default_rng(seed); a = g.uniform(0, math.tau, n); out = g.uniform(.25, 1., n) ** .8; H = h * g.uniform(.7, 1.15, n); w = .006 + .004 * g.random(n)
    d = np.stack([np.cos(a), np.sin(a), 0 * a], 1); s = np.stack([-np.sin(a), np.cos(a), 0 * a], 1); base = np.array([x, y, z]) + d * (r * .22 * g.random(n))[:, None]
    ts = np.array([0, .4, .75, 1.]); V = []
    for t in ts:
        c = base + d * (r * 1.5 * out * t ** 2)[:, None] + np.array([0, 0, 1.]) * (H * (t - .28 * out * t ** 3))[:, None]; ww = (w * (1 - .85 * t))[:, None]
        V += [c - s * ww, c + s * ww]
    V = np.stack(V, 1); N = np.repeat((d * -.3 + np.array([0, 0, .9]))[:, None], 8, 1)
    c = np.array(lin(col)); C = np.repeat((c * g.uniform(.65, 1.3, n)[:, None])[:, None], 8, 1) * np.repeat(np.array([.55, .85, 1.05, 1.2]), 2)[None, :, None]
    i = np.arange(n)[:, None, None] * 8; q = np.array([[0, 1, 3, 2], [2, 3, 5, 4], [4, 5, 7, 6]])[None] + i
    k._push("Leaf", V.reshape(-1, 3), N.reshape(-1, 3), np.zeros((n * 8, 2)), np.clip(C, 0, 1).reshape(-1, 3), q.reshape(-1, 4), None)
    if plume:
        for j in range(max(3, n // 12)):
            p0 = base[j]; b = g.uniform(.1, .5); top = p0 + d[j] * r * b + np.array([0, 0, h * g.uniform(1.15, 1.5)])
            k.tube([p0, (p0 + top) / 2 + d[j] * .02, top], .003, "Leaf", col, 5); k.ball(*(top + np.array([0, 0, .06])), .018, .018, .1, "Leaf", plume, 8, 6)


def bloom(k, x, y, z, h, col, seed=1, heads=6):
    """A flowering clump: pointed leaves and open flowers."""
    g = np.random.default_rng(seed); n = 46; a, r = g.uniform(0, math.tau, n), h * .55 * np.sqrt(g.uniform(0, 1, n)); Q = np.stack([x + r * np.cos(a), y + r * np.sin(a), z + h * g.uniform(.1, .6, n)], 1); N = np.stack([np.cos(a) * .7, np.sin(a) * .7, 0 * a + .8], 1); leaves(k, Q, N, h * .34, "#4d7d38", seed, .3, .9); C0 = np.array(lin(col))
    for i in range(heads):
        b, q = g.uniform(0, math.tau), h * .6 * math.sqrt(g.uniform(0, 1)); c = np.array([x + q * math.cos(b), y + q * math.sin(b), z + h * g.uniform(.75, 1.1)]); u = np.array([math.cos(b) * .45, math.sin(b) * .45, 1.]); u /= np.linalg.norm(u); s = np.cross(u, (1., 0, 0)); s /= np.linalg.norm(s); t = np.cross(u, s); R = h * g.uniform(.15, .21); V, NN, K, F = [], [], [], []
        for p in range(7):
            e = math.tau * p / 7 + b; d = s * math.cos(e) + t * math.sin(e); w = s * -math.sin(e) + t * math.cos(e); V += [c, c + d * R * .6 - w * R * .26 + u * R * .12, c + d * R + u * R * .06, c + d * R * .6 + w * R * .26 + u * R * .12]; NN += [u] * 4; K += [C0 * .7, C0, C0 * 1.05, C0]; F.append([p * 4 + j for j in range(4)])
        k._push("Leaf", np.array(V), np.array(NN), np.zeros((len(V), 2)), np.clip(np.array(K), 0, 1), np.array(F), None); k.ball(*(c + u * R * .1), R * .2, mat="Leaf", col="#e0a52a", n=7, m=4)


def bed(k, P, x0, x1, y0, y1, z, seed=1, kinds=("grass", "ball", "fern", "cala"), step=.75, curb=True, tall=1.):
    """Planting bed: bark, edge and a loose mix of plants."""
    g = np.random.default_rng(seed)
    k.box(x0, x1, y0, y1, z - .1, z + .05, "Rock", "#4a3526", .01)
    if curb:
        for a in ((x0 - .05, x1 + .05, y0 - .05, y0), (x0 - .05, x1 + .05, y1, y1 + .05), (x0 - .05, x0, y0, y1), (x1, x1 + .05, y0, y1)):
            k.box(*a, z - .1, z + .1, "Metal", "#4a4d50", .006)
    nx, ny = max(1, int((x1 - x0) / step)), max(1, int((y1 - y0) / step))
    for i in range(nx):
        for j in range(ny):
            x, y = x0 + (i + .5 + g.uniform(-.25, .25)) * (x1 - x0) / nx, y0 + (j + .5 + g.uniform(-.25, .25)) * (y1 - y0) / ny; kd = kinds[int(g.integers(len(kinds)))]; s = int(g.integers(1e6)); yaw = g.uniform(0, 6.3)
            if kd == "grass":
                grass(k, x, y, z + .04, .34 * tall, .62 * tall * g.uniform(.8, 1.2), 64, ("#8a9a55", "#6f8a45", "#9aa06a")[s % 3], s, plume="#d8c79a" if s % 2 else None)
            elif kd == "ball":
                r = g.uniform(.2, .34) * tall; ball(k, x, y, z + r * .75, r, ("#4a7a32", "#3e6a3a", "#5b8640")[s % 3], seed=s)
            elif kd == "fern":
                put(k, "fern_02_" + "bc"[s % 2], x, y, z + .03, yaw, g.uniform(.9, 1.4) * tall)
            elif kd == "cala":
                put(k, "calathea_orbifolia_01_" + "ab"[s % 2], x, y, z + .03, yaw, g.uniform(1.2, 1.7) * tall)
            elif kd == "anth":
                put(k, "anthurium_botany_01_" + "abcd"[s % 4], x, y, z + .03, yaw, g.uniform(1., 1.5) * tall)
            elif kd == "flower":
                for q in range(3):
                    bloom(k, x + g.uniform(-.22, .22), y + g.uniform(-.22, .22), z + .04, g.uniform(.2, .3) * tall, ("#f2b933", "#e8622e", "#f4efe2", "#e88aa8")[(s + q) % 4], s % 997 + q)
            elif kd == "peri":
                for q in range(3):
                    bloom(k, x + g.uniform(-.22, .22), y + g.uniform(-.22, .22), z + .04, g.uniform(.26, .38) * tall, ("#7b6ad0", "#5a7ae0", "#f4f1fa", "#b06ad0")[(s + q) % 4], s % 991 + q, 9)


def pot(k, x, y, z, r=.3, h=.55, col="#3b3e40", plant="pachira_aquatica_01_d", scale=1.2, yaw=0., mat="Plain", taper=.8):
    """Round planter with a plant."""
    k.lathe([(0, z), (r * taper, z), (r, z + h - .02), (r, z + h), (r - .03, z + h), (r - .04, z + h - .05), (0, z + h - .05)], mat, col, 32, x=x, y=y, crease=40)
    k.lathe([(r - .035, z + h - .045), (r * .5, z + h - .02), (0, z + h - .015)], "Rock", "#463425", 20, x=x, y=y)
    if plant:
        put(k, plant, x, y, z + h - .05, yaw, scale)
