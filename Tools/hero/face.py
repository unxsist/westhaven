"""The head: one clean sculpt (base/head.npz, Blender Studio, CC0) reshaped into every face of the game.

Head space: metres, looking at -Y, up +Z, +X the figure's left, the origin on the cut of the neck. An untouched head has its chin at
z 0.10, its eyes at 0.218 and its crown at 0.376. face(**shape) gives the reshaped mesh with its landmarks.
"""
import os

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
C0 = np.array([2.082951, 0.0, 0.512559])
EYE = np.array([0.0440, -0.0932, 0.2157])

# what a face can be. The first set is the hero's: a young child.
CHILD = dict(eye=1.18, eye_out=0.0030, eye_down=0.005, eye_open=1.0, lower=0.93, jaw=0.98, chin=0.85, nose=0.74, nose_up=0.003, nose_w=0.85, lips=0.62, mouth_w=1.08, smile=1.0,
             cheek=1.5, skull=1.05, ear=0.92, neck=0.80, brow_soft=1.0, age=0.0, long=1.0, nose_len=1.0,
             soft=1.0, muzzle=0.021, lip_in=0.0010, lips_out=0.30, philtrum=1.0, pout=0.0045, part=0.0004)
WOMAN = dict(CHILD, eye=1.10, eye_down=0.001, lower=0.96, jaw=0.93, chin=0.95, nose=0.76, lips=0.86, mouth_w=1.06, smile=0.9, cheek=0.5, skull=1.0, ear=0.88, neck=0.86, brow_soft=0.8, soft=0.6, muzzle=0.004, lip_in=0.0, lips_out=0.55, philtrum=0.4, pout=0.0015)
# Larger eyes, a smile and fuller cheeks: from three metres away the men looked cross.
MAN = dict(CHILD, eye=1.15, eye_down=0.002, lower=1.03, jaw=1.06, chin=1.12, nose=1.0, nose_up=0.002, nose_w=1.0, lips=0.74, mouth_w=1.10, smile=1.7, cheek=0.85, skull=1.0, ear=1.0, neck=1.05,
           brow_soft=0.7, soft=0.3, muzzle=0.002, lip_in=0.0, lips_out=0.6, philtrum=0.2, pout=0.0)


def _g(d2, s):
    return np.exp(-d2 / (2 * s * s))


def _sm(x):
    x = np.clip(x, 0.0, 1.0)
    return x * x * (3 - 2 * x)


_cache = {}


def base(name="head"):
    if name not in _cache:
        z = np.load(os.path.join(HERE, "base", name + ".npz"))
        _cache[name] = {k: z[k] for k in z.files}
    return _cache[name]


def face(**kw):
    """Returns dict: V, counts, flat, uv, fs (face sets), eyes (centres), eye_r, and landmarks in head space."""
    o = dict(CHILD)
    o.update(kw)
    b = base()
    V = b["V"].astype(np.float64) - C0
    fs = b["fs"]
    counts = b["n"].astype(np.int32)
    flat = b["f"].astype(np.int32)
    st = np.concatenate([[0], np.cumsum(counts)[:-1]])
    vs = {}
    loop_fs = np.repeat(fs, counts)
    for s in np.unique(fs):
        vs[int(s)] = np.unique(flat[loop_fs == s])
    inner = np.zeros(len(V), bool)            # the mouth's bag, which must not follow the cheeks
    inner[vs[49]] = True
    lipset = np.zeros(len(V), bool)
    lipset[np.concatenate([vs[47], vs[48]])] = True
    P = V.copy()
    ax = np.abs(P[:, 0])
    sx = np.sign(P[:, 0])
    front = _sm((-P[:, 1] + 0.005) / 0.08)

    def at(c, s, stretch=(1, 1, 1)):
        d = (np.stack([ax, P[:, 1], P[:, 2]], 1) - np.asarray(c)) / np.asarray(stretch)
        return _g((d * d).sum(1), s)

    def move(w, v):
        P[:, 0] += w * sx * v[0]
        P[:, 1] += w * v[1]
        P[:, 2] += w * v[2]

    # --- the lower face: shorter (a child) or longer, the jaw narrower or broader
    zc = 0.196
    low = _sm((zc - P[:, 2]) / 0.05) * _sm((P[:, 2] - 0.035) / 0.06)
    P[:, 2] += (zc - P[:, 2]) * (1 - o["lower"]) * _sm((zc - P[:, 2]) / 0.03) * _sm((P[:, 2] - 0.02) / 0.05)
    P[:, 0] *= 1 + (o["jaw"] - 1) * low
    ax = np.abs(P[:, 0])
    # --- the skull: rounder and larger above the eyes
    up = _sm((P[:, 2] - 0.21) / 0.10)
    P[:, 0] *= 1 + (o["skull"] - 1) * up
    P[:, 1] = -0.02 + (P[:, 1] + 0.02) * (1 + (o["skull"] - 1) * up)
    P[:, 2] = 0.23 + (P[:, 2] - 0.23) * (1 + (o["skull"] - 1) * 0.6 * up)
    # --- brow ridge, softer for a child
    move(at((0.035, -0.135, 0.255), 0.018, (2.0, 1, 1)) * o["brow_soft"], (0, 0.004, 0.0015))
    # --- the chin
    cz = zc + (0.112 - zc) * o["lower"]
    move(at((0.0, -0.125, cz), 0.020, (1.4, 1, 1)) * (o["chin"] - 1), (0.0, -0.016, -0.010))
    # --- the eyes: the lids grow with the ball
    e0 = EYE + np.array([0, 0, 0])
    e1 = e0 + np.array([o["eye_out"], 0.0, -o["eye_down"]])
    for s in (-1, 1):
        c = e0 * np.array([s, 1, 1])
        c1 = e1 * np.array([s, 1, 1])
        d = P - c
        r = np.sqrt((d[:, 0] / 1.15) ** 2 + (d[:, 1] / 1.4) ** 2 + d[:, 2] ** 2)
        w = (1 - _sm((r - 0.038) / 0.034)) * _sm((P[:, 0] * s - 0.004) / 0.022)
        # a face set belongs to the socket: follow fully
        sock = np.zeros(len(V), bool)
        sock[np.concatenate([vs[27], vs[28], vs[37]])] = True
        w = np.where(sock & (P[:, 0] * s > 0), np.maximum(w, 0.0), w)
        Q = c1 + d * o["eye"]
        P += (Q - P) * w[:, None]
    er = 0.0372 * o["eye"]
    # --- no pouches: the skin between the eyes and the cheeks relaxes after the eyes have grown
    soft = np.zeros(len(V))
    for s in (-1, 1):
        d = P - e1 * np.array([s, 1, 1])
        r = np.sqrt((d[:, 0] / 1.15) ** 2 + (d[:, 1] / 1.5) ** 2 + d[:, 2] ** 2) / o["eye"]
        soft = np.maximum(soft, _sm((r - 0.026) / 0.012) * (1 - _sm((r - 0.060) / 0.030)) * _sm((0.012 - d[:, 2]) / 0.02))
    soft = soft * (~inner) * (~lipset) * front * o["soft"]
    P = _relax(P, soft, counts, flat, 14)
    # --- the muzzle: lips and the skin around them further back in a young face
    d = np.stack([P[:, 0] / 1.5, P[:, 1] + 0.135, P[:, 2] - (zc + (0.1385 - zc) * o["lower"])], 1)
    P[:, 1] += o["muzzle"] * _g((d * d).sum(1), 0.022) * (~inner | lipset)
    # --- the nose: what stands out from the face without one, made smaller, rounder and a little up
    nc = np.array([0.0, -0.128, zc + (0.170 - zc) * o["lower"] + 0.002])
    reg = np.zeros(len(V))
    reg[vs[45]] = 1.0
    reg = (_smooth_vert(reg, counts, flat, 3) > 0.02) & ~inner & ~lipset
    flatP = _fill(P, reg, counts, flat)
    D = P - flatP
    k = np.array([o["nose"] * o["nose_w"], o["nose"], o["nose"]])
    Q = flatP + D * k
    Q[:, 2] += o["nose_up"] * _sm(-D[:, 1] / 0.03)
    P = np.where(reg[:, None], Q, P)
    nc = P[vs[45]][np.argmin(P[vs[45]][:, 1])]
    # --- the mouth: thinner lips, wider, the corners up
    mz = zc + (0.1385 - zc) * o["lower"]
    lw = _smooth_vert(lipset.astype(float), counts, flat, 2)
    P[:, 2] += (mz - P[:, 2]) * (1 - o["lips"]) * lw
    P[:, 1] += (0.0045 * (1 - o["lips"]) + o["lip_in"]) * lw
    mask = _g((P[:, 2] - mz) ** 2, 0.016) * front
    P[:, 0] *= 1 + (o["mouth_w"] - 1) * mask
    # --- no beak: the middle of the upper lip relaxes into the skin above it
    outer = (~inner) & (P[:, 1] < -0.118)
    d = np.stack([P[:, 0] / 1.7, (P[:, 2] - mz - 0.0085) / 1.0], 1)
    P = _relax(P, _g((d * d).sum(1), 0.0085) * outer * o["philtrum"], counts, flat, 26)
    ax = np.abs(P[:, 0])
    # how far the lips stand out from the face around them
    ring = (~lipset) & (~inner) & (ax < 0.058) & (np.abs(P[:, 2] - mz) < 0.030) & (np.abs(P[:, 2] - mz) > 0.013) & (P[:, 1] < -0.09) & (reg == 0)
    M_ = lambda x, z: np.stack([np.ones_like(x), x * x, x ** 4 * 100, z, z * z * 30], 1)  # noqa: E731
    co = np.linalg.lstsq(M_(P[ring, 0], P[ring, 2] - mz), P[ring, 1], rcond=None)[0]
    lv = np.flatnonzero(lipset)
    xb = np.arange(0, ax[lv].max() - 0.002, 0.005)
    out = np.array([(M_(np.array([x]), np.zeros(1)) @ co)[0] - P[lv[np.abs(ax[lv] - x) < 0.005], 1].min() for x in xb])
    out = np.maximum(np.convolve(np.pad(out, 1, mode="edge"), [0.25, 0.5, 0.25], "valid") - 0.0012, 0)
    wz = 1 - _sm((np.abs(P[:, 2] - mz) - 0.009) / 0.016)
    P[:, 1] += np.interp(ax, np.append(xb, xb[-1] + 0.012), np.append(out, 0.0)) * (1 - o["lips_out"]) * wz * _sm((-P[:, 1] - 0.05) / 0.05)
    corner = _g((P[:, 2] - mz) ** 2, 0.014) * front
    t = np.clip(ax / 0.034, 0, 1.6)
    lift = np.where(t < 1, t * t, np.exp(-((t - 1) / 0.45) ** 2))
    P[:, 2] += o["smile"] * 0.0085 * lift * corner
    P[:, 1] += o["smile"] * 0.0030 * lift * corner
    P[:, 2] -= o["smile"] * 0.0012 * _g(ax ** 2, 0.016) * corner
    # --- the mouth closes: the lower lip comes up to the upper one
    ax = np.abs(P[:, 0])
    u_, l_ = vs[47], vs[48]
    u_, l_ = u_[P[u_, 1] < -0.112], l_[P[l_, 1] < -0.112]
    xb = np.arange(0, ax[l_].max() - 0.004, 0.004)
    gap = np.array([P[u_[np.abs(ax[u_] - x) < 0.005], 2].min() - P[l_[np.abs(ax[l_] - x) < 0.005], 2].max() for x in xb])
    gap = np.clip(np.convolve(np.pad(gap, 1, mode="edge"), [0.25, 0.5, 0.25], "valid") - o["part"], 0, 0.008)
    wl = np.zeros(len(P))
    wl[vs[48]] = 1
    below = (1 - _sm((mz - 0.004 - P[:, 2]) / 0.030)) * (P[:, 2] < mz + 0.004) * (~inner) * (~lipset)
    wl = np.maximum(wl, below) * _sm((-P[:, 1] - 0.075) / 0.035)
    P[:, 2] += np.interp(ax, np.append(xb, xb[-1] + 0.014), np.append(gap, 0.0)) * wl
    d = np.stack([P[:, 0] / 1.8, (P[:, 2] - mz + 0.008)], 1)
    P[:, 1] += o["pout"] * _g((d * d).sum(1), 0.0095) * _sm((-P[:, 1] - 0.075) / 0.035)
    # --- round cheeks, pushed up by the smile
    chz = zc + (0.166 - zc) * o["lower"]
    move(at((0.052, -0.095, chz), 0.019) * (~inner) * o["cheek"], (0.0035, -0.0075, 0.002))
    if o["age"]:          # cheeks fall in a little, pouches under the eyes
        move(at((0.052, -0.095, chz - 0.006), 0.017) * (~inner) * o["age"], (-0.003, 0.005, 0.0))
        move(at((0.044, -0.128, e1[2] - 0.032), 0.007, (2.2, 1, 1)) * o["age"], (0.0, -0.003, 0.0))
    # --- ears
    ear = np.zeros(len(V))
    ear[vs[29]] = 1.0
    ws = _smooth_vert(ear, counts, flat, 3)
    c = np.array([0.094, 0.0, 0.200])
    for s in (-1, 1):
        m = (P[:, 0] * s > 0.05)
        cc = c * np.array([s, 1, 1])
        P[m] += ((cc + (P[m] - cc) * o["ear"]) - P[m]) * ws[m, None]
        P[m, 0] -= s * 0.006 * ws[m] * _sm((np.abs(P[m, 0]) - 0.1) / 0.03)
    # --- the neck
    nk = 1 - _sm((P[:, 2] - 0.060) / 0.055)
    back = 0.010
    f = 1 + (o["neck"] - 1) * nk
    nin = nk * (~inner)
    P[:, 0] = P[:, 0] * (1 + (o["neck"] - 1) * nin)
    P[:, 1] = back + (P[:, 1] - back) * (1 + (o["neck"] - 1) * nin)
    del f
    P[:, 2] = 0.2 + (P[:, 2] - 0.2) * 1.0
    P *= 1.0
    if o["long"] != 1.0:
        P[:, 2] = 0.2 + (P[:, 2] - 0.2) * o["long"]
    P[:, 0] = 0.5 * (P[:, 0] + P[:, 0])
    return dict(V=P, counts=counts, flat=flat, uv=b["uv"], fs=fs, vs=vs, inner=inner, eyes=np.array([e1 * [1, 1, 1], e1 * [-1, 1, 1]]), eye_r=er, mouth_z=mz, nose=nc, opt=o, lipy=float(P[vs[47], 1].min()))


def _smooth_vert(w, counts, flat, n):
    """Laplacian smoothing of a per-vertex value over the mesh's edges."""
    e = edges(counts, flat)
    deg = np.maximum(np.bincount(e.ravel(), minlength=len(w)), 1)
    w = np.asarray(w, float).copy()
    for _ in range(n):
        a = np.bincount(e[:, 0], w[e[:, 1]], len(w)) + np.bincount(e[:, 1], w[e[:, 0]], len(w))
        w = 0.5 * w + 0.5 * a / deg
    return w


def _fill(P, reg, counts, flat, n=500):
    """The surface without what stands on it: the vertices of `reg` relaxed between the ones around them."""
    e = edges(counts, flat)
    e = e[reg[e[:, 0]] | reg[e[:, 1]]]
    deg = np.maximum(np.bincount(e.ravel(), minlength=len(P)), 1)[:, None]
    Q = P.copy()
    for _ in range(n):
        a = np.zeros_like(Q)
        for k in range(3):
            a[:, k] = np.bincount(e[:, 0], Q[e[:, 1], k], len(P)) + np.bincount(e[:, 1], Q[e[:, 0], k], len(P))
        Q[reg] = (a / deg)[reg]
    return Q


def _relax(P, w, counts, flat, n):
    e = edges(counts, flat)
    deg = np.maximum(np.bincount(e.ravel(), minlength=len(P)), 1)[:, None]
    for _ in range(n):
        a = np.zeros_like(P)
        for k in range(3):
            a[:, k] = np.bincount(e[:, 0], P[e[:, 1], k], len(P)) + np.bincount(e[:, 1], P[e[:, 0], k], len(P))
        P = P + (a / deg - P) * 0.6 * w[:, None]
    return P


_ecache = {}


def edges(counts, flat):
    key = (len(flat), int(flat[:50].sum()), int(flat[-50:].sum()))
    if key in _ecache:
        return _ecache[key]
    st = np.concatenate([[0], np.cumsum(counts)[:-1]])
    nxt = np.arange(len(flat)) + 1
    nxt[st + counts - 1] = st
    e = np.sort(np.stack([flat, flat[nxt]], 1), 1)
    e = np.unique(e, axis=0)
    _ecache[key] = e
    return e


EYEUV = 0.62


def eye_angle(x, y):
    """Degrees from the middle of the pupil for a place (-1..1) on the disc."""
    return np.hypot(x, y) ** (1 / EYEUV) * 105.0


def eyeball(r, rings=14, seg=28, depth=0.94):
    """The front of an eye: a dome that looks at -Y, its UV a disc (the centre is the pupil; the iris gets most of it: see eye_angle). Returns V, quads/tris as (counts, flat), uv."""
    V, uv = [(0, -r * 1.0, 0)], [(0.5, 0.5)]
    for i in range(1, rings + 1):
        a = np.radians(105.0) * (i / rings) ** 1.25
        for j in range(seg):
            b = 2 * np.pi * j / seg
            V.append((r * np.sin(a) * np.cos(b), -r * np.cos(a), r * np.sin(a) * np.sin(b)))
            q = 0.5 * (a / np.radians(105.0)) ** EYEUV
            uv.append((0.5 + q * np.cos(b), 0.5 + q * np.sin(b)))
    V = np.array(V)
    uv = np.array(uv)
    tri = []
    for j in range(seg):
        tri.append((0, 1 + j, 1 + (j + 1) % seg))
    for i in range(rings - 1):
        for j in range(seg):
            a, b = 1 + i * seg + j, 1 + i * seg + (j + 1) % seg
            c, d = a + seg, b + seg
            tri += [(a, c, d), (a, d, b)]
    tri = np.array(tri, np.int32)
    return V, tri, uv
